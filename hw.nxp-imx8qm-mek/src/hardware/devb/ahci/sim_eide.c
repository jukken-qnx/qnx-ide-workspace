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

// Module Description:  eide to cam interface

#include <sim_eide.h>

// globals
EIDE_CTRL eide_ctrl;

// The main routine for the SIM driver
int main( int argc, char *argv[] )
{
	static const MODULE_ENTRY sim_module = {
		.name	= "ahci",
		.args	= &eide_sim_args,
		.attach	= &eide_sim_attach,
		.detach	= &eide_sim_detach
	};
	int				*version;

	memset( &eide_ctrl, 0, sizeof( EIDE_CTRL ) );

	TAILQ_INIT( &eide_ctrl.hlist );
	eide_ctrl.pci_status	= EFAULT;
	eide_ctrl.gflags		= EIDE_GFLG_BMSTR;
	eide_ctrl.priority		= EIDE_SCHED_PRIORITY;
	eide_ctrl.pagesize		= (uint32_t)sysconf( _SC_PAGESIZE );

	if( eide_ctrl.pagesize == -1 ) {
		eide_ctrl.pagesize = SYSPAGE_ENTRY(system_private)->pagesize;
	}

	version = dlsym( RTLD_DEFAULT, "cam_version" );
	eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s cam ver %d sim %d.%02d%c (%s %s)", CAM_STRINGIZE(__DEVB_NAME__),
		version ? *version : 0, SIM_EIDE_VERSION / 100, SIM_EIDE_VERSION % 100, SIM_EIDE_LETTER,
		__DATE__, __TIME__ );

	return( cam_configure( &sim_module, 1, argc, argv ) );
}

ssize_t __attribute__((__format__(__printf__, 5, 6))) eide_slogf( EIDE_TARGET *tgt, int opcode, int severity, int vlevel, const char *fmt, ... )
{
	ssize_t		ret;
	va_list		arglist;
	int			verbosity;

	ret			= 0;
	verbosity	= eide_ctrl.verbosity;

	if( tgt ) {
		verbosity = tgt->verbosity ? tgt->verbosity : tgt->hba->verbosity;
	}

	if( verbosity > 5 ) {
		va_start( arglist, fmt );
		vfprintf( stderr, fmt, arglist );
		va_end( arglist );
		fprintf( stderr, "\n" );
	}

	if( ( vlevel <= 4 ) || ( verbosity >= vlevel ) ) {
		va_start( arglist, fmt );
		ret = vslogf( opcode, severity, fmt, arglist );
		va_end( arglist );
	}
	return( ret );
}

int eide_sense( EIDE_TARGET *tgt, int sflgs, int sense, int asc, int ascq, uint32_t info )
{
	EIDE_REGS				*regs;
	SCSI_SENSE				*sf;
	SCSI_SENSE_DESCRIPTOR	*sd;
	ATA_STATUS_DESCRIPTOR	*asd;
	ATA_TASKFILE			tf;
	CCB_SCSIIO				*ccb;

#ifdef EIDE_DEBUG
	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:", __FUNCTION__ );
#endif

	regs	= &tgt->regs;
	ccb		= tgt->nexus;
	sf		= (SCSI_SENSE *)ccb->cam_sense_ptr;
	sd		= (SCSI_SENSE_DESCRIPTOR *)ccb->cam_sense_ptr;
	asd		= (ATA_STATUS_DESCRIPTOR *)(sd + 1);

	ccb->cam_ch.cam_status	= CAM_REQ_CMP_ERR;
	ccb->cam_scsi_status	= SCS_CHECK;

	if( sf == NULL ) {
		return( ccb->cam_ch.cam_status );
	}

	memset( sf, 0, ccb->cam_sense_len );
	if( ( sflgs & EIDE_SENSE_DESC ) ) {
		if( ccb->cam_sense_len < ( sizeof( *sd ) + sizeof( *asd ) ) ) {
			return( ccb->cam_ch.cam_status );
		}
		ccb->cam_ch.cam_status	|= CAM_AUTOSNS_VALID;
		sd->error				= SENSE_ERROR | SENSE_DATA_FMT_DESCRIPTOR;	// Error code
		sd->sense				= (uchar_t)sense;	// Sense key
		sd->asc					= (uchar_t)asc;		// Additional sense code (Invalid field in CDB)
		sd->ascq				= (uchar_t)ascq;		// Additional sense code qualifier
		sd->asl					= sizeof( *asd );	// Additional sense length

		asd->descriptor_type	= SENSE_DTYPE_ATA;
		asd->descriptor_len		= ATA_SD_DLEN;
		asd->status				= mread8( regs->status );
		asd->error				= mread8( regs->error );
		asd->device				= EIDE_SELECT_DRIVE( 0 );

		ata_fis_to_tf( tgt, &tf );
		if( ( sflgs & EIDE_SENSE_EXTEND ) ) {
			asd->flags			= ATA_SD_FLG_EXTEND;
			asd->sector_count	= tf.seccnt;
			asd->esector_count	= tf.hob_seccnt;
			asd->lba_low		= tf.lbal;
			asd->elba_low		= tf.hob_lbal;
			asd->lba_mid		= tf.lbam;
			asd->elba_mid		= tf.hob_lbam;
			asd->lba_high		= tf.lbah;
			asd->elba_high		= tf.hob_lbah;
		}
		else {
			asd->sector_count	= tf.seccnt;
			asd->lba_low		= tf.lbal;
			asd->lba_mid		= tf.lbam;
			asd->lba_high		= tf.lbah;
		}
	}
	else {
        void    *p_sfinfo;
		if( ccb->cam_sense_len < sizeof( *sf ) ) {
			return( ccb->cam_ch.cam_status );
		}
		ccb->cam_ch.cam_status	|= CAM_AUTOSNS_VALID;
		sf->error				= SENSE_ERROR;	// Error code
		sf->sense				= (uchar_t)sense;		// Sense key
		sf->asc					= (uchar_t)asc;			// Additional sense code (Invalid field in CDB)
		sf->ascq				= (uchar_t)ascq;			// Additional sense code qualifier
		p_sfinfo = sf->info;
		UNALIGNED_PUT32( p_sfinfo, ENDIAN_BE32( info ) );
	}
	return( ccb->cam_ch.cam_status );
}

int eide_unmap_cam_data_ptr( CCB_SCSIIO *ccb )
{
	SIM_EIDE_PDATA	*pdata;
	int				status;

	pdata			= (SIM_EIDE_PDATA *)ccb->cam_sim_priv;
	status			= ( pdata->flags & EIDE_PFLG_CDP ) ? munmap( pdata->cdp, ccb->cam_dxfer_len ) : EOK;
	pdata->flags	&= ~EIDE_PFLG_CDP;
	pdata->cdp		= NULL;

	return( status );
}

void *eide_mmap_cam_data_ptr( CCB_SCSIIO *ccb )
{
	SIM_EIDE_PDATA	*pdata;
	void			*cdp;
	int				prot;

	pdata	= (SIM_EIDE_PDATA *)ccb->cam_sim_priv;

	if( pdata->cdp ) {
		return( pdata->cdp );
	}

	cdp = xpt_ptov( ccb->cam_data.cam_data_ptr, ccb->cam_req_map );
	if( cdp != MAP_FAILED ) {
		return( pdata->cdp = cdp );
	}

	prot	= xpt_smart_cache() ? ( PROT_READ | PROT_WRITE ) : ( PROT_READ | PROT_WRITE | PROT_NOCACHE );

	cdp = mmap( NULL, ccb->cam_dxfer_len, prot, MAP_PHYS | MAP_SHARED, NOFD, ccb->cam_data.cam_data_ptr );
	if( cdp != MAP_FAILED ) {
		pdata->flags |= EIDE_PFLG_CDP;
		pdata->cdp = cdp;
	}
	return( cdp );
}

void *eide_alloc( size_t size )
{
	void	*addr;

#if ( defined( _NTO_CAM_VERSION ) && ( _NTO_CAM_VERSION ) )
	addr = xpt_alloc( XPT_ALLOC_CONTIG | XPT_ALLOC_NOCACHE, size, NULL );
#else
	addr = mmap( NULL, size, PROT_READ | PROT_WRITE | PROT_NOCACHE,
						MAP_ANON | MAP_PHYS | MAP_PRIVATE | MAP_NOX64K, NOFD, 0 );
#endif
	return( addr );
}

int eide_free( void *addr, size_t sz )
{
#if ( defined( _NTO_CAM_VERSION ) && ( _NTO_CAM_VERSION ) )
	return( xpt_free( addr, 512 ) );
#else
	return( munmap( addr, 512 ) );
#endif
}

static void eide_strip_spaces( char *src, char *dst, int len )
{
	char	pchar;

		// remove leading spaces
	for( ; len && ( *src == ' ' ); len-- ) {
		src++;
	}

	for( pchar = 0, *dst = '\0'; len; len--, src++, dst++ ) {
		if( *src == '\0' ) {
			break;
		}
		if( !isascii( *src ) ) {
			continue;
		}
		if( ( *src == ' ' ) && ( pchar == ' ' ) ) {
			dst--;
			break;
		}
		*dst = *src;
		pchar = *dst;
	}
	*dst = '\0';
}

int eide_free_hba( SIM_HBA *hba )
{
	SIM_EIDE_EXT	*ext;

	ext = (SIM_EIDE_EXT *)hba->ext;
	TAILQ_REMOVE( &eide_ctrl.hlist, hba, hlink );
	eide_ctrl.nhba--;
	free( ext );
	free( hba );
	return( CAM_SUCCESS );
}

// This fuction is called when the driver is terminating.  It is provided
// to perform any necessary cleanup before exiting.
int eide_sim_idetach( SIM_HBA *hba )
{
	SIM_EIDE_EXT	*ext;
	EIDE_TARGET		*tgt;
	int				port;
	pci_err_t		pci_err;

	ext		= (SIM_EIDE_EXT *)hba->ext;

	for( port = 0; port < EIDE_MAX_TARGETS; port++ ) {
		tgt		= &ext->targets[port];

		ata_dinit( tgt );
	}

	ahci_dinit( hba );

	if( hba->iid != -1 ) {
		InterruptDetach( hba->iid );
	}

	if( hba->tid != -1 ) {
		pthread_cancel( hba->tid );		// drop a signal on our pulse handling thread
	}

	if( hba->coid != -1 ) {
		ConnectDetach( hba->coid );
	}

	if( hba->chid != -1 ) {
		ChannelDestroy( hba->chid );
	}

	if( hba->simq ) {
		simq_dinit( hba->simq );
	}

	eide_xpt_device_notify( hba, CAM_FALSE );

	if( ext->pci.dev_hdl ) {
		pci_err = pci_device_detach( ext->pci.dev_hdl );
		if( pci_err != PCI_ERR_OK ) {
			eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1,
				"%s: Failure to detach device: %s", __FUNCTION__, pci_strerror( pci_err ) );
		}
	}

	eide_free_hba( hba );
	return( CAM_SUCCESS );
}

