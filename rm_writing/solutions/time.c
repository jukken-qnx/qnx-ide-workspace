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
 *  time.c - solution
 *
 *  This module contains the source code for the /dev/time
 *  resource manager.  This illustrates returning data to a client
 *  that is different on a per-device basis.
 *
 *  This module contains all of the functions necessary.
 *
*/

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>

/*
 * we are extending the ocb and the attr (Timeocb_s and Timeattr_s are
 * really Timeocb_t and Timeattr_t below)
*/

struct Timeattr_s;
#define IOFUNC_ATTR_T   struct Timeattr_s
struct Timeocb_s;
#define IOFUNC_OCB_T    struct Timeocb_s

#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include <sys/neutrino.h>
#include <string.h>
#include <secpol/secpol.h>

/*
 *  Define our device attributes structure.
*/

typedef struct Timeattr_s {
    iofunc_attr_t   attr;
    char *          format;     // output format of each device
    int             time_offset; // time offset for this device in seconds
} Timeattr_t;

/*
 *  Define our open context block structure.
*/

typedef struct Timeocb_s {
    iofunc_ocb_t    ocb;        // this has 'IOFUNC_ATTR_T *attr' at its top
                                // (ocb.offset is the current position
                                // in the buffer)
    char            *buffer;    // the data returned to the client
    unsigned        bufsize;    // the size of the buffer
} Timeocb_t;

/*
 * Number of devices, and how long or format strings are allowed to be.
*/

#define NUMDEVICES  3

#define MAX_FORMAT_SIZE   64

/*
 *  Declare the tables used by the resource manager.
*/

#define TIME_DIR "/dev/time"
//#define TIME_DIR "/david/time"

//  device names table
char    *devnames [NUMDEVICES] =
{
    TIME_DIR "/now",            // offset HNow
    TIME_DIR "/hour",           // offset HHour
    TIME_DIR "/min"             // offset HMin
};

// time offset initialization array
int init_offsets[NUMDEVICES] = { 0, 3600, -2400 };


//  formats for each device
char    formats [NUMDEVICES][MAX_FORMAT_SIZE] =
{
    "%Y %m %d %H:%M:%S\n",
    "%H\n",
    "%M\n"
};

//  pathname ID table
int         pathnameID [NUMDEVICES];

//  device information table
Timeattr_t  timeattrs [NUMDEVICES];

/*
 *  some forward declarations
*/

//  I/O functions
int io_read (resmgr_context_t *ctp, io_read_t *msg, Timeocb_t *tocb);
Timeocb_t *time_ocb_calloc (resmgr_context_t *ctp, Timeattr_t *tattr);
void time_ocb_free (Timeocb_t *tocb);

//  miscellaneous support functions
char *format_time (char *format, int time_offset);
/*
 *  our connect and I/O functions
*/

resmgr_connect_funcs_t  connect_funcs;
resmgr_io_funcs_t       io_funcs;

/*
 *  our ocb allocating and freeing functions
*/

iofunc_funcs_t          time_ocb_funcs = {
    .nfuncs = _IOFUNC_NFUNCS,
    .ocb_calloc = time_ocb_calloc,
    .ocb_free = time_ocb_free,
};

/*
 *  the mount structure, we only have one so we statically declare it
*/

iofunc_mount_t         time_mount;

/*
 *  our dispatch variables
*/

dispatch_t              *dpp;
dispatch_context_t      *ctp;

int main (int argc, char **argv)
{
    printf ("time:  starting...\n");

    dpp = dispatch_create_channel(-1, DISPATCH_FLAG_NOLOCK);
    if (dpp == NULL) {
    	fprintf (stderr, "couldn't dispatch_create: %s\n", strerror (errno));
    	exit (EXIT_FAILURE);
    }

    /*
     * initialize the connect functions and I/O functions tables to
     * their defaults and then override the defaults with the
     * functions that we are providing.
    */
    
    iofunc_func_init (_RESMGR_CONNECT_NFUNCS, &connect_funcs,
                      _RESMGR_IO_NFUNCS, &io_funcs);
    io_funcs.read = io_read;
    /* This device only supports read, so disable the default write handler */
    io_funcs.write = NULL;

    /* setup the shared mount structure */
    iofunc_mount_init(&time_mount, sizeof(time_mount));
    time_mount.conf |= IOFUNC_PC_ACL;
    time_mount.funcs = &time_ocb_funcs;

    /*
     *  call secpol_resmgr_attach to register our 3 prefixes with the
     *  process manager, and also to let it know about our connect
     *  and I/O functions.
     *
     *  On error, returns -1 and errno is set.
    */

    for (int i = 0; i < NUMDEVICES; i++) {
        printf ("attaching pathname %s\n", devnames [i]);

        /* 
         *  for this sample program we are using the same mount structure
         *  for all devices, we are using it to provide the
         *  addresses of our ocb calloc and free functions.
        */

        iofunc_attr_init (&timeattrs[i].attr, S_IFREG | 0666, NULL, NULL);
        timeattrs [i].attr.mount = &time_mount;
        timeattrs [i].format = formats[i];
        timeattrs [i].time_offset = init_offsets[i] ;
        pathnameID[i] = secpol_resmgr_attach (NULL, dpp, NULL, devnames[i],
                    _FTYPE_ANY, 0, &connect_funcs, &io_funcs, &timeattrs[i].attr, NULL);
        if (pathnameID[i] == -1) {
            fprintf (stderr, "couldn't attach pathname %s, errno %d\n", devnames [i], errno);
            exit (EXIT_FAILURE);
        }
    }

    printf ("entering dispatch loop\n");

    ctp = dispatch_context_alloc (dpp);
    if ( ctp == NULL )
    {
    	perror( "dispatch_context_alloc");
    	exit(EXIT_FAILURE);
    }

    /* Transition from initialization to operational process type id */
    secpol_transition_type (NULL, NULL, 0);

    while (1) {
        if (dispatch_block (ctp) == NULL) {
            fprintf (stderr, "dispatch_block failed: %s\n", strerror (errno));
            exit (EXIT_FAILURE);
        }
        dispatch_handler (ctp);
    }
}

