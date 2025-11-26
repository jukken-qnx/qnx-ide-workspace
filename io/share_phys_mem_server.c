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
 * shmem_phys_mem_server.c
 *
 * Illustrate the use of QNX shared memory handles to securely setup a physical shared memory object between a client and server process.
 *
 */

#include <fcntl.h>
#include <stdio.h>
#include <sys/mman.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/neutrino.h>
#include <process.h>
#include <string.h>
#include <sys/dispatch.h>

#include "share_phys_mem.h" // defines messages between client & server

#define ROUNDUP(s,n)	(((n) & ((s)-1)) ? ((n) | ((s)-1)) + 1 : (n))

long page_size;

int create_shared_phys_memory(int client_pid, void **ptr, paddr_t *paddr, shm_handle_t *handle) {
	int fd;
	int ret;

	/* create an anonymous shared memory object */
	fd = shm_open(SHM_ANON, O_RDWR, 0600);
	if (fd == -1)
	{
		perror("shm_open");
		return -1;
	}

	/*
	 * allocate a physically contiguous block of 8K for this object
	 * since we're specifying SHMCTL_PHYS, the size must be a multiple of the page size
	 */
	ret = shm_ctl( fd, SHMCTL_ANON|SHMCTL_PHYS, 0, ROUNDUP(page_size, OBJ_SIZE));
	if (ret == -1)
	{
		perror("shm_ctl:allocate");
		close(fd);
		return -1;
	}

	/*
	 * mark the object as sealed and revocable:
	 * sealed: configuration can not be changed
	 * revocable: this process may remove another process' ability to access it, if needed
	 * this operation could have been combined with the above, but is separated for clarity of flags
	 */
	ret = shm_ctl( fd, SHMCTL_SEAL|SHMCTL_REVOCABLE, 0, 0);
	if (ret == -1)
	{
		perror("shm_ctl:flags");
		close(fd);
		return -1;
	}

	/* get a local mapping to the object */
	*ptr = mmap(NULL, OBJ_SIZE, PROT_READ|PROT_WRITE, MAP_SHARED, fd, 0);
	if (*ptr == MAP_FAILED)
	{
		perror("mmap");
		close(fd);
		return -1;
	}

	/* get the physical address of the memory */
	ret = mem_offset( *ptr, NOFD, OBJ_SIZE, (off_t *)paddr, NULL );
	if (ret == -1 )
	{
		perror("mem_offset");
		close(fd);
		munmap( *ptr, OBJ_SIZE );
		return -1;
	}

	printf("Server has mapping %p for phys address %lx\n", *ptr, *paddr);

	/* get a handle for the client to map the object */
	ret = shm_create_handle( fd, client_pid, O_RDWR, handle, SHM_CREATE_HANDLE_OPT_NOFD);

	if (ret == -1)
	{
		perror("shmem_create_handle");
		close(fd);
		munmap( *ptr, OBJ_SIZE );
		return -1;
	}

	return fd;
}

typedef union
{
	uint16_t type;
	struct _pulse pulse;
	get_phys_mem_msg_t get_shmem;
	release_phys_mem_msg_t changed_shmem;
} recv_buf_t;


int main(int argc, char **argv)
{
	rcvid_t rcvid;
	recv_buf_t rbuf;
	int status;
	name_attach_t *att;
	struct _msg_info msg_info;
	int client_scoid = 0; // no client yet
	int client_mem_fd, client_pid;
	void *shmem_ptr;
	paddr_t phys_addr;

	get_phys_mem_resp_t get_resp;

	page_size = sysconf(_SC_PAGESIZE);

	// register our name
	att = name_attach(NULL, PHYS_MEM_SERVER_NAME, 0);

	if (att == NULL)
	{
		perror("name_attach");
		exit(EXIT_FAILURE);
	}

	while (1)
	{
		rcvid = MsgReceive(att->chid, &rbuf, sizeof(rbuf), &msg_info );

		if (rcvid == -1)
		{
			perror("MsgReceive");
			exit(EXIT_FAILURE);
		} else if (rcvid == 0)
		{
			if (rbuf.pulse.code == _PULSE_CODE_DISCONNECT)
			{
				// a client went away -- was it ours?
				if (rbuf.pulse.scoid == client_scoid)
				{
					client_scoid = 0;
					// revoke the client's access to the memory
					shm_revoke(client_mem_fd, client_pid);
					// release the memory
					munmap(shmem_ptr, OBJ_SIZE);
					close(client_mem_fd);
				}
				ConnectDetach(rbuf.pulse.scoid);
			}
		} else
		{
			// we got a message
			switch (rbuf.type) {
			case GET_PHYS_MEM_MSG_TYPE:
				if (client_scoid != 0) {
					// only support one client in this example, but a real driver could support multiple
					MsgError(rcvid, EBUSY);
					continue;
				}
				client_mem_fd = create_shared_phys_memory(msg_info.pid,  &shmem_ptr, &phys_addr, &get_resp.mem_handle);
				if (client_mem_fd == -1)
				{
					MsgError(rcvid, errno);
					continue;
				}
				client_scoid = msg_info.scoid;
				client_pid = msg_info.pid;

				status = MsgReply_r(rcvid, EOK, &get_resp, sizeof(get_resp));
				if (status != EOK)
				{
					fprintf(stderr, "MsgReply:%s\n", strerror(status));
					if (status == ESRVRFAULT) {
						// error is our side, give up
						exit(EXIT_FAILURE);
					}
					// we didn't tell them they had access, so revoke it
					shm_revoke(client_mem_fd, client_pid);
					// clean up the memory
					munmap(shmem_ptr, OBJ_SIZE);
					close(client_mem_fd);
					client_scoid = 0;
				}
				break;

			case RELEASE_PHYS_MEM_MSG_TYPE:
				if (msg_info.scoid != client_scoid)
				{
					// only the current client may tell us to release the memory
					(void)MsgError(rcvid, EPERM);
					continue;
				}
				client_scoid = 0;

				// prevent client from accessing the memory any further
				shm_revoke( client_mem_fd, client_pid );

				// release our memory
				munmap(shmem_ptr, OBJ_SIZE);
				close(client_mem_fd);

				status = MsgReply(rcvid, EOK, NULL, 0);
				if (status == -1)
				{
					perror("MsgReply");
				}
				break;

			default:
				// unknown message type, unblock client with an error
				if (MsgError(rcvid, ENOSYS) == -1)
				{
					perror("MsgError");
				}
				break;
			}
		}
	}
	return 0;
}
