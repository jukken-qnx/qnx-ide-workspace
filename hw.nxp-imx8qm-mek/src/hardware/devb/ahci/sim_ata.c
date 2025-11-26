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

// Module Description:  ATA interface

#include <sim_eide.h>

static uint64_t ata_tf_lba( EIDE_TARGET *tgt, int extended )
{
	ATA_TASKFILE	tf;
	uint64_t		lba;

	ata_fis_to_tf( tgt, &tf );

	if( extended ) {
		lba = tf.lbal;
		lba |= ( (uint64_t)tf.hob_lbal << 24 );
		lba |= ( (uint64_t)tf.lbam << 8 );
		lba |= ( (uint64_t)tf.hob_lbam << 32 );
		lba |= ( (uint64_t)tf.lbah << 16 );
		lba |= ( (uint64_t)tf.hob_lbah << 40 );
	}
	else {
		lba = (uint64_t)tf.lbal;
		lba |= ( (uint64_t)tf.lbam << 8 );
		lba |= ( (uint64_t)tf.lbah << 16 );
		lba |= ( (uint64_t)( tf.device & 0xf ) << 24 );
	}
	return( lba );
}

static uint64_t ata_lba_error( EIDE_TARGET *tgt )
{
	uint64_t		lba;

	lba		= 0;
	
	switch( tgt->cmd ) {
		case EIDE_CMD_READ_SECTORS:
		case EIDE_CMD_READ_MULTIPLE:
		case EIDE_CMD_READ_VER_SECTORS:
		case EIDE_CMD_READ_DMA:
			lba = ata_tf_lba( tgt, CAM_FALSE );
			break;

		case EIDE_CMD_READ_SECTORS_EXT:
		case EIDE_CMD_READ_MULTIPLE_EXT:
		case EIDE_CMD_READ_VER_SECTORS_EXT:
		case EIDE_CMD_READ_DMA_EXT:
			lba = ata_tf_lba( tgt, CAM_TRUE );
			break;

		case EIDE_CMD_FLUSH_CACHE:
			lba = ata_tf_lba( tgt, CAM_FALSE );
			break;

		case EIDE_CMD_FLUSH_CACHE_EXT:
			lba = ata_tf_lba( tgt, CAM_TRUE );
			break;

		default:
			lba = 0;
			break;
	}

	return( lba );
}

static int ata_error( EIDE_TARGET *tgt, int scsi_status, int cam_status )
{
	CCB_SCSIIO		*ccb;
	uint8_t			error;
	uint8_t			status;
	uint64_t		lba;

	ccb		= tgt->nexus;
	error	= mread8( tgt->regs.error );
	status	= mread8( tgt->regs.status );

//	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 4, "%s:  status %x, error %x, cam_status %d", __FUNCTION__, status, error, cam_status );

	if( !( tgt->tflags & EIDE_TFLG_PRESENT ) ) {
		eide_sense( tgt, EIDE_SENSE_FIXED, SK_NOT_RDY, ASC_MEDIA_NOT_PRESENT, 0x00, 0x00 );
		eide_post_ccb( tgt, ccb );
		return( CAM_SUCCESS );
	}

	if( ( status & ( EIDE_STATUS_BSY | EIDE_STATUS_ERR ) ) == EIDE_STATUS_ERR ) {
		lba = ata_lba_error( tgt );
		if( ( ccb->cam_ch.cam_flags & CAM_DIR_OUT ) ) {
			if( ( error & EIDE_ERR_ATA_WP ) ) {
				eide_sense( tgt, EIDE_SENSE_FIXED, SK_DATA_PROT, 0x00, 0x00, 0x00 );
				eide_post_ccb( tgt, ccb );
				return( CAM_SUCCESS );
			}
		}
		if( ( error & ( EIDE_ERR_ATA_UNC | EIDE_ERR_ATA_BBK | EIDE_ERR_ATA_ABRT ) ) ) {
			eide_sense( tgt, EIDE_SENSE_FIXED, SK_MEDIUM, 0x00, 0x00, (uint32_t)lba );
			eide_post_ccb( tgt, ccb );
			return( CAM_SUCCESS );
		}
	}

	return( eide_error( tgt, scsi_status, cam_status ) );
}

int ata_command( EIDE_TARGET *tgt, int cmd, int dev, int feat, int sc,
				int lbal, int lbam, int lbah, paddr64_t data, int dlen,
				int flgs, int (*cbf)(EIDE_TARGET *tgt), int timeo )
{
	SG_ELEM			sge;
	ATA_TASKFILE	tf;

	memset( &tf, 0, sizeof( tf ) );
	tf.tflags			= ATA_TF_ATA | ( cbf ? ATA_TF_IMMEDIATE : ATA_TF_INTR_WAIT ) | flgs;
	tf.feature			= (uint8_t)feat;
	tf.seccnt			= (uint8_t)sc;
	tf.lbal				= (uint8_t)lbal;
	tf.lbam				= (uint8_t)lbam;
	tf.lbah				= (uint8_t)lbah;
	tf.hob_feature		= (uint8_t)(feat >> 8);
	tf.hob_seccnt		= (uint8_t)(sc >> 8);
	tf.hob_lbal			= (uint8_t)(lbal >> 8);
	tf.hob_lbam			= (uint8_t)(lbam >> 8);
	tf.hob_lbah			= (uint8_t)(lbah >> 8);
	tf.device			= (uint8_t)dev;
	tf.command			= (uint8_t)cmd;
	tgt->nfcnp			= cbf;
	sge.cam_sg_count	= dlen;
	sge.cam_sg_address	= data;
	return( ahci_command( tgt, &tf, NULL, 0, &sge, dlen ? 1 : 0, timeo ) );
}

static int ata_rw_cbf( EIDE_TARGET *tgt )
{
	CCB_SCSIIO		*ccb;

	ccb		= tgt->nexus;

#ifdef EIDE_ATA_DEBUG
	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 4, "%s:", __FUNCTION__ );
#endif

	if( ( tgt->status & ( EIDE_STATUS_BSY |
								EIDE_STATUS_ERR | EIDE_STATUS_DRQ ) ) ) {
		ata_error( tgt, SCS_GOOD, CAM_CMD_TIMEOUT );
		return( CAM_SUCCESS );
	}
	ccb->cam_ch.cam_status	= CAM_REQ_CMP;
	ccb->cam_scsi_status	= SCS_GOOD;
	eide_post_ccb( tgt, ccb );
	return( CAM_SUCCESS );
}

