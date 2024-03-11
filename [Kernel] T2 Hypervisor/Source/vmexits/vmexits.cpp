#include "..\Source.hpp"
#include "..\Functions/Functions.hpp"
#include "vmexits.hpp"

// vmexits namespace
namespace vmexits
{
	void VmExitHandler()
	{
		if (!ASM_SUCCESS(__vmx_vmresume()))
		{
			DbgPrintEx(0, 0, "vmresume failed\n");
			return;
		}
	}
}