#include <ntifs.h>
#include <windef.h>
#include <ntstrsafe.h>
#include <initguid.h>
#include <wdm.h>
#include <intrin.h>

namespace HV
{
	VMX_OPERATION PrepareForVmxOperation();
	bool EnterHypervisorOperation(VMX_OPERATION VmxOperationInfo);
	bool ExitHypervisorOperation(VMX_OPERATION VmxOperationInfo);
}