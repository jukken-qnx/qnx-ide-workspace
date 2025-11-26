/*
 * $QNXLicenseC:
 * Copyright 2014, QNX Software Systems.
 *
 * Licensed under the Apache License, Version 2.0 (the "License"). You
 * may not reproduce, modify or distribute this software except in
 * compliance with the License. You may obtain a copy of the License
 * at: http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" basis,
 * WITHOUT WARRANTIES OF ANY KIND, either express or implied.
 *
 * This file may contain contributions from others, either as
 * contributors under the License or as licensors under other terms.
 * Please review this entire file for other proprietary rights or license
 * notices, as well as the QNX Development Suite License Guide at
 * http://licensing.qnx.com/license-guide/ for other information.
 * $
 */


// Module Description:  ATAPI interface

#include <sim_eide.h>

static int atapi_error( EIDE_TARGET *tgt, int scsi_status, int cam_status )
{
	CCB_SCSIIO		*ccb;

	ccb		= tgt->nexus;

	if( ccb->cam_next_ccb ) {		// internal request failure (request sense)
		((CCB_SCSIIO *)ccb->cam_next_ccb)->cam_ch.cam_status = CAM_AUTOSENSE_FAIL;
	}

	return( eide_error( tgt, scsi_status, cam_status ) );
}

static void atapi_ccb_init( EIDE_TARGET *tgt, CCB_SCSIIO *ccb, void (*cbfcnp)(CCB_SCSIIO *ccb), void *data,
					int dlen, void *sdata, int slen, int flags, int timeout )
{
	SIM_HBA				*hba;
	SIMQ_DATA			*pdata;
	struct timespec		ts;

	hba		= tgt->hba;
	pdata	= (SIMQ_DATA *)ccb->cam_sim_priv;
	memset( ccb, 0, sizeof( *ccb ) );

	ccb->cam_ch.cam_func_code	= XPT_SCSI_IO;
	ccb->cam_ch.cam_target_id	= tgt->port;
	ccb->cam_ch.cam_flags		= flags;
	ccb->cam_timeout			= timeout;

	cam_set_pdrvr( ccb, tgt );
	ccb->cam_sense_len			= slen;
	ccb->cam_sense_ptr			= sdata;
	ccb->cam_dxfer_len			= dlen;
	ccb->cam_data.cam_data_ptr	= CAM_DATA_PTR_P( data );
	cam_set_cbf( ccb, cbfcnp );

	simq_clock_gettime( hba->simq, &ts );
	pdata->timeout = ts.tv_sec + timeout;
}

static void atapi_spindle_cbf( CCB_SCSIIO *ccb )
{
	EIDE_TARGET		*tgt;
	CCB_DEVCTL		*dccb;
	eide_apm_t		*apm;

	tgt		= (EIDE_TARGET *)ccb->cam_pdrv_ptr;
	dccb	= tgt->ts;
	apm		= dccb->cam_devctl_data;

#ifdef EIDE_ATAPI_DEBUG
	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:  ", __FUNCTION__ );
#endif

	if( apm->level == EIDE_MODE_SLEEP ) {
		tgt->tflags |= EIDE_TFLG_APM_SLEEP;
	}
	else {
		tgt->tflags |= EIDE_TFLG_APM_STANDBY_MEDIA;
	}
	dccb->cam_devctl_status	= EOK;
	tgt->ts 				= NULL;
	tgt->nexus				= (CCB_SCSIIO *)dccb;
	dccb->cam_ch.cam_status	= CAM_REQ_CMP;
	eide_post_ccb( tgt, (CCB_SCSIIO *)dccb );
	xpt_ccb_free( ccb );
}

static int atapi_spindle( EIDE_TARGET *tgt, CCB_SCSIIO *ccb, int loej, int start )
{
	SIM_HBA			*hba;
	uint8_t			*cdb;

	hba		= tgt->hba;

#ifdef EIDE_ATAPI_DEBUG
	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:  ", __FUNCTION__ );
#endif

	tgt->ts			= tgt->nexus;					// save ccb
	tgt->nexus		= ccb;

	atapi_ccb_init( tgt, ccb, atapi_spindle_cbf,
					NULL, 0, tgt->ws.buf, CCB_REQSENSE_MAX,
					CAM_DIR_NONE | CAM_SIM_QFRZDIS,
					hba->timeout );

	cdb							= (uint8_t *)cam_cdb( ccb );
	ccb->cam_cdb_len			= 6;
	cdb[0]						= SC_SPINDLE;
	cdb[4]						= ( loej << 1 ) | start;
	atapi_io( tgt );
	return( CAM_REQ_INPROG );
}

