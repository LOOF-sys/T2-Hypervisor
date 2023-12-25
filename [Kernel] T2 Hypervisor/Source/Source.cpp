#include "Source.hpp"
#include "Functions/Functions.hpp"
#include "Hypervisor/Hypervisor.hpp"
using namespace Functions;
using namespace HV;

HANDLE Thread = {};
uint64_t ActiveProcessors = 0;
extern "C" __forceinline void DecrementActiveProcessors() {--ActiveProcessors;}
extern "C" __forceinline void IncrementActiveProcessors() { ++ActiveProcessors; }

void DriverUnload(PDRIVER_OBJECT DriverObject)
{
	DbgPrintEx(0, 0, "Driver unloaded\n");
}

void MainFunction(PVOID Args)
{
	if (!InitalizeGlobalMemoryTables())
	{
		DbgPrintEx(0, 0, "Memory Tables could not be created\n");
		return;
	}

	while (ActiveProcessors > 0) continue;
	DbgPrintEx(0, 0, "VMM Processor shutdown\n");
	DeallocateAllDriverMemory();
	return;
}

// first 2 parameters will be ignored as this driver is going to be manual mapped
NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath)
{
	if (DriverObject) DriverObject->DriverUnload = DriverUnload;

	// figure out how to determine the core count on the cpu so u can automate the process

	NTSTATUS Code = 0;
	if (!NT_SUCCESS(Code = CreateThread(&Thread, MainFunction, NULL)))
	{
		DbgPrintEx(0, 0, "Driver Entry failed with code: 0x%08x\n", Code);
		return 0;
	}
	DbgPrintEx(0, 0, "Driver Entry Successful\n");
	return 0;
}