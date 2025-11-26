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
 *  This module demonstrates the use of the _IO_MSG type message
 *  in order to send out-of-band messages to a resource manager.
 *
 *  The sender is in coded as io_msg_client.c.  To test this:
 *
 *    io_msg Bye &
 *    io_msg_client Hello
 *
 *  io_msg_client will send the text hello to io_msg.  io_msg
 *  will print out "Hello" and reply with "Bye".  io_msg_client will
 *  then print out "Bye".
 *
*/

#include "io_msg.h"         // contains message structure and device name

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


/*
 *  these prototypes are needed since we are using their names in main ()
*/

int io_msg(resmgr_context_t *ctp, io_msg_t *msg, RESMGR_OCB_T *ocb);

/*
 *  our connect and I/O functions
*/

resmgr_connect_funcs_t  connect_funcs;
resmgr_io_funcs_t       io_funcs;

/*
 *  our dispatch, resource manager and iofunc variables
*/

dispatch_t              *dpp;
dispatch_context_t      *ctp;
iofunc_attr_t           ioattr;

char    *reply_text;                            // the text to reply with

int main (int argc, char **argv)
{
    int     pathID;

    printf ("io_msg: starting...\n");

    if (argc != 2) {
    	fprintf (stderr, "ERROR: run as: io_msg reply_text\n");
    	exit (EXIT_FAILURE);
    }
    reply_text = argv[1];

    dpp = dispatch_create_channel(-1, DISPATCH_FLAG_NOLOCK);
    if (dpp == NULL) {
        fprintf (stderr, "couldn't dispatch_create: %s\n", strerror (errno));
        exit (EXIT_FAILURE);
    }
    
    /*
     * intialize the connect functions and I/O functions tables to
     * their defaults and then override the defaults with the
     * functions that we are providing.
    */
    
    iofunc_func_init (_RESMGR_CONNECT_NFUNCS, &connect_funcs,
                      _RESMGR_IO_NFUNCS, &io_funcs);
    io_funcs.msg = io_msg;

    /*
     *  call secpol_resmgr_attach to register our prefix with the
     *  process manager, and also to let it know about our connect
     *  and I/O functions.
    */

    iofunc_attr_init (&ioattr, S_IFCHR | 0666, NULL, NULL);
    pathID = secpol_resmgr_attach (NULL, dpp, NULL, IO_MSG_NAME, _FTYPE_ANY, 0,
                                     &connect_funcs, &io_funcs, &ioattr, NULL);
    if (pathID == -1) {
        fprintf (stderr, "couldn't attach pathname: %s\n", strerror (errno));
        exit (EXIT_FAILURE);
    }

    ctp = dispatch_context_alloc (dpp);
    if (ctp == NULL) {
        fprintf (stderr, "dispatch_context_alloc failed: %s\n", strerror (errno));
        exit (EXIT_FAILURE);
    }
    
    secpol_transition_type(NULL, NULL, 0);
    while (1) {
        if (dispatch_block (ctp) == NULL) {
            fprintf (stderr, "dispatch_block failed: %s\n", strerror (errno));
            exit (1);
        }
        (void)dispatch_handler (ctp);
    }
}

/*
 *  io_msg
 *
 *  At this point, someone has run io_msg_client and given it a string.
 *  io_msg_client sent us the string inside of a _IO_MSG type message.
 *  Our job is to reply with another string.
*/

int
io_msg (resmgr_context_t *ctp, io_msg_t *msg, RESMGR_OCB_T *ocb)
{
    my_io_msg_text_t    *textmsg;    // message structure type defined in io_msg.h
    char                *text;
    int text_alloced = 0;
    int reply_len;

    printf ("in io_msg\n");

    textmsg = (my_io_msg_text_t *)msg;
    
    if( sizeof( *textmsg ) + textmsg->textlen <= ctp->size )
    {
        /* we have the whole message */
        text = (char *)(textmsg+1);
    } else
    {
        text = malloc(textmsg->textlen);
        if (text == NULL) 
        {
            fprintf (stderr, "Out of memory\n");
            return ENOMEM;
        }
        
        /* now get the actual text */
        resmgr_msgget(ctp, text, textmsg->textlen, sizeof(*textmsg));
        text_alloced = 1;
    }
    printf("Received text %s\n", text);
    printf("Replying with %s\n", reply_text);

    reply_len = min( textmsg->replylen, strlen(reply_text)+1);
    MsgReply(ctp->rcvid, 0, reply_text, reply_len);

    if( text_alloced ) free(text);
    
    return _RESMGR_NOREPLY;
}
