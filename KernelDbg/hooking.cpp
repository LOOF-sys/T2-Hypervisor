#include "source.hpp"
#include "functions.hpp"

using NtQueryValueKey_t = NTSTATUS(__stdcall*)(HANDLE KeyHandle, PUNICODE_STRING ValueName, KEY_VALUE_INFORMATION_CLASS KeyValueInformationClass, PVOID KeyValueInformation, ULONG Length, PULONG ResultLength);
using NtOpenProcess_t = NTSTATUS(__stdcall*)(PHANDLE ProcessHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes, PCLIENT_ID ClientId);
using NtQueryInformationProcess_t = NTSTATUS(__stdcall*)(HANDLE ProcessHandle, PROCESSINFOCLASS ProcessInformationClass, PVOID ProcessInformation, ULONG ProcessInformationLength, PULONG ReturnLength);
using NtSystemDebugControl_t = NTSTATUS(__stdcall*)(SYSDBG_COMMAND Command, PVOID InputBuffer, ULONG InputBufferLength, PVOID  OutputBuffer, ULONG OutputBufferLength, PULONG ReturnLength);
using NtSetInformationThread_t = NTSTATUS(__stdcall*)(HANDLE ThreadHandle, THREADINFOCLASS ThreadInformationClass, PVOID ThreadInformation, ULONG ThreadInformationLength);
using NtSetContextThread_t = NTSTATUS(__stdcall*)(HANDLE Thread, PCONTEXT Context);
using NtGetContextThread_t = NTSTATUS(__stdcall*)(HANDLE Thread, PCONTEXT Context);
using NtUserFindWindowEx_t = NTSTATUS(__stdcall*)(HWND ParentWindow, HWND WindowChildAfter, LPCSTR WindowClass, LPCSTR WindowName);
using NtUserEnumDisplayDevices_t = NTSTATUS(__stdcall*)(UNICODE_STRING* DisplayDeviceName, DWORD iDevNum, int Unk1, DWORD dwFlags);
using NtUserDisplayConfigGetDeviceInfo_t = NTSTATUS(__stdcall*)(void* requestPacket);
using CmOpenKey_t = NTSTATUS(__stdcall*)(PHANDLE KeyHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes, ULONG OpenOptions, int* Unk1); // Unk1 = stack variable
using NtOpenKeyEx_t = NTSTATUS(__stdcall*)(PHANDLE KeyHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes, ULONG OpenOptions);
using NtOpenKey_t = NTSTATUS(__stdcall*)(PHANDLE KeyHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes);
using NtQuerySystemInformation_t = NTSTATUS(__stdcall*)(SYSTEM_INFORMATION_CLASS SystemInformationClass, PVOID  SystemInformation, ULONG SystemInformationLength, PULONG ReturnLength);
using NtCreateFile_t = NTSTATUS(__stdcall*)(PHANDLE FileHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes, PIO_STATUS_BLOCK IoStatusBlock, PLARGE_INTEGER AllocationSize, ULONG FileAttributes, ULONG ShareAccess, ULONG CreateDisposition, ULONG CreateOptions, PVOID EaBuffer, ULONG EaLength);
using NtWriteFile_t = NTSTATUS(__stdcall*)(HANDLE FileHandle, HANDLE Event, PIO_APC_ROUTINE ApcRoutine, PVOID ApcContext, PIO_STATUS_BLOCK IoStatusBlock, PVOID Buffer, ULONG Length, PLARGE_INTEGER ByteOffset, PULONG Key);
using NtLockVirtualMemory_t = NTSTATUS(__stdcall*)(HANDLE ProcessHandle, PVOID* BaseAddress, PSIZE_T NumberOfBytesToLock, ULONG MapType);
using NtUnlockVirtualMemory_t = NTSTATUS(__stdcall*)(HANDLE ProcessHandle, PVOID* BaseAddress, PSIZE_T NumberOfBytesToUnlock, ULONG MapType);
using NtQueryInformationThread_t = NTSTATUS(__stdcall*)(HANDLE ThreadHandle, THREADINFOCLASS ThreadInformationClass, PVOID ThreadInformation, ULONG ThreadInformationLength, PULONG ReturnLength);

NtLockVirtualMemory_t _NtLockVirtualMemory;
NtUnlockVirtualMemory_t _NtUnlockVirtualMemory;
NTSTATUS __stdcall NtLockVirtualMemory(HANDLE ProcessHandle, PVOID* BaseAddress, PSIZE_T NumberOfBytesToLock, ULONG MapType) {return _NtLockVirtualMemory(ProcessHandle, BaseAddress, NumberOfBytesToLock, MapType);}
NTSTATUS __stdcall NtUnlockVirtualMemory(HANDLE ProcessHandle, PVOID* BaseAddress, PSIZE_T NumberOfBytesToLock, ULONG MapType) { return _NtUnlockVirtualMemory(ProcessHandle, BaseAddress, NumberOfBytesToLock, MapType); }