__attribute__((used))
static int atapi_power_mode( EIDE_TARGET *tgt, int mode )
{
	CCB_SCSIIO		*ccb;

	ccb = xpt_ccb_alloc( );
	if( ccb == NULL ) {
		return( ENOMEM );
	}

	atapi_spindle( tgt, ccb, 0, 0 );
	return( EINPROGRESS );
}

static void atapi_internal_cbf( CCB_SCSIIO *ccb )
{
	EIDE_TARGET		*tgt;
	
	tgt = (EIDE_TARGET *)ccb->cam_pdrv_ptr;

	if( ( ccb->cam_ch.cam_status & CAM_STATUS_MASK ) != CAM_REQ_CMP ) {
		eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  request failed", __FUNCTION__ );
	}
	xpt_ccb_free( ccb );
}

static void atapi_setup_rsense( EIDE_TARGET *tgt )
{
	SIM_HBA			*hba;
	CCB_SCSIIO		*ccb;
	CCB_HEADER		*cam_ch;
	CDB				*cdb;

	hba		= tgt->hba;

	ccb = xpt_ccb_alloc( );
	if( ccb == NULL ) {
		simq_ccb_state( tgt->nexus, SIM_CCB_DONE );
		tgt->nexus->cam_ch.cam_status = CAM_REQ_CMP_ERR;
		eide_post_ccb( tgt, tgt->nexus );
		return;
	}

	cam_ch					= &ccb->cam_ch;
	*ccb					= *tgt->nexus;				// copy ccb
	cam_ch->cam_func_code	= XPT_SCSI_IO;
	ccb->cam_next_ccb		= (CCB_HEADER *)tgt->nexus;	// link internal ccb to current ccb
	cam_set_cbf( ccb, atapi_internal_cbf );
	cam_set_pdrvr( ccb, tgt );
	cam_ch->cam_status		= CAM_AUTOSNS_VALID;
	ccb->cam_dxfer_len		= CCB_REQSENSE_MAX;
	cam_ch->cam_flags		= CAM_DIR_IN | CAM_DATA_PHYS | CAM_DIS_DISCONNECT |
								CAM_SIM_QHEAD | CAM_SIM_QFRZDIS;
	ccb->cam_data.cam_data_ptr = tgt->ws.mdl[0].paddr;

	cdb						= cam_cdb( ccb );
	memset( cdb, 0, IOCDBLEN );
	ccb->cam_cdb_len		= 6;
	cdb->gen6.opcode		= SC_RQ_SENSE;
	cdb->gen6.transfer_len	= CCB_REQSENSE_MAX;
	simq_ccb_enqueue( hba->simq, ccb );
	tgt->nexus = NULL;
}

static int atapi_io_cbf( EIDE_TARGET *tgt )
{
	CCB_SCSIIO		*ccb;
	CCB_SCSIIO		*ccbl;
	CCB_HEADER		*cam_ch;
	SIM_EIDE_PDATA		*pdata;
	int			key;
	int			asc;
	int			ascq;

	ccb		= tgt->nexus;
	cam_ch	= (CCB_HEADER *)ccb;
	pdata   = (SIM_EIDE_PDATA *)ccb->cam_sim_priv;

#ifdef EIDE_ATAPI_DEBUG
	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 4, "%s:  path %d, device %d", __FUNCTION__, (int)tgt->hba->pathid, ccb->cam_ch.cam_target_id );
