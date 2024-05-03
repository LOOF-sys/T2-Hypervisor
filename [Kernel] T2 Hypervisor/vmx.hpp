#include <ntifs.h>
#include <windef.h>
#include <ntstrsafe.h>
#include <initguid.h>
#include <wdm.h>
#include <intrin.h>

// when using these as specifiers for bits, they will take the full size of the type and use the specified bits only in it, so its important to use the right type as the size and not incorrect types
#if (!defined CPP_COMPATABILITY)
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned long uint32_t;
typedef unsigned long long uint64_t;
typedef char int8_t;
typedef short int16_t;
typedef long int32_t;
typedef long long int64_t;
typedef struct INTERRUPTIBILITY_STATE;
typedef struct PVMX_POINTER_TABLE_ENTRY;
#define CPP_COMPATABILITY
#endif

typedef enum CONTROL_FIELDS_TYPE
{
	CFT_DEBUGMODE, // nothing
	CFT_BASIC_DEBUGGER, // EPT & debugger
};

namespace vmx
{
	void InitalizeGuestState(uint64_t RIP, uint64_t RSP, INTERRUPTIBILITY_STATE InterruptabilityState);
	void InitalizeHostState(PVMX_POINTER_TABLE_ENTRY VmxPointerTableEntry);
}