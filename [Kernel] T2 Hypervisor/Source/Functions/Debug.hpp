#include <ntifs.h>
#include <windef.h>
#include <ntstrsafe.h>
#include <initguid.h>
#include <wdm.h>

#if (!defined CPP_COMPATABILITY)
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned long uint32_t;
typedef unsigned long long uint64_t;
typedef char int8_t;
typedef short int16_t;
typedef long int32_t;
typedef long long int64_t;
typedef struct VM_CONTROL_STRUCTURE* PVM_CONTROL_STRUCTURE;
typedef struct DESCRIPTOR_TABLE_REGISTER* PDESCRIPTOR_TABLE_REGISTER;
#define CPP_COMPATABILITY
#endif

namespace Debug
{
	void GetIdt(PDESCRIPTOR_TABLE_REGISTER IDT);
	void AeGetIdt(PDESCRIPTOR_TABLE_REGISTER IDT);
}