#include "source.hpp"
#include "functions.hpp"
#include "vmexits.hpp"

// vmexits namespace
namespace vmexits
{
	void VmExitHandler()
	{
		uint64_t RIP = 0;
		__vmx_vmread(VMX_GUESTSTATE_RIP, &RIP);
		KernelPrint("vmx exited at %p\n", RIP);
		Functions::FullVmxDump();
		if (!ASM_SUCCESS(__vmx_vmresume()))
		{
			KernelPrint("vmresume failed\n");
			return;
		}
	}
}