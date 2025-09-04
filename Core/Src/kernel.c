/*
 * kernel.c
 *
 *  Created on: Oct 29, 2024
 *      Author: Quinn
 */

#include "kernel.h"
#include "stm32f4xx.h"

extern void runFirstThread(void);
uint32_t* MSP_LOCATION = 0;
uint32_t stackLocation = 0;

thread threadControlBlock[NUM_THREADS];
uint8_t numThreads;
int8_t activeThread;

uint32_t threadNum = 0xA4B98E0A;

void SVC_Handler_Main( unsigned int *svc_args )
{
	unsigned int svc_number;
	/*
	* Stack contains:
	* r0, r1, r2, r3, r12, r14, the return address and xPSR
	* First argument (r0) is svc_args[0]
	*/
	svc_number = ( ( char * )svc_args[ 6 ] )[ -2 ] ;
	switch( svc_number )
	{
		case YIELD:
			_ICSR |= 1<<28;
			__asm("isb");
			break;
		case START_THREAD:
			activeThread = numThreads - 1;
			__set_PSP((uint32_t)threadControlBlock[numThreads - 1].sp);
			runFirstThread();
			break;
		default: /* unknown SVC */
			break;
	}
}

void osSched()
{
	threadControlBlock[activeThread].sp = (uint32_t*)(__get_PSP() - 8*4);
	activeThread = (activeThread + 1) % numThreads;
	__set_PSP((uint32_t)threadControlBlock[activeThread].sp);
}

void osKernelInitialize()
{
	//set the priority of PendSV to almost the weakest
	SHPR3 |= 0xFE << 16; //shift the constant 0xFE 16 bits to set PendSV priority
	SHPR2 |= 0xFDU << 24; //Set the priority of SVC higher than PendSV

	activeThread = -1;
	numThreads = 0;
	MSP_LOCATION = *(uint32_t**)0x0;
	stackLocation = (uint32_t)MSP_LOCATION;
}

void osKernelStart()
{
	__asm("SVC #1");
}

void osYield()
{
	threadControlBlock[activeThread].runtime = threadControlBlock[activeThread].timeslice;
	__asm("SVC #0");
}

uint32_t* Create_Stack()
{
	if(((uint32_t)MSP_LOCATION - (stackLocation - THREAD_SIZE)) >= STACK_SPACE)
	{
		return NULL;
	}

	stackLocation -= THREAD_SIZE;
	__set_PSP((int)stackLocation);
	return (uint32_t *)stackLocation;
}

bool osCreateThreadNoDeadline(void (*functionptr)(void*))
{
	return osCreateThread(functionptr, 10, 10);
}

bool osCreateThreadWithDeadline(void (*functionptr)(void*), uint16_t timeslice, uint16_t deadline)
{
	return osCreateThread(functionptr, timeslice, deadline);
}


bool osCreateThread(void (*functionptr)(void*), uint16_t timeslice, uint16_t deadline)
{
	uint32_t* stackptr = Create_Stack();
	if(!stackptr)
	{
		return false;
	}

	*(--stackptr) = 1<<24; //A magic number, this is xPSR
	*(--stackptr) = (uint32_t)functionptr; //the function name
	for(uint8_t i = 0U; i < 5U; i++) // LR, R12, R3 - R1,
	{
		*(--stackptr) = 0xA;
	}
	*(--stackptr) = &threadControlBlock[numThreads]; // R0
	for(uint8_t i = 0U; i < 8U; i++) // R11 - R4
	{
		*(--stackptr) = 0xA;
	}

	threadControlBlock[numThreads].timeslice = timeslice;
	threadControlBlock[numThreads].runtime = deadline;
	threadControlBlock[numThreads].sp = stackptr;
	threadControlBlock[numThreads].thread_function = functionptr;
	numThreads++;

	return true;
}
