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
 *  time2.c
 *
 *  This module revisits the time resource manager from writing a resource manager,
 *  adding support for devctl() to illustrate device controls for out-of-band operations.
 *
*/

#include <devctl.h>
#include <errno.h>
#include <secpol/secpol.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <string.h>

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

#include "timedctl.h"       // common structures for the device control


/*
 *  Define our device attributes structure.
*/

typedef struct Timeattr_s {
    iofunc_attr_t   attr;
    int             time_offset;   // our offset
    char            *format;    // pointer to the format string for this device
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
 *  Declare the three handles used for the three devices.
 *  These are declared in numerical order, as they serve as indices
 *  into various tables/arrays.
*/

#define NUMDEVICES  3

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

//  pathname ID table
int         pathnameID [NUMDEVICES];

//  formats for each device
char    formats [NUMDEVICES][MAX_FORMAT_SIZE] =
{
    "%Y %m %d %H:%M:%S\n",
    "%H\n",
    "%M\n"
};

/* our initial time zone offsets */
int initial_offsets[NUMDEVICES] = {0, 3600, -2400 };

//  device information table
Timeattr_t  timeattrs [NUMDEVICES];

/*
 *  some forward declarations
*/

//  I/O functions
int io_read (resmgr_context_t *ctp, io_read_t *msg, Timeocb_t *tocb);
int io_devctl(resmgr_context_t *ctp, io_devctl_t *msg, Timeocb_t *tocb);

// OCB functions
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
 *  the mount structure
*/

iofunc_mount_t         time_mount;

/*
 *  our dispatch variables
*/

dispatch_t              *dpp;
dispatch_context_t      *ctp;

int main (int argc, char **argv)
{
    printf ("time2: starting...\n");

    // If doing multiple secpol calls, it is more efficient to open the
    // security policy once as the default
    secpol_file_t *secpol_hdl = secpol_open(NULL, SECPOL_USE_AS_DEFAULT );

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
    io_funcs.devctl = io_devctl;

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
         *  for all devices, we are using it primarily to provide the
         *  addresses of our ocb calloc and free functions.
        */

        iofunc_attr_init (&timeattrs[i].attr, S_IFREG | 0666, NULL, NULL);
        timeattrs[i].attr.mount = &time_mount;
        timeattrs[i].time_offset = initial_offsets[i];
        timeattrs[i].format = strdup(formats[i]);
        if (secpol_resmgr_attach (NULL, dpp, NULL, devnames[i],  _FTYPE_ANY, 0, &connect_funcs,
        		                  &io_funcs, &timeattrs[i].attr, NULL) == -1) {
            fprintf (stderr, "couldn't attach pathname %s, errno %d\n", devnames[i], errno);
            exit (EXIT_FAILURE);
        }
    }

    printf ("entering dispatch loop\n");

    ctp = dispatch_context_alloc (dpp);
    if (ctp == NULL)
    {
    	perror( "dispatch_context_alloc");
    	exit(EXIT_FAILURE);
    }

    secpol_transition_type(NULL, NULL, 0);
    // having done all the needed secpol operations, close the security policy file
    secpol_close(secpol_hdl);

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
    // Initialize the time stamp at open() time
    tocb->buffer = format_time (tattr->format, tattr->time_offset);
    if(tocb->buffer == NULL) {
    	free(tocb);
    	return NULL;
    }
    tocb->bufsize = strlen(tocb->buffer) + 1;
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
    printf ("in time_ocb_free\n");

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

    printf ("in io_read, offset is %ld, nbytes %d\n", tocb -> ocb . offset, msg -> i.nbytes);

    if ((status = iofunc_read_verify(ctp, msg, &tocb->ocb, NULL)) != EOK)
    {
        return status;
    }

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

    if (msg->i.nbytes > 0) {
        tocb->ocb.attr->attr.flags |= IOFUNC_ATTR_ATIME;
    }

    return _RESMGR_NOREPLY;
}

/*
 *  io_devctl
 *
 *  This routine gets called whenever the client does "devctl"
 *  calls.  It is responsible for decoding the command sent via
 *  the "dcmd" member, and then taking the appropriate action,
 *  either getting data from the structure and putting it into
 *  the attribute structure, or the reverse.
*/

