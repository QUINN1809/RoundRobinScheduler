#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>

#ifndef SRC_KERNEL_H_
#define SRC_KERNEL_H_

#define SHPR2 			    *(uint32_t*)0xE000ED1C //for setting SVC priority, bits 31-24
#define SHPR3 			    *(uint32_t*)0xE000ED20 // PendSV is bits 23-16
#define _ICSR 			    *(uint32_t*)0xE000ED04 //This lets us trigger PendSV

#define BITS_PER_BYTE       8
#define BYTES_PER_WORD      4

#define STACK_SPACE 	    0x4000
#define THREAD_SIZE		    0x400U
#define NUM_THREADS		    15

#define DEFAULT_TIMESLICE   10
#define DEFAULT_DEADLINE    50

#define PC_INDEX            6

typedef enum {
    YIELD = 0,
    START_THREAD,
} svcNumberIdentifier;


typedef struct {
	uint16_t timeslice;
	uint16_t runtime;
	uint32_t* sp;
	void (*thread_function)(void*);
} thread;

typedef struct {
    thread threadControlBlock[NUM_THREADS];
    uint8_t numThreads;
    int8_t activeThread;
    uint32_t stackLocation;
    uint32_t* mspLocation;
} osKernelBlock;

extern osKernelBlock kernel;

void SVC_Handler_Main(uint32_t *svc_args);

void osKernelInitialize(void);
void osKernelStart(void);
void osYield(void);

bool osCreateThreadNoDeadline(void (*threadFn)(void*));
bool osCreateThread(void (*threadFn)(void*), uint16_t timeslice, uint16_t deadline);
uint32_t* CreateThreadStack(void);

void osSched(void);

#endif /* SRC_KERNEL_H_ */
