.set STACK_SIZE, 0x800
.set FORMAT_BUFFER_SIZE, 0x100

.section .text

# compute fib of n, write result to stdout with format "fib(<n>) = <result>\n"
_start:
    # setup stack
    mov $stack_top, %rsp

    # a = fib(10)
    mov $0x0A, %rdi
    call fib

    mov %rax, %r12  # _12 = a

    # write(1, format_string_0, FORMAT_STRING_0_LENGTH)
    mov $0x01, %rdi
    mov $format_string_0, %rsi
    mov $FORMAT_STRING_0_LENGTH, %rdx
    call write

    # a = itoa(10, format_buffer, FORMAT_BUFFER_SIZE)
    mov $0x0A, %rdi
    mov $format_buffer, %rsi
    mov $FORMAT_BUFFER_SIZE, %rdx
    call itoa

    # write(1, format_buffer, a)
    mov $0x01, %rdi
    mov $format_buffer, %rsi
    mov %rax, %rdx
    call write

    # write(1, format_string_1, FORMAT_STRING_1_LENGTH)
    mov $0x01, %rdi
    mov $format_string_1, %rsi
    mov $FORMAT_STRING_1_LENGTH, %rdx
    call write

    # a = itoa(_12, format_buffer, FORMAT_BUFFER_SIZE)
    mov %r12, %rdi
    mov $format_buffer, %rsi
    mov $FORMAT_BUFFER_SIZE, %rdx
    call itoa

    # write(1, format_buffer, a)
    mov $0x01, %rdi
    mov $format_buffer, %rsi
    mov %rax, %rdx
    call write

    # write(1, format_string_2, FORMAT_STRING_2_LENGTH)
    mov $0x01, %rdi
    mov $format_string_2, %rsi
    mov $FORMAT_STRING_2_LENGTH, %rdx
    call write

    # exit(0)
    xor %rdi, %rdi
    call exit

# int fib(int n)
fib:
    # save base pointer
    push %rbp

    # set base pointer
    mov %rsp, %rbp

    # save registers
    push %rbx

    mov $0x00, %rax # a = 0
    mov $0x01, %rbx # b = 1

.loop:
    cmp $0x00, %rdi
    jle .done       # if n <= 0, goto .done

    mov %rax, %rcx  # c = a
    add %rbx, %rcx  # c += b

    mov %rbx, %rax  # a = b
    mov %rcx, %rbx  # b = c

    dec %rdi        # n--

    jmp .loop

.done:
    # restore registers
    pop %rbx

    # restore base pointer
    pop %rbp

    # return
    retn

# int itoa(int value, char *buffer, int count)
itoa:
    # save base pointer
    push %rbp

    # set base pointer
    mov %rsp, %rbp

    # save registers
    push %rbx

    mov %rdx, %r8   # _8 = count

    mov %rdx, %rcx  # c = count
    dec %rcx        # c--

    mov %rdi, %rax  # a = value

    mov $0x00, (%rsi, %rcx) # buffer[c] = 0
    dec %rcx                # c--

.loop:
    cmp $0x00, %rcx
    jl .done        # if c < 0, goto .done

    xor %rdx, %rdx  # d = 0
    mov $0x0A, %rbx # b = 10
    div %rbx        # a = a / b, d = a % b

    add $'0', %dl   # d += '0'

    mov %dl, (%rsi, %rcx)   # buffer[c] = d
    dec %rcx                # c--

    test %rax, %rax
    jnz .loop   # if a != 0, goto .loop

.done:
    mov %r8, %rax   # a = _8
    sub %rcx, %rax  # a -= c
    dec %rax        # a--

    mov %rsi, %r8   # _8 = buffer

    mov %rsi, %r9   # _9 = buffer
    add %rcx, %r9   # _9 += c
    inc %r9         # _9++

    xor %rcx, %rcx  # c = 0

.shift_loop:
    cmp %rax, %rcx
    jge .shift_done # if c >= a, goto .shift_done

    mov (%r9), %bl  # b = *_9
    mov %bl, (%r8)  # *_8 = b

    inc %r8     # _8++
    inc %r9     # _9++
    inc %rcx    # c++

    jmp .shift_loop

.shift_done:
    # restore registers
    pop %rbx

    # restore base pointer
    pop %rbp

    # return
    retn

# void write(int fd, const void *buffer, int count)
write:
    mov $0x01, %rax # a = 1
    syscall         # write
    retn

# void exit(int value)
exit:
    mov $0x3C, %rax # a = 60
    syscall         # exit

.section .bss

format_buffer:
    .fill FORMAT_BUFFER_SIZE, 0x00

stack_end:
    .fill STACK_SIZE, 0x00
stack_top:

.section .rodata

format_string_0:
    .string "fib("
format_string_1:
    .string ") = "
format_string_2:
    .string "\n"

.set FORMAT_STRING_0_LENGTH, (.sub (.length format_string_0), 0x01)
.set FORMAT_STRING_1_LENGTH, (.sub (.length format_string_1), 0x01)
.set FORMAT_STRING_2_LENGTH, (.sub (.length format_string_2), 0x01)