int eide_dump_regs( EIDE_TARGET *tgt )
{
	EIDE_REGS		*regs;
	ATA_TASKFILE	tf;

	regs	= &tgt->regs;

	ata_fis_to_tf( tgt, &tf );

	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 4, "%s: port %d, error %x, status %x, seccnt %x, secno %x, cyllo %x, cylhi %x",
		__FUNCTION__, tgt->port, mread8( regs->error ), mread8( regs->status ), tf.seccnt, tf.lbal, tf.lbam, tf.lbah );

	return( CAM_SUCCESS );
}

// busy wait on a register condition
int eide_waitmask( EIDE_TARGET *tgt, uint32_t mask, uint32_t val, uint32_t usec )
{
	EIDE_REGS		*regs;
	int				cnt;
	int				rstat;
	uint8_t			status;
	uintptr_t		sreg;
	uint32_t		iter;

	regs	= &tgt->regs;
	rstat	= CAM_FAILURE;
	status	= CAM_SUCCESS;
	sreg	= regs->status;

//	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s: usec %d, cnt %d, mask %x, val %x, status %x, nstatus %x", __FUNCTION__, usec, min( usec, 1000 ), mask, val, tgt->status, mread8( sreg ) );

		// fast poll for 1ms - 1us intervals
	for( cnt = min( usec, 1000 ); cnt; cnt-- ) {
		status = mread8( sreg );
		if( ( status & mask ) == val ) {
			rstat = CAM_SUCCESS;
			break;
		}
		if( status == 0xff ) {
			rstat = CAM_FAILURE;
			break;
		}
		nanospin_ns( 1000L );
	}

	if( ( usec > 1000 ) && rstat ) {
		iter	= usec / 1000L;
		for( cnt = iter; cnt; cnt-- ) {
			status = mread8( sreg );
			if( ( status & mask ) == val ) {
				rstat = CAM_SUCCESS;
				break;
			}
			if( ( status & ( EIDE_STATUS_BSY | EIDE_STATUS_ERR ) ) == EIDE_STATUS_ERR ) {
				break;
			}
			if( status == 0xff ) {
				rstat = CAM_FAILURE;
				break;
			}
			delay( 1 );
		}
	}

	tgt->status	= status;
	tgt->error	= ( status & EIDE_STATUS_ERR ) ? mread8( regs->error ) : 0;

	if( !cnt ) {
		eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s: mask %x, val %x, status %x, nstatus %x", __FUNCTION__, mask, val, tgt->status, mread8( sreg ) );
	}
	return( rstat );
}

// Wait for some register condition
int eide_reg_wait( EIDE_TARGET *tgt, uintptr_t port, uint32_t value, uint32_t mask, uint32_t wtime )
{
	EIDE_REGS			*regs;
	uint32_t			cnt;
	uint32_t			iter;
	uint32_t			rval;
	int					rstat;
	struct _clockperiod	period;

	regs	= &tgt->regs;
	rstat	= CAM_FAILURE;

	if( !wtime ) {
		wtime = 2;
	}

	rval = mread8( port );
	if( ( rval & mask ) == value ) {
		return( CAM_SUCCESS );
	}

	ClockPeriod( CLOCK_REALTIME, NULL, &period, 0 );
	iter = ( wtime * 100000000L ) / period.nsec;

	for( cnt = iter; cnt; cnt-- ) {
		delay( 10 );
		rval = mread8( port );
		if( ( rval & mask ) == value ) {
			rstat = CAM_SUCCESS;
			break;
		}
		if( ( rval & ( EIDE_STATUS_BSY | EIDE_STATUS_ERR ) ) == EIDE_STATUS_ERR ) {
			break;
		}
		if( rval == 0xff ) {
			rstat = CAM_FAILURE;
			break;
		}
	}

	tgt->status	= rval;
	tgt->error	= ( tgt->status & EIDE_STATUS_ERR ) ? mread8( regs->error ) : 0;
	return( rstat );
}

int eide_reset( EIDE_TARGET *tgt )
{
	SIM_HBA			*hba;

	hba			= tgt->hba;

//	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:  status %x", __FUNCTION__, mread8( tgt->regs.status ) );

	if( hba->simq ) {
		simq_timer_settime( hba->simq, SIMQ_TIMER_DISABLE );
	}

	ahci_port_reset( tgt );

	if( hba->simq ) {
		simq_timer_settime( hba->simq, SIMQ_TIMER_ENABLE );
	}
    return( ( mread8( tgt->regs.status ) & EIDE_STATUS_BSY ) ? CAM_FAILURE : CAM_SUCCESS );
}

int eide_bsr( int cmode )
{
	uint32_t mode = 0;

	do {
		mode++;
		cmode >>= 1;
	} while( cmode );
	return( mode - 1 );
}

static int eide_pio_mode( EIDE_TARGET *tgt, EIDE_IDENTIFY *ident )
{
	uint32_t		mode;

	mode	= 0;

	if( ( ident->field_validity & IDENT_FVALID_64_70 ) &&
									( ident->pio_modes & 0x03 ) ) {
		mode = ( ident->pio_modes << 3 ) | 0x07;
	}
	else {
		mode = ident->opio_mode & 0x07;
	}

	mode = eide_bsr( mode );

	return( tgt->pio_mode = mode );
}

static int eide_mdma_mode( EIDE_TARGET *tgt )
{
	SIM_HBA			*hba;
	SIM_EIDE_EXT	*ext;
	EIDE_IDENTIFY	*ident;
	uint32_t		mode;

	hba		= tgt->hba;
	ext		= (SIM_EIDE_EXT *)hba->ext;
	ident	= &tgt->identify;

	if( !( ident->capabilities & IDENT_CAP_DMA_SUP ) ||
			!( tgt->tflags & EIDE_TFLG_USE_MDMA ) ||
			!( ext->eflags & EIDE_EFLG_USE_BMSTR ) ||
			!ident->multiword_dma ) {
		return( -1 );
	}

	mode = ident->multiword_dma & 0x0f;
	mode = tgt->mdma_mode ? tgt->mdma_mode : mode;
	mode = eide_bsr( mode );

	return( tgt->mdma_mode = mode );
}

static int eide_udma_mode( EIDE_TARGET *tgt, EIDE_IDENTIFY *ident )
{
	SIM_HBA			*hba;
	SIM_EIDE_EXT	*ext;
	uint32_t		mode;

	hba		= tgt->hba;
	ext		= (SIM_EIDE_EXT *)hba->ext;

	if( !( ident->field_validity & IDENT_FVALID_88 ) ||
			!( tgt->tflags & EIDE_TFLG_USE_UDMA ) ||
			!( ext->eflags & EIDE_EFLG_USE_BMSTR ) ||
			!ident->udma_modes ) {
		return( -1 );
	}

	if( tgt->udma_mode ) {			// check for command line override
		mode = tgt->udma_mode;
	}								// see if BIOS has configured chip/drive
	else {
		mode = ident->udma_modes & 0x7f;
	}

	mode = eide_bsr( mode );

		// limit speed to UDMA 5 to avoid Marvel 88SX8030 PATA to
		// SATA converter UDMA 6 problem
	if( ( mode > 5 ) && ( !ident->sata_capabilities ||
			( ident->sata_capabilities == 0xffff ) ) ) {
		mode = 5;
	}
	return( tgt->udma_mode = mode );
}

static int eide_display_identify( EIDE_TARGET *tgt )
{
	SIM_HBA			*hba;
	EIDE_IDENTIFY	*ident;
	int				cudma, cmdma, pio;
	int				mudma, mmdma;

	hba		= tgt->hba;
	ident	= &tgt->identify;
	cudma	= -1;
	mudma	= -1;
	cmdma	= -1;
	mmdma	= -1;

	if( ( ident->field_validity & IDENT_FVALID_88 ) && ident->udma_modes ) {
		mudma = eide_bsr( ident->udma_modes & 0x7f );
		cudma = eide_bsr( ( ident->udma_modes >> 8 ) & 0x7f );
	}

	if( ( ident->capabilities & IDENT_CAP_DMA_SUP ) && ident->multiword_dma ) {
		mmdma = eide_bsr( ident->multiword_dma & 0x7 );
		cmdma = eide_bsr( ( ident->multiword_dma >> 8 ) & 0x7 );
	}

	if( ( ident->field_validity & IDENT_FVALID_64_70 ) &&
									( ident->pio_modes & 0x03 ) ) {
		pio = ( ident->pio_modes << 3 ) | 0x07;
	}
	else {
		pio = ident->opio_mode & 0x07;
	}

	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 2, "%s: mdl %.40s sn %.20s fw %.8s port %d, max udma %d, cur udma %d, max mdma %d, cur mdma %d, pio %d, mblk %d",
		__FUNCTION__, tgt->mdl, tgt->sn, tgt->fw,
		tgt->port, mudma, cudma, mmdma, cmdma,
		eide_bsr( pio ), ident->rw_multiple & 0xff );

	if( hba->verbosity > 2 ) {
		eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "IDENTIFY DRIVE data:" );
		cam_dump( (char *)ident, sizeof( *ident ) );
	}

	return( CAM_SUCCESS );
}

static int eide_parse_identify( EIDE_TARGET *tgt, EIDE_IDENTIFY *ident )
{
	SIM_HBA			*hba;
	SIM_EIDE_EXT	*ext;
	uint32_t		cnt;
	uint16_t		*wp;
	uint8_t			*bp;
	uint8_t			cksum;

	hba		= tgt->hba;
	ext		= (SIM_EIDE_EXT *)hba->ext;
	bp		= (uint8_t *)ident;

		// check version
	if( ident->major_version && ( ident->major_version != 0xffff ) ) {
		uint32_t mv = IDENT_MAJOR_VERSION( ident->major_version );
		const char *ident_mv[] = { "", "", "", "", "", "ATA5", "ATA6", "ATA7", "ATA8-ACS", "ACS2", "ACS3", "ACS4" };

		if( mv <= IDENT_MV_ACS4 ) {
			eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "major_version(80): %s", ident_mv[mv] );
		}
		else {
			eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:  IDENTIFY MAJOR VERSION out of range: %d", __FUNCTION__, mv );
		}

		if( ( ident->major_version & IDENT_MVN_ATA5 ) ) {			// integrity field ATA-5+
			if( ( ident->integrity & 0xff ) == 0xa5 ) {
				cksum = 0;
				for( cnt = 0; cnt < 512; cnt++ ) {
					cksum += bp[cnt];
				}
				if( cksum != 0 ) {
					eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  IDENTIFY DRIVE CMD cksum failure", __FUNCTION__ );
				}
			}
		}
	}

