#include "source.hpp"
#include "functions.hpp"
#include "vmexits.hpp"

// vmexits namespace
namespace vmexits
{
	void VmExitHandler()
	{
		KernelPrint("vmx exited\n");
		if (!ASM_SUCCESS(__vmx_vmresume()))
		{
			KernelPrint("vmresume failed\n");
			return;
		}
	}
}