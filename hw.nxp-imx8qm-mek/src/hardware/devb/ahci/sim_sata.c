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


// Module Description:   SATA interface

#include <sim_eide.h>


#ifdef EIDE_SATA_DEBUG
int sata_dump_regs( EIDE_TARGET *tgt )
{
	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 4, "%s: port %d, sstatus %x, serror %x, scontrol %x, sactive %x, snotification %x",
		__FUNCTION__, tgt->port, mread32( tgt->regs.sstatus ), mread32( tgt->regs.serror ), mread32( tgt->regs.scontrol ),
		mread32( tgt->regs.sactive ), tgt->regs.snotification ? mread32( tgt->regs.snotification ) : 0 );
	return( CAM_SUCCESS );
}
#endif

int sata_phy_wait( EIDE_TARGET *tgt, int tms )
{
	uint32_t	status;

	while( tms-- ) {					// wait for phy comm
		status = mread32( tgt->regs.sstatus );
		if( ( status & SS_DET_MSK ) == SS_DET_PHY_ONLINE ) {
			mwrite32( tgt->regs.serror, mread32( tgt->regs.serror ) );
#ifdef EIDE_SATA_DEBUG
			sata_dump_regs( tgt );
#endif
			ahci_parse_pssts( tgt, status );
			return( CAM_SUCCESS );
		}
		nanospin_ns( 1000000L );
	}

#ifdef EIDE_SATA_DEBUG
	sata_dump_regs( tgt );
#endif
	ahci_parse_pssts( tgt, mread32( tgt->regs.sstatus ) );

	return( CAM_FAILURE );
}

static int sata_phy_reset( EIDE_TARGET *tgt )
{
	int			cretry;

	cretry	= SATA_COMM_INIT_RETRIES;

	while( cretry-- ) {
		mwrite32( tgt->regs.scontrol, SC_IPM_DIS_PARTIAL_SLUMBER | SC_DET_RESET | tgt->spd );	// issue COMRESET
		delay( SATA_COMM_INIT_DELAY );
		mwrite32( tgt->regs.scontrol, SC_IPM_DIS_PARTIAL_SLUMBER | tgt->spd );
		if( sata_phy_wait( tgt, SATA_COMM_INIT_PWAIT ) == CAM_SUCCESS ) {
			eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:  port %d, requested spd 0x%x, actual spd 0x%x",
					__FUNCTION__, tgt->port, tgt->spd, mread32( tgt->regs.sstatus ) & SS_SPD_MSK );
			return( CAM_SUCCESS );
		}
	}
	return( CAM_FAILURE );
}

int sata_establish_comm( EIDE_TARGET *tgt )
{
	SIM_HBA			*hba;
	SIM_EIDE_EXT	*ext;
	int				timeo;
	int				cretry;

	timeo		= 0;
	cretry		= 0;
	hba			= tgt->hba;
	ext			= (SIM_EIDE_EXT *)hba->ext;
	tgt->tflags	&= ~( EIDE_TFLG_ATAPI | EIDE_TFLG_ATA );

	while( 1 ) {
#if 0
		if( ( mread32( tgt->regs.sstatus ) & SS_IPM_MSK ) != SS_IPM_ACTIVE ||
				( mread32( tgt->regs.scontrol ) & SC_DET_MSK ) != SC_DET_IDLE ) {
			if( sata_phy_reset( tgt ) != CAM_SUCCESS ) {
				return( CAM_FAILURE );
			}
		}
#else
		eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s:  sata_phy_reset path %d, port %d", __FUNCTION__, hba->pathid, tgt->port );
		if( sata_phy_reset( tgt ) != CAM_SUCCESS ) {
			return( CAM_FAILURE );
		}
#endif

		if( sata_phy_wait( tgt, SATA_COMM_INIT_PWAIT )  == CAM_FAILURE ) {
			eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  sata_phy_wait path %d, port %d, sstatus %x", __FUNCTION__, hba->pathid, tgt->port, mread32( tgt->regs.sstatus ) );
			return( CAM_FAILURE );
		}

		mwrite32( tgt->regs.serror, mread32( tgt->regs.serror ) );

		for( timeo = ext->reset_time * 20; timeo; timeo-- ) {		// wait rtime second for BSY bit clears, default is 40 second
			if( !( mread8( tgt->regs.status ) & EIDE_STATUS_BSY ) ) {
				tgt->tflags |= EIDE_TFLG_PRESENT;
				if( ( mread8( tgt->regs.cyllo ) == ATAPI_CYLLO_SIG ) &&
						( mread8( tgt->regs.cylhi ) == ATAPI_CYLHI_SIG ) ) {
					tgt->tflags |= EIDE_TFLG_ATAPI;
				}
				else {
					tgt->tflags |= EIDE_TFLG_ATA;
				}
				return( CAM_SUCCESS );
			}
			delay( 50 );
		}

		if( cretry++ * ext->reset_time >= EIDE_RESET_TIME ) {
			break;
		}

	}

	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  BSY timeout path %d, port %d, status %x", __FUNCTION__, hba->pathid, tgt->port, mread8( tgt->regs.status ) );
	return( CAM_FAILURE );
}

void *sata_device_connect( void *data )
{
	SIM_HBA			*hba;
	EIDE_TARGET		*tgt;

	tgt		= data;
	hba		= tgt->hba;

	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 2, "%s", __FUNCTION__ );

	if( ahci_port_reset( tgt ) == CAM_SUCCESS ) {
		if( ( eide_identify( tgt ) == CAM_SUCCESS ) && ( eide_workspace_init( tgt, EIDE_WS_SIZE ) == CAM_SUCCESS ) ) {
			tgt->tflags |= EIDE_TFLG_PRESENT;
			eide_init_device( tgt, EIDE_INIT_NORESET );
			xpt_async( AC_FOUND_DEVICES, hba->pathid, 0, 0, NULL, 0 );
		}
		else {
			eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 2, "%s:  identify failure", __FUNCTION__ );
		}
	}
	else {
		eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 2, "%s:  comm failure", __FUNCTION__ );
	}
	tgt->tflags &= ~EIDE_TFLG_ENUMERATING;
	return( NULL );
}

void *sata_device_disconnect( void *data )
{
	SIM_HBA			*hba;
	EIDE_TARGET		*tgt;

	tgt		= data;
	hba		= tgt->hba;

	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 2, "%s", __FUNCTION__ );
	xpt_async( AC_LOST_DEVICE, hba->pathid, tgt->port, 0, NULL, 0 );
	memset(&tgt->geometry, 0, sizeof(struct _eide_geometry));
	return( NULL );
}

void sata_enumerate_port( EIDE_TARGET *tgt, void *(*efunc)( void *tgt ) )
{
	SIM_HBA				*hba;
	int					status;

	hba	= tgt->hba;

	if( eide_ctrl.gflags & EIDE_GFLG_ENUMERATION ) {
		eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 2, "%s:  enumerating", __FUNCTION__ );
		return;
	}

	status = eide_create_thread( NULL, NULL, efunc, tgt, hba->priority, NULL, ( efunc == sata_device_connect ) ? "sata_device_connect" : "sata_device_disconnect" );
	if( status ) {
		eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s: pthread_create %s", __FUNCTION__, strerror( status ) );
	}
}
