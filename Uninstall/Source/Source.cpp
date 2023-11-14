#include "ntdll.h"
#include "Source.hpp"

#define SERVICE_NAME "Hypervisor"
#define DRIVER_PATHA "\\Registry\\Machine\\System\\CurrentControlSet\\Services\\Hypervisor"
#define DRIVER_PATHW L"\\Registry\\Machine\\System\\CurrentControlSet\\Services\\Hypervisor"

int main()
{
    UNICODE_STRING DriverRegisterPath = {};
    RtlInitUnicodeString(&DriverRegisterPath, (PWSTR)DRIVER_PATHW);

    HANDLE ServicesManager = OpenSCManagerA(NULL, NULL, SC_MANAGER_ALL_ACCESS);
    if (ServicesManager == INVALID_HANDLE_VALUE)
    {
        std::cout << "Couldn't get the Services, error " << GetLastError() << std::endl;
        system("pause");
        return 0;
    }

    HANDLE PrivilegeToken = {};
    if (!OpenProcessToken(NtCurrentProcess, TOKEN_ALL_ACCESS, &PrivilegeToken))
    {
        std::cout << "Failed to get privilege token " << GetLastError() << std::endl;
        system("pause");
        return 0;
    }

    LUID PrivilegeUID = {};
    if (!LookupPrivilegeValueA(NULL, SE_LOAD_DRIVER_NAME, &PrivilegeUID))
    {
        std::cout << "Privilege value get failed with error " << GetLastError() << std::endl;
        system("pause");
        return 0;
    }

    TOKEN_PRIVILEGES PrivilegeAttributes = {};
    PrivilegeAttributes.PrivilegeCount = 1;
    PrivilegeAttributes.Privileges[0].Luid = PrivilegeUID;
    PrivilegeAttributes.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
    TOKEN_PRIVILEGES Previous; DWORD ReturnLength;
    if (!AdjustTokenPrivileges(PrivilegeToken, false, &PrivilegeAttributes, sizeof(PrivilegeAttributes), &Previous, &ReturnLength))
    {
        std::cout << "Failed to adjust privilege level " << GetLastError() << std::endl;
        system("pause");
        return 0;
    }

    HANDLE Service = OpenServiceA((SC_HANDLE)ServicesManager, SERVICE_NAME, SC_MANAGER_ALL_ACCESS);
    if (!Service)
    {
        std::cout << "No service is installed " << GetLastError() << std::endl;
        system("pause");
        return 0;
    }
    
    // isnt required to succeed because the driver might not be loaded
    NtUnloadDriver(&DriverRegisterPath);
    if (!DeleteService((SC_HANDLE)Service))
    {
        std::cout << "Service could not be deleted because it either does not exist or its currently being used, error: " << GetLastError() << std::endl;
        system("pause");
        return 0;
    }

	return 0;
}