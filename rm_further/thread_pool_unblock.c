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
 *  thread_pool_unblock.c
 *
 *  This module contains the source code for a resource manager
 *  to demonstrate multi-threaded handling of client requests, and
 *  the unblocking of client requests using
 *  a thread pool.
 *
 *  This is the complex case - io functions operate for an extended period of time (up to 10 seconds).
 *  How to:
 *    - unblock thread in reasonable time
 *    - not accidentally unblock a new client with an old response
 *    - cancel operation - is just sleep, with no on-going state, so can just hit with signal
 *
 *    Solution:
 *     - add a thread-working bitfield to the attribute structure, which may be accessed unlocked (atomic functions)
 *     - limit max threads to 32 to fit in a 32-bit value
 *     - set this when a thread start working
 *     - clear this when we reply in an unblock handler
 *     - check this before replying in the read handler
 *
*/


#include <errno.h>
#include <pthread.h>
#include <secpol/secpol.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <sys/neutrino.h>

/*
 * Extend our attribute structure
 */
struct TPattr_s;
#define IOFUNC_ATTR_T   struct TPattr_s

#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include <string.h>
#include <atomic.h>
#include <spawn.h>

/*
 *  Define our extended device attributes structure.
*/
typedef struct TPattr_s {
    iofunc_attr_t   attr;
    int             device;     // one of TP_FAST, TP_MEDIUM, TP_SLOW (see below)
    unsigned        thread_working_bitfield;  // thread working if bitfield & (1 << (threadid - 1 ) ),
                                              // may be examined/modified without locking the attribute structure!
} TPattr_t;


/*
 *  Declare the three handles used for the three devices.
 *  These are declared in numerical order, as they serve as indicies
 *  into various tables/arrays.
*/

#define TP_FAST        0
#define TP_MEDIUM      1
#define TP_SLOW        2
#define NUM_DEVICES    3

#define TP_DIR "/tp"
//#define TP_DIR "/david/tp"

//  device names table
char    *devnames[NUM_DEVICES] =
{
    TP_DIR "/fast",            // offset TP_FAST
    TP_DIR "/medium",           // offset TP_MEDIUM
    TP_DIR "/slow"             // offset TP_SLOW
};


//  pathname ID table
int         pathnameID[NUM_DEVICES];

//  device information table
TPattr_t  tpattrs[NUM_DEVICES];

//  the number of threads we'll need
#define DEFAULT_NUM_THREADS 4
int num_threads;

/*
 *  some forward declarations
*/

void options (int argc, char **argv);
void sighdlr( int signal );


//  I/O functions
int io_read (resmgr_context_t *ctp, io_read_t *msg, iofunc_ocb_t *tocb);
int io_unblock (resmgr_context_t *ctp, io_pulse_t *msg, RESMGR_OCB_T *ocb);

//  our resource manager's main loop, used in single- and multithreaded mode
void *resmgr_mainloop(void *dpp);

/*
 *  our connect and I/O functions
*/

resmgr_connect_funcs_t  connect_funcs;
resmgr_io_funcs_t       io_funcs;

/*
 *  some miscellaneous variables
*/

int     opts, optm;

