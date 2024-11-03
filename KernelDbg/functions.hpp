#include <ntddk.h>

void* AllocateMemory(unsigned long long size);
void* GetDriverBaseAddress(LPCSTR DriverName, uint64_t* ImageSize);
void* GetSystemExport(LPCSTR DriverName, LPCSTR RoutineName);
void* GetSystemExport(void* BaseAddress, LPCSTR RoutineName);