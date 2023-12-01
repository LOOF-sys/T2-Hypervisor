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
	PVOID VmxOnRegionPhysicalAddress = nullptr;
	PVOID VmxOnRegion = AllocateContiguousAlignedMemory(0x1000, 0x1000, &VmxOnRegionPhysicalAddress);
	if (!VmxOnRegion || !VmxOnRegionPhysicalAddress)
	{
		DbgPrintEx(0, 0, "VmxOnRegion could not be allocated, results: %p, %p\n", VmxOnRegion, VmxOnRegionPhysicalAddress);
		if (VmxOnRegion) MmFreeContiguousMemory(VmxOnRegion);
		return 0;
	}

	// read lower vmx basic msr and set the vmcs id
	uint64_t VmxBasic = readvmxbasic();
	VmxBasic = (VmxBasic & 0x7fffffff);
	memcpy(VmxOnRegion, &VmxBasic, sizeof(uint32_t));

	// create a virtual address that points to a page that contains the physical address in "VmxOnRegion"
	PVOID VmxOnRegionPointer = AllocateAlignedMemory(NonPagedPool, 0x1000);
	if (!VmxOnRegionPointer)
	{
		DbgPrintEx(0, 0, "Page allocation failed 2");
		MmFreeContiguousMemory(VmxOnRegion);
		return 0;
	}

	// initalize the 4kb reference page with the physical address
	*(void**)VmxOnRegionPointer = VmxOnRegionPhysicalAddress;

	// integrity check
	DbgPrintEx(0, 0, "Check up: %p, %p, %p\n", VmxOnRegion, VmxOnRegionPhysicalAddress, VmxOnRegionPointer);

	// pass the 4kb aligned reference to the vmxon instruction
	int Code = enable_vmx(VmxOnRegionPointer);
	if (!ASM_SUCCESS(Code))
	{
		DbgPrintEx(0, 0, "VMX cant proceed with code: %i\n", Code);
		MmFreeContiguousMemory(VmxOnRegion);
		//ExFreePool(VmxOnRegionPointer);
		return 0;
	}

	disable_vmx();
	DbgPrintEx(0, 0, "Vmx Operation successfully cycled through\n");
	MmFreeContiguousMemory(VmxOnRegion);
	ExFreePool(VmxOnRegionPointer);
	return 0;
}