/*
 *  time_ocb_calloc
 *
 *  The purpose of this is to give us a place to allocate our own ocb.
 *  It is called as a result of the open being done
 *  (e.g. iofunc_open_default causes it to be called).  We register
 *  it through the mount structure.
*/

Timeocb_t *
time_ocb_calloc (resmgr_context_t *ctp, Timeattr_t *tattr)
{
    Timeocb_t   *tocb;

    printf ("in time_ocb_calloc \n");

    if ((tocb = calloc (1, sizeof (Timeocb_t))) == NULL) {
        printf ("couldn't allocate %tu bytes\n", sizeof (Timeocb_t));
        return NULL;
    }

    const unsigned ioflag = (ctp->msg->connect.ioflag & _IO_FLAG_MASK);
    // only allocate a buffer if the open includes READ
    if ((ioflag & _IO_FLAG_RD) != 0) {
		// Initialize the time stamp at open() for read time
		tocb->buffer = format_time (tattr->format, tattr->time_offset);
		if(tocb->buffer == NULL) {
			free(tocb);
			return NULL;
		}
		tocb->bufsize = strlen(tocb->buffer) + 1;
    }

    return tocb;
}

/*
 *  time_ocb_free
 *
 *  The purpose of this is to give us a place to free our ocb.
 *  It is called as a result of the close being done
 *  (e.g. iofunc_close_ocb_default causes it to be called).  We register
 *  it through the mount structure.
*/

void
time_ocb_free (Timeocb_t *tocb)
{
    printf ("in time_ocb_free \n");

    /*
     * free the buffer in case it was allocated, then free the ocb
    */

    free (tocb -> buffer);
    free (tocb);
}

/*
 *  io_read
 *
 *  At this point, the client has called their library "read"
 *  function, and expects zero or more bytes.
 */

int
io_read (resmgr_context_t *ctp, io_read_t *msg, Timeocb_t *tocb)
{
    unsigned nleft, onbytes;
    int      status;

    printf ("in io_read, offset is %ld, nbytes %d\n",
            tocb -> ocb . offset, msg -> i.nbytes);

    if ((status = iofunc_read_verify(ctp, msg, &tocb->ocb, NULL)) != EOK)
        return status;

    // No special xtypes
    if ((msg->i.xtype & _IO_XTYPE_MASK) != _IO_XTYPE_NONE) {
        return ENOSYS;
    }

    /* validate read/write offset and calculate how much data we have left */
    if (tocb->ocb.offset >= tocb->bufsize) {
    	nleft = 0;
    } else {
    	nleft = tocb->bufsize - tocb->ocb.offset;
    }

    /*
     *  on all reads (first and subsequent) calculate
     *  how many bytes we can return to the client,
     *  based upon the number of bytes available
     *  and the client's buffer size
    */

    onbytes = min(nleft, msg->i.nbytes);

    /*
     * MsgReply with the data, or when done, 0 bytes (end of file)
    */
    MsgReply (ctp->rcvid, onbytes, tocb->buffer + tocb->ocb.offset, onbytes);

    /*
     *  advance the offset to reflect the number
     *  of bytes returned to the client.
    */
    tocb->ocb.offset += onbytes;

    if (msg->i.nbytes > 0)
        tocb->ocb.attr->attr.flags |= IOFUNC_ATTR_ATIME;

    return _RESMGR_NOREPLY;
}

/*
 *  format_time()
 *
 * Format a time based on the format and time offset.
 *
 */

char *
format_time (char *format, int time_offset)
{
    char    *ptr;
    time_t  now;

    // Assume output string no longer than twice format string
    ptr = malloc(2*MAX_FORMAT_SIZE+1);
    if(ptr == NULL) {
    	return NULL;
    }
    time (&now);
    now += time_offset;
    if (strftime (ptr, 2*MAX_FORMAT_SIZE, format, localtime (&now)) == 0) {
    	free(ptr);
    	return NULL;
    }
    ptr[2*MAX_FORMAT_SIZE] = '\0';
    return ptr;
}