int main (int argc, char **argv)
{
    int i, ret;
    sigset_t  mask;
    dispatch_t *dpp; // our dispatch, resource manager and iofunc variables

    printf ("thread_pool_unblock:  starting...\n");

    options (argc, argv);

    // If doing multiple secpol calls, it is more efficient to open the
    // security policy once as the default
    secpol_file_t *secpol_hdl = secpol_open(NULL, SECPOL_USE_AS_DEFAULT );

    // set up signal handling, use SIGTRMIN
    sigemptyset( &mask );
    sigaddset( &mask, SIGRTMIN );
    pthread_sigmask( SIG_BLOCK, &mask, NULL );
    signal( SIGRTMIN, sighdlr );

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
    io_funcs.read = io_read;
    io_funcs.unblock = io_unblock;
    io_funcs.lock = NULL; // don't support flocks, so don't have to worry about unblocks from that list

    /*
     *  call secpol_resmgr_attach to register our 3 prefixes with the
     *  process manager, and register our connect
     *  and I/O functions with the resmgr library.
     *
     *  On error, returns -1 and errno is set.
    */

    for (i = 0; i < NUM_DEVICES; i++) {
        printf ("attaching pathname %s\n", devnames [i]);

        iofunc_attr_init (&tpattrs[i].attr, S_IFCHR | 0666, NULL, NULL);
        tpattrs[i].device = i;
        pathnameID[i] = secpol_resmgr_attach (NULL, dpp, NULL, devnames[i],
                    _FTYPE_ANY, 0, &connect_funcs, &io_funcs, &tpattrs[i].attr, NULL);

        if (pathnameID[i] == -1) {
            fprintf (stderr, "couldn't attach pathname %s, errno %d\n", devnames[i], errno);
            exit (EXIT_FAILURE);
        }
    }

    secpol_transition_type(NULL, NULL, 0);
    // having done all the needed secpol operations, close the security policy file
    secpol_close(secpol_hdl);

    if (opts) {
        printf ("entering single-threaded dispatch loop\n");
        resmgr_mainloop (dpp);
    
    } else if (optm)  {
    	pthread_t tid;

        printf ("configuring and launching thread pool \n");

        /*
         *  Create our pool of threads. They'll be passed dpp to avoid
         *  using a global variable. Notice that the loop creates one fewer
         *  threads than num_threads. That's because we'll have the "main"
         *  thread be one of the thread pool threads (see below).
        */
        
        for (int i = 0; i < num_threads-1; i++) {
			ret = pthread_create (&tid, NULL, resmgr_mainloop, dpp);
			if (ret != EOK) {
				fprintf (stderr, "pthread_create failed: %s\n", strerror (ret));
				exit (EXIT_FAILURE);
			}

			// give them all a name
			pthread_setname_np (tid, "resmgr_pool_thread");
        }


        /*
         *  This thread, the "main" thread will also be a part of the thread
         *  pool so we call resmgr_mainloop().
         */
        pthread_setname_np (0, "resmgr_pool_thread");
        resmgr_mainloop (dpp);

        /*
         *  Alternatively, we could have used
         *  this thread for something else:
         *  - a signal handling thread: mask signals for the thread pool threads
         *    but leave them unmasked for this thread
         *  - a high priority interrupt handling thread if we were a driver with
         *    tight hardware timing requirements
         */

    }
    else
    {
    	printf("shouldn't be able to get here\n");
    }
    
    return EXIT_SUCCESS;
}


/*
 *  resmgr_mainloop
 *
 *  This is the main loop for our resource manager. If we're running single-
 *  threaded then it's called only once. If we're running multithreaded then
 *  each thread in our thread pool is using it.
 */

void *resmgr_mainloop (void *data)
{
    dispatch_t *dpp = data;
    dispatch_context_t *ctp;

    ctp = dispatch_context_alloc (dpp);
    if (ctp == NULL) {
    	perror ("dispatch_context_alloc");
    	exit (EXIT_FAILURE);
    }

    while (1) {
        if (dispatch_block (ctp) == NULL) {
            fprintf (stderr, "dispatch_block failed: %s\n", strerror (errno));
            exit (EXIT_FAILURE);
        }
        dispatch_handler (ctp);
    }

    return NULL;
}

void signalable_delay( int msecs )
{
    sigset_t  mask;

    sigemptyset( &mask );  // cannot fail
    (void) sigaddset( &mask, SIGRTMIN ); // will not fail for SIGRTMIN

    if( pthread_sigmask( SIG_UNBLOCK, &mask, NULL ) != EOK )
    {
    	perror( "unexpected pthread_sigmask failure:");
    	exit( EXIT_FAILURE );
    }
	(void) delay( msecs );  // do not care if we finish early
	if (pthread_sigmask( SIG_BLOCK, &mask, NULL  ) != EOK )
    {
    	perror( "unexpected pthread_sigmask failure:");
    	exit( EXIT_FAILURE );
    }
}

/*
 *  io_read
 *
 *  At this point, the client has called their library "read"
 *  function, and expects zero or more bytes.
 *  We are getting the device number for which we are handling
 *  this request via the "tocb -> ocb . attr -> device" parameter.
*/

static char *device_data[NUM_DEVICES] = {
    "fast data ", "medium data ", "slow data " };

