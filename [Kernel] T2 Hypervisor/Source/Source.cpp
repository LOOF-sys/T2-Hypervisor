#include "Source.hpp"
#include "Functions/Functions.hpp"
#include "vmx/vmx.hpp"
using namespace Functions;

HANDLE Thread = {};
uint64_t ActiveProcessors = 0;
extern "C" uint64_t ipi_return();

uint64_t IpiHandler()
{
	VMX_OPERATION VmxInfo = vmx::PrepareForVmxOperation();
	if (!VmxInfo.Aligned4KBVirtualReferenceToVMCS || !VmxInfo.VmControlStructure)
	{
		return HV_INIT_FAILED;
	}

	auto IDTR = (PDESCRIPTOR_TABLE_REGISTER)AllocateMemory(NonPagedPool, sizeof(DESCRIPTOR_TABLE_REGISTER));
	if (!IDTR)
	{
		return HV_OUT_OF_MEMORY;
	}
	getidt(IDTR);

	INTERRUPT_DESCRIPTOR_TABLE_REGISTER Idtr = {};
	Idtr.BaseAddress = IDTR->BaseAddress;
	Idtr.Limit = IDTR->Limit;

	PGUEST_STATE_AREA GuestState = &VmxInfo.VmControlStructure->GuestStateArea;
	GuestState->CR0 = __readcr0();
	GuestState->CR3 = __readcr3();
	GuestState->CR4 = __readcr4();
	GuestState->DR7 = __readdr(7);
	GuestState->RIP = (uint64_t)ipi_return;
	GuestState->RSP = __readrsp();
	GuestState->IDTR = Idtr;

	int AsmErrorCode = 0;
	if (!ASM_SUCCESS(AsmErrorCode = set_vmcs(VmxInfo.Aligned4KBVirtualReferenceToVMCS)))
	{
		return 0xFF + AsmErrorCode;
	}

	if (!vmx::EnterVmxOperation(VmxInfo))
	{
		return HV_VMX_ENTRY_FAILED;
	}
}

void MainFunction(PVOID Args)
{
	disable_interrupts();
	if (!InitalizeGlobalMemoryTables())
	{
		DbgPrintEx(0, 0, "Memory Tables could not be created\n");
		return;
	}

	uint64_t ErrorCode = 0;
	if (ErrorCode = KeIpiGenericCall((PKIPI_BROADCAST_WORKER)IpiHandler, NULL) != 0)
	{
		DbgPrintEx(0, 0, "Host Processor failed to enter VMX operation with code %llu\n", ErrorCode);
		DeallocateAllDriverMemory();
		enable_interrupts();
		ExitThread(0);
		return;
	}
	DbgPrintEx(0, 0, "Successfully virtualized");
	enable_interrupts();
	ExitThread(0);
	return;
}

void DriverUnload(PDRIVER_OBJECT DriverObject) {DbgPrintEx(0, 0, "Driver unloaded\n");}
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