static void ata_capacity( EIDE_TARGET *tgt, CCB_SCSIIO *ccb, int action )
{
	READ_CAPACITY	*cp;
	READ_CAPACITY16	*cp16;
	EIDE_IDENTIFY	*ident;
	void			*dptr;
	uint32_t		la;
	uint32_t		lps;

	ident	= &tgt->identify;

	dptr = eide_mmap_cam_data_ptr( ccb );
	if( dptr == MAP_FAILED ) {
		ccb->cam_ch.cam_status	= CAM_REQ_CMP_ERR;
		return;
	}

	ccb->cam_ch.cam_status	= CAM_REQ_CMP;
	ccb->cam_scsi_status	= SCS_GOOD;

	if( action == SAI_READ_CAPACITY_16 ) {
		cp16			= dptr;
		cp16->lba		= ENDIAN_BE64( tgt->geometry.sectors );	// Returned logical block address
		cp16->blk_size	= ENDIAN_BE32( tgt->geometry.sctr_size );

		la	= 0;
		lps	= 0;
		if( IDENT_IS_FIELD_VALID( ident->phys_sctr_size ) ) {
			if( ( ident->phys_sctr_size & IDENT_PSS_MLP ) ) {
				lps	= ident->phys_sctr_size & 0xf;
			}
			if( IDENT_IS_FIELD_VALID( ident->lba_alignment ) ) {
				if( ( ident->lba_alignment & 0x3fff ) ) {
					la = ( 1 << lps ) - ( ident->lba_alignment & 0x3fff );
				}
			}
		}
		cp16->exponents		= lps;
		cp16->tp_lalba[0]	= la >> 8;
		cp16->tp_lalba[1]	= la;
		if( IDENT_MAJOR_VERSION( ident->major_version ) >= 7 ) {
			if( ( ident->data_set_mgnt & IDENT_DSM_TRIM ) ) {
				cp16->tp_lalba[0] |= RD_CAP_TPE;
				if( ( ident->additional_sup & ( IDENT_AS_DRAT | IDENT_AS_RZAT ) ) == ( IDENT_AS_DRAT | IDENT_AS_RZAT ) ) {
					cp16->tp_lalba[0] |= RD_CAP_TPRZ;
				}
			}
		}
	}
	else {
		cp				= dptr;
		if( tgt->geometry.sectors >= RD_CAP_MAX_LBA32 ) {
			cp->lba		= ENDIAN_BE32( RD_CAP_MAX_LBA32 );		// Returned logical block address
		}
		else {
			cp->lba		= ENDIAN_BE32( tgt->geometry.sectors );	// Returned logical block address
		}
		cp->blk_size	= ENDIAN_BE32( tgt->geometry.sctr_size );
	}

	if( ( tgt->tflags & EIDE_TFLG_MEDIA_NOT_PRESENT ) ) {
		eide_sense( tgt, EIDE_SENSE_FIXED, SK_NOT_RDY, ASC_MEDIA_NOT_PRESENT, 0, 0 );
	}

	eide_unmap_cam_data_ptr( ccb );
}

static int ata_std_inquiry( EIDE_TARGET *tgt, CCB_SCSIIO *ccb )
{
	SIM_EIDE_PDATA	*pdata;
	SCSI_INQUIRY	*iptr;

#ifdef EIDE_ATA_DEBUG
	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:", __FUNCTION__ );
#endif

	pdata		= (SIM_EIDE_PDATA *)ccb->cam_sim_priv;
	iptr		= pdata->cdp;

	ccb->cam_ch.cam_status	= CAM_REQ_CMP;
	ccb->cam_scsi_status	= SCS_GOOD;

	memset( iptr, 0, sizeof( *iptr ) );
	iptr->peripheral	= D_DIR_ACC;
	iptr->rmb			= ( tgt->tflags & EIDE_TFLG_REMOVABLE ) ? CAM_TRUE : CAM_FALSE;
	iptr->version		= INQ_VER_SPC3;	// SPC-3
	iptr->adlen			= 32;			// Additional Data Length
	memset( iptr->vend_id, 0x20, 8 );	// Vendor identification
	memcpy( (char *)iptr->prod_rev, (char *)tgt->identify.firmware_revision, 4 );
	memcpy( (char *)iptr->prod_id, (char *)tgt->identify.model_number, 16 );
	return( ccb->cam_ch.cam_status );
}

