/*
 * Copyright (c) 2025, BlackBerry Limited. All rights reserved.
 *
 * BlackBerry Limited and its licensors retain all intellectual property and
 * proprietary rights in and to this software and related documentation. Any
 * use, reproduction, disclosure or distribution of this software and related
 * documentation without an express license agreement from BlackBerry Limited
 * is strictly prohibited.
 */

/* unblock_close_server.c
 *
 * This is the update nonblock example, which now handles unblocking clients that
 * have been left blocked (on read).
 *
 * This version further updates it to demonstrate unblocking when an fd is close()d while another thread/process is
 * blocked on that fd.
 *
 * To test, try reading from the device with cat, when there is no data, then killing the
 * cat process.
 *
 */


/*
 *  nonblock.c
 *
 *  This demonstrates leaving a client blocked during a read and
 *  replying to that client later.
 *
 *  To test this we can use 'echo' as the writer and 'cat' as the
 *  reader:
 *      nonblock &
 *      echo Hello >/dev/nonblock
 *      echo there >/dev/nonblock
 *      cat /dev/nonblock
 *
 *  Note that the name, /dev/nonblock, would be something different if
 *  you changed NONBLOCK_NAME defined in the nb.h header.
 *
 *  'cat' displays 'Hello' and 'there' and then does another read.
 *  Since we have no data, 'cat' just sits there.  From somewhere
 *  else, do:
 *      echo Bye >/dev/nonblock
 *  'cat' displays 'Bye'.
 * 
 *  Then try the sequence with nb_client rather than cat (device name not needed
 *  on command line), and compare the behavior of nb_client to cat.
*/

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/neutrino.h>

struct queue_device_attr;
#define IOFUNC_ATTR_T   struct queue_device_attr

#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include <sys/resmgr.h>
#include <secpol/secpol.h>

#include "nb.h"

int io_read (resmgr_context_t *ctp, io_read_t  *msg, RESMGR_OCB_T *ocb);
int io_write(resmgr_context_t *ctp, io_write_t *msg, RESMGR_OCB_T *ocb);
int io_unblock (resmgr_context_t *ctp, io_pulse_t *msg, RESMGR_OCB_T *ocb);
int	io_close_dup (resmgr_context_t *ctp, io_close_t *msg, RESMGR_OCB_T *ocb);

resmgr_connect_funcs_t  connect_funcs;
resmgr_io_funcs_t       io_funcs;
dispatch_t              *dpp;
resmgr_attr_t           rattr;
dispatch_context_t      *ctp;

typedef struct data_item_t  data_item_t;
struct data_item_t {
    data_item_t         *next;
    unsigned			datalen;
    char                *data;
};

typedef struct blocked_client_t blocked_client_t;
struct blocked_client_t {
    blocked_client_t    *next;
    rcvid_t             rcvid;
    int					coid;
    int					scoid;
    unsigned            nbytes;
};

int add_client_to_list (blocked_client_t **client_list, resmgr_context_t *ctp, int nbytes);
void remove_client_from_list (blocked_client_t **client_list);
rcvid_t remove_client_from_list_rcvid ( blocked_client_t **client_list, rcvid_t rcvid );
void unblock_all (blocked_client_t **client_list,  int coid, int scoid );

int add_data_item (data_item_t **data_list, char *data, int data_len);
char * get_first_data_item (data_item_t **data_list, int *datalen);

typedef struct queue_device_attr {
    iofunc_attr_t   	attr;
    data_item_t        *data_items;
    blocked_client_t   *blocked_clients;
} queue_device_attr_t;

queue_device_attr_t    ioattr;


