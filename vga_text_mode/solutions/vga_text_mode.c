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
 *  vga_text_mode.c
 *
 *  This writes to VGA color text mode video memory which is at 0xb8000
 *  in physical memory.  Note that for VGA color text mode video memory,
 *  each character is followed by an attribute byte.
 *
 *  This is written as a resource manager that registers the name
 *  /dev/vga_text.  It expects other processes to write data to it.
 *  To test it, you must be in text mode (i.e. not running screen).
 *  First, clear the screen.  You can do this by pressing <Ctrl>-<L>.
 *  Then do the following:
 *
 *  vga_text_mode &
 *  echo -n Hello >/dev/vga_text
 *  writefile testfile >/dev/vga_text
 *  writefile vga_text_mode.c >/dev/vga_text
*/

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/neutrino.h>

struct screen_attr;
#define IOFUNC_ATTR_T   struct screen_attr
#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include <sys/resmgr.h>
#include <secpol/secpol.h>

#include "text_ctl.h"

void init_hw(struct screen_attr *screen_attr);
int io_write (resmgr_context_t *ctp, io_write_t  *msg, RESMGR_OCB_T *ocb);
int io_read (resmgr_context_t *ctp, io_read_t  *msg, RESMGR_OCB_T *ocb);
int io_devctl (resmgr_context_t *ctp, io_devctl_t *msg, RESMGR_OCB_T *tocb);
void display_characters (unsigned char *screen, unsigned char *chars, unsigned nbytes, unsigned offset);
void options (int argc, char **argv);

resmgr_connect_funcs_t  connect_funcs;
resmgr_io_funcs_t       io_funcs;
dispatch_t              *dpp;
dispatch_context_t      *ctp;

struct screen_attr   // screen attributes
{
	iofunc_attr_t   ioattr;
	unsigned char   *screen;                    // we'll put the mapped address
												// of the video memory in here
	unsigned char   screen_width;               // width of the screen
	unsigned char   screen_height;              // height of the screen
	unsigned int    screen_nbytes;              // bytes of screen data: screen_width * screen_height * 2
	unsigned char	*screen_buf;				// buffer for reading from screen
} screen_attr;

int             optv;                       // -v for verbose operation

int main (int argc, char **argv)
{
	resmgr_attr_t rattr = {0};
    options (argc, argv);

    iofunc_attr_init (&screen_attr.ioattr, S_IFCHR | 0660, NULL, NULL);
    init_hw (&screen_attr); // initialize hardware
    rattr.msg_max_size = screen_attr.screen_nbytes + sizeof(io_write_t); // make sure largest write() will fit in receive buffer

    dpp = dispatch_create_channel(-1, DISPATCH_FLAG_NOLOCK);
    if (dpp == NULL) {
    	fprintf (stderr, "couldn't dispatch_create: %s\n", strerror (errno));
    	exit (EXIT_FAILURE);
    }

    iofunc_func_init (_RESMGR_CONNECT_NFUNCS, &connect_funcs,
                      _RESMGR_IO_NFUNCS, &io_funcs);
    io_funcs.write = io_write;
    io_funcs.read = io_read;
    io_funcs.devctl = io_devctl;

     if (secpol_resmgr_attach (NULL, dpp, &rattr, "/dev/vga_text", _FTYPE_ANY, 0,
                               &connect_funcs, &io_funcs, &screen_attr.ioattr, NULL) == -1 )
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

    (void)secpol_transition_type(NULL, NULL, 0);
    while (1) {
        if (dispatch_block (ctp) == NULL) {
            fprintf (stderr, "dispatch_block failed: %s\n", strerror (errno));
            exit (EXIT_FAILURE);
        }
        dispatch_handler (ctp);
    }
}

/*
 *  init_hw
 *
*/

