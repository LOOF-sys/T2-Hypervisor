#pragma once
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
#define CPP_COMPATABILITY
#endif

typedef struct DETAILED_MEMORY
{
	PVOID VirtualAddress; // used for deallocation to have to specific address allocated
	PVOID PhysicalAddress;
	PVOID AlignedVirtualAddr; // this is what will be used for read/write operations
	PVOID AlignedPhysicalAddr;
	struct
	{	// this is for a page that is a pointer to the main page (ie a &Reference) but its easier to use with intel
		PVOID VirtualAddress; // used for deallocation to have to specific address allocated
		PVOID PhysicalAddress;
		PVOID AlignedVirtualAddr; // this is what will be used for read/write operations
		PVOID AlignedPhysicalAddr;
	} Reference;
} *PDETAILED_MEMORY;

enum ADDRESS_TYPE
{
	AT_VIRTUAL,
	AT_PHYSICAL
};

typedef struct INITALIZE_WITH_REFERENCE
{
	bool Enabled;
	ADDRESS_TYPE AddressType;
} *PINITALIZE_WITH_REFERENCE;

namespace Functions
{
	// asm functions
	extern "C" int enable_vmx(PVOID VmxOnRegion);
	extern "C" void DebugBreakpoint(LPCSTR Reason);
	extern "C" int set_vmcs(PVOID ControlStructure);
	extern "C" int remove_vmcs(PVOID ControlStructure);
	extern "C" PVOID get_vmcs();
	extern "C" bool start_vm();
	extern "C" uint64_t readvmxbasic();
	extern "C" void disable_vmx();
	void DeallocateAllDriverMemory();
	bool InitalizeGlobalMemoryTables();
	DETAILED_MEMORY AllocateAlignedMemory(POOL_TYPE AllocationProtect, uint64_t Size, uint64_t AlignTo = 0x1000, INITALIZE_WITH_REFERENCE InitalizeWithReference = { false, AT_VIRTUAL });
	DETAILED_MEMORY AllocateContiguousAlignedMemory(uint64_t Size, uint64_t AlignTo = 0x1000, INITALIZE_WITH_REFERENCE InitalizeWithReference = { false, AT_VIRTUAL });
	PVOID GetPhysicalAddressFromVirtual(PVOID VirtualAddress);
}