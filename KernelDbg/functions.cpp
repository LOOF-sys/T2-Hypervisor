#include "source.hpp"

void* AllocateMemory(uint64_t size)
{
	return ExAllocatePool(NonPagedPool, 0x1000);
}

void* LockPagesAndCreateMapping(MDL** MemoryDescriptorList, void* VirtualAddress, uint64_t Size)
{
	if (!MmIsAddressValid(VirtualAddress) || !MmIsAddressValid((void*)((uint64_t)VirtualAddress + Size))) return nullptr;
	PMDL AllocatedMemoryDescriptorList = IoAllocateMdl(VirtualAddress, Size, false, false, 0);
	if (!AllocatedMemoryDescriptorList) return nullptr;
	MmProbeAndLockPages(AllocatedMemoryDescriptorList, KernelMode, IoReadAccess); // documentation says not to do this but it just locks the pages twice so unlock it again
	void* NewVirtualAddress = MmMapLockedPagesSpecifyCache(AllocatedMemoryDescriptorList, KernelMode, MmNonCached, NULL, false, NormalPagePriority);
	if (!NT_SUCCESS(MmProtectMdlSystemAddress(AllocatedMemoryDescriptorList, PAGE_READWRITE)))
	{
		MmUnlockPages(AllocatedMemoryDescriptorList);
		MmUnmapLockedPages(NewVirtualAddress, AllocatedMemoryDescriptorList);
		IoFreeMdl(AllocatedMemoryDescriptorList);
		return nullptr;
	}
	*MemoryDescriptorList = AllocatedMemoryDescriptorList;
	return NewVirtualAddress;
}

void UnlockAndFreeMappedPages(PMDL MemoryDescriptorList, void* VirtualAddress)
{
	MmUnmapLockedPages(VirtualAddress, MemoryDescriptorList);
	MmUnlockPages(MemoryDescriptorList);
	IoFreeMdl(MemoryDescriptorList);
}

void* GetDriverBaseAddress(LPCSTR DriverName, uint64_t* ImageSize)
{
	uint32_t SizeOfDriverTable = 0;
	ZwQuerySystemInformation(SystemModuleInformation, NULL, 0, (PULONG)&SizeOfDriverTable);

	auto Modules = (PRTL_PROCESS_MODULES)ExAllocatePool(NonPagedPool, SizeOfDriverTable);
	if (!Modules)
	{
		KernelPrint("Failed to allocate driver table\n");
		return nullptr;
	}

	NTSTATUS Code = ZwQuerySystemInformation(SystemModuleInformation, Modules, SizeOfDriverTable, &SizeOfDriverTable);
	if (!NT_SUCCESS(Code))
	{
		KernelPrint("Failed to retrieve driver table with code: %lu\n", Code);
		return nullptr;
	}
	
	PRTL_PROCESS_MODULE_INFORMATION LoadedDrivers = Modules->Modules;
	void* BaseAddress = 0;
	for (uint64_t i = 0; i < Modules->NumberOfModules; i++)
	{
		if (!strcmp(DriverName, (LPCSTR)LoadedDrivers[i].FullPathName))
		{
			BaseAddress = LoadedDrivers[i].ImageBase;
			*ImageSize = LoadedDrivers[i].ImageSize;
		}
	}
	ExFreePool(Modules);
	return BaseAddress;
}

// Multi-Byte string to Wide-Character string
uint64_t mbstowcs(wchar_t* dest, const char* src)
{
	for (uint64_t i = 0; i < 0xFFFF; i++)
	{
		if (src[i]) dest[i] = src[i];
		else return (i * 2) - 2; // returns size in bytes not index
	}
	return 0x1FFFE; // 0xFFFF * 2
}

void wprintf(wchar_t* string)
{
	for (uint64_t i = 0; i < 0xFFFF; i++)
	{
		if (!string[i]) break;
		KernelPrint("%c", string[i]);
	}
}

