#include "source.hpp"

void Spoofer_HideDebugState(DWORD PID, bool state) // load hooks into ntos api for obtaining debug registers & the functions for obtaining the debug state, also patch the PE header
{

}

void Spoofer_HideTestingMode(bool state) // spoof the testing mode indicators (figure it out or be a pussy)
{

}

void Spoofer_HideKernelDriver() // if this driver is planned to be operated next to kernel anticheat this might be necessary, however it would be much more effective to just use the hypervisor
{

}