struct ExitRoutine_t
{
	char Push1 = 0x68;
	char Push1Immediate[4] = { (char)0x00, (char)0x00, (char)0x00, (char)0x00 }; // push nothing to add an 8 byte empty slot
	char MovRsp1[3] = { (char)0xc7, (char)0x04 ,(char)0x24 };
	char LowerReturnAddress[4] = {(char)0x00, (char)0x00, (char)0x00, (char)0x00};
	char MovRsp2[4] = { (char)0xc7, (char)0x44, (char)0x24, (char)0x04 };
	char UpperReturnAddress[4] = { (char)0x00, (char)0x00, (char)0x00, (char)0x00 };
	char Ret = (char)0xC3;
};

struct HookShellcode
{
	char MovRax[2] = { (char)0x48, (char)0xB8 };
	char RaxImmediate[8] = { (char)0x00, (char)0x00, (char)0x00, (char)0x00, (char)0x00, (char)0x00, (char)0x00, (char)0x00 };
	char JumpRax[2] = { (char)0xFF, (char)0xE0};
};

void* CreateTrampoline(PBYTE Instructions, uint64_t Length, void* ReturnAddress)
{ 
	// bytes 4-11 are marked as ReturnAddress
	ExitRoutine_t ExitRoutine = {};
	void* TrampolineAddress = AllocateMemory(Length + sizeof(ExitRoutine));
	memcpy(TrampolineAddress, Instructions, Length);
	uint64_t Value = ((uint64_t)ReturnAddress) & 0xFFFFFFFF;
	memcpy(&ExitRoutine.LowerReturnAddress, &Value, sizeof(ExitRoutine.LowerReturnAddress));
	Value = ((uint64_t)ReturnAddress >> 32);
	memcpy(&ExitRoutine.UpperReturnAddress, &Value, sizeof(ExitRoutine.UpperReturnAddress));
	memcpy((void*)((uint64_t)TrampolineAddress + Length), &ExitRoutine, sizeof(ExitRoutine));
	return TrampolineAddress;
}

void CreateHook(void* Address, void* Detour, void** Trampoline, PBYTE Instructions, uint64_t InstrLength)
{
	HookShellcode Shellcode = {};
	uint64_t Value = (uint64_t)Detour;
	memcpy(&Shellcode.RaxImmediate, &Value, sizeof(Shellcode.RaxImmediate));
	*Trampoline = CreateTrampoline(Instructions, InstrLength, (void*)((uint64_t)Address + InstrLength));
	uint64_t cr0 = __readcr0();
	_disable();
	__writecr0(cr0 & ~0x10000ull); // disable write protection
	memcpy(Address, &Shellcode, sizeof(Shellcode));
	__writecr0(cr0);
	_enable();
}

/* Targets
* NtWriteFile // ntoskrnl.sys + 0x5EB010 [hooked]
* NtCreateFile // ntoskrnl.sys + 0x616A10 [hooked]
* NtQueryValueKey // ntoskrnl.sys + 0x623AA0 [hooked]
* NtOpenProcess // ntoskrnl.sys + 0x6D79B0 [hooked]
* NtQueryInformationProcess // ntoskrnl.sys + 0x6570F0 [hooked]
* NtQuerySystemInformation // ntoskrnl.sys + 0x5EE3E0 [hooked]
* NtSystemDebugControl // ntoskrnl.sys + 0x7D1F90 [hooked]
* NtSetInformationThread // ntoskrnl.sys + 0x619B90 [hooked]
* NtSetContextThread // ntoskrnl.sys + 0x90E180 [hooked]
* NtGetContextThread // ntoskrnl.sys + 0x6FF130 [hooked]
* NtUserFindWindowEx // win32k.sys + 0x59C0
* NtUserEnumDisplayDevices // win32k.sys + 0xE600
* NtUserDisplayConfigGetDeviceInfo (probably idk for sure) // win32k.sys + 0xE5A8
* 
*/
uint64_t NtQueryValueKey_offset = 0x623AA0;
uint64_t NtOpenProcess_offset = 0x6D79B0;
uint64_t NtQueryInformationProcess_offset = 0x6570F0;
uint64_t NtSystemDebugControl_offset = 0x7D1F90;
uint64_t NtSetInformationThread_offset = 0x619B90;
uint64_t NtSetContextThread_offset = 0x90E180;
uint64_t NtGetContextThread_offset = 0x6FF130;
uint64_t NtUserFindWindowEx_offset = 0x59C0;
uint64_t NtUserEnumDisplayDevices_offset = 0xE600;
uint64_t NtUserDisplayConfigGetDeviceInfo_offset = 0xE5A8;
uint64_t CmOpenKey_offset = 0x628A00;
uint64_t NtOpenKey_offset = 0x6D9FE0;
uint64_t NtOpenKeyEx_offset = 0x6289E0;
uint64_t NtQuerySystemInformation_offset = 0x5EE3E0;
uint64_t NtCreateFile_offset = 0x616A10;
uint64_t NtWriteFile_offset = 0x5EB010;
uint64_t NtLockVirtualMemory_offset = 0x2DDCE0;
uint64_t NtUnlockVirtualMemory_offset = 0x277A10;