void
init_hw(struct screen_attr *screen_attr)
{
    void    *bios;
    
    /* map in the bios memory so we can get the screen size */
    
    bios = mmap (0, 1024*3, PROT_READ, MAP_PHYS|MAP_SHARED, NOFD, 1024);
    if (bios == MAP_FAILED) {
        fprintf (stderr, "mapping in bios memory failed: %s\n", strerror(errno));
        exit (EXIT_FAILURE);
    }
    
    screen_attr->screen_width = *((unsigned short *)(bios + 0x4a));
	screen_attr->screen_height = *((unsigned char *)(bios + 0x84)) + 1;
    screen_attr->screen_nbytes = screen_attr->screen_width * screen_attr->screen_height * 2; // hardware bytes
    screen_attr->ioattr.nbytes = screen_attr->screen_width * screen_attr->screen_height;     // characters available to read

    munmap (bios, 1024*3); /* we don't need it anymore */

    // buffer for caching screen data on read
    screen_attr->screen_buf = malloc( screen_attr->ioattr.nbytes );
    if( screen_attr->screen_buf == NULL )
    {
    	printf("failed to malloc %ld bytes for screen buffer\n", screen_attr->ioattr.nbytes );
    	exit( EXIT_FAILURE );
    }
    /*
     * Map in the video memory so we can write to it,
     * the size is screen_attr->screen_nbytes, the physical address
     * is 0xb8000, store the virtual address in the attribute structure element screen
     */
    screen_attr->screen = mmap(NULL, screen_attr->screen_nbytes,
              PROT_READ|PROT_WRITE|PROT_NOCACHE, MAP_PHYS|MAP_SHARED, NOFD, 0xb8000);
    if( screen_attr->screen == MAP_FAILED )
    {
    	perror( "mmap" );
    	exit( EXIT_FAILURE );
    }
}

/*
 *  io_write
 *
*/

int
io_write (resmgr_context_t *ctp, io_write_t *msg, RESMGR_OCB_T *ocb)
{

    int				status;
    unsigned		nbytes;
    unsigned char	*buf;
    struct screen_attr *screen_attr = ocb->attr;  // for convenience
    
    printf ("in io_write\n");

    if ((status = iofunc_write_verify(ctp, msg, ocb, NULL)) != EOK) {
        fprintf (stderr, "iofunc_write_verify failed: %s\n", strerror(status));
        return status;
    }
    
    if ((msg->i.xtype & _IO_XTYPE_MASK) != _IO_XTYPE_NONE) {
        return ENOSYS;
    }

    if (msg->i.nbytes == 0) {
        (void)MsgReply(ctp->rcvid, 0, NULL, 0);
        return _RESMGR_NOREPLY;
    }

    /* it was a non-zero length write, so update time stamps */
    ocb->attr->ioattr.flags |= IOFUNC_ATTR_MTIME | IOFUNC_ATTR_CTIME;

    /*
     * Display all the data written by the client that will fit on the screen.
     * Don't forget to only display to every 2nd byte.
     * 
     * Simplifying assumption: treat each write() independently, starting from the start
     * of the physical screen.  (Optional extra work: track multiple writes on same fd 
     * and return an error (ENOSPC) when you run out of space.)
     *
     * Don't forget to reply to the client, too.
     *
     */
#if 1 /* treating each write independently */

    buf = _IO_INPUT_PAYLOAD(msg);  // get pointer to received data
    nbytes = min( msg->i.nbytes, ctp->size - sizeof(*msg));  // how much data is in our receive buffer
    nbytes = min(screen_attr->ioattr.nbytes, nbytes );       // and limit by number of output bytes

    display_characters (screen_attr->screen, buf, nbytes, 0);

#else /* maintaining a "seek" location in the output device */
    unsigned screen_remaining;

    if (ocb->offset >= screen_attr->ioattr.nbytes) {
    	/* This is attempting to write past the end of our hardware memory -- that is an error.
    	 * Choosing an errno is sometimes tricky, often there isn't one that is quite right.
    	 * The documentation for write() includes a list of likely errnos, and includes
    	 * ENXIO
    	 *   A request was made of a nonexistent device, or the request was outside the capabilities of the device.
    	 * Which sounds like a reasonable choice for trying to write outside the hardware range.
    	 */
    	return ENXIO;
    }

    buf = _IO_INPUT_PAYLOAD(msg);  // get pointer to received data

    screen_remaining = screen_attr->ioattr.nbytes - ocb->offset;
    nbytes = min( msg->i.nbytes, ctp->size - sizeof(*msg));  // how much data is in our receive buffer
    nbytes = min(screen_remaining, nbytes );                 // don't exceed space left on screen

    display_characters (screen_attr->screen, buf, nbytes, ocb->offset * 2);

    ocb->offset += nbytes;
#endif
    
    (void)MsgReply(ctp->rcvid, nbytes, NULL, 0);
    return _RESMGR_NOREPLY;
}

/*
 *  display_characters, helper function for io_write
 *  Display a buffer of characters in every 2nd byte on the screen
 *
*/

void
display_characters (unsigned char *screen, unsigned char *chars, unsigned nbytes, unsigned offset)
{
    for( unsigned i = 0; i < nbytes; i++ )
    {
    	*(screen + offset + i*2 ) = *(chars+i);//    	screen[offset + i*2] = chars[i];
    }
}

/*
 *  io_read
 *
*/

