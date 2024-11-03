#include <ntddk.h>

void* AllocateMemory(unsigned long long size);
void* GetDriverBaseAddress(LPCSTR DriverName, uint64_t* ImageSize);
void* GetSystemExport(LPCSTR DriverName, LPCSTR RoutineName);
void* GetSystemExport(void* BaseAddress, LPCSTR RoutineName);
wchar_t* wstrstr(wchar_t* string1, wchar_t* string2);
uint64_t wstrlen(wchar_t* string);