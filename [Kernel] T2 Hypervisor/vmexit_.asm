.data

.code

rdmsr_vmexit proto C
wrmsr_vmexit proto C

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
	;cli
	pushaq ; save guest state
	sub rsp, 32

	; setup vmexit handler state
	mov r8, rax
	mov r9, rcx
	mov r10, rbx
	mov r11, rdx
	mov r12, rsi
	mov r13, rdi
	mov r14, rbp
	mov rax, 0681Eh ; VMX_GUESTSTATE_RIP
	lea rcx, [rsp + 8] ; RIP
	vmread qword ptr [rcx], rax

	; read Exit Reason
	mov rax, 04402h ; VMX_EXITINFORMATION_EXIT_REASON
	lea rcx, [rsp + 16] ; Exit Reason
	vmread qword ptr [rcx], rax

	; vmexit codes handler
		; retrieve codes
		mov rax, [rcx] ; Exit Reason
		and rax, 0FFFFh ; VmExitReason & EXIT_REASON_BASIC_EXIT_REASON

		; CPUID
		mov rcx, 10 ; EXIT_CODE_CPUID
		cmp rax, rcx ; ExitCode == EXIT_CODE_CPUID
		je cpuid_vmexit
	
		; GETSEC
		mov rcx, 11 ; EXIT_CODE_GETSEC
		cmp rax, rcx ; ExitCode == EXIT_CODE_GETSEC
		je getsec_vmexit
	
		; INVD
		mov rcx, 13 ; EXIT_CODE_INVD
		cmp rax, rcx
		je invd_vmexit
		
		; XSETBV
		mov rcx, 55 ; EXIT_CODE_XSETBV
		cmp rax, rcx
		je xsetbv_vmexit
		
		; RDMSR
		mov rcx, 31 ; EXIT_CODE_RDMSR
		cmp rax, rcx
		jmp rdmsr_vmexit
		
		; WRMSR
		mov rcx, 32 ; EXIT_CODE_WRMSR
		cmp rax, rcx
		jmp wrmsr_vmexit
		
		; unsupported vmexit
		int 3
		jmp increment_rip
	jmp vmexit_finished

	; cpuid caused the vmexit
	cpuid_vmexit:
		mov rax, r8
		mov rcx, r9
		mov rbx, r10
		mov rdx, r11
		cpuid
		add rsp, 32 ; align stack with the saved registers
		mov [rsp + 112], rax
		mov [rsp + 88], rbx
		mov [rsp + 104], rcx
		mov [rsp + 96], rdx
		sub rsp, 32
	jmp increment_rip
	
	; getsec caused vmexit
	getsec_vmexit:
		mov rbx, r10
		getsec
		add rsp, 32 ; align stack with the saved registers
		mov [rsp + 112], rax
		sub rsp, 32
	jmp increment_rip
	
	invd_vmexit:
		invd
	jmp increment_rip
	
	xsetbv_vmexit:
		mov rax, r8
		mov rcx, r9
		mov rdx, r11
		xsetbv
	jmp increment_rip
	
	; if hit then stack corruption or hook/interrupt happened
	int 3
	ret
vmexit_handler endp

; increment the instruction pointer on default exits
increment_rip proc export
	mov rcx, [rsp + 8] ; load saved VMX_GUESTSTATE_RIP
	mov rdx, 0440Ch ; VMX_EXITINFORMATION_VM_EXIT_INSTRUCTION_LENGTH
	lea rax, [rsp + 24] ; instruction length
	vmread qword ptr [rax], rdx
	mov r8, [rax] ; Instruction size
	add rcx, r8
	mov rax, 0681Eh ; VMX_GUESTSTATE_RIP
	vmwrite rax, rcx
	jmp vmexit_finished
increment_rip endp

; vmexit handled
vmexit_finished proc export
	add rsp, 32
	popaq
	;sti
	vmresume
	ret
vmexit_finished endp

end