char NtQueryValueKeyBytes[] = { 0x40, 0x53, 0x56, 0x57, 0x41, 0x54,0x41, 0x55, 0x41, 0x56, 0x41, 0x57 };
char NtOpenProcessBytes[] = { 0x48,0x83,0xec, 0x38, 0x65,0x48,0x8b,0x04,0x25,0x88,0x01,0x00,0x00 };
char NtQueryInformationProcessBytes[] = { 0x40, 0x53, 0x56, 0x57, 0x41, 0x54,0x41, 0x55, 0x41, 0x56, 0x41, 0x57 };
char NtSystemDebugControlBytes[] = { 0x4c,0x8b,0xdc,0x4d,0x89,0x4b,0x20,0x45,0x89,0x43,0x18,0x49,0x89,0x53,0x10 };
char NtSetInformationThreadBytes[] = { 0x40, 0x53, 0x56, 0x57, 0x41, 0x54,0x41, 0x55, 0x41, 0x56, 0x41, 0x57 };
char NtSetContextThreadBytes[] = { 0x4c,0x8b,0xdc,0x49,0x89,0x5b,0x18,0x55,0x56,0x57,0x48,0x83,0xec,0x60 };
char NtGetContextThreadBytes[] = { 0x4c,0x8b,0xdc,0x49,0x89,0x5b,0x08,0x49,0x89,0x6b,0x10,0x49,0x89,0x73,0x20 };
char NtUserFindWindowExBytes[] = { 0x48,0x83,0xec,0x38,0x48,0x8b,0x05,0x5d,0x05,0x06,0x00,0x48,0x85,0xc0 };
char NtUserEnumDisplayDevicesBytes[] = { 0x48,0x83,0xec,0x38,0x48,0x8b,0x05,0x6d,0x91,0x05,0x00,0x48,0x85,0xc0 };
char NtUserDisplayConfigGetDeviceInfoBytes[] = { 0x48,0x83,0xec,0x28,0x48,0x8b,0x05,0xb5,0x91,0x05,0x00,0x48,0x85,0xc0 };
char CmOpenKeyBytes[] = { 0x40, 0x53, 0x56, 0x57, 0x41, 0x54,0x41, 0x55, 0x41, 0x56, 0x41, 0x57 };
char NtOpenKeyBytes[] = { 0x48,0x83,0xec,0x38,0x48,0x83,0x64,0x24,0x20,0x00,0x45,0x33,0xc9 };
char NtOpenKeyExBytes[] = { 0x48,0x83,0xec,0x38,0x48,0x83,0x64,0x24,0x20,0x00,0xe8,0x11,0x00,0x00,0x00 };
char NtQuerySystemInformationBytes[] = {0x40,0x53,0x48,0x83,0xec,0x30,0x45,0x33,0xd2,0x45,0x8b,0xd8};
char NtCreateFileBytes[] = { 0x48,0x81,0xec,0x88,0x00,0x00,0x00, 0x33, 0xc0  ,0x48,0x89,0x44,0x24,0x78 };
char NtWriteFileBytes[] = { 0x4c,0x89,0x4c,0x24,0x20,0x4c,0x89,0x44,0x24,0x18,0x48,0x89,0x54,0x24,0x10 };
char NtQueryInformationThreadBytes[] = { 0x40, 0x53, 0x56, 0x57, 0x41, 0x54,0x41, 0x55, 0x41, 0x56, 0x41, 0x57 };
/*
*/

NtQueryValueKey_t NtQueryValueKeyTrampoline;
NTSTATUS NtQueryValueKeyHook(HANDLE KeyHandle, PUNICODE_STRING ValueName, KEY_VALUE_INFORMATION_CLASS KeyValueInformationClass, PVOID KeyValueInformation, ULONG Length, PULONG ResultLength)
{
	NTSTATUS Code = NtQueryValueKeyTrampoline(KeyHandle, ValueName, KeyValueInformationClass, KeyValueInformation, Length, ResultLength);
	if (!NT_SUCCESS(Code) || !KeyValueInformation) return Code;

	// convert info structure
	wchar_t* data = nullptr;
	uint32_t length = 0;
	if (KeyValueInformationClass == KeyValuePartialInformation || KeyValueInformationClass == KeyValuePartialInformationAlign64)
	{
		data = (wchar_t*)&((PKEY_VALUE_PARTIAL_INFORMATION)(KeyValueInformation))->Data; // registery is stored as wchar_t
		length = ((PKEY_VALUE_PARTIAL_INFORMATION)(KeyValueInformation))->DataLength;
	}
	else return Code;

	// so far this function does not crash at all so were not adding page checks yet

	if (length >= sizeof(L"INTEL  - 6040000") - 2 && !memcmp(data, L"INTEL  - 6040000", sizeof(L"INTEL  - 6040000") - 2))
	{
		memcpy(data, L"ALASKA - 1072009", sizeof(L"ALASKA - 1072009") - 2);
	}

	// check for vmware
	if ((length >= sizeof(L"VMware, Inc.") - 2) && !memcmp(data, L"VMware, Inc.", sizeof(L"VMware, Inc.") - 2))
	{
		memcpy(data, L"GenuineIntel", sizeof(L"GenuineIntel") - 2);
	}

	if (length >= sizeof(L"VMware, Inc.") - 2)
	{
		wchar_t* result = swstrstr(data, (wchar_t*)L"VMware, Inc.", (length / 2));
		if (result)
		{
			memcpy(result, L"GenuineIntel", sizeof(L"GenuineIntel") - 2);
		}
	}

	if ((length >= sizeof(L"VMware") - 2) && !memcmp(data, L"VMware", sizeof(L"VMware") - 2))
	{
		memcpy(data, L"IntelX", sizeof(L"IntelX") - 2);
	}

	if ((length >= sizeof(L"VMW201") - 2) && !memcmp(data, L"VMW201", sizeof(L"VMW201") - 2))
	{
		memset(data, 0, length);
		uint64_t size = (sizeof(L"1.20") - 2 > length ? length : sizeof(L"1.20") - 2);
		memcpy(data, L"1.20", size);
	}

	if (length >= sizeof(L"VMware") - 2)
	{
		wchar_t* result = swstrstr(data, (wchar_t*)L"VMware", (length / 2));
		if (result)
		{
			memcpy(result, L"IntelX", sizeof(L"IntelX") - 2);
		}
	}

	if (length >= sizeof(L"VMW201.00V.21805430.B64.2305221830") - 2)
	{
		wchar_t* result = swstrstr(data, (wchar_t*)L"VMW201.00V.21805430.B64.2305221830", (length / 2));
		if (result)
		{
			wmemset(result, 0x20, (sizeof(L"VMW201.00V.21805430.B64.2305221830") - 2) / 2);
			uint64_t size = sizeof(L"1.20") - 2;
			memcpy(result, L"1.20", size);
		}
	}
	return Code;
}