static int ata_evpd_inquiry( EIDE_TARGET *tgt, CCB_SCSIIO *ccb )
{
	SIM_EIDE_PDATA					*pdata;
	EIDE_IDENTIFY					*ident;
	VPD_HEADER						*vh;
	BLOCK_LIMITS					*bl;
	IDENTIFICATION_DESCRIPTOR		*id;
	BLOCK_DEVICE_CHARACTERISTICS	*bdc;
	uint8_t							*is;
	uint8_t							*vpd;
	uint16_t						lps;

	pdata					= (SIM_EIDE_PDATA *)ccb->cam_sim_priv;
	ident					= &tgt->identify;
	ccb->cam_scsi_status	= SCS_GOOD;
	ccb->cam_ch.cam_status	= CAM_REQ_CMP;

#ifdef EIDE_ATA_DEBUG
	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:", __FUNCTION__ );
#endif

	vpd = pdata->cdp;
	vh = (VPD_HEADER *)vpd;
	id = (IDENTIFICATION_DESCRIPTOR *)(vh + 1);
	is = (uint8_t *)(id + 1);
	bl = (BLOCK_LIMITS *)(vh+1);
	bdc = (BLOCK_DEVICE_CHARACTERISTICS *)(vh+1);
	memset( vpd, 0, ccb->cam_dxfer_len );

	switch( ccb->cam_cdb_io.cam_cdb_bytes[2] ) {
		case INQ_PC_VPD_SUPPORTED: {
			uint8_t		evp_sup[] = { D_DIR_ACC, INQ_PC_VPD_SUPPORTED, 0, 5,
							INQ_PC_VPD_SUPPORTED, INQ_PC_UNIT_SERIAL_NUMBER,
							INQ_PC_DEVICE_IDENTIFICATION, INQ_PC_BLOCK_LIMITS,
							INQ_PC_BLOCK_DEVICE_CHARACTERISTICS };

			if( ccb->cam_dxfer_len < sizeof( evp_sup ) ) {
				eide_sense( tgt, EIDE_SENSE_FIXED, SK_ILLEGAL, ASC_INVALID_FIELD, 0, 0 );
				break;
			}
			memcpy( vpd, evp_sup, sizeof( evp_sup ) );
			break;
		}

		case INQ_PC_UNIT_SERIAL_NUMBER:
			if( ccb->cam_dxfer_len < ( sizeof( *vh ) + 20 ) ) {
				eide_sense( tgt, EIDE_SENSE_FIXED, SK_ILLEGAL, ASC_INVALID_FIELD, 0, 0 );
				break;
			}
			vh->peripheral	= D_DIR_ACC;
			vh->page_code	= INQ_PC_UNIT_SERIAL_NUMBER;
			UNALIGNED_PUT16( vh->page_length, ENDIAN_BE16( 20 ) );
			memcpy( vh + 1, ident->serial_number, 20 );
			break;

		case INQ_PC_DEVICE_IDENTIFICATION:
			if( ( ident->cmd_setfeat_dflt & IDENT_CFD_VALID ) &&
					( ident->cmd_setfeat_dflt & IDENT_CFD_WWN ) ) {
				if( ccb->cam_dxfer_len < ( sizeof( *vh ) + sizeof( *id ) + 8 ) ) {
					eide_sense( tgt, EIDE_SENSE_FIXED, SK_ILLEGAL, ASC_INVALID_FIELD, 0, 0 );
					break;
				}
				vh->peripheral		= D_DIR_ACC;
				vh->page_code		= INQ_PC_DEVICE_IDENTIFICATION;
				UNALIGNED_PUT16( vh->page_length, ENDIAN_BE16( 12 ) );
				id->assoc_idtype	= IDT_NAA;
				id->proto_codeset	= CS_IDENTIFIER_BINARY;
				UNALIGNED_PUT16( id->identifier_length, ENDIAN_BE16( 8 ) );
				memcpy( is, ident->wwn, 8 );
			}
			else {
				if( ccb->cam_dxfer_len >= ( sizeof( *vh ) + sizeof( *id ) + 8 + 40 + 20 ) ) {
					eide_sense( tgt, EIDE_SENSE_FIXED, SK_ILLEGAL, ASC_INVALID_FIELD, 0, 0 );
					break;
				}
				eide_sense( tgt, EIDE_SENSE_FIXED, SK_ILLEGAL, ASC_INVALID_FIELD, 0, 0 );
				vh->peripheral		= D_DIR_ACC;
				vh->page_code		= INQ_PC_DEVICE_IDENTIFICATION;
				UNALIGNED_PUT16( vh->page_length, ENDIAN_BE16( 71 ) );
				id->assoc_idtype	= IDT_T10;
				id->proto_codeset	= CS_IDENTIFIER_ASCII;
				UNALIGNED_PUT16( id->identifier_length, ENDIAN_BE16( 68 ) );
				memcpy( is, "ATA     ", 8 );
				memcpy( is + 8, ident->model_number, 40 );
				memcpy( is + 48, ident->serial_number, 20 );
			}
			break;

		case INQ_PC_BLOCK_LIMITS:
			if( ccb->cam_dxfer_len < ( sizeof( *vh ) + sizeof( *bl ) ) ) {
				eide_sense( tgt, EIDE_SENSE_FIXED, SK_ILLEGAL, ASC_INVALID_FIELD, 0, 0 );
				break;
			}
			vh->peripheral		= D_DIR_ACC;
			vh->page_code		= INQ_PC_BLOCK_LIMITS;
			UNALIGNED_PUT16( vh->page_length, ENDIAN_BE16( 60 ) );

			lps = 1;
			if( IDENT_IS_FIELD_VALID( ident->phys_sctr_size ) ) {
				if( ( ident->phys_sctr_size & IDENT_PSS_MLP ) ) {
					lps	= 1 << ( ident->phys_sctr_size & 0xf );
				}
			}
			UNALIGNED_PUT16( bl->optimal_xfer_len_granularity, ENDIAN_BE16( lps ) );

			if( ( IDENT_MAJOR_VERSION( ident->major_version ) >= 7 ) &&
					( ident->data_set_mgnt & IDENT_DSM_TRIM ) ) {
				UNALIGNED_PUT32( bl->max_unmap_lba_count, ENDIAN_BE32( EIDE_DSMR_MAX_LBA ) );
				UNALIGNED_PUT32( bl->max_unmap_desc_count, ENDIAN_BE32( EIDE_WS_SIZE / 8 ) );
				UNALIGNED_PUT32( bl->optimal_unmap_granularity, ENDIAN_BE32( 1 ) );
			}
			if( ( ident->cmdsets_sup & IDENT_CMDSETS_ADDR48_SUP ) ) {
				UNALIGNED_PUT32( bl->max_xfer_len, ENDIAN_BE32( 0x10000 ) );
			}
			else {
				UNALIGNED_PUT32( bl->max_xfer_len, ENDIAN_BE32( 0x100 ) );
			}
			break;

		case INQ_PC_BLOCK_DEVICE_CHARACTERISTICS:
			if( ccb->cam_dxfer_len < ( sizeof( *vh ) + sizeof( *bdc ) ) ) {
				eide_sense( tgt, EIDE_SENSE_FIXED, SK_ILLEGAL, ASC_INVALID_FIELD, 0, 0 );
				break;
			}
			vh->peripheral				= D_DIR_ACC;
			vh->page_code				= INQ_PC_BLOCK_DEVICE_CHARACTERISTICS;
			UNALIGNED_PUT16( vh->page_length, ENDIAN_BE16( 60 ) );

			if( ( IDENT_MAJOR_VERSION( ident->major_version ) >= 7 ) && ( ident->rotation_rate != 0xffff ) ) {
				UNALIGNED_PUT16( bdc->medium_rotation_rate, ENDIAN_BE16( ident->rotation_rate ) );
			}

			if( ( IDENT_MAJOR_VERSION( ident->major_version ) >= 7 ) && ( ident->nominal_form_factor != 0xffff ) ) {
				bdc->nominal_form_factor = ident->nominal_form_factor;
			}
			break;

		default:
			eide_sense( tgt, EIDE_SENSE_FIXED, SK_ILLEGAL, ASC_INVALID_FIELD, 0, 0 );
			break;
	}

	return( ccb->cam_ch.cam_status );
}

static void ata_inquiry( EIDE_TARGET *tgt, CCB_SCSIIO *ccb )
{
#ifdef EIDE_ATA_DEBUG
	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:", __FUNCTION__ );
#endif

	if( eide_mmap_cam_data_ptr( ccb ) == MAP_FAILED ) {
		ccb->cam_ch.cam_status	= CAM_REQ_CMP_ERR;
		return;
	}

	if( ( ccb->cam_cdb_io.cam_cdb_bytes[1] & INQ_OPT_EVPD ) ) {
		ata_evpd_inquiry( tgt, ccb );
	}
	else {
		ata_std_inquiry( tgt, ccb );
	}

	eide_unmap_cam_data_ptr( ccb );
}

static void ata_test_unit_ready( EIDE_TARGET *tgt, CCB_SCSIIO *ccb )
{
	int				status;

#ifdef EIDE_ATA_DEBUG
	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 4, "%s:", __FUNCTION__ );
#endif

	ccb->cam_scsi_status	= SCS_GOOD;
	ccb->cam_ch.cam_status	= CAM_REQ_CMP;
	status	= mread8( tgt->regs.status );
	if( ( status & EIDE_STATUS_BSY ) ) {
		eide_init_device( tgt, EIDE_INIT_RESET );
		eide_sense( tgt, EIDE_SENSE_FIXED, SK_NOT_RDY, ( tgt->tflags & EIDE_TFLG_REMOVABLE ) ?
						ASC_MEDIA_NOT_PRESENT : ASC_NOT_READY, 0x00, 0x00 );
	}
	else if( !( status & EIDE_STATUS_DRDY ) ) {
		eide_sense( tgt, EIDE_SENSE_FIXED, SK_NOT_RDY, ( tgt->tflags & EIDE_TFLG_REMOVABLE ) ?
						ASC_MEDIA_NOT_PRESENT : ASC_NOT_READY, 0x00, 0x00 );
	}
	else {
		// nothing
	}
}

static void ata_ccb_lba( uint8_t *cdb, uint64_t *lba, uint32_t *nlba )
{
	switch( cdb[0] ) {
		case SC_READ10:
		case SC_WRITE10:
			*lba = ENDIAN_BE32( UNALIGNED_RET32( &cdb[2] ) );
			*nlba = ENDIAN_BE16( UNALIGNED_RET16( &cdb[7] ) );
			break;

		case SC_READ12:
		case SC_WRITE12:
			*lba = ENDIAN_BE32( UNALIGNED_RET32( &cdb[2] ) );
			*nlba = ENDIAN_BE32( UNALIGNED_RET32( &cdb[7] ) );
			break;

		case SC_READ16:
		case SC_WRITE16:
		case SC_WR_SAME16:
			*lba = ENDIAN_BE64( UNALIGNED_RET64( &cdb[2] ) );
			*nlba = ENDIAN_BE32( UNALIGNED_RET32( &cdb[10] ) );
			break;

		default:
			*lba = 0;
			*nlba = 0;
			break;
	}
}

