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
 *  ionotify.c
 *
 *  This is a resource manager that handles a queueing object.  It handles:
 *  - blocking readers if no data available
 *  - blocking writers if no queue space available
 *  - unblocking readers and writers as appropriate
 *  - notifying readers when data added to the queue
 *  - notifying writers when queue space becomes available
 *
 *  It currently handles only a single queue object, but could easily be
 *  extended to support multiple as all of the state information is done
 *  in the per-object attribute structure.
 *
 *  Note that the name, /dev/ionotify, would be something different if
 *  you changed IONOTIFY_NAME in ionotify.h.
 *
*/

#include <errno.h>
#include <secpol/secpol.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>

struct device_attr_s;
#define IOFUNC_ATTR_T   struct device_attr_s

#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include <sys/neutrino.h>
#include <sys/resmgr.h>

#include "ionotify.h"           /* contains device name */

typedef struct data_item_t  data_item_t;
struct data_item_t {
    data_item_t         *next;
    size_t  			datalen;
    char                *data;
};

typedef struct blocked_client_t blocked_client_t;
struct blocked_client_t {
    blocked_client_t    *next;
    rcvid_t             rcvid;
    size_t              nbytes;
    int					coid;
    int					scoid;
};


#define MAX_ITEMS 2 // maximum number of queued entries this example will store

/* the extended attributes structure */
typedef struct device_attr_s {
    iofunc_attr_t   attr;
    iofunc_notify_t notify[3];  // notification list used by iofunc_notify*()
    data_item_t *queue;         // queued data for this device
    unsigned nitems;            // number of queued data items (0 to MAX_ITEMS)
    blocked_client_t *readers, *writers; // blocked list for readers and writers
} device_attr_t;


// client list function prototypes
int add_client_to_list (blocked_client_t **client_list, resmgr_context_t *ctp, size_t nbytes);
void remove_client_from_list (blocked_client_t **list);
bool remove_client_from_list_rcvid ( blocked_client_t **list, rcvid_t rcvid );
void unblock_all (blocked_client_t **client_list,  int coid, int scoid );

// queued data function prototypes
int add_data_item (data_item_t **list, char *data, int data_len);
char * get_first_data_item (data_item_t **list, size_t *datalen);


// io functions
int io_read (resmgr_context_t *ctp, io_read_t  *msg, RESMGR_OCB_T *ocb);
int io_write(resmgr_context_t *ctp, io_write_t *msg, RESMGR_OCB_T *ocb);
int io_unblock (resmgr_context_t *ctp, io_pulse_t *msg, RESMGR_OCB_T *ocb);
int	io_close_dup (resmgr_context_t *ctp, io_close_t *msg, RESMGR_OCB_T *ocb);
int io_notify (resmgr_context_t *ctp, io_notify_t *msg, RESMGR_OCB_T *ocb);

resmgr_connect_funcs_t  connect_funcs;
resmgr_io_funcs_t       io_funcs;
dispatch_t              *dpp;
dispatch_context_t      *ctp;
device_attr_t			queue_attr;  // globally declared, so everything is zero, all pointers NULL

