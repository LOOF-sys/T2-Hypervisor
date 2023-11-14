.code

EnableVMX proc
vmxon qword ptr [rcx] ; because intel wants a memory operand so, we pass a pointer to the pointer of the page
ret
EnableVMX endp

SetVirtualMachine proc
vmptrld qword ptr [rcx]
ret
SetVirtualMachine endp

GetVirtualMachine proc
sub rsp, 16 ; allocate 8 bytes and a poitner, first 8 bytes being the return value and the pointer being the reference to the return value's address
mov rax, rsp ; rax contains the address pointing to the lower half of the stack allocation (effective address pointer)
add rax, 8 ; increment rax up to point to the upper half of the stack allocation (return value)
mov [rsp], rax ; loads the effective address to the upper half of the stack
vmptrst qword ptr [rsp]
mov rax, [rsp+8] ; the vmcs pointer is stored onto the stack from the previous operation so we copy it into rax and return
add rsp, 16
ret
GetVirtualMachine endp

StartVirtualMachine proc
vmlaunch
jz error ; if vmlaunch fails, jump to the handler block
mov rax, 1
ret
error:
mov rax, 0
ret
StartVirtualMachine endp

DebugBreakpoint proc ; 1 parameter moved to rcx to signify the error reason
int 3
ret
DebugBreakpoint endp

end