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

	void CheckVmcsFailureReason(PVM_CONTROL_STRUCTURE Vmcs)
	{
		PVOID RIP = nullptr;
		EXIT_REASON ExitReason = {};

		uint8_t ErrorCode = __vmx_vmread(VMREAD_PREDEFINED_EXIT_REASON, (size_t*)&ExitReason);
		if (!ASM_SUCCESS(ErrorCode)) DbgPrintEx(0, 0, "(1) vmread failed %lu\n", ErrorCode);

		ErrorCode = __vmx_vmread(VMREAD_PREDEFINED_GUEST_RIP, (size_t*)&RIP);
		if (!ASM_SUCCESS(ErrorCode)) DbgPrintEx(0, 0, "(2) vmread failed %lu\n", ErrorCode);

		DbgPrintEx(0, 0, "RIP: %p, Vmcs Revision Id: %lu, Vmcs Abort Reason: %lu\n", (PVOID)RIP, Vmcs->RevisionId, Vmcs->VmcsAbortIndicator);
		DbgPrintEx(0, 0, "VM-Exit Reason: %lu, Vmcs Entry Failed: %lu\n", (ExitReason.BasicExitReason & 0xff), (ExitReason.VmEntryFailure & 1));
	}
}