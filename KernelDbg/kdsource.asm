.data

SYSCALL_RETURN_ADDRESS dq 0
SYSCALL_DETOUR_ADDRESS dq 0

; variables
extern NtSetInformationThreadTrampoline : QWORD
extern NtQueryInformationThreadTrampoline : QWORD
extern CmOpenKeyTrampoline : QWORD
extern NtOpenProcessTrampoline : QWORD
extern NtQueryInformationProcessTrampoline : QWORD
extern NtWriteFileTrampoline : QWORD
extern ObOpenObjectByPointerTrampoline : QWORD

; functions
NtSetInformationThreadCallback proto C
CmOpenKeyCallback proto C
NtQueryInformationThreadCallback proto C
NtOpenProcessCallback proto C
NtQueryInformationProcessCallback proto C
NtWriteFileCallback proto C
ObOpenObjectByPointerCallback proto C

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

; old hook setup
NtSetInformationThreadHook proc
	; save context because ntos demands it
	push rbx ; + 48
	push rsi ; + 40
	push rdi ; + 32
	push r12 ; + 24
	push r13 ; + 16
	push r14 ; + 8
	push r15 ;
	
	; actual function
	sub rsp, 56
	mov [rsp], rcx ; HANDLE ThreadHandle
	mov [rsp+8], rdx ; THREADINFOCLASS ThreadInformationClass
	mov [rsp+16], r8 ; PVOID ThreadInformation
	mov [rsp+24], r9 ; ULONG ThreadInformationLength
	lea rax, [rsp+40] ; NTSTATUS* Status
	mov [rsp+32], rax
	call NtSetInformationThreadCallback
	mov rbx, [rsp+40] ; rbx = *Status
	add rsp, 56
	cmp rax, 0 ; RETURN_NORMAL
	je normal_exit ; zero flag set
	jmp detoured_exit
	
	normal_exit:
	; normal exit (recover original stack)
	mov rax, rbx
	pop r15
	pop r14
	pop r13
	pop r12
	pop rdi
	pop rsi
	pop rbx
	mov rax, [NtSetInformationThreadTrampoline]
	jmp rax ; return without coming back
	
	; exit under our control
	detoured_exit:
	mov rax, rbx
	pop r15
	pop r14
	pop r13
	pop r12
	pop rdi
	pop rsi
	pop rbx ; rax passed as exit code
	ret
NtSetInformationThreadHook endp

CmOpenKeyHook proc
	; save context because ntos demands it
	push rcx ; + 80
	push rdx ; + 72
	push r8 ; + 64
	push r9 ; + 56
	push rbx ; + 48
	push rsi ; + 40
	push rdi ; + 32
	push r12 ; + 24
	push r13 ; + 16
	push r14 ; + 8
	push r15 ;
	
	; stack frame setup
	sub rsp, 48
	mov [rsp], rcx
	mov [rsp+8], rdx
	mov [rsp+16], r8
	mov [rsp+24], r9
	mov qword ptr [rsp+32], 0
	mov rax, [CmOpenKeyTrampoline]
	call rax ; setup for a post hook
	
	; second call using the same stack
	mov rcx, [rsp+128]
	mov rdx, [rsp+120]
	mov r8, [rsp+112]
	mov r9, [rsp+104]
	mov [rsp], rcx
	mov [rsp+8], rdx
	mov [rsp+16], r8
	mov [rsp+24], r9
	mov qword ptr [rsp+32], 0
	mov [rsp+40], rax ; 6th argument is ntstatus from previous call
	call CmOpenKeyCallback ; return is the status code
	add rsp, 48
	
	; recover stack and leave
	pop r15
	pop r14
	pop r13
	pop r12
	pop rdi
	pop rsi
	pop rbx
	add rsp, 32 ; get rid of 4 saved arguments
	ret ; return rax as ntstatus
CmOpenKeyHook endp