int main (int argc, char **argv)
{
	int ret;

    dpp = dispatch_create_channel(-1, DISPATCH_FLAG_NOLOCK);
    if (dpp == NULL) {
    	fprintf (stderr, "couldn't dispatch_create: %s\n", strerror (errno));
    	exit(EXIT_FAILURE);
    }
    
    iofunc_func_init (_RESMGR_CONNECT_NFUNCS, &connect_funcs,
                      _RESMGR_IO_NFUNCS, &io_funcs);
    io_funcs.read = io_read;
    io_funcs.write = io_write;
    io_funcs.unblock = io_unblock;
    io_funcs.close_dup = io_close_dup;
    /* set io_funcs.lock to NULL to tell the framework we don't support advisory file locks, so we don't need to call iofunc_unblock_default() */
	io_funcs.lock = NULL;

    iofunc_attr_init (&ioattr.attr, S_IFNAM | 0666, NULL, NULL);
    ret = secpol_resmgr_attach (NULL, dpp, &rattr, NONBLOCK_NAME, _FTYPE_ANY, 0,
                                &connect_funcs, &io_funcs, &ioattr.attr, NULL);
    if( ret == -1 )
    {
    	perror( "secpol_resmgr_attach");
    	exit(EXIT_FAILURE);
    }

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
            exit(EXIT_FAILURE);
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
    int     nbytes;
    int     nonblock;
    char    *data;
    int     databytes;
    
    printf ("in io_read\n");

    if ((status = iofunc_read_verify(ctp, msg, ocb, &nonblock)) != EOK) {
        fprintf (stderr, "iofunc_read_verify failed: %s\n", strerror(status));
        return status;
    }
    
    if ( (msg->i.xtype & _IO_XTYPE_MASK) != _IO_XTYPE_NONE)
        return ENOSYS;

    if (msg->i.nbytes == 0) {
    	MsgReply(ctp->rcvid, 0, NULL, 0);
        return _RESMGR_NOREPLY;
    }
    
    data = get_first_data_item(&ocb->attr->data_items, &databytes);
    if (data == NULL) {
        /* we have no data for the client at this time */
        if (nonblock) {
            /* the client does not want us to leave it blocked */
            return EAGAIN;    /* tell client to try again later */
        }
        /* we'll memorize the client's info so we can reply later */
        if (add_client_to_list (&ocb->attr->blocked_clients, ctp, msg->i.nbytes) == -1)
            return errno;
        return _RESMGR_NOREPLY;
    }
    
    /*
     * after copying the data to the client with the MsgReply(), we can safely free the data
    */
    nbytes = min (databytes, msg->i.nbytes);
    MsgReply(ctp->rcvid, nbytes, data, nbytes);
    free (data);
    ocb->attr->attr.flags |= IOFUNC_ATTR_ATIME;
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
    int     nbytes;

    printf ("in io_write\n");

    if ((status = iofunc_write_verify(ctp, msg, ocb, NULL)) != EOK) {
        fprintf (stderr, "iofunc_write_verify failed: %s\n", strerror(status));
        return status;
    }
    
    if ( (msg->i.xtype & _IO_XTYPE_MASK) != _IO_XTYPE_NONE)
        return ENOSYS;

    if (msg->i.nbytes == 0) {
    	MsgReply(ctp->rcvid, 0, NULL, 0);
        return _RESMGR_NOREPLY;
    }
    
    data = malloc (msg->i.nbytes);
    if (data == NULL) {
        return errno;
    }
    
    nbytes = resmgr_msgget(ctp, data, msg->i.nbytes, sizeof(*msg));

    if(nbytes == -1) {
    	free(data);
    	return errno;
    }
    
    if (ocb->attr->blocked_clients != NULL) {
        /* a client is waiting, give it the data */
        nbytes = min (ocb->attr->blocked_clients->nbytes, msg->i.nbytes);
        MsgReply (ocb->attr->blocked_clients->rcvid, nbytes, data, nbytes);
        // a read completed, so mark atime for update
        ocb->attr->attr.flags |= IOFUNC_ATTR_ATIME;
        free (data);
        remove_client_from_list(&ocb->attr->blocked_clients);
    } else {
        /* no clients are waiting for data, store it away */
        if (add_data_item(&ocb->attr->data_items, data, msg->i.nbytes) == -1) {
        	free(data);
            return errno;
        }
    }
        
    MsgReply(ctp->rcvid, nbytes, NULL, 0);
    ocb->attr->attr.flags |= IOFUNC_ATTR_MTIME | IOFUNC_ATTR_CTIME;
    return _RESMGR_NOREPLY;
}

int
io_unblock (resmgr_context_t *ctp, io_pulse_t *msg, RESMGR_OCB_T *ocb)
{

    printf ("in io_unblock\n");

    if( remove_client_from_list_rcvid (&ocb->attr->blocked_clients, ctp->rcvid) )
    {
    	/* unblock the client we found */
    	MsgError(ctp->rcvid, -1);
        printf("removed a client from our list on unblock\n");
    } else
    {
    	/* this is an error of some sort -- we have an unblock pulse for a client we don't know about.
    	 * Leave client blocked, and log failure, to give some hope of tracking down where the failure is
    	 */
        printf("unblock for a client not on our list of blocked clients, rcvid: %lx\n", ctp->rcvid);
    }

    return _RESMGR_NOREPLY;
}

int	io_close_dup (resmgr_context_t *ctp, io_close_t *msg, RESMGR_OCB_T *ocb)
{
    printf ("in io_close_dup\n");
	// unblock any clients blocked on the FD being closed
	unblock_all( &ocb->attr->blocked_clients, ctp->info.coid, ctp->info.scoid );

	// do rest of the regular close handling
	return iofunc_close_dup_default(ctp, msg, ocb );
}



int add_client_to_list (blocked_client_t **client_list, resmgr_context_t *ctp, int nbytes)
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

void remove_client_from_list (blocked_client_t **client_list)
{
    blocked_client_t    *client;
    
    if (*client_list == NULL)
        return;
    client = *client_list;
    *client_list = client->next;
    free (client);
}


// remove a client based on rcvid, rather than top of list -- will be used in the unblock exercise
rcvid_t remove_client_from_list_rcvid ( blocked_client_t **client_list, rcvid_t rcvid )
{
    blocked_client_t    *client, *prev;
    prev = NULL;
    for (client = *client_list; client != NULL; client = client->next) {

        if (client->rcvid == rcvid) {
            if (prev != NULL)
                prev->next = client->next;
            else
            	*client_list = client->next;
            free (client);
            return rcvid;
            break;
        }
        prev = client;
    }
    return 0;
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
    		MsgError( client->rcvid, EBADF );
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

int add_data_item (data_item_t **data_list, char *data, int data_len)
{
    data_item_t *item, *prev;   /* data_item_t is defined above */
    
    item = calloc (1, sizeof(data_item_t)); /* will be zero filled */
    if (item == NULL)
        return -1;
    item->data = data;
    item->datalen = data_len;
    
    /* go to the end of the list */
    for (prev = *data_list; prev && prev->next != NULL; prev = prev->next)
        ;
    if (prev == NULL)
    	*data_list = item;
    else
        prev->next = item;
    return 0;
}

char * get_first_data_item (data_item_t **data_list, int *datalen)
{
    char        *data;
    data_item_t *item;
    
    if (*data_list == NULL)
        return NULL;
    item = *data_list;
    data = item->data;
    // valid datalen pointer mandatory
    *datalen = item->datalen;
    *data_list = item->next;
    free (item);
    return data;
}
