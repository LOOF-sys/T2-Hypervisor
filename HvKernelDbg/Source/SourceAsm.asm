.code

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

end