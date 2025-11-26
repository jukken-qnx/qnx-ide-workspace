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
 *  keyboard.c
 *
 */


#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/neutrino.h>
#include <hw/inout.h>
#include <stdbool.h>

// base ioport address for the x86 legacy keyboard controller on BIOS machines
unsigned const io_base = 0x60;

#define PARITY 0x80
#define DATA 0x01

bool get_kbd_data(unsigned char *data)
{
	unsigned char st;
	
	st = in8( io_base + 4 );
	if ((st & PARITY) == PARITY)
	{
		/* parity error, clear bad data */
		in8( io_base );
		return false;
	}
	if ((st & DATA) == DATA)
	{
		/* keyboard data return it */
		*data = in8( io_base );
		return true;
	}
	/* not ours, or no data */
	return false;
}
 

int
main (int argc, char **argv)
{
	int id;
	bool eflag = false;

    // request I/O privilege
	if( ThreadCtl (_NTO_TCTL_IO_LEVEL, (void *)_NTO_IO_LEVEL_1) == -1 )
	{
		perror( "ThreadCtl" );
		return 1;
	}
	
	// Become an IST
    id = InterruptAttachThread(1, 0);
	if( id  == -1 )
	{
		perror( "InterruptAttach" );
		return EXIT_FAILURE;
	}

	// set our priority higher than the default console driver, devc-con, so we get to the hardware first
	pthread_setschedprio(0, 200);
    
	while( 1 )
	{
		unsigned char byte;
		InterruptWait(_NTO_INTR_WAIT_FLAGS_FAST, NULL);

		if(get_kbd_data(&byte))
		{
			printf("got byte %x\n", byte);
			if ((byte == 0x12) && !eflag)
			{
				printf("e pressed, exiting\n");
				exit(EXIT_SUCCESS);
			}
			if ((byte == 0x98) && !eflag)
			{
				printf("o released, exiting\n");
				exit(EXIT_SUCCESS);
			}
			if ((byte == 0x9d) && eflag )
			{
				printf("right control released, exiting\n");
				exit(EXIT_SUCCESS);
			}

			// check for extended sequence flag
			eflag = (byte == 0xe0);
		}
		else
		{
			printf("Got interrupt, but no keyboard data\n");
		}

		InterruptUnmask(0, id);
	}
}
