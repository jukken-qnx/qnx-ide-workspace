/*
 * Copyright (c) 2025, BlackBerry Limited. All rights reserved.
 *
 * BlackBerry Limited and its licensors retain all intellectual property and
 * proprietary rights in and to this software and related documentation. Any
 * use, reproduction, disclosure or distribution of this software and related
 * documentation without an express license agreement from BlackBerry Limited
 * is strictly prohibited.
 */

#include <sys/iomsg.h>
#include <sys/iomgr.h>

/* this is the name to attach */
#define IO_MSG_NAME "/dev/io_msg"
//#define IO_MSG_NAME "/david/io_msg"

/*
 *  We list all of our subtypes
*/

#define IO_MSG_SUBTYPE_TEXT     1
/* continue with one subtype for each possible message ... */

/*
 *  We put all of the senders' message structures along with the
 *  expected replies.
*/
 
typedef struct {
    struct _io_msg  hdr;        /* standard header for _IO_MSG messages */
    int             textlen;    /* number of bytes in text (including NULL) */
    int 			replylen;   /* the number of bytes of reply message expected/wanted. */
/*  char            text[] */   /* the text follows this structure (includes NULL) */
} my_io_msg_text_t;

/* the reply for IO_MSG_SUBTYPE_TEXT will be just a character string */
