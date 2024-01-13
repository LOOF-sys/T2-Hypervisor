#include "Source.hpp"
#include "Functions/Functions.hpp"
#include "Communication/Communication.hpp"
using namespace Functions;

HANDLE Thread = {};
void DriverUnload(PDRIVER_OBJECT DriverObject)
{
	DbgPrintEx(0, 0, "[Hypervisor Kernel Debugger Component]: Driver unloaded\n");
}

void MainFunction(PVOID Args)
{
	if (!InitalizeGlobalMemoryTables())
	{
		DbgPrintEx(0, 0, "[Hypervisor Kernel Debugger Component]: Memory Tables could not be created\n");
		return;
	}
}

// first 2 parameters will be ignored as this driver is going to be manual mapped
NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath)
{
	if (DriverObject) DriverObject->DriverUnload = DriverUnload;

	NTSTATUS Code = 0;
	if (!NT_SUCCESS(Code = CreateThread(&Thread, MainFunction, NULL)))
	{
		DbgPrintEx(0, 0, "Hypervisor Kernel Debugger Component Entry failed with code: 0x%08x\n", Code);
		return 0;
	}
	DbgPrintEx(0, 0, "Hypervisor Kernel Debugger Component Entry Successful\n");
	return 0;
}