#include "source.hpp"
#include "functions.hpp"

using NtQueryValueKey_t = NTSTATUS(__stdcall*)(HANDLE KeyHandle, PUNICODE_STRING ValueName, KEY_VALUE_INFORMATION_CLASS KeyValueInformationClass, PVOID KeyValueInformation, ULONG Length, PULONG ResultLength);
using NtOpenProcess_t = NTSTATUS(__stdcall*)(PHANDLE ProcessHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes, PCLIENT_ID ClientId);
using NtQueryInformationProcess_t = NTSTATUS(__stdcall*)(HANDLE ProcessHandle, PROCESSINFOCLASS ProcessInformationClass, PVOID ProcessInformation, ULONG ProcessInformationLength, PULONG ReturnLength);
using NtSystemDebugControl_t = NTSTATUS(__stdcall*)(SYSDBG_COMMAND Command, PVOID InputBuffer, ULONG InputBufferLength, PVOID  OutputBuffer, ULONG OutputBufferLength, PULONG ReturnLength);
using NtSetInformationThread_t = NTSTATUS(__stdcall*)(HANDLE ThreadHandle, THREADINFOCLASS ThreadInformationClass, PVOID ThreadInformation, ULONG ThreadInformationLength);
using NtSetContextThread_t = NTSTATUS(__stdcall*)(HANDLE Thread, PCONTEXT Context);
using NtGetContextThread_t = NTSTATUS(__stdcall*)(HANDLE Thread, PCONTEXT Context);
using NtUserFindWindowEx_t = HWND(__stdcall*)(HWND ParentWindow, HWND WindowChildAfter, LPCSTR WindowClass, LPCSTR WindowName);
using NtUserEnumDisplayDevices_t = NTSTATUS(__stdcall*)(UNICODE_STRING* DisplayDeviceName, DWORD iDevNum, int Unk1, DWORD dwFlags);
using NtUserDisplayConfigGetDeviceInfo_t = NTSTATUS(__stdcall*)(void* requestPacket);
using CmOpenKey_t = NTSTATUS(__stdcall*)(PHANDLE KeyHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes, ULONG OpenOptions, int Unk1); // Unk1 = stack variable
using NtOpenKeyEx_t = NTSTATUS(__stdcall*)(PHANDLE KeyHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes, ULONG OpenOptions);
using NtOpenKey_t = NTSTATUS(__stdcall*)(PHANDLE KeyHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes);
using NtQuerySystemInformation_t = NTSTATUS(__stdcall*)(SYSTEM_INFORMATION_CLASS SystemInformationClass, PVOID  SystemInformation, ULONG SystemInformationLength, PULONG ReturnLength);
using NtCreateFile_t = NTSTATUS(__stdcall*)(PHANDLE FileHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes, PIO_STATUS_BLOCK IoStatusBlock, PLARGE_INTEGER AllocationSize, ULONG FileAttributes, ULONG ShareAccess, ULONG CreateDisposition, ULONG CreateOptions, PVOID EaBuffer, ULONG EaLength);
using NtWriteFile_t = NTSTATUS(__stdcall*)(HANDLE FileHandle, HANDLE Event, PIO_APC_ROUTINE ApcRoutine, PVOID ApcContext, PIO_STATUS_BLOCK IoStatusBlock, PVOID Buffer, ULONG Length, PLARGE_INTEGER ByteOffset, PULONG Key);
using NtLockVirtualMemory_t = NTSTATUS(__stdcall*)(HANDLE ProcessHandle, PVOID* BaseAddress, PSIZE_T NumberOfBytesToLock, ULONG MapType);
using NtUnlockVirtualMemory_t = NTSTATUS(__stdcall*)(HANDLE ProcessHandle, PVOID* BaseAddress, PSIZE_T NumberOfBytesToUnlock, ULONG MapType);
using NtQueryInformationThread_t = NTSTATUS(__stdcall*)(HANDLE ThreadHandle, THREADINFOCLASS ThreadInformationClass, PVOID ThreadInformation, ULONG ThreadInformationLength, PULONG ReturnLength);
using AsmSetupTrampoline_t = void(__stdcall*)(void* Address);
using NtUserGetWindowProcessHandle_t = HANDLE(__stdcall*)(HWND Window, ACCESS_MASK AccessRights);
using RtlInsertInvertedFunctionTable_t = void(__stdcall*)(void* DllBaseAddress, uint64_t ImageSize); // using new windows version function type
using NtDuplicateObject_t = NTSTATUS(__stdcall*)(HANDLE SourceProcessHandle, HANDLE SourceHandle, HANDLE TargetProcessHandle, PHANDLE TargetHandle, ACCESS_MASK DesiredAccess, ULONG HandleAttributes, ULONG Options);
using ObOpenObjectByPointer_t = NTSTATUS(__stdcall*)(PVOID Object, ULONG HandleAttributes, PACCESS_STATE PassedAccessState, ACCESS_MASK DesiredAccess, POBJECT_TYPE ObjectType, KPROCESSOR_MODE AccessMode, PHANDLE Handle);

