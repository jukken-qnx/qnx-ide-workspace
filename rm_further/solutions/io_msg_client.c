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
 *  This is the client that sends some text to the io_msg resource
 *  manager.
 *
*/

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/neutrino.h>
#include <sys/stat.h>

#include <string.h>
#include "io_msg.h"         // contains message structure

int main(int argc, char **argv)
{
    char                *text;  // the text to send
    char                reply[81];  // the reply buffer
    iov_t               iov[2];
    int                 fd;
    int ret;
    my_io_msg_text_t    msg = {    // message structure type defined in io_msg.h
    	.hdr.type = _IO_MSG,
		.hdr.subtype = IO_MSG_SUBTYPE_TEXT
    };

    if (argc != 2) {
        fprintf(stderr, "ERROR: run as: io_msgcl send_text\n");
        exit(EXIT_FAILURE);
    }

    text = argv[1];
    
    fd = open(IO_MSG_NAME, O_RDWR);
    if (fd == -1) {
        fprintf(stderr, "Unable to open %s\n", IO_MSG_NAME);
        exit(EXIT_FAILURE);
    }

    // Fill the remainder of the message. The msg.hdr portion was filled in above.
    msg.textlen = strlen(text) + 1;
    msg.replylen = 80;
    SETIOV(&iov[0], &msg, sizeof(msg));
    SETIOV(&iov[1], text, msg.textlen);
    
    printf("Sending %s\n", text);

    ret = MsgSendvs(fd, iov, 2, reply, sizeof(reply));
    if (ret == -1)
    {
    	perror( "MsgSendvs");
    	return EXIT_FAILURE;
    }
    
    reply[80] = 0; //make sure null terminated
    
    printf("Reply from io_msg was %s\n", reply);
    
    close(fd);
    
    return 0;
}
