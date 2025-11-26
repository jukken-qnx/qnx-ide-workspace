/*
 * Copyright (c) 2025, BlackBerry Limited. All rights reserved.
 *
 * BlackBerry Limited and its licensors retain all intellectual property and
 * proprietary rights in and to this software and related documentation. Any
 * use, reproduction, disclosure or distribution of this software and related
 * documentation without an express license agreement from BlackBerry Limited
 * is strictly prohibited.
 */


/* This is a completely "demo" devc-driver, written to illustrate the use of
 * the io-char library, rather than to do any work.  By stripping out
 * all hardware work, or reducing it to the bare minimum, it should more 
 * clearly illustrate the use of the io-char framework.
 * 
 * It will be driven off a timer "txing"/"rxing" one byte per firing of the
 * 1ms timer.  Outgoing data will be sent nowhere, but it will be "drained"
 * from the output queue according to the io-char library, as expected.
 * Similarly, input data will be "made-up" from nowhere.
 * 
 * With the default ticksize of 1ms, this will give a "nominal" baud rate
 * of 8 kbaud.
 */

#include <stdio.h>
#include <errno.h>
#include <signal.h>
#include <malloc.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/neutrino.h>
#include <sys/dispatch.h>
#include <termios.h>
#include <devctl.h>
#include <sys/dcmd_chr.h>
#include <sys/iomsg.h>
#include <atomic.h>
#include <sys/io-char.h>
#include <sys/iofunc.h>
#include <sched.h>

#define DEFAULT_DRIVER_PRIO 24
int priority = DEFAULT_DRIVER_PRIO;

int verbose;

TTYDEV demodev;
TTYCTRL ttyctrl; // MUST be this name cause the dev_lock()/dev_unlock() macros have
                 // this name hard-coded into them.  Gah.

TTYINIT demoinit;

int pulse_handler (message_context_t *ctp, int code, unsigned flags, void *handle);

/* Since many serial drivers create multiple devices, a common initializer
 * structure is created and filled with the defaults for this driver, then
 * potentially modified by common or "standard" devc-* options in the 
 * options() parsing code.  This structure will be passed to ttc when each
 * device structure is initialized and used to set the parameters for it.
 * 
 * init_ttyinit() fills the TTYINIT structure in with our values.
 */
 
void init_ttyinit( TTYINIT *ttyinit )
{
	TTYINIT demo_defaults = {
		0,				// port
		0,				// port_shift
		0,				// intr
		8000,			// baud
		2048,			// isize, size of input buffer
		2048,			// osize, size of output buffer
		256,			// csize, size of canonical input line buffer for edit mode
		0,				// c_cflag
		0,				// c_iflag
		0,				// c_lflag
		0,				// c_oflag
		0,				// fifo
		1000,			// clk  (is this meaningful for non-serial?)
		1,				// div  (is this meaningful for non-serial?)
		"/dev/demo",	// name
	};

	*ttyinit = demo_defaults;
	// Initialize the device init to raw mode
	ttc(TTC_INIT_RAW, ttyinit, 0);
}

void options( int argc, char **argv, TTYINIT *ttyinit )
{
	int opt;
	int prio;
	
	/* IO_CHAR_SERIAL_OPTIONS specifies the standard oi-char options, and
	 * ttc( TTC_SET_OPTION, ...) handles those options, updating the ttyinit
	 * structure to reflect any changes
	 */
	while((opt = getopt(argc, argv, IO_CHAR_SERIAL_OPTIONS "Vp:")) != -1) {
		switch(ttc(TTC_SET_OPTION, &ttyinit, opt)) {
			case 'V':
				verbose++;
				break;
			case 'p':
				prio = atoi( optarg );
				if (prio < 1 || prio > 253)
				{
					printf("invalid prio %d requested, out of range\n", prio );
				} else
				{
					priority = prio;
				}
				break;		  
		}
	}
}

