/*
 * kernel.h
 *
 *  Created on: Oct 29, 2024
 *      Author: Quinn
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>

#ifndef SRC_KERNEL_H_
#define SRC_KERNEL_H_

#define YIELD			0
#define START_THREAD	1

#define SHPR2 			*(uint32_t*)0xE000ED1C //for setting SVC priority, bits 31-24
#define SHPR3 			*(uint32_t*)0xE000ED20 // PendSV is bits 23-16
#define _ICSR 			*(uint32_t*)0xE000ED04 //This lets us trigger PendSV

#define STACK_SPACE 	0x4000
#define THREAD_SIZE		0x400U
#define NUM_THREADS		15

extern uint32_t stackLocation;

typedef struct k_thread{
	uint16_t timeslice;
	uint16_t runtime;
	uint32_t* sp; //stack pointer
	void (*thread_function)(void*); //function pointer
}thread;

typedef struct
{
	char firstInital;
	char lastInitial;
}testStruct;

extern thread threadControlBlock[NUM_THREADS];
extern uint8_t numThreads;
extern int8_t activeThread;

void SVC_Handler_Main( unsigned int *svc_args );
void osKernelInitialize(void);
void osKernelStart(void);
void osYield(void);

uint32_t* Create_Stack(void);
bool osCreateThreadWithDeadline(void (*functionptr)(void*), uint16_t timeslice, uint16_t deadline);
bool osCreateThreadNoDeadline(void (*functionptr)(void*));
bool osCreateThread(void (*functionptr)(void*), uint16_t timeslice, uint16_t deadline);


#endif /* SRC_KERNEL_H_ */