CmOpenKey_t CmOpenKeyTrampoline;
NTSTATUS CmOpenKeyHook(PHANDLE KeyHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes, ULONG OpenOptions, int* Unk1)
{
	// retrieve the information to modify it post-retrieval
	NTSTATUS Code = CmOpenKeyTrampoline(KeyHandle, DesiredAccess, ObjectAttributes, OpenOptions, Unk1);

	// check if string is small enough to match up with anything blacklisted
	if (!NT_SUCCESS(Code) || !ObjectAttributes->ObjectName || !MmIsAddressValid(ObjectAttributes->ObjectName) || !ObjectAttributes->ObjectName->Length) return Code;

	// get length before anything
	uint16_t Length = ObjectAttributes->ObjectName->MaximumLength;

	// lock the pages in memory to prevent a crash
	PMDL Mdl = {};
	auto KeyPath = (wchar_t*)LockPagesAndCreateMapping(&Mdl, ObjectAttributes->ObjectName->Buffer, Length);
	if (!KeyPath) return Code;

	// check for port debugging string checks
	if (Length >= sizeof(L"SystemStartOptions") - 2 && !memcmp(KeyPath, L"SystemStartOptions", sizeof(L"SystemStartOptions") - 2))
	{
		ZwClose(*KeyHandle);
		UnlockAndFreeMappedPages(Mdl, KeyPath);
		return STATUS_OBJECT_NAME_NOT_FOUND;
	}

	wchar_t* string_find = swstrstr(KeyPath, (wchar_t*)L"SystemStartOptions", Length / sizeof(wchar_t));
	if (string_find)
	{
		ZwClose(*KeyHandle);
		UnlockAndFreeMappedPages(Mdl, KeyPath);
		return STATUS_OBJECT_NAME_NOT_FOUND;
	}

	// check for test mode string checks
	if (Length >= sizeof(L"TestMode") - 2 && !memcmp(KeyPath, L"TestMode", sizeof(L"TestMode") - 2))
	{
		ZwClose(*KeyHandle);
		UnlockAndFreeMappedPages(Mdl, KeyPath);
		return STATUS_OBJECT_NAME_NOT_FOUND;
	}

	string_find = swstrstr(KeyPath, (wchar_t*)L"TestMode", Length / sizeof(wchar_t));
	if (string_find)
	{
		ZwClose(*KeyHandle);
		UnlockAndFreeMappedPages(Mdl, KeyPath);
		return STATUS_OBJECT_NAME_NOT_FOUND;
	}

	UnlockAndFreeMappedPages(Mdl, KeyPath);
	return Code;
}

NtQuerySystemInformation_t NtQuerySystemInformationTrampoline;
NTSTATUS NtQuerySystemInformationHook(SYSTEM_INFORMATION_CLASS SystemInformationClass, PVOID SystemInformation, ULONG SystemInformationLength, PULONG ReturnLength)
{
	NTSTATUS Code = NtQuerySystemInformationTrampoline(SystemInformationClass, SystemInformation, SystemInformationLength, ReturnLength);
	if (!NT_SUCCESS(Code)) return Code;
	if (SystemInformationClass == SystemKernelDebuggerInformation)
	{
		auto Info = (PSYSTEM_KERNEL_DEBUGGER_INFORMATION)SystemInformation;
		Info->DebuggerEnabled = false;
		Info->DebuggerNotPresent = false;
		return Code;
	}
	if (SystemInformationClass == SystemKernelDebuggerInformationEx)
	{
		auto Info = (PSYSTEM_KERNEL_DEBUGGER_INFORMATION_EX)SystemInformation;
		Info->DebuggerAllowed = false;
		Info->DebuggerEnabled = false;
		Info->DebuggerPresent = false;
		return Code;
	}
	return Code;
}

