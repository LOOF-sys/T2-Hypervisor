#include "source.hpp"

void* AllocateMemory(uint64_t size)
{
	return ExAllocatePool(NonPagedPool, 0x1000);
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

void* GetSystemExport(LPCSTR DriverName, LPCSTR RoutineName)
{
	uint64_t ImageSize = 0;
	return RtlFindExportedRoutineByName(GetDriverBaseAddress(DriverName, &ImageSize), RoutineName);
}

void* GetSystemExport(void* BaseAddress, LPCSTR RoutineName)
{
	return RtlFindExportedRoutineByName(BaseAddress, RoutineName);
}

void wprintf(wchar_t* string)
{
	for (uint64_t i = 0; i < 0xFFFF; i++)
	{
		if (!string[i]) break;
		KernelPrint("%c", string[i]);
	}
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