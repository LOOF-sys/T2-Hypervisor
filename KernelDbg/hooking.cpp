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

struct ExitRoutine_t
{
	char Push1 = 0x68;
	char Push1Immediate[4] = { 0x00, 0x00, 0x00, 0x0F }; // all set bits should not be set
	char Push2 = 0x68;
	char Push2Immediate[4] = { 0x00, 0x00, 0x00, 0x0F };
	char Or1[3] = { 0x81, 0x0C, 0x24 };
	char Or1Immediate[4] = {0x00, 0x00, 0x00, 0x00 };
	char Or2StackUp[4] = { 0x81, 0x4C, 0x24, 0x04 };
	char Or2StackUpImmediate[4] = { 0x00, 0x00, 0x00, 0x00 };
	char Ret = 0xC3;
};

struct HookShellcode
{
	char MovRax[2] = { 0x48, 0xB8 };
	char RaxImmediate[8] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
	char JumpRax[2] = {0xFF, 0xE0};
};

void* CreateTrampoline(PBYTE Instructions, uint64_t Length, void* ReturnAddress)
{ 
	// bytes 4-11 are marked as ReturnAddress
	ExitRoutine_t ExitRoutine = {};
	void* TrampolineAddress = AllocateMemory(Length + sizeof(ExitRoutine));
	memcpy(TrampolineAddress, Instructions, Length);
	uint64_t Value = ((uint64_t)ReturnAddress >> 32) & 0x0FFFFFFF;
	memcpy(&ExitRoutine.Push1Immediate, &Value, sizeof(ExitRoutine.Push1Immediate));
	Value = (uint64_t)ReturnAddress & 0x0FFFFFFF;
	memcpy(&ExitRoutine.Push2Immediate, &Value, sizeof(ExitRoutine.Push2Immediate));
	Value = (uint64_t)ReturnAddress & 0xF0000000;
	memcpy(&ExitRoutine.Or1Immediate, &Value, sizeof(ExitRoutine.Or1Immediate));
	Value = ((uint64_t)ReturnAddress >> 32) & 0xF0000000;
	memcpy(&ExitRoutine.Or2StackUpImmediate, &Value, sizeof(ExitRoutine.Or2StackUpImmediate));
	memcpy((void*)((uint64_t)TrampolineAddress + Length), &ExitRoutine, sizeof(ExitRoutine));
	return TrampolineAddress;
}

void CreateHook(void* Address, void* Detour, void** Trampoline, PBYTE Instructions, uint64_t InstrLength)
{
	HookShellcode Shellcode = {};
	uint64_t Value = (uint64_t)Detour;
	memcpy(&Shellcode.RaxImmediate, &Value, sizeof(Shellcode.RaxImmediate));
	uint64_t cr0 = __readcr0();
	_disable();
	__writecr0(cr0 & ~0x10000ull); // disable write protection
	memcpy(Address, &Shellcode, sizeof(Shellcode));
	__writecr0(cr0);
	_enable();
	*Trampoline = CreateTrampoline(Instructions, InstrLength, (void*)((uint64_t)Address + InstrLength));
}

/* Targets
* NtQueryValueKey // ntoskrnl.sys + 0x623AA0
* NtOpenProcess // ntoskrnl.sys + 0x6D79B0
* NtQueryInformationProcess // ntoskrnl.sys + 0x6570F0
* NtSystemDebugControl // ntoskrnl.sys + 0x7D1F90
* NtSetInformationThread // ntoskrnl.sys + 0x619B90
* NtSetContextThread // ntoskrnl.sys + 0x90E180
* NtGetContextThread // ntoskrnl.sys + 0x6FF130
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

NtQueryValueKey_t NtQueryValueKeyTrampoline;
NTSTATUS NtQueryValueKeyHook(HANDLE KeyHandle, PUNICODE_STRING ValueName, KEY_VALUE_INFORMATION_CLASS KeyValueInformationClass, PVOID KeyValueInformation, ULONG Length, PULONG ResultLength)
{
	return NtQueryValueKeyTrampoline(KeyHandle, ValueName, KeyValueInformationClass, KeyValueInformation, Length, ResultLength);
}

// no dynamic hooks because that's reserved for private projects
bool Hooking_CreateAllHooks()
{
	uint64_t ntoskrnl_size = 0;
	auto ntoskrnl = (uint64_t)GetDriverBaseAddress("\\SystemRoot\\System32\\ntoskrnl.exe", &ntoskrnl_size);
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
	CreateHook(NtQueryValueKey, NtQueryValueKeyHook, (void**)&NtQueryValueKeyTrampoline, (PBYTE)NtQueryValueKeyBytes, sizeof(NtQueryValueKeyBytes));
}