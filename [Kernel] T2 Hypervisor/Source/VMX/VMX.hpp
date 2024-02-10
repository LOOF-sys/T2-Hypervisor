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
	PVMX_POINTER_TABLE_ENTRY GetVmxPointerTable();
}