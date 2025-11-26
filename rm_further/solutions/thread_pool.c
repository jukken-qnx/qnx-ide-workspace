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
 *  thread_pool.c
 *
 *  This module contains the source code for a resource manager
 *  to demonstrate multi-threaded handling of client requests using
 *  a thread pool.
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

/*
 *  Define our extended device attributes structure.
*/
typedef struct TPattr_s {
    iofunc_attr_t   attr;
    int             device;     // one of TP_FAST, TP_MEDIUM, TP_SLOW (see below)
} TPattr_t;


/*
 *  Declare the three identifiers used for the three devices.
 *  These are declared in numerical order, as they serve as indices
 *  into various tables/arrays.
*/

#define TP_FAST        0
#define TP_MEDIUM      1
#define TP_SLOW        2
#define NUM_DEVICES    3

#define TP_DIR "/tp"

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
#define DEFAULT_NUM_THREADS 3
int num_threads;

/*
 *  some forward declarations
*/

void options (int argc, char **argv);

//  I/O functions
int io_read (resmgr_context_t *ctp, io_read_t *msg, iofunc_ocb_t *tocb);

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
    dispatch_t *dpp; // our dispatch, resource manager and iofunc variables

    printf ("thread_pool: starting...\n");

    options (argc, argv);

    // If doing multiple secpol calls, it is more efficient to open the
    // security policy once as the default
    secpol_file_t *secpol_hdl = secpol_open(NULL, SECPOL_USE_AS_DEFAULT );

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

        if (pathnameID [i] == -1) {
            fprintf (stderr, "couldn't attach pathname %s, errno %d\n", devnames [i], errno);
            exit (EXIT_FAILURE);
        }
    }

    secpol_transition_type(NULL, NULL, 0);
    // having done all the needed secpol operations, close the security policy file
    secpol_close(secpol_hdl);

    if (opts) {
        printf ("entering single-threaded dispatch loop\n");

        resmgr_mainloop (dpp);
    
    } else if (optm) {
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

    } else {
    	printf ("shouldn't be able to get here\n");
    }
    
    return 0;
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
    

    printf ("in io_read\n");

    if ((status = iofunc_read_verify(ctp, msg, ocb, NULL)) != EOK)
        return status;
        
    // No special xtypes
    if ((msg->i.xtype & _IO_XTYPE_MASK) != _IO_XTYPE_NONE) {
        return ENOSYS;
    }

    /* figure out device based on ocb */
    device = ocb -> attr -> device;

    switch (device) {
        case TP_FAST:
            printf("got read from fast\n");
            delay( 100 ); /* 100 ms */
        break;
        case TP_MEDIUM:
            printf("got read from medium\n");
            delay( 1000 ); /* 1 s */
        break;
        case TP_SLOW:
            printf("got read from slow\n");
            delay( 10000 ); /* 10 s */
        break;
    }

    nb = min( msg->i.nbytes, strlen(device_data[device]) );
    MsgReply(ctp->rcvid, nb, device_data[device], nb);
 
    if (nb > 0)
        ocb->attr->attr.flags |= IOFUNC_ATTR_ATIME;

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
    if (optm && opts) {
    	printf("can not run in both single- (-s) and multi- (-m) threaded mode at the same time\n");
    	exit( EXIT_FAILURE);
    }
    if (optn_given && opts) {
    	printf("can not give both single-threaded (-s) and a number of threads (-n) at the same time\n");
    	exit( EXIT_FAILURE);
    }
    if (!(optm || opts)) {
    	// default to running the solution multi-threaded
    	optm = 1;
    	printf("neither single- (-s) nor multi- (-m) threaded mode specified, defaulting to multi-threaded\n");
    }
    if (num_threads <= 0) {
        printf("for the -n option, the number of threads must be greater than 0\n");
    }
}