#if defined(__BIGENDIAN__)
	for( wp = (uint16_t *)ident, cnt = sizeof( *ident ) / 2; cnt; cnt--, wp++ ) {
		*wp = ENDIAN_LE16( *wp );
	}
#else
		// convert ASCII character strings to correct endian format
	for( wp = (uint16_t *)ident->model_number, cnt = sizeof( ident->model_number ) / 2; cnt; cnt--, wp++ ) {
		*wp = ENDIAN_BE16( *wp );
	}
	for( wp = (uint16_t *)ident->serial_number, cnt = sizeof( ident->serial_number ) / 2; cnt; cnt--, wp++ ) {
		*wp = ENDIAN_BE16( *wp );
	}
	for( wp = (uint16_t *)ident->firmware_revision, cnt = sizeof( ident->firmware_revision ) / 2; cnt; cnt--, wp++ ) {
		*wp = ENDIAN_BE16( *wp );
	}
#endif

	if( ( tgt->tflags & EIDE_TFLG_ATAPI ) ) {
		if( atapi_parse_identify( tgt, ident ) ) {
			return( CAM_FAILURE );
		}
		if( atapi_init( tgt ) ) {
			return( CAM_FAILURE );
		}
	}
	else {
		if( ata_parse_identify( tgt, ident ) ) {
			return( CAM_FAILURE );
		}
		if( ata_init( tgt ) ) {
			return( CAM_FAILURE );
		}
	}

	eide_strip_spaces( (char *)ident->model_number, tgt->mdl, 40 );
	eide_strip_spaces( (char *)ident->serial_number, tgt->sn, 20 );
	eide_strip_spaces( (char *)ident->firmware_revision, tgt->fw, 8 );
	eide_display_identify( tgt );

	if( !( ident->general_config & IDENT_GC_REMOVABLE ) ) {
		tgt->tflags &= ~EIDE_TFLG_REMOVABLE;
	}

	if( ( ident->capabilities & IDENT_CAP_IORDY_DIS ) ) {
		tgt->tflags |= EIDE_TFLG_DIS_IORDY;
	}

	if( ( ident->capabilities & IDENT_CAP_IORDY_SUP ) ) {
		tgt->tflags |= EIDE_TFLG_IORDY;
	}

	if( ( ident->cmdsets_sup & IDENT_CMDSETS_APM_SUP ) ) {
		tgt->tflags |= EIDE_TFLG_APM;
	}

	if( ( ident->cmdsets_sup & IDENT_CMDSETS_QUEUED_SUP ) ) {
		tgt->queue_depth = tgt->queue_depth ? tgt->queue_depth : ident->queue_depth;
	}
	else {
		tgt->tflags &= ~EIDE_TFLG_USE_QUEUED;
	}
	tgt->queue_depth++;

	if( eide_mdma_mode( tgt ) == -1 ) {
		tgt->tflags &= ~EIDE_TFLG_USE_MDMA;
	}

	if( eide_udma_mode( tgt, ident ) == -1 ) {
		tgt->tflags &= ~EIDE_TFLG_USE_UDMA;
	}

	if( !( tgt->tflags & ( EIDE_TFLG_USE_UDMA | EIDE_TFLG_USE_MDMA ) ) ||
			!( ext->eflags & EIDE_EFLG_USE_BMSTR ) ) {
		tgt->tflags &= ~EIDE_TFLG_USE_BMSTR;
	}

	eide_pio_mode( tgt, ident );

	if( !( ext->s_cap & SATA_CAP_PMD ) ) {	// host doesn't support multi-block
		tgt->tflags &= ~EIDE_TFLG_USE_MBLK;
	}

	return( CAM_SUCCESS );
}

// Retrieve identify info from device.  Note:  This routine is called
// at init time, so interrupts are not available
int eide_identify( EIDE_TARGET *tgt )
{
	EIDE_REGS		*regs;
	EIDE_IDENTIFY	*ident;
	ATA_TASKFILE	tf;
	SG_ELEM			sge;
	int				status;
	void			*idata;
#if 0
	SIM_HBA			*hba;
	uint16_t		gconf;
	uint16_t		sconf;
	uint8_t			rsp_cmplt;

	hba			= tgt->hba;
	rsp_cmplt	= CAM_TRUE;
#endif
	regs		= &tgt->regs;
	ident		= &tgt->identify;

	idata = eide_alloc( 512 );
	if( idata == MAP_FAILED ) {
		eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  Unable to allocate identify buffer", __FUNCTION__ );
		return( CAM_FAILURE );
	}

	for( ; ; ) {
		memset( &tf, 0, sizeof( tf ) );
		tf.tflags			= ATA_TF_BUSY_WAIT | ATA_TF_DIR_IN;
		tf.command			= ( tgt->tflags & EIDE_TFLG_ATAPI ) ? EIDE_CMD_ATAPI_IDENTIFY : EIDE_CMD_ATA_IDENTIFY;
		sge.cam_sg_address	= cam_mphys( idata );
		sge.cam_sg_count	= 512;

		status = ahci_command( tgt, &tf, NULL, 0, &sge, 1, EIDE_DFLT_TIMEOUT );
		if( status == CAM_SUCCESS ) {
			memcpy( ident, idata, 512 );
			status = eide_parse_identify( tgt, ident );
		}
		else {
			eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  IDENTIFY failed: port %x, status %x, error %x", __FUNCTION__, tgt->port, mread8( regs->status ), mread8( regs->error ) );
			break;
		}

#if 0
		gconf = ENDIAN_LE16( ident->general_config );
		sconf = ENDIAN_LE16( ident->specific_config );

		// disable until we get a drive that powers up in standby
		if( rsp_cmplt && ( gconf & IDENT_GC_RESPONSE_INCOMPLETE ) ) {
			rsp_cmplt = CAM_FALSE;
			switch( sconf ) {
				case IDENT_SC_SFR_SPINUP_INCMPLT:
				case IDENT_SC_SFR_SPINUP_CMPLT:
						// spinup drive and retry identify
					status = ata_command( tgt, EIDE_CMD_SET_FEATURE, 0, EIDE_FEAT_STANDBY_SPINUP, 0, 0, 0, 0, 0, 0, 0, NULL, 3 * 60 );
					if( status ) {
						eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  STANDBY SPINUP failed: port %x, status %x, error %x", __FUNCTION__, tgt->port, mread8( regs->status ), mread8( regs->error ) );
						break;
					}
					continue;

				case IDENT_SC_SPINUP_INCMPLT:
				case IDENT_SC_SPINUP_CMPLT:
					break;
			}
		}
#endif
		break;
	}
	eide_free( idata, 512 );
	return( status );
}

#ifndef BS_AHCI_IDENTIFY_DEVICE
static int eide_identify_devices( SIM_HBA *hba )
{
	SIM_EIDE_EXT		*ext;
	EIDE_TARGET			*tgt;
	SIM_CONFIG_INFO		*cfg;
	uint32_t			port;

	ext		= (SIM_EIDE_EXT *)hba->ext;
	cfg		= &hba->cfg;

	eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 2, "%s: %.32s vid 0x%04x, did 0x%04x, class 0x%06x, rev 0x%02x, BDF B%u:D%u:F%u, base 0x%"PRIx64", irq 0x%x",
		__FUNCTION__, cfg->Description, cfg->Device_ID.DevID & 0xffff, cfg->Device_ID.DevID >> 16, cfg->Device_ID.LogicalID, cfg->Device_ID.SerialNum & 0xff,
		PCI_BUS(ext->pci.bdf), PCI_DEV(ext->pci.bdf), PCI_FUNC(ext->pci.bdf), cfg->MemBase[0] ? cfg->MemBase[0] : cfg->IOPort_Base[0], cfg->IRQRegisters[0] );

	eide_ctrl.gflags |= EIDE_GFLG_ENUMERATION;
	for( port = 0; port < ext->n_ports; port++ ) {
		tgt	= &ext->targets[port];
		if( !( tgt->tflags & EIDE_TFLG_PRESENT ) ) {
			continue;
		}

		if( ( eide_identify( tgt ) == CAM_SUCCESS ) && ( eide_workspace_init( tgt, EIDE_WS_SIZE ) == CAM_SUCCESS ) ) {
		}
		else {
			tgt->tflags &= ~EIDE_TFLG_PRESENT;
		}
	}
	eide_ctrl.gflags &= ~EIDE_GFLG_ENUMERATION;

    return( CAM_SUCCESS );
}
#endif

int eide_init_device( EIDE_TARGET *tgt, int reset )
{
	EIDE_REGS		*regs;
	int				status;
	int				mode;
	int				retries;
	ATA_TASKFILE	tf;

	regs	= &tgt->regs;
	status	= CAM_FAILURE;

	for( retries = 5; retries && status; retries-- ) {
//		eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  port %d, status %x, retry %d", __FUNCTION__, tgt->port, mread8( regs->status ), 5 - retries );
		if( reset || ( ( mread8( regs->status ) & ( EIDE_STATUS_BSY | EIDE_STATUS_DRQ ) ) ) ) {
			eide_reset( tgt );
		}

		tgt->tflags &= ~EIDE_TFLG_APM_SLEEP;
		if( !( tgt->tflags & EIDE_TFLG_PRESENT ) ) {
			return( CAM_SUCCESS );
		}

		if( ( tgt->tflags & EIDE_TFLG_ATA ) ) {
			status = ata_init_device( tgt );
			if( status ) {
				continue;
			}
		}
		else {
			status = atapi_init_device( tgt );
			if( status ) {
				continue;
			}
		}

#if 0
			// we don't need to set the mode if it is a true SATA drive
		if( EIDE_IS_SATA( &tgt->identify ) ) {
			return( CAM_SUCCESS );
		}
#endif

		if( ( tgt->tflags & EIDE_TFLG_USE_BMSTR ) ) {
			memset( &tf, 0, sizeof( tf ) );
			mode = ( tgt->tflags & EIDE_TFLG_USE_UDMA ) ?
					( EIDE_XFER_MODE_UDMA | tgt->udma_mode ) :
					( EIDE_XFER_MODE_MDMA | tgt->mdma_mode );
			tf.tflags	= ATA_TF_ATA | ATA_TF_INTR_WAIT;
			tf.command	= EIDE_CMD_SET_FEATURE;
			tf.feature	= EIDE_FEAT_XFER_MODE;
			tf.seccnt	= mode;
			status = ahci_command( tgt, &tf, NULL, 0, NULL, 0, EIDE_DFLT_TIMEOUT );
			if( status ) {
				eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  UDMA set feature failed %x", __FUNCTION__, mread8( tgt->regs.error ) );
			}
		}

			// set PIO mode if above setup failed or not using DMA
		if( status || !( tgt->tflags & EIDE_TFLG_USE_BMSTR ) ) {
			mode = 0;
			if( ( tgt->tflags & EIDE_TFLG_IORDY ) && ( tgt->pio_mode > 2 ) ) {
				mode = EIDE_XFER_MODE_PIO_FLOW;
			}
			mode |= tgt->pio_mode;
			memset( &tf, 0, sizeof( tf ) );
			tf.tflags	= ATA_TF_ATA | ATA_TF_INTR_WAIT;
			tf.command	= EIDE_CMD_SET_FEATURE;
			tf.feature	= EIDE_FEAT_XFER_MODE;
			tf.seccnt	= mode;
			if( !status ) {
				status = ahci_command( tgt, &tf, NULL, 0, NULL, 0, EIDE_DFLT_TIMEOUT );
				if( status ) {
					eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  PIO set feature failed %x", __FUNCTION__, mread8( tgt->regs.error ) );
				}
			}
		}
	}

	return( CAM_SUCCESS );
}