; to make this function work, turn it into a pre-call hook that uses the old AHCODES method but return a perfect stack emulating a zero tampering call
NtQueryInformationThreadHook proc
	; save context because ntos demands it
	push rcx ; + 80
	push rdx ; + 72
	push r8 ; + 64
	push r9 ; + 56
	push rbx ; + 48
	push rsi ; + 40
	push rdi ; + 32
	push r12 ; + 24
	push r13 ; + 16
	push r14 ; + 8
	push r15 ;
	
	; stack frame setup
	sub rsp, 64
	mov [rsp], rcx
	mov [rsp+8], rdx
	mov [rsp+16], r8
	mov [rsp+24], r9
	mov rax, [rsp+192] ; load 5th argument from original stack
	mov [rsp+32], rax
	lea rax, [rsp+48] ; load NTSTATUS return 6th argument
	mov [rsp+40], rax
	mov rax, [NtQueryInformationThreadCallback]
	call rax ; setup for a post hook
	cmp rax, 0
	je exit_no_detour ; if ReturnValue == RETURN_NORMAL goto exit_no_detour
	mov rax, [rsp+48] ; load NTSTATUS for detoured return
	add rsp, 64
	
	; recover stack and leave with detoured result
	pop r15
	pop r14
	pop r13
	pop r12
	pop rdi
	pop rsi
	pop rbx
	add rsp, 32 ; get rid of 4 saved arguments
	ret ; return rax as ntstatus
	
	exit_no_detour:
	add rsp, 64
	pop r15
	pop r14
	pop r13
	pop r12
	pop rdi
	pop rsi
	pop rbx	
	pop r9
	pop r8
	pop rdx
	pop rcx
	mov rax, [NtQueryInformationThreadTrampoline]
	jmp rax ; return as if nothing happened
NtQueryInformationThreadHook endp

NtOpenProcessHook proc
	; save context because ntos demands it
	push rcx ; + 80
	push rdx ; + 72
	push r8 ; + 64
	push r9 ; + 56
	push rbx ; + 48
	push rsi ; + 40
	push rdi ; + 32
	push r12 ; + 24
	push r13 ; + 16
	push r14 ; + 8
	push r15 ;
	
	; stack frame setup
	sub rsp, 48
	mov [rsp], rcx
	mov [rsp+8], rdx
	mov [rsp+16], r8
	mov [rsp+24], r9
	mov rax, [NtOpenProcessTrampoline]
	call rax ; setup for a post hook
	
	; second call using the same stack
	mov rcx, [rsp+128]
	mov rdx, [rsp+120]
	mov r8, [rsp+112]
	mov r9, [rsp+104]
	mov [rsp], rcx
	mov [rsp+8], rdx
	mov [rsp+16], r8
	mov [rsp+24], r9
	mov [rsp+32], rax ; 6th argument is ntstatus from previous call
	call NtOpenProcessCallback ; return is the status code
	add rsp, 48
	
	; recover stack and leave
	pop r15
	pop r14
	pop r13
	pop r12
	pop rdi
	pop rsi
	pop rbx
	add rsp, 32 ; get rid of 4 saved arguments
	ret ; return rax as ntstatus
NtOpenProcessHook endp

NtQueryInformationProcessHook proc
	; save context because ntos demands it
	push rcx ; + 80
	push rdx ; + 72
	push r8 ; + 64
	push r9 ; + 56
	push rbx ; + 48
	push rsi ; + 40
	push rdi ; + 32
	push r12 ; + 24
	push r13 ; + 16
	push r14 ; + 8
	push r15 ;
	
	; stack frame setup
	sub rsp, 48
	mov [rsp], rcx
	mov [rsp+8], rdx
	mov [rsp+16], r8
	mov [rsp+24], r9
	mov rax, [rsp+176]
	mov [rsp+32], rax
	mov rax, [NtQueryInformationProcessTrampoline]
	call rax ; setup for a post hook
	
	; second call using the same stack
	mov rcx, [rsp+128]
	mov rdx, [rsp+120]
	mov r8, [rsp+112]
	mov r9, [rsp+104]
	mov [rsp], rcx
	mov [rsp+8], rdx
	mov [rsp+16], r8
	mov [rsp+24], r9
	mov r10, [rsp+176]
	mov [rsp+32], r10
	mov [rsp+40], rax ; 6th argument is ntstatus from previous call
	call NtQueryInformationProcessCallback ; return is the status code
	add rsp, 48
	
	; recover stack and leave
	pop r15
	pop r14
	pop r13
	pop r12
	pop rdi
	pop rsi
	pop rbx
	add rsp, 32 ; get rid of 4 saved arguments
	ret ; return rax as ntstatus
