#include "Source.hpp"
#include "Functions/Functions.hpp"
#include "vmx/vmx.hpp"
using namespace Functions;
HANDLE Thread = {};

// gets all apic ids to use for pages since u cant allocate during an IPI
uint64_t IpiSetupVmx()
{
	bool* ApicIdTable = GetApicIdTable();
	ApicIdTable[get_apic_id()] = true;
	return 0;
}

// use all allocated pages and enter vmx
uint64_t IpiVirtualize(uint64_t RSP)
{
	PVMX_POINTER_TABLE_ENTRY VmxPointerTable = vmx::GetVmxPointerTable();
	uint8_t ApicId = get_apic_id();
	int Code = 0;
	if (!ASM_SUCCESS(Code = enable_vmx(VmxPointerTable[ApicId].VMXON)))
	{
		DbgPrintEx(0, 0, "Vmx could not be enabled with error code: %llu\n", Code);
		return 1;
	}

	VM_CONTROL_STRUCTURE Vmcs = {};
	GUEST_STATE_AREA GuestState = {};

	DESCRIPTOR_TABLE_REGISTER IDTR = {};
	getidt(&IDTR);

	DESCRIPTOR_TABLE_REGISTER GDTR = {};
	getgdt(&GDTR);

	GLOBAL_DESCRIPTOR_TABLE_REGISTER Gdtr = {};
	Gdtr.BaseAddress = GDTR.BaseAddress;
	Gdtr.Limit = GDTR.Limit;

	INTERRUPT_DESCRIPTOR_TABLE_REGISTER FormattedIDTR = {};
	FormattedIDTR.BaseAddress = IDTR.BaseAddress;
	FormattedIDTR.Limit = IDTR.Limit;

	Vmcs.GuestStateArea = GuestState;
	GuestState.CR0 = __readcr0();
	GuestState.CR3 = __readcr3();
	GuestState.CR4 = __readcr4();
	GuestState.DR7 = __readdr(7);
	GuestState.RSP = RSP;
	GuestState.RIP = (uint64_t)return_routine;
	GuestState.IDTR = FormattedIDTR;
	GuestState.CS = GetSegmentRegister(__readcs());
	GuestState.DS = GetSegmentRegister(__readds());
	GuestState.ES = GetSegmentRegister(__reades());
	GuestState.FS = GetSegmentRegister(__readfs());
	GuestState.GS = GetSegmentRegister(__readgs());
	GuestState.SS = GetSegmentRegister(__readss());
	GuestState.TR = GetSegmentRegister(__readtr());
	GuestState.LDTR = GetSegmentRegister(getldtselector());
	GuestState.GDTR = Gdtr;
	GuestState.RFLAGS = __readeflags();
	GuestState.IA32_BNDCFGS = __readmsr(0xD90);
	GuestState.IA32_EFER = __readmsr(0xC0000080);
	GuestState.IA32_DEBUGCTL = __readmsr(0x1D9);
	GuestState.IA32_INTERRUPT_SSP_TABLE_ADDR = __readmsr(0x6A8);
	GuestState.IA32_LBR_CTL = __readmsr(0x14CE);
	GuestState.IA32_PAT = __readmsr(0x277);
	GuestState.IA32_PERF_GLOBAL_CTRL = __readmsr(0x38F);
	GuestState.IA32_PKRS = __readmsr(0x6E1);
	GuestState.IA32_RTIT_CTL = __readmsr(0x570);
	GuestState.IA32_SYSENTER_CS = __readmsr(0x174);
	GuestState.IA32_SYSENTER_EIP = __readmsr(0x176);
	GuestState.IA32_SYSENTER_ESP = __readmsr(0x175);
	GuestState.IA32_S_CET = __readmsr(0x6A2);
	GuestState.VMCSLinkPointer = (uint64_t)(-1);
	GuestState.VMXPreEmptionTimer = 0;
}

void MainFunction(PVOID Args)
{
	disable_interrupts();
	if (!InitalizeGlobalMemoryTables())
	{
		DbgPrintEx(0, 0, "Memory Tables could not be created\n");
		enable_interrupts();
		ExitThread(0);
		return;
	}

	if (!InitalizeApicIdTable())
	{
		DbgPrintEx(0, 0, "APIC Id Table could not be created\n");
		DeallocateAllDriverMemory();
		enable_interrupts();
		ExitThread(0);
		return;
	}

	if (!vmx::SetupVmxPointerTable())
	{
		DbgPrintEx(0, 0, "Vmx Pointer Table could not be created\n");
		DeallocateAllDriverMemory();
		enable_interrupts();
		ExitThread(0);
		return;
	}

	// First IPI to send out is to retrieve all APIC Ids
	uint64_t ErrorCode = 0;
	if (ErrorCode = KeIpiGenericCall((PKIPI_BROADCAST_WORKER)IpiSetupVmx, NULL) != 0)
	{
		DbgPrintEx(0, 0, "Could not setup APIC linkage %llu\n", ErrorCode);
		DeallocateAllDriverMemory();
		enable_interrupts();
		ExitThread(0);
		return;
	}

	bool* ApicIdTable = GetApicIdTable();
	PVMX_POINTER_TABLE_ENTRY VmxPointerTable = vmx::GetVmxPointerTable();
	for (uint16_t i = 0; i < APIC_ID_TABLE_SIZE; i++)
	{
		if (ApicIdTable[i])
		{
			VMX_POINTER_TABLE_ENTRY VmxPointerTableEntry = {};
			DETAILED_MEMORY VmcsDetailedMemory = AllocateContiguousAlignedMemory(0x1000, 0x1000, { true, AT_PHYSICAL, 0x1000 });
			if (!VmcsDetailedMemory.PhysicalAddress || !VmcsDetailedMemory.VirtualAddress || !VmcsDetailedMemory.AlignedVirtualAddr)
			{
				DbgPrintEx(0, 0, "Failed to create VMX entry [1], aborting process\n");
				DeallocateAllDriverMemory();
				enable_interrupts();
				ExitThread(0);
				return;
			}
			VmxPointerTableEntry.VMCS = VmcsDetailedMemory.AlignedVirtualAddr;

			DETAILED_MEMORY VmxOnDetailedMemory = AllocateContiguousAlignedMemory(0x1000, 0x1000, { true, AT_PHYSICAL, 0x1000 });
			if (!VmxOnDetailedMemory.PhysicalAddress || !VmxOnDetailedMemory.VirtualAddress || !VmxOnDetailedMemory.AlignedVirtualAddr)
			{
				DbgPrintEx(0, 0, "Failed to create VMX entry [2], aborting process\n");
				DeallocateAllDriverMemory();
				enable_interrupts();
				ExitThread(0);
				return;
			}
			VmxPointerTableEntry.VMXON = VmxOnDetailedMemory.AlignedVirtualAddr;
			VmxPointerTable[i] = VmxPointerTableEntry;
		}
	}

	if (ErrorCode = KeIpiGenericCall((PKIPI_BROADCAST_WORKER)ipi_entry, NULL) != 0)
	{
		DbgPrintEx(0, 0, "Could not virtualize the processor %llu\n", ErrorCode);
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