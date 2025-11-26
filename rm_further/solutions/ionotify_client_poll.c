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
 *  ionotify_client_poll.c
 *
 *  This sample works with ionotify.c to demonstrate how to handle
 *  poll().  This is the client that uses poll() to wait until
 *  data is available.  ionotify.c is the resource manager that is 
 *  gathering data.  When it gets some, it notifies us and our poll()
 *  returns.
 *
 *  Note that the name, /dev/ionotify, would be something different if
 *  you changed IONOTIFY_NAME in ionotify.h.
 *
 */

#include <errno.h>
#include <fcntl.h>
#include <secpol/secpol.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/time.h>

#include <string.h>
#include <sys/poll.h>
#include "ionotify.h"           /* contains device name */

int main (int argc, char **argv)
{
    char    buf[256];
    struct pollfd pfd;
    int     ionotify_fd;    /* file descriptor for talking to ionotify.c */
    int nfd, nb;
    
    printf ("ionotify_client_poll: starting...\n");

    if ((ionotify_fd = open (IONOTIFY_NAME, O_RDONLY)) == -1) {
        fprintf (stderr, "open('%s') failed: %s\n", IONOTIFY_NAME, strerror (errno));
        exit (EXIT_FAILURE);
    }

    pfd.fd = ionotify_fd;
    pfd.events = POLLRDNORM;
    
    secpol_transition_type(NULL, NULL, 0);
    while (1) {
    
        /*
         * poll() will ask ionotify.c to notify us when data is available.
         * It will then block, waiting to be notified.  When data is 
         * available, ionotify.c will notify us and poll() will unblock
         * and return which file descriptor has data.
        */
        
        if ((nfd = poll(&pfd, 1, -1)) == -1)
        {
            perror("poll failed");
            exit(EXIT_FAILURE);
        }
        if ((nfd > 0) && (pfd.revents & POLLRDNORM) )
        {
            if ((nb = read(ionotify_fd, buf, sizeof(buf) - 1)) == -1)
            {
                perror("read failed");
                exit(EXIT_FAILURE);
            }

            buf[nb] = '\0';
            printf("read\n%s\n", buf);
        }
    }
}
