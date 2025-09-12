  .syntax unified
  .cpu cortex-m4
  .thumb

  .global SVC_Handler
  .thumb_func
  SVC_Handler:
	TST LR, 4 // TeST the 3rd bit in LR (4 is 0b1000, so its 3rd bit is 1)
	ITE EQ // If equal
	MRSEQ R0, MSP // True, use MSP
	MRSNE R0, PSP // False, use PSP
	B SVC_Handler_Main // Exit to C function


  .global runFirstThread
  .thumb_func
  runFirstThread:
  	//Restore MSP
  	POP {R7}
  	POP {R7}

  	// Get ready for PSP
  	MRS R0, PSP
  	MOV LR, #0xFFFFFFFD
  	LDMIA R0!,{R4-R11}
  	MSR PSP, R0
  	BX LR

   .global PendSV_Handler
   .thumb_func
   PendSV_Handler:
	// Perform context switch
	MRS R0, PSP
	STMDB R0!,{R4-R11}
	BL osSched

	MRS R0, PSP
	MOV LR, #0xFFFFFFFD
	LDMIA R0!,{R4-R11}
	MSR PSP, R0
	BX LR
