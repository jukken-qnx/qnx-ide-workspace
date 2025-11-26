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
 *  text_ctl.c
 *
 *  This module is the client side of the devctl part.  It gets
 *  input from the user via command line options, and constructs a
 *  devctl message which it then sends to the device (vga_text_mode.c).
 *
*/

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <fcntl.h>
#include <devctl.h>
#include <sys/neutrino.h>
#include <sys/resmgr.h>

#include "text_ctl.h"       // common structures for the device control

void options (int argc, char *argv[]);
void give_useage();

/*
 *  The options and globals
*/


char    *devname;               // the device name, eg:  /dev/screen

struct screen_ctl sctl;
int opts;
int optc;

int main (int argc, char **argv)
{
    int                 fd;
    int                 status;

    options (argc, argv);

    fd = open (devname, O_WRONLY);
    if (fd == -1) {
        fprintf (stderr, "can't open device %s for RDONLY, errno %d\n", devname, errno);
        exit (EXIT_FAILURE);
    }

    if (optc) {         
        printf("issuing clear\n");
        status = devctl (fd, DCMD_SCREEN_CLEAR,
                         NULL, 0, NULL); 
        if (status) {
            printf("status was %d\n", status );
            exit (EXIT_FAILURE);
        }
    }
    if (opts) {
    	printf("issuing set char %d, from %d to %d\n",
    	   sctl.attr, sctl.start, sctl.end );
    	status = devctl( fd, DCMD_SCREEN_SETATTR, 
    	   &sctl, sizeof(sctl), NULL );
    	if (status ) {
    	   printf("status was %d\n", status );
    	   exit(EXIT_FAILURE);
    	}
    }
    
    close (fd);
    
    return EXIT_SUCCESS;
}

/*
 *  options
 *
 *  This routine handles the command line options.
 *  For our vga_text_mode control program, we support
 *      -v          verbose operation
 *      -c   clear
 *      -S attr
 *      -s start
 *      -e end
 *      devname     specify the device (e.g.:  /dev/dagscreen)
 */

void
options (int argc, char **argv)
{
    int     opt;
    int     gave_command = 0;

    /*
     *  reset all control variables
    */

    optc = 0;
    opts = 0;
    sctl.attr = 0;
    sctl.start = -1;
    sctl.end = -1;
    devname = NULL; // the device name

    while ((opt = getopt (argc, argv, "vcS:s:e:")) != -1) {
        switch (opt) {
        case    'c':
            optc = 1;
            gave_command = 1;
            break;
        case    'S':
            opts=1;
            sctl.attr = atoi(optarg);
            gave_command = 1;
            break;
        case    's':
            sctl.start = atoi(optarg);
            break;
        case    'e':
            sctl.end = atoi(optarg);
            break;
        }
    }    
    /* treat the first argument (rather than option) as the device
     * to operate on.
     */
         
    if (optind == argc) {
        fprintf (stderr, "no device specified\n");
        give_useage();
        exit (EXIT_FAILURE);
    }

    if (gave_command == 0) {
        fprintf (stderr, "no command specified, requires -c and/or -S\n");
        give_useage();
        exit (EXIT_FAILURE);
    }

    if (opts == 1) {
    	if((sctl.start == -1) || (sctl.end == -1)) {
    		fprintf(stderr, "-S option requires -s start and -e end\n");
    		give_useage();
    		exit (EXIT_FAILURE);
    	}
    }

    devname = argv[optind];   
}

void give_useage() {
	printf("text_ctl [-v] [-c] [-S atrr -s start -e end] device_name\n");
	printf("-v               verbose operation\n");
	printf("-c               clear\n");
	printf("-S attr          attribute to set\n");
	printf("-s start_offset  offset from upper-left at which atributes start being changed\n");
	printf("-e end_offset    offset from upper-left to stop change\n");
	printf("device_name      specify the device (ie: /dev/screen\n");
}