int eide_init( SIM_HBA *hba )
{
	uint32_t			rstat;

	rstat = eide_identify_devices( hba );

	if( rstat == CAM_SUCCESS ) {
		hba->chid = ChannelCreate( _NTO_CHF_DISCONNECT | _NTO_CHF_UNBLOCK );
		if( hba->chid == -1 ) {
			eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  Unable to create channel", __FUNCTION__ );
			rstat = CAM_FAILURE;
		}
	}

	if( rstat == CAM_SUCCESS ) {
		hba->coid = ConnectAttach( 0, 0, hba->chid, _NTO_SIDE_CHANNEL, 0 );
		if( hba->coid == -1 ) {
			eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  Unable to attach channel", __FUNCTION__ );
			rstat = CAM_FAILURE;
		}
	}

	return( rstat ? CAM_FAILURE : CAM_SUCCESS );
}

// This function is provided so that the peripheral driver can
// enqueue an I/O command.
static int eide_scsi_io( EIDE_TARGET *tgt, CCB_SCSIIO *ccb )
{
	int				status;

	tgt->nexus = ccb;

#ifdef EIDE_DEBUG
	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:  flgs %x, port %d, cmd %x", __FUNCTION__, tgt->tflags, tgt->port, ccb->cam_cdb_io.cam_cdb_bytes[0] );
#endif

	if( ( tgt->verbosity > 3 ) || ( tgt->hba->verbosity > 3 ) ) {
		xpt_display_ccb( ccb, max( tgt->verbosity, tgt->hba->verbosity ) );
	}

	if( !( tgt->tflags & EIDE_TFLG_PRESENT ) ) {
#ifdef EIDE_DEBUG
		eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:  tid %d not present", __FUNCTION__, tgt->port );
#endif
		return( CAM_TID_INVALID );
	}

		// check for SCSI/ATA Translation Layer
	status = eide_satl( tgt, ccb );
	if( status == CAM_PROVIDE_FAIL ) {
		if( ( tgt->tflags & EIDE_TFLG_ATAPI ) ) {
			atapi_io( tgt );
		}
		else {
			ata_io( tgt );
		}
		return( CAM_REQ_INPROG );
	}
	return( status );
}

// This function is used to reset the specified SCSI bus.  This
// request shall always result in the SCSI RST signal being
// asserted.
static int eide_reset_bus( SIM_HBA *hba, CCB_RESETBUS *ccb )
{
	return( CAM_REQ_CMP );
}

// This function is used to reset the specified SCSI target.  This
// function should not be used in normal operation, but if I/O to a
// particular device hangs up for some reason, drivers can abort the
// I/O and reset the device before trying again.  This request shall
// always result in a bus device reset message being issued over SCSI.
static int eide_reset_dev( SIM_HBA *hba, CCB_RESETDEV *ccb )
{
	return( CAM_REQ_CMP );
}

// This function is provided so that the peripheral driver can
// release a frozen SIM queue for the selected Logical Unit.
static int eide_rel_simq( SIM_HBA *hba, CCB_RELSIM *ccb )
{
	simq_rel_simq( hba->simq, ccb );
	if( MsgSendPulse( hba->coid, hba->priority, SIM_ENQUEUE, 0 ) == -1 ) {
	}
	return( CAM_REQ_CMP );
}

// This function requests that a SCSI I/O request be terminated by
// identifying the CCB associated with the request.  This request
// does not necessarily result in a terminated I/O process message
// being issued over SCSI.
static int eide_term_io( SIM_HBA *hba, CCB_TERMIO *ccb )
{
	return( CAM_REQ_CMP_ERR );
}

// This function is used to get information on the installed HBA
// hardware, including number of HBAs installed
static int eide_path_inq( SIM_HBA *hba, CCB_PATHINQ *ccb )
{
	SIM_EIDE_EXT		*ext;

	ext = (SIM_EIDE_EXT *)hba->ext;

	ccb->cam_initiator_id	= 7;
	ccb->cam_version_num	= CAM_VERSION;
	ccb->cam_hba_inquiry	= PI_SOFT_RST | PI_WIDE_16;
	ccb->cam_target_sprt	= 0;
	ccb->cam_hba_misc		= 0;
	ccb->cam_hba_eng_cnt	= 0;
	ccb->cam_sim_priv		= SIM_PRIV;
	ccb->cam_async_flags	= AC_BUS_RESET;
	memset( ccb->cam_vuhba_flags, 0x00, sizeof( *ccb->cam_vuhba_flags ) );

	ccb->cam_vuhba_flags[CAM_VUHBA_FLAGS]	= CAM_VUHBA_FLAG_DMA | CAM_VUHBA_FLAG_ATAPI;

	if( !( ext->s_cap & SATA_CAP_S64A ) ) {
		ccb->cam_vuhba_flags[CAM_VUHBA_EFLAGS]	|= CAM_VUHBA_EFLAG_DMA_32;
	}

	ccb->cam_vuhba_flags[CAM_VUHBA_MAX_SG]		= hba->nsgelm;
	ccb->cam_vuhba_flags[CAM_VUHBA_MAX_LINKED]	= 1;
	ccb->cam_vuhba_flags[CAM_VUHBA_HEADS] = ext->targets[0].translation.heads;
	ccb->cam_vuhba_flags[CAM_VUHBA_SECTS] = ext->targets[0].translation.sec_trk;
	strlcpy( (char *)ccb->cam_hba_vid, (char *)hba->cfg.Description, sizeof( ccb->cam_hba_vid ) );

	return( CAM_REQ_CMP );
}

//  All CCB requests to the SIM are made through this function.
int eide_sim_action( SIM_HBA *hba, CCB *ccb_ptr )
{
	CCB_HEADER		*ccb;
	int				cam_status;
	target_id_t		tgt_id;

	ccb		= (CCB_HEADER *)ccb_ptr;
	tgt_id	= ccb->cam_target_id;

	if( ( ccb->cam_flags & ( CAM_CDB_PHYS | CAM_NXT_CCB_PHYS |
			CAM_CALLBCK_PHYS | CAM_SNS_BUF_PHYS ) ) ) {
		ccb->cam_status = CAM_NO_HBA;
		return( CAM_FAILURE );
	}

	cam_status	= CAM_REQ_CMP;
	switch( ccb->cam_func_code ) {
		case XPT_NOOP:
			break;
		case XPT_SCSI_IO:
		case XPT_RESET_BUS:
		case XPT_RESET_DEV:
		case XPT_ABORT:
			if( tgt_id >= EIDE_MAX_TID ) {
				ccb->cam_status = CAM_TID_INVALID;
				return( CAM_FAILURE );
			}
			/* FALLTHRU */
		case XPT_DEVCTL:
#ifdef BS_EIDE_COMMAND_ABORT
			// if new command has CAM_SIM_QIMMED set and target has active command
			// reset target to abort current command
			if( ccb->cam_flags & CAM_SIM_QIMMED ) {
				ext->target_abort_req |= (1 << ccb->cam_target_id);
#ifdef EIDE_DEBUG
				eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s: abort requested 0x%08x", __FUNCTION__, ext->target_abort_req );
#endif
			}
#endif
			cam_status = CAM_REQ_INPROG;
			break;
		case XPT_REL_SIMQ:
			cam_status = eide_rel_simq( hba, (CCB_RELSIM *)ccb );
			break;
		case XPT_TERM_IO:
			cam_status = eide_term_io( hba, (CCB_TERMIO *)ccb );
			break;
		case XPT_PATH_INQ:
			cam_status = eide_path_inq( hba, (CCB_PATHINQ *)ccb );
			break;
		case XPT_GDEV_TYPE:
		case XPT_SDEV_TYPE:
		case XPT_SASYNC_CB:
			// These are not serviced by the SIM, the XPT should do them
			cam_status = CAM_REQ_INVALID;
			break;

		case XPT_EN_LUN:
		case XPT_TARGET_IO:
			cam_status = CAM_FUNC_NOTAVAIL;
			break;

		case XPT_VUNIQUE:
			// no special EIDE commands
			cam_status = CAM_REQ_INVALID;
			break;

		case XPT_ENG_INQ:
		case XPT_ENG_EXEC:
		default:
			cam_status = CAM_REQ_INVALID;
			break;
	}

	if( cam_status != CAM_REQ_INPROG ) {
		ccb->cam_status = cam_status;
	}
	else {
		ccb->cam_status = CAM_REQ_INPROG;
		simq_ccb_enqueue( hba->simq, (CCB_SCSIIO *)ccb );

		if( MsgSendPulse( hba->coid, hba->priority, SIM_ENQUEUE, 0 ) == -1 ) {
			// timer handler will catch request
		}
	}

	return( CAM_SUCCESS );
}

static int eide_ccb_abort( SIM_HBA *hba, CCB_ABORT *accb )
{
	return( CAM_UA_ABORT );
}

