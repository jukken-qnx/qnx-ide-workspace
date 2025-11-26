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
 *  This module demonstrates how a resource manager can set up and
 *  receive a pulse.  pulse_rcv.c contains the pulse receiver.
 *
 *  The pulse deliverer is coded as pulsesnd.c.  To test this:
 *
 *    pulse_snd &
 *    pulse_rcv &
 *
 *  pulse_rcv will fill in a pulse event and send the event to pulse_snd.
 *
 *    echo go > /dev/pulsesnd
 *    echo again > /dev/pulsesnd
 *  
 *  Note that the name, /dev/pulsesnd, would be something different if
 *  you changed PULSESND_NAME in pulse.h.
 *
 *  echo will write() to /dev/pulsesnd and as a result, pulse_snd's
 *  io_write() handler will be called.  In it, pulse_snd will deliver
 *  the pulse event to pulse_rcv.  So if you do the above two echos,
 *  pulse_rcv will receive two pulses.
 *
*/

#include <errno.h>
#include <fcntl.h>
#include <secpol/secpol.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include <sys/neutrino.h>
#include <sys/resmgr.h>
#include <sys/syspage.h>

#include "pulse.h"          // contains structure of message that pulse_rcv
                            // uses to give the event to pulse_snd, also
                            // contains registered names

int pulse_handler (message_context_t *ctp, int code, unsigned flags, void *handle);

resmgr_connect_funcs_t  connect_funcs;
resmgr_io_funcs_t       io_funcs;
dispatch_t              *dpp;
dispatch_context_t      *ctp;
iofunc_attr_t           ioattr;

int     our_pulse_code;     // the code for the pulse we'll be receiving
int     int_pulse_code;     // interrupt generated pulse

/* priority at which to handle the pulses we request */
#define HANDLE_PULSE_PRIORITY (15)


int main (int argc, char **argv)
{
    int                             coid;
    int                             fd;
    pulsesnd_io_msg_give_event_t    msg;
    
    printf ("pulse_rcv:  starting...\n");
    
    dpp = dispatch_create_channel(-1, DISPATCH_FLAG_NOLOCK);
    if (dpp == NULL) {
    	fprintf (stderr, "couldn't dispatch_create: %s\n", strerror (errno));
    	exit (EXIT_FAILURE);
    }

    iofunc_func_init (_RESMGR_CONNECT_NFUNCS, &connect_funcs,
                      _RESMGR_IO_NFUNCS, &io_funcs);
    iofunc_attr_init (&ioattr, S_IFCHR | 0666, NULL, NULL);
    if (secpol_resmgr_attach (NULL, dpp, NULL, PULSEREC_NAME, _FTYPE_ANY, 0,
                     &connect_funcs, &io_funcs, &ioattr, NULL) == -1 )
    {
    	perror( "secpol_resmgr_attach" );
    	return EXIT_FAILURE;
    }
    
    // register our pulse handler, note that this call will figure out
    // a pulse code for us,  pulse_handler() will be called whenever the
    // pulse arrives

    our_pulse_code = pulse_attach (dpp, MSG_FLAG_ALLOC_PULSE, 0, pulse_handler, NULL);
    if( our_pulse_code == -1 )
    {
    	perror( "pulse_attach" );
    	return EXIT_FAILURE;
    }
    // create a connection to the channel that our resource manager is
    // receiving on
    coid = message_connect (dpp, MSG_FLAG_SIDE_CHANNEL);
    if( coid == -1 )
    {
    	perror( "message_connect");
    	return EXIT_FAILURE;
    }
    // fill message buffer with an _IO_MSG type message (for this example)
    msg.hdr.type = _IO_MSG;
    msg.hdr.combine_len = sizeof(msg.hdr);
    msg.hdr.mgrid = _IOMGR_PULSESND; /* resmgr identifier */
    msg.hdr.subtype = PULSESND_SUBTYPE_GIVE_EVENT;
    // this macro fills in the event structure
    SIGEV_PULSE_INIT(&msg.event, coid, HANDLE_PULSE_PRIORITY, our_pulse_code, 0);

    // send it to pulsesnd so that it can deliver it whenever it wants to
    // send a pulse event structure to pulsesnd, pulsesnd will
    // deliver this pulse event when data is available.  When it does,
    // pulse_handler() will be called.
    if ((fd = open (PULSESND_NAME, O_RDONLY)) == -1) {
        fprintf (stderr, "open('%s') failed: %s\n", PULSESND_NAME, strerror (errno));
        exit (EXIT_FAILURE);
    }

    /* register the event so that pulsesnd can deliver it */
    if(MsgRegisterEvent(&msg.event, fd) == -1) {
    	perror("MsgRegisterEvent");
    	return EXIT_FAILURE;
    }

    if( MsgSend (fd, &msg, sizeof(msg), NULL, 0) == -1 )
    {
    	perror( "MsgSend ");
    	return EXIT_FAILURE;
    }
    
    ctp = dispatch_context_alloc (dpp);
    if ( ctp == NULL )
    {
    	perror( "dispatch_context_alloc");
    	exit(EXIT_FAILURE);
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

/*
 *  pulse_handler - This is called when the pulse that we'd set up
 *  above is received.  pulse_snd is the process that delivers the
 *  pulse.
*/

int
pulse_handler (message_context_t *ctp, int code, unsigned flags, void *handle)
{
    printf ("in pulse_handler\n");

    if ( code == our_pulse_code ) {
         printf ("we received the expected pulse\n");
    } 
    return 0;
}
