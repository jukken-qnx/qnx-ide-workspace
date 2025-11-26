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
 *  tfs.h
 *
 *  Neutrino
 *
 *  Internal use header file for the tfs exercise - includes, defines, prototypes, externs, etc.
 *
*/

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <fcntl.h>
#include <dirent.h>
#include <inttypes.h>

struct tarattr_s;
#define IOFUNC_ATTR_T   struct tarattr_s

#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include <sys/neutrino.h>
#include <sys/resmgr.h>

/*
 *  tarHeader_t
 *
 *  This structure defines the format of the tar header as it exists
 *  in the ".tar" file.  Note that these fields are all ASCII, and
 *  may not be terminated.  When using the fields, be sure to terminate
 *  them with a zero.  Also, all numeric fields are in late 1960's OCTAL.
 *
 *  Reference:  ISO/IEC 9945-1: 1996 (ANSI/IEEE Std 1003.1, 1996 Edition)
 *              from table 10-1
*/

#define TAR_FNAME_LENGTH     100
#define TAR_MODE_LENGTH        8
#define TAR_UID_LENGTH      8
#define TAR_GID_LENGTH      8
#define TAR_SIZE_LENGTH       12
#define TAR_MTIME_LENGTH      12
#define TAR_CKSUM_LENGTH      8
#define TAR_TYPEFLAG_LENGTH    1
#define TAR_FILLER_SIZE      (512 - TAR_FNAME_LENGTH - TAR_MODE_LENGTH - \
                             TAR_UID_LENGTH - TAR_GID_LENGTH - \
                             TAR_SIZE_LENGTH - TAR_MTIME_LENGTH - \
                             TAR_CKSUM_LENGTH - TAR_TYPEFLAG_LENGTH)

typedef struct
{
                                                // Offset   Length
    char    fname [TAR_FNAME_LENGTH];           //      0      100
    char    mode [TAR_MODE_LENGTH];             //    100        8
    char    uidnum [TAR_UID_LENGTH];            //    108        8
    char    gidnum [TAR_GID_LENGTH];            //    116        8
    char    size [TAR_SIZE_LENGTH];             //    124       12
    char    mtime [TAR_MTIME_LENGTH];           //    136       12
    char    chksum [TAR_CKSUM_LENGTH];          //    148        8
    char    typeflag [TAR_TYPEFLAG_LENGTH];     //    156        1
    // ignore the rest
    char    filler [TAR_FILLER_SIZE];           //    157
}   tarheader_t;

/*
 *  tarattr_t
 *
 *  This structure contains the encapsulated attributes structure,
 *  as well as the extra fields we require.
*/

typedef struct tarattr_s
{
    iofunc_attr_t       attr;                   // Encapsulated attributes structure
    off_t               file_start;             // start of this file's contents in the tar file
    char                *fname;                 // filename
}   tarattr_t;

/*
 *  Prototypes
*/

extern void read_tar (char *fname);
extern int  io_open (resmgr_context_t *, io_open_t *, IOFUNC_ATTR_T *, void *);
extern int  io_read (resmgr_context_t *, io_read_t *, iofunc_ocb_t *);

#define ROUNDUP(s,n)            (((n) & ((s)-1)) ? ((n) | ((s)-1)) + 1 : (n))
#define ROUNDUP512(n)           ROUNDUP(512,n)

/*
 * extern declarations of globals
 */

extern  int         optv;                   // main.c, verbose operation flag
extern  tarattr_t   *attrbase;              // main.c, array of attributes, one per "file"
extern  tarattr_t   parent;                 // main.c, parent directory, attr passed to resmgr_attach()
extern  int         num_entries;            // main.c, number of entries in directory structure (attrbase)
extern  int         tar_file_fd;            // main.c, fd to the base (tar) file