void init_ttydev( TTYDEV *dev, const TTYINIT *ttyinit )
{
	int ret;
	unsigned unit;
	
	// Get buffers. 
	dev->ibuf.head = dev->ibuf.tail = dev->ibuf.buff = malloc(dev->ibuf.size = ttyinit->isize);
	if( ! dev->ibuf.buff )
	{
		perror( "malloc");
		exit( EXIT_FAILURE );
	}
	dev->obuf.head = dev->obuf.tail = dev->obuf.buff = malloc(dev->obuf.size = ttyinit->osize);
	if( ! dev->obuf.buff )
	{
		perror( "malloc");
		exit( EXIT_FAILURE );
	}
	dev->cbuf.head = dev->cbuf.tail = dev->cbuf.buff = malloc(dev->cbuf.size = ttyinit->csize);
	if( ! dev->cbuf.buff )
	{
		perror( "malloc");
		exit( EXIT_FAILURE );
	}
	dev->highwater = dev->ibuf.size - (dev->ibuf.size < 128 ? dev->ibuf.size/4 : 32);

	strcpy(dev->name, ttyinit->name);

	dev->baud = ttyinit->baud;
	dev->fifo = ttyinit->fifo;
	
	dev->flags = EDIT_INSERT | LOSES_TX_INTR;
	dev->c_cflag = ttyinit->c_cflag;
	dev->c_iflag = ttyinit->c_iflag;
	dev->c_lflag = ttyinit->c_lflag;
	dev->c_oflag = ttyinit->c_oflag;

	// Initialize termios cc codes to an ANSI terminal.
	ret = ttc(TTC_INIT_CC, dev, 0);
	if( ret == -1 )
	{
		perror( "ttc:TTC_INIT_CC");
	}

	// Initialize the device's name.
	// Assume that the basename is set in device name.  This will attach
	// to the path assigned by the name and unit combined
	
	unit = SET_NAME_NUMBER(1) | NUMBER_DEV_FROM_USER;
	ret = ttc(TTC_INIT_TTYNAME, dev, unit);
	if( ret == -1 )
	{
		perror( "ttc:TTC_INIT_TTYNAME");
	}

}

void init_io( const TTYCTRL *ctrl, TTYDEV *dev )
{
	
    int             self_coid;
    struct sigevent ev;
    struct itimerspec       itime;
    timer_t                 timer_id;
	int timer_pulse_code;
	int ret;
	
	// register a handler for pulses
	timer_pulse_code = pulse_attach (ctrl->dpp, MSG_FLAG_ALLOC_PULSE, 0, pulse_handler, dev);
    
    // create a connection to the channel that our resource manager is
    // receiving on
    self_coid = message_connect (ctrl->dpp, MSG_FLAG_SIDE_CHANNEL);
     
    // this macro fills in the event structure
    SIGEV_PULSE_INIT(&ev, self_coid, priority, timer_pulse_code, 0);

	/* create and arm a 1 ms timer to deliver the pulse */    
    ret = timer_create(CLOCK_REALTIME, &ev, &timer_id);
    if( ret == -1 )
    {
    	perror( "timer_create");
    	exit( EXIT_FAILURE );
    }
    itime.it_value.tv_sec = 1; /* one second startup delay */
    itime.it_value.tv_nsec = 0;
    itime.it_interval.tv_sec = 0;
    itime.it_interval.tv_nsec = 1000*1000; // 1 ms
    ret = timer_settime(timer_id, 0, &itime, NULL);
    if( ret == -1 )
	{
		perror( "timer_settime");
		exit( EXIT_FAILURE );
	}
}

int main( int argc, char ** argv )
{
	int ret;
   
   /* fill default value in the initializer structure */
   init_ttyinit( &demoinit );
   
   /* standard serial port options may update the device initializer structure
    * so we need to init to the expected (raw) state, before parsing the 
    * command line options.  We also parse for a priority option, so do
    * this before the TTC_INIT_PROC.
    */
   options( argc, argv, &demoinit );
  
   /* among other things, TTC_INIT_PROC does a dispatch_create(), so the dpp 
    * in the ttyctrl structure is valid after this call.  This is useful
    * for a pulse_attach() to run code driven by an interrupt or timer.
    */
   ttyctrl.max_devs = 1;
   ret = ttc(TTC_INIT_PROC, &ttyctrl, priority);
   if( ret == -1 )
   {
		perror( "ttc:TTC_INIT_PROC");
   }
				
    
   /* setup the device description structure based on the initializer structure
    * and allocate needed buffers and do other per-device initialization
    */
   init_ttydev( &demodev, &demoinit );

   /* setup our "hardware" here */
   init_io( &ttyctrl, &demodev );

   /* if the rest of our setup has succeeded, register our pathname... */
   ret = ttc(TTC_INIT_ATTACH, &demodev, 0);
   if( ret == -1 )
   {
		perror( "ttc:TTC_INIT_ATTACH");
   }
   /* and start the driver main loop. */
   ttc(TTC_INIT_START, &ttyctrl, 0);
	
   return 0;
}

