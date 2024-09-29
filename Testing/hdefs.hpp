#include <iostream>
#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>

typedef struct VMEXIT_REGISTERS
{
	uint64_t instruction_length;
	uint64_t exit_reason;
	uint64_t rip;
	uint64_t r15;
	uint64_t r14;
	uint64_t r13;
	uint64_t r12;
	uint64_t r11;
	uint64_t r10;
	uint64_t r9;
	uint64_t r8;
	uint64_t rdi;
	uint64_t rsi;
	uint64_t rbp;
	uint64_t rbx;
	uint64_t rdx;
	uint64_t rcx;
	uint64_t rax;
};

typedef struct CPUID_REGISTERS
{
	uint64_t rbx;
	uint64_t rcx;
	uint64_t rdx;
};

typedef struct GETSEC_REGISTERS
{
	uint64_t rbx;
	uint64_t rcx;
	uint64_t rdx;
};

/* vmexit codes */
#define EXIT_CODE_CPUID 10
#define EXIT_CODE_GETSEC 11
#define EXIT_CODE_HLT 12
#define EXIT_CODE_INVD 13
#define EXIT_CODE_VMCALL 18
#define EXIT_CODE_RDMSR 31
#define EXIT_CODE_WRMSR 32
#define EXIT_CODE_XSETBV 55
#define EXIT_CODE_TRIPLE_FAULT 2

extern "C" int __stdcall enable_vmx(PVOID VmxOnRegion);
extern "C" void DebugBreakpoint(LPCSTR Reason);
extern "C" int set_vmcs(PVOID ControlStructure);
extern "C" int remove_vmcs(PVOID ControlStructure);
extern "C" PVOID get_vmcs();
extern "C" bool start_vm();
extern "C" uint64_t readvmxbasic();
extern "C" uint8_t getphysicaladdresswidth();
extern "C" bool supportsx2apic();
extern "C" void disable_interrupts();
extern "C" void enable_interrupts();
extern "C" uint64_t __readrsp();
extern "C" uint8_t get_apic_id();
extern "C" void return_routine();
extern "C" uint64_t ipi_entry(PVOID);
extern "C" bool is_x2apic_enabled();
extern "C" void setvirtipi(PVOID VirtualizeIpiRoutine);
extern "C" bool is_apic_enabled();
extern "C" uint32_t get_xapic_id();
extern "C" bool obtain_lock(PBYTE SpinLock);
extern "C" void enter_spin_wait(PBYTE SpinLock);
extern "C" uint64_t check_performance_monitoring_version();
extern "C" void emulate_vmlaunch(uint64_t RIP, uint64_t RSP);
extern "C" uint64_t change_irql(uint64_t IRQL);
extern "C" uint64_t __cpuid__(uint64_t rax, uint64_t rcx, CPUID_REGISTERS * registers);
extern "C" uint64_t _getsec(uint64_t rax, uint64_t rbx, uint64_t rcx, void* registers);
extern "C" void _invd();
extern "C" void __crash_with_code__(uint64_t rax);