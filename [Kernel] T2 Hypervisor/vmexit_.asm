.data

.code

cvmexit_handler proto C
rdmsr_vmexit proto C
wrmsr_vmexit proto C
vmcall_vmexit proto C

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

; VMX operation
; Hypervisor main handler
vmexit_handler proc
	cli
	pushaq
	sub rsp, 24
	mov rax, 681Eh ; get instruction pointer
	vmread rcx, rax
	mov [rsp+16], rcx ; rip
	
	; get exit reason
	mov rax, 4402h
	vmread rcx, rax
	and rcx, 0ffffh
	mov [rsp+8], rcx ; exit reason
	
	; get instruction length
	mov rax, 440Ch
	vmread rcx, rax
	mov [rsp], rcx
	
	; stdcall conversion
	lea rcx, [rsp]
	call cvmexit_handler
	
	; write instruction pointer
	mov rax, 681Eh
	mov rcx, [rsp+8]
	vmwrite rax, rcx ; write instruction pointer
	
	; exiting vm exit handler
	popaq
	sti
	vmresume
	int 3 ; vmresume failed
	ret
vmexit_handler endp

__cpuid__ proc export
mov rax, rcx
mov rcx, rdx
cpuid
mov [r8], rbx
mov [r8], rcx
mov [r8], rdx
ret ; rax is returned
__cpuid__ endp

end