NtQueryInformationProcessHook endp

NtWriteFileHook proc
	; save context because ntos demands it
	push rcx ; + 80
	push rdx ; + 72
	push r8 ; + 64
	push r9 ; + 56
	push rbx ; + 48
	push rsi ; + 40
	push rdi ; + 32
	push r12 ; + 24
	push r13 ; + 16
	push r14 ; + 8
	push r15 ;
	
	; stack frame setup
	sub rsp, 80
	mov [rsp], rcx
	mov [rsp+8], rdx
	mov [rsp+16], r8
	mov [rsp+24], r9
	mov rax, [rsp+208]
	mov [rsp+32], rax
	mov rax, [rsp+216]
	mov [rsp+40], rax
	mov rax, [rsp+224]
	mov [rsp+48], rax
	mov rax, [rsp+232]
	mov [rsp+56], rax
	mov rax, [rsp+240]
	mov [rsp+64], rax
	mov rax, [NtWriteFileTrampoline]
	call rax ; setup for a post hook
	
	; second call using the same stack
	mov rcx, [rsp+160]
	mov rdx, [rsp+152]
	mov r8, [rsp+144]
	mov r9, [rsp+136]
	mov [rsp], rcx
	mov [rsp+8], rdx
	mov [rsp+16], r8
	mov [rsp+24], r9
	mov r10, rax
	mov rax, [rsp+208]
	mov [rsp+32], rax
	mov rax, [rsp+216]
	mov [rsp+40], rax
	mov rax, [rsp+224]
	mov [rsp+48], rax
	mov rax, [rsp+232]
	mov [rsp+56], rax
	mov rax, [rsp+240]
	mov [rsp+64], rax
	mov [rsp+72], r10 ; 10th argument is ntstatus from previous call
	call NtWriteFileCallback ; return is the status code
	add rsp, 80
		
	; recover stack and leave
	pop r15
	pop r14
	pop r13
	pop r12
	pop rdi
	pop rsi
	pop rbx
	add rsp, 32 ; get rid of 4 saved arguments
	ret ; return rax as ntstatus
NtWriteFileHook endp

; AHCODES prehook
ObOpenObjectByPointerHook proc
	push rcx ; + 80
	push rdx ; + 72
	push r8 ; + 64
	push r9 ; + 56
	push rbx ; + 48
	push rsi ; + 40
	push rdi ; + 32
	push r12 ; + 24
	push r13 ; + 16
	push r14 ; + 8
	push r15 ;
	
	sub rsp, 72
	mov [rsp], rcx
	mov [rsp+8], rdx
	mov [rsp+16], r8
	mov [rsp+24], r9
	mov rax, [rsp+200]
	mov [rsp+32], rax
	mov rax, [rsp+208]
	mov [rsp+40], rax
	mov rax, [rsp+216]
	mov [rsp+48], rax
	lea rax, [rsp+64]
	mov [rsp+56], rax ; NTSTATUS pointer
	call ObOpenObjectByPointerCallback
	mov rbx, [rsp+64] ; retrieve stored NTSTATUS
	add rsp, 72
	cmp rax, 0
	jz exit_normal
	
	; detoured exit
	mov rax, rbx
	pop r15
	pop r14
	pop r13
	pop r12
	pop rdi
	pop rsi
	pop rbx
	add rsp, 32 ; delete the 4 saved arguments (context cant look suspicious)
	ret
	
	; exit by returning to the original function
	exit_normal:
	pop r15
	pop r14
	pop r13
	pop r12
	pop rdi
	pop rsi
	pop rbx
	pop r9
	pop r8
	pop rdx
	pop rcx
	mov rax, [ObOpenObjectByPointerTrampoline]
	jmp rax
ObOpenObjectByPointerHook endp

set_syscall_return proc
	mov [SYSCALL_RETURN_ADDRESS], rcx
	ret
set_syscall_return endp

set_syscall_address proc
	mov [SYSCALL_DETOUR_ADDRESS], rcx
	ret
set_syscall_address endp

end