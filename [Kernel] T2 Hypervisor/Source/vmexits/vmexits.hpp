#include <ntifs.h>
#include <windef.h>
#include <ntstrsafe.h>
#include <initguid.h>
#include <wdm.h>
#include <intrin.h>

#define VMCALL_KEY 0xBACABACA204C79A
typedef enum VMCALL_OPERATIONS
{
	VMCALL_LOG,
	VMCALL_PAGECLOAK,
	VMCALL_CHANGE_PAGE_RWX
};

namespace vmexits
{
	void VmExitHandler();
}