NtQueryInformationProcess_t NtQueryInformationProcessTrampoline;
NTSTATUS NtQueryInformationProcessHook(HANDLE ProcessHandle, PROCESSINFOCLASS ProcessInformationClass, PVOID ProcessInformation, ULONG ProcessInformationLength, PULONG ReturnLength)
{
	NTSTATUS Code = NtQueryInformationProcessTrampoline(ProcessHandle, ProcessInformationClass, ProcessInformation, ProcessInformationLength, ReturnLength);
	if (!NT_SUCCESS(Code)) return Code;
	if (ProcessInformationClass == ProcessDebugObjectHandle)
	{
		*(uint64_t*)ProcessInformation = 0;
		return Code;
	}
	if (ProcessInformationClass == ProcessDebugPort)
	{
		*(uint64_t*)ProcessInformation = 0;
		return Code;
	}
	if (ProcessInformationClass == ProcessDebugFlags)
	{
		*(uint32_t*)ProcessInformation = 1; // (debugflags & 2) == 0
		return Code;
	}
	return Code;
}

uint16_t eProtectedProcessIds = 0;
uint64_t* ProtectedProcessIds = {};
NtOpenProcess_t NtOpenProcessTrampoline;
NTSTATUS NtOpenProcessHook(PHANDLE ProcessHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes, PCLIENT_ID ClientId)
{
	PMDL Mdl = {};
	auto VirtualAddress = (PCLIENT_ID)LockPagesAndCreateMapping(&Mdl, ClientId, sizeof(CLIENT_ID));
	if (!VirtualAddress) return NtOpenProcessTrampoline(ProcessHandle, DesiredAccess, ObjectAttributes, ClientId);
	for (uint64_t i = 0; i < eProtectedProcessIds; i++) if ((uint64_t)VirtualAddress->UniqueProcess == ProtectedProcessIds[i])
	{
		UnlockAndFreeMappedPages(Mdl, VirtualAddress);
		return STATUS_ACCESS_DENIED;
	}
	UnlockAndFreeMappedPages(Mdl, VirtualAddress);
	return NtOpenProcessTrampoline(ProcessHandle, DesiredAccess, ObjectAttributes, ClientId);
}

NtSetContextThread_t NtSetContextThreadTrampoline;
NTSTATUS NtSetContextThreadHook(HANDLE Thread, PCONTEXT Context)
{
	/*
	if (MmIsAddressValid(Context))
	{
		// lock the pages in memory and prevent a crash
		PMDL Mdl = {};
		void* VirtualAddress = LockPagesAndCreateMapping(&Mdl, Context, sizeof(CONTEXT));
		if (!VirtualAddress) goto error;
		Context = (PCONTEXT)VirtualAddress;

		// done to circumvent the CPL check when using KM functions to allow kernel buffers
		PKTHREAD KThread = KeGetCurrentThread();
		uint8_t PreviousMode = *(uint8_t*)((uint64_t)KThread + 0x232);
		*(uint8_t*)((uint64_t)KThread + 0x232) = KernelMode; // Thread->PreviousMode = KernelMode
		
		// prevents detection from writing into usermode buffers
		CONTEXT ContextClone = {};
		memcpy(&ContextClone, Context, sizeof(CONTEXT));
		ContextClone.ContextFlags &= ~0x10ul; // remove debug flag
		ContextClone.Dr0 = 0; // doesnt matter what value is set it will always be zero
		ContextClone.Dr1 = 0;
		ContextClone.Dr2 = 0;
		ContextClone.Dr3 = 0;
		ContextClone.Dr6 = 0;
		ContextClone.Dr7 = 0;

		// return and revert the CPL
		UnlockAndFreeMappedPages(Mdl, Context);
		NTSTATUS Code = NtSetContextThreadTrampoline(Thread, &ContextClone);
		*(uint8_t*)((uint64_t)KThread + 0x232) = PreviousMode; // Thread->PreviousMode = previous CPL
		return Code;
	}
	error:
	*/
	
	return NtSetContextThreadTrampoline(Thread, Context);
}

NtGetContextThread_t NtGetContextThreadTrampoline;
NTSTATUS NtGetContextThreadHook(HANDLE Thread, PCONTEXT Context)
{
	// get results before modifying them
	NTSTATUS Code = NtGetContextThreadTrampoline(Thread, Context);
	if (!NT_SUCCESS(Code)) return Code;

	// lock the pages in memory to prevent a crash
	PMDL Mdl = {};
	Context = (PCONTEXT)LockPagesAndCreateMapping(&Mdl, Context, sizeof(CONTEXT));
	if (!Context) return Code;
	if (Context->ContextFlags & 0x10) // querying debug flags
	{
		Context->Dr0 = 0; // from usermode the process thats being debugged as a whole no threads in that process can change each others debug registers (preventing debug register logic checks)
		Context->Dr1 = 0;
		Context->Dr2 = 0;
		Context->Dr3 = 0;
		Context->Dr6 = 0;
		Context->Dr7 = 0;
	}
	UnlockAndFreeMappedPages(Mdl, Context);
	return Code;
}