int
io_devctl (resmgr_context_t *ctp, io_devctl_t *msg, Timeocb_t *tocb)
{
    size_t  nbytes;
    int     status;
    char    *new_format;

    printf ("in io_devctl\n");

    status = iofunc_devctl_default (ctp, msg, &tocb->ocb);
    /* _RESMGR_DEFAULT says this was an unknown (to the default handler)
     * devctl, so it is one we need to handle.  If anything but this is
     * returned, the default handler took care of it.
     */
    if (status != _RESMGR_DEFAULT)
    {
    	 return status;
    }

    nbytes = 0;

    switch (msg -> i.dcmd) {
    case    DCMD_DEVTIME_SETFMT:
        printf ("got SETFMT, format \n");

    	// Treat this as an "output" operation, and require write access.
    	if (!(tocb->ocb.ioflag & _IO_FLAG_WR)) {
    		return EPERM;
    	}

    	/* make sure we have all the data the client promised */
    	if( msg->i.nbytes > ctp->size - sizeof(*msg) ) {
    		return EBADMSG;
    	}

    	/* we only allow formats of MAX_FORMAT_SIZE */
    	if( msg->i.nbytes > MAX_FORMAT_SIZE )
		{
			return EINVAL;
		}

    	// allocate buffer, with one more byte in case incoming is not NUL-terminated
    	new_format = malloc(msg->i.nbytes +1);
    	if( new_format == NULL ) {
    		return ENOMEM;
    	}
    	char *idata = _IO_INPUT_PAYLOAD(msg);
    	// copy the data from the receive buffer -- we know it is all there
    	memcpy(new_format, idata, msg->i.nbytes);
    	// and NUL-terminate just in case
    	new_format[msg->i.nbytes] = '\0';

    	// attempt to do formating for output with the new format to check if
    	// that it doesn't produces something that's too large
    	char *temp = format_time(new_format, 0);
    	free(temp);
    	if( temp == NULL ) {
    		free(new_format);
    		return EINVAL;
    	}

        printf ("new format was: '%s'\n", new_format);

        free(tocb->ocb.attr->format);
        tocb->ocb.attr->format = new_format;
        break;

     case    DCMD_DEVTIME_GETFMT:
        printf ("got GETFMT\n");

        // Treat this as an "input" operation, and require read access.
    	if (!(tocb->ocb.ioflag & _IO_FLAG_RD)) {
    		return EPERM;
    	}

    	nbytes = strlen(tocb->ocb.attr->format)+1;

    	// The resmgr framework guarantees 1024 bytes at msg pointer, so our result
    	// will always fit there as our maximum format string is much less than
    	// that, so we can just copy to the bytes after the msg pointer
    	char *odata = _IO_OUTPUT_PAYLOAD(msg);
        strcpy (odata, tocb->ocb.attr->format);
        break;
     case    DCMD_DEVTIME_SET_TOFFSET:
        printf ("got SETTZ \n");

    	// Treat this as an "output" operation, and require write access.
    	if (!(tocb->ocb.ioflag & _IO_FLAG_WR)) {
    		return EPERM;
    	}

    	/* this must have (at least) one 4-byte int as data, make sure we have that much data */
    	if( ctp->size - sizeof(*msg) < sizeof(int) ) {
    		return EBADMSG;
    	}
    	int *stoffset = _IO_INPUT_PAYLOAD(msg);
 		printf("The new time offset was %d\n", *stoffset);
        tocb->ocb.attr->time_offset = *stoffset;
        break;
     case    DCMD_DEVTIME_GET_TOFFSET:
  		printf("got GETTZ\n");

  		// Treat this as an "input" operation, and require read access.
    	if (!(tocb->ocb.ioflag & _IO_FLAG_RD)) {
    		return EPERM;
    	}

    	nbytes = sizeof(int);
    	// make sure we have space in our receive buffer to build the reply
    	if(ctp->offset + sizeof(*msg) + nbytes > ctp->msg_max_size) {
    		return EBADMSG;
    	}
    	int *gtoffset = _IO_OUTPUT_PAYLOAD(msg);
     	*gtoffset = tocb->ocb.attr->time_offset;
        break;
     default:
     	// unknown or unrecognised dev ctrl
       	printf("Unknown devctl received\n");
     	return ENOTTY;
     	break;
    }

	msg->o.ret_val = 0;
	MsgReply(ctp->rcvid, EOK, msg, sizeof(*msg)+nbytes);
	return _RESMGR_NOREPLY;
}

/*
 *  format_time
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
    ptr[2*MAX_FORMAT_SIZE] = '\0';
    time (&now);
    now += time_offset;
    if (strftime (ptr, 2*MAX_FORMAT_SIZE, format, localtime (&now)) == 0) {
    	free(ptr);
    	return NULL;
    }
    return ptr;
}