static void ata_rw( EIDE_TARGET *tgt, CCB_SCSIIO *ccb )
{
	uint16_t		sector;
	uint32_t		cylinder;
	int				multi;
	uint32_t		nblks;
	uint64_t		lba;
	ATA_TASKFILE	tf;
	SG_ELEM			*sge;
	SG_ELEM			sge_tmp;
	int				sgc;

	memset( &tf, 0, sizeof( tf ) );

	tgt->nfcnp	= ata_rw_cbf;
	ata_ccb_lba( ccb->cam_cdb_io.cam_cdb_bytes, &lba, &nblks );
	multi		= ( tgt->tflags & EIDE_TFLG_USE_MBLK ) && ( nblks > 1 );
	tf.tflags	= ATA_TF_ATA | ATA_TF_IMMEDIATE;
	tf.tflags	|= ( ( ( ( lba + nblks ) > EIDE_LBA_28BIT_MAX ) || ( nblks > 0x100 ) ) ? ATA_TF_EXP : 0 );
	tf.tflags	|= ( ( ccb->cam_ch.cam_flags & CAM_DIR_IN ) ? ATA_TF_DIR_IN : ATA_TF_DIR_OUT );

	if( ( nblks > 0x100 ) && !( tgt->identify.cmdsets_sup & IDENT_CMDSETS_ADDR48_SUP ) ) {
		eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s: nlba (%d) too large without lba48 support", __FUNCTION__, nblks );
		ata_error( tgt, SCS_GOOD, CAM_PROVIDE_FAIL );
		return;
	}

	if( ( ccb->cam_ch.cam_flags & CAM_SCATTER_VALID ) ) {
		sge = ccb->cam_data.cam_sg_ptr;
		sgc = ccb->cam_sglist_cnt;
	}
	else {
		sge					= &sge_tmp;
		sge->cam_sg_address	= ccb->cam_data.cam_data_ptr;
		sge->cam_sg_count	= ccb->cam_dxfer_len;
		sgc					= 1;
	}

	if( ( tgt->tflags & EIDE_TFLG_USE_LBA ) ) {
		if( ( tf.tflags & ATA_TF_EXP ) ) {
			tf.hob_lbal		= (uint8_t)( ( lba >> 24 ) & 0xffUL );
			tf.hob_lbam		= (uint8_t)( ( lba >> 32 ) & 0xffUL );
			tf.hob_lbah		= (uint8_t)( ( lba >> 40 ) & 0xffUL );
			tf.hob_seccnt	= (uint8_t)( ( nblks >> 8 ) & 0xff );
		}
		else {
			tf.device	= ( ( lba >> 24 ) & 0xf );
		}
		tf.device	|= EIDE_LBA_ADDR;
		tf.lbal		= (uint8_t)(lba & 0xffUL);
		tf.lbam		= (uint8_t)( ( lba >> 8 ) & 0xffUL );
		tf.lbah		= (uint8_t)( ( lba >> 16 ) & 0xffUL );
	}
	else {
	    sector		= ( lba % tgt->geometry.sec_trk ) + 1;
	    cylinder	= lba / tgt->geometry.sec_trk;
	    tf.device	= cylinder % tgt->geometry.heads;
	    cylinder	/= tgt->geometry.heads;
		tf.lbal		= (uint8_t)sector;
		tf.lbam		= (uint8_t)(cylinder & 0xff);
		tf.lbah		= (uint8_t)(cylinder >> 8);
	}

	tf.seccnt		= ( nblks & 0xff );

	if( ( tgt->tflags & EIDE_TFLG_USE_BMSTR ) ) {
		if( ( tf.tflags & ATA_TF_DIR_IN ) ) {
			tf.command = ( tf.tflags & ATA_TF_EXP ) ? EIDE_CMD_READ_DMA_EXT : EIDE_CMD_READ_DMA;
		}
		else {
			tf.command = ( tf.tflags & ATA_TF_EXP ) ? EIDE_CMD_WRITE_DMA_EXT : EIDE_CMD_WRITE_DMA;
		}
	}
	else {
		if( ( tf.tflags & ATA_TF_DIR_OUT ) ) {
			if( ( tf.tflags & ATA_TF_EXP ) ) {
				tf.command = multi ? EIDE_CMD_WRITE_MULTIPLE_EXT : EIDE_CMD_WRITE_SECTORS_EXT;
			}
			else {
				tf.command = multi ? EIDE_CMD_WRITE_MULTIPLE : EIDE_CMD_WRITE_SECTORS;
			}
		}
		else {
			if( ( tf.tflags & ATA_TF_EXP ) ) {
				tf.command = multi ? EIDE_CMD_READ_MULTIPLE_EXT : EIDE_CMD_READ_SECTORS_EXT;
			}
			else {
				tf.command = multi ? EIDE_CMD_READ_MULTIPLE : EIDE_CMD_READ_SECTORS;
			}
		}
	}

	if( ahci_command( tgt, &tf, NULL, 0, sge, sgc, 0 ) ) {
		ata_error( tgt, SCS_GOOD, CAM_CMD_TIMEOUT );
		return;
	}
}

static void ata_mpage_rw_err( EIDE_TARGET *tgt, CCB_SCSIIO *ccb, int op )
{
	SIM_EIDE_PDATA		*pdata;
	MODE_PARM_HEADER10	*mph;

#ifdef EIDE_ATA_DEBUG
	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:", __FUNCTION__ );
#endif
	pdata	= (SIM_EIDE_PDATA *)ccb->cam_sim_priv;
	mph		= pdata->cdp;

	memset( mph, 0, sizeof( *mph ) );
	if( ( tgt->identify.cmdsets_sup & IDENT_CMDSETS_MEDIA_STATUS_SUP ) ) {
		if( ata_command( tgt, EIDE_CMD_GET_MEDIA_STATUS, 0, 0, 0, 0, 0, 0,
					0, 0, 0, NULL, EIDE_DFLT_TIMEOUT ) == CAM_SUCCESS ) {
			if( !( tgt->status & EIDE_STATUS_ERR ) &&
					( tgt->error & EIDE_ERR_ATA_WP ) ) {
				mph->device_specific |= MP_DS_WP;
			}
		}
	}
	ccb->cam_ch.cam_status	= CAM_REQ_CMP;
	ccb->cam_scsi_status	= SCS_GOOD;
}

static int ata_write_cache( EIDE_TARGET *tgt, int op )
{
	int		rstat;

	if( !( tgt->identify.cmdset_sup & IDENT_CMDSET_WRITE_CACHE ) ) {
		return( CAM_FAILURE );
	}

	if( op ) {
		rstat = ata_command( tgt, EIDE_CMD_SET_FEATURE, 0, EIDE_FEAT_EN_WCACHE, 0, 0, 0, 0, 0, 0, 0, NULL, EIDE_DFLT_TIMEOUT );
		if( rstat ) {
			eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  Write Cache Enable failed", __FUNCTION__ );
		}
		else {
			tgt->identify.cmd_feature_enb |= IDENT_CFE_WRITE_CACHE;
		}
	}
	else {

		rstat = ata_command( tgt, EIDE_CMD_SET_FEATURE, 0, EIDE_FEAT_DIS_WCACHE, 0, 0, 0, 0, 0, 0, 0, NULL, EIDE_DFLT_TIMEOUT );
		if( rstat ) {
			eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  Write Cache Disable failed", __FUNCTION__ );
		}
		else {
			tgt->identify.cmd_feature_enb &= ~IDENT_CFE_WRITE_CACHE;
		}
	}

	return( rstat );
}

