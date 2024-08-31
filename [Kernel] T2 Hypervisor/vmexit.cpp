#include "source.hpp"
#include "functions.hpp"
using namespace functions;

extern "C" void cvmexit_handler(VMEXIT_REGISTERS* registers)
{
	uint64_t ExitReason = registers->exit_reason;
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
	}
	default: // unsupported
		__debugbreak();
	}
	registers->rip = registers->rip + registers->instruction_length;
}

void increment_instruction_pointer()
{

}