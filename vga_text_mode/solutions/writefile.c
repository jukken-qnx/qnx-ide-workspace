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
 *  writefile.c
 *
 *  This takes a given file, reads in its entire contents and writes
 *  it out to standard output using ONE write() call.  Contrast this
 *  with the 'cat' utility which will write a large file using
 *  multiple write() calls.
 */
 
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <inttypes.h>
#include <sys/stat.h>

int main (int argc, char **argv)
{
    char        *buf;
    int         fd, nbytes;
    struct stat statinfo;
    
    if (argc != 2) {
        fprintf (stderr, "ERROR: use: writefile file_to_write >destination\n");
        exit (EXIT_FAILURE);
    }

    if (stat (argv[1], &statinfo) == -1) {
        fprintf (stderr, "stat failed: %s\n", strerror(errno));
        exit (EXIT_FAILURE);
    }
    
    if ((buf = malloc (statinfo.st_size)) == NULL) {
        fprintf (stderr, "malloc failed: %s\n", strerror(errno));
        exit (EXIT_FAILURE);
    }
    
    if ((fd = open (argv[1], O_RDONLY)) == -1) {
        fprintf (stderr, "open failed: %s\n", strerror(errno));
        exit (EXIT_FAILURE);
    }
    if ((nbytes = read (fd, buf, statinfo.st_size)) == -1) {
        fprintf (stderr, "read failed: %s\n", strerror(errno));
        exit (EXIT_FAILURE);
    }
    close(fd);

    if (write (1, buf, statinfo.st_size) == -1) {
        fprintf (stderr, "write failed: %s\n", strerror(errno));
        exit (EXIT_FAILURE);
    }

    free (buf);
    
    return EXIT_SUCCESS;
}