int main (int argc, char **argv)
{
    dpp = dispatch_create_channel(-1, DISPATCH_FLAG_NOLOCK);
    if (dpp == NULL) {
    	fprintf (stderr, "couldn't dispatch_create: %s\n", strerror (errno));
    	exit (EXIT_FAILURE);
    }

    iofunc_func_init (_RESMGR_CONNECT_NFUNCS, &connect_funcs,
                      _RESMGR_IO_NFUNCS, &io_funcs);
    io_funcs.read = io_read;
    io_funcs.write = io_write;
    io_funcs.unblock = io_unblock;
    io_funcs.notify = io_notify;
    io_funcs.close_dup = io_close_dup;
    // disable some operations that don't make sense
    io_funcs.lseek = NULL;
    io_funcs.lock = NULL;
    io_funcs.mmap = NULL;

    iofunc_attr_init (&queue_attr.attr, S_IFNAM | 0666, NULL, NULL);
    IOFUNC_NOTIFY_INIT(queue_attr.notify);

    if(secpol_resmgr_attach (NULL, dpp, NULL, IONOTIFY_NAME, _FTYPE_ANY, 0,
                            &connect_funcs, &io_funcs, &queue_attr.attr, NULL) == -1 )
    {
    	perror( "secpol_resmgr_attach" );
    	return EXIT_FAILURE;
    }

    ctp = dispatch_context_alloc (dpp);
    if (ctp == NULL)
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
 *  io_read
 *
*/

int
io_read (resmgr_context_t *ctp, io_read_t *msg, RESMGR_OCB_T *ocb)
{
    int     status;
    size_t  nbytes;
    int     nonblock;
    char    *data;
    size_t  databytes;
    device_attr_t   *attr = ocb->attr;  // for convenience

    printf ("in io_read\n");

    if ((status = iofunc_read_verify(ctp, msg, ocb, &nonblock)) != EOK) {
        fprintf (stderr, "iofunc_read_verify failed: %s\n", strerror(status));
        return status;
    }

    if ( (msg->i.xtype & _IO_XTYPE_MASK) != _IO_XTYPE_NONE) {
        return ENOSYS;
    }

    if (msg->i.nbytes == 0) {
    	MsgReply(ctp->rcvid, 0, NULL, 0);
    	return _RESMGR_NOREPLY;
    }

    // don't support read in a combine message
    if (ctp->offset != 0) {
    	return EBADMSG;
    }

    data = get_first_data_item(&attr->queue, &databytes);
    if (data == NULL) {
        /* we have no data for the client at this time */
        if (nonblock) {
            /* the client does not want us to leave it blocked */
            return EAGAIN;    /* tell client to try again later */
        }
        /* store away the client's info so we can reply later */
        if (add_client_to_list (&attr->readers, ctp, msg->i.nbytes) == -1) {
            return errno;
        }
        /* leave client blocked */
        return _RESMGR_NOREPLY;
    }

    /*
     * Copy the data to the client for the appropriate length, then
     * free the data.
    */

    nbytes = min (databytes, msg->i.nbytes);
    MsgReply(ctp->rcvid, nbytes, data, nbytes);
    free (data);

    // reduce count
    attr->nitems--;

    // check for blocked writers until we successfully get data from a client
    while ( attr->writers && (attr->nitems < MAX_ITEMS) )
    {
		// there is (at least one) blocked writer, try to get its data and add to queue...
		data = malloc( attr->writers->nbytes );
		if (data == NULL)
		{
			MsgError( attr->writers->rcvid, ENOMEM );
		}
		else
		{
			// copy data from client -- as this isn't our current client, we can't use resmgr_msgget,
			// and the data isn't in our receive buffer at all.  So, we have to directly read it.
			//
			const ssize_t writer_nb = MsgRead( attr->writers->rcvid, data, attr->writers->nbytes, sizeof(io_write_t) );
			if (writer_nb == attr->writers->nbytes) {
				if (add_data_item(&attr->queue, data, attr->writers->nbytes) == -1)
				{
					MsgError( attr->writers->rcvid, ENOMEM );
					free( data );
				}
				else
				{
					MsgReply( attr->writers->rcvid, attr->writers->nbytes, NULL, 0 );
					attr->nitems++;
				}
			} else {
				free( data );
				if (writer_nb == -1) {
					MsgError( attr->writers->rcvid, errno  );
				}
				else
				{
					// client didn't send as many bytes as promised
					MsgError( attr->writers->rcvid, EBADMSG );
				}

			}
		}
		remove_client_from_list(&attr->writers);
    }

    // still have room for at least one writer, so notify anyone waiting to write
    if(	attr->nitems < MAX_ITEMS )
	{
		// if no blocked writers, notify others for write...
		iofunc_notify_trigger (attr->notify, attr->nitems, IOFUNC_NOTIFY_OUTPUT);
	}

    return _RESMGR_NOREPLY;
}

/*
 *  io_write
 *
*/

int
io_write (resmgr_context_t *ctp, io_write_t *msg, RESMGR_OCB_T *ocb)
{
    char    *data;
    int     status;
    ssize_t nbytes;
    int		nonblock;
    device_attr_t   *attr = ocb->attr;

    printf ("in io_write\n");

    if ((status = iofunc_write_verify(ctp, msg, ocb, &nonblock)) != EOK) {
        fprintf (stderr, "iofunc_write_verify failed: %s\n", strerror(status));
        return status;
    }

    if ( (msg->i.xtype & _IO_XTYPE_MASK) != _IO_XTYPE_NONE) {
        return ENOSYS;
    }

    if (msg->i.nbytes == 0) {
    	MsgReply(ctp->rcvid, 0, NULL, 0);
        return _RESMGR_NOREPLY;
    }

    // don't support write in a combine message
    if (ctp->offset != 0) {
    	return EBADMSG;
    }

    // are we out of queue space?
    if ( attr->nitems >= MAX_ITEMS )
    {
    	if (nonblock) {
    		/* the client does not want us to leave it blocked */
    		return EAGAIN;    /* tell client to try again later */
    	}
    	/* store away the client's info so we can get data and reply later */
    	if (add_client_to_list (&attr->writers, ctp, msg->i.nbytes) == -1) {
    		return ENOMEM;
    	}
    	/* leave the writer blocked */
    	return _RESMGR_NOREPLY;
    }

    // room to add data to a queue...
    data = malloc (msg->i.nbytes );
    if (data == NULL) {
        return ENOMEM;
    }

    nbytes = resmgr_msgget(ctp, data, msg->i.nbytes, sizeof(*msg));
    if (nbytes == -1) {
    	free(data);
    	return errno;
    }
    if (nbytes != msg->i.nbytes) {
    	free(data);
    	return EBADMSG;
    }

    if (attr->readers != NULL) {
        /* a client is waiting, give it the data */
        nbytes = min (attr->readers->nbytes, nbytes);
        MsgReply (attr->readers->rcvid, nbytes, data, nbytes);
        free (data);
        remove_client_from_list(&attr->readers);
    } else {
        /* no clients are waiting for data, store it away */
        if (add_data_item(&attr->queue, data, nbytes) == -1)
        {
        	free (data );
            return ENOMEM;
        }
        // notify readers that data is, now, available
        attr->nitems++;
        iofunc_notify_trigger (attr->notify, attr->nitems, IOFUNC_NOTIFY_INPUT);
    }

    MsgReply(ctp->rcvid, nbytes, NULL, 0);

    return _RESMGR_NOREPLY;
}

int
io_unblock (resmgr_context_t *ctp, io_pulse_t *msg, RESMGR_OCB_T *ocb)
{
    printf ("in io_unblock\n");

    // check both lists of blocked clients for removal
    if (remove_client_from_list_rcvid (&ocb->attr->readers, ctp->rcvid) ||
    	remove_client_from_list_rcvid (&ocb->attr->writers, ctp->rcvid)) {
    	// unblock client if on one of our lists
  		printf("Unblocked a client from one of our lists\n");
    	MsgError(ctp->rcvid, -1);
    } else {
    	/* this is an error of some sort -- we have an unblock pulse for a client we don't know about.
    	 * Leave client blocked, and log failure, to give some hope of tracking down where the failure is
    	 */
        printf("Error: unblock for a client not on our list of blocked clients, rcvid: %ld\n", ctp->rcvid);

    }

    return (_RESMGR_NOREPLY);
}
/*
 *  io_notify
 *
 *  This is called when the client calls ionotify() to ask to be
 *  notified about something.
*/
int
io_notify (resmgr_context_t *ctp, io_notify_t *msg, RESMGR_OCB_T *ocb)
{
    device_attr_t   *attr = ocb->attr;
    int             trig = 0;
    int             rc;

    printf ("in io_notify\n");

    /*
     * 'trig' tells iofunc_notify() which conditions are currently
     * satisfied.
     */

    if (attr->nitems > 0)
        trig = _NOTIFY_COND_INPUT;      /* we have some data available */
    if (attr->nitems < MAX_ITEMS)
    	trig |= _NOTIFY_COND_OUTPUT;    /* we can accept at least one write */

    rc = iofunc_notify (ctp, msg, attr->notify, trig, NULL, NULL);

    return (rc);
}


int	io_close_dup (resmgr_context_t *ctp, io_close_t *msg, RESMGR_OCB_T *ocb)
{
    printf ("in io_close_dup\n");

    // unblock any clients blocked on the FD being closed
	unblock_all( &ocb->attr->readers, ctp->info.coid, ctp->info.scoid );
	unblock_all( &ocb->attr->writers, ctp->info.coid, ctp->info.scoid );

	// notify any clients waiting for notifications on the FD being closed - mostly to release poll() / select() calls
	iofunc_notify_trigger_strict( ctp, ocb->attr->notify, INT_MAX, IOFUNC_NOTIFY_INPUT);
	iofunc_notify_trigger_strict( ctp, ocb->attr->notify, INT_MAX, IOFUNC_NOTIFY_OUTPUT );
	iofunc_notify_trigger_strict( ctp, ocb->attr->notify, INT_MAX, IOFUNC_NOTIFY_OBAND );

	// free notification objects from this client
	iofunc_notify_remove (ctp, ocb->attr->notify);

	// do rest of the regular close (dup) handling
	return iofunc_close_dup_default(ctp, msg, ocb );
}


// client list functions - implementation

int add_client_to_list (blocked_client_t **client_list, resmgr_context_t *ctp, size_t nbytes)
{
    blocked_client_t    *client, *prev; /* blocked_client_t is defined above */

    client = calloc (1, sizeof(blocked_client_t));  /* will be zero filled */
    if (client == NULL)
        return -1;
    client->rcvid = ctp->rcvid;
    client->coid = ctp->info.coid;
    client->scoid = ctp->info.scoid;
    client->nbytes = nbytes;

    /* go to the end of the list */
    for (prev = *client_list; prev && prev->next != NULL; prev = prev->next);

    if (prev == NULL)
    	*client_list = client;
    else
        prev->next = client;
    return 0;
}

void remove_client_from_list (blocked_client_t **list)
{
    blocked_client_t    *client;

    if (*list == NULL)
        return;
    client = *list;
    *list = client->next;
    free (client);
}

bool remove_client_from_list_rcvid ( blocked_client_t **list, rcvid_t rcvid )
{
    blocked_client_t    *client, *prev;
    prev = NULL;
    for (client = *list; client != NULL; client = client->next) {

        if (client->rcvid == rcvid) {
            if (prev != NULL)
                prev->next = client->next;
            else
                *list = client->next;
            free (client);
            return true;
        }
        prev = client;
    }
    return false;
}

void unblock_all (blocked_client_t **client_list,  int coid, int scoid )
{
    blocked_client_t    *client, *prev;
    prev = NULL;
    client = *client_list;
    while ( client != NULL )
    {
    	if ( (client->coid == coid) && (client->scoid == scoid) )
    	{
    		MsgError( client -> rcvid, EBADF );
    		if (prev != NULL)  // anywhere but the head of the list
    		{
    			prev->next = client->next;
    			free(client);
    			client = prev->next;
    		}
    		else  // head of the list case
    		{
    			*client_list = client->next;
    			free(client);
    			client = *client_list;
    		}
    	}
    	else  // no match, just walk to next list entry, tracking previous entry
    	{
    		prev = client;
    		client = client->next;
    	}

    }
}

// queued data function implementation


int add_data_item (data_item_t **list, char *data, int data_len)
{
    data_item_t *item, *prev;   /* data_item_t is defined above */

    item = calloc (1, sizeof(data_item_t)); /* will be zero filled */
    if (item == NULL)
        return -1;
    item->data = data;
    item->datalen = data_len;

    /* go to the end of the list */
    for (prev = *list; prev && prev->next != NULL; prev = prev->next);

    if (prev == NULL)
        *list = item;
    else
        prev->next = item;
    return 0;
}

char * get_first_data_item (data_item_t **list, size_t *datalen)
{
    char        *data;
    data_item_t *item;

    if (*list == NULL)
        return NULL;
    item = *list;
    data = item->data;
    *datalen = item->datalen;
    *list = item->next;
    free (item);
    return data;
}
