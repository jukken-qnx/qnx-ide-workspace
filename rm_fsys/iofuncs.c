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
 *  iofuncs.c
 *
 *  Neutrino
 *
 *  This module contains all of the callouts required for the TAR
 *  filesystem.
 *
 */

#include "tfs.h"
#include <stddef.h>
#include <stdbool.h>


/*
 * Handle open()/opendir() requests.
 */
int
io_open (resmgr_context_t *ctp, io_open_t *msg, IOFUNC_ATTR_T *handle, void *extra)
{
	int i, ret;
	// add the code for parsing the incoming path,
	// checking directory permissions if needed,
	// and opening an attribute, or returning ENOENT
	// if no match is found
	if (msg->connect.path[0] == '\0'){
		return iofunc_open_default(ctp, msg,(iofunc_attr_t *) handle, extra);
	}
	struct _client_info *client_info;
	iofunc_client_info_ext(ctp, msg->connect.ioflag, &client_info,
	_NTO_CLIENTINFO_GETGROUPS);
	ret = iofunc_check_access(ctp, (iofunc_attr_t *) handle, S_IEXEC, client_info);

	if (ret != EOK) {
		iofunc_client_info_ext_free(&client_info);
		return ret;
	}
	for(i = 0; i < num_entries; i++)
	{
		if (strcmp(msg->connect.path, attrbase[i].fname) == 0)
			break;
	}
	if(i == num_entries)
	{
		iofunc_client_info_ext_free(&client_info);
		return ENOENT;
	}
	ret = iofunc_open_default_cinfo(ctp, msg, (iofunc_attr_t *) &attrbase[i], extra, client_info);
	iofunc_client_info_ext_free(&client_info);
	return ret;
}

/*
 * Handle readdir() operations on the tar file mount-point.
 * Called by the initial read() handler if S_ISDIR() is true.
 */
int
io_read_dir (resmgr_context_t *ctp, io_read_t *msg, iofunc_ocb_t *ocb)
{
	if (ocb->offset >= num_entries )
		{
			MsgReply( ctp->rcvid, 0, NULL, 0 );
			return _RESMGR_NOREPLY;
		}
	struct dirent *d;
		int dsize, flen;
		tarattr_t *ta;

		ta = &attrbase[ocb->offset];
		flen = strlen( ta->fname );

		dsize = dirent_calc_reclen( flen + 1 );
		if (dsize > msg->i.nbytes)
		{
			// shouldn't happen if client uses readdir(), but might if doing a raw read on directory with too-small buffer.
			return EINVAL;
		}

		d = calloc( 1, dsize );
		if (d == NULL) return ENOMEM;

		d->d_ino = ta->attr.inode;
		d->d_offset = ocb->offset;
		d->d_reclen = dsize;
		d->d_namelen = flen;
		strcpy( d->d_name, ta->fname );
		MsgReply( ctp->rcvid, dsize, d, dsize );
		free( d );
		ocb->offset++;
		return _RESMGR_NOREPLY;
}

/*
 * Handle the reading of the contents of a file in the tar file.
 * Called by the initial read() handler if not operating on a directory
 */

int
io_read_file (resmgr_context_t *ctp, io_read_t *msg, iofunc_ocb_t *ocb) {
	bool is_pread;
	off64_t offset;
	unsigned nbytes;
	char *buf;
	int ret;


	if (optv) printf("reading from a file\n");

	if ( (msg->i.xtype & _IO_XTYPE_MASK) == _IO_XTYPE_OFFSET )
	{
		// iofunc_read_verify() has already made sure sufficient data for the _xtype_offset was received
		struct _xtype_offset *xt_off = (struct _xtype_offset *)(msg+1);
		offset = xt_off->offset;
		is_pread = true;
	}
	else if( (msg->i.xtype & _IO_XTYPE_MASK) != _IO_XTYPE_NONE)
	{
		return ENOSYS; /* only XTYPE_OFFSET supported on read of regular file */
	}
	else
	{
		// get offset from ocb
		offset = ocb->offset;
		is_pread = false;
	}

	if (optv) printf("request: %d, offset: %ld\n", msg->i.nbytes, offset );

	// iofunc_read_verify() has already made sure the offset is not negative
	if (offset >= ocb->attr->attr.nbytes) {
		/* at or past end of file, return 0 bytes read, i.e. EOF */
		MsgReply(ctp->rcvid, 0, NULL, 0);
		return _RESMGR_NOREPLY;
	}

	/* how much data to return? */
	nbytes = min( msg->i.nbytes, ocb->attr->attr.nbytes - offset );
	if (optv) printf("sending back %d\n", nbytes );

	if( nbytes == 0 )
	{
		MsgReply( ctp->rcvid, 0, NULL, 0 );
		return _RESMGR_NOREPLY;
	}

	// allocate a buffer
	buf = malloc( nbytes );
	if(buf == NULL)
	{
		return ENOMEM;
	}

	if ( lseek(tar_file_fd, ocb->attr->file_start + offset, SEEK_SET ) == -1 ) {
		free(buf);
		return errno;
	}

	ret = read( tar_file_fd, buf, nbytes );
	if (ret == -1) {
		free(buf);
		return errno;
	}

	nbytes = ret;
	if (!is_pread) {
		ocb->offset += nbytes;
	}
	if (optv) printf("really sending back %d\n", nbytes );
	MsgReply( ctp->rcvid, nbytes, buf, nbytes );

	free(buf);
	return _RESMGR_NOREPLY;
}

/*
 * Determine whether reading a directory or a file, and call the appropriate
 * helper function in each case.
 */
int
io_read (resmgr_context_t *ctp, io_read_t *msg, iofunc_ocb_t *ocb)
{
	int             sts;

	if ( (sts = iofunc_read_verify(ctp, msg, ocb, NULL)) != EOK )
	{
		printf( "iofunc_read_verify: %d %s\n", sts, strerror( sts ) );
		return sts;
	}

	if ( msg->i.nbytes > 0 )
	{
		ocb->attr->attr.flags |= IOFUNC_ATTR_ATIME;
	}

	if ( S_ISDIR(ocb->attr->attr.mode) )
	{
		sts =  io_read_dir(ctp, msg, ocb);
	} else // is a file
	{
		sts = io_read_file(ctp, msg, ocb);
	}

	return sts;
}
