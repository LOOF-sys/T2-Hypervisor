.data

SYSCALL_RETURN_ADDRESS dq 0
SYSCALL_DETOUR_ADDRESS dq 0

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

_enable proc
	sti
	ret
_enable endp

_disable proc
	cli
	ret
_disable endp

; untested
; syscall numbers 0x7000 - 0x7100 reserved for illegal use
; rcx, rdx, r8, r9, r10 & r11 are all reserved + obviously the others ones used for stack cookies etc
_syscall proc
	; setup & check for valid syscall number using windows reserved slot
	swapgs
	mov r12, 7000h
	cmp rax, r12
	jae condition1
	
	; rax < 0x7000
	jmp skip
	
	; rax >= 0x7000
	condition1:
	mov r12, 7100h
	cmp rax, r12
	jbe detour
	
	; rax > 0x7100 (idk how this can happen)
	jmp skip
	
	; rax <= 0x7100
	detour:
	mov r12, [SYSCALL_DETOUR_ADDRESS]
	mov gs:[10h], rsp ; store original rsp
	mov rsp, gs:[1A8h] ; use windows syscall stack
	push rcx
	push r10
	push r11
	sub rsp, 8 ; padding space
	call r12
	add rsp, 8
	pop r11
	pop r10
	pop rcx
	mov rsp, gs:[10h]
	swapgs
	sysret
	
	; normal syscall
	skip:
	mov r12, [SYSCALL_RETURN_ADDRESS]
	swapgs ; revert it so that the original syscall handler doesnt break
	jmp r12 ; exit to normal syscall handler
_syscall endp

set_syscall_return proc
	mov [SYSCALL_RETURN_ADDRESS], rcx
	ret
set_syscall_return endp

set_syscall_address proc
	mov [SYSCALL_DETOUR_ADDRESS], rcx
	ret
set_syscall_address endp

end