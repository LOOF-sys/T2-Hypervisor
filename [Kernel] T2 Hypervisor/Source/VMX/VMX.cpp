#include "..\Source.hpp"
#include "..\Functions/Functions.hpp"

using namespace Functions;

PVMX_POINTER_TABLE_ENTRY VmxPointerTable = {};
uint64_t VmxPointerTableIdx = 0;
KSPIN_LOCK VmxSpinLock = false;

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
		VmxPointerTable = (PVMX_POINTER_TABLE_ENTRY)AllocateAlignedMemory(NonPagedPool, 0x2000).AlignedVirtualAddr;
		if (!VmxPointerTable) return false;
		return true;
	}

	// create a spinlock system to increment the value and index every entry of each processor into the Vmx Pointer Table
	void AddToVmxPointerTable(VMX_POINTER_TABLE_ENTRY Entry)
	{
		AcquireSpinLock(&VmxSpinLock);
		VmxPointerTable[VmxPointerTableIdx] = Entry;
		++VmxPointerTableIdx;
		ReleaseSpinLock(&VmxSpinLock);
	}

	VMX_POINTER_TABLE_ENTRY GetVmxPointerTableEntry(uint32_t ApicId)
	{
		for (uint64_t i = 0; i < VmxPointerTableIdx; i++) if (VmxPointerTable[i].ApicId == ApicId) return VmxPointerTable[i];
		DbgPrintEx(0, 0, "Fatal Error with apic id: %lu\n", ApicId);
	}
}