/*
 * Copyright (c) 2025, BlackBerry Limited. All rights reserved.
 *
 * BlackBerry Limited and its licensors retain all intellectual property and
 * proprietary rights in and to this software and related documentation. Any
 * use, reproduction, disclosure or distribution of this software and related
 * documentation without an express license agreement from BlackBerry Limited
 * is strictly prohibited.
 */

/*
 *  intsimple.c
 *
 *  This module will contain code for handling an interrupt.
 *
 *  To test it, simply run it.  Note that you may have to do something
 *  to cause the interrupts to be generated (e.g. press a key if
 *  handling the keyboard interrupt).
 * 
 *  On an x86_64 box a good choice for the interrupt to use would be:
 *    1 - keyboard 
 *
 */

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/neutrino.h>

int main(int argc, char **argv)
{
	int id;
	printf("starting...\n");

	//TODO set up an event if giving an event for the kernel to use to wake up
	// this thread.  Use whatever type of event and event handling you want
	 id = InterruptAttachThread (0xbd, 0);
	 for (;;){
		 InterruptWait(_NTO_INTR_WAIT_FLAGS_FAST, NULL);
//		 InterruptUnmask(0, id);
		 printf("Interrupted\n");
	 }
	//TODO either register as an IST or give the kernel the event

	while (1)
	{
		//TODO block here waiting for the interrupt

		// if using a high frequency interrupt, don't print every interrupt
		printf("We got the event and unblocked\n");
	}
}
