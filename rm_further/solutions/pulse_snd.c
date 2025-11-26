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
 *  receive a pulse.  pulse_snd.c contains the pulse deliverer.
 *
 *  The pulse receiver is coded as pulserec.c.  To test this:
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
#include <secpol/secpol.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include <sys/neutrino.h>
#include <sys/resmgr.h>

#include "pulse.h"          // contains structure of message that pulserec
                            // uses to give the event to pulsesnd, also
                            // contains registered names

int io_msg (resmgr_context_t *ctp, io_msg_t *msg, RESMGR_OCB_T *ocb);
int io_write (resmgr_context_t *ctp, io_write_t *msg, RESMGR_OCB_T *ocb);

resmgr_connect_funcs_t  connect_funcs;
resmgr_io_funcs_t       io_funcs;
dispatch_t              *dpp;
dispatch_context_t      *ctp;
iofunc_attr_t           ioattr;

struct sigevent pulse_event;    // will contain the pulse to be delivered
rcvid_t         pulserec_rcvid; // who to deliver the pulse to

int main (int argc, char **argv)
{
    printf ("pulse_snd:  starting...\n");

    dpp = dispatch_create_channel(-1, DISPATCH_FLAG_NOLOCK);
    if (dpp == NULL) {
    	fprintf (stderr, "couldn't dispatch_create: %s\n", strerror (errno));
    	exit (EXIT_FAILURE);
    }

    iofunc_func_init (_RESMGR_CONNECT_NFUNCS, &connect_funcs,
                      _RESMGR_IO_NFUNCS, &io_funcs);
    io_funcs.msg = io_msg;
    io_funcs.write = io_write;
    iofunc_attr_init (&ioattr, S_IFCHR | 0666, NULL, NULL);
    if (secpol_resmgr_attach (NULL, dpp, NULL, PULSESND_NAME, _FTYPE_ANY, 0,
                     &connect_funcs, &io_funcs, &ioattr, NULL) == -1 )
    {
    	perror( "secpol_resmgr_attach" );
    	return EXIT_FAILURE;
    }

    ctp = dispatch_context_alloc (dpp);
    if ( ctp == NULL )
    {
    	perror( "dispatch_context_alloc");
    	exit(EXIT_FAILURE);
    }
    
    while (1) {
        if (dispatch_block (ctp) == NULL) {
            fprintf (stderr, "dispatch_block failed: %s\n", strerror (errno));
            exit (EXIT_FAILURE);
        }
        dispatch_handler (ctp);
    }
}

/*
 *  io_msg
 *
 *  Called when pulse_rcv sends us the pulse event structure.
*/

int
io_msg (resmgr_context_t *ctp, io_msg_t *msg, RESMGR_OCB_T *ocb)
{
    pulsesnd_io_msg_give_event_t    *pmsg;

    printf ("in io_msg\n");

    pmsg = (pulsesnd_io_msg_give_event_t *)msg;
    pulse_event = pmsg->event;   // copy the event structure for later use
    pulserec_rcvid = ctp->rcvid;
    if (MsgVerifyEvent(pulserec_rcvid, &pulse_event) == -1) {
    	/* given an undeliverable event */
    	pulserec_rcvid = 0;
    	return errno;
    }

    if ( MsgReply(ctp->rcvid, 0, NULL, 0) == -1 )
    {
    	perror( "pulse_snd:MsgReply");
    }
    
    return _RESMGR_NOREPLY;
}

/*
 *  io_write
 *
 *  This is called whenever some other process does a write() to
 *  /dev/pulsesnd.  In the example in the header, that is what the
 *  echo utility does.  This is where we deliver the pulse event.
*/

int
io_write (resmgr_context_t *ctp, io_write_t *msg, RESMGR_OCB_T *ocb)
{
    int status;
    
    printf ("in io_write\n");

    if ((status = iofunc_write_verify(ctp, msg, ocb, NULL)) != EOK)
        return (status);
        
    // No special xtypes
    if ( (msg->i.xtype & _IO_XTYPE_MASK) != _IO_XTYPE_NONE) {
        return(ENOSYS);
    }

    printf ("delivering pulse\n");

    if(pulserec_rcvid != 0) {
    	// here is where we send the pulse message
		if( MsgDeliverEvent (pulserec_rcvid, &pulse_event) == -1 )
		{
			perror( "MsgDeliverEvent");
		}
    }

    if (msg->i.nbytes > 0)
        ocb->attr->flags |= IOFUNC_ATTR_MTIME | IOFUNC_ATTR_CTIME;

    MsgReply(ctp->rcvid, msg->i.nbytes, NULL, 0);
    return _RESMGR_NOREPLY;
}
