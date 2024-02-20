#include <ntifs.h>
#include <windef.h>
#include <ntstrsafe.h>
#include <initguid.h>
#include <wdm.h>
#include <intrin.h>

namespace vmx
{
	bool SetupVmxPointerTable();
	void AddToVmxPointerTable(VMX_POINTER_TABLE_ENTRY Entry);
	VMX_POINTER_TABLE_ENTRY GetVmxPointerTableEntry(uint32_t ApicId);
	void CheckVmcsAbortIndicator(PVM_CONTROL_STRUCTURE Vmcs);
}