int io_read (resmgr_context_t *ctp, io_read_t  *msg, RESMGR_OCB_T *ocb)
{
	unsigned nb;
	int status;
	struct screen_attr *screen_attr = ocb->attr;  // for convenience
		
    printf ("in io_read, offset is %ld, nbytes %d\n",
            ocb -> offset, msg -> i.nbytes);

    if ((status = iofunc_read_verify(ctp, msg, ocb, NULL)) != EOK) {
        return status;
    }

    // No special xtypes
    if ((msg->i.xtype & _IO_XTYPE_MASK) != _IO_XTYPE_NONE) {
        return ENOSYS;
    }

    if (msg->i.nbytes == 0 || ocb->offset >= screen_attr->ioattr.nbytes) {
    	// 0-length read, or EOF
 	   (void)MsgReply( ctp->rcvid, 0, NULL, 0 );
 	   return _RESMGR_NOREPLY;
    }
	
	nb = min( screen_attr->ioattr.nbytes - ocb->offset, msg->i.nbytes );

	for (unsigned i = 0; i < nb; i++ )
	{
		screen_attr->screen_buf[i] = *(screen_attr->screen + 2*(ocb->offset + i ));
	}
	ocb->offset += nb;
	ocb->attr->ioattr.flags |= IOFUNC_ATTR_ATIME;
	
	status = MsgReply( ctp->rcvid, nb, screen_attr->screen_buf, nb );
	// EFAULT is a client buffer issue, so not a server problem.  Any other
	// failure is unrecoverable in our code.
	if (status == -1) {
		perror("MsgReply");
		if (errno != EFAULT) {
			exit(EXIT_FAILURE);
		}
	}

	return _RESMGR_NOREPLY;
}

/*
 *  io_devctl
 *
*/

int
io_devctl (resmgr_context_t *ctp, io_devctl_t *msg, RESMGR_OCB_T *ocb)
{
    struct screen_ctl    *dptr;
    int      status;
    unsigned i;
    struct screen_attr *screen_attr = ocb->attr;  // for convenience
    
    printf ("in io_devctl\n");

    status = iofunc_devctl_default (ctp, msg, ocb);
    /* _RESMGR_DEFAULT says this was an unknown (to the default handler)
     * devctl, so it is one we need to handle.  If anything but this is
     * returned, the default handler took care of it, so return the status.
     */
    if (status  != _RESMGR_DEFAULT) {
    	return status;
    }

    switch (msg -> i.dcmd) {
    case    DCMD_SCREEN_CLEAR:
    	/* this changes the screen, so verify the device was opened for write */
    	if (!(ocb->ioflag & _IO_FLAG_WR)) {
    		return EPERM;
    	}

    	for( i = 0; i < screen_attr->ioattr.nbytes; i++ )
    	{
    		*(screen_attr->screen+2*i) = 0;
    		*(screen_attr->screen+2*i+1) = 07;  // "default" attribute: grey foreground on black background
    	}	
    	break;
    case 	DCMD_SCREEN_SETATTR:
    	/* this changes the screen, so verify device opened for write.  Also verify the full data has been sent & received */
    	if (!(ocb->ioflag & _IO_FLAG_WR)) {
    		return EPERM;
    	}

    	/* make sure we have the needed data in our receive buffer */
    	if (ctp->size < sizeof(*msg) + sizeof(*dptr)) {
    		return EBADMSG;
    	}

        dptr = _IO_INPUT_PAYLOAD(msg);  //    dptr = (void *)(msg+1);
        if ( dptr->start < 0 || dptr->end >= screen_attr->ioattr.nbytes || dptr->start > dptr->end )
        {
        	return EINVAL;
        }
        for( i = dptr->start; i <= dptr->end; i++ )
        {
        	*(screen_attr->screen + 2*i + 1) = dptr->attr;
        }
    	break;
    default:
    	if (optv) {
    		printf("Unrecognized devctl received\n");
    	}
        return ENOTTY;
    }

    memset(&msg->o, 0, sizeof(msg->o));
	status = MsgReply(ctp->rcvid, EOK, msg, sizeof(msg->o));
	// EFAULT is a client buffer issue, so not a server problem.  Any other
	// failure is unrecoverable in our code.
	if (status == -1) {
		perror("MsgReply");
		if (errno != EFAULT) {
			exit(EXIT_FAILURE);
		}
	}

	return _RESMGR_NOREPLY;
}

/*
 *  options
 *
 *  This routine handles the command line options.
 *  We support:
 *      -v      verbose operation
*/

void
options (int argc, char **argv)
{
    int     opt;

    optv = 0;

    while ((opt = getopt (argc, argv, "v")) != -1) {
	    switch (opt) {
   		case 'v':
        	optv++;
        	break;
    	}
	}
}