#define LD_CMD_PC_STANDBY_MEDIA		0x80
static int eide_power_mode( EIDE_TARGET *tgt, int mode )
{
	int			status;

	status = EOK;

	if( ( tgt->tflags & EIDE_TFLG_APM_SLEEP ) && ( mode != LD_CMD_PC_SLEEP ) ) {
		eide_init_device( tgt, EIDE_INIT_RESET );
	}

	switch( mode ) {
		case LD_CMD_PC_ACTIVE:		// fall through
		case LD_CMD_PC_IDLE:
			if( ( tgt->tflags & EIDE_TFLG_APM ) ) {
				status = ata_command( tgt, EIDE_CMD_IDLE_IMMEDIATE, 0, 0, 0, 0,
							0, 0, 0, 0, 0, NULL, EIDE_DFLT_TIMEOUT );
			}
			tgt->tflags &= ~EIDE_TFLG_APM_STANDBY_MEDIA;
			break;

		case LD_CMD_PC_STANDBY:
			if( ( tgt->tflags & EIDE_TFLG_APM ) ) {
				status = ata_command( tgt, EIDE_CMD_STANDBY_IMMEDIATE, 0, 0, 0, 0,
							0, 0, 0, 0, 0, NULL, EIDE_DFLT_TIMEOUT );
			}
			tgt->tflags &= ~EIDE_TFLG_APM_STANDBY_MEDIA;
			break;

		case LD_CMD_PC_SLEEP:
			if( ( tgt->tflags & EIDE_TFLG_APM ) ) {
				if( !( tgt->tflags & EIDE_TFLG_APM_SLEEP ) ) {
					status = ata_command( tgt, EIDE_CMD_SLEEP, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, EIDE_DFLT_TIMEOUT );
					if( status == CAM_SUCCESS ) {
						tgt->tflags |= EIDE_TFLG_APM_SLEEP;
					}
				}
				break;
			}
			else {
				if( ( tgt->tflags & EIDE_TFLG_ATAPI ) ) {
#ifdef EIDE_ATAPI_SUPPORT
					status = atapi_power_mode( tgt, mode ); break;
#endif
				}
				status = EINVAL;
			}
			break;

		case LD_CMD_PC_STANDBY_MEDIA:
			if( ( tgt->tflags & EIDE_TFLG_ATAPI ) ) {
#ifdef EIDE_ATAPI_SUPPORT
				status = atapi_power_mode( tgt, mode ); break;
#endif
			}
			status = EINVAL;
			break;

		default:
			status = EINVAL;
			break;
	}

	return( status );
}

static int eide_standby_interval( EIDE_TARGET *tgt, int level, int interval )
{
	if( tgt->tflags & EIDE_TFLG_APM ) {
		return( ata_command( tgt, level, 0, 0, interval, 0, 0, 0,
					0, 0, 0, NULL, EIDE_DFLT_TIMEOUT ) );
	}
	return( EINVAL );
}

static int eide_apm_level( EIDE_TARGET *tgt, int level )
{
	if( ( tgt->tflags & EIDE_TFLG_APM ) ) {
		return( ata_command( tgt, EIDE_CMD_SET_FEATURE, 0, EIDE_FEAT_EN_APM,
					level, 0, 0, 0, 0, 0, 0, NULL, EIDE_DFLT_TIMEOUT ) );
	}
	return( EINVAL );
}

static int eide_check_power_mode( EIDE_TARGET *tgt, uint32_t *level )
{
	ATA_TASKFILE	tf;
	int				status;

	status	= CAM_SUCCESS;
	*level	= EIDE_CPM_ACTIVE;

	if( ( tgt->tflags & EIDE_TFLG_APM_STANDBY_MEDIA ) ) {
		*level = EIDE_CPM_STANDBY_MEDIA;
	}
	else if( ( tgt->tflags & EIDE_TFLG_APM_SLEEP ) ) {
		*level	= EIDE_CPM_STANDBY;
	}
	else if( ( tgt->tflags & EIDE_TFLG_APM ) ) {
		status = ata_command( tgt, EIDE_CMD_CHECK_POWER_MODE, 0, 0, 0,
				0, 0, 0, 0, 0, 0, NULL, EIDE_DFLT_TIMEOUT );
		if( status == CAM_SUCCESS ) {
			ata_fis_to_tf( tgt, &tf );
			*level =  tf.seccnt;
		}
	}
	else {
		// nothing
	}
	return( status );
}

static int eide_apm( EIDE_TARGET *tgt, CCB_DEVCTL *ccb )
{
	eide_apm_t		*apm;
	int				status;
	int				cstatus;

	apm			= ccb->cam_devctl_data;
	status		= EINVAL;
	cstatus		= CAM_REQ_CMP;

	switch( apm->action ) {
		case EIDE_APM_LEVEL:		// set level
			status = eide_apm_level( tgt, apm->level );
			break;

		case EIDE_APM_CPM:			// Check power mode level
			status = eide_check_power_mode( tgt, &apm->level );
			break;

		case EIDE_APM_MODE:			// set power mode
			status = eide_power_mode( tgt, apm->level );
			break;

		case EIDE_APM_STANDBY_INTERVAL:	// set standby interval
			status = eide_standby_interval( tgt, ( apm->level > 0xff ) ?
					EIDE_CMD_STANDBY : EIDE_CMD_IDLE, apm->level );
			break;

		default:
			status = EINVAL;
			break;
	}

	if( cstatus == CAM_REQ_CMP ) {
		switch( status ) {
			case CAM_SUCCESS:
				ccb->cam_devctl_status	= EOK;
				break;
			case CAM_FAILURE:
				ccb->cam_devctl_status	= EIO;
				break;
			case ENOMEM:
				ccb->cam_devctl_status	= ENOMEM;
				break;
			case EINVAL:
				ccb->cam_devctl_status	= EINVAL;
				break;
			case EINPROGRESS:
				cstatus = CAM_REQ_INPROG;
				break;
			default:
				ccb->cam_devctl_status	= EINVAL;
				break;
		}
	}
	return( cstatus );
}

static int eide_dsn( EIDE_TARGET *tgt, CCB_DEVCTL *ccb )
{
	char			*dsn;
	int				ml;
	int				sl;

	dsn		= ccb->cam_devctl_data;
	memset( dsn, 0, ccb->cam_devctl_size );
	ccb->cam_devctl_status	= EOK;
	ml = strlen( tgt->mdl );
	sl = strlen( tgt->sn );
	if( snprintf( dsn, ccb->cam_devctl_size, "%s%s%s", tgt->mdl,
			( ml && sl ) ? " " : "", tgt->sn ) > ccb->cam_devctl_size ) {
		ccb->cam_devctl_status = ENAMETOOLONG;
	}
	return( CAM_REQ_CMP );
}

static int eide_verbosity( EIDE_TARGET *tgt, CCB_DEVCTL *ccb )
{
	SIM_HBA				*hba;
	CAM_VERBOSITY		*ver;

	hba	= tgt->hba;
	ver	= ccb->cam_devctl_data;

	if( ver->modules == CAM_MODULE_SIM ) {
		ccb->cam_devctl_status	= EOK;
		if( ver->flags ) {
			hba->verbosity = (int)ver->verbosity;
		}
		else {
			tgt->verbosity = (int)ver->verbosity;
		}
	}
	return( CAM_REQ_CMP );
}

static int eide_endianize( resmgr_context_t *ctp, uint32_t dcmd, void *data, size_t nbytes )
{
	uint32_t			*dptr;
	size_t				ssize;
	int					status;

	status	= EOK;
	ssize	= 0;
	dptr	= data;

	if( ( ctp == NULL ) || !( ctp->info.flags & _NTO_MI_ENDIAN_DIFF ) ) {
		return( EOK );
	}

	switch( dcmd ) {
		case DCMD_SIM_EIDE_APM:
			ssize = sizeof( eide_apm_t ) / 4;
			break;

		case ~(uint32_t)DCMD_SIM_EIDE_APM:
			ssize = sizeof( eide_apm_t ) / 4;
			break;

		default:
			break;
	}

	if( ssize ) {
		if( ssize > ( nbytes / 4 ) ) {
			return( EINVAL );
		}
		CAM_ENDIAN_SWAP32( dptr, ssize );
	}

	return( status );
}

static int eide_devctl_perm( CCB_DEVCTL *ccb )
{
	int		ret;

	ret = CAM_REQ_INPROG;

	switch( ccb->cam_devctl_dcmd ) {
		case DCMD_CAM_VERBOSITY:
		case DCMD_CAM_DEVICE_TEMPERATURE:
		case DCMD_CAM_DEV_SERIAL_NUMBER:
		case DCMD_SIM_EIDE_APM:
				// fail requests without RD or WR
			if( !( ccb->cam_devctl_ioflag & ( _IO_FLAG_RD | _IO_FLAG_WR ) ) ) {
				cam_slogf( _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, 1, "%s:  dcmd 0x%x, EACCES", __FUNCTION__, ccb->cam_devctl_dcmd );
				ccb->cam_devctl_status = EACCES;
				ret = CAM_REQ_CMP;
			}
			break;

		default:
			break;
	}

	return( ret );
}

static int eide_devctl( EIDE_TARGET *tgt, CCB_DEVCTL *ccb )
{
	uint32_t		dcmd;
	int				estatus;
	int				cstatus;

	dcmd	= ccb->cam_devctl_dcmd;
	cstatus	= CAM_REQ_CMP;

	estatus = eide_endianize( ( get_device_direction( dcmd ) & DEVDIR_TO ) ? ccb->cam_devctl_ctp : NULL, dcmd, ccb->cam_devctl_data, ccb->cam_devctl_size );
	if( estatus ) {
		ccb->cam_devctl_status = estatus;
		return( cstatus );
	}

	if( ( cstatus = eide_devctl_perm( ccb ) ) ) {
		return( cstatus );
	}

	switch( dcmd ) {
		case DCMD_CAM_VERBOSITY:
			cstatus = eide_verbosity( tgt, ccb );
			break;

		case DCMD_CAM_DEVICE_TEMPERATURE:
			if( ( tgt->tflags & EIDE_TFLG_APM_SLEEP ) ||
					!( tgt->tflags & EIDE_TFLG_PRESENT ) ) {
				ccb->cam_devctl_status	= EIO;
			}
			else {
				cstatus = ds_temperature( tgt, ccb );
			}
			break;

		case DCMD_CAM_DEV_SERIAL_NUMBER:
			cstatus = eide_dsn( tgt, ccb );
			break;

		case DCMD_SIM_EIDE_APM:
			cstatus = eide_apm( tgt, ccb );
			break;

		default:
			cstatus = ds_devctl( tgt, ccb );
			break;
	}

	eide_endianize( ( get_device_direction( dcmd ) & DEVDIR_FROM ) ? ccb->cam_devctl_ctp : NULL, ~dcmd, ccb->cam_devctl_data, ccb->cam_devctl_size );

	return( cstatus );
}

