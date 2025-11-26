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
 * Will open fd & poll().
 * A 2nd thread will close() the fd (and then ConnectDetach it just to make sure).
 * poll() should unblock, and read return an error
 */

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/types.h>
#include <fcntl.h>
#include <errno.h>
#include <poll.h>
#include <pthread.h>
#include <secpol/secpol.h>
#include <sys/neutrino.h>

#include <sys/time.h>
#include "ionotify.h"


int fd;

void * closer_thread( void *ignore )
{
	int ret;
	sleep( 5 );
	ret = close(fd);
	printf("close returned %d (errno %d)\n", ret, errno );

	return NULL;
}

int main( int argc, char **argv )
{
	char buf[256];
	struct pollfd pfd;
	int nfd, nb;

	pthread_create( NULL, NULL, closer_thread, NULL );

	/* open with non-blocking flag to test that resource manager will not
	 * keep us blocked if we read and there is no data available.
	 */
	fd = open( IONOTIFY_NAME, O_RDONLY );
	if( fd == -1 )
	{
		perror( "failed to open: " IONOTIFY_NAME " " );
		exit(EXIT_FAILURE );
	}

	pfd.fd = fd;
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
			if ((nb = read(fd, buf, sizeof(buf) - 1)) == -1)
			{
				perror("read failed");
				exit(EXIT_FAILURE);
			}

			buf[nb] = '\0';
			printf("read:\n%s\n", buf);
		}
	}

	return EXIT_SUCCESS;
}
