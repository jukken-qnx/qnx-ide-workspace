/*
 * Copyright (c) 2025, BlackBerry Limited. All rights reserved.
 *
 * BlackBerry Limited and its licensors retain all intellectual property and
 * proprietary rights in and to this software and related documentation. Any
 * use, reproduction, disclosure or distribution of this software and related
 * documentation without an express license agreement from BlackBerry Limited
 * is strictly prohibited.
 */

/* small_read_test.c
 * A client for the vga_text server that reads the data
 * a small amount at a time to verify that ocb and read-size
 * handling is done correctly.
 *
 */

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/types.h>
#include <fcntl.h>
#include <errno.h>

#define READ_SIZE 80

int main( int argc, char **argv )
{
	char buf[READ_SIZE];
	int ret;
	int fd;

	fd = open( "/dev/vga_text", O_RDONLY );
	if (fd == -1) {
		perror("failed to open: /dev/vga_text " );
		exit(EXIT_FAILURE );
	}
	while (1) {
		ret = read( fd, buf, READ_SIZE );
		if( ret <= 0) {
			break;
		}
		write( STDOUT_FILENO, buf, ret );
	}

	return EXIT_SUCCESS;
}
