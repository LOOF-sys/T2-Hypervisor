#include "Source.hpp"
#include "Functions/Functions.hpp"
using namespace Functions;



// first 2 parameters will be ignored as this driver is going to be manual mapped
NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath)
{
	auto VmxOnRegion = (PBYTE)ExAllocatePool(NonPagedPoolNx, 0x1000);
	if (!VmxOnRegion)
	{
		DbgPrintEx(0, 0, "Page allocatio failed 1");
		return 0;
	}
	EnableVMX((void**)&VmxOnRegion);

	auto ControlStructure = (PBYTE)ExAllocatePool(NonPagedPoolNx, 0x1000);
	if (!ControlStructure)
	{
		DbgPrintEx(0, 0, "Page allocatio failed 2");
		return 0;
	}
	SetVirtualMachine((void**)&ControlStructure);

	if (!StartVirtualMachine())
	{
		//DebugBreakpoint("VM Launch failed");
		return 0;
	}
	return 0;
}