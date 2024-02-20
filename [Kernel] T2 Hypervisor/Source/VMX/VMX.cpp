#include "..\Source.hpp"
#include "..\Functions/Functions.hpp"

using namespace Functions;

PVMX_POINTER_TABLE_ENTRY VmxPointerTable = {};
uint64_t VmxPointerTableIdx = 0;
KSPIN_LOCK VmxSpinLock = false;

namespace vmx
{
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
	}

	void CheckVmcsAbortIndicator(PVM_CONTROL_STRUCTURE Vmcs)
	{
		DbgPrintEx(0, 0, "RIP: %p, Vmcs Revision Id: %lu, Vmcs Abort Reason: %lu\n", Vmcs->GuestStateArea.RIP, Vmcs->RevisionId, Vmcs->VmcsAbortIndicator);
	}
}