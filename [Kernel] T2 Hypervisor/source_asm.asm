.data

virtIpi dq 0

.code
pushaq MACRO
    push rax
    push rcx
    push rdx
    push rbx
    push rbp
    push rsi
    push rdi
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15
ENDM

popaq MACRO
    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rdi
    pop rsi
    pop rbp
    pop rbx
    pop rdx
    pop rcx
    pop rax
ENDM

enable_vmx proc
mov r8, rcx ; store argument
mov rax, cr0
and rax, 1 ; PE bit (bit 0)
cmp rax, 0
mov rbx, 1
jz error ; if physical address mode is enabled then vmx cant proceed
mov rax, cr4
or rax, 2000h ; enable VMX (bit 13)
mov cr4, rax
xor rax, rax
mov rcx, 0C0000080h
rdmsr
xor rcx, rcx
shl rdx, 32
or rcx, rax
or rcx, rdx
mov rax, 400h
not rax
and rcx, rax ; disable IA32_EFER.LMA (32 bit mode)
mov rax, rcx
mov rdx, rcx
shr rdx, 32
mov rcx, 0C0000080h
wrmsr
vmxon qword ptr [r8] ; [] indicates that its a memory operand, it does not indicate we are indexing
mov rbx, 2
jb error ; CF flag set if vmxon fails
xor rax, rax
ret
error:
mov rax, rbx ; rbx is the error code register
ret
enable_vmx endp

remove_vmcs proc
vmclear qword ptr [rcx]
jz fail
mov rax, 0
ret
fail:
mov rax, 1
ret
remove_vmcs endp

readvmxbasic proc
xor rax, rax
mov rcx, 480h ; IA32_VMX_BASIC
rdmsr
xor rcx, rcx
shl rdx, 32
or rcx, rax
or rcx, rdx
mov rax, rcx
ret
readvmxbasic endp

set_vmcs proc
vmptrld qword ptr [rcx] ;
mov rbx, 1
jb fail
mov rbx, 2
jz fail
xor rax, rax
ret
fail:
mov rax, rbx
ret
set_vmcs endp

getphysicaladdresswidth proc
mov rax, 80000008h
cpuid
and rax, 0FFh
ret
getphysicaladdresswidth endp

is_apic_enabled proc
mov rcx, 1Bh
rdmsr
xor rcx, rcx
shl rdx, 32
or rcx, rax
or rcx, rdx
and rcx, 800h
mov rax, rcx
ret
is_apic_enabled endp

is_x2apic_enabled proc
mov rcx, 1Bh
rdmsr
xor rcx, rcx
shl rdx, 32
or rcx, rax
or rcx, rdx
and rcx, 400h
mov rax, rcx
ret
is_x2apic_enabled endp

supportsx2apic proc
mov rax, 1
cpuid
and rcx, 200000h
cmp rcx, 0
jz zero
mov rax, 1
ret
zero:
mov rax, 0
ret
supportsx2apic endp

disable_interrupts proc
cli
ret
disable_interrupts endp

enable_interrupts proc
sti
ret
enable_interrupts endp

get_vmcs proc
sub rsp, 8
vmptrst qword ptr [rsp]
mov rax, [rsp]
add rsp, 8
ret
get_vmcs endp

start_vm proc ; passes the current thread to the VM
vmlaunch
jz error ; check to see what kind of failure
fatal:
mov rax, 1 ; failure with no error code (check all pre-launch requirements)
ret
error: ; failed with error code
mov rax, 0
ret
start_vm endp

getldtselector proc
sldt rax
ret
getldtselector endp

getgdt proc
sgdt qword ptr [rcx]
ret
getgdt endp

getidt proc
sidt qword ptr [rcx]
ret
getidt endp

DebugBreakpoint proc ; 1 parameter moved to rcx to signify the error reason
int 3
ret
DebugBreakpoint endp

get_apic_id proc
mov rax, 1
cpuid
and rbx, 0FF000000h ; zero out all bits except for the APIC ID
mov rax, rbx
ret
get_apic_id endp

get_xapic_id proc
mov rax, 0Bh
cpuid
mov rax, rdx
ret
get_xapic_id endp

__readrsp proc
mov rax, rsp
ret
__readrsp endp

__readcs proc
mov eax, cs
ret
__readcs endp

__readds proc
mov eax, ds
ret
__readds endp

__reades proc
mov eax, es
ret
__reades endp

__readfs proc
mov eax, fs
ret
__readfs endp

__readgs proc
mov eax, gs
ret
__readgs endp

__readss proc
mov eax, ss
ret
__readss endp

__readtr proc
str rax
ret
__readtr endp

setvirtipi proc
mov virtIpi, rcx
ret
setvirtipi endp

obtain_lock proc ; tries to lock the bus and checks if successful with bit operation
cmp qword ptr [rcx], 1
jne valid
xor rax, rax
ret
valid:
mov rax, 0
mov rbx, 1
cmp rax, rbx ; set CF to 1
lock bts qword ptr [rcx], rax
jnc locked
xor rax, rax
ret
locked:
mov rax, 1
ret
obtain_lock endp

enter_spin_wait proc
mov r8, cr8
mov r9, 15 ; disable all interrupts
mov cr8, r9
jmp spin
spinlocked:
pause
spin:
cmp qword ptr [rcx], 1
je spinlocked ; spinlock is locked (set to 1)
mov rax, 0
mov rbx, 1
cmp rax, rbx ; set CF to 1
lock bts qword ptr [rcx], rax ; sets the CF flag to the specified bit of [rcx] (0) and then sets the specified bit to 1
jnc locked ; check if CF = 0
pause
jmp spin
locked:
mov cr8, r8
xor rax, rax
ret
enter_spin_wait endp

ipi_entry proc
mov rcx, rsp
sub rsp, 32 ; preserve return address and registers
; first [rsp] slot is taken by the function
mov [rsp + 8], rbp
mov [rsp + 16], rsi
mov [rsp + 24], rdi
call virtIpi
add rsp, 32
ret ; returns only if it failed, return value is the error code the cpu provided for vmlaunch
ipi_entry endp

return_routine proc
sub rsp, 32 ; repair stack and return
mov rbp, [rsp + 8]
mov rsi, [rsp + 16]
mov rdi, [rsp + 24]
add rsp, 32
xor rax, rax
ret
return_routine endp

change_irql proc
mov rax, cr8
mov cr8, rcx
ret
change_irql endp

check_performance_monitoring_version proc ; version = 1 for 11th gen cpu
mov rax, 0Ah
cpuid
and rax, 0FFh
ret
check_performance_monitoring_version endp

emulate_vmlaunch proc ; jumps to return_routine
mov rsp, rdx ; rsp
jmp rcx ; rip
emulate_vmlaunch endp

kernelprint proc
mov r9, r8
mov r8, rdx
mov rcx, [rcx + 8]
mov rax, 1
int 2Dh ; shitty windows dbg callback
ret
kernelprint endp

end