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
 *  timectrl.c
 *
 *  This module is the client side of the devctl example.  It gets
 *  input from the user via command line options, and constructs a
 *  devctl message which it then sends to the device (time2.c).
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
#include <string.h>

#include "timedctl.h"       // common structures for the device control


void options (int argc, char *argv[]);
void give_usage();

/*
 *  The options and globals
*/

int     optt;                   // if set, set a new timezone offset
int     new_toffset;            // new time_offset to set
char    *optf;                  // if set, contains new format
int     optT;                   // if set, get timezone
int     optF;                   // if set, get format
char    *devname;               // the device name, eg:  /dev/time/hour

int main (int argc, char **argv)
{
    int                 fd;
    int                 status;
    int                 time_offset;
    char                format [MAX_FORMAT_SIZE];
    char                readbuf [BUFSIZ];
    int ret;

    options (argc, argv);
    if (devname == NULL) {
        fprintf (stderr, "ERROR: must specify a device name to talk to!\n");
        exit (EXIT_FAILURE);
    }

    fd = open (devname, O_RDWR);
    if (fd == -1) {
        fprintf (stderr, "can't open device %s for RDONLY, errno %d\n", devname, errno);
        exit (EXIT_FAILURE);
    }

    if (optT) {                 // get time offset
        /* TODO: issue your new query devctl here */
        status = devctl (fd, DCMD_DEVTIME_GET_TOFFSET,
                         &time_offset, sizeof (time_offset), NULL);
        if (status) {
            fprintf (stderr, "devctl GET_TOFFSET returned status %d\n", status);
            exit (EXIT_FAILURE);
        }
        printf ("GET_TOFFSET returns %d\n", time_offset);
    }
    if (optF) {                 // get format
        status = devctl (fd, DCMD_DEVTIME_GETFMT,  format, sizeof format, NULL);
        if (status) {
            fprintf (stderr, "devctl GETFMT returned status %d\n", status);
            exit (EXIT_FAILURE);
        }
        printf ("GETFMT returns \"%s\"\n", format);
    }
    if (optt) {           // set time offset
        /* TODO: issue your new set time offset here -- new_toffset is the
         * value to send to the resource manager */
         printf("sending %d\n", new_toffset );
        status = devctl (fd, DCMD_DEVTIME_SET_TOFFSET,
                         &new_toffset, sizeof (new_toffset), NULL);
        if (status) {
            fprintf (stderr, "devctl SET_TOFFSET returned status %d\n", status);
            exit (EXIT_FAILURE);
        }
    }
    if (optf != NULL) {         // set format
        status = devctl (fd, DCMD_DEVTIME_SETFMT,
                         optf, (strlen(optf)+1), NULL);
        if (status) {
            fprintf (stderr, "devctl SETFMT returned status %d\n", status);
            exit (EXIT_FAILURE);
        }
    }

    // close and re-open device to pickup new offset and/or format string
    close(fd);
    fd = open (devname, O_RDWR);
    if (fd == -1) {
        fprintf (stderr, "can't open device %s for RDONLY, errno %d\n", devname, errno);
        exit (EXIT_FAILURE);
    }

    ret = read (fd, readbuf, sizeof(readbuf));
    if( ret > 0 )
    	printf ("a read of the device returns %s\n", readbuf);
    else if ( ret < 0 )
    	perror( "read");
    else
    	printf("Unexpected EOF on read\n");

    close (fd);
    
    return EXIT_SUCCESS;
}

/*
 *  options
 *
 *  This routine handles the command line options.
 *  For our /dev/time control program, we support
 *      devname     specify the device (ie:  /dev/time/now)
 *      -t tz       set time offset
 *      -f "fmt"    set format
 *      -T          get time offset
 *      -F          get format
*/

void
options (int argc, char **argv)
{
    int     opt;
    int     noOptions;

    /*
     *  reset all control variables
    */

    optt = 0;       // set timezone
    new_toffset = 0;      // new tz
    optf = NULL;    // set format
    optT = 0;       // get timezone
    optF = 0;       // get format
    devname = NULL; // the device name
    noOptions = 1;  // didn't get any valid options

    while ((opt = getopt (argc, argv, "TFt:f:")) != -1) {
        switch (opt) {
        case    't':
            optt = 1;
            new_toffset = atoi (optarg);
            noOptions = 0;
            break;
        case    'f':
            optf = optarg;
            noOptions = 0;
            break;
        case    'T':
            optT = 1;
            noOptions = 0;
            break;
        case    'F':
            optF = 1;
            noOptions = 0;
            break;
        }
    }    
    /* treat the first argument (rather than option) as the device
     * to operate on.
     */
         
    if (optind == argc) {
        fprintf (stderr, "ERROR  no device specified\n");
        give_usage();
        exit (EXIT_FAILURE);
    }
    if (noOptions) {
        fprintf (stderr, "ERROR  no command specified\n");
        give_usage();
        exit (EXIT_FAILURE);
    }
    
    devname = argv[optind];   
}

void give_usage() {
        printf ("Usage: timectrl option* devname\n");
        printf ("   devname     specify the device (e.g.:  /dev/time/now)\n");
        printf ("   -t tz       set timezone offset\n");
        printf ("   -f \"fmt\"    set format\n");
        printf ("   -T          get timezone offset\n");
        printf ("   -F          get format\n");
}