// offsets retrieved from windows symbols for ntoskrnl
PEPROCESS GetProcessByName(const char* ProcessName)
{
	uint32_t SizeInBytes = 0;
	NTSTATUS Code = ZwQuerySystemInformation(SystemProcessInformation, nullptr, 0, &SizeInBytes);
	if (Code != STATUS_INFO_LENGTH_MISMATCH)
	{
		KernelPrint("Failed to obtain process info size");
		return nullptr;
	}

	auto Processes = (PSYSTEM_PROCESS_INFORMATION)ExAllocatePool(NonPagedPool, SizeInBytes);
	if (!Processes)
	{
		KernelPrint("Failed to allocate pages required\n");
		return nullptr;
	}
	
	Code = ZwQuerySystemInformation(SystemProcessInformation, Processes, SizeInBytes, NULL);
	if (!NT_SUCCESS(Code))
	{
		KernelPrint("Failed to get process information\n");
		return nullptr;
	}

	uint64_t ProcessId = 0;
	wchar_t* UnicodeProcessName = (wchar_t*)ExAllocatePool(NonPagedPool, 0x1000);
	if (!UnicodeProcessName)
	{
		KernelPrint("Failed to allocate pages for name\n");
		return nullptr;
	}

	uint32_t length = mbstowcs(UnicodeProcessName, ProcessName);
	PSYSTEM_PROCESS_INFORMATION Entry = Processes;
	while (Entry->NextEntryOffset)
	{
		if (Entry->ImageName.Buffer && !memcmp(Entry->ImageName.Buffer, UnicodeProcessName, length))
		{
			ProcessId = (uint64_t)Entry->UniqueProcessId;
			break;
		}
		Entry = (PSYSTEM_PROCESS_INFORMATION)((uint64_t)Entry + Entry->NextEntryOffset);
	}

	if (!ProcessId)
	{
		KernelPrint("Process not found\n");
		return nullptr;
	}

	PEPROCESS FirstSystemProcess = PsInitialSystemProcess;
	PEPROCESS process = FirstSystemProcess;
	do
	{
		auto ThisProcessId = *(uint64_t*)((uint64_t)process + 0x440);
		if (ThisProcessId == ProcessId) return process;
		process = (PEPROCESS)((uint64_t)((PLIST_ENTRY)((uint64_t)process + 0x448))->Flink - 0x448);
	} while (process != FirstSystemProcess);
	return nullptr;
}

void* GetSystemExport(LPCSTR DriverName, LPCSTR RoutineName)
{
	uint64_t ImageSize = 0;
	return RtlFindExportedRoutineByName(GetDriverBaseAddress(DriverName, &ImageSize), RoutineName);
}

void* GetSystemExport(void* BaseAddress, LPCSTR RoutineName)
{
	return RtlFindExportedRoutineByName(BaseAddress, RoutineName);
}

uint64_t wstrlen(wchar_t* string)
{
	for (uint64_t i = 0; i < 0xFFFF; i++) if (!string[i]) return i;
	return 0xFFFF;
}

wchar_t* wstrstr(wchar_t* string1, wchar_t* string2)
{
	uint64_t length = wstrlen(string1);
	uint64_t compare_length = wstrlen(string2);
	for (uint64_t i = 0; i < length && (length - i >= compare_length); i++)
	{
		bool found = true;
		for (uint64_t i2 = 0; i2 < compare_length; i2++)
		{
			if (string1[i + i2] != string2[i2])
			{
				found = false;
				break;
			}
		}
		if (found) return (wchar_t*)(string1 + i);
	}
	return 0;
}

wchar_t* swstrstr(wchar_t* string1, wchar_t* string2, uint16_t maxlength)
{
	uint64_t length = maxlength;
	uint64_t compare_length = wstrlen(string2);
	for (uint64_t i = 0; i < length && (length - i >= compare_length); i++)
	{
		bool found = true;
		for (uint64_t i2 = 0; i2 < compare_length; i2++)
		{
			if (string1[i + i2] != string2[i2])
			{
				found = false;
				break;
			}
		}
		if (found) return (wchar_t*)(string1 + i);
	}
	return 0;
}

wchar_t* findnextline(wchar_t* string)
{
	for (uint64_t i = 0; i < 0xFFFF; i++)
	{
		if (!string[i]) break;
		if (string[i] == L'\n') return string + i;
	}
	return 0;
}

uint16_t findnextlinediff(wchar_t* string, bool* newline)
{
	for (uint64_t i = 0; i < 0xFFFF; i++)
	{
		if (!string[i]) break;
		if (string[i] == L'\n') return i;
	}
	*newline = false;
	return 0;
}

wchar_t* wmemset(wchar_t* dest, wchar_t c, size_t count)
{
	for (uint64_t i = 0; i < count; i++) *(dest + i) = c;
	return dest;
}