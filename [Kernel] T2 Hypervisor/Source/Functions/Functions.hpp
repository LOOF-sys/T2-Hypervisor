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

namespace Functions
{
	// asm functions
	extern "C" int enable_vmx(PVOID VmxOnRegion);
	extern "C" void DebugBreakpoint(LPCSTR Reason);
	extern "C" void set_vmcs(PVOID ControlStructure);
	extern "C" PVOID get_vmcs();
	extern "C" bool start_vm();
	extern "C" uint64_t readvmxbasic();
	extern "C" void disable_vmx();
	PVOID AllocateAlignedMemory(POOL_TYPE AllocationProtect, uint64_t Size, uint64_t AlignTo = 0x1000);
	PVOID AllocateContiguousAlignedMemory(uint64_t Size, uint64_t AlignTo, void** PhysicalAddress);
	PVOID GetPhysicalAddressFromVirtual(PVOID VirtualAddress);
}