void eide_start_ccb( SIM_HBA *hba )
{
	SIM_EIDE_EXT	*ext;
	EIDE_TARGET		*tgt;
	CCB_SCSIIO		*ccb;
	int				cam_status;

	ext = (SIM_EIDE_EXT *)hba->ext;

	do {
#ifdef BS_EIDE_COMMAND_ABORT
		// check if command with cam_flag CAM_SIM_QIMMED is in SIMQ
		// and current command needs to be aborted
		if( ext->target_abort_req ) {
			int     target_id;

			for( target_id = 0; ext->target_abort_req && (target_id < EIDE_MAX_TARGETS); target_id++ ) {
				if( ext->target_abort_req & ( 1 << target_id ) ) {
					bs_eide_abort( hba, target_id );
					// clear abort request for this target
					ext->target_abort_req &= ~( 1 << target_id );
				}
			}
		}
#endif
		ccb = simq_ccb_dequeue( hba->simq );
		if( ccb == NULL ) {
			return;
		}

		tgt			= &ext->targets[ccb->cam_ch.cam_target_id];
		cam_status	= CAM_REQ_CMP;

#ifdef EIDE_DEBUG
		eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:  %p", __FUNCTION__, ccb );
#endif

		switch( ccb->cam_ch.cam_func_code ) {
			case XPT_SCSI_IO:	// start scsi cmd, complete with xpt_async( ) call
				cam_status = eide_scsi_io( tgt, ccb );
				break;

			case XPT_RESET_BUS:
				cam_status = eide_reset_bus( hba, (CCB_RESETBUS *)ccb );
				break;

			case XPT_RESET_DEV:
				cam_status = eide_reset_dev( hba, (CCB_RESETDEV *)ccb );
				break;

			case XPT_ABORT:
				cam_status = eide_ccb_abort( hba, (CCB_ABORT *)ccb );
				break;

			case XPT_TERM_IO:
				cam_status = eide_term_io( hba, (CCB_TERMIO *)ccb );
				break;

			case XPT_DEVCTL:
				cam_status = eide_devctl( tgt, (CCB_DEVCTL *)ccb );
				break;

			default:
				cam_status = CAM_REQ_INVALID;
				break;
		}

		if( cam_status != CAM_REQ_INPROG ) {
			ccb->cam_ch.cam_status = cam_status;
			eide_post_ccb( tgt, ccb );
		}
	} while( tgt->nexus == NULL );
}

void eide_post_ccb( EIDE_TARGET *tgt, CCB_SCSIIO *ccb )
{
	SIM_HBA			*hba;

	hba		= tgt->hba;

#ifdef EIDE_DEBUG
	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:  %p", __FUNCTION__, ccb );
#endif

	tgt->nexus = NULL;
	simq_post_ccb( hba->simq, ccb );
}

int eide_process_interrupt( SIM_HBA *hba, uint32_t flags )
{
	SIM_EIDE_EXT	*ext;
	uint32_t		port;
	uint32_t		is;

	ext		= (SIM_EIDE_EXT *)hba->ext;
#ifdef EIDE_DEBUG
	eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:  intr flags %x, is %x", __FUNCTION__, flags, mread32( ext->pci.base + AHCI_IS ) );
#endif

    is = mread32( ext->pci.base + AHCI_IS );

	for( port = 0; port < ext->n_ports; port++ ) {
		if( is & ( 1 << port ) ) {
			ahci_interrupt( &ext->targets[port] );
		}
	}

	mwrite32( ext->pci.base + AHCI_IS, is );
	if( flags & EIDE_CONTEXT_INTR ) {
		InterruptUnmask( hba->cfg.IRQRegisters[0], hba->iid );
	}
	return( CAM_FALSE );
}

static int eide_timer( SIM_HBA *hba )
{
	SIM_EIDE_EXT	*ext;
	EIDE_TARGET		*tgt;
	CCB_SCSIIO		*ccb;
	SIMQ_DATA		*pdata;
	int				port;
	int				timeo;
	struct timespec	ts;

	ext		= (SIM_EIDE_EXT *)hba->ext;
	timeo	= CAM_FALSE;

	if( eide_ctrl.dmode ) {
		return( CAM_SUCCESS );
	}

	for( port = 0; port < EIDE_MAX_TID; port++ ) {
		tgt		= &ext->targets[port];
		ccb		= tgt->nexus;
		if( ccb ) {
			if( ccb->cam_timeout && ( ccb->cam_timeout != CAM_TIME_INFINITY ) ) {
				pdata	= (SIMQ_DATA *)ccb->cam_sim_priv;
				simq_clock_gettime( hba->simq, &ts );
				if( pdata->timeout < ts.tv_sec ) {
					timeo = CAM_TRUE;
				}
			}

			if( !( tgt->tflags & EIDE_TFLG_PRESENT ) || timeo ) {
				eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  timeout path %d, device %d", __FUNCTION__, (int)hba->pathid, ccb->cam_ch.cam_target_id );
				tgt->status = 0xff;
				if( tgt->nfcnp ) {
					tgt->nfcnp( tgt );
				}
			}
		}
	}
	return( CAM_SUCCESS );
}

static void eide_pulse_handler( SIM_HBA *hba )
{
	struct _pulse	pulse;
	int				rid;

	while( 1 ) {
		rid = MsgReceivePulse( hba->chid, &pulse, sizeof( pulse ), NULL );
		if( rid == -1 ) {
			break;
		}
		switch( pulse.code ) {
			case SIM_ENQUEUE:
				eide_start_ccb( hba );
				break;

			case SIM_INTERRUPT:
				if( eide_process_interrupt( hba, EIDE_CONTEXT_INTR ) == CAM_TRUE ) {
					InterruptUnmask( hba->cfg.IRQRegisters[0], hba->iid );
				}
				break;

			case SIM_TIMER:
				eide_timer( hba );
				break;

			default:
				eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s: unknown type %x, subtype %x, pulse %x, value %x, scoid %x",
						__FUNCTION__, pulse.type, pulse.subtype, pulse.code, pulse.value.sival_int, pulse.scoid );
				break;
		}
		eide_start_ccb( hba );
	}
}

static void *eide_driver_thread( void *data )
{
	SIM_HBA			*hba;
	SIM_EIDE_EXT	*ext;
	EIDE_TARGET		*tgt;
	struct sigevent	event;
	uint32_t		port;
	int				state;

	hba = data;
	ext = (SIM_EIDE_EXT *)hba->ext;

	state = HBA_STATE_FAILURE;
	SIGEV_PULSE_INIT( &event, hba->coid, hba->priority, SIM_INTERRUPT, NULL );
	hba->iid = InterruptAttachEvent( hba->cfg.IRQRegisters[0], &event, _NTO_INTR_FLAGS_TRK_MSK );
	if( hba->iid != -1 ) {
		// enable global hba interrupt
		mwrite32( ext->pci.base + AHCI_IS, mread32( ext->pci.base + AHCI_IS ) );
		mwrite32( ext->pci.base + AHCI_GHC, mread32( ext->pci.base + AHCI_GHC ) | AHCI_GHC_IE );
		for( port = 0; port < ext->n_ports; port++ ) {
			tgt				= &ext->targets[port];
			tgt->hba		= hba;
			if( ( tgt->tflags & EIDE_TFLG_PRESENT ) ) {
				eide_init_device( tgt, EIDE_INIT_NORESET );
			}
		}
		state = HBA_STATE_INITIALIZED;
	}

	// wake up sim_init thread
   	pthread_sleepon_lock( );
	hba->state = state;
	pthread_sleepon_signal( &hba->state );
	pthread_sleepon_unlock( );
	if( state == HBA_STATE_INITIALIZED ) {
		eide_pulse_handler( hba );
	}
	return( CAM_SUCCESS );
}

SIM_HBA *eide_alloc_hba( void )
{
	SIM_HBA			*hba;
	SIM_EIDE_EXT	*ext;
	EIDE_TARGET		*tgt;
	uint32_t		port;

	if( ( eide_ctrl.nhba + 1 ) >= EIDE_MAX_HBA ) {	// max hba's reached
		return( NULL );
	}

	hba = sim_alloc_hba( sizeof( SIM_EIDE_EXT ) );
	if( hba == NULL ) {
		return( NULL );
	}

		// set some defaults
	ext					= (SIM_EIDE_EXT *)hba->ext;
	hba->nsgelm			= AHCI_NSGELM;
	hba->stride			= 1;
	hba->verbosity		= eide_ctrl.verbosity;
	hba->priority		= eide_ctrl.priority;
	hba->tid			= -1;
	hba->coid			= -1;
	hba->chid			= -1;
	hba->iid			= -1;
	ext->eflags			= EIDE_EFLG_USE_BMSTR;
	ext->reset_time		= EIDE_RESET_TIME;  // can be overridden by 'rtime' param

	for( port = 0; port < EIDE_MAX_TARGETS; port++ ) {
		tgt				= &ext->targets[port];
		tgt->hba		= hba;
		tgt->verbosity	= hba->verbosity;
		tgt->tflags		|=	EIDE_TFLG_USE_LBA48 | EIDE_TFLG_USE_LBA |
							EIDE_TFLG_USE_BMSTR | EIDE_TFLG_USE_UDMA |
							EIDE_TFLG_USE_MDMA | EIDE_TFLG_USE_PIO |
							EIDE_TFLG_REMOVABLE;// | EIDE_TFLG_PWRDOWN;
		tgt->ws.sz		= EIDE_WS_SIZE;
		tgt->spd		= SC_SPD_ANY;

	}

	// add hba to drivers hba list
	TAILQ_INSERT_TAIL( &eide_ctrl.hlist, hba, hlink );
	eide_ctrl.nhba++;
	return( hba );
}

static int eide_geometry( EIDE_TARGET *tgt, char *arg )
{
	int		heads;
	int		cyls;
	int		sects;
	char	*p;

	heads	= strtol( arg, &p, 10 );
	if( ( p == 0 ) || ( *p != ':' ) ) {
		return( EINVAL );
	}

	cyls = strtol( p + 1, &p, 10 );
	if( ( p == 0 ) || ( *p != ':' ) ) {
		return( EINVAL );
	}

	sects = strtol( p + 1, &p, 10 );

	tgt->geometry.heads		= heads;
	tgt->geometry.sec_trk	= sects;
	tgt->geometry.cylinders	= cyls;
	return( EOK );
}

