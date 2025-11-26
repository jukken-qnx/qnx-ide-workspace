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
 *  ionotify_client_pulse.c
 *
 *  This sample works with ionotify.c to demonstrate how to handle
 *  poll().  This client uses a direct ionotify() call to request
 *  a pulse when there is data available.
 *
 *  Note that the name, /dev/ionotify, would be something different if
 *  you changed IONOTIFY_NAME in ionotify.h.
 *
 */

#include <errno.h>
#include <fcntl.h>
#include <secpol/secpol.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/iomsg.h>
#include <sys/neutrino.h>

#include "ionotify.h"           /* contains device name */

void get_data_and_ionotify (int fd, struct sigevent *event);

#define MY_PULSE_CODE  (_PULSE_CODE_MINAVAIL+0)
/* run at priority 12 when we get the above pulse */
#define MY_PULSE_PRIO (12)

int     ionotify_fd;            /* file descriptor for talking to ionotify.c */
struct sigevent ionotify_event; /* the event for ionotify.c to deliver */
struct _pulse   pulse_msg;      /* the receive message buffer */

int main (int argc, char **argv)
{
    int chid, coid;
    rcvid_t rcvid;

    printf ("ionotify_client_pulse: starting...\n");

    chid = ChannelCreate (_NTO_CHF_PRIVATE);
    if( chid == -1 )
    {
    	perror("ChannelCreate");
    	return EXIT_FAILURE;
    }

    /* create a connection to the channel that we are receiving on */
    coid = ConnectAttach (0, 0, chid, _NTO_SIDE_CHANNEL, 0);
    if( coid ==-1 )
    {
    	perror( "ConnectAttach");
    	return EXIT_FAILURE;
    }

    /* this macro fills in the event structure */
    SIGEV_PULSE_INIT (&ionotify_event, coid, MY_PULSE_PRIO, MY_PULSE_CODE, 0);

    /*
     * send the pulse event structure to ionotify.c; ionotify.c will
     * deliver this pulse event when data is available.  When it does,
     * our MsgReceive() below will return with the pulse.
     */

    if ((ionotify_fd = open (IONOTIFY_NAME, O_RDONLY|O_NONBLOCK)) == -1) {
        fprintf (stderr, "open('%s') failed: %s\n", IONOTIFY_NAME, strerror (errno));
        exit (EXIT_FAILURE);
    }

    /* register our event so that ionotify can deliver it */
    if (MsgRegisterEvent(&ionotify_event, ionotify_fd) == -1) {
    	perror("MsgRegisterEvent");
    	return EXIT_FAILURE;
    }

    secpol_transition_type(NULL, NULL, 0);
    /*
     * send the event to ionotify.c so that it can deliver it whenever 
     * it wants to but check for data at the same time (see 
     * get_data_and_ionotify() below)
     */

    get_data_and_ionotify (ionotify_fd, &ionotify_event);
    
    while (1) {
        rcvid = MsgReceive (chid, &pulse_msg, sizeof(pulse_msg), NULL);
        if( rcvid == -1 )
        {
        	perror( "MsgReceive");
        	return EXIT_FAILURE;
        }
        if (rcvid == 0)
        {
            /*
             * we got a pulse from ionotify.c
             */

            printf ("we received a pulse\n");
            get_data_and_ionotify (ionotify_fd, &ionotify_event);
        }
    }
}

void
get_data_and_ionotify (int fd, struct sigevent *event)
{
    char    buf[256];
    int     nbytes, flags;
    

    // first drain any data on the device

    while( (nbytes = read( fd, buf, sizeof(buf) -1 )) > 0 )
    {
    	buf[nbytes] = '\0';
    	printf ("read '%s'\n", buf);
    }
    /*
     * Note that we are doing _NOTIFY_ACTION_POLLARM which tells
     * the ionotify.c to poll first.  If there is no data then
     * notification is armed (i.e. it'll deliver the event when
     * data arrives).  However, if there is data then ionotify() will
     * return with a flag indicating that there is data.  So we read
     * the data below.  Once you've read the data, however, notification
     * is removed so you have to remind it, hence the second call to
     * ionotify().  And since more data may have arrived between the
     * last read() and the second ionotify(), we check the flags again.
     */
    
    flags = ionotify (fd, _NOTIFY_ACTION_POLLARM, _NOTIFY_COND_INPUT, event);
    while ( (flags != -1) && (flags & _NOTIFY_COND_INPUT) ) {
        nbytes = read (fd, buf, sizeof(buf)-1);
        if( nbytes <= 0 )
        {
        	// we've just notified... this can happen on a close of the fd
        	perror("read");
        	exit( EXIT_FAILURE );
        }
        buf[nbytes] = '\0';
        printf ("read '%s'\n", buf);
        flags = ionotify (fd, _NOTIFY_ACTION_POLLARM, _NOTIFY_COND_INPUT, event);
    }
    if( flags == -1 )
    {
    	perror( "ionotify");
    	exit( EXIT_FAILURE );
    }
}
