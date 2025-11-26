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
 *  main.c
 *
 *  Neutrino
 *
 *  This module is the main module for the .tar filesystem exercise.
 *  It is responsible for opening the .tar file, fetching the directory
 *  entries, and managing the virtual filesystem device.
 *
*/

#include <sys/stat.h>
#include "tfs.h"

void optproc (int argc, char **argv);

resmgr_connect_funcs_t  connect_funcs;
resmgr_io_funcs_t       io_funcs;
dispatch_t              *dpp;
dispatch_context_t      *ctp;

int             optv;                       // verbosity for debug etc
char            *fname;                     // the name of the ".tar" file
int             tar_file_fd;                // filedescriptor for the tar file
tarattr_t       *attrbase;                  // array of attributes
int             num_entries;                // number of entries in attrbase
tarattr_t       parent;                     // parent directory (attr of "file.tar.dir")
iofunc_mount_t  tar_mount;                  // create a mount structure that describes this as a read-only file system

int main (int argc, char **argv)
{
    char    *devname;
    struct stat stat_buf;
    mode_t mode = 0;

    optproc (argc, argv);

	/* open the supplied file, and keep the fd */
	tar_file_fd = open( fname, O_RDONLY );
	if( tar_file_fd == -1 )
	{
    	fprintf(stderr, "failed to open the tar file: '%s', errno %d\n", fname, errno);
    	exit (EXIT_FAILURE);
	}

    if (fstat(tar_file_fd, &stat_buf) == -1) {
    	fprintf(stderr, "failed to fstat the tar file: '%s', errno %d\n", fname, errno);
    	exit (EXIT_FAILURE);
    }

    // for each read bit (user/group/other) in the tar file perms, give read & search for the directory
    if((stat_buf.st_mode & S_IRUSR) == S_IRUSR) {
    	mode |= S_IRUSR | S_IXUSR;
    }
    if((stat_buf.st_mode & S_IRGRP) == S_IRGRP) {
    	mode |= S_IRGRP | S_IXGRP;
    }
    if((stat_buf.st_mode & S_IROTH) == S_IROTH) {
    	mode |= S_IROTH | S_IXOTH;
    }

    iofunc_attr_init (&parent.attr, S_IFDIR | mode, NULL, NULL);
    // set owner & group of directory to owner & group of the tar file
    parent.attr.uid = stat_buf.st_uid;
    parent.attr.gid = stat_buf.st_gid;

    // should have mount_t in parent, with ROFS
    iofunc_mount_init(&tar_mount, sizeof(tar_mount));
    tar_mount.flags |= _MOUNT_READONLY;
    parent.attr.mount = &tar_mount;

    read_tar (fname);

    parent.attr.inode = num_entries + 1;
    // make directory size be number of entries
    parent.attr.nbytes = num_entries;

    devname = _fullpath (malloc(PATH_MAX), fname, PATH_MAX);
    strcat (devname, ".dir");

    /*
     *  Initialize the resource manager side of things
    */

    dpp = dispatch_create_channel(-1, DISPATCH_FLAG_NOLOCK);
    if (dpp == NULL) {
    	fprintf (stderr, "couldn't dispatch_create: %s\n", strerror (errno));
    	exit (EXIT_FAILURE);
    }

    iofunc_func_init (_RESMGR_CONNECT_NFUNCS, &connect_funcs,
                      _RESMGR_IO_NFUNCS, &io_funcs);
    connect_funcs.open = io_open;
    io_funcs.read = io_read;

    /*
     * Note: this is not doing a secpol_resmgr_attach() because it has set the
     * ownership and permissions on the directory it is creating to match
     * that of the underlying tar file it is presenting.
     */
    if ( resmgr_attach (dpp, NULL, devname, _FTYPE_ANY, _RESMGR_FLAG_DIR,
                    &connect_funcs, &io_funcs, &parent) == -1 )
    {
    	perror("resmgr_attach");
    	return EXIT_FAILURE;
    }
                    
    ctp = dispatch_context_alloc (dpp);
    if (ctp == NULL)
    {
    	perror( "dispatch_context_alloc");
    	exit(EXIT_FAILURE);
    }

    /*
     *  Now loop and handle messages as they arrive
    */
    
    while (1) {
        if (dispatch_block (ctp) == NULL) {
            fprintf (stderr, "dispatch_block failed: %s\n", strerror (errno));
            exit (EXIT_FAILURE);
        }
        if (dispatch_handler (ctp) == -1) {
            fprintf (stderr, "dispatch_handler failed: %s\n", strerror (errno));
        }
    }
}


/*
 *  optproc
 *
 *  This routine handles the command line options.
 *      -v      verbose operation
*/

void
optproc (int argc, char **argv)
{
    int     opt;

    optv = 0;
    fname = NULL;

    while ((opt = getopt (argc, argv, "v")) != -1) {
        switch (opt) {
        case 'v':
            optv = 1;
            break;
        }
    }
    if (optind < argc) {
        fname = argv [optind];
    }

    if (fname == NULL) {
        fprintf (stderr, "ERRROR:  must specify the name of a .tar file to 'adopt'\n");
        exit (EXIT_FAILURE);
    }
}

