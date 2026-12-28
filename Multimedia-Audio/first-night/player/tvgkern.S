# One pixel-row of the TVG scan, in registers.
# Matches TVG_ScanFill: 8 samples, stable greater-only sort,
# winding or even-odd, coverage written as a difference array.
# rdi = args int64[10]:
#   0 act, 1 act_cnt, 2 row_top, 3 diff, 4 col_lo, 5 col_hi,
#   6 sw, 7 evenodd, 8 hit_lo, 9 hit_hi
# An edge is 5 int64s: x0, y0, dx, dy, dir. dy > 0.
# Copyright © 2026 Sean Collins, 2 Paws Machine and Engineering. SCSL.

.intel_syntax noprefix
.section .note.GNU-stack, "", @progbits
.text
.globl tvg_row
tvg_row:
    jmp .Lrow_body

.macro hit_lo_hi lo, hi
    cmp \lo, qword ptr [r15+64]
    jge 8f
    mov qword ptr [r15+64], \lo
8:
    cmp \hi, qword ptr [r15+72]
    jle 9f
    mov qword ptr [r15+72], \hi
9:
.endm

# r8 = xa, r9 = xb. Preserves rbx, rbp, r12-r15.
apply_span:
    mov rax, qword ptr [r15+48]
    shl rax, 8
    cmp r8, 0
    jge .Lxa_ok
    xor r8, r8
.Lxa_ok:
    cmp r9, rax
    jle .Lxb_ok
    mov r9, rax
.Lxb_ok:
    cmp r8, r9
    jg .Lapply_ret
    mov rax, r8
    shr rax, 8
    mov rcx, r8
    and rcx, 255
    mov rdx, r9
    shr rdx, 8
    mov rsi, r9
    and rsi, 255
    cmp rax, rdx
    jne .Lsplit
    sub rsi, rcx
    cmp rsi, 0
    jle .Lapply_ret
    cmp rax, qword ptr [r15+48]
    jge .Lapply_ret
    cmp rax, qword ptr [r15+32]
    jl .Lapply_ret
    cmp rax, qword ptr [r15+40]
    jge .Lapply_ret
    mov rdi, qword ptr [r15+24]
    mov rcx, rax
    shl rcx, 3
    add rdi, rcx
    add qword ptr [rdi], rsi
    sub qword ptr [rdi+8], rsi
    mov rcx, rax
    lea rdx, [rax+1]
    hit_lo_hi rcx, rdx
    ret
.Lsplit:
    mov r10, rdx
    mov r11, rsi
    mov rsi, 256
    sub rsi, rcx
    cmp rsi, 0
    jle .Lafter_left
    cmp rax, qword ptr [r15+48]
    jge .Lafter_left
    cmp rax, qword ptr [r15+32]
    jl .Lafter_left
    cmp rax, qword ptr [r15+40]
    jge .Lafter_left
    mov rdi, qword ptr [r15+24]
    mov rcx, rax
    shl rcx, 3
    add rdi, rcx
    add qword ptr [rdi], rsi
    sub qword ptr [rdi+8], rsi
    mov rcx, rax
    lea rdx, [rax+1]
    hit_lo_hi rcx, rdx
.Lafter_left:
    lea rcx, [rax+1]
    mov rdx, r10
    mov rsi, qword ptr [r15+32]
    cmp rcx, rsi
    jge .Lrun0_ok
    mov rcx, rsi
.Lrun0_ok:
    mov rsi, qword ptr [r15+40]
    cmp rdx, rsi
    jle .Lrun1_ok
    mov rdx, rsi
.Lrun1_ok:
    cmp rcx, rdx
    jge .Lafter_run
    mov rdi, qword ptr [r15+24]
    mov rsi, rcx
    shl rsi, 3
    add qword ptr [rdi+rsi], 256
    mov rsi, rdx
    shl rsi, 3
    sub qword ptr [rdi+rsi], 256
    hit_lo_hi rcx, rdx