int
io_read (resmgr_context_t *ctp, io_read_t *msg, iofunc_ocb_t *ocb)
{
    int     device;
    int     status;
    int nb;
    unsigned bits, mybit;

    printf ("in io_read\n");

    if ((status = iofunc_read_verify(ctp, msg, ocb, NULL)) != EOK)
        return status;
        
    // No special xtypes
    if ((msg->i.xtype & _IO_XTYPE_MASK) != _IO_XTYPE_NONE) {
        return ENOSYS;
    }

    mybit = 1 << (pthread_self() -1);
    atomic_set( &ocb->attr->thread_working_bitfield, mybit ); // this thread is working on this device

    /* figure out device based on ocb */
    device = ocb -> attr -> device;

    nb = min( msg->i.nbytes, strlen(device_data[device]));

    if (msg->i.nbytes > 0)
        ocb->attr->attr.flags |= IOFUNC_ATTR_ATIME;

    switch (device ) {
        case TP_FAST:
            printf("got read from fast\n");
            signalable_delay( 100 ); /* 100 ms */
        break;
        case TP_MEDIUM:
            printf("got read from medium\n");
            signalable_delay( 1000 ); /* 1 s */
        break;
        case TP_SLOW:
            printf("got read from slow\n");
            signalable_delay( 10000 ); /* 10 s */
        break;
    }

    bits = atomic_clr_value(&ocb->attr->thread_working_bitfield, mybit );
    if( bits & mybit )
    {
    	// I still need to reply
    	MsgReply(ctp->rcvid, nb, device_data[device], nb);
    }

    return _RESMGR_NOREPLY;
}

unsigned bit_to_tid( unsigned bit )
{
	unsigned result;

	for(result = -1; bit > 0; bit >>= 1, result++) ;
	return result + 1;  // bit 0 corresponds to tid 1
}
/*
 * io_unblock
 *
 * A synthesized callout if an unblock pulse comes in.
 *
 * We need to make sure a thread hasn't yet replied to the client, and unblock if needed -- but also tell that thread not to do so.
 */
int io_unblock (resmgr_context_t *ctp, io_pulse_t *msg, RESMGR_OCB_T *ocb)
{
	unsigned bit_check, bit_result, tid;

    printf ("in io_unblock\n");

	bit_check = ocb->attr->thread_working_bitfield;  // can only be one bit set, because set within lock, and only one
													// thread can lock the attr
	bit_result = atomic_clr_value( &ocb->attr->thread_working_bitfield, bit_check ); // clear the bit, if set, returns original

	// if bit_result is true, then bit_check had one bit set, and when we cleared it, it was still set.  Therefore the client has
	// not yet been replied to.  If it is zero, then either the client was replied to before this function was entered, or the
	// read handler did its atomic_clear_value after we read the value into bit_check, but before we cleared it.
	if ( bit_result )
	{
		// the client has not been unblocked, therefore we need to do so
		(void) MsgError( ctp->rcvid, -1 );  // nothing useful we can do on a failure here
		// and "cancel" the operation by hitting the working thread with a signal to unblock the sleep
		tid = bit_to_tid( bit_result );
		(void) pthread_kill( tid, SIGRTMIN );  // nothing useful we can do on a failure here; most likely the thread is already dead
	}

	return _RESMGR_NOREPLY;
}

/*
 *  options
 *
 *  This routine handles the command line options.
 *  For our /tp devices, we support:
 *      -s      single thread operation
 *      -m      multi-threaded operation
 *      -n      number of threads for the pool
*/

void
options (int argc, char **argv)
{
    int     opt, optn_given = 0;
   
    opts = 0;
    optm = 0;
    num_threads = DEFAULT_NUM_THREADS;

    while ((opt = getopt (argc, argv, "smn:")) != -1) {
       switch (opt) {
       case 's':
           opts = 1;
           break;
       case 'm':
    	   optm = 1;
    	   break;
       case 'n':
    	   num_threads = atoi (optarg);
    	   optn_given = 1;
          break;
       default:
    	   printf("Unknown options %c\n", opt );
    	   break;
       }
    }
    if( optm && opts )
    {
    	printf("can not run in both single- (-s) and multi- (-m) threaded mode at the same time\n");
    	exit( EXIT_FAILURE);
    }
    if (optn_given && opts) {
    	printf("can not give both single-threaded (-s) and a number of threads (-n) at the same time\n");
    	exit( EXIT_FAILURE);
    }
    if(! (optm || opts ))
    {
    	// default to running the solution multi-threaded
    	optm = 1;
    	printf("neither single- (-s) nor multi- (-m) threaded mode specified, defaulting to multi-threaded\n");
    }
    if (num_threads <= 0) {
        printf("for the -n option, the number of threads must be greater than 0\n");
    }
}

void sighdlr(int signal )
{
	return;
}
