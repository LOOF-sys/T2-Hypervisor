.data

.code

cvmexit_handler proto C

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
	mov [rsp+8], rcx ; exit reason
	
	; get instruction length
	mov rax, 440Ch
	vmread rcx, rax
	mov [rsp], rcx
	
	; stdcall conversion
	lea rcx, [rsp]
	sub rsp, 8 ; this function generates retardedly so +8 stack space for the stack frame to work
	call cvmexit_handler
	add rsp, 8
	
	; write instruction pointer
	mov rax, 681Eh
	mov rcx, [rsp+8]
	vmwrite rax, rcx ; write instruction pointer
	
	; exiting vm exit handler
	add rsp, 24
	popaq
	sti
	vmresume
	int 3 ; vmresume failed
	ret
vmexit_handler endp

_getsec proc
	mov rax, rcx
	mov rbx, rdx
	mov rcx, r8
	getsec
	mov [r9], rbx
	mov [r9+8], rcx
	mov [r9+16], rdx
	ret ; returned rax
_getsec endp

_invd proc
	invd
	ret
_invd endp

__cpuid__ proc
	mov rax, rcx
	mov rcx, rdx
	cpuid
	mov [r8], rbx
	mov [r8], rcx
	mov [r8], rdx
	ret ; rax is returned
__cpuid__ endp

__crash_with_code__ proc
	mov rax, rcx
	int 3
	ret
__crash_with_code__ endp

end