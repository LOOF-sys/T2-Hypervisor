#include "source.hpp"

void Syscalls_ToggleMonitoring(bool state) // change the LSTAR msr to your function and then return to the original syscall handler instead of using a kernel hook
{

}

void Syscalls_StartCommunication() // start coms to use syscall's to communicate with the driver rather then file writes
{

}