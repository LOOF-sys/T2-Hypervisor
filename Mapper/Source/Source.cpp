#include "ntdll.h"
#include "Source.hpp"

int main()
{
	// this needs to be setup once the hypervisor is deployment ready so that any driver the usermode client needs can be mapped in
	std::cout << "Kernel Driver Mapper to map any drivers needed by the Hypervisor Usermode Component" << std::endl;
}