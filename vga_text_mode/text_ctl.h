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
 *  text_ctl.h
 *
 *  This module contains the commands in common between the
 *  resource manager (vga_text_mode.c) and the client (text_ctl.c) for
 *  the devctl messages.
 *
*/

#include <devctl.h>


struct screen_ctl
{
	int start;
	int end;
	unsigned char attr;
};

#define SCREEN_SET_ATTR_CODE 1
#define SCREEN_CLEAR_CODE 2

#define DCMD_SCREEN_SETATTR __DIOT(_DCMD_MISC, SCREEN_SET_ATTR_CODE, struct screen_ctl)
#define DCMD_SCREEN_CLEAR __DION( _DCMD_MISC, SCREEN_CLEAR_CODE )