#endif

	if( ( tgt->status & EIDE_STATUS_BSY ) ) {
		atapi_error( tgt, SCS_GOOD, CAM_CMD_TIMEOUT );
		return( CAM_SUCCESS );
	}

	if( ( tgt->status & EIDE_STATUS_ERR ) ) {
		ccb->cam_scsi_status			= SCS_CHECK;

		if( ( cam_ch->cam_status & CAM_AUTOSNS_VALID ) ) {
			cam_ch->cam_status			= CAM_REQ_CMP;
			ccbl						= (CCB_SCSIIO *)ccb->cam_next_ccb;
			ccbl->cam_ch.cam_status		= CAM_AUTOSENSE_FAIL;
			eide_post_ccb( tgt, ccb );
			return( CAM_SUCCESS );
		}

		if( !( cam_ch->cam_flags & CAM_DIS_AUTOSENSE ) ) {
			atapi_setup_rsense( tgt );
			return( CAM_SUCCESS );
		}
		cam_ch->cam_status = CAM_REQ_CMP_ERR;
		eide_post_ccb( tgt, ccb );
		return( CAM_SUCCESS );
	}
	else if( ( tgt->status & EIDE_STATUS_DWF ) ) {
		eide_xlat_status(tgt, pdata->rtype, tgt->status, tgt->error, &key, &asc, &ascq );
		eide_sense(tgt, EIDE_SENSE_FIXED, key, asc, ascq, 0);
		eide_post_ccb( tgt, ccb );
		return( CAM_SUCCESS );
	}
	else {
		// nothing
	}

	if( ( cam_ch->cam_status & CAM_AUTOSNS_VALID ) ) {
		cam_ch->cam_status		= CAM_REQ_CMP;
		ccbl					= (CCB_SCSIIO *)ccb->cam_next_ccb;
		ccbl->cam_ch.cam_status	= CAM_AUTOSNS_VALID | CAM_REQ_CMP_ERR;
		if( ds_atapi_sense( tgt, ccbl ) != CAM_SUCCESS ) {
		}
		memcpy( ccbl->cam_sense_ptr, tgt->ws.buf, ccb->cam_sense_len );
	}
	else {
		cam_ch->cam_status		= CAM_REQ_CMP;
		ccb->cam_scsi_status	= SCS_GOOD;
	}
	eide_post_ccb( tgt, ccb );
	return( CAM_SUCCESS );
}

void atapi_io( EIDE_TARGET *tgt )
{
	CCB_SCSIIO		*ccb;
	ATA_TASKFILE	tf;
	SG_ELEM			*sge;
	SG_ELEM			sge_tmp;
	int				sgc;

	ccb			= tgt->nexus;
	tgt->nfcnp	= atapi_io_cbf;
	sgc			= 0;
	sge			= NULL;

		// create taskfile
	memset( &tf, 0, sizeof( tf ) );
	tf.tflags	= ATA_TF_ATAPI | ATA_TF_IMMEDIATE |
				( ( ccb->cam_ch.cam_flags & CAM_DIR_IN ) ?
				ATA_TF_DIR_IN : ATA_TF_DIR_OUT );
	tf.command = EIDE_CMD_ATAPI_PKT_CMD;
	tf.lbam	= 0x00;
	tf.lbah	= 0x80;

	tf.feature	= ( ccb->cam_dxfer_len && ( tgt->tflags & EIDE_TFLG_USE_BMSTR ) ) ? ATAPI_DMA : 0;
	if( ccb->cam_dxfer_len ) {
		if( ccb->cam_ch.cam_flags & CAM_SCATTER_VALID ) {
			sge = ccb->cam_data.cam_sg_ptr;
			sgc = ccb->cam_sglist_cnt;
		}
		else {
			sge					= &sge_tmp;
			sge->cam_sg_address	= ccb->cam_data.cam_data_ptr;
			sge->cam_sg_count	= ccb->cam_dxfer_len;
			sgc					= 1;
		}
	}

	if( ahci_command( tgt, &tf, ccb->cam_cdb_io.cam_cdb_bytes,
			ccb->cam_cdb_len, sge, sgc, 0 ) ) {
		atapi_error( tgt, SCS_GOOD, CAM_CMD_TIMEOUT );
		return;
	}
}

int atapi_init( EIDE_TARGET *tgt )
{
	return( CAM_SUCCESS );
}

int atapi_dinit( EIDE_TARGET *tgt )
{
	return( CAM_SUCCESS );
}

// This routine initializes an ATAPI device.
int atapi_init_device( EIDE_TARGET *tgt )
{
	return( CAM_SUCCESS );
}

int atapi_parse_identify( EIDE_TARGET *tgt, EIDE_IDENTIFY *ident )
{
	tgt->queue_depth++;			// add one for request sense (dma prd)
//	tgt->drq_type		= ( ident->general_config >> 5 ) & 0x3;
	tgt->device_type	= ( ident->general_config >> 8 ) & 0x1f;
//	tgt->cmd_pkt_size	= ident->general_config & 0x03;
	tgt->tflags			|= EIDE_TFLG_ATAPI;
	
	return( CAM_SUCCESS );
}
