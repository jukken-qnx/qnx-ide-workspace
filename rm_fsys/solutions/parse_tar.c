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
 *  utils.c
 *
 *  This module contains a number of utility routines to aid in
 *  the TAR Filesystem exercise.
 *
*/

#include "tfs.h"


// parse an ascii octal number into an int
static int
get_octal (char *buf)
{
    int     i;

    if (sscanf (buf, "%o", &i) != 1) {
        fprintf (stderr, "invalid octal constant \"%s\"\n", buf);
        exit (1);
    }
    return (i);
}


/*
 *  parseHeader
 *
 *  Converts a raw buffer containing the ".tar" file header into
 *  the extended attributes structure used by the resource
 *  manager.
*/

static void
parse_header (tarheader_t *header, tarattr_t *attr)
{
    /*
     *  prior to doing anything, ensure that all of the
     *  strings are null terminated.
    */

    header -> fname [TAR_FNAME_LENGTH - 1] = 0;
    header -> mode [TAR_MODE_LENGTH - 1] = 0;
    header -> uidnum [TAR_UID_LENGTH - 1] = 0;
    header -> gidnum [TAR_GID_LENGTH - 1] = 0;
    header -> size [TAR_SIZE_LENGTH - 1] = 0;
    header -> mtime [TAR_MTIME_LENGTH - 1] = 0;

    /*
     *  copy (and convert) the fields over into
     *  the attributes structure.
    */

    attr -> fname = strdup (header -> fname);
    attr -> attr.mode = get_octal (header -> mode);
    attr -> attr.uid = get_octal (header -> uidnum);
    attr -> attr.gid = get_octal (header -> gidnum);
    attr -> attr.nbytes = get_octal (header -> size);
    attr -> attr.mtime = get_octal (header -> mtime);

    /*
     *  fix up the mode -- use the "typeflag" field
     *  Note that we only look for a regular file, we ignore all
     *  other types.
    */

    if (header -> typeflag [0] == 0 || header -> typeflag [0] == '0') {
        attr -> attr.mode |= S_IFREG;
    }

    /*
     *  fix up the date fields in the attributes structure
    */

    attr -> attr.atime = attr -> attr.ctime = attr -> attr.mtime;

    if (optv) {
        int     i;
        struct tm *tb;

        i = attr -> attr.mode;
        printf ("%c%c%c%c%c%c%c%c%c ",
            i & 0400 ? 'r' : '-', i & 0200 ? 'w' : '-', i & 0100 ? 'x' : '-',
            i & 0040 ? 'r' : '-', i & 0020 ? 'w' : '-', i & 0010 ? 'x' : '-',
            i & 0004 ? 'r' : '-', i & 0002 ? 'w' : '-', i & 0001 ? 'x' : '-');
        printf ("%3d/%3d ", attr -> attr.uid, attr -> attr.gid);
        printf ("%6ld " , attr -> attr.nbytes);
        printf ("%8td ", attr -> file_start);
        tb = localtime (&attr -> attr.mtime);
        printf ("%04d%02d%02d %02d:%02d:%02d ", tb -> tm_year + 1900, tb -> tm_mon + 1, tb -> tm_mday, tb -> tm_hour, tb -> tm_min, tb -> tm_sec);
        printf ("%s\n", attr -> fname);
    }
}

void
read_tar (char *fname)
{
    tarheader_t buf;
    int     i;

    num_entries = 0;
    while (read (tar_file_fd, &buf, sizeof (buf)) == sizeof(buf)) {
        if (buf.fname[0] != '\0') {
            if (num_entries == 0) {
                attrbase = malloc (sizeof (*attrbase));
            } else {
                attrbase = realloc (attrbase, (num_entries + 1) * sizeof (*attrbase));
            }
            if (attrbase == NULL) {
                fprintf (stderr, "couldn't allocate (more) memory\n");
                perror (NULL);
                exit (EXIT_FAILURE);
            }
            attrbase [num_entries].file_start = lseek(tar_file_fd, 0, SEEK_CUR);
            iofunc_attr_init (&attrbase [num_entries].attr, S_IFREG | 0444, &parent.attr, NULL);
            parse_header (&buf, &attrbase [num_entries]);
            attrbase [num_entries].attr.inode = num_entries + 1;
            lseek (tar_file_fd, ROUNDUP512 (attrbase [num_entries].attr.nbytes), SEEK_CUR);
            num_entries++;
        }
    }
    if (optv) {
        printf ("List:  %d elements\n", num_entries);
        for (i = 0; i < num_entries; i++) {
            printf ("%s (ino %ld)\n", attrbase [i].fname, attrbase [i].attr.inode);
        }
    }
}

