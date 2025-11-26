/*
 * Copyright (c) 2025, BlackBerry Limited. All rights reserved.
 *
 * BlackBerry Limited and its licensors retain all intellectual property and
 * proprietary rights in and to this software and related documentation. Any
 * use, reproduction, disclosure or distribution of this software and related
 * documentation without an express license agreement from BlackBerry Limited
 * is strictly prohibited.
 */

/* nb_client.c
 * A client to demonstrate the handling of O_NONBLOCK opens on a resource
 * manager.  The client will attempt to read data, and if it fails with
 * EAGAIN (aka EWOULDBLOCK) it will wait a bit, then try again.  Any other
 * failure will be treated as a true failure.
 */

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/types.h>
#include <fcntl.h>
#include <errno.h>

#include "nb.h"

#define READ_SIZE 4096

int main( int argc, char **argv )
{
    char buf[READ_SIZE];
    int ret;
    int fd;

    /* open with non-blocking flag to test that resource manager will not
     * keep us blocked if we read and there is no data available.
     */
    fd = open( NONBLOCK_NAME, O_RDONLY|O_NONBLOCK );
    if( fd == -1 )
    {
        perror("failed to open: " NONBLOCK_NAME " " );
        exit(EXIT_FAILURE );
    }
    do
    {
        ret = read( fd, buf, READ_SIZE );
        if( ret == -1 )
        {
            if( errno == EAGAIN   )
            {
                printf("no data on read, didn't block.  Wait & try again.\n");
                /* delay here, so that we don't burn all the CPU on errors;
                 * normally we'd go off and do some other work, or block waiting
                 * for notification of available data using select(), or some other
                 * blocking point and ionotify() to request that notification
                 */
                sleep(2);

            } else
            {
                perror("read");
                exit( EXIT_FAILURE );
            }
        }
        else
        {
        	write( STDOUT_FILENO, buf, ret );
        }
    }
    while (ret != 0 );

    return 0;
}
