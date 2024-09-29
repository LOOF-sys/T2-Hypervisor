#include "hdefs.hpp"
#include <intrin.h>

constexpr uint64_t offset = FIELD_OFFSET(VMEXIT_REGISTERS, rax);

extern "C" void __stdcall cvmexit_handler(VMEXIT_REGISTERS * registers)
{
	uint64_t ExitReason = registers->exit_reason & 0xFFFF;
	switch (ExitReason)
	{
	case EXIT_CODE_CPUID:
	{
		CPUID_REGISTERS cpuid_registers = {};
		uint64_t rax = __cpuid__(registers->rax, registers->rcx, &cpuid_registers);
		registers->rax = rax;
		registers->rbx = cpuid_registers.rbx;
		registers->rcx = cpuid_registers.rcx;
		registers->rdx = cpuid_registers.rdx;
		break;
	}
	case EXIT_CODE_GETSEC:
	{
		GETSEC_REGISTERS getsec_registers = {};
		uint64_t rax = _getsec(registers->rax, registers->rbx, registers->rcx, &getsec_registers);
		registers->rax = rax;
		registers->rbx = getsec_registers.rbx;
		registers->rcx = getsec_registers.rcx;
		registers->rdx = getsec_registers.rdx;
		break;
	}
	case EXIT_CODE_INVD:
	{
		_invd(); // invalidate caches
		break;
	}
	case EXIT_CODE_XSETBV:
	{
		uint64_t xcr_value = (registers->rax | (registers->rdx << 32));
		_xsetbv(registers->rcx, xcr_value);
		break;
	}
	case EXIT_CODE_WRMSR:
	{
		uint64_t msr_value = (registers->rax | (registers->rdx << 32));
		__writemsr(registers->rcx, msr_value);
		break;
	}
	case EXIT_CODE_RDMSR:
	{
		uint64_t value = __readmsr(registers->rcx);
		registers->rax = value & (0xffffffff);
		registers->rdx = value >> 32;
		break;
	}
	case EXIT_CODE_VMCALL:
	{
		registers->rax = 0xFAC4;
		break;
	}
	case EXIT_CODE_TRIPLE_FAULT:
	{
		std::cout << "Triple fault" << std::endl;
		break;
	}
	default: // unsupported
		std::cout << "Default" << std::endl;
		break;
	}
	registers->rip = registers->rip + registers->instruction_length;
}

int main()
{
    std::cout << "Hello World!\n";
}