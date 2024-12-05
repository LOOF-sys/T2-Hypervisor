#include <ntddk.h>

void* AllocateMemory(unsigned long long size);
void* GetDriverBaseAddress(LPCSTR DriverName, uint64_t* ImageSize);
void* GetSystemExport(LPCSTR DriverName, LPCSTR RoutineName);
void* GetSystemExport(void* BaseAddress, LPCSTR RoutineName);
wchar_t* wstrstr(wchar_t* string1, wchar_t* string2);
uint64_t wstrlen(wchar_t* string);
void wprintf(wchar_t* string);
wchar_t* swstrstr(wchar_t* string1, wchar_t* string2, uint16_t maxlength);
wchar_t* findnextline(wchar_t* string);
uint16_t findnextlinediff(wchar_t* string, bool* newline);
wchar_t* wmemset(wchar_t* dest, wchar_t c, size_t count);
PEPROCESS GetProcessByName(const char* ProcessName);
void* LockPagesAndCreateMapping(MDL** MemoryDescriptorList, void* VirtualAddress, uint64_t Size);
void UnlockAndFreeMappedPages(PMDL MemoryDescriptorList, void* VirtualAddress);