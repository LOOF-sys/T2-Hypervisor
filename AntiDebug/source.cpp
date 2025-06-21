#include "ntdll.h"
#include "source.hpp"

// finds any windows with debugs
void FindDebuggerWindows()
{

}

void ActivateDriverSpoofing()
{
    auto string = (char*)VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!string) return;
    memcpy(string, "AntiDebug.exe", sizeof("AntiDebug.exe"));
    if (!NT_SUCCESS(NtWriteFile((void*)0x4556495244474244, 0, 0, 0, 0, string, sizeof("AntiDebug.exe"), 0, 0)))
    {
        printf("Driver communication failed\n");
        return;
    }
    printf("Process blinded\n");
}

void ProtectProcess()
{
    auto string = (char*)VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!string) return;
    memcpy(string, "ptarget_ce.exe", sizeof("ptarget_ce.exe"));
    if (!NT_SUCCESS(NtWriteFile((void*)0x4556495244474244, (HANDLE)1, 0, 0, 0, string, sizeof("ptarget_ce.exe"), 0, 0)))
    {
        printf("Driver communication failed\n");
        return;
    }
    printf("Process protected\n");
}

void TryAndGetHandleOfProtectedProcess()
{
    HANDLE Snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (!Snapshot)
    {
        std::cout << "Snapshot could not be created, driver error?" << std::endl;
        return;
    }

    bool Found = false;
    PROCESSENTRY32 ProcessEntry = {};
    ProcessEntry.dwSize = sizeof(ProcessEntry);
    while (Process32Next(Snapshot, &ProcessEntry))
    {
        if (!memcmp(ProcessEntry.szExeFile, "ptarget_ce.exe", sizeof("ptarget_ce.exe") - 1))
        {
            Found = true;
            HANDLE Try = OpenProcess(PROCESS_ALL_ACCESS, false, ProcessEntry.th32ProcessID);
            if (!Try || Try == INVALID_HANDLE_VALUE)
            {
                std::cout << "Error: " << GetLastError() << " access denied to process" << std::endl;
                return;
            }
        }
    }

    if (Found) std::cout << "Access to process worked" << std::endl;
    else std::cout << "Process is not open" << std::endl;
}

void NtSetThreadInformationCheck()
{

}

HANDLE CheckThread = {};
void RandomThread()
{
    while (true) Sleep(10);
}

// searches for debug states and debug registers
void FindDebuggersAttached()
{
    // check for debug ports
    uint64_t Port = 0;
    NTSTATUS Code = NtQueryInformationProcess(NtCurrentProcess, ProcessDebugPort, &Port, sizeof(Port), NULL);
    if (!NT_SUCCESS(Code))
    {
        printf("Failed somehow #1\n");
        return;
    }
    if (Port > 0) std::cout << "Debugger detected #1" << std::endl;

    // check for debug registers
    CONTEXT Context = {};
    if (!NT_SUCCESS(NtGetContextThread(CheckThread, &Context)))
    {
        printf("Failed somehow #2\n");
        return;
    }
    if (Context.Dr0 || Context.Dr1 || Context.Dr2 || Context.Dr3) std::cout << "Debugger detected #2" << std::endl;

    // hide thread from debugger
    if (!NT_SUCCESS(NtSetInformationThread(NtCurrentThread, ThreadHideFromDebugger, 0, 0)))
    {
        printf("Failed somehow #3\n");
        return;
    }

    // check if thread is actually hidden
    bool Hidden = false;
    Code = NtQueryInformationThread(NtCurrentThread, ThreadHideFromDebugger, &Hidden, 1, 0);
    if (!NT_SUCCESS(Code))
    {
        printf("Failed somehow #4\n");
        return;
    }
    if (!Hidden) std::cout << "Debugger detected #3" << std::endl;
}

bool CheckForTestMode()
{
    return 0;
}

// searches processes PEB's for handles
void FindBlacklistedHandles()
{
    ULONG ReturnLength = 0;
    auto SystemHandleInfo = (PSYSTEM_HANDLE_INFORMATION)VirtualAlloc(nullptr, 0x1000000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    NTSTATUS Code = NtQuerySystemInformation(SystemHandleInformation, SystemHandleInfo, 0x1000000, &ReturnLength);
    if (!NT_SUCCESS(Code))
    {
        std::cout << "Failed first check code: " << std::hex << Code << std::endl;
        return;
    }
    std::cout << ReturnLength << " " << SystemHandleInfo->NumberOfHandles << std::endl;
    Sleep(2000);
    std::vector<uint32_t> ProcessIds = {};
    for (uint64_t i = 0; i < SystemHandleInfo->NumberOfHandles; i++)
    {
        bool Skip = false;
        for (uint64_t i2 = 0; i2 < ProcessIds.size(); i2++)
        {
            if (ProcessIds[i2] == SystemHandleInfo->Handles[i].UniqueProcessId)
            {
                Skip = true;
                break;
            }
        }
        if (Skip) continue;
        ProcessIds.push_back(SystemHandleInfo->Handles[i].UniqueProcessId);
        std::cout << SystemHandleInfo->Handles[i].UniqueProcessId << std::endl;
    }

    VirtualFree(SystemHandleInfo, 0, MEM_RELEASE);
}

int main()
{
    std::cout << CheckForTestMode() << std::endl;
    bool Enabled = false;
    NtQuerySystemInformation(SystemKernelDebuggerFlags, &Enabled, 1, 0);
    std::cout << Enabled << std::endl;
    ULONG ReturnLength = 0;
    bool Value = 0;
    WOW64_CONTEXT Context = {};
    CheckThread = CreateThread(NULL, 0, (PTHREAD_START_ROUTINE)RandomThread, 0, 0, 0);
    if (CheckThread == INVALID_HANDLE_VALUE)
    {
        printf("Failed to make thread\n");
        return 0;
    }
    //FindBlacklistedHandles();
    system("pause");
    FindDebuggersAttached();
    system("pause");
    ActivateDriverSpoofing();
    system("pause");
    ProtectProcess();
    system("pause");
    TryAndGetHandleOfProtectedProcess();
    system("pause");
    while (true)
    {
        //FindBlacklistedHandles();
        system("pause");
        FindDebuggersAttached();
        system("pause");
    }
}