// ThreadHideFromDebugger Threads
PETHREAD* THFDThreads = {};
uint16_t THFDNext = 0;
NtQueryInformationThread_t NtQueryInformationThreadTrampoline;
NTSTATUS NtQueryInformationThreadHook(HANDLE ThreadHandle, THREADINFOCLASS ThreadInformationClass, PVOID ThreadInformation, ULONG ThreadInformationLength, PULONG ReturnLength)
{
	NTSTATUS Code = NtQueryInformationThreadTrampoline(ThreadHandle, ThreadInformationClass, ThreadInformation, ThreadInformationLength, ReturnLength);
	if (!NT_SUCCESS(Code)) return Code; // invalid handles shouldnt pass
	if (ThreadInformationClass == ThreadHideFromDebugger)
	{
		PETHREAD Thread = {};
		NTSTATUS status = ObReferenceObjectByHandle(ThreadHandle, GENERIC_ALL, *PsThreadType, KernelMode, (void**)&Thread, NULL);
		if (!NT_SUCCESS(status))
		{
			KernelPrint("Somehow failed with code %lu\n", status);
			return Code;
		}
		ObfDereferenceObject(Thread);
		for (uint64_t i = 0; i < THFDNext; i++)
		{
			if (Thread == THFDThreads[i])
			{
				if (*(uint64_t*)((uint64_t)Thread + ETHREAD_FLAGS) & 4) *(bool*)ThreadInformation = true; // thread is definitely hidden
				break;
			}
		}
	}
	return Code;
}

NtSetInformationThread_t NtSetInformationThreadTrampoline;
NTSTATUS NtSetInformationThreadHook(HANDLE ThreadHandle, THREADINFOCLASS ThreadInformationClass, PVOID ThreadInformation, ULONG ThreadInformationLength)
{
	if (ThreadInformationClass == ThreadHideFromDebugger && !ThreadInformationLength)
	{
		PETHREAD Thread = {};
		if (!NT_SUCCESS(ObReferenceObjectByHandle(ThreadHandle, GENERIC_ALL, *PsThreadType, KernelMode, (void**)&Thread, NULL))) return STATUS_INVALID_HANDLE;
		ObfDereferenceObject(Thread);
		THFDThreads[THFDNext] = Thread;
		++THFDNext;
		return STATUS_SUCCESS;
	}
	/*
	if (ThreadInformationClass == ThreadWow64Context && ThreadInformation && ThreadInformationLength == sizeof(WOW64_CONTEXT) && MmIsAddressValid(ThreadInformation))
	{
		// lock the pages in memory to prevent a crash
		PMDL Mdl = {};
		void* VirtualAddress = LockPagesAndCreateMapping(&Mdl, ThreadInformation, ThreadInformationLength);
		if (!VirtualAddress) goto error;
		ThreadInformation = VirtualAddress;

		// create a kernel stack buffer to avoid read/write page faults on the pages (even though they are locked)
		WOW64_CONTEXT Context = {};
		memcpy(&Context, ThreadInformation, sizeof(WOW64_CONTEXT));
		UnlockAndFreeMappedPages(Mdl, ThreadInformation);
		Context.ContextFlags &= ~(0x10ul);
		Context.Dr0 = 0;
		Context.Dr1 = 0;
		Context.Dr2 = 0;
		Context.Dr3 = 0;
		Context.Dr6 = 0;
		Context.Dr7 = 0;

		// change the execution mode to kernel mode then back to usermode to allow the kernel buffer to pass
		PKTHREAD KThread = KeGetCurrentThread();
		uint8_t PreviousMode = *(uint8_t*)((uint64_t)KThread + 0x232);
		*(uint8_t*)((uint64_t)KThread + 0x232) = KernelMode; // Thread->PreviousMode = KernelMode
		NTSTATUS Code = NtSetInformationThreadTrampoline(ThreadHandle, ThreadInformationClass, &Context, ThreadInformationLength);
		*(uint8_t*)((uint64_t)KThread + 0x232) = PreviousMode; // Thread->PreviousMode = PreviousMode
		return Code;
	}
	*/
	return NtSetInformationThreadTrampoline(ThreadHandle, ThreadInformationClass, ThreadInformation, ThreadInformationLength);
}


uint16_t BlindedProcessNext = 0;
uint64_t* BlindedProcesses = {};
NtSystemDebugControl_t NtSystemDebugControlTrampoline;
NTSTATUS NtSystemDebugControlHook(SYSDBG_COMMAND Command, PVOID InputBuffer, ULONG InputBufferLength, PVOID OutputBuffer, ULONG OutputBufferLength, PULONG ReturnLength)
{
	auto ProcessId = (uint64_t)PsGetCurrentProcessId();
	if (Command != SysDbgGetTriageDump && Command != SysDbgGetLiveKernelDump) for (uint64_t i = 0; i < BlindedProcessNext; i++) if (ProcessId == BlindedProcesses[i]) return STATUS_DEBUGGER_INACTIVE;
	return NtSystemDebugControlTrampoline(Command, InputBuffer, InputBufferLength, OutputBuffer, OutputBufferLength, ReturnLength);
}

