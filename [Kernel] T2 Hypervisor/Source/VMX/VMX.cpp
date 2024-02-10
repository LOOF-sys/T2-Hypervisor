#include "..\Source.hpp"
#include "..\Functions/Functions.hpp"

using namespace Functions;

PVMX_POINTER_TABLE_ENTRY VmxPointerTable = {};

namespace vmx
{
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
			return false;
		}

		// vmx successful
		DbgPrintEx(0, 0, "Vmx Operation successfully shutdown\n");
		__vmx_off();
		return true;
	}

	bool SetupVmxPointerTable()
	{
		VmxPointerTable = (PVMX_POINTER_TABLE_ENTRY)AllocateAlignedMemory(NonPagedPool, 0x1000).AlignedVirtualAddr;
		if (!VmxPointerTable) return false;
		return true;
	}

	PVMX_POINTER_TABLE_ENTRY GetVmxPointerTable()
	{
		return VmxPointerTable;
	}
}