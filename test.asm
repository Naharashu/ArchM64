_start:
	mv r31 0
	mv r30 0
	div r31 r30
	mv r29 1
	mv r28 1000
	bcall 5
	ldm r1 1000
	woutb r1 0
 	hlt
