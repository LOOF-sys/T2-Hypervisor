#include "Source.hpp"
#include "Functions/Functions.hpp"
using namespace Functions;

void DriverUnload(PDRIVER_OBJECT DriverObject)
{
	DbgPrintEx(0, 0, "Driver unloaded\n");
}

// first 2 parameters will be ignored as this driver is going to be manual mapped
NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath)
{
	if (DriverObject) DriverObject->DriverUnload = DriverUnload;

	// create physical address space of vmxon region and retrieve its virtual
	DETAILED_MEMORY VmxOnRegion = AllocateContiguousAlignedMemory(0x1000, 0x1000, { true, AT_PHYSICAL });
	if (!VmxOnRegion.VirtualAddress || !VmxOnRegion.PhysicalAddress || !VmxOnRegion.Reference.VirtualAddress)
	{
		DbgPrintEx(0, 0, "VmxOnRegion could not be allocated, results: %p, %p, %p\n", VmxOnRegion.VirtualAddress, VmxOnRegion.PhysicalAddress, VmxOnRegion.Reference.VirtualAddress);
		if (VmxOnRegion.VirtualAddress) MmFreeContiguousMemory(VmxOnRegion.VirtualAddress);
		if (VmxOnRegion.Reference.VirtualAddress) ExFreePool(VmxOnRegion.Reference.VirtualAddress);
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
		MmFreeContiguousMemory(VmxOnRegion.VirtualAddress);
		ExFreePool(VmxOnRegion.Reference.VirtualAddress);
		return 0;
	}

	disable_vmx();
	DbgPrintEx(0, 0, "Vmx Operation successfully cycled through\n");
	MmFreeContiguousMemory(VmxOnRegion.VirtualAddress);
	ExFreePool(VmxOnRegion.Reference.VirtualAddress);
	return 0;
}