// not in use currently
NtCreateFile_t NtCreateFileTrampoline;
NTSTATUS NtCreateFileHook(PHANDLE FileHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes, PIO_STATUS_BLOCK IoStatusBlock, PLARGE_INTEGER AllocationSize, ULONG FileAttributes, ULONG ShareAccess, ULONG CreateDisposition, ULONG CreateOptions, PVOID EaBuffer, ULONG EaLength)
{
	return NtCreateFileTrampoline(FileHandle, DesiredAccess, ObjectAttributes, IoStatusBlock, AllocationSize, FileAttributes, ShareAccess, CreateDisposition, CreateOptions, EaBuffer, EaLength);
}

NtWriteFile_t NtWriteFileTrampoline;
NTSTATUS NtWriteFileHook(HANDLE FileHandle, HANDLE Event, PIO_APC_ROUTINE ApcRoutine, PVOID ApcContext, PIO_STATUS_BLOCK IoStatusBlock, PVOID Buffer, ULONG Length, PLARGE_INTEGER ByteOffset, PULONG Key)
{
	if (FileHandle == (void*)0x4556495244474244 && Buffer && Length > 0 && MmIsAddressValid(Buffer)) // "DBGDRIVE"
	{
		auto operation = (uint64_t)Event;
		if (operation == BlindProcessFromDebugger || operation == SpoofProcessHandle)
		{
			PEPROCESS Process = GetProcessByName((LPCSTR)Buffer);
			if (!Process) return 0xA00; // error code: no process found
			//KernelPrint("Threads: %lu\n", *(uint32_t*)((uint64_t)Process + PEPROCESS_ACTIVE_THREADS));

			if (operation == SpoofProcessHandle)
			{
				ProtectedProcessIds[eProtectedProcessIds] = *(uint64_t*)((uint64_t)Process + PEPROCESS_PROCESS_ID);
				++eProtectedProcessIds;
				return STATUS_SUCCESS;
			}

			BlindedProcesses[BlindedProcessNext] = *(uint64_t*)((uint64_t)Process + PEPROCESS_PROCESS_ID);
			++BlindedProcessNext;

			// EPROCESS->ThreadListHead
			PLIST_ENTRY ThreadList = ((PLIST_ENTRY)((uint64_t)Process + PEPROCESS_THREAD_LIST_HEAD));

			// Linked lists loop back to the first so List->Flink == Head == Final result
			PLIST_ENTRY HeadEntry = ThreadList;

			// TheadListHead->Flink - offsetof(ETHREAD, ThreadListEntry)
			PETHREAD Thread = (PETHREAD)((uint64_t)ThreadList->Flink - ETHREAD_THREAD_LIST_ENTRY); // threads are ETHREAD structure
			while (ThreadList->Flink && ThreadList->Flink != HeadEntry)
			{
				//KernelPrint("Thread Id: %lu\n", *(uint32_t*)((uint64_t)Thread + ETHREAD_CID_THREAD_ID));

				// Thread->Flags &= ~0x4ul // disables ThreadHideFromDebugger
				*(uint32_t*)((uint64_t)Thread + ETHREAD_FLAGS) &= ~(4ul); // disables ThreadHideFromDebugger
				ThreadList = ThreadList->Flink;

				// Thread = ThreadList - offsetof(ETHREAD, ThreadListEntry)
				Thread = (PETHREAD)((uint64_t)ThreadList - ETHREAD_THREAD_LIST_ENTRY);
			}
			return STATUS_SUCCESS;
		}
		else
		{
			// failed operation check throw invalid handle
			return STATUS_INVALID_HANDLE;
		}
	}
	return NtWriteFileTrampoline(FileHandle, Event, ApcRoutine, ApcContext, IoStatusBlock, Buffer, Length, ByteOffset, Key);
}

// no dynamic hooks because that's reserved for private projects
bool Hooking_CreateAllHooks()
{
	uint64_t ntoskrnl_size = 0;
	auto ntoskrnl = (uint64_t)GetDriverBaseAddress("\\SystemRoot\\system32\\ntoskrnl.exe", &ntoskrnl_size);
	if (!ntoskrnl)
	{
		KernelPrint("Failed to get ntoskrnl\n");
		return false;
	}

	uint64_t win32k_size = 0;
	auto win32k = (uint64_t)GetDriverBaseAddress("\\SystemRoot\\System32\\win32k.sys", &win32k_size);
	if (!win32k)
	{
		KernelPrint("Failed to get win32k\n");
		return false;
	}

	ProtectedProcessIds = (uint64_t*)ExAllocatePool(NonPagedPool, 0x3000);
	if (!ProtectedProcessIds)
	{
		KernelPrint("Failed to allocate protected processes array\n");
		return false;
	}

	BlindedProcesses = (uint64_t*)ExAllocatePool(NonPagedPool, 0x3000);
	if (!BlindedProcesses)
	{
		KernelPrint("Failed to allocate blind processes array\n");
		return false;
	}

	auto NtQueryValueKey = (NtQueryValueKey_t)(ntoskrnl + NtQueryValueKey_offset);
	auto NtOpenProcess = (NtOpenProcess_t)GetSystemExport((void*)ntoskrnl, "NtOpenProcess");
	auto NtQueryInformationProcess = (NtQueryInformationProcess_t)GetSystemExport((void*)ntoskrnl, "NtQueryInformationProcess");
	auto NtSystemDebugControl = (NtSystemDebugControl_t)(ntoskrnl + NtSystemDebugControl_offset);
	auto NtSetInformationThread = (NtSetInformationThread_t)GetSystemExport((void*)ntoskrnl, "NtSetInformationThread");
	auto NtSetContextThread = (NtSetContextThread_t)(ntoskrnl + NtSetContextThread_offset);
	auto NtGetContextThread = (NtGetContextThread_t)(ntoskrnl + NtGetContextThread_offset);
	auto NtUserFindWindowEx = (NtUserFindWindowEx_t)(win32k + NtUserFindWindowEx_offset);
	auto NtUserEnumDisplayDevices = (NtUserEnumDisplayDevices_t)(win32k + NtUserEnumDisplayDevices_offset);
	auto NtUserDisplayConfigGetDeviceInfo = (NtUserDisplayConfigGetDeviceInfo_t)(win32k + NtUserDisplayConfigGetDeviceInfo_offset);
	auto CmOpenKey = (CmOpenKey_t)(ntoskrnl + CmOpenKey_offset);
	auto NtOpenKey = (NtOpenKey_t)(ntoskrnl + NtOpenKey_offset);
	auto NtOpenKeyEx = (NtOpenKeyEx_t)(ntoskrnl + NtOpenKeyEx_offset);
	auto NtQuerySystemInformation = (NtQuerySystemInformation_t)(GetSystemExport((void*)ntoskrnl, "NtQuerySystemInformation"));
	auto NtCreateFile = (NtCreateFile_t)(GetSystemExport((void*)ntoskrnl, "NtCreateFile"));
	auto NtWriteFile = (NtWriteFile_t)(GetSystemExport((void*)ntoskrnl, "NtWriteFile"));
	auto NtQueryInformationThread = (NtQueryInformationThread_t)(GetSystemExport((void*)ntoskrnl, "NtQueryInformationThread"));
	_NtLockVirtualMemory = (NtLockVirtualMemory_t)(ntoskrnl + NtLockVirtualMemory_offset);
	_NtUnlockVirtualMemory = (NtUnlockVirtualMemory_t)(ntoskrnl + NtUnlockVirtualMemory_offset);
	CreateHook(NtQueryValueKey, (void*)NtQueryValueKeyHook, (void**)&NtQueryValueKeyTrampoline, (PBYTE)NtQueryValueKeyBytes, sizeof(NtQueryValueKeyBytes));
	CreateHook(CmOpenKey, (void*)CmOpenKeyHook, (void**)&CmOpenKeyTrampoline, (PBYTE)CmOpenKeyBytes, sizeof(CmOpenKeyBytes));
	CreateHook(NtQuerySystemInformation, (void*)NtQuerySystemInformationHook, (void**)&NtQuerySystemInformationTrampoline, (PBYTE)NtQuerySystemInformationBytes, sizeof(NtQuerySystemInformationBytes));
	CreateHook(NtOpenProcess, (void*)NtOpenProcessHook, (void**)&NtOpenProcessTrampoline, (PBYTE)NtOpenProcessBytes, sizeof(NtOpenProcessBytes));
	CreateHook(NtSetInformationThread, (void*)NtSetInformationThreadHook, (void**)&NtSetInformationThreadTrampoline, (PBYTE)NtSetInformationThreadBytes, sizeof(NtSetInformationThreadBytes));
	CreateHook(NtQueryInformationProcess, (void*)NtQueryInformationProcessHook, (void**)&NtQueryInformationProcessTrampoline, (PBYTE)NtQueryInformationProcessBytes, sizeof(NtQueryInformationProcessBytes));
	CreateHook(NtSetContextThread, (void*)NtSetContextThreadHook, (void**)&NtSetContextThreadTrampoline, (PBYTE)NtSetContextThreadBytes, sizeof(NtSetContextThreadBytes));
	CreateHook(NtSystemDebugControl, (void*)NtSystemDebugControlHook, (void**)&NtSystemDebugControlTrampoline, (PBYTE)NtSystemDebugControlBytes, sizeof(NtSystemDebugControlBytes));
	//CreateHook(NtCreateFile, (void*)NtCreateFileHook, (void**)&NtCreateFileTrampoline, (PBYTE)NtCreateFileBytes, sizeof(NtCreateFileBytes));
	CreateHook(NtWriteFile, (void*)NtWriteFileHook, (void**)&NtWriteFileTrampoline, (PBYTE)NtWriteFileBytes, sizeof(NtWriteFileBytes));
	CreateHook(NtGetContextThread, (void*)NtGetContextThreadHook, (void**)&NtGetContextThreadTrampoline, (PBYTE)NtGetContextThreadBytes, sizeof(NtGetContextThreadBytes));
	CreateHook(NtSetContextThread, (void*)NtSetContextThreadHook, (void**)&NtSetContextThreadTrampoline, (PBYTE)NtSetContextThreadBytes, sizeof(NtSetContextThreadBytes));
	CreateHook(NtQueryInformationThread, (void*)NtQueryInformationThreadHook, (void**)&NtQueryInformationThreadTrampoline, (PBYTE)NtQueryInformationThreadBytes, sizeof(NtQueryInformationThreadBytes));
	return true;
}