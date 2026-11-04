_start:
	call main
	hlt

fib:
	mv r1 0
	cmp r31 r1
	jz fib_end
	mv r1 1
	cmp r31 r1
	jz fib_end

	push r30
	push r15
	push r14
	push r2
	
	mv r30 0

	mv r15 0
	mv r14 1

	mv r2 2

	call fib_loop

	pop r2
	pop r14
	pop r15
	copy r30 r31

	pop r30


	jmp fib_end

fib_loop:
	copy r15 r30
	add r30 r14
	copy r14 r15
	copy r30 r14
	cmp r2 r31
	inc r2
	jnz fib_loop
	ret


fib_end:
	ret

main:
	rinb r31 0
	call fib
	ret
