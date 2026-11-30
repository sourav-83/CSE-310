format ELF executable 3
entry main
segment readable writeable
segment readable executable
main:
	PUSH EBP
	MOV EBP, ESP
	SUB ESP, 4
.L1:
	MOV EAX, 0       ; Line 3
	PUSH EAX
	MOV EAX, [EBP-4]       ; Line 3
	POP EDX
	CMP EAX, EDX
	JG .L8
	JMP .L10
.L8:
	MOV EAX, 1       ; Line 3
	JMP .L9
.L10:
	MOV EAX, 0
.L9:
	CMP EAX, 0
	JNE .L5
	JMP .L4
.L4:
	MOV EAX, 10       ; Line 3
	PUSH EAX
	MOV EAX, [EBP-4]       ; Line 3
	POP EDX
	CMP EAX, EDX
	JL .L11
	JMP .L13
.L11:
	MOV EAX, 1       ; Line 3
	JMP .L12
.L13:
	MOV EAX, 0
.L12:
	CMP EAX, 0
	JNE .L5
	JMP .L7
.L5:
	MOV EAX, 1       ; Line 3
	JMP .L6
.L7:
	MOV EAX, 0
.L6:
	CMP EAX, 0
	JE .L2       ; Line 3
.L14:
	MOV EAX, 100       ; Line 4
	MOV [EBP-4], EAX
	PUSH EAX
	POP EAX
	JMP .L3
.L2:
.L15:
	MOV EAX, 200       ; Line 6
	MOV [EBP-4], EAX
	PUSH EAX
	POP EAX
.L3:
.L16:
	MOV EAX, 20       ; Line 8
	PUSH EAX
	MOV EAX, [EBP-4]       ; Line 8
	POP EDX
	CMP EAX, EDX
	JG .L23
	JMP .L25
.L23:
	MOV EAX, 1       ; Line 8
	JMP .L24
.L25:
	MOV EAX, 0
.L24:
	CMP EAX, 0
	JNE .L19
	JMP .L22
.L19:
	MOV EAX, 30       ; Line 8
	PUSH EAX
	MOV EAX, [EBP-4]       ; Line 8
	POP EDX
	CMP EAX, EDX
	JL .L26
	JMP .L28
.L26:
	MOV EAX, 1       ; Line 8
	JMP .L27
.L28:
	MOV EAX, 0
.L27:
	CMP EAX, 0
	JNE .L20
	JMP .L22
.L20:
	MOV EAX, 1       ; Line 8
	JMP .L21
.L22:
	MOV EAX, 0
.L21:
	CMP EAX, 0
	JE .L17       ; Line 8
.L29:
	MOV EAX, 300       ; Line 9
	MOV [EBP-4], EAX
	PUSH EAX
	POP EAX
	JMP .L18
.L17:
.L30:
	MOV EAX, 400       ; Line 11
	MOV [EBP-4], EAX
	PUSH EAX
	POP EAX
.L18:
.L31:
	MOV EAX, 40       ; Line 13
	PUSH EAX
	MOV EAX, [EBP-4]       ; Line 13
	POP EDX
	CMP EAX, EDX
	JG .L42
	JMP .L44
.L42:
	MOV EAX, 1       ; Line 13
	JMP .L43
.L44:
	MOV EAX, 0
.L43:
	CMP EAX, 0
	JNE .L38
	JMP .L41
.L38:
	MOV EAX, 50       ; Line 13
	PUSH EAX
	MOV EAX, [EBP-4]       ; Line 13
	POP EDX
	CMP EAX, EDX
	JL .L45
	JMP .L47
.L45:
	MOV EAX, 1       ; Line 13
	JMP .L46
.L47:
	MOV EAX, 0
.L46:
	CMP EAX, 0
	JNE .L39
	JMP .L41
.L39:
	MOV EAX, 1       ; Line 13
	JMP .L40
.L41:
	MOV EAX, 0
.L40:
	CMP EAX, 0
	JNE .L35
	JMP .L34
.L34:
	MOV EAX, 60       ; Line 13
	PUSH EAX
	MOV EAX, [EBP-4]       ; Line 13
	POP EDX
	CMP EAX, EDX
	JL .L52
	JMP .L54
.L52:
	MOV EAX, 1       ; Line 13
	JMP .L53
.L54:
	MOV EAX, 0
.L53:
	CMP EAX, 0
	JNE .L48
	JMP .L51
.L48:
	MOV EAX, 70       ; Line 13
	PUSH EAX
	MOV EAX, [EBP-4]       ; Line 13
	POP EDX
	CMP EAX, EDX
	JG .L55
	JMP .L57
.L55:
	MOV EAX, 1       ; Line 13
	JMP .L56
.L57:
	MOV EAX, 0
.L56:
	CMP EAX, 0
	JNE .L49
	JMP .L51
.L49:
	MOV EAX, 1       ; Line 13
	JMP .L50
.L51:
	MOV EAX, 0
.L50:
	CMP EAX, 0
	JNE .L35
	JMP .L37
.L35:
	MOV EAX, 1       ; Line 13
	JMP .L36
.L37:
	MOV EAX, 0
.L36:
	CMP EAX, 0
	JE .L32       ; Line 13
.L58:
	MOV EAX, 500       ; Line 14
	MOV [EBP-4], EAX
	PUSH EAX
	POP EAX
	JMP .L33
.L32:
.L59:
	MOV EAX, 600       ; Line 16
	MOV [EBP-4], EAX
	PUSH EAX
	POP EAX
.L33:
.L60:
	MOV EAX, [EBP-4]       ; Line 17
	CALL print_number
.L61:
	MOV EAX, 0       ; Line 19
	JMP .L63
.L62:
.L63:
	ADD ESP, 4
	POP EBP
	MOV EAX,1
	XOR EBX, EBX
	INT 0x80
	POP EBP
	RET
;-------------------------------
;         print library         
;-------------------------------
print_number:
    push eax
    push ebx
    push ecx
    push edx
    push esi
    push edi

    sub esp, 32             ; local buffer

    test eax, eax
    jns .positive

    ; print '-'
    push eax

    sub esp, 1
    mov byte [esp], '-'

    mov eax, 4              ; sys_write
    mov ebx, 1              ; stdout
    mov ecx, esp
    mov edx, 1
    int 0x80

    add esp, 1
    pop eax

    neg eax

.positive:
    mov ebx, 10

    lea esi, [esp + 31]
    mov byte [esi], 10
    dec esi

.convert:
    xor edx, edx
    div ebx

    add dl, '0'
    mov [esi], dl
    dec esi

    test eax, eax
    jnz .convert

    inc esi

    lea edx, [esp + 32]
    sub edx, esi

    mov eax, 4              ; sys_write
    mov ebx, 1              ; stdout
    mov ecx, esi
    int 0x80

    add esp, 32

    pop edi
    pop esi
    pop edx
    pop ecx
    pop ebx
    pop eax
    ret
;-------------------------------