static void ata_mpage_caching( EIDE_TARGET *tgt, CCB_SCSIIO *ccb, int op )
{
	SIM_EIDE_PDATA		*pdata;
	MPAGE_CACHING		*mpc;
	MODE_PARM_HEADER10	*mph;

#ifdef EIDE_ATA_DEBUG
	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:", __FUNCTION__ );
#endif

	pdata					= (SIM_EIDE_PDATA *)ccb->cam_sim_priv;
	mph						= pdata->cdp;
	mpc						= (MPAGE_CACHING *)(mph + 1 );
	ccb->cam_scsi_status	= SCS_GOOD;
	ccb->cam_ch.cam_status	= CAM_REQ_CMP;

	if( op ) {
		if( ata_write_cache( tgt, mpc->flags & MP_CACHE_WCE ) ) {
			eide_sense( tgt, EIDE_SENSE_FIXED, SK_ILLEGAL, ASC_INVALID_FIELD, 0x00, 0x00 );
		}
	}
	else {
		memset( mph, 0, ccb->cam_dxfer_len );
		mph->data_len[1]	= 26;
		mpc->pc_page		= MP_CACHING;
		mpc->page_length	= 18;
		mpc->flags			= ( tgt->identify.cmd_feature_enb & IDENT_CFE_WRITE_CACHE ) ? MP_CACHE_WCE : 0;
	}
}

static int ata_mode_sense( EIDE_TARGET *tgt, CCB_SCSIIO *ccb )
{
#ifdef EIDE_ATA_DEBUG
	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:", __FUNCTION__ );
#endif

	if( eide_mmap_cam_data_ptr( ccb ) == MAP_FAILED ) {
		return( ccb->cam_ch.cam_status = CAM_REQ_CMP_ERR );
	}

	switch( ccb->cam_cdb_io.cam_cdb_bytes[2] ) {
		case MP_RW_ERR:
			ata_mpage_rw_err( tgt, ccb, 0 );
			break;

		case MP_CACHING:
			ata_mpage_caching( tgt, ccb, 0 );
			break;

		case MP_SMART:
		default:
			eide_sense( tgt, EIDE_SENSE_FIXED, SK_ILLEGAL, ASC_INVALID_FIELD, 0x00, 0x00 );
			break;
	}

	eide_unmap_cam_data_ptr( ccb );

	return( ccb->cam_ch.cam_status );
}

static int ata_mode_select( EIDE_TARGET *tgt, CCB_SCSIIO *ccb )
{
	MPAGE_CACHING		*mp;
	MODE_PARM_HEADER10	*mph;

#ifdef EIDE_ATA_DEBUG
	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:", __FUNCTION__ );
#endif

	mph = eide_mmap_cam_data_ptr( ccb );
	if( mph == MAP_FAILED ) {
		return( ccb->cam_ch.cam_status = CAM_REQ_CMP_ERR );
	}

	mp = (MPAGE_CACHING *)(mph + 1 );

	switch( mp->pc_page ) {
		case MP_CACHING:
			ata_mpage_caching( tgt, ccb, 1 );
			break;

		case MP_SMART:
		default:
			eide_sense( tgt, EIDE_SENSE_FIXED, SK_ILLEGAL, ASC_INVALID_FIELD, 0x00, 0x00 );
			break;
	}

	eide_unmap_cam_data_ptr( ccb );
	return( ccb->cam_ch.cam_status );
}

static int ata_sync_cbf( EIDE_TARGET *tgt )
{
	CCB_SCSIIO		*ccb;

	ccb		= tgt->nexus;

#ifdef EIDE_ATA_DEBUG
	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 4, "%s:", __FUNCTION__ );
#endif

	if( ( tgt->status & EIDE_STATUS_ERR ) ) {
		if( ( tgt->error & EIDE_ERR_ATA_ABRT ) && ( tgt->identify.cmdsets_sup & IDENT_CMDSETS_FLUSH_SUP ) ) {
			eide_sense( tgt, EIDE_SENSE_FIXED, SK_MEDIUM, ASC_WRITE_ERROR, 0x00, ata_lba_error( tgt ) );
		}
		else {
			eide_sense( tgt, EIDE_SENSE_FIXED, SK_ILLEGAL, ASC_INVALID_FIELD, 0x00, 0x00 );
		}
	}
	else {
		ccb->cam_ch.cam_status	= CAM_REQ_CMP;
		ccb->cam_scsi_status	= SCS_GOOD;
	}
	
	eide_post_ccb( tgt, ccb );
	return( CAM_SUCCESS );
}

static int ata_sync( EIDE_TARGET *tgt, CCB_SCSIIO *ccb )
{
	int		cmd;

	cmd = ( tgt->identify.cmdsets_sup & IDENT_CMDSETS_ADDR48_SUP ) ?
				EIDE_CMD_FLUSH_CACHE_EXT : EIDE_CMD_FLUSH_CACHE;
	if( ata_command( tgt, cmd, 0, 0, 0, 0, 0, 0, 0, 0, 0, ata_sync_cbf, EIDE_DFLT_TIMEOUT ) ) {
		eide_sense( tgt, EIDE_SENSE_FIXED, SK_ILLEGAL, ASC_INVALID_FIELD, 0x00, 0x00 );
		return( CAM_REQ_CMP_ERR );
	}
	return( CAM_REQ_INPROG );
}

static void ata_write_same( EIDE_TARGET *tgt, CCB_SCSIIO *ccb )
{
	EIDE_WORKSPACE	*ws;
	CDB				*cdb;
	ATA_TASKFILE	tf;
	SG_ELEM			sge;
	uint64_t		lba;
	uint32_t		nlba;
	uint32_t		tlba;
	uint64_t		*ep;
	uint64_t		entry;
	uint32_t		len;
	uint32_t		ecnt;

	cdb			= cam_cdb( ccb );
	ws			= &tgt->ws;

#ifdef EIDE_ATA_DEBUG
	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s (ptl %d:%d:%"PRIu64")",
		__FUNCTION__, (int)tgt->hba->pathid, ccb->cam_ch.cam_target_id, ccb->cam_ch.cam_target_lun );
#endif

	memset( &tf, 0, sizeof( tf ) );

	ata_ccb_lba( ccb->cam_cdb_io.cam_cdb_bytes, &lba, &tlba );

	tf.tflags	= ATA_TF_ATA | ATA_TF_IMMEDIATE | ATA_TF_EXP | ATA_TF_DIR_OUT;
  	tf.device	= EIDE_LBA_ADDR;
	tf.command	= EIDE_CMD_DATA_SET_MGNT;
	tf.feature	= EIDE_DSM_TRIM;

	if( ( tgt->identify.data_set_mgnt & IDENT_DSM_TRIM ) &&
			( cdb->write_same16.opt & WS_OPT_UNMAP ) ) {
		if( ( tgt->tflags & EIDE_TFLG_USE_BMSTR ) ) {
			for( ecnt = 0, ep = (uint64_t *)ws->buf; tlba; tlba -= nlba, lba += nlba, ecnt++ ) {
				nlba	= min( tlba, EIDE_DSMR_MAX_LBA );
				entry	= lba | ( (uint64_t)nlba << 48 );
				*ep++	= ENDIAN_LE64( entry );
			}

			len = CAM_ALIGN( ecnt * 8, tgt->geometry.sctr_size );
			memset( ws->buf + ecnt * 8, 0, len - ( ecnt * 8 ) ); // zero unused entries

			tf.seccnt		= ( len / tgt->geometry.sctr_size ) & 0xff;
			tf.hob_seccnt	= ( ( len / tgt->geometry.sctr_size ) >> 8 ) & 0xff;

			sge.cam_sg_count		= len;
			sge.cam_sg_address		= ws->mdl[0].paddr;
			tgt->nfcnp				= ata_rw_cbf;

			if( ahci_command( tgt, &tf, NULL, 0, &sge, 1, 0 ) ) {
				ata_error( tgt, SCS_GOOD, CAM_CMD_TIMEOUT );
				return;
			}
			return;
		}
	}

	eide_sense( tgt, EIDE_SENSE_FIXED, SK_ILLEGAL, ASC_INVALID_FIELD, 0x00, 0x00 );

	return;
}

