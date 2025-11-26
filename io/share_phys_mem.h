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
 * shmem_phys_mem.h
 *
 */


#include <stdint.h>
#include <sys/iomsg.h>
#include <sys/mman.h>

#define GET_PHYS_MEM_MSG_TYPE (_IO_MAX+300)
#define RELEASE_PHYS_MEM_MSG_TYPE (_IO_MAX+301)

#define PHYS_MEM_SERVER_NAME "phys_mem_server"

// we'll use an 8K (2 page) shared-physical-memory object
#define OBJ_SIZE (2*4096)

typedef struct get_phys_mem_msg {
	uint16_t type;
} get_phys_mem_msg_t;

// response provides a handle to that object
typedef struct get_physmem_resp {
	shm_handle_t mem_handle;
} get_phys_mem_resp_t;

// inform the server that we're done with the object
typedef struct release_phys_mem_msg {
	uint16_t type;
} release_phys_mem_msg_t;

// reply is only success/failure, no data
