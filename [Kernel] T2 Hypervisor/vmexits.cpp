#include "source.hpp"
#include "functions.hpp"
#include "vmexits.hpp"

// vmexits namespace
namespace vmexits
{
	void VmExitHandler()
	{
		uint64_t IRQL = functions::change_irql(DISPATCH_LEVEL);
		uint64_t RIP = 0;
		__vmx_vmread(VMX_GUESTSTATE_RIP, &RIP);
		KernelPrint("vmx exited at %p\n", RIP);
		EXIT_REASON VmExitReason = {};
		__vmx_vmread(VMX_EXITINFORMATION_EXIT_REASON, functions::ReferenceAsNewType<size_t*>(&VmExitReason));
		KernelPrint("Exit Reason: %lu, %lu\n", (VmExitReason.VmEntryFailure & 1), (VmExitReason.BasicExitReason & 0xffff));
		functions::change_irql(IRQL);
		if (!ASM_SUCCESS(__vmx_vmresume()))
		{
			KernelPrint("vmresume failed\n");
			return;
		}
	}
}