#include "source.hpp"
#include "patchguard.hpp"
#include "spoofer.hpp"
#include "hooking.hpp"
#include "functions.hpp"

HANDLE Thread = {};
void MainFunction(PVOID)
{
	KernelPrint("Entrypoint called\n");
	PatchGuard_disable();
	Spoofer_HideDebugState(0, true);
	Spoofer_HideKernelDriver();
	Spoofer_HideTestingMode(true);
	if (!Hooking_CreateAllHooks())
	{
		KernelPrint("Failed to create hooks\n");
		return;
	}
}

NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegisteryPath)
{
	OBJECT_ATTRIBUTES ObjectAttributes = {};
	ObjectAttributes.Length = sizeof(ObjectAttributes);
	ObjectAttributes.Attributes = OBJ_KERNEL_HANDLE;
	PsCreateSystemThread(&Thread, DELETE | READ_CONTROL | SYNCHRONIZE | WRITE_DAC | WRITE_OWNER, NULL, NULL, NULL, MainFunction, NULL);
	return 0;
}