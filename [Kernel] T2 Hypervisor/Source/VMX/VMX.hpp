#include <ntifs.h>
#include <windef.h>
#include <ntstrsafe.h>
#include <initguid.h>
#include <wdm.h>
#include <intrin.h>

namespace vmx
{
	bool SetCurrentVmcs(VMX_OPERATION VmxOperationInfo);
	bool ExitVmxOperation(VMX_OPERATION VmxOperationInfo);
	bool SetupVmxPointerTable();
	void AddToVmxPointerTable(VMX_POINTER_TABLE_ENTRY Entry);
	VMX_POINTER_TABLE_ENTRY GetVmxPointerTableEntry(uint32_t ApicId);
}