#include "source.hpp"
#include "functions.hpp"

// cpuid vmexit handler
void cpuid_callback(uint64_t rax)
{
	KernelPrint("cpuid with %p\n", rax);
}

// initialize optional c++ vmexit callback handlers that will be invoked after the vmexit is handled
void vmexits_init()
{

}