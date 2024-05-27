#include "source.hpp"
#include "functions.hpp"
#include "vmexits.hpp"

// vmexits namespace
namespace vmexits
{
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
		KernelPrint("Exit Reason: %lu, %lu\n", VmExitReason & EXIT_REASON_VM_ENTRY_FAILURE, VmExitReason & EXIT_REASON_BASIC_EXIT_REASON);
		functions::enable_interrupts();
		if (!ASM_SUCCESS(__vmx_vmresume()))
		{
			KernelPrint("vmresume failed\n");
			return;
		}
	}
}