static int eide_device_args( char **options, EIDE_TARGET *tgt )
{
	char			*value;
	int				opt;
	int				comma;
	int				status;
	enum {
		OPTION_WITHOUT_ARGS = 0,
			OPTION_NO_BMSTR = OPTION_WITHOUT_ARGS,
			OPTION_CHS_MODE,
			OPTION_NON_REMOVABLE,
			OPTION_PWR_DOWN_EXIT,
			OPTION_SMART,

		OPTION_WITH_ARGS,
			OPTION_VERBOSE = OPTION_WITH_ARGS,
			OPTION_GEOMETRY,
			OPTION_MULTIBLOCK_MODE,
			OPTION_WRITE_CACHE,
			OPTION_READ_AHEAD,
			OPTION_SPD,

		OPTION_VAR_ARGS,
			OPTION_LBA48 = OPTION_VAR_ARGS,
	};

	static char *opts[] = {
		[OPTION_NO_BMSTR]			= "nobmstr",
		[OPTION_CHS_MODE]			= "chs",
		[OPTION_NON_REMOVABLE]		= "nonremovable",
		[OPTION_PWR_DOWN_EXIT]		= "pwrdwn",
		[OPTION_SMART]				= "smart",

		[OPTION_VERBOSE]			= "verbose",
		[OPTION_GEOMETRY]			= "geometry",
		[OPTION_MULTIBLOCK_MODE]	= "multiblk",
		[OPTION_WRITE_CACHE]		= "wcache",
		[OPTION_READ_AHEAD]			= "rahead",
		[OPTION_SPD]				= "spd",

		[OPTION_LBA48]				= "lba48",
		NULL
	};

	status = EOK;

	while( (*(*options) != '\0') && (status == EOK) ) {
		comma = ( strchr( *options, ',' ) != NULL );
		opt = getsubopt( options, opts, &value );
		if( opt == -1 ) {
			if( comma ) {
				(*options)[-1] = ',';				// backup opt string
			}
			while( (*options)[-1] != '\0' ) {
				(*options)--;
			}
			return( status );
		}

		if( opt < OPTION_VAR_ARGS ) {
			if( opt < OPTION_WITH_ARGS ) {
				if( value != NULL ) {
					cam_slogf( _SLOGC_SIM_AHCI, _SLOG_ERROR, 0, 0, "%s: Unexpected argument for '%s'", __FUNCTION__, opts[ opt ] );
					status = EINVAL;
					break;
				}
			}
			else {
				if( (value == NULL) || (*value == '\0') ) {
					cam_slogf( _SLOGC_SIM_AHCI, _SLOG_ERROR, 0, 0, "%s: Missing argument for '%s'", __FUNCTION__, opts[ opt ] );
					status = EINVAL;
					break;
				}
			}
		}

		switch( opt ) {
			case OPTION_NO_BMSTR:					// nobmstr
				tgt->tflags &= ~( EIDE_TFLG_USE_UDMA );
				break;

			case OPTION_CHS_MODE:					// chs
				tgt->tflags &= ~EIDE_TFLG_USE_LBA;
				break;

			case OPTION_NON_REMOVABLE:				// nonremovable
				tgt->tflags &= ~EIDE_TFLG_REMOVABLE;
				break;

			case OPTION_PWR_DOWN_EXIT:				// pwrdn
				tgt->tflags |= EIDE_TFLG_PWRDOWN;
				break;

			case OPTION_SMART:						// smart
				tgt->tflags |= EIDE_TFLG_SMART;
				break;

			case OPTION_VERBOSE:					// verbose
				tgt->verbosity = strtoul( value, NULL, 0 );
				break;

			case OPTION_GEOMETRY:					// geometry
				status = eide_geometry( tgt, value );
				if( status != EOK ) {
					eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  Invalid geometry", __FUNCTION__ );
				}
				break;

			case OPTION_MULTIBLOCK_MODE:			// multiblk
				tgt->rw_multiple = strtoul( value, NULL, 0 );
				if( tgt->rw_multiple == 0 ) {
					tgt->tflags &= ~EIDE_TFLG_USE_MBLK;
					tgt->rw_multiple = 1;
				}
				break;

			case OPTION_WRITE_CACHE:				// wcache
				if( !strcmp( value, "on" ) ) {
					tgt->tflags |= EIDE_TFLG_WRITE_CACHE_ON;
				}
				else if( !strcmp( value, "off" ) ) {
					tgt->tflags |= EIDE_TFLG_WRITE_CACHE_OFF;
				}
				else {
					eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  Invalid wcache %s", __FUNCTION__, value );
					status = EINVAL;
				}
				break;

			case OPTION_READ_AHEAD:					// rahead
				if( !strcmp( value, "on" ) ) {
					tgt->tflags |= EIDE_TFLG_READ_AHEAD_ON;
				}
				else if( !strcmp( value, "off" ) ) {
					tgt->tflags |= EIDE_TFLG_READ_AHEAD_OFF;
				}
				else {
					eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  Invalid rahead %s", __FUNCTION__, value );
					status = EINVAL;
				}
				break;

			case OPTION_SPD:						// spd=xx set speed of SATA interface
				if( !strcmp( value, "gen1" ) ) {
					tgt->spd = SC_SPD_GEN1;
				}
				else if( !strcmp( value, "gen2" ) ) {
					tgt->spd = SC_SPD_GEN2;
				}
				else if( !strcmp( value, "gen3" ) ) {
					tgt->spd = SC_SPD_GEN3;
				}
				else {
					eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  Invalid port speed %s", __FUNCTION__, value );
					status = EINVAL;
				}
				break;

// options with variable args follow

			case OPTION_LBA48:						// lba48 enable/disable lba 48
				if( (value != NULL) && (strcmp( value, "off" ) == 0) ) {
					tgt->tflags &= ~EIDE_TFLG_USE_LBA48;
				}
				else {
					tgt->tflags |= EIDE_TFLG_USE_LBA48;
				}
				break;

			default:
				break;
		}
	}
	return( status );
}

// CAM entry point for SIM args
int eide_sim_args( char *options )
{
	SIM_HBA			*hba;
	SIM_EIDE_EXT	*ext;
	EIDE_TARGET		*tgt;
	char			*value;
	int				opt;
	int				val;
	int				port;
	int				status;

	enum {
		OPTION_WITHOUT_ARGS = 0,
			OPTION_NO_BMSTR = OPTION_WITHOUT_ARGS,

		OPTION_WITH_ARGS,
			OPTION_VERBOSE = OPTION_WITH_ARGS,
			OPTION_PORT_CONFIG,
			OPTION_NUM_PORTS,
			OPTION_PI_MASK,
			OPTION_RESET_TIME,

		OPTION_VAR_ARGS,
	};

    // interface specific eide options
	static char *opts[] = {
		[OPTION_NO_BMSTR]		= "nobmstr",

		[OPTION_VERBOSE]		= "verbose",
		[OPTION_PORT_CONFIG]	= "port",
		[OPTION_NUM_PORTS]		= "nports",
		[OPTION_PI_MASK]		= "pi",
		[OPTION_RESET_TIME]		= "rtime",
		NULL
	};

	if( *options == '\0' ) {		// called when command name includes the module name
		if( !eide_ctrl.nhba ) {		// since this is called last, if no hba's defined, then scan
			eide_ctrl.gflags |= EIDE_GFLG_SCAN;
		}
		return( CAM_SUCCESS );
	}

	if( eide_ctrl.gflags & EIDE_GFLG_SCAN ) {	// autoscan, can't define more
		return( CAM_FAILURE );
	}

	hba = eide_alloc_hba( );
	if( hba == NULL ) {
		return( CAM_FAILURE );
	}

	ext		= (SIM_EIDE_EXT *)hba->ext;
	status	= EOK;

	cam_slogf( _SLOGC_SIM_AHCI, _SLOG_INFO, 1, 1, "%s:  %s", __FUNCTION__, options );

	while( (*options != '\0') && (status == EOK) ) {
		opt = getsubopt( &options, opts, &value );
		if( opt == -1 ) {
			if( sim_drvr_options( hba, value ) == EOK ) {
				continue;
			}
			cam_slogf( _SLOGC_SIM_AHCI, _SLOG_ERROR, 0, 0, "%s: Invalid ahci option '%s'", __FUNCTION__, value );
			status = EINVAL;
			break;
		}

		if( opt < OPTION_VAR_ARGS ) {
			if( opt < OPTION_WITH_ARGS ) {
				if( value != NULL ) {
					cam_slogf( _SLOGC_SIM_AHCI, _SLOG_ERROR, 0, 0, "%s: Unexpected argument for '%s'", __FUNCTION__, opts[ opt ] );
					status = EINVAL;
					break;
				}
			}
			else {
				if( (value == NULL) || (*value == '\0') ) {
					cam_slogf( _SLOGC_SIM_AHCI, _SLOG_ERROR, 0, 0, "%s: Missing argument for '%s'", __FUNCTION__, opts[ opt ] );
					status = EINVAL;
					break;
				}
			}
		}

		switch( opt ) {

// options without args follow

			case OPTION_NO_BMSTR:			// nobmstr
				ext->eflags &= ~EIDE_EFLG_USE_BMSTR;
				break;

// options with args follow

			case OPTION_VERBOSE:			// verbose
				hba->verbosity = strtoul( value, NULL, 0 );
				for( port = 0; port < EIDE_MAX_TARGETS; port++ ) {
					tgt	= &ext->targets[port];
					if( !tgt->verbosity ) {
						tgt->verbosity = hba->verbosity;
					}
				}
				break;

			case OPTION_PORT_CONFIG:
				port = strtoul( value, NULL, 0 );
				if( (*options != '\0') && (port < EIDE_MAX_TARGETS) ) {
					status = eide_device_args( &options, &ext->targets[port] );
				}
				else {
					eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  Invalid port options", __FUNCTION__ );
					status = EINVAL;
				}
				break;

			case OPTION_NUM_PORTS:
				ext->n_ports = strtoul( value, NULL, 0 );
				if( (ext->n_ports == 0) || (ext->n_ports > EIDE_MAX_TARGETS) ) {
					eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  Invalid port options", __FUNCTION__ );
					status = EINVAL;
				}
				break;

			case OPTION_PI_MASK:
				ext->pi = strtoul( value, NULL, 0 );
				break;

			case OPTION_RESET_TIME:
				val = strtol( value, NULL, 0 );
				if( val > 1 ) {
					ext->reset_time = val;
				}
				break;

// options with variable args follow

			default:
				break;
		}
	}

		// sanity check nsgelm
	if( (hba->nsgelm == 0) || (hba->nsgelm > AHCI_NSGELM) ) {
		eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  Invalid sgelm %d, using dflt %d", __FUNCTION__, hba->nsgelm, AHCI_NSGELM );
		hba->nsgelm = AHCI_NSGELM;
	}

	if( !hba->cfg.Device_ID.DevID ) {
		if( !hba->cfg.IOPort_Base[0] || !hba->cfg.NumIRQs ) {
			eide_ctrl.gflags |= EIDE_GFLG_SCAN;
			if( !( ext->eflags & EIDE_EFLG_USE_BMSTR ) ) {
				eide_ctrl.gflags &= ~EIDE_GFLG_BMSTR;
			}
			eide_ctrl.verbosity = hba->verbosity;
			eide_ctrl.priority	= hba->priority;
		}
	}

	if( status != EOK ) {
		eide_free_hba( hba );
		eide_ctrl.gflags |= EIDE_GFLG_ARGS_ERR;
	}

	return( ( status == EOK ) ? CAM_SUCCESS : CAM_FAILURE );
}

