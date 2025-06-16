#include "source.hpp"

void* AllocateMemory(uint64_t size)
{
	return ExAllocatePool(NonPagedPool, 0x1000);
}

void* LockPagesAndCreateMapping(MDL** MemoryDescriptorList, void* VirtualAddress, uint64_t Size)
{
	if (!MmIsAddressValid(VirtualAddress) || !MmIsAddressValid((void*)((uint64_t)VirtualAddress + Size))) return nullptr;
	PMDL AllocatedMemoryDescriptorList = IoAllocateMdl(VirtualAddress, Size, false, false, 0);
	if (!AllocatedMemoryDescriptorList || !AllocatedMemoryDescriptorList->StartVa) return nullptr;
	MmProbeAndLockPages(AllocatedMemoryDescriptorList, KernelMode, IoReadAccess); // documentation says not to do this but it just locks the pages twice so unlock it again

	// map the locked pages to physical & check for failure (race condition)
	void* NewVirtualAddress = MmMapLockedPagesSpecifyCache(AllocatedMemoryDescriptorList, KernelMode, MmNonCached, NULL, false, NormalPagePriority);
	if (!AllocatedMemoryDescriptorList->StartVa || !NewVirtualAddress || !MmIsAddressValid(AllocatedMemoryDescriptorList->StartVa) || !MmIsAddressValid(NewVirtualAddress))
	{
		IoFreeMdl(AllocatedMemoryDescriptorList);
		return nullptr;
	}

	// make writeable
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

bool IsKernelModeCall()
{
	PETHREAD Thread = PsGetCurrentThread();
	return (*(uint8_t*)((uint64_t)Thread + ETHREAD_PREVIOUS_MODE) == KernelMode);
}

void EscalatePrivilege()
{
	PETHREAD Thread = PsGetCurrentThread();
	*(uint8_t*)((uint64_t)Thread + ETHREAD_PREVIOUS_MODE) = KernelMode;
}

void DeescalatePrivilege()
{
	PETHREAD Thread = PsGetCurrentThread();
	*(uint8_t*)((uint64_t)Thread + ETHREAD_PREVIOUS_MODE) = UserMode;
}

// this driver was built on the fact of no exception handling so thats why everything is done with mostly windows routines and page locking
void UnlockAndFreeMappedPages(PMDL MemoryDescriptorList, void* VirtualAddress)
{
	if (!MmIsAddressValid(VirtualAddress) || !MmIsAddressValid(MemoryDescriptorList->StartVa) || !MmIsAddressValid((void*)((uint64_t)MemoryDescriptorList->StartVa + MemoryDescriptorList->ByteOffset))) return;
	__try
	{ // this is where almost all exceptions are occuring for now
		MmUnmapLockedPages(VirtualAddress, MemoryDescriptorList);
		MmUnlockPages(MemoryDescriptorList);
		IoFreeMdl(MemoryDescriptorList);
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		KernelPrint("Exception occured and handled with address %p\n", VirtualAddress);
		return;
	}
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
	KernelPrint("could not find PEPROCESS object\n");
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

const char Hexadecimal[] = "0123456789ABCDEF";
uint8_t ConvertHexToByte(char D1, char D2)
{
	uint8_t tensplace = 0;
	uint8_t onesplace = 0;
	for (uint8_t i = 0; i < sizeof(Hexadecimal); i++)
	{
		if (D1 == Hexadecimal[i]) tensplace = i * 16;
		if (D2 == Hexadecimal[i]) onesplace = i;
	}
	return (tensplace + onesplace);
}

uint8_t* SignatureScanFor(uint8_t* Address, uint64_t Range, const char* Signature, uint64_t SignatureLength)
{
	for (uint8_t* Pointer = Address; Pointer < (Address + Range); Pointer++)
	{
		bool FailedCheck = false;
		for (uint64_t i = 0; (i + (i * 2)) < SignatureLength && i < ((uint64_t)Address + Range); i++)
		{
			if (Signature[i + (i * 2)] == '?') continue;
			if (*(Pointer + i) != ConvertHexToByte(Signature[i + (i * 2)], Signature[(i + (i * 2))+1]))
			{
				FailedCheck = true;
				break;
			}
		}
		if (!FailedCheck) return Pointer;
	}
	return 0;
}

// signatures for hooks
char KiSystemCall64ServiceDescriptorTable[] = "4C 8D 15 ?? ?? ?? ?? 4C 8D 1D ?? ?? ?? ??";
char KiSystemCall64ServiceDescriptorTableFilter[] = "4C 8D 1D ?? ?? ?? ?? 4D 8B D3";
char MmVerifyCallbackFunctionCheckFlags[] = "0F 84 ?? ?? ?? ?? BA ?? ?? ?? ?? E8 ?? ?? ?? ??";
PSERVICE_DESCRIPTOR_TABLE GetSDTSyscallServiceTable() // Service Descriptor Table
{
	auto KiSystemCall64 = (void*)__readmsr(0xC0000082);
	uint8_t* lea_r10_KeServiceDescriptorTable = SignatureScanFor((uint8_t*)KiSystemCall64, 0x1000, KiSystemCall64ServiceDescriptorTable, sizeof(KiSystemCall64ServiceDescriptorTable) - 1);
	if (!lea_r10_KeServiceDescriptorTable)
	{
		KernelPrint("Failed to find signature\n");
		return nullptr;
	}
	uint32_t offset = *(uint32_t*)(lea_r10_KeServiceDescriptorTable + 3); // offset to KeServiceDescriptorTable
	return (PSERVICE_DESCRIPTOR_TABLE)(lea_r10_KeServiceDescriptorTable + 7 + offset); // (+7 for instruction length) return KeServiceDescriptorTable;
}

PSERVICE_DESCRIPTOR_TABLE_FILTER GetSDTFSyscallServiceTable() // Service Descriptor Table Filter
{
	auto KiSystemCall64 = (void*)__readmsr(0xC0000082);
	uint8_t* lea_r10_KeServiceDescriptorTableFilter = SignatureScanFor((uint8_t*)KiSystemCall64, 0x1000, KiSystemCall64ServiceDescriptorTableFilter, sizeof(KiSystemCall64ServiceDescriptorTableFilter) - 1);
	if (!lea_r10_KeServiceDescriptorTableFilter)
	{
		KernelPrint("Failed to find signature\n");
		return nullptr;
	}
	uint32_t offset = *(uint32_t*)(lea_r10_KeServiceDescriptorTableFilter + 3); // offset to KeServiceDescriptorTableFilter
	return (PSERVICE_DESCRIPTOR_TABLE_FILTER)(lea_r10_KeServiceDescriptorTableFilter + 7 + offset); // (+7 for instruction length) return KeServiceDescriptorTableFilter;
}

/*
* mov rax, 1
* ret
* nop
* nop
* nop
* nop ; just incase of instruction collision
*/
char PatchBytes[] = { 0x48,0xc7 ,0xc0 ,0x01 ,0x00 ,0x00 ,0x00, 0xC3, 0x90, 0x90, 0x90, 0x90 };
void DisableNtosFunctionSanitization(void* ObRegisterCallbacks)
{
	uint8_t* jz_loc_140861B40 = SignatureScanFor((uint8_t*)ObRegisterCallbacks, 0x1000, MmVerifyCallbackFunctionCheckFlags, sizeof(MmVerifyCallbackFunctionCheckFlags) - 1); // used bigger signature
	if (!jz_loc_140861B40)
	{
		KernelPrint("Failed to find signature [2]\n");
		return;
	}
	uint8_t* call_MmVerifyCallbackFunctionCheckFlags = jz_loc_140861B40 + 11;
	uint64_t offset = (0xFFFFFFFF00000000 | *(uint32_t*)(call_MmVerifyCallbackFunctionCheckFlags + 1)); // offset to MmVerifyCallbackFunctionCheckFlags
	void* MmVerifyCallbackFunctionCheckFlags = (call_MmVerifyCallbackFunctionCheckFlags + 5 + offset); // (+5 for instruction length) & also does an overflow jump
	uint64_t cr0 = __readcr0();
	_disable();
	__writecr0(cr0 & ~0x10000ull); // disable write protection
	memcpy(MmVerifyCallbackFunctionCheckFlags, PatchBytes, sizeof(PatchBytes));
	__writecr0(cr0);
	_enable();
}

void* GetSyscallExportFromServiceTable(PSERVICE_DESCRIPTOR_TABLE_FILTER ServiceTable, uint32_t SyscallNumber)
{
	if ((SyscallNumber >> 7) & 0x20)
	{
		// crashing problem for some reason W32pServiceTableFilter isnt paged in the current cr3 not sure if its at all
		return (void*)((uint64_t)ServiceTable->W32pServiceTableFilter + (ServiceTable->W32pServiceTableFilter[SyscallNumber & 0xFFF] >> 4));
	}
	return (void*)((uint64_t)ServiceTable->KiServiceTable + (ServiceTable->KiServiceTable[SyscallNumber & 0xFFF] >> 4));
}

uint64_t ConvertInt32ToSignExtended64(uint32_t Value)
{
	return ((Value & (1 << 31)) ? (uint64_t)Value | 0xFFFFFFFF00000000 : Value);
}

void* GetAddressFromThunk(void* Thunk)
{
	for (uint64_t i = 0; i < 42; i++) // 42 bytes for the max thunk size
	{
		if (((uint8_t*)Thunk)[i] == 0xE8) return (void*)(((uint64_t)Thunk + i + 5) + ConvertInt32ToSignExtended64(*(uint32_t*)((uint64_t)Thunk + i + 1))); // end of instruction + offset = address
	}
	return nullptr;
}


/* not in use because windows uses globals that would require constant updates to obtain or sig scanning
// clone of windows function
void RtlInsertInvertedFunctionTable(PINVERTED_FUNCTION_TABLE InvertedTable, PVOID ImageBase, ULONG SizeOfImage)
{
	ULONG CurrentSize;
	PRUNTIME_FUNCTION FunctionTable;
	ULONG Index = 0;
	ULONG SizeOfTable;

	// this is copied from the windows source code

	KernelPrint("%p\n", InvertedTable);
	if (InvertedTable->CurrentSize == InvertedTable->MaximumSize)
	{
		KernelPrint("Inverted Table size is maxed\n");
		InvertedTable->Overflow = TRUE;
		return;
	}

	CurrentSize = InvertedTable->CurrentSize;
	if (CurrentSize)
	{
		for (Index = 0; Index < CurrentSize; Index++)
		{
			if (ImageBase < InvertedTable->TableEntry[Index].ImageBase)
			{
				// goes in order of base sizes i guess
				break;
			}
		}

		// visualize this in ur head to see why it makes sense (shifts the table to the right)
		if (Index != CurrentSize) {
			RtlMoveMemory(&InvertedTable->TableEntry[Index + 1],
				&InvertedTable->TableEntry[Index],
				(CurrentSize - Index) * sizeof(INVERTED_FUNCTION_TABLE_ENTRY));
		}
	}

	auto DosHeader = (PIMAGE_DOS_HEADER)ImageBase;
	auto NtHeaders = (PIMAGE_NT_HEADERS)((uintptr_t)ImageBase + DosHeader->e_lfanew);
	FunctionTable = (PRUNTIME_FUNCTION)((uintptr_t)ImageBase + NtHeaders->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION].VirtualAddress);
	SizeOfTable = NtHeaders->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION].Size;

	// this is not tested at all
	InvertedTable->TableEntry[Index].FunctionTable = FunctionTable;
	InvertedTable->TableEntry[Index].ImageBase = ImageBase;
	InvertedTable->TableEntry[Index].SizeOfImage = SizeOfImage;
	InvertedTable->TableEntry[Index].SizeOfTable = SizeOfTable;
	InvertedTable->CurrentSize += 1;
	return;
}
*/