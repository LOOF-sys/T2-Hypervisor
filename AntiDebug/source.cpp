#include "ntdll.h"
#include "source.hpp"

// finds any windows with debugs
void FindDebuggerWindows()
{

}

// searches for debug states and debug registers
void FindDebuggersAttached()
{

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
}

int main()
{
    FindBlacklistedHandles();
    system("pause");
}