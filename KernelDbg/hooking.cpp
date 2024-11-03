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
using CmOpenKey_t = NTSTATUS(__stdcall*)(PHANDLE KeyHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes, int Zero);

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
uint64_t CmOpenKey_offset = 0x628A00;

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

// works already tested just spoof the keys now
NtQueryValueKey_t NtQueryValueKeyTrampoline;
NTSTATUS NtQueryValueKeyHook(HANDLE KeyHandle, PUNICODE_STRING ValueName, KEY_VALUE_INFORMATION_CLASS KeyValueInformationClass, PVOID KeyValueInformation, ULONG Length, PULONG ResultLength)
{
	NTSTATUS status = NtQueryValueKeyTrampoline(KeyHandle, ValueName, KeyValueInformationClass, KeyValueInformation, Length, ResultLength);
	if (!NT_SUCCESS(status)) return status;
	if (KeyValueInformation && Length >= 6 && *ResultLength >= 6)
	{
		char* VMwareString = strstr((char*)KeyValueInformation, "VMware");
		if (VMwareString)
		{
			memcpy(VMwareString, "IntelX", sizeof("IntelX") - 1);
			return status;
		}

		if (Length >= 34 && *ResultLength >= 34)
		{
			if (!memcmp(KeyValueInformation, "VMW201.00V", sizeof("VMW201.00V") - 1))
			{
				memset(KeyValueInformation, 0, 34); // sizeof("VMW201.00V.21805430.B64.2305221830")
				memcpy(KeyValueInformation, "Z590 PRO WIFI (MS-7D09)", sizeof("Z590 PRO WIFI (MS-7D09)") - 1);
				return status;
			}
		}
	}
	return status;
}

CmOpenKey_t CmOpenKeyTrampoline;
NTSTATUS CmOpenKeyHook(PHANDLE KeyHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes, int Zero)
{
	//PMDL MemoryDescriptorList = IoAllocateMdl(ObjectAttributes, 0x1000, false, false, NULL);
	//MmProbeAndLockPages(MemoryDescriptorList, KernelMode, IoReadAccess);
	if (ObjectAttributes->ObjectName && MmIsAddressValid(ObjectAttributes->ObjectName) && ObjectAttributes->ObjectName->Buffer && MmIsAddressValid(ObjectAttributes->ObjectName->Buffer) && ObjectAttributes->ObjectName->Length >= 36) // sizeof("SystemStartOptions") * 2
	{
		if (!memcmp(ObjectAttributes->ObjectName->Buffer, L"SystemStartOptions", sizeof(L"SystemStartOptions") - 1)) return STATUS_OBJECT_NAME_NOT_FOUND;
		wchar_t* SystemStartOptions = wstrstr(ObjectAttributes->ObjectName->Buffer, (wchar_t*)L"SystemStartOptions");
		if (SystemStartOptions) return STATUS_OBJECT_NAME_NOT_FOUND;
	}
	return CmOpenKeyTrampoline(KeyHandle, DesiredAccess, ObjectAttributes, Zero);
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
	CreateHook(NtQueryValueKey, (void*)NtQueryValueKeyHook, (void**)&NtQueryValueKeyTrampoline, (PBYTE)NtQueryValueKeyBytes, sizeof(NtQueryValueKeyBytes));
	CreateHook(CmOpenKey, (void*)CmOpenKeyHook, (void**)&CmOpenKeyTrampoline, (PBYTE)CmOpenKeyBytes, sizeof(CmOpenKeyBytes));
	return true;
}