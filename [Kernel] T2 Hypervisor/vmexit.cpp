#include "source.hpp"
#include "functions.hpp"

// windows function calls cause crashes due to IPI's so dont call them unless its for debugging
void VmExitHandler()
{
	functions::disable_interrupts();

	// check exiting address
	uint64_t RIP = 0;
	__vmx_vmread(VMX_GUESTSTATE_RIP, &RIP);
	//KernelPrint("vmx exited at %p\n", RIP);

	// check vmexit cause
	uint64_t VmExitReason = {};
	__vmx_vmread(VMX_EXITINFORMATION_EXIT_REASON, (size_t*)&VmExitReason);

	// vm entry failure indicator
	uint64_t Result = 0;
	*(uint32_t*)(&Result) = VmExitReason & EXIT_REASON_VM_ENTRY_FAILURE;

	// exit reason write
	uint32_t Val = VmExitReason & EXIT_REASON_BASIC_EXIT_REASON;
	memcpy((uint32_t*)Result + 1, &Val, 4);

	functions::DebugBreakpoint((LPCSTR)Result);
	//KernelPrint("Exit Reason: %lu, %lu\n", VmExitReason & EXIT_REASON_VM_ENTRY_FAILURE, VmExitReason & EXIT_REASON_BASIC_EXIT_REASON);
	functions::enable_interrupts();
	if (!ASM_SUCCESS(__vmx_vmresume()))
	{
		KernelPrint("vmresume failed\n");
		return;
	}
}