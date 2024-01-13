#include <ntifs.h>
#include <windef.h>
#include <ntstrsafe.h>
#include <initguid.h>
#include <wdm.h>
#include <intrin.h>

namespace HV
{
	HYPERVISOR_ERROR_CODES CreateHostHypervisor();
	void IPIHandler();
}