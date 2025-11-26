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
 * typed_memory.c
 *
 * Demonstrates using the typed memory interface to allocate a block of typed memory.
 * Pass a typed memory name as a parameter, or if no arguments will attempt to allocate from below 4G (32-bit device registers)
 */


#include <sys/mman.h>
#include <fcntl.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#define MEM_AMT (64*1024)

int main( int argc, char *argv[])
{
	int fd;
	void *ptr;
	off64_t paddr;
	int ret;
	char *memory_name;

	if( argc == 2 )
	{
		memory_name = argv[1];
	}
	else
	{
		memory_name = "below4G&sysram";
	}

	printf("Attempting to open typed memory object: '%s'\n", memory_name );

	fd = posix_typed_mem_open( memory_name, O_RDWR, POSIX_TYPED_MEM_ALLOCATE_CONTIG );
	if( fd == -1)
	{
		printf("posix_typed_mem_open() failed, errno %d\n", errno );
		return EXIT_FAILURE;
	}

	ptr = mmap(NULL, MEM_AMT, PROT_READ|PROT_WRITE|PROT_NOCACHE, MAP_SHARED, fd, 0 );
	if( ptr == MAP_FAILED )
	{
		printf("mmap failed, errno %d\n", errno );
		return EXIT_FAILURE;
	}

	ret = mem_offset(ptr, NOFD, 1, &paddr, NULL);
	if( ret == -1  )
	{
		printf("mem_offset64 failed, errno %d\n", errno );
		return EXIT_FAILURE;
	}

	printf("Allocated typed memory with a pointer of %p, physical address: %lx\n", ptr, paddr );
	printf("Use pidin or the IDE to examine the address space of this process.\n");

	pause();
    return EXIT_SUCCESS;
}
