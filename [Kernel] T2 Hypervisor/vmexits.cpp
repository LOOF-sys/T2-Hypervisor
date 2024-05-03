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
		functions::FullVmxDump();
		functions::change_irql(IRQL);
		if (!ASM_SUCCESS(__vmx_vmresume()))
		{
			KernelPrint("vmresume failed\n");
			return;
		}
	}
}