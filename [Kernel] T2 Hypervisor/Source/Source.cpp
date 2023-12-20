#include "Source.hpp"
#include "Functions/Functions.hpp"
using namespace Functions;

#define TEST_MODE 0
void DriverUnload(PDRIVER_OBJECT DriverObject)
{
	DbgPrintEx(0, 0, "Driver unloaded\n");
}

#if (TEST_MODE)
void ExecuteTestMode()
{
	uint64_t PinbasedControlsReservedBits = __readmsr(0x48D);
	uint32_t Upper = PinbasedControlsReservedBits >> 32;
	uint32_t Lower = (PinbasedControlsReservedBits & 0x00000000FFFFFFFF);

	uint64_t VmxBasic = readvmxbasic();
	DbgPrintEx(0, 0, "Vmx Basic %llu\n", VmxBasic);
	DbgPrintEx(0, 0, "Pinbased Controls Reserved Bits: upper %llu | lower %llu | total %llu\n", Upper, Lower, PinbasedControlsReservedBits);
	//DbgPrintEx(0, 0, "Physical Address Width in bits: %llu\n", getphysicaladdresswidth());
}
#endif

// first 2 parameters will be ignored as this driver is going to be manual mapped
NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath)
{
	if (DriverObject) DriverObject->DriverUnload = DriverUnload;
#if (TEST_MODE)
	ExecuteTestMode();
	return 0;
#endif
	if (!InitalizeGlobalMemoryTables())
	{
		DbgPrintEx(0, 0, "Memory Tables could not be created\n");
		return 0;
	}

	// for some reason the RegisterPath parameter of the driver is just blank, so we need to get the path manually
	UNICODE_STRING DriverRegistryPath = {};
	RtlInitUnicodeString(&DriverRegistryPath, ServicesDirectoryW(SERVICE_NAME));

	// create physical address space of vmxon region and retrieve its virtual
	DETAILED_MEMORY VmxOnRegion = AllocateContiguousAlignedMemory(0x1000, 0x1000, { true, AT_PHYSICAL });
	if (!VmxOnRegion.VirtualAddress || !VmxOnRegion.PhysicalAddress || !VmxOnRegion.Reference.VirtualAddress)
	{
		DbgPrintEx(0, 0, "VmxOnRegion could not be allocated, results: %p, %p, %p\n", VmxOnRegion.VirtualAddress, VmxOnRegion.PhysicalAddress, VmxOnRegion.Reference.VirtualAddress);
		DeallocateAllDriverMemory();
		return 0;
	}

	// read lower vmx basic msr and set the vmcs id
	uint64_t VmxBasic = readvmxbasic();
	VmxBasic = (VmxBasic & 0x7fffffff);
	memcpy(VmxOnRegion.AlignedVirtualAddr, &VmxBasic, sizeof(uint32_t));

	// pass the 4kb aligned reference to the vmxon instruction
	int Code = enable_vmx(VmxOnRegion.Reference.AlignedVirtualAddr);
	if (!ASM_SUCCESS(Code))
	{
		DbgPrintEx(0, 0, "VMX cant proceed with code: %i\n", Code);
		DeallocateAllDriverMemory();
		return 0;
	}

	// allocate the vmcs and create a reference page with the allocation for faster reference
	DETAILED_MEMORY Vmcs = AllocateContiguousAlignedMemory(0x1000, 0x1000, { true, AT_PHYSICAL });
	if (!Vmcs.VirtualAddress || !Vmcs.PhysicalAddress || !Vmcs.Reference.VirtualAddress)
	{
		DbgPrintEx(0, 0, "Vmcs creation failed");
		DeallocateAllDriverMemory();
		__vmx_off();
		return 0;
	}
	*(uint64_t*)(Vmcs.AlignedVirtualAddr) = VmxBasic;

	auto VMControlStructure = (PVM_CONTROL_STRUCTURE)Vmcs.AlignedVirtualAddr;
	InitalizeVmControlStructure(VMControlStructure);

	// attempt to set the vmcs
	if (!ASM_SUCCESS(Code = set_vmcs(Vmcs.Reference.AlignedVirtualAddr)))
	{
		DbgPrintEx(0, 0, "Failed to set VMCS with code %i\n", Code);
		DeallocateAllDriverMemory();
		__vmx_off();
		return 0;
	}

	// attempt to remove the vmcs (free it from intel)
	if (!ASM_SUCCESS(Code = remove_vmcs(Vmcs.Reference.AlignedVirtualAddr)))
	{
		// this wont even work cause you need to use vmread to read values from a vmcs
		DbgPrintEx(0, 0, "(vmclear) VMCS Error Caught: (cannot display error because vmread is not implemented)\n");
		DeallocateAllDriverMemory();
		__vmx_off();
		return 0;
	}

	// vmx successful
	__vmx_off();
	DbgPrintEx(0, 0, "Vmx Operation successfully cycled through\n");
	DeallocateAllDriverMemory();
	return 0;
}