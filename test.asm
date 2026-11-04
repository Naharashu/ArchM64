_start:
	vmvqw vr0 41
	vmvqw vr1 1
	vaddqw vr0 vr1
	mv r0 3.14
	mv r1 0.01
	fadd r0 r1
	mv r0 65
	woutb r0 0
 	hlt
