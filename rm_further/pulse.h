/*
 * Copyright (c) 2025, BlackBerry Limited. All rights reserved.
 *
 * BlackBerry Limited and its licensors retain all intellectual property and
 * proprietary rights in and to this software and related documentation. Any
 * use, reproduction, disclosure or distribution of this software and related
 * documentation without an express license agreement from BlackBerry Limited
 * is strictly prohibited.
 */

/* common header file for pulsesnd.c and pulserec.c, a pair of resource
 * managers where pulserec will send an IO_MSG to pulsesnd, containing
 * an event describing a pulse, and pulsesnd will deliver that pulse to
 * pulserec each time pulsesnd receives an IO_WRITE message
 */

#include <sys/iomsg.h>
#include <sys/iomgr.h>

/* these are the names to attach */
#define PULSEREC_NAME "/dev/pulserec"
//#define PULSEREC_NAME "/david/pulserec"
#define PULSESND_NAME "/dev/pulsesnd"
//#define PULSESND_NAME "/david/pulsesnd"

/* _IOMGR_PULSESND identifies our resource manager, pulsesnd */
#define _IOMGR_PULSESND             _IOMGR_PRIVATE_BASE

/*
 *  We list all of our subtypes
*/

#define PULSESND_SUBTYPE_GIVE_EVENT 1
/* continue with one subtype for each possible message ... */

/*
 *  We put all of the senders' message structures along with the
 *  expected replies.
*/
 
typedef struct {
    struct _io_msg  hdr;        /* standard header for _IO_MSG messages */
    struct sigevent event;      /* the event to deliver */
} pulsesnd_io_msg_give_event_t;

/* the reply for IO_MSG_SUBTYPE_GIVE_EVENT is empty */
