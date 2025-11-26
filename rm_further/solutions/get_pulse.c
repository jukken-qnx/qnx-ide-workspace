/*
 * Copyright (c) 2025, BlackBerry Limited. All rights reserved.
 *
 * BlackBerry Limited and its licensors retain all intellectual property and
 * proprietary rights in and to this software and related documentation. Any
 * use, reproduction, disclosure or distribution of this software and related
 * documentation without an express license agreement from BlackBerry Limited
 * is strictly prohibited.
 */

/*  get_pulse.c
 *  This module demonstrates how a resource manager can set up and
 *  receive a pulse.  It will get pulses from a system timer, and
 *  will have code added to receive pulses from an interrupt.
*/

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include <sys/neutrino.h>
#include <sys/resmgr.h>
#include <secpol/secpol.h>

int pulse_handler (message_context_t *ctp, int code, unsigned flags, void
*handle);
int irq_pulse_handler (message_context_t *ctp, int code, unsigned flags, void
*handle);
void options (int argc, char **argv);

resmgr_connect_funcs_t  connect_funcs;
resmgr_io_funcs_t       io_funcs;
dispatch_t              *dpp;
dispatch_context_t      *ctp;
iofunc_attr_t           ioattr;

#define TIMER_PRIO 10
#define INT_PRIO   11

#define DEV_NAME "/get/pulse"
/* #define DEV_NAME "/dag/pulse" */

int     timer_pulse_code;   // the code for the pulse we'll be receiving
int     int_pulse_code;
int     id;

int hw_irq;
int count = 1;

int main (int argc, char **argv)
{
    int             self_coid;
    struct sigevent timer_ev;
    struct sigevent int_ev;
    struct itimerspec       itime;
    timer_t                 timer_id;
    int ret;
    
    printf ("get_pulse starting...\n");

    options (argc, argv);

    dpp = dispatch_create_channel(-1, DISPATCH_FLAG_NOLOCK);
    if (dpp == NULL) {
    	fprintf (stderr, "couldn't dispatch_create: %s\n", strerror (errno));
    	exit (EXIT_FAILURE);
    }

    iofunc_func_init (_RESMGR_CONNECT_NFUNCS, &connect_funcs,
                      _RESMGR_IO_NFUNCS, &io_funcs);
    iofunc_attr_init (&ioattr, S_IFCHR | 0666, NULL, NULL);
    ret = secpol_resmgr_attach (NULL, dpp, NULL, DEV_NAME, _FTYPE_ANY, 0, &connect_funcs, &io_funcs, &ioattr, NULL);
    if( ret == -1 )
    {
    	perror( "secpol_resmgr_attach");
    	return EXIT_FAILURE;
    }

    // register our pulse handler, note that this call will figure out
    // a pulse code for us,  pulse_handler() will be called whenever the
    // pulse arrives

    timer_pulse_code = pulse_attach (dpp, MSG_FLAG_ALLOC_PULSE, 0, pulse_handler, NULL);
    if( timer_pulse_code == -1 )
    {
    	perror( "pulse_attach");
    	return EXIT_FAILURE;
    }

    int_pulse_code = pulse_attach (dpp, MSG_FLAG_ALLOC_PULSE, 0, irq_pulse_handler, NULL);
    if( int_pulse_code == -1 )
    {
        perror( "pulse_attach");
        return EXIT_FAILURE;
    }

    // create a connection to the channel that our resource manager is
    // receiving on
    self_coid = message_connect (dpp, MSG_FLAG_SIDE_CHANNEL);
    if( self_coid == -1 )
     {
     	perror( "message_connect");
     	return EXIT_FAILURE;
     }
     
    // this macro fills in the event structure
    SIGEV_PULSE_INIT(&timer_ev, self_coid, TIMER_PRIO, timer_pulse_code, 0);
    SIGEV_PULSE_INIT(&int_ev, self_coid, INT_PRIO, int_pulse_code, 0);

    /* create and arm a 2 second timer to deliver the pulse */    
    ret = timer_create(CLOCK_REALTIME, &timer_ev, &timer_id);
    if( ret == -1 )
    {
    	perror( "timer_create" );
    	return EXIT_FAILURE;
    }
    itime.it_value.tv_sec = 2;
    itime.it_value.tv_nsec = 0;
    itime.it_interval.tv_sec = 2;
    itime.it_interval.tv_nsec = 0; 
    ret = timer_settime(timer_id, 0, &itime, NULL);
    if( ret == -1 )
    {
    	perror( "timer_settime" );
    	return EXIT_FAILURE;
    }
    
    /* class: add the code to register an interrupt handler that will 
     * send us a pulse
     */

    id = InterruptAttachEvent(hw_irq, &int_ev, 0);
    if( id == -1 )
    {
    	perror( "InterruptAttachEvent" );
    	return EXIT_FAILURE;
    }

    ctp = dispatch_context_alloc (dpp);
    if ( ctp == NULL )
    {
    	perror( "dispatch_context_alloc");
    	exit( EXIT_FAILURE );
    }
    
    secpol_transition_type(NULL, NULL, 0);

    while (1) {
        if (dispatch_block (ctp) == NULL) {
            fprintf (stderr, " dispatch_block failed: %s\n", strerror (errno));
            exit (EXIT_FAILURE);
        }
        dispatch_handler (ctp);
    }
}

/*
 *  pulse_handler - This is called when the pulse that we'd set up
 *  above is received.
*/

int
pulse_handler (message_context_t *ctp, int code, unsigned flags, void *handle)
{
    printf ("in pulse_handler\n");

    if ( code == timer_pulse_code ) {
        // we got a pulse from the timer; we're not expecting others,
        // but would use such a test in a shared pulse handler

        printf ("we received a timer pulse\n");
    } else  {
        printf("surprise, we got some other pulse\n");
    }
    return 0;
}


int
irq_pulse_handler (message_context_t *ctp, int code, unsigned flags, void
*handle)
{
    static int ctr = 0;

    printf ("in irq pulse_handler\n");

    InterruptUnmask(0, id);
    ctr++;
    if(ctr % count == 0) {
    	printf("Got an interrupt, count:%d\n", ctr);
    }
    return 0;
}
/*
 *  options
 *
 *  This routine handles the command line options:
 *      -i          interrupt to use
*/

void
options (int argc, char **argv)
{
    int     opt;

    // default to using the keyboard interrupt
    hw_irq = 1;

    while ((opt = getopt (argc, argv, "i:c:")) != -1) {
        switch (opt) {
        case 'i':
        	hw_irq = strtol(optarg, NULL, 0);
        	printf("Attaching to interrupted %d instead of keyboard(1)\n", hw_irq);
        	break;
        case 'c':
        	count = strtol(optarg, NULL, 0);
        	printf("Print only ever %d interrupts\n", count);
        	break;
        }
    }
}
