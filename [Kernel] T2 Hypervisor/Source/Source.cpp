#include "Source.hpp"
#include "Functions/Functions.hpp"
#include "vmx/vmx.hpp"
#include "Hypervisor/Hypervisor.hpp"
#include "Functions/Debug.hpp"
using namespace Functions;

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
	USING_STDCOUT;
	if (!InitalizeGlobalMemoryTables())
	{
		std_cout << "Memory Tables could not be created" << std_endl;
		return;
	}

#if (LM_HYPERVISOR)
	if (!HV::CreateHostHypervisor())
	{
		std_cout << "Failed to create hypervisor" << std_endl;
		return;
	}
#elif (LM_VIRTUAL_MACHINE)
	DbgPrintEx(0, 0, "Virtual Machine creation isnt supported yet\n");
#else
	if (!HV::CreateHostHypervisor())
	{
		std_cout << "Failed to create hypervisor" << std_endl;
		return;
	}
	std_cout << "x2 APIC Mode: " << supportsx2apic() << std_endl;
	DeallocateAllDriverMemory();
	ExitThread(0);
	return;
#endif

	while (ActiveProcessors > 0) continue;
	std_cout << "VMM Processor shutdown" << std_endl;
	__vmx_off();
	DeallocateAllDriverMemory();
	ExitThread(0);
	return;
}

// first 2 parameters will be ignored as this driver is going to be manual mapped
NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath)
{
	if (DriverObject) DriverObject->DriverUnload = DriverUnload;

	NTSTATUS Code = 0;
	if (!NT_SUCCESS(Code = CreateThread(&Thread, MainFunction, NULL)))
	{
		DbgPrintEx(0, 0, "Driver Entry failed with code: 0x%08x\n", Code);
		return 0;
	}
	DbgPrintEx(0, 0, "Driver Entry Successful\n");
	return 0;
}