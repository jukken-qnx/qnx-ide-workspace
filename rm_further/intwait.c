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
 *  intwait.c
 *
 *  This module demonstrates a resource manager that contains one
 *  thread for handling interrupts and one thread for resource
 *  manager things.
 *
 *  By default it attaches to the keyboard interrupt (interrupt 1).
 *  It takes a command-line argument for what interrupt to use. -i
 *
 *    intwait &
 *
*/

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include <sys/neutrino.h>
#include <sys/resmgr.h>
#include <sys/syspage.h>
#include <sched.h>
#include <secpol/secpol.h>

void *interrupt_thread (void *data);
void options (int argc, char **argv);

resmgr_connect_funcs_t  connect_funcs;
resmgr_io_funcs_t       io_funcs;
dispatch_t              *dpp;
dispatch_context_t      *ctp;
iofunc_attr_t           ioattr;

int             intr = 1;       // -i for interrupt
int             count = 1;      // -c for how many interrupts between printing
struct sigevent int_event;      // the SIGEV_INTR event the ISR will return

int main (int argc, char **argv)
{
	int ret;

	printf ("intwait:  starting...\n");

    options (argc, argv);

    dpp = dispatch_create_channel(-1, DISPATCH_FLAG_NOLOCK);
    if (dpp == NULL) {
    	fprintf (stderr, "couldn't dispatch_create: %s\n", strerror (errno));
    	exit (EXIT_FAILURE);
    }

    iofunc_func_init (_RESMGR_CONNECT_NFUNCS, &connect_funcs,
                      _RESMGR_IO_NFUNCS, &io_funcs);
    iofunc_attr_init (&ioattr, S_IFCHR | 0666, NULL, NULL);
    ret = secpol_resmgr_attach (NULL, dpp, NULL, "/dev/intwait", _FTYPE_ANY, 0,
                     &connect_funcs, &io_funcs, &ioattr, NULL);
    if( ret == -1 )
    {
    	perror( "secpol_resmgr_attach");
    	return EXIT_FAILURE;
    }

    ctp = dispatch_context_alloc (dpp);
    if ( ctp == NULL )
    {
    	perror( "dispatch_context_alloc");
    	exit(EXIT_FAILURE);
    }

    ret = pthread_create (NULL, NULL, interrupt_thread, NULL);
    if( ret != EOK )
    {
    	errno = ret;
    	perror( "pthread_create");
    	return EXIT_FAILURE;
    }

    secpol_transition_type(NULL, NULL, 0);
    while (1) {
        if (dispatch_block (ctp) == NULL) {
            fprintf (stderr, "dispatch_block failed: %s\n", strerror (errno));
            exit (EXIT_FAILURE);
        }
        dispatch_handler (ctp);
        
    }
}

void *
interrupt_thread (void *data)
{
	int ctr = 0;
	// become an Interrupt Service Thread (IST)
    if (InterruptAttachThread(intr, _NTO_INTR_FLAGS_NO_UNMASK) == -1) {
        fprintf (stderr, "InterruptAttach failed: %s\n", strerror (errno));
        exit(EXIT_FAILURE);
    }

    while (1) {
    	// unmask interrupt and wait for next one
        InterruptWait( _NTO_INTR_WAIT_FLAGS_UNMASK, NULL);
        ctr++;
        if (ctr == count) {
        	printf ("we unblocked from InterruptWait() %d times\n", count);
        	ctr = 0;
        }
        // could notify other threads if operations are completed, etc...
    }   
}

/*
 *  options
 *
 *  This routine handles the command line options:
 *      -i intr     interrupt to attach to
*/

void
options (int argc, char **argv)
{
    int     opt;

    while ((opt = getopt (argc, argv, "i:c:")) != -1) {
        switch (opt) {
        case 'i':
        	intr = strtol(optarg, NULL, 0);
        	printf("Attaching to interrupted %d instead of keyboard(1)\n", intr);
        	break;
        case 'c':
        	count = strtol(optarg, NULL, 0);
        	printf("Print only ever %d interrupts\n", count);
        	break;
        }
    }   
}