static void ata_unmap( EIDE_TARGET *tgt, CCB_SCSIIO *ccb )
{
	EIDE_WORKSPACE			*ws;
	CDB						*cdb;
	UNMAP_PARM_HEADER		*uph;
	UNMAP_BLOCK_DESCRIPTOR	*ubd;
	ATA_TASKFILE			tf;
	SG_ELEM					sge;
	uint64_t				lba;
	uint32_t				nlba;
	uint64_t				*ep;
	uint64_t				entry;
	uint32_t				len;
	int						ecnt;
	int						ndesc;

	cdb			= cam_cdb( ccb );
	ws			= &tgt->ws;

#ifdef EIDE_ATA_DEBUG
	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s (ptl %d:%d:%"PRIu64")",
		__FUNCTION__, (int)tgt->hba->pathid, ccb->cam_ch.cam_target_id, ccb->cam_ch.cam_target_lun );
#endif

	if( !( tgt->identify.data_set_mgnt & IDENT_DSM_TRIM ) || ( ccb->cam_dxfer_len < ENDIAN_BE16( UNALIGNED_RET16( cdb->unmap.param_length ) ) ) ||
			!( tgt->tflags & EIDE_TFLG_USE_BMSTR ) || ( eide_workspace_init( tgt, EIDE_WS_SIZE ) != CAM_SUCCESS ) ) {
		eide_sense( tgt, EIDE_SENSE_FIXED, SK_ILLEGAL, ASC_INVALID_FIELD, 0, 0 );
		return;
	}

	uph = eide_mmap_cam_data_ptr( ccb );
	if( uph == MAP_FAILED ) {
		ccb->cam_ch.cam_status	= CAM_REQ_CMP_ERR;
		return;
	}

	ubd		= (UNMAP_BLOCK_DESCRIPTOR *)(uph + 1);
	ndesc	= ENDIAN_BE16( UNALIGNED_RET16( uph->unmap_block_desc_length ) ) / sizeof( UNMAP_BLOCK_DESCRIPTOR );

	if( ndesc > EIDE_DSMR_MAX_RNG ) {
		eide_sense( tgt, EIDE_SENSE_FIXED, SK_ILLEGAL, ASC_INVALID_FIELD, 0, 0 );
		eide_unmap_cam_data_ptr( ccb );
		return;
	}

	if( ndesc ) {
		for( ecnt = 0, ep = (uint64_t *)ws->buf; ndesc; ndesc--, ecnt++, ubd++ ) {
			lba		= ENDIAN_BE64( UNALIGNED_RET64( ubd->unmap_lba ) );
			nlba	= ENDIAN_BE32( UNALIGNED_RET32( ubd->unmap_nlba ) );
			if( nlba > EIDE_DSMR_MAX_LBA ) {
				eide_sense( tgt, EIDE_SENSE_FIXED, SK_ILLEGAL, ASC_INVALID_FIELD, 0, 0 );
				eide_unmap_cam_data_ptr( ccb );
				return;
			}
			entry	= lba | ( (uint64_t)nlba << 48 );
			*ep++	= ENDIAN_LE64( entry );
		}

		len = CAM_ALIGN( ecnt * 8, tgt->geometry.sctr_size );
		memset( ws->buf + ecnt * 8, 0, len - ( ecnt * 8 ) ); // zero unused entries

		sge.cam_sg_count		= len;
		sge.cam_sg_address		= ws->mdl[0].paddr;
		tgt->nfcnp				= ata_rw_cbf;

		memset( &tf, 0, sizeof( tf ) );
		tf.tflags		= ATA_TF_ATA | ATA_TF_IMMEDIATE | ATA_TF_EXP | ATA_TF_DIR_OUT;
	  	tf.device		= EIDE_LBA_ADDR;
		tf.command		= EIDE_CMD_DATA_SET_MGNT;
		tf.feature		= EIDE_DSM_TRIM;
		tf.seccnt		= ( len / tgt->geometry.sctr_size ) & 0xff;
		tf.hob_seccnt	= ( ( len / tgt->geometry.sctr_size ) >> 8 ) & 0xff;

		if( ahci_command( tgt, &tf, NULL, 0, &sge, 1, 0 ) == CAM_SUCCESS ) {
			return;
		}
		eide_unmap_cam_data_ptr( ccb );
		ata_error( tgt, SCS_GOOD, CAM_CMD_TIMEOUT );
		return;
	}

	ccb->cam_ch.cam_status	= CAM_REQ_CMP;
	eide_unmap_cam_data_ptr( ccb );
}

static void ata_service_action( EIDE_TARGET *tgt, CCB_SCSIIO *ccb )
{
	int				action;

	action	= ccb->cam_cdb_io.cam_cdb_bytes[1] & SAI_SERVICE_ACTION_MSK;

#ifdef EIDE_ATA_DEBUG
	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s (ptl %d:%d:%"PRIu64") action %x",
		__FUNCTION__, (int)tgt->hba->pathid, ccb->cam_ch.cam_target_id, ccb->cam_ch.cam_target_lun, action );
#endif

	switch( action ) {
		case SAI_READ_CAPACITY_16:
			ata_capacity( tgt, ccb, action );
			break;

		default:
			eide_sense( tgt, EIDE_SENSE_FIXED, SK_ILLEGAL, ASC_INVALID_FIELD, 0x00, 0x00 );
			break;
	}

	return;
}

