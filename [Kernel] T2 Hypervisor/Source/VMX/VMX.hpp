#include <ntifs.h>
#include <windef.h>
#include <ntstrsafe.h>
#include <initguid.h>
#include <wdm.h>
#include <intrin.h>

namespace vmx
{
	// prepare the cpu for virtualization
	VMX_OPERATION PrepareForVmxOperation();
	bool SetCurrentVmcs(VMX_OPERATION VmxOperationInfo);
	bool ExitVmxOperation(VMX_OPERATION VmxOperationInfo);
	bool EnterVmxOperation(VMX_OPERATION VmxOperationInfo);
}