#include "Source.hpp"

NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath)
{
	return 0;
	DbgPrintEx(0, 0, "Hypervisor Kernel Debugger Component\n");
}