void ata_io( EIDE_TARGET *tgt )
{
	CCB_SCSIIO		*ccb;
	int				cmd;

	ccb		= tgt->nexus;
	cmd		= ccb->cam_cdb_io.cam_cdb_bytes[0];

#ifdef EIDE_ATA_DEBUG
	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:  flgs %x, port %d, cmd %x", __FUNCTION__, tgt->tflags, tgt->port, cmd );
#endif

	if( ( tgt->tflags & EIDE_TFLG_APM_SLEEP ) ) {
		switch( cmd ) {
			case SC_INQUIRY:
			case SC_SPINDLE:
			case SC_RD_CAP:
				break;

			default:
				// should return SK_NOT_RDY, but it causes the CAM
				// layer to issue a start unit.  side effect is that
				// a sc_spindle (sleep) followed by close (SC_SYNC)
				// would wake up the drive.
				eide_sense( tgt, EIDE_SENSE_FIXED, SK_CMD_ABORT, 0, 0x00, 0x00 );
				eide_post_ccb( tgt, ccb );
				return;
		}
	}

	switch( cmd ) {
		case SC_UNIT_RDY:
			ata_test_unit_ready( tgt, ccb );
			break;

		case SC_INQUIRY:
			ata_inquiry( tgt, ccb );
			break;

		case SC_RD_CAP:
			ata_capacity( tgt, ccb, 0 );
			break;

		case SC_READ10:
		case SC_WRITE10:
		case SC_READ12:
		case SC_WRITE12:
		case SC_READ16:
		case SC_WRITE16:
			ata_rw( tgt, ccb );
			return;

		case SC_SYNC:
			ata_sync( tgt, ccb );
			break;

		case SC_UNMAP:
			ata_unmap( tgt, ccb );
			break;

		case SC_MSELECT10:
			ata_mode_select( tgt, ccb );
			break;

		case SC_MSENSE10:
			ata_mode_sense( tgt, ccb );
			break;

		case SC_WR_SAME16:
			ata_write_same( tgt, ccb );
			break;

		case SC_SERVICE_ACTION_IN16:
			ata_service_action( tgt, ccb );
			break;

		default:
			eide_sense( tgt, EIDE_SENSE_FIXED, SK_ILLEGAL, ASC_INVALID_FIELD, 0x00, 0x00 );
			break;
	}

	if( ( ccb->cam_ch.cam_status != CAM_REQ_INPROG ) && tgt->nexus ) {
		eide_post_ccb( tgt, ccb );
	}
}

int ata_init_device( EIDE_TARGET *tgt )
{
	ATA_TASKFILE	tf;
	int				rstat;

	rstat	= CAM_SUCCESS;

		// spinup drive
	if( ( tgt->tflags & EIDE_TFLG_SFR_SPINUP ) ) {
		eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 2, "%s:  STANDBY SPINUP: ", __FUNCTION__ );
		rstat = ata_command( tgt, EIDE_CMD_SET_FEATURE, 0, EIDE_FEAT_STANDBY_SPINUP, 0, 0, 0, 0, 0, 0, 0, NULL, 3 * 60 );
		if( rstat ) {
			eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1,
				"%s:  STANDBY SPINUP failed: status %x, error %x", __FUNCTION__,
				mread8( tgt->regs.status ), mread8( tgt->regs.error ) );
		}
		else {
			if( ( tgt->status & EIDE_STATUS_ERR ) ) {
				tgt->tflags |= EIDE_TFLG_APM_SLEEP;
			}
			else {
				tgt->tflags &= ~EIDE_TFLG_SFR_SPINUP;
			}
		}
	}

	if( !rstat && !( tgt->tflags & EIDE_TFLG_USE_LBA ) ) {
		rstat = ata_command( tgt, EIDE_CMD_INIT_DRV_PARMS, tgt->geometry.heads - 1, 0, tgt->geometry.sec_trk, 0, 0, 0, 0, 0, 0, NULL, EIDE_DFLT_TIMEOUT );
		if( rstat ) {
			eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  INIT_ DRV_PARMS failure port %d, status %x, error %x", __FUNCTION__, tgt->port, mread8( tgt->regs.status ), mread8( tgt->regs.error ) );
		}
		rstat = ata_command( tgt, EIDE_CMD_RECALIBRATE, 0, 0, 1, 0, 0, 0, 0, 0, 0, NULL, 15 );
		if( rstat ) {
			eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  RECALIBRATE failure port %d, status %x, error %x", __FUNCTION__, tgt->port, mread8( tgt->regs.status ), mread8( tgt->regs.error ) );
		}
	}

	if( ( tgt->tflags & EIDE_TFLG_USE_MBLK ) ) {			// set multi block
		if( ata_command( tgt, EIDE_CMD_SET_MULTIPLE_MODE, 0, 0, tgt->rw_multiple,
				0, 0, 0, 0, 0, 0, NULL, EIDE_DFLT_TIMEOUT ) ) {
			tgt->tflags &= ~EIDE_TFLG_USE_MBLK;
			eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  set multi failure port %d, status %x, error %x", __FUNCTION__, tgt->port, mread8( tgt->regs.status ), mread8( tgt->regs.error ) );
		}
	}

	// smart
	if( !rstat && ( tgt->identify.cmdset_sup & IDENT_CMDSET_SMART ) && ( tgt->tflags & EIDE_TFLG_SMART ) ) {
		rstat = ata_command( tgt, EIDE_CMD_SMART, 0, EIDE_SMART_ENABLE_OPERATIONS, 0, 0, EIDE_SMART_LBA_MID_SIG, EIDE_SMART_LBA_HI_SIG, 0, 0, 0, NULL, EIDE_DFLT_TIMEOUT );
		if( rstat == CAM_SUCCESS ) {
			rstat = ata_command( tgt, EIDE_CMD_SMART, 0, EIDE_SMART_STATUS, 0, 0, EIDE_SMART_LBA_MID_SIG, EIDE_SMART_LBA_HI_SIG, 0, 0, 0, NULL, EIDE_DFLT_TIMEOUT );
			if( rstat == CAM_SUCCESS ) {
				ata_fis_to_tf( tgt, &tf );
				if( ( tf.lbam == 0xf4 ) && ( tf.lbah == 0x2c ) ) {
					eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  SMART STATUS tid %d, indicates impending degrading or fault condition", __FUNCTION__, tgt->port );
				}
			}
		}
	}

	// wcache=on/off
	if( !rstat && ( tgt->identify.cmdset_sup & IDENT_CMDSET_WRITE_CACHE ) ) {
		if( ( tgt->tflags & EIDE_TFLG_WRITE_CACHE_ON ) ) {
			rstat = ata_command( tgt, EIDE_CMD_SET_FEATURE, 0, EIDE_FEAT_EN_WCACHE, 0, 0, 0, 0, 0, 0, 0, NULL, EIDE_DFLT_TIMEOUT );
			if( rstat ) {
				eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  Write Cache enable failed", __FUNCTION__ );
			}
			eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:  Write Cache enable", __FUNCTION__ );
		}
		else if( ( tgt->tflags & EIDE_TFLG_WRITE_CACHE_OFF ) ) {
			rstat = ata_command( tgt, EIDE_CMD_SET_FEATURE, 0, EIDE_FEAT_DIS_WCACHE, 0, 0, 0, 0, 0, 0, 0, NULL, EIDE_DFLT_TIMEOUT );
			if( rstat ) {
				eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  Write Cache disable failed", __FUNCTION__ );
			}
			eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:  Write Cache disable", __FUNCTION__ );
		}
		else {
			// If 'wcache' parameter is not used as driver parameter read default enabled values
			if( ( tgt->identify.cmd_feature_enb & IDENT_CFE_WRITE_CACHE ) ) {
				eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:  Write Cache enabled", __FUNCTION__ );
			}
			else {
				eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:  Write Cache disabled", __FUNCTION__ );
			}
		}
	}

	// rahead=on/off
	if( !rstat && ( tgt->tflags & EIDE_TFLG_READ_AHEAD_ON ) ) {
		rstat = ata_command( tgt, EIDE_CMD_SET_FEATURE, 0, EIDE_FEAT_EN_READ_AHEAD, 0, 0, 0, 0, 0, 0, 0, NULL, EIDE_DFLT_TIMEOUT );
		if( rstat ) {
			eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  Read Ahead enable failed", __FUNCTION__ );
		}
		eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:  Read Ahead enable", __FUNCTION__ );
	}
	else if( !rstat && ( tgt->tflags & EIDE_TFLG_READ_AHEAD_OFF ) ) {
		rstat = ata_command( tgt, EIDE_CMD_SET_FEATURE, 0, EIDE_FEAT_DIS_READ_AHEAD, 0, 0, 0, 0, 0, 0, 0, NULL, EIDE_DFLT_TIMEOUT );
		if( rstat ) {
			eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  Read Ahead disable failed", __FUNCTION__ );
		}
		eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:  Read Ahead disable", __FUNCTION__ );
	}
	else {
		// If 'rahead' parameter is not used as driver parameter read default enabled values
		if( ( tgt->identify.cmd_feature_enb & IDENT_CFE_LOOK_AHEAD ) ) {
			eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:  Read Ahead enabled", __FUNCTION__ );
		}
		else {
			eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:  Read Ahead disabled", __FUNCTION__ );
		}
	}

	if( !rstat ) {
		rstat = ds_ata_init_device( tgt );
	}

	return( rstat );
}