.Lafter_run:
    cmp r11, 0
    jle .Lapply_ret
    cmp r10, qword ptr [r15+48]
    jge .Lapply_ret
    cmp r10, qword ptr [r15+32]
    jl .Lapply_ret
    cmp r10, qword ptr [r15+40]
    jge .Lapply_ret
    mov rdi, qword ptr [r15+24]
    mov rsi, r10
    shl rsi, 3
    add qword ptr [rdi+rsi], r11
    sub qword ptr [rdi+rsi+8], r11
    mov rcx, r10
    lea rdx, [r10+1]
    hit_lo_hi rcx, rdx
.Lapply_ret:
    ret

.Lrow_body:
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 1024
    mov r15, rdi
    mov rax, qword ptr [r15+40]
    mov qword ptr [r15+64], rax
    mov rax, qword ptr [r15+32]
    mov qword ptr [r15+72], rax
    xor r12, r12
.Lsamples:
    cmp r12, 8
    jge .Ldone
    mov rax, qword ptr [r15+16]
    mov rcx, r12
    shl rcx, 5
    add rax, rcx
    add rax, 16
    mov r13, rax
    xor r14, r14
    xor rbx, rbx
.Ledges:
    cmp rbx, qword ptr [r15+8]
    jge .Ledges_done
    mov rax, qword ptr [r15]
    mov rdi, qword ptr [rax+rbx*8]
    mov rsi, qword ptr [rdi+8]
    mov rcx, qword ptr [rdi+24]
    lea rdx, [rsi+rcx]
    cmp r13, rsi
    jl .Ledge_next
    cmp r13, rdx
    jge .Ledge_next
    mov rax, qword ptr [rdi]
    mov rcx, qword ptr [rdi+16]
    test rcx, rcx
    jz .Lhave_xi
    mov rdx, r13
    sub rdx, rsi
    imul rcx, rdx
    mov rsi, qword ptr [rdi+24]
    mov rax, rcx
    cqo
    idiv rsi
    add rax, qword ptr [rdi]
.Lhave_xi:
    cmp r14, 63
    jge .Ledge_next
    mov rcx, r14
    shl rcx, 3
    mov qword ptr [rsp+rcx], rax
    mov rax, qword ptr [rdi+32]
    mov qword ptr [rsp+512+rcx], rax
    inc r14
.Ledge_next:
    inc rbx
    jmp .Ledges
.Ledges_done:
    cmp r14, 2
    jl .Lsample_next
    xor rbx, rbx
.Lsort_i:
    cmp rbx, r14
    jge .Lsorted
    lea rcx, [rbx+1]
.Lsort_j:
    cmp rcx, r14
    jge .Lsort_i_next
    mov rax, qword ptr [rsp+rbx*8]
    mov rdx, qword ptr [rsp+rcx*8]
    cmp rax, rdx
    jle .Lno_swap
    mov qword ptr [rsp+rbx*8], rdx
    mov qword ptr [rsp+rcx*8], rax
    mov rax, qword ptr [rsp+512+rbx*8]
    mov rdx, qword ptr [rsp+512+rcx*8]
    mov qword ptr [rsp+512+rbx*8], rdx
    mov qword ptr [rsp+512+rcx*8], rax
.Lno_swap:
    inc rcx
    jmp .Lsort_j
.Lsort_i_next:
    inc rbx
    jmp .Lsort_i
.Lsorted:
    cmp qword ptr [r15+56], 1
    je .Leven
    xor r13, r13
    xor rbx, rbx
.Lwind:
    cmp rbx, r14
    jge .Lsample_next
    cmp r13, 0
    je .Lwind_add
    mov rax, rbx
    dec rax
    mov r8, qword ptr [rsp+rax*8]
    mov r9, qword ptr [rsp+rbx*8]
    call apply_span
.Lwind_add:
    mov rax, qword ptr [rsp+512+rbx*8]
    add r13, rax
    inc rbx
    jmp .Lwind
.Leven:
    mov r13, r14
    dec r13
    xor rbx, rbx
.Leo:
    cmp rbx, r13
    jge .Lsample_next
    mov r8, qword ptr [rsp+rbx*8]
    mov r9, qword ptr [rsp+rbx*8+8]
    call apply_span
    add rbx, 2
    jmp .Leo
.Lsample_next:
    inc r12
    jmp .Lsamples
.Ldone:
    add rsp, 1024
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    xor eax, eax
    ret
