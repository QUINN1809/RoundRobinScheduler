#include "kernel.h"
#include "stm32f4xx.h"

extern void runFirstThread(void);

osKernelBlock kernel;


/*
 * Handles Incoming Software Interrupts from SVC:
 *  - Inputs(svc_args: SVC stack frame)
 */
void SVC_Handler_Main(uint32_t *svc_args)
{
    /*
    * Stack contains:
    *  - r0, r1, r2, r3, r12, r14, PC and xPSR
    *  - Reverse -2 bytes from PC to extract svc_number
    */
    uint32_t svc_number = ((char*)svc_args[PC_INDEX])[-2];
	switch( svc_number )
	{
		case YIELD:
			_ICSR |= 1 << 28;
			__asm("isb");
			break;

		case START_THREAD:
		    kernel.activeThread = kernel.numThreads - 1;
			__set_PSP((uint32_t)kernel.threadControlBlock[kernel.activeThread].sp);
			runFirstThread();
			break;

		default: /* unknown SVC */
			break;
	}
}


/*
 * Initialize the Kernel Parameters
 */
void osKernelInitialize(void)
{
	//set the priority of PendSV to almost the weakest
	SHPR3 |= 0xFE << 16; //shift the constant 0xFE 16 bits to set PendSV priority
	SHPR2 |= 0xFD << 24; //Set the priority of SVC higher than PendSV

	kernel.activeThread = -1;
	kernel.numThreads = 0;
	kernel.mspLocation = *(uint32_t**)0x0;
	kernel.stackLocation = (uint32_t)kernel.mspLocation;
}


/*
 * Start Scheduler
 */
void osKernelStart(void)
{
	__asm("SVC #1"); // Trigger START_THREAD SVC
}


/*
 * Give Up Control of the CPU to the Next Thread
 */
void osYield(void)
{
    kernel.threadControlBlock[kernel.activeThread].runtime = kernel.threadControlBlock[kernel.activeThread].timeslice;
	__asm("SVC #0"); // Trigger YIELD SVC
}


/*
 * Create a Default Thread:
 *  - Inputs(threadFn: Start routine function)
 *  - Outputs: Success of thread creation
 */
bool osCreateThreadNoDeadline(void (*threadFn)(void*))
{
	return osCreateThread(threadFn, DEFAULT_TIMESLICE, DEFAULT_DEADLINE);
}


/*
 * Create a New Thread:
 *  - Inputs(threadFn: Thread function
 *           timeslice: Maximum consecutive time that thread can control CPU
 *           deadline: Timeout for thread completion)
 *  - Outputs: Success of thread creation
 */
bool osCreateThread(void (*threadFn)(void*), uint16_t timeslice, uint16_t deadline)
{
	uint32_t* stackptr = CreateThreadStack();
	if(stackptr == NULL)
	{
		return false;
	}

	// Create stack frame on thread
	*(--stackptr) = 1<<24;                                       // xPSR
	*(--stackptr) = (uint32_t) threadFn;                         // PC
	for(uint8_t i = 0U; i < 5U; i++)                             // LR, R12, R3 - R1,
	{
		*(--stackptr) = 0xA; // Redundant value
	}
	*(--stackptr) = (uint32_t) &kernel.threadControlBlock[kernel.numThreads]; // R0
	for(uint8_t i = 0U; i < 8U; i++)                             // R11 - R4
	{
		*(--stackptr) = 0xA; // Redundant value
	}

	// Update TCB with new thread
	kernel.threadControlBlock[kernel.numThreads].timeslice = timeslice;
	kernel.threadControlBlock[kernel.numThreads].runtime = deadline;
	kernel.threadControlBlock[kernel.numThreads].sp = stackptr;
	kernel.threadControlBlock[kernel.numThreads].thread_function = threadFn;
	kernel.numThreads++;

	return true;
}


/*
 * Partition Section of Memory for Thread:
 *  - Outputs: Pointer to stack
 */
uint32_t* CreateThreadStack(void)
{
    // Check if memory is available
    if(((uint32_t)kernel.mspLocation - (kernel.stackLocation - THREAD_SIZE)) >= STACK_SPACE)
    {
        return NULL;
    }

    kernel.stackLocation -= THREAD_SIZE;
    __set_PSP((uint32_t)kernel.stackLocation);
    return (uint32_t*)kernel.stackLocation;
}


/*
 * Switch Context to Next Thread in Scheduler
 */
void osSched(void)
{
    kernel.threadControlBlock[kernel.activeThread].sp = (uint32_t*)(__get_PSP() - BITS_PER_BYTE*BYTES_PER_WORD);
    kernel.activeThread = (kernel.activeThread + 1) % kernel.numThreads;
    __set_PSP((uint32_t)kernel.threadControlBlock[kernel.activeThread].sp);
}