int eide_bus_register( SIM_HBA *hba )
{
	static CAM_SIM_ENTRY eide_sim_entry = {
		.sim_init	= &eide_sim_init,
		.sim_action	= &eide_sim_action
	};
	path_id_t	path;

	path = xpt_bus_register( &eide_sim_entry, hba );
	if( path == -1 ) {
		return( CAM_FAILURE );
	}

	hba->pathid = path;
	if( path > eide_ctrl.pathid_max ) {
		eide_ctrl.pathid_max = path;
	}
	return( CAM_SUCCESS );
}

int eide_xpt_device_notify( SIM_HBA *hba, int op )
{
	SIM_EIDE_EXT	*ext;
	SIM_CONFIG_INFO *cfg;
	XPT_DEVICE		dev;
	uint32_t		idx;
	int				status;

	ext		= (SIM_EIDE_EXT *)hba->ext;
	cfg		= &hba->cfg;
	status	= EOK;

	memset( &dev, 0, sizeof( dev ) );

	if( ext->pci.dev_hdl ) {
		dev.type	= XPT_DEVICE_TYPE_PCI;
		dev.pci.bdf	= ext->pci.bdf;
		status = op ? xpt_device_register( &dev, 0, NULL ) : xpt_device_deregister( &dev );
		if( status ) {
			eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 0, "%s: xpt_device_%sregister failure BDF %d:%d:%d %s",
				__FUNCTION__, op ? "" : "de", PCI_BUS( ext->pci.bdf ), PCI_DEV( ext->pci.bdf ), PCI_FUNC( ext->pci.bdf ),
				strerror( status ) );
		}
	}
	else {
		dev.type		= XPT_DEVICE_TYPE_MMIO;
		for( idx = 0; idx < cfg->NumMemWindows; idx++ ) {
			dev.mmio.phys	= cfg->MemBase[idx];
			dev.mmio.len	= cfg->MemLength[idx];

			status = op ? xpt_device_register( &dev, 0, NULL ) : xpt_device_deregister( &dev );
			if( status ) {
				eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 0, "%s: xpt_device_%sregister phys 0x%"PRIx64" len %d failure %s",
					__FUNCTION__, op ? "" : "de", cfg->MemBase[idx], cfg->MemLength[idx], strerror( status ) );
			}
		}

		for( idx = 0; idx < cfg->NumIOPorts; idx++ ) {
			dev.mmio.phys	= cfg->IOPort_Base[idx];
			dev.mmio.len	= cfg->IOPort_Length[idx];
			status = op ? xpt_device_register( &dev, 0, NULL ) : xpt_device_deregister( &dev );
			if( status ) {
				eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 0, "%s: xpt_device_%sregister 0x%"PRIx64" len %dfailure %s",
					__FUNCTION__, op ? "" : "de", cfg->IOPort_Base[idx], cfg->IOPort_Length[idx], strerror( status ) );
			}
		}
	}

	return( status );
}

int eide_sim_attach( CAM_ENTRY *centry )
{
	SIM_HBA			*hba;
	SIM_HBA			*nhba;
	int				found;

	found = CAM_FALSE;

	if( ( eide_ctrl.gflags & EIDE_GFLG_ARGS_ERR ) ) {
		return( CAM_FAILURE );
	}

	eide_pci_init( );

	if( eide_ctrl.gflags & EIDE_GFLG_SCAN ) {
		eide_pci_scan( );						// scan for PCI controllers
	}
	else {
		for( hba = TAILQ_FIRST( &eide_ctrl.hlist ); hba; hba = nhba ) {
			nhba	= TAILQ_NEXT( hba, hlink );

			if( eide_pci_device( hba ) == CAM_SUCCESS ) {
				continue;
			}

			eide_xpt_device_notify( hba, CAM_TRUE );

			if( ahci_init( hba ) == CAM_SUCCESS ) {
				strlcpy( (char *)hba->cfg.Description, "AHCI (generic)", sizeof( hba->cfg.Description ) );
				continue;
			}

			eide_xpt_device_notify( hba, CAM_FALSE );

			eide_free_hba( hba );
		}
	}

	for( hba = TAILQ_FIRST( &eide_ctrl.hlist ); hba; hba = nhba ) {
		nhba	= TAILQ_NEXT( hba, hlink );
		hba->cam_funcs	= centry;
		if( ( hba->cfg.NumIOPorts || hba->cfg.NumMemWindows ) && ( eide_init( hba ) == CAM_SUCCESS ) ) {
			if( eide_bus_register( hba ) == CAM_SUCCESS ) {
				found = CAM_TRUE;
				continue;
			}
		}
		eide_sim_idetach( hba );
	}

    return( found ? CAM_SUCCESS : CAM_NO_HBA );
}

int eide_create_thread( pthread_t *tid, pthread_attr_t *aattr, void *(*func)(void *), void *arg, int priority, uint32_t *tstate, char *name )
{
	pthread_t			_tid;
	pthread_attr_t		*pattr;
	pthread_attr_t		attr;
	struct sched_param	param = {0};
	int					status;

	if( tid == NULL ) {
		tid = &_tid;
	}

	if( tstate ) {
		*tstate = EIDE_TSTATE_CREATING;
	}

	pattr = aattr;
	if( aattr == NULL ) {
		pattr = &attr;
		pthread_attr_init( &attr );
		pthread_attr_setschedpolicy( &attr, SCHED_RR );
		param.sched_priority = priority;
		pthread_attr_setschedparam( &attr, &param );
		pthread_attr_setinheritsched( &attr, PTHREAD_EXPLICIT_SCHED );
		pthread_attr_setdetachstate( &attr, PTHREAD_CREATE_DETACHED );
		pthread_attr_setstacksize( &attr, EIDE_STACK_SIZE );
	}

	status = pthread_create( tid, pattr, func, arg );
	if( status ) {
		return( status );
	}

	if( name ) {
#ifdef CAM_PTHREAD_SETNAME
#if ( _NTO_VERSION >= 632 )
		if( pthread_setname_np( *tid, name ) ) {
//			eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  pthread_setname_np %s", __FUNCTION__, strerror( status ) );
		}
#endif
#endif
	}

	if( tstate ) {
		pthread_sleepon_lock( );
		while( !( *tstate ) ) {
			pthread_sleepon_wait( tstate );
		}
		pthread_sleepon_unlock( );
		status = (*tstate == EIDE_TSTATE_INITIALIZED) ? EOK : EIO;
	}

	return( status );
}

// This function is called by the XPT to request that the SIM be initialized.
int eide_sim_init( SIM_HBA *hba, int path )
{
	pthread_attr_t		attr;
	struct sched_param	param = {0};

	if( hba->state ) {
		return( CAM_SUCCESS );
	}

	pthread_attr_init( &attr );
	pthread_attr_setschedpolicy( &attr, SCHED_RR );
	param.sched_priority = hba->priority;
	pthread_attr_setschedparam( &attr, &param );
	pthread_attr_setinheritsched( &attr, PTHREAD_EXPLICIT_SCHED );
	pthread_attr_setdetachstate( &attr, PTHREAD_CREATE_DETACHED );
	pthread_attr_setstacksize( &attr, EIDE_STACK_SIZE );

		// initialize SIM queue routines
	hba->simq = simq_init( hba->coid, hba, EIDE_MAX_TID, 1, 1, 2, EIDE_MAX_TID, hba->timeout );
	if( hba->simq ) {
		// create the interface thread and wait for it to
		// initialize/attach the interrupt routine
		if( eide_create_thread( &hba->tid, NULL, eide_driver_thread, hba, hba->priority, NULL, "eide_driver_thread" ) == EOK ) {
			pthread_sleepon_lock( );
			while( !hba->state ) {
				pthread_sleepon_wait( &hba->state );
			}
			pthread_sleepon_unlock( );
			if( hba->state == HBA_STATE_INITIALIZED ) {
				return( CAM_SUCCESS );
			}
		}
		else {
			eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  Unable to create driver thread", __FUNCTION__ );
		}
	}
	else {
		eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  simq_init failure", __FUNCTION__ );
	}

	eide_sim_idetach( hba );

	return( CAM_FAILURE );
}

int eide_sim_detach( void )
{
	SIM_HBA		*hba;
	SIM_HBA		*nhba;

	for( hba = TAILQ_FIRST( &eide_ctrl.hlist ); hba; hba = nhba ) {
		nhba	= TAILQ_NEXT( hba, hlink );
		eide_sim_idetach( hba );
	}

	return( CAM_SUCCESS );
}

int eide_error( EIDE_TARGET *tgt, int scsi_status, int cam_status )
{
	SIM_HBA			*hba;
	CCB_SCSIIO		*ccb;

	hba		= tgt->hba;
	ccb		= tgt->nexus;

	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  path=%d, device=%d cam_status=%d scsi_status=%d, status=%x, error=%x, cmd=%x",
		__FUNCTION__, (int)hba->pathid, 0, cam_status, scsi_status, mread8( tgt->regs.status), mread8( tgt->regs.error ), ccb->cam_cdb_io.cam_cdb_bytes[0] );

	eide_dump_regs( tgt );

		// reset the interface when BSY or DRQ is set
	if( ( mread8( tgt->regs.status ) & ( EIDE_STATUS_BSY | EIDE_STATUS_DRQ ) ) ) {
		eide_init_device( tgt, EIDE_INIT_RESET );
	}

	ccb->cam_ch.cam_status	= cam_status;
	ccb->cam_scsi_status	= scsi_status;
	eide_post_ccb( tgt, ccb );
	return( CAM_SUCCESS );
}

int eide_workspace_init( EIDE_TARGET *tgt, int sz )
{
	EIDE_WORKSPACE		*ws;
	SG_ELEM				*sg;
	char				*buf;
	mdl_t				*mdl;
	int					pg_size;

	ws		= &tgt->ws;
	pg_size	= eide_ctrl.pagesize;

	if( ws->buf && ( ws->sz >= sz ) ) {
		return( CAM_SUCCESS );
	}

	if( ws->buf ) {
		eide_free( ws->buf, ws->sz );
		ws->buf = NULL;
	}

	sz = CAM_ALIGN( sz, pg_size );
	sz = max( sz, ws->sz );

	buf = eide_alloc( sz );
	if( buf == MAP_FAILED ) {
		eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  Unable to alloc workspace", __FUNCTION__ );
		return( CAM_FAILURE );
	}

	ws->sz			= sz;
	ws->buf			= buf;
	sg				= ws->sgl;
	mdl				= ws->mdl;
	ws->ioreq.mdl	= mdl;

	for( ; sz; buf += pg_size, sz -= pg_size, sg++, mdl++ ) {
		sg->cam_sg_address	= CAM_DATA_PTR_P( buf );
		sg->cam_sg_count	= pg_size;
		mdl->vaddr			= buf;
		mdl->paddr			= cam_mphys( buf );
	}
	return( CAM_SUCCESS );
}
