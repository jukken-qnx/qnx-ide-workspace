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
 * Will open fd & block on read.
 * A 2nd thread will close() the fd (and then ConnectDetach it just to make sure).
 * read() will not be unblocked on the original unblock.c, but will with the fixed unblock_close_server.c
 */

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/types.h>
#include <fcntl.h>
#include <errno.h>
#include <pthread.h>
#include <sys/neutrino.h>

#include "nb.h"


int fd;

void * closer_thread( void *ignore )
{
	int ret;
	sleep( 2 );
	ret = close(fd);
	printf("close returned %d (errno %d)\n", ret, errno );

	return NULL;
}

int main( int argc, char **argv )
{
    char buf[20];
    int ret;
    pthread_t tid;

    pthread_create( &tid, NULL, closer_thread, NULL  );

    /* open with non-blocking flag to test that resource manager will not
     * keep us blocked if we read and there is no data available.
     */
    fd = open( NONBLOCK_NAME, O_RDONLY );
    if( fd == -1 )
    {
        perror( "failed to open: " NONBLOCK_NAME " " );
        exit(EXIT_FAILURE );
    }

    ret = read( fd, buf, sizeof( buf ) );

    printf("read returned %d, errno %d\n", ret, errno );

    // wait for closer thread to exit
    pthread_join( tid, NULL );
    return 0;
}
