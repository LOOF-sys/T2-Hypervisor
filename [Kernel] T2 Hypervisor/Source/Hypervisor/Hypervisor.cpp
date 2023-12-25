#include "..\Source.hpp"
#include "..\Functions/Functions.hpp"

using namespace Functions;

namespace HV
{
	bool PrepareProcessorForVmx()
	{
		// create physical address space of vmxon region and retrieve its virtual
		DETAILED_MEMORY VmxOnRegion = AllocateContiguousAlignedMemory(0x1000, 0x1000, { true, AT_PHYSICAL });
		if (!VmxOnRegion.VirtualAddress || !VmxOnRegion.PhysicalAddress || !VmxOnRegion.Reference.VirtualAddress)
		{
			DbgPrintEx(0, 0, "VmxOnRegion could not be allocated, results: %p, %p, %p\n", VmxOnRegion.VirtualAddress, VmxOnRegion.PhysicalAddress, VmxOnRegion.Reference.VirtualAddress);
			return false;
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
			return false;
		}

		// allocate the vmcs and create a reference page with the allocation for faster reference
		DETAILED_MEMORY Vmcs = AllocateContiguousAlignedMemory(0x1000, 0x1000, { true, AT_PHYSICAL });
		if (!Vmcs.VirtualAddress || !Vmcs.PhysicalAddress || !Vmcs.Reference.VirtualAddress)
		{
			DbgPrintEx(0, 0, "Vmcs creation failed");
			__vmx_off();
			return false;
		}
		*(uint64_t*)(Vmcs.AlignedVirtualAddr) = VmxBasic;

		auto VMControlStructure = (PVM_CONTROL_STRUCTURE)Vmcs.AlignedVirtualAddr;
		InitalizeVmControlStructure(VMControlStructure);

		// attempt to set the vmcs
		if (!ASM_SUCCESS(Code = set_vmcs(Vmcs.Reference.AlignedVirtualAddr)))
		{
			DbgPrintEx(0, 0, "Failed to set VMCS with code %i\n", Code);
			__vmx_off();
			return false;
		}

		IncrementActiveProcessors();
		//while ()

		// attempt to remove the vmcs (free it from intel)
		if (!ASM_SUCCESS(Code = remove_vmcs(Vmcs.Reference.AlignedVirtualAddr)))
		{
			// this wont even work cause you need to use vmread to read values from a vmcs
			DbgPrintEx(0, 0, "(vmclear) VMCS Error Caught: (cannot display error because vmread is not implemented)\n");
			__vmx_off();
			DecrementActiveProcessors();
			return false;
		}

		// vmx successful
		__vmx_off();
		DbgPrintEx(0, 0, "Vmx Operation successfully cycled through\n");
		DecrementActiveProcessors();
		return true;
	}

	bool VirtualizeHost()
	{
		return false;
	}
}