void tx_byte( TTYDEV *dev )
{
	char c;

	if((dev->flags & (OHW_PAGED|OSW_PAGED)) && !(dev->xflags & OSW_PAGED_OVERRIDE))
		return;

	dev_lock(dev);

	// get the next byte to transmit
	c = tto_getchar( dev );

	/* You may see old code that does this manually similar to the below.  Such
	 * code should be replace with tto_getchar().
	 */
#if 0
    // manual way to get the next character to transmit
	TTYBUF 			*bup = &dev->obuf;

	// Get the next character to print from the output buffer
	c = *bup->tail;
	if(c == '\n'  &&  ((dev->c_oflag & (OPOST | ONLCR)) == (OPOST | ONLCR)) &&
			((dev->flags & NL_INSERT) == 0)) {
		// this "manufactures" a carriage return if needed.  Note cnt not decremented
		c = '\r';
		// then sets a flag so next time the \n comes through it is treated normally
		atomic_set(&dev->flags, NL_INSERT);
	} else {
		atomic_clr(&dev->flags, NL_INSERT);
		if(++bup->tail >= &bup->buff[bup->size])
			bup->tail = &bup->buff[0];
		--bup->cnt;
	}

#endif

	dev_unlock(dev);
	// Print the character

	/* here you would do something with c, the character */

	// hw_out_somehow(c)
	if(verbose) {
		write(1, &c, 1);
	}

	/* Clear the OSW_PAGED_OVERRIDE flag as we only want
	 * one character to be transmitted in this case.
	 */
	if (dev->xflags & OSW_PAGED_OVERRIDE) {
		atomic_clr(&dev->xflags, OSW_PAGED_OVERRIDE);
	}

	return;
}

/* place holder for getting a byte of data from the hardware */
unsigned generate_byte(void)
{
	static int count;
	
	count = (count+1) % 26;
	return ('a'+count);
}

int process_tx( TTYDEV *dev )
{
	TTYBUF	*bup = &dev->obuf;
	
		
	if (bup->cnt > 0)
	{
		tx_byte( dev );	
	}

	/* check if any clients need to be notified, and return appropriate bits if they do */
	return tto_checkclients( dev );

	/* You may see old code that does this manually similar to the below.  Such
	 * code should be replace with tto_checkclients().
	 */
#if 0
	/* manual way of checking for client notifications. */
	int status = 0;

	// Check for notify conditions
	if(dev->notify[1].cnt < bup->size - bup->cnt) {
		dev->notify[1].cnt = (~0u) >> 1;	// Disarm
		atomic_set(&dev->flags, EVENT_NOTIFY_OUTPUT);
		status = 1;
	}

	// Is anyone waiting for the output buffer to drain?
	if(dev->waiting_drain && bup->cnt == 0) {
		atomic_set(&dev->flags, EVENT_DRAIN);
		status = 1;
	}


	// If anyone is waiting to write, kick them when buffer drains to 1/4 full.
	if(dev->waiting_write && bup->cnt < bup->size/4) {
		atomic_set(&dev->flags, EVENT_WRITE);
		status = 1;
	}
	return status;	
#endif
}

int pulse_handler (message_context_t *ctp, int code, unsigned flags, void *handle)
{
	TTYDEV *dev = handle;
	int status = 0;
	
	/* tx handling */
	status = process_tx( dev );
	
	/* rx handling */
	if(! (dev->flags & (IHW_PAGED|ISW_PAGED)))
	{
		/* if not input flow controlled, generate data */
		status |= tti( dev, generate_byte() );
		/* of course if really flow controlled, wouldn't be getting data */
	}

	if( status ) {
	  // wakeup io-char to process something, if needed
	  iochar_send_event( dev );
	}
	
	return 0;   
}


/* called by io-char when a client call needs processing, usually write() or
 * devctl()
 */
int tto(TTYDEV *dev, int action, int arg1) {
	int 			status = 0;
	
	switch(action) {
	case TTO_STTY:
		// implement any stty changes
		// all the new state has already been updated in the dev structure, 
		// we would just have to implement the new state
		if (verbose > 1)
		{
			printf("got a stty request, baud rate is now: %d\n", dev->baud );
		}
		break;
	case TTO_CTRL:
        // implement line control, if appropriate 
        if (verbose > 1)
        {
        	printf("we got a line control request, could change DTR/RTS/etc\n");
        }
		break;
	case TTO_LINESTATUS:
	    // implement line status info, if appropriate
	    if (verbose > 1)
	    {
	    	printf("we got a line status request, should check & return the line status\n");
	    }
		break;
	case TTO_DATA:
	    // this is the new data to tx, from the IO_WRITE handler
	    status = process_tx( dev );
		break;
	default:
		break;
	}

	return(status); 
}
