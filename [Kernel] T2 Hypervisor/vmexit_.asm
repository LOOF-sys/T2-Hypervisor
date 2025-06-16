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
	lea rcx, [rsp] ; load stack argument (VMEXIT_REGISTERS*) before call to avoid having to realign everything
	sub rsp, 32 ; setup for MSVC stack
	mov [rsp], rcx ; VMEXIT_REGISTERS* registers
	call cvmexit_handler
	add rsp, 32
	
	; write instruction pointer
	mov rax, 681Eh
	mov rcx, [rsp+16] ; retrieve incremented instruction pointer
	vmwrite rax, rcx ; write instruction pointer
	
	; exiting vm exit handler
	add rsp, 24
	popaq
	vmresume
	int 3 ; vmresume failed
	ret
vmexit_handler endp

_fake_vm_entry proc
	mov rax, 681Eh
	vmread rcx, rax ; Guest RIP
	mov rax, 681Ch
	vmread rdx, rax ; Guest RSP
	mov rsp, rdx
	jmp rcx
_fake_vm_entry endp

_throw_dbg_exception_ proc
	int 3
	int 3
	ret
_throw_dbg_exception_ endp

_getsec proc
	mov rax, rcx
	mov rbx, [rdx]
	mov rcx, [r8]
	getsec
	mov [rdx], rbx
	mov [r8], rcx
	ret ; rax is returned
_getsec endp

_invd proc
	invd
	ret
_invd endp

__cpuid__ proc
	mov r10, rdx
	mov rax, rcx
	mov rbx, [r10]
	mov rcx, [r8]
	mov rdx, [r9]
	cpuid
	mov [r10], rbx
	mov [r8], rcx
	mov [r9], rdx
	ret ; rax is returned
__cpuid__ endp

__crash_with_code__ proc
	mov rax, rcx
	int 3
	ret
__crash_with_code__ endp

end