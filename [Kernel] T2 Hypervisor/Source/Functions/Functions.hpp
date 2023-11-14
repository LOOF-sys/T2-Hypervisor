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
	extern "C" void EnableVMX(void** ReferenceToVmxOnRegionPointer);
	extern "C" void DebugBreakpoint(LPCSTR Reason);
	extern "C" void SetVirtualMachine(void** ReferenceToControlStructurePointer);
	extern "C" PVOID GetVirtualMachine();
	extern "C" bool StartVirtualMachine();
}