int ata_init( EIDE_TARGET *tgt )
{
	return( CAM_SUCCESS );
}

int ata_dinit( EIDE_TARGET *tgt )
{
	if( tgt->ws.buf ) {
		munmap( tgt->ws.buf, tgt->ws.sz );
		tgt->ws.buf = NULL;
	}

	if( ( tgt->tflags & EIDE_TFLG_PRESENT ) && ( tgt->tflags & EIDE_TFLG_ATA ) ) {
		if( ds_ata_dinit_device( tgt ) != CAM_SUCCESS ) {
		}
		if( ( tgt->tflags & EIDE_TFLG_PWRDOWN ) && !( tgt->tflags & EIDE_TFLG_CF ) ) {
			ata_command( tgt, EIDE_CMD_SLEEP, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, EIDE_DFLT_TIMEOUT );
		}
	}

	return( CAM_SUCCESS );
}

int ata_parse_identify( EIDE_TARGET *tgt, EIDE_IDENTIFY *ident )
{
	uint32_t		multi;
	uint32_t		override;
	uint32_t		usect;
	uint32_t		dflt_chs;
	uint32_t		cur_chs;
	uint32_t		heads;
	uint32_t		sec_trk;
	uint32_t		cylinders;
	uint64_t		lba48;

	lba48		= 0;
	override	= 0;

		// default CHS translation
	dflt_chs = ident->dflt_logical_heads * ident->dflt_logical_sec_trk *
				ident->dflt_logical_cylinders;

		// current CHS translation
	cur_chs = ident->cur_logical_heads * ident->cur_logical_sec_trk *
				ident->cur_logical_cylinders;

		// user addressable sectors
	usect = ident->usectors_low | ( ident->usectors_hi << 16 );

		// knock down addr48 support if disabled via cmdline
	if( !( tgt->tflags & EIDE_TFLG_USE_LBA48 ) ) {
		tgt->identify.cmdsets_sup &= ~IDENT_CMDSETS_ADDR48_SUP;
	}

		// check for support and not disabled via cmdline
	if( ( ident->cmdsets_sup & IDENT_CMDSETS_ADDR48_SUP ) ) {
		lba48 = (uint64_t)ident->lba_max0 | ( (uint64_t)ident->lba_max1 << 16 ) |
				 ( (uint64_t)ident->lba_max2 << 32 ) | ( (uint64_t)ident->lba_max3 << 48 );
	}

	if( cur_chs && ( ident->field_validity & IDENT_FVALID_54_58 ) ) {
		heads		= ident->cur_logical_heads;
		sec_trk		= ident->cur_logical_sec_trk;
		cylinders	= ident->cur_logical_cylinders;
	}
	else {
		if( dflt_chs && ( dflt_chs > IDENT_MAX_CHS_SECTORS ) ) {
			eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  Default CHS translation invalid: port %d, heads %d, sec_trk %d cyl %d",
				__FUNCTION__, tgt->port, ident->dflt_logical_heads, ident->dflt_logical_sec_trk, ident->dflt_logical_cylinders );
			return( CAM_FAILURE );
		}
		heads		= ident->dflt_logical_heads;
		sec_trk		= ident->dflt_logical_sec_trk;
		cylinders	= ident->dflt_logical_cylinders;
	}

	if( !tgt->geometry.heads ) {			// check for command line override
		tgt->geometry.heads		= heads;
		tgt->geometry.sec_trk	= sec_trk;
		tgt->geometry.cylinders	= cylinders;
	}
	else {
		override	= 1;
		heads = tgt->geometry.heads;
		sec_trk = tgt->geometry.sec_trk;
		cylinders = tgt->geometry.cylinders;
	}		
	tgt->geometry.sectors = heads * sec_trk * cylinders;

		// user spec'd CHS mode, but device doesn't support it
	if( !( tgt->tflags & EIDE_TFLG_USE_LBA ) && dflt_chs ) {
		eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  Device doesn't support CHS translation:  port %d", __FUNCTION__, tgt->port );
		return( CAM_FAILURE );
	}

		// device doesn't support LBA, use CHS
	if( !( ident->capabilities & IDENT_CAP_LBA_SUP ) ) {
		tgt->tflags &= ~EIDE_TFLG_USE_LBA;
	}
	else if( ( tgt->tflags & EIDE_TFLG_USE_LBA ) && !override ) {
		if( !usect ) {
			eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  Invalid user addressable sectors:  port %d, usect %d", __FUNCTION__, tgt->port, usect );
		}
		else if( lba48 ) {
			tgt->geometry.sectors = lba48;
		}
		else {
			tgt->geometry.sectors = usect;
		}
	}
	else {
		// nothing
	}

	tgt->geometry.sectors--;	// set to last addressable address (SCSI)
	tgt->geometry.sctr_size = 512;

		// check for logical sector longer than 256 words ie > 512
	if( IDENT_IS_FIELD_VALID( ident->phys_sctr_size ) ) {
		if( ( ident->phys_sctr_size & IDENT_PSS_LSL ) ) {
			tgt->geometry.sctr_size = ( ( ident->word_per_logical_sctr1 << 16 ) | ident->word_per_logical_sctr0 ) * 2;
		}
	}
		
	if( ( tgt->tflags & EIDE_TFLG_USE_MBLK ) ) {
		multi = ident->rw_multiple & 0xff;
		tgt->rw_multiple = tgt->rw_multiple ? min( tgt->rw_multiple, multi ) : multi;
		if( tgt->rw_multiple <= 1 ) {
			tgt->tflags &= ~EIDE_TFLG_USE_MBLK;
			tgt->rw_multiple = 1;
		}
	}

	if( ( ident->general_config == IDENT_GC_CF_PCCARD_MODE ) || ( ident->general_config == IDENT_GC_CF_TRUE_IDE_MODE ) ) {
		tgt->tflags |= EIDE_TFLG_CF;
	}

	if( ( ident->cmd_setfeat_dflt & IDENT_CFD_VALID ) &&
			( ident->cmd_feature_enb2 & IDENT_CFE_SFR_SPINUP ) &&
			ident->specific_config == IDENT_SC_SFR_SPINUP_CMPLT ) {
		tgt->tflags |= EIDE_TFLG_SFR_SPINUP | EIDE_TFLG_APM_SLEEP;
	}

	tgt->tflags |= EIDE_TFLG_ATA;
	return( CAM_SUCCESS );
}
