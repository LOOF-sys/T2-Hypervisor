.data

.code

vmexit_finished proto C
increment_rip proto C

pushaq MACRO
    push rax ; [rsp + 112]
    push rcx ; [rsp + 104]
    push rdx ; [rsp + 96]
    push rbx ; [rsp + 88]
    push rbp ; [rsp + 80]
    push rsi ; [rsp + 72]
    push rdi ; [rsp + 64]
    push r8 ; [rsp + 56]
    push r9 ; [rsp + 48]
    push r10 ; [rsp + 40]
    push r11 ; [rsp + 32]
    push r12 ; [rsp + 24]
    push r13 ; [rsp + 16]
    push r14 ; [rsp + 8]
    push r15 ; [rsp]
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

rdmsr_vmexit proc export
	mov rcx, r9
	rdmsr
	add rsp, 32
	mov [rsp + 112], rax
	mov [rsp + 96], rdx
	sub rsp, 32
	jmp increment_rip
rdmsr_vmexit endp

wrmsr_vmexit proc export
	mov rax, r8
	mov rcx, r9
	mov rdx, r11
	wrmsr
	jmp increment_rip
wrmsr_vmexit endp

end