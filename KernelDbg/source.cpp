#include "source.hpp"
#include "patchguard.hpp"
#include "hooking.hpp"
#include "functions.hpp"

HANDLE Thread = {};
void MainFunction(PVOID BaseAddress)
{
	KernelPrint("Entrypoint called\n");
	PatchGuard_disable();
	if (!Hooking_CreateAllHooks(BaseAddress))
	{
		KernelPrint("Failed to create hooks\n");
		PsTerminateSystemThread(STATUS_SUCCESS);
		return;
	}
	//int64_t WaitTime = -10000000000000;
	//KeDelayExecutionThread(KernelMode, true, (PLARGE_INTEGER)&WaitTime);
	PsTerminateSystemThread(STATUS_SUCCESS);
}

// for this driver we need to pass the Base Address of it and keep its PE header intact
NTSTATUS DriverEntry(void* BaseAddress)
{
	OBJECT_ATTRIBUTES ObjectAttributes = {};
	ObjectAttributes.Length = sizeof(ObjectAttributes);
	ObjectAttributes.Attributes = OBJ_KERNEL_HANDLE;
	PsCreateSystemThread(&Thread, DELETE | READ_CONTROL | SYNCHRONIZE | WRITE_DAC | WRITE_OWNER, NULL, NULL, NULL, MainFunction, BaseAddress);
	return 0;
}