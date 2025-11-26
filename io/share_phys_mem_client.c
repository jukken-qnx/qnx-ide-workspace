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
 * share_phys_mem_client.c
 *x
 * Illustrate the use of QNX shared memory handles to securely setup a shared memory object between a client and server process.
 */

#include <stdio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/neutrino.h>
#include <sys/dispatch.h>
#include <sys/process.h>

#include "share_phys_mem.h" // defines messages between client and server


int main(int argc, char **argv) {
	int coid;
	int status;
	char *mem_ptr;
	get_phys_mem_msg_t get_msg;
	get_phys_mem_resp_t get_resp;
	release_phys_mem_msg_t release_msg;

	paddr_t paddr1, paddr2;

	/* find our server */
	coid = name_open(PHYS_MEM_SERVER_NAME, 0);
	if (coid == -1)
	{
		perror("name_open");
		exit(EXIT_FAILURE);
	}

	get_msg.type = GET_PHYS_MEM_MSG_TYPE;

	/* send a get message to the server to get a shared memory handle from the server */
	status = MsgSend(coid, &get_msg, sizeof(get_msg), &get_resp, sizeof(get_resp));
	if (status == -1)
	{
		perror("Get shmem MsgSend");
		exit(EXIT_FAILURE);
	}

	mem_ptr = mmap_handle(NULL, OBJ_SIZE, PROT_READ|PROT_WRITE, MAP_SHARED, get_resp.mem_handle, 0);
	if (mem_ptr == MAP_FAILED)
	{
		perror("mmap");
		exit(EXIT_FAILURE);
	}

	/* client can safely access the memory here */
	*mem_ptr = 'a';

	/* For demonstration purposes, get the physical addresses of the two pages.
	 * Normally the client would never need to know or use the
	 * physical addresses.  This is to show the client and the
	 * server are both using the same physical memory, as expected.
	 */
	mem_offset( mem_ptr, NOFD, 4096,(off_t *)&paddr1, NULL );
	mem_offset( mem_ptr+4096, NOFD, 4096, (off_t *)&paddr2, NULL );

	printf("Virtual address in client: %p, start paddr: %lx, mid paddr: %lx\n", mem_ptr, paddr1, paddr2);

	printf("Client pid %d is sleeping for 30s, consider looking at it in the Memory Information view, or with pidin -p%d mem\n", getpid(), getpid());
	sleep(30);

	/* we're done, so cleanup -- unmap the memory and tell the server we're done */
	release_msg.type = RELEASE_PHYS_MEM_MSG_TYPE;
	status = MsgSend( coid, &release_msg, sizeof(release_msg), NULL, 0);
	if (status == -1)
	{
		perror("MsgSend");
		exit(EXIT_FAILURE);
	}

	printf("We've told the server we're done, but did not unmap the object.\n");
	printf("For normal objects, we'd keep our mapping -- but this was a revokable object, which the server has revoked.\n");
	printf("So, the following attempt to access that memory should crash our process.\n");

	/* but after the memory has been revoked, accessing it will crash the client */
	*mem_ptr = 'a';

	return EXIT_SUCCESS;
}

