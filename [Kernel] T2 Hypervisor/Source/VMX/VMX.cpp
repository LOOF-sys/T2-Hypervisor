#include "..\Source.hpp"
#include "..\Functions/Functions.hpp"

using namespace Functions;

namespace vmx
{
	// prepare the cpu for virtualization
	VMX_OPERATION PrepareForVmxOperation()
	{
		// create physical address space of vmxon region and retrieve its virtual
		DETAILED_MEMORY VmxOnRegion = AllocateContiguousAlignedMemory(0x1000, 0x1000, { true, AT_PHYSICAL });
		if (!VmxOnRegion.VirtualAddress || !VmxOnRegion.PhysicalAddress || !VmxOnRegion.Reference.VirtualAddress)
		{
			DbgPrintEx(0, 0, "VmxOnRegion could not be allocated, results: %p, %p, %p\n", VmxOnRegion.VirtualAddress, VmxOnRegion.PhysicalAddress, VmxOnRegion.Reference.VirtualAddress);
			return {};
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
			return {};
		}

		// allocate the vmcs and create a reference page with the allocation for faster reference
		DETAILED_MEMORY Vmcs = AllocateContiguousAlignedMemory(0x1000, 0x1000, { true, AT_PHYSICAL });
		if (!Vmcs.VirtualAddress || !Vmcs.PhysicalAddress || !Vmcs.Reference.VirtualAddress)
		{
			DbgPrintEx(0, 0, "Vmcs creation failed");
			return {};
		}
		*(uint64_t*)(Vmcs.AlignedVirtualAddr) = VmxBasic;

		auto VMControlStructure = (PVM_CONTROL_STRUCTURE)Vmcs.AlignedVirtualAddr;
		InitalizeVmControlStructure(VMControlStructure);

		VMX_OPERATION VmxOperationInfo = {};
		VmxOperationInfo.Aligned4KBVirtualReferenceToVMCS = Vmcs.Reference.AlignedVirtualAddr;
		VmxOperationInfo.VmControlStructure = VMControlStructure;
		VmxOperationInfo.VmLaunchError = false;
		return VmxOperationInfo;
	}

	bool SetCurrentVmcs(VMX_OPERATION VmxOperationInfo)
	{
		int Code = set_vmcs(VmxOperationInfo.Aligned4KBVirtualReferenceToVMCS);
		if (!ASM_SUCCESS(Code))
		{
			DbgPrintEx(0, 0, "Failed to set VMCS, code: %i\n", Code);
			return false;
		}
		return true;
	}

	bool ExitVmxOperation(VMX_OPERATION VmxOperationInfo)
	{
		if (VmxOperationInfo.VmLaunchError)
		{
			DbgPrintEx(0, 0, "vmlaunch failure detected, checking info...\n"); // create a vmx error handler
		}

		// attempt to remove the vmcs (free it from intel)
		uint64_t Code = remove_vmcs(VmxOperationInfo.Aligned4KBVirtualReferenceToVMCS);
		if (!ASM_SUCCESS(Code))
		{
			// this wont even work cause you need to use vmread to read values from a vmcs
			DbgPrintEx(0, 0, "(vmclear) VMCS Error Caught: (cannot display error because vmread is not implemented)\n");
			__vmx_off();
			DecrementActiveProcessors();
			return false;
		}

		// vmx successful
		DbgPrintEx(0, 0, "Vmx Operation successfully shutdown\n");
		__vmx_off();
		DecrementActiveProcessors();
		return true;
	}

	bool EnterVmxOperation(VMX_OPERATION VmxOperationInfo)
	{
		IncrementActiveProcessors();
		uint64_t Code = 0;
		if (!ASM_SUCCESS(Code = start_vm()))
		{
			VmxOperationInfo.VmLaunchError = true;
			DbgPrintEx(0, 0, "vmlaunch error has occured, passing control to shutdown handler\n");
			return ExitVmxOperation(VmxOperationInfo);
		}
	}
}