RtlInsertInvertedFunctionTable_t _RtlInsertInvertedFunctionTable;
void RtlInsertInvertedFunctionTable(void* DllBaseAddress, uint64_t ImageSize)
{
	if (!_RtlInsertInvertedFunctionTable)
	{
		KernelPrint("Function \"RtlInsertInvertedFunctionTable\" does not exist\n");
		return;
	}
	return _RtlInsertInvertedFunctionTable(DllBaseAddress, ImageSize);
}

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

// call numbers (possibly going to go for a more automated approach like loading ntdll and getting its exports)
uint32_t NtQueryValueKeyNumber = 23;
uint32_t NtOpenProcessNumber = 38;
uint32_t NtQueryInformationProcessNumber = 25;
uint32_t NtSystemDebugControlNumber = 447;
uint32_t NtSetInformationThreadNumber = 13;
uint32_t NtSetContextThreadNumber = 397;
uint32_t NtGetContextThreadNumber = 243;
uint32_t NtUserFindWindowExNumber = 4204;
uint32_t NtUserEnumDisplayDevicesNumber = 4330;
uint32_t NtUserDisplayConfigGetDeviceInfoNumber = 5072;
uint32_t NtOpenKeyNumber = 18;
uint32_t NtOpenKeyExNumber = 289;
uint32_t NtQuerySystemInformationNumber = 54;
uint32_t NtCreateFileNumber = 85;
uint32_t NtWriteFileNumber = 8;
uint32_t NtQueryInformationThreadNumber = 37;
uint32_t NtDuplicateObjectNumber = 60;

// detour hook bytes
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
char NtDuplicateObjectBytes[] = { 0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x57,0x41,0x56,0x41,0x57 };
char ObOpenObjectByPointerBytes[] = { 0x40,0x53,0x55,0x56,0x57,0x41,0x54,0x41,0x56,0x41,0x57,0x48,0x81,0xec,0x40,0x02,0x00,0x00 };

// this could be changed to the assembly based postcall hook because of stability relating to these type of mainstream hooks failing
NtQueryValueKey_t NtQueryValueKeyTrampoline;
NTSTATUS NtQueryValueKeyHook(HANDLE KeyHandle, PUNICODE_STRING ValueName, KEY_VALUE_INFORMATION_CLASS KeyValueInformationClass, PVOID KeyValueInformation, ULONG Length, PULONG ResultLength)
{
	// prevent recursive calls from hooks
	if (IsKernelModeCall()) return NtQueryValueKeyTrampoline(KeyHandle, ValueName, KeyValueInformationClass, KeyValueInformation, Length, ResultLength);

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

extern "C" NTSTATUS CmOpenKeyHook(PHANDLE KeyHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes, ULONG OpenOptions, int Unk1);
extern "C" CmOpenKey_t CmOpenKeyTrampoline; CmOpenKey_t CmOpenKeyTrampoline; // do not call this from C++ or u will crash
extern "C" NTSTATUS __stdcall CmOpenKeyCallback(PHANDLE KeyHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes, ULONG OpenOptions, int Unk1, NTSTATUS PreviousStatus)
{
	// prevent recursive calls from hooks and bad calls
	if (IsKernelModeCall() || !NT_SUCCESS(PreviousStatus) || !MmIsAddressValid(KeyHandle) || !MmIsAddressValid(ObjectAttributes) || !MmIsAddressValid(ObjectAttributes->ObjectName) || !MmIsAddressValid(ObjectAttributes->ObjectName->Buffer)) return PreviousStatus;
	__try
	{
		wchar_t* KeyPath = ObjectAttributes->ObjectName->Buffer;
		uint32_t Length = ObjectAttributes->ObjectName->Length;

		// check for port debugging string checks
		if (Length >= sizeof(L"SystemStartOptions") - 2 && !memcmp(KeyPath, L"SystemStartOptions", sizeof(L"SystemStartOptions") - 2))
		{
			return STATUS_OBJECT_NAME_NOT_FOUND;
		}

		wchar_t* string_find = swstrstr(KeyPath, (wchar_t*)L"SystemStartOptions", Length / sizeof(wchar_t));
		if (string_find)
		{
			return STATUS_OBJECT_NAME_NOT_FOUND;
		}

		// check for test mode string checks
		if (Length >= sizeof(L"TestMode") - 2 && !memcmp(KeyPath, L"TestMode", sizeof(L"TestMode") - 2))
		{
			return STATUS_OBJECT_NAME_NOT_FOUND;
		}

		string_find = swstrstr(KeyPath, (wchar_t*)L"TestMode", Length / sizeof(wchar_t));
		if (string_find)
		{
			return STATUS_OBJECT_NAME_NOT_FOUND;
		}
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		KernelPrint("CmOpenKey() BSOD avoided!\n");
	}

	return PreviousStatus;
}

// this might get upgraded to the precall hook type now that we have SEH since mainstream hooks are not safe on windows kernel due to register corruption
NtQuerySystemInformation_t NtQuerySystemInformationTrampoline;
NTSTATUS NtQuerySystemInformationHook(SYSTEM_INFORMATION_CLASS SystemInformationClass, PVOID SystemInformation, ULONG SystemInformationLength, PULONG ReturnLength)
{
	// prevent recursive calls from hooks
	if (IsKernelModeCall()) return NtQuerySystemInformationTrampoline(SystemInformationClass, SystemInformation, SystemInformationLength, ReturnLength);

	NTSTATUS Code = NtQuerySystemInformationTrampoline(SystemInformationClass, SystemInformation, SystemInformationLength, ReturnLength);
	if (!NT_SUCCESS(Code) || !SystemInformation) return Code;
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
	if (SystemInformationClass == SystemKernelDebuggerFlags)
	{
		*(bool*)(SystemInformation) = false;
	}
	return Code;
}

extern "C" NTSTATUS NtQueryInformationProcessHook(HANDLE ProcessHandle, PROCESSINFOCLASS ProcessInformationClass, PVOID ProcessInformation, ULONG ProcessInformationLength, PULONG ReturnLength);
extern "C" NtQueryInformationProcess_t NtQueryInformationProcessTrampoline; NtQueryInformationProcess_t NtQueryInformationProcessTrampoline;
extern "C" NTSTATUS NtQueryInformationProcessCallback(HANDLE ProcessHandle, PROCESSINFOCLASS ProcessInformationClass, PVOID ProcessInformation, ULONG ProcessInformationLength, PULONG ReturnLength, NTSTATUS PreviousStatus)
{
	// prevent recursive calls from hooks
	if (IsKernelModeCall() || !NT_SUCCESS(PreviousStatus) || !ProcessInformation || !MmIsAddressValid(ProcessInformation)) return PreviousStatus;
	__try
	{
		if (ProcessInformationClass == ProcessDebugObjectHandle)
		{
			*(uint64_t*)ProcessInformation = 0;
			return PreviousStatus;
		}
		if (ProcessInformationClass == ProcessDebugPort)
		{
			*(uint64_t*)ProcessInformation = 0;
			return PreviousStatus;
		}
		if (ProcessInformationClass == ProcessDebugFlags)
		{
			*(uint32_t*)ProcessInformation = 1; // (debugflags & 2) == 0
			return PreviousStatus;
		}
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		KernelPrint("NtQueryInformationProcess() BSOD avoided!\n");
	}
	return PreviousStatus;
}

// this needs to be altered to a prehook probably (not working rn not sure why)
uint16_t eProtectedProcessIds = 0;
uint64_t* ProtectedProcessIds = {};
extern "C" NTSTATUS ObOpenObjectByPointerHook(PVOID Object, ULONG HandleAttributes, PACCESS_STATE PassedAccessState, ACCESS_MASK DesiredAccess, POBJECT_TYPE ObjectType, KPROCESSOR_MODE AccessMode, PHANDLE Handle);
extern "C" ObOpenObjectByPointer_t ObOpenObjectByPointerTrampoline; ObOpenObjectByPointer_t ObOpenObjectByPointerTrampoline;
extern "C" AHCODES ObOpenObjectByPointerCallback(PVOID Object, ULONG HandleAttributes, PACCESS_STATE PassedAccessState, ACCESS_MASK DesiredAccess, POBJECT_TYPE ObjectType, KPROCESSOR_MODE AccessMode, PHANDLE Handle, NTSTATUS * Status)
{
	if (!MmIsAddressValid((void*)((uintptr_t)Object + PEPROCESS_PROCESS_ID))) return RETURN_NORMAL; // this is not a PEPROCESS structure most likely
	__try
	{
		// instead of actually checking for the object type we will just guess because we have SEH and were not operating in a kernel anticheat monitored place
		for (uint64_t i = 0; i < eProtectedProcessIds; i++) if (*(uint64_t*)((uintptr_t)Object + PEPROCESS_PROCESS_ID) == ProtectedProcessIds[i])
		{
			KernelPrint("Handle permission denied to PID: %llu\n", *(uint64_t*)((uintptr_t)Object + PEPROCESS_PROCESS_ID));
			*Status = STATUS_ACCESS_DENIED;
			return RETURN_DETOURED;
		}
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		KernelPrint("ObOpenObjectByPointer() BSOD avoided!\n");
	}
	return RETURN_NORMAL;
}

// this probably wont be used
NtSetContextThread_t NtSetContextThreadTrampoline;
NTSTATUS NtSetContextThreadHook(HANDLE Thread, PCONTEXT Context)
{
	return NtSetContextThreadTrampoline(Thread, Context);
}

NtGetContextThread_t NtGetContextThreadTrampoline;
NTSTATUS NtGetContextThreadHook(HANDLE Thread, PCONTEXT Context)
{
	// prevent recursive calls from hooks
	if (IsKernelModeCall()) return NtGetContextThreadTrampoline(Thread, Context);

	// get results before modifying them
	NTSTATUS Code = NtGetContextThreadTrampoline(Thread, Context);
	if (!NT_SUCCESS(Code)) return Code;
	__try
	{
		if (Context->ContextFlags & 0x10) // querying debug flags
		{
			Context->Dr0 = 0; // from usermode the process thats being debugged as a whole no threads in that process can change each others debug registers (preventing debug register logic checks)
			Context->Dr1 = 0;
			Context->Dr2 = 0;
			Context->Dr3 = 0;
			Context->Dr6 = 0;
			Context->Dr7 = 0;
		}
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		KernelPrint("NtGetContextThread() BSOD avoided!\n");
	}
	return Code;
}

// ThreadHideFromDebugger Threads
PETHREAD* THFDThreads = {};
uint16_t THFDNext = 0;
extern "C" NTSTATUS NtQueryInformationThreadHook(HANDLE ThreadHandle, THREADINFOCLASS ThreadInformationClass, PVOID ThreadInformation, ULONG ThreadInformationLength, PULONG ReturnLength);
extern "C" NtQueryInformationThread_t NtQueryInformationThreadTrampoline; NtQueryInformationThread_t NtQueryInformationThreadTrampoline;
extern "C" AHCODES NtQueryInformationThreadCallback(HANDLE ThreadHandle, THREADINFOCLASS ThreadInformationClass, PVOID ThreadInformation, ULONG ThreadInformationLength, PULONG ReturnLength, NTSTATUS* Status)
{
	// prevent recursive calls from hooks
	if (IsKernelModeCall() || ThreadInformationClass != ThreadHideFromDebugger || !ThreadInformation || !MmIsAddressValid(ThreadInformation)) return RETURN_NORMAL;
	PETHREAD Thread = {};
	NTSTATUS status = ObReferenceObjectByHandle(ThreadHandle, GENERIC_ALL, *PsThreadType, KernelMode, (void**)&Thread, NULL);
	if (!NT_SUCCESS(status)) return RETURN_NORMAL;
	ObfDereferenceObject(Thread);
	for (uint64_t i = 0; i < THFDNext; i++)
	{
		if (Thread == THFDThreads[i])
		{
			*(bool*)ThreadInformation = true; // thread is definitely hidden
			if (ReturnLength && ThreadInformationLength >= 1 && MmIsAddressValid(ReturnLength)) *ReturnLength = 1;
			break;
		}
	}
	*Status = STATUS_SUCCESS;
	return RETURN_DETOURED;
}

extern "C" NTSTATUS NtSetInformationThreadHook(HANDLE ThreadHandle, THREADINFOCLASS ThreadInformationClass, PVOID ThreadInformation, ULONG ThreadInformationLength);
extern "C" NtSetInformationThread_t NtSetInformationThreadTrampoline; NtSetInformationThread_t NtSetInformationThreadTrampoline;
extern "C" AHCODES NtSetInformationThreadCallback(HANDLE ThreadHandle, THREADINFOCLASS ThreadInformationClass, PVOID ThreadInformation, ULONG ThreadInformationLength, NTSTATUS* Status)
{
	// prevent recursive calls from hooks
	if (IsKernelModeCall()) return RETURN_NORMAL;
	if (ThreadInformationClass == ThreadHideFromDebugger && !ThreadInformationLength)
	{
		PETHREAD Thread = {};
		NTSTATUS Code = ObReferenceObjectByHandle(ThreadHandle, GENERIC_ALL, *PsThreadType, KernelMode, (void**)&Thread, NULL);
		if (!NT_SUCCESS(Code)) return RETURN_NORMAL;
		ObfDereferenceObject(Thread);
		THFDThreads[THFDNext] = Thread;
		++THFDNext;
		*Status = STATUS_SUCCESS;
		return RETURN_DETOURED;
	}
	return RETURN_NORMAL;
}

uint16_t BlindedProcessNext = 0;
uint64_t* BlindedProcesses = {};
NtSystemDebugControl_t NtSystemDebugControlTrampoline;
NTSTATUS NtSystemDebugControlHook(SYSDBG_COMMAND Command, PVOID InputBuffer, ULONG InputBufferLength, PVOID OutputBuffer, ULONG OutputBufferLength, PULONG ReturnLength)
{
	// prevent recursive calls from hooks
	if (IsKernelModeCall()) return NtSystemDebugControlTrampoline(Command, InputBuffer, InputBufferLength, OutputBuffer, OutputBufferLength, ReturnLength);
	auto ProcessId = (uint64_t)PsGetCurrentProcessId();
	if (Command != SysDbgGetTriageDump && Command != SysDbgGetLiveKernelDump) for (uint64_t i = 0; i < BlindedProcessNext; i++) if (ProcessId == BlindedProcesses[i]) return STATUS_DEBUGGER_INACTIVE;
	return NtSystemDebugControlTrampoline(Command, InputBuffer, InputBufferLength, OutputBuffer, OutputBufferLength, ReturnLength);
}

// not in use currently, probably will be used later to track temp files used for mappings or something
NtCreateFile_t NtCreateFileTrampoline;
NTSTATUS NtCreateFileHook(PHANDLE FileHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes, PIO_STATUS_BLOCK IoStatusBlock, PLARGE_INTEGER AllocationSize, ULONG FileAttributes, ULONG ShareAccess, ULONG CreateDisposition, ULONG CreateOptions, PVOID EaBuffer, ULONG EaLength)
{
	return NtCreateFileTrampoline(FileHandle, DesiredAccess, ObjectAttributes, IoStatusBlock, AllocationSize, FileAttributes, ShareAccess, CreateDisposition, CreateOptions, EaBuffer, EaLength);
}

extern "C" NTSTATUS NtWriteFileHook(HANDLE FileHandle, HANDLE Event, PIO_APC_ROUTINE ApcRoutine, PVOID ApcContext, PIO_STATUS_BLOCK IoStatusBlock, PVOID Buffer, ULONG Length, PLARGE_INTEGER ByteOffset, PULONG Key);
extern "C" NtWriteFile_t NtWriteFileTrampoline; NtWriteFile_t NtWriteFileTrampoline;
extern "C" NTSTATUS NtWriteFileCallback(HANDLE FileHandle, HANDLE Event, PIO_APC_ROUTINE ApcRoutine, PVOID ApcContext, PIO_STATUS_BLOCK IoStatusBlock, PVOID Buffer, ULONG Length, PLARGE_INTEGER ByteOffset, PULONG Key, NTSTATUS PreviousStatus)
{
	// prevent recursive calls from hooks
	if (IsKernelModeCall()) return PreviousStatus;
	if (FileHandle == (void*)0x4556495244474244 && Buffer && Length > 0 && MmIsAddressValid(Buffer)) // "DBGDRIVE"
	{
		KernelPrint("written\n");
		auto operation = (uint64_t)Event;
		if (operation == BlindProcessFromDebugger || operation == SpoofProcessHandle)
		{
			PEPROCESS Process = GetProcessByName((LPCSTR)Buffer);
			if (!Process) return 0xA00; // error code: no process found
			//KernelPrint("Threads: %lu\n", *(uint32_t*)((uint64_t)Process + PEPROCESS_ACTIVE_THREADS));

			if (operation == SpoofProcessHandle)
			{
				KernelPrint("Added PID %llu\n", *(uint64_t*)((uint64_t)Process + PEPROCESS_PROCESS_ID));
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
	return PreviousStatus;
}

// these dont work to strip handle permissions, but they may be useful for later
OB_PREOP_CALLBACK_STATUS PobPreOperationCallback(PVOID RegistrationContext, POB_PRE_OPERATION_INFORMATION OperationInformation)
{
	/*
	for (uint64_t i = 0; i < eProtectedProcessIds; i++)
	{
		if (*(uint32_t*)((uint64_t)OperationInformation->Object + PEPROCESS_PROCESS_ID) == (uint32_t)ProtectedProcessIds[i])
		{
			OperationInformation->Parameters->CreateHandleInformation.DesiredAccess = 0;
			OperationInformation->Parameters->DuplicateHandleInformation.DesiredAccess = 0;
		}
	}
	*/
	return OB_PREOP_SUCCESS;
}

void PobPostOperationCallback(PVOID RegistrationContext, POB_POST_OPERATION_INFORMATION OperationInformation)
{
	return;
}

// no dynamic hooks because that's reserved for private projects
bool Hooking_CreateAllHooks(void* BaseAddress)
{
	// used to access syscall tables that are not mapped to kernel space
	PEPROCESS Explorer = GetProcessByName("explorer.exe");
	KAPC_STATE AsyncronousProcedureCallState = {};
	KeStackAttachProcess(Explorer, &AsyncronousProcedureCallState);

	uint64_t ntoskrnl_size = 0;
	auto ntoskrnl = (uint64_t)GetDriverBaseAddress("\\SystemRoot\\system32\\ntoskrnl.exe", &ntoskrnl_size);
	if (!ntoskrnl)
	{
		KernelPrint("Failed to get ntoskrnl\n");
		return false;
	}

	uint64_t win32kfull_size = 0;
	auto win32kfull = (uint64_t)GetDriverBaseAddress("\\SystemRoot\\System32\\win32kfull.sys", &win32kfull_size);
	if (!win32kfull)
	{
		KernelPrint("Failed to get win32kfull\n");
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

	THFDThreads = (PETHREAD*)ExAllocatePool(NonPagedPool, 0x3000);
	if (!THFDThreads)
	{
		KernelPrint("Failed to allocate THFD Table\n");
		return false;
	}

	PSERVICE_DESCRIPTOR_TABLE_FILTER ServiceTable = GetSDTFSyscallServiceTable();
	if (!ServiceTable)
	{
		KernelPrint("Failed to get service table\n");
		return false;
	}

	OB_OPERATION_REGISTRATION OperationRegisteration = {};
	OperationRegisteration.ObjectType = PsProcessType;
	OperationRegisteration.Operations = OB_OPERATION_HANDLE_CREATE | OB_OPERATION_HANDLE_DUPLICATE;
	OperationRegisteration.PreOperation = PobPreOperationCallback;
	//OperationRegisteration.PostOperation = PobPostOperationCallback;

	UNICODE_STRING Altitude = {};
	Altitude.Buffer = (PWCH)L"320052.25";
	Altitude.Length = sizeof(L"320052.25") - 2;
	Altitude.MaximumLength = sizeof(L"320052.25");

	OB_CALLBACK_REGISTRATION CallbackRegisteration = {};
	CallbackRegisteration.OperationRegistrationCount = 1;
	CallbackRegisteration.Version = OB_FLT_REGISTRATION_VERSION;
	CallbackRegisteration.Altitude = Altitude;
	CallbackRegisteration.OperationRegistration = &OperationRegisteration;

	// future self if ur wondering why everything is using "GetSyscallExportFromServiceTable" for no reason, its a lot faster then iterating the entire exports table, this just takes a number and does some math to get u an offset + addr
	auto NtQueryValueKey = (NtQueryValueKey_t)GetSyscallExportFromServiceTable(ServiceTable, NtQueryValueKeyNumber);
	auto NtOpenProcess = (NtOpenProcess_t)GetSyscallExportFromServiceTable(ServiceTable, NtOpenProcessNumber);
	auto NtQueryInformationProcess = (NtQueryInformationProcess_t)GetSyscallExportFromServiceTable(ServiceTable, NtQueryInformationProcessNumber);
	auto NtSystemDebugControl = (NtSystemDebugControl_t)GetSyscallExportFromServiceTable(ServiceTable, NtSystemDebugControlNumber);
	auto NtSetInformationThread = (NtSetInformationThread_t)GetSyscallExportFromServiceTable(ServiceTable, NtSetInformationThreadNumber);
	auto NtSetContextThread = (NtSetContextThread_t)GetSyscallExportFromServiceTable(ServiceTable, NtSetContextThreadNumber);
	auto NtGetContextThread = (NtGetContextThread_t)GetSyscallExportFromServiceTable(ServiceTable, NtGetContextThreadNumber);
	auto NtUserFindWindowEx = (NtUserFindWindowEx_t)GetSystemExport((void*)win32kfull, "NtUserFindWindowEx");
	auto NtUserGetWindowProcessHandle = (NtUserGetWindowProcessHandle_t)GetSystemExport((void*)win32kfull, "NtUserGetWindowProcessHandle");
	auto NtOpenKey = (NtOpenKey_t)GetSyscallExportFromServiceTable(ServiceTable, NtOpenKeyNumber);
	auto CmOpenKey = (CmOpenKey_t)GetAddressFromThunk(NtOpenKey);
	auto NtOpenKeyEx = (NtOpenKeyEx_t)GetSyscallExportFromServiceTable(ServiceTable, NtOpenKeyExNumber);
	auto NtQuerySystemInformation = (NtQuerySystemInformation_t)GetSyscallExportFromServiceTable(ServiceTable, NtQuerySystemInformationNumber);
	auto NtCreateFile = (NtCreateFile_t)GetSyscallExportFromServiceTable(ServiceTable, NtCreateFileNumber);
	auto NtWriteFile = (NtWriteFile_t)GetSyscallExportFromServiceTable(ServiceTable, NtWriteFileNumber);
	auto NtDuplicateObject = (NtDuplicateObject_t)GetSyscallExportFromServiceTable(ServiceTable, NtDuplicateObjectNumber);
	auto NtQueryInformationThread = (NtQueryInformationThread_t)GetSyscallExportFromServiceTable(ServiceTable, NtQueryInformationThreadNumber);
	auto ObOpenObjectByPointer = (ObOpenObjectByPointer_t)GetSystemExport((void*)ntoskrnl, "ObOpenObjectByPointer");
	auto pRtlInsertInvertedFunctionTable = (RtlInsertInvertedFunctionTable_t)SignatureScanFor((uint8_t*)ntoskrnl, ntoskrnl_size, "48 8B C4 48 89 58 08 57 48 83 EC 40 48 83 60 ?? ?? 4C 8D 40 20 83 60 20 00 8B DA 48 8D 50 E8 C6 40 18 00 48 8B F9 E8 ?? ?? ?? ??", sizeof("48 8B C4 48 89 58 08 57 48 83 EC 40 48 83 60 ?? ?? 4C 8D 40 20 83 60 20 00 8B DA 48 8D 50 E8 C6 40 18 00 48 8B F9 E8 ?? ?? ?? ??") - 1);
	_RtlInsertInvertedFunctionTable = pRtlInsertInvertedFunctionTable;
	KeUnstackDetachProcess(&AsyncronousProcedureCallState);
	DisableNtosFunctionSanitization(GetSystemExport((void*)ntoskrnl, "ObRegisterCallbacks"));

	KernelPrint("driver base %p\n", BaseAddress);

	// enable exception handling (patchguard needs to be off)
	auto DosHeader = (PIMAGE_DOS_HEADER)BaseAddress;
	auto PEHeader = (PIMAGE_NT_HEADERS)((uintptr_t)BaseAddress + DosHeader->e_lfanew);
	RtlInsertInvertedFunctionTable(BaseAddress, PEHeader->OptionalHeader.SizeOfImage);
	
	// not useful for now but maybe in the future
	HANDLE RegisterationHandle = nullptr;
	NTSTATUS Code = ObRegisterCallbacks(&CallbackRegisteration, &RegisterationHandle);
	if (!NT_SUCCESS(Code)) KernelPrint("ObProcessCallback not registered: %p\n", (uint64_t)Code);

	/* driver coms */
	CreateHook(NtWriteFile, (void*)NtWriteFileHook, (void**)&NtWriteFileTrampoline, (PBYTE)NtWriteFileBytes, sizeof(NtWriteFileBytes));

	/* spoofing query */
	CreateHook(NtQueryValueKey, (void*)NtQueryValueKeyHook, (void**)&NtQueryValueKeyTrampoline, (PBYTE)NtQueryValueKeyBytes, sizeof(NtQueryValueKeyBytes));
	CreateHook(CmOpenKey, (void*)CmOpenKeyHook, (void**)&CmOpenKeyTrampoline, (PBYTE)CmOpenKeyBytes, sizeof(CmOpenKeyBytes));
	CreateHook(NtQuerySystemInformation, (void*)NtQuerySystemInformationHook, (void**)&NtQuerySystemInformationTrampoline, (PBYTE)NtQuerySystemInformationBytes, sizeof(NtQuerySystemInformationBytes));
	CreateHook(NtQueryInformationThread, (void*)NtQueryInformationThreadHook, (void**)&NtQueryInformationThreadTrampoline, (PBYTE)NtQueryInformationThreadBytes, sizeof(NtQueryInformationThreadBytes));
	CreateHook(NtQueryInformationProcess, (void*)NtQueryInformationProcessHook, (void**)&NtQueryInformationProcessTrampoline, (PBYTE)NtQueryInformationProcessBytes, sizeof(NtQueryInformationProcessBytes));

	/* spoofing handles */
	CreateHook(ObOpenObjectByPointer, ObOpenObjectByPointerHook, (void**)&ObOpenObjectByPointerTrampoline, (PBYTE)ObOpenObjectByPointerBytes, sizeof(ObOpenObjectByPointerBytes));

	/* spoofing threads */
	CreateHook(NtGetContextThread, (void*)NtGetContextThreadHook, (void**)&NtGetContextThreadTrampoline, (PBYTE)NtGetContextThreadBytes, sizeof(NtGetContextThreadBytes));
	//CreateHook(NtSetContextThread, (void*)NtSetContextThreadHook, (void**)&NtSetContextThreadTrampoline, (PBYTE)NtSetContextThreadBytes, sizeof(NtSetContextThreadBytes));

	/* anti-debug */
	CreateHook(NtSetInformationThread, (void*)NtSetInformationThreadHook, (void**)&NtSetInformationThreadTrampoline, (PBYTE)NtSetInformationThreadBytes, sizeof(NtSetInformationThreadBytes));
	CreateHook(NtSystemDebugControl, (void*)NtSystemDebugControlHook, (void**)&NtSystemDebugControlTrampoline, (PBYTE)NtSystemDebugControlBytes, sizeof(NtSystemDebugControlBytes));

	/* monitoring */
	//CreateHook(NtCreateFile, (void*)NtCreateFileHook, (void**)&NtCreateFileTrampoline, (PBYTE)NtCreateFileBytes, sizeof(NtCreateFileBytes));

	return true;
}