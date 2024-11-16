#include <iostream>
#include <string>
#include <windows.h>
#include <TlHelp32.h>
#include <Psapi.h>
#include <thread>
#include <vector>
#include <d3d11.h>
#include <d2d1.h>
#include <dbghelp.h>

#if (defined __clang__)
#pragma clang diagnostic ignored "-Wdeprecated-register"
#pragma clang diagnostic ignored "-Winvalid-token-paste"
#pragma clang diagnostic ignored "-Wc++11-narrowing"
#endif

#undef ARRAYSIZE
#undef IMAGE_FIRST_SECTION
#define ARRAYSIZE(array) sizeof(array) / sizeof(array[0]);	
#define IMAGE_FIRST_SECTION(NTHeader) (PIMAGE_SECTION_HEADER)((uint64_t)NTHeader + FIELD_OFFSET(IMAGE_NT_HEADERS, OptionalHeader) + NTHeader->FileHeader.SizeOfOptionalHeader)
#define Invalid(Value) ((uint64_t)Value == 0xffffffffffffffff || !Value)
#define FILE_SHARE_NONE 0
#define DEBUG_MODE 1
#define INCLUDED_INTO_MAIN 1

#if (defined _M_X64)
#define MAX_ADDRESS_SPACE 0x7FFFFFFFFFFF
#else
#define MAX_ADDRESS_SPACE 0xFFFFFFFF
#endif