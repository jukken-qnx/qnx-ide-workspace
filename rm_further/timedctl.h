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
 *  timedctl.h
 *
 *  This module contains the commands in common between the
 *  resource manager (time2.c) and the client (timectrl.c) for
 *  the devctl messages.
 *
*/
#include <devctl.h>

#define MAX_FORMAT_SIZE   64


#define DEVTIME_SETFMT_CMD_CODE 1
#define DEVTIME_GETFMT_CMD_CODE 2
#define DEVTIME_SETTZ_CMD_CODE 3
#define DEVTIME_GETTZ_CMD_CODE 4


#define DCMD_DEVTIME_SETFMT __DIOT(_DCMD_MISC, DEVTIME_SETFMT_CMD_CODE, char [MAX_FORMAT_SIZE])
#define DCMD_DEVTIME_GETFMT __DIOF(_DCMD_MISC, DEVTIME_GETFMT_CMD_CODE, char [MAX_FORMAT_SIZE])

#define DCMD_DEVTIME_SET_TOFFSET __DIOT(_DCMD_MISC, DEVTIME_SETTZ_CMD_CODE, int)
#define DCMD_DEVTIME_GET_TOFFSET __DIOF(_DCMD_MISC, DEVTIME_GETTZ_CMD_CODE, int)
