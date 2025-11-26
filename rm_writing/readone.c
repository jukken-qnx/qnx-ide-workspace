/*
 * Copyright (c) 2025, BlackBerry Limited. All rights reserved.
 *
 * BlackBerry Limited and its licensors retain all intellectual property and
 * proprietary rights in and to this software and related documentation. Any
 * use, reproduction, disclosure or distribution of this software and related
 * documentation without an express license agreement from BlackBerry Limited
 * is strictly prohibited.
 */

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(int argc, char **argv)
{
	ssize_t nbytes;
	int fd, cnt = 0;
	char c;

	if (argc != 2) {
		fprintf(stderr, "use: readone <filename>\n");
		exit(EXIT_FAILURE);
	}

	if ((fd = open(argv[1], O_RDONLY)) == -1) {
		perror("open");
		exit(EXIT_FAILURE);
	}

	while ((nbytes = read(fd, &c, 1)) == 1) {
		printf("char %d='%c', hex=0x%x\n", cnt++, c, (int) c);
	}

	close(fd);
}
