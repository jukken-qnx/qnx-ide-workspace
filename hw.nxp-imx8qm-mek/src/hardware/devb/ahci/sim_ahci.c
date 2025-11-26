/*
 * $QNXLicenseC:
 * Copyright 2014, 2025, BlackBerry Limited. All rights reserved.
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

// Module Description:   AHCI interface

#include <sim_eide.h>

#ifdef EIDE_AHCI_DEBUG
EIDE_COMMAND eide_cmd_desc[] = {
{ .cmd = EIDE_CMD_MEDIA_EJECT, .desc = "Media Eject" },
{ .cmd = EIDE_CMD_ACK_MEDIA_CHNG, .desc = "Ack Media Change" },
{ .cmd = EIDE_CMD_BOOT_POST_BOOT, .desc = "Boot Post Boot" },
{ .cmd = EIDE_CMD_BOOT_PRE_BOOT, .desc = "Boot Pre Boot" },
{ .cmd = EIDE_CMD_CHECK_POWER_MODE, .desc = "Check Power Mode" },
{ .cmd = EIDE_CMD_DOOR_LOCK, .desc = "Door Lock" },
{ .cmd = EIDE_CMD_DOOR_UNLOCK, .desc = "Door Unlock" },
{ .cmd = EIDE_CMD_EXECUTE_DRV_DIAGS, .desc = "Execute Drive Diag" },
{ .cmd = EIDE_CMD_DOWNLOAD_MICROCODE, .desc = "Download Microcode" },
{ .cmd = EIDE_CMD_FORMAT_TRACK, .desc = "Format Track" },
{ .cmd = EIDE_CMD_ATA_IDENTIFY, .desc = "ATA Identify" },
{ .cmd = EIDE_CMD_IDLE, .desc = "Idle" },
{ .cmd = EIDE_CMD_IDLE_IMMEDIATE, .desc = "Idle Immediate" },
{ .cmd = EIDE_CMD_INIT_DRV_PARMS, .desc = "Init Drive Parms" },
{ .cmd = EIDE_CMD_NOP, .desc = "NOP" },
{ .cmd = EIDE_CMD_ATAPI_PKT_CMD, .desc = "ATAPI Pkt Cmd" },
{ .cmd = EIDE_CMD_ATAPI_IDENTIFY, .desc = "ATAPI Identify" },
{ .cmd = EIDE_CMD_SERVICE, .desc = "Service" },
{ .cmd = EIDE_CMD_SMART, .desc = "SMART" },
{ .cmd = EIDE_CMD_READ_LOG_EXT, .desc = "Read Log Ext" },
{ .cmd = EIDE_CMD_WRITE_LOG_EXT, .desc = "Write Log Ext" },
{ .cmd = EIDE_CMD_ATAPI_SOFT_RESET, .desc = "ATAPI Soft Reset" },
{ .cmd = EIDE_CMD_READ_BUFFER, .desc = "Read Buffer" },
{ .cmd = EIDE_CMD_READ_DMA_QUEUED, .desc = "Read DMA Queued w/retry" },
{ .cmd = EIDE_CMD_READ_DMA_QUEUED_EXT, .desc = "Read DMA Queued Ext" },
{ .cmd = EIDE_CMD_READ_DMA, .desc = "Read DMA w/retry" },
{ .cmd = EIDE_CMD_READ_DMA_R, .desc = "Read DMA wo/retry" },
{ .cmd = EIDE_CMD_READ_DMA_EXT, .desc = "Read DMA Ext" },
{ .cmd = EIDE_CMD_READ_LONG, .desc = "Read Long w/retry" },
{ .cmd = EIDE_CMD_READ_LONG_R, .desc = "Read Long wo/retry" },
{ .cmd = EIDE_CMD_READ_MULTIPLE, .desc = "Read Multiple" },
{ .cmd = EIDE_CMD_READ_MULTIPLE_EXT, .desc = "Read Multiple Ext" },
{ .cmd = EIDE_CMD_READ_SECTORS, .desc = "Read Sectors w/retry" },
{ .cmd = EIDE_CMD_READ_SECTORS_R, .desc = "Read Sectors wo/retry" },
{ .cmd = EIDE_CMD_READ_SECTORS_EXT, .desc = "Read Sectors Ext" },
{ .cmd = EIDE_CMD_READ_VER_SECTORS, .desc = "Read Verify Sectors w/retry" },
{ .cmd = EIDE_CMD_READ_VER_SECTORS_R, .desc = "Read Verify Sectors wo/retry" },
{ .cmd = EIDE_CMD_READ_VER_SECTORS_EXT, .desc = "Read Verify Sectors Ext" },
{ .cmd = EIDE_CMD_RECALIBRATE, .desc = "Recalibrate" },
{ .cmd = EIDE_CMD_SEEK, .desc = "Seek" },
{ .cmd = EIDE_CMD_SET_FEATURE, .desc = "Set Feature" },
{ .cmd = EIDE_CMD_SET_MULTIPLE_MODE, .desc = "Set Multiple Mode" },
{ .cmd = EIDE_CMD_SLEEP, .desc = "Sleep" },
{ .cmd = EIDE_CMD_STANDBY, .desc = "Standby" },
{ .cmd = EIDE_CMD_STANDBY_IMMEDIATE, .desc = "Standby Immediate" },
{ .cmd = EIDE_CMD_WRITE_BUFFER, .desc = "Write Buffer" },
{ .cmd = EIDE_CMD_WRITE_DMA, .desc = "Write DMA w/retry" },
{ .cmd = EIDE_CMD_WRITE_DMA_R, .desc = "Write DMA wo/retry" },
{ .cmd = EIDE_CMD_WRITE_DMA_EXT, .desc = "Write DMA Ext" },
{ .cmd = EIDE_CMD_WRITE_DMA_QUEUED, .desc = "Write DMA Queued" },
{ .cmd = EIDE_CMD_WRITE_DMA_QUEUED_EXT, .desc = "Write DMA Queued Ext" },
{ .cmd = EIDE_CMD_WRITE_LONG, .desc = "Write Long w/retry" },
{ .cmd = EIDE_CMD_WRITE_LONG_R, .desc = "Write Long wo/retry" },
{ .cmd = EIDE_CMD_WRITE_MULTIPLE, .desc = "Write Multiple" },
{ .cmd = EIDE_CMD_WRITE_MULTIPLE_EXT, .desc = "Write Multiple Ext" },
{ .cmd = EIDE_CMD_SAME, .desc = "Same" },
{ .cmd = EIDE_CMD_WRITE_SECTORS, .desc = "Write Sectors w/retry" },
{ .cmd = EIDE_CMD_WRITE_SECTORS_R, .desc = "Write Sectors wo/retry" },
{ .cmd = EIDE_CMD_WRITE_SECTORS_EXT, .desc = "Write Sectors Ext" },
{ .cmd = EIDE_CMD_WRITE_VERIFY, .desc = "Write Verify" },
{ .cmd = EIDE_CMD_FLUSH_CACHE, .desc = "Flush Cache" },
{ .cmd = EIDE_CMD_FLUSH_CACHE_EXT, .desc = "Flush Cache Ext" },
{ .cmd = EIDE_CMD_READ_NATIVE_MAX_ADDR, .desc = "Read Native Max Addr" },
{ .cmd = EIDE_CMD_READ_NATIVE_MAX_ADDR_EXT, .desc = "Read Native Max Addr Ext" },
{ .cmd = EIDE_CMD_REQUEST_SENSE, .desc = "Request Sense" },
{ .cmd = EIDE_CMD_GET_MEDIA_STATUS, .desc = "Get Media Status" },
{ .cmd = EIDE_CMD_DATA_SET_MGNT, .desc = "Data Set Mgnt" },
{ .cmd = 0, .desc = NULL } };

char *eide_cmd_description( int cmd )
{
	EIDE_COMMAND	*c;

	c = eide_cmd_desc;
	for( ; c->desc; c++ ) {
		if( c->cmd == cmd ) {
			return( c->desc );
		}
	}
	return( "UNKNOWN" );
}
#endif

static void ahci_fis_to_tf( ATA_TASKFILE *tf, uint8_t *fis )
{
	tf->status		= fis[2];
	tf->error		= fis[3];
	tf->lbal		= fis[4];
	tf->lbam		= fis[5];
	tf->lbah		= fis[6];
	tf->device		= fis[7];
	tf->hob_lbal	= fis[8];
	tf->hob_lbam	= fis[9];
	tf->hob_lbah	= fis[10];
	tf->seccnt		= fis[12];
	tf->hob_seccnt	= fis[13];
}

static void ata_tf_to_fis( ATA_TASKFILE *tf, uint8_t *fis, uint8_t pm , uint8_t cmd)
{
#define FIS_RH2D		0x27
#define FIS_RH2D_SIZE	5		// 5 Dwords
#define FIS_RH2D_CMD	0x80
	fis[0] = FIS_RH2D;			// Register - Host to Device
	fis[1] = ( (cmd)? FIS_RH2D_CMD : 0 ) | ( pm & 0xf );
	fis[2] = tf->command;
	fis[3] = tf->feature;
	fis[4] = tf->lbal;
	fis[5] = tf->lbam;
	fis[6] = tf->lbah;
	fis[7] = tf->device;
	fis[8] = tf->hob_lbal;
	fis[9] = tf->hob_lbam;
	fis[10] = tf->hob_lbah;
	fis[11] = tf->hob_feature;
	fis[12] = tf->seccnt;
	fis[13] = tf->hob_seccnt;
	fis[14] = 0;
	fis[15] = tf->control;
	fis[16] = 0;
	fis[17] = 0;
	fis[18] = 0;
	fis[19] = 0;
}

void ata_fis_to_tf( EIDE_TARGET *tgt, ATA_TASKFILE *tf )
{
	ahci_fis_to_tf( tf, (uint8_t *)&tgt->aport->rfis.rd2hfis );
}

void ahci_parse_pssts( EIDE_TARGET *tgt, uint32_t sstatus )
{
	static const uint32_t ss_det_msk_bits[SS_DET_MSK_MAX] = {
		SS_DET_NO_DEVICE, SS_DET_DEV_PRESENT, SS_DET_PHY_ONLINE, SS_DET_PHY_OFFLINE
	};
	static const char *ss_det_msk_str[SS_DET_MSK_MAX] = {
		"no device, phy down", "dev present, pwy down",
		"dev present, phy up", "phy offline"
	};
	static const uint32_t ss_spd_msk_bits[SS_SPD_MSK_MAX] = {
		SS_SPD_GEN1, SS_SPD_GEN2, SS_SPD_GEN3
	};
	static const char *ss_spd_msk_str[SS_SPD_MSK_MAX] = {
		"1.5 Gbps", "3.0 Gbps", "6.0 Gbps"
	};
	static const uint32_t ss_ipm_msk_bits[SS_IPM_MSK_MAX] = {
		SS_IPM_NO_DEVICE, SS_IPM_ACTIVE, SS_IPM_PARTIAL, SS_IPM_SLUMBER
	};
	static const char *ss_ipm_msk_str[SS_IPM_MSK_MAX] = {
		"no device", "active", "partial", "slumber"
	};
	char		cspeed[AHCI_CSPEED_SIZE];
	char		sstat[AHCI_SSTAT_SIZE];
	char		pwr[AHCI_PWR_SIZE];
	uint32_t	idx;

	for( idx = 0; idx < SS_DET_MSK_MAX; idx++ ) {
		if( ( sstatus & SS_DET_MSK ) == ss_det_msk_bits[idx] ) {
			strlcpy( sstat, ss_det_msk_str[idx], AHCI_SSTAT_SIZE );
			break;
		}
	}
	if( idx == SS_DET_MSK_MAX ) {
		strlcpy( sstat, "error", AHCI_SSTAT_SIZE );
	}

	for( idx = 0; idx < SS_SPD_MSK_MAX; idx++ ) {
		if( ( sstatus & SS_SPD_MSK ) == ss_spd_msk_bits[idx] ) {
			strlcpy( cspeed, ss_spd_msk_str[idx], AHCI_CSPEED_SIZE );
			break;
		}
	}
	if( idx == SS_SPD_MSK_MAX ) {
		strlcpy( cspeed, "error", AHCI_CSPEED_SIZE );
	}

	for( idx = 0; idx < SS_IPM_MSK_MAX; idx++ ) {
		if( ( sstatus & SS_IPM_MSK ) == ss_ipm_msk_bits[idx] ) {
			strlcpy( pwr, ss_ipm_msk_str[idx], AHCI_PWR_SIZE );
			break;
		}
	}
	if( idx == SS_IPM_MSK_MAX ) {
		strlcpy( pwr, "error", AHCI_PWR_SIZE );
	}

	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1,
				"devb-ahci device detection (DET): %s, speed (SPD): %s, power (IPM): %s ", sstat, cspeed, pwr );
}

// return position of MSB
int fls( int val )
{
	int		idx;

	idx = 32;
	while( val ) {
		if( val & 0x80000000u ) return( idx );
		val <<= 1;
		idx--;
	}
	return( 0 );
}

static int ahci_dump_regs( SIM_HBA *hba )
{
	SIM_EIDE_EXT	*ext;
	uint32_t		port;

	ext			= (SIM_EIDE_EXT *)hba->ext;

	eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 4, "%s: CAP %x, GHC %x, IS %x, PI %x, VS %x, CCC_CTL %x, CCC_PORTS %x, EM_LOC %x, EM_CTL %x, CAP2 %x",
		__FUNCTION__, mread32( ext->pci.base + AHCI_CAP ), mread32( ext->pci.base + AHCI_GHC ),
		mread32( ext->pci.base + AHCI_IS ), mread32( ext->pci.base + AHCI_PI ),
		mread32( ext->pci.base + AHCI_VS ), mread32( ext->pci.base + AHCI_CCC_CTL ),
		mread32( ext->pci.base + AHCI_CCC_PORTS ), mread32( ext->pci.base + AHCI_EM_LOC ),
		mread32( ext->pci.base + AHCI_EM_CTL ),
		mread32( ext->pci.base + AHCI_CAP2 ) );

	for( port = 0; port < ext->n_ports; port++ ) {
		if( !( ext->pi & ( 1 << port ) ) ) {
			continue;
		}
		eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 4, "%s   port %d: CLB %x, CLBU %x, FB %x, FBU %x, PIS %x, PIE %x, CMD %x, TFD %x, SIG %x, SSTS %x, SCTL %x, SERR %x  SATC %x, CI %x",
				__FUNCTION__, port,
				mread32( ext->pci.base + AHCI_CLB( port ) ), mread32( ext->pci.base + AHCI_CLBU( port ) ),
				mread32( ext->pci.base + AHCI_FB( port ) ), mread32( ext->pci.base + AHCI_FBU( port ) ),
				mread32( ext->pci.base + AHCI_PIS( port ) ), mread32( ext->pci.base + AHCI_PIE( port ) ),
				mread32( ext->pci.base + AHCI_CMD( port ) ), mread32( ext->pci.base + AHCI_TFD( port ) ),
				mread32( ext->pci.base + AHCI_SIG( port ) ), mread32( ext->pci.base + AHCI_SSTS( port ) ),
				mread32( ext->pci.base + AHCI_SCTL( port ) ), mread32( ext->pci.base + AHCI_SERR( port ) ),
				mread32( ext->pci.base + AHCI_SACT( port ) ), mread32( ext->pci.base + AHCI_CI( port ) ) );
	}

	return( CAM_SUCCESS );
}

__attribute__((used))
static int ahci_hc_reset( SIM_HBA *hba )
{
	SIM_EIDE_EXT	*ext;
	int				timeo;
	uint32_t		pid;

	ext			= (SIM_EIDE_EXT *)hba->ext;
	pid			= PCI_VID_ULi_Corporation | ( PCI_DEVICE_ID_AL_M5287_SATA << 16 );

	mwrite32( ext->pci.base + AHCI_GHC, 0 );
	mwrite32( ext->pci.base + AHCI_GHC, AHCI_GHC_HR );

	if( ( hba->cfg.Device_ID.DevID == pid ) && ( hba->cfg.Device_ID.SerialNum == 2 ) ) {
		// ULi 5287 doesn't properly handle reset
		mwrite32( ext->pci.base + AHCI_GHC, 0 );
	}

	for( timeo = 200; timeo; timeo-- ) {		// wait up to 1s for reset to complete
		if( !( mread32( ext->pci.base + AHCI_GHC ) & AHCI_GHC_HR ) ) {
			mwrite32( ext->pci.base + AHCI_GHC, AHCI_GHC_AE );
			return( CAM_SUCCESS );
		}
		delay( 5 );
	}
	eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 2, "%s:  failure path %d", __FUNCTION__, hba->pathid );
	return( CAM_FAILURE );
}

static int ahci_disable_port( EIDE_TARGET *tgt )
{
	SIM_HBA			*hba;
	SIM_EIDE_EXT	*ext;
	uint32_t		port;
	int				timeo;

	hba		= tgt->hba;
	ext		= (SIM_EIDE_EXT *)hba->ext;
	port	= tgt->port;

	mwrite32( ext->pci.base + AHCI_CMD( port ),
		mread32( ext->pci.base + AHCI_CMD( port ) ) &
		~( AHCI_CMD_FRE | AHCI_CMD_ST ) );

	for( timeo = 100; timeo; timeo-- ) {		// wait up to 500ms for CR/FR to clear
		if( !( mread32( ext->pci.base + AHCI_CMD( port ) ) & ( AHCI_CMD_CR | AHCI_CMD_FR ) ) ) {
			return( CAM_SUCCESS );
		}
		delay( 5 );
	}
	return( CAM_FAILURE );
}

int ahci_interrupt( EIDE_TARGET *tgt )
{
	SIM_HBA			*hba;
	SIM_EIDE_EXT	*ext;
	uint32_t		is;
	uint32_t		ci;
	uint32_t		port;
	uint32_t		serror;
	int				tag;

	hba		= tgt->hba;
	ext		= (SIM_EIDE_EXT *)hba->ext;
	port	= tgt->port;
	tag		= AHCI_DFLT_TAG;

#ifdef EIDE_AHCI_DEBUG
	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 2, "%s:  port %x, is %x", __FUNCTION__, port, mread32( ext->pci.base + AHCI_PIS( port ) ) );
#endif

	is = mread32( ext->pci.base + AHCI_PIS( port ) );
	mwrite32( ext->pci.base + AHCI_PIS( port ), is );
	serror = mread32( ext->pci.base + AHCI_SERR( port ) );
	mwrite32( ext->pci.base + AHCI_SERR( port ), serror );

	if( ( is & ( AHCI_ISE_CPD | AHCI_ISE_PRC | AHCI_ISE_PC ) ) ) {
		eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 2, "%s:	port %d changed: is %x, tflags %x", __FUNCTION__, port, is, tgt->tflags );
	}

	if( ( is & AHCI_ISE_PC ) && !( tgt->tflags & EIDE_TFLG_PRESENT ) ) {			// Device connected
#ifdef EIDE_AHCI_DEBUG
		eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 2, "%s:  port %x device connected", __FUNCTION__, port );
#endif
		if( !( tgt->tflags & EIDE_TFLG_ENUMERATING ) ) {
			tgt->tflags |= EIDE_TFLG_ENUMERATING;
			sata_enumerate_port( tgt, sata_device_connect );
		}
	}
	else if( ( ( is & AHCI_ISE_PRC ) && ( tgt->tflags & EIDE_TFLG_PRESENT ) ) ) {	// Device disconnected
#ifdef EIDE_AHCI_DEBUG
		eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 2, "%s:  port %x device disconnected", __FUNCTION__, port );
#endif
		tgt->tflags &= ~EIDE_TFLG_PRESENT;
		if( !( tgt->tflags & EIDE_TFLG_ENUMERATING ) ) {
			sata_enumerate_port( tgt, sata_device_disconnect );
		}
	}
	else {
		// nothing
	}

	if( ( is & AHCI_ISE_FATAL_MSK ) ) {
		if( ( is & (AHCI_ISE_TFE | AHCI_ISE_OF) ) ) {
			uint32_t	cmd;
			int			timeout = 500;

			cmd = mread32( ext->pci.base + AHCI_CMD( port ) );
			mwrite32( ext->pci.base + AHCI_CMD( port ), cmd & ~AHCI_CMD_ST );	// clear CI
			// wait for engine to be stopped within 500ms.
			while( ( mread32( ext->pci.base + AHCI_CMD( port ) ) & AHCI_CMD_CR ) && timeout-- ) {
				delay( 1 );
			}
			// at this point CI register should be cleared
			mwrite32( ext->pci.base + AHCI_CMD( port ), cmd | AHCI_CMD_ST );
		}
		else {
			if( ( is & AHCI_ISE_IF ) ) {		// Fatal interface error
				eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  ISE_IF path %d, port %d", __FUNCTION__, hba->pathid, tgt->port );
			}
			if( ( is & AHCI_ISE_HBF ) ) {		// Host Bus error
				eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  ISE_HBF path %d, port %d", __FUNCTION__, hba->pathid, tgt->port );
			}
			if( ( is & AHCI_ISE_HBD ) ) {		// Host Data error
				eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  ISE_HBD path %d, port %d", __FUNCTION__, hba->pathid, tgt->port );
			}
			eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  IS: %x, SERR %x", __FUNCTION__, is, serror );
			ahci_dump_regs(hba);
			ahci_port_reset( tgt );
		}
	}

		// command completion
	ci = mread32( ext->pci.base + AHCI_CI( port ) );
	if( !( ci & ( 1 << tag ) ) || ( is & AHCI_ISE_FATAL_MSK ) ) {
		tgt->status	= mread8( tgt->regs.status );
		tgt->error	= ( tgt->status & EIDE_STATUS_ERR ) ? mread8( tgt->regs.error ) : 0;
		if( !( tgt->status & EIDE_STATUS_ERR) && ( is & AHCI_ISE_FATAL_MSK ) ) {
			//in case of fatal error, force error bits
			tgt->status = 0xFF;
		}
		if( tgt->nfcnp && tgt->nexus ) {
			tgt->nfcnp( tgt );
		}
	}

	return( CAM_SUCCESS );
}

#ifndef BS_AHCI_SETUP_PRD
int ahci_setup_prd( EIDE_TARGET *tgt, AHCI_PRD *prd, SG_ELEM *sge, int nsg )
{
	SIM_HBA			*hba;
	SIM_EIDE_EXT	*ext;
	uint64_t        dba_x;
	int				sgc;

	hba	= tgt->hba;
	ext = (SIM_EIDE_EXT *)hba->ext;

	for( sgc = nsg ; sgc; prd++, sgc--, sge++ ) {
		if( ( sge->cam_sg_address & AHCI_PRD_DBA_ALIGN ) ) {
			return( 0 );
		}
        if( pci_dma_addr_translate( ext->pci.dev_hdl, sge->cam_sg_address, sge->cam_sg_count, &dba_x ) != EOK ) {
            return( 0 );
        }
		prd->dbau	= ENDIAN_LE32( dba_x >> 32 );
		prd->dba	= ENDIAN_LE32( dba_x & 0xffffffffUL );
		prd->dbc	= ENDIAN_LE32( sge->cam_sg_count - 1 );
	}
	prd--;

	prd->dbc |= ENDIAN_LE32( AHCI_PRD_IOC );

	return( nsg );
}
#endif

static int ahci_enable_intr( EIDE_TARGET *tgt )
{
	SIM_HBA				*hba;
	SIM_EIDE_EXT		*ext;
	uint32_t			port;

	hba		= tgt->hba;
	ext		= (SIM_EIDE_EXT *)hba->ext;
	port	= tgt->port;

	mwrite32( ext->pci.base + AHCI_PIS( port ),
			mread32( ext->pci.base + AHCI_PIS( port ) ) );
	mwrite32( ext->pci.base + AHCI_SERR( port ),
			mread32( ext->pci.base + AHCI_SERR( port ) ) );

	mwrite32( ext->pci.base + AHCI_PIE( port ), AHCI_ISE_IEN );
	return( CAM_SUCCESS );
}

static int ahci_disable_intr( EIDE_TARGET *tgt )
{
	SIM_HBA				*hba;
	SIM_EIDE_EXT		*ext;
	uint32_t			port;

	hba		= tgt->hba;
	ext		= (SIM_EIDE_EXT *)hba->ext;
	port	= tgt->port;

	mwrite32( ext->pci.base + AHCI_PIE( port ), 0 );
	mwrite32( ext->pci.base + AHCI_PIS( port ),
			mread32( ext->pci.base + AHCI_PIS( port ) ) );
	mwrite32( ext->pci.base + AHCI_SERR( port ),
			mread32( ext->pci.base + AHCI_SERR( port ) ) );

	return( CAM_SUCCESS );
}

static int ahci_cmd_wait( EIDE_TARGET *tgt, int wtime, int tag )
{
	SIM_HBA				*hba;
	SIM_EIDE_EXT		*ext;
	EIDE_REGS			*regs;
	uint32_t			cnt;
	uint32_t			cmd;
	uint32_t			port;
	int					rstat;
	uint8_t				status;

	hba		= tgt->hba;
	ext		= (SIM_EIDE_EXT *)hba->ext;
	port	= tgt->port;
	rstat	= CAM_FAILURE;
	regs	= &tgt->regs;
	status	= 0;

	if( !wtime ) {
		wtime = 2;
	}

	if( !( mread32( ext->pci.base + AHCI_CI( port ) ) & ( 1 << tag ) ) ) {
		return( CAM_SUCCESS );
	}

	for( cnt = wtime * 100; cnt; cnt-- ) {
		delay( 10 );
		status = mread8( regs->status );
//		eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  ci %x, status %x", __FUNCTION__, mread32( ext->pci.base + AHCI_CI( port ) ), tgt->status );
		if( !( mread32( ext->pci.base + AHCI_CI( port ) ) & ( 1 << tag ) ) ) {
			rstat = CAM_SUCCESS;
			break;
		}
		if( ( status != 0x7f ) && ( ( status & ( EIDE_STATUS_BSY | EIDE_STATUS_ERR ) ) == EIDE_STATUS_ERR ) ) {
			break;
		}
		delay( 10 );
	}

	tgt->error	= 0;
	tgt->status	= status;

	if( ( status & EIDE_STATUS_ERR ) ) {
		tgt->error	= mread8( regs->error );
		cmd			= mread32( ext->pci.base + AHCI_CMD( tgt->port ) );
		mwrite32( ext->pci.base + AHCI_CMD( tgt->port ), cmd & ~AHCI_CMD_ST );
		mwrite32( ext->pci.base + AHCI_CMD( tgt->port ), cmd | AHCI_CMD_ST );
//		eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s:  status %x, error %x", __FUNCTION__, tgt->status, tgt->error );
	}

	return( rstat );
}

int ahci_command( EIDE_TARGET *tgt, ATA_TASKFILE *tf, uint8_t *acmd, uint32_t alen, SG_ELEM *sge, int sgc, int timeo )
{
	SIM_HBA			*hba;
	SIM_EIDE_EXT	*ext;
	AHCI_CTBL		*ctbl;
	AHCI_CHDR		*chdr;
	int				tag;
	int				rstat;

	hba		= tgt->hba;
	ext		= (SIM_EIDE_EXT *)hba->ext;
	tag		= AHCI_DFLT_TAG;
	rstat	= CAM_SUCCESS;

#ifdef EIDE_AHCI_DEBUG
	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s: port %d, timeo %x, cmd %s",
			__FUNCTION__, tgt->port, timeo, eide_cmd_description( tf->command ) );

	eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "  cmd %x, feat %x:%x, lbal %x:%x, lbam %x:%x, lbah %x:%x, seccnt %x:%x, dev %x, cntl %x",
		tf->command, tf->hob_feature, tf->feature, tf->hob_lbal, tf->lbal, tf->hob_lbam, tf->lbam, tf->hob_lbah, tf->lbah,
		tf->hob_seccnt, tf->seccnt, tf->device, tf->control );

#endif

	if( eide_waitnbusy( tgt, 15 * 1000L ) ) {				// wait for !BSY
		eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s: Busy timeout", __FUNCTION__ );
		return( CAM_FAILURE );
	}

	chdr = &tgt->aport->clst[tag];
	ctbl = &tgt->aport->ctbl[tag];

	if( sgc ) {
		sgc = ahci_setup_prd( tgt, ctbl->prdt, sge, sgc );
		if( sgc == 0 ) {
//			eide_slogf( tgt, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s: ahci_setup_prd failed", __FUNCTION__ );
			return( CAM_FAILURE );
		}
	}

		// taskfile to fis
	tgt->cmd = tf->command;
	ata_tf_to_fis( tf, ctbl->cfis, 0, 1 );
	if( ( acmd != NULL ) && ( tf->tflags & ATA_TF_ATAPI ) ) {
		memcpy( ctbl->acmd, acmd, alen );
	}

	chdr->prdtl_copts = ENDIAN_LE32( AHCI_CHDR_PRDTL( sgc ) |
					( ( tf->tflags & ATA_TF_DIR_OUT ) ? AHCI_CHDR_WRITE : 0 ) |
					( ( tf->tflags & ATA_TF_ATAPI ) ? AHCI_CHDR_ATAPI : 0 ) |
					FIS_RH2D_SIZE );
	chdr->prdbc = 0;

	bus_sync( hba );

		// clear active
	mwrite8( tgt->regs.sactive, mread8( tgt->regs.sactive ) & ( 1 << tag ) );

		// issue command
	mwrite32( ext->pci.base + AHCI_CI( tgt->port ), 1 << tag );

	switch( tf->tflags & ATA_TF_TYPE_MSK ) {
		case ATA_TF_INTR_WAIT:
		case ATA_TF_BUSY_WAIT:
			ahci_disable_intr( tgt );
			if( hba->simq ) {
				simq_timer_settime( hba->simq, SIMQ_TIMER_DISABLE );
			}
			nanospin_ns( 100 * 1000 );
			if( ( rstat = ahci_cmd_wait( tgt, timeo, 0 ) ) ) {
			}
			ahci_enable_intr( tgt );
			if( hba->simq ) {
				simq_timer_settime( hba->simq, SIMQ_TIMER_ENABLE );
			}
			break;

		case ATA_TF_IMMEDIATE:				// issue command and return
			break;

		default:
			break;
	}
	return( rstat );
}

int ahci_dinit( SIM_HBA *hba )
{
	SIM_EIDE_EXT	*ext;
	EIDE_TARGET		*tgt;
	uint32_t		port;
	uint32_t		sctl;

	ext		= (SIM_EIDE_EXT *)hba->ext;
	tgt		= NULL;

	if( ext->pci.base ) {
			// disable interrupts
		mwrite32( ext->pci.base + AHCI_GHC,
			mread32( ext->pci.base + AHCI_GHC ) & ~AHCI_GHC_IE );

		for( port = 0; port < ext->n_ports; port++ ) {	// free port resources
			tgt		= &ext->targets[port];
			if( tgt->aport ) {
				ahci_disable_port( tgt );
				eide_free( tgt->aport, sizeof( AHCI_PORT ) );
					// disable the SATA interface and put PHY off-line
				sctl = mread32( ext->pci.base + AHCI_SCTL( port ) );
				sctl = ( sctl & SC_SPD_MSK ) | SC_IPM_DIS_PARTIAL_SLUMBER | SC_DET_DISABLE;
				mwrite32( ext->pci.base + AHCI_SCTL( port ), sctl );
			}
		}

		if( ext->pci.base_type == EIDE_BAR_TYPE_MEMORY ) {
			munmap_device_memory( (void*) ext->pci.base, hba->cfg.MemLength[0] );
		}
		else if( ext->pci.base_type == EIDE_BAR_TYPE_IO ) {
			munmap_device_io( ext->pci.base, hba->cfg.IOPort_Length[0] );
		}
		else {
			// nothing
		}
	}

	if( bs_dinit( hba ) ) {
	}

	return( CAM_SUCCESS );
}

int ahci_port_reset( EIDE_TARGET *tgt )
{
	SIM_HBA			*hba;
	SIM_EIDE_EXT	*ext;
	uint32_t		port;
	int				status;

	hba		= tgt->hba;
	ext		= (SIM_EIDE_EXT *)hba->ext;
	port	= tgt->port;
	ahci_disable_intr( tgt );
	ahci_disable_port( tgt );

		// enable FIS reception and spinup device
	mwrite32( ext->pci.base + AHCI_CMD( port ), AHCI_CMD_FRE );
	mwrite32( ext->pci.base + AHCI_CMD( port ), AHCI_CMD_FRE | AHCI_CMD_SUD );

	status = sata_establish_comm( tgt );

		// clear interrupts
	mwrite32( ext->pci.base + AHCI_PIS( port ), mread32( ext->pci.base + AHCI_PIS( port ) ) );

	if( status == CAM_SUCCESS ) {	// start port if we have established comm
		mwrite32( ext->pci.base + AHCI_CMD( port ),
				AHCI_CMD_ACTIVE | AHCI_CMD_FRE | AHCI_CMD_POD | AHCI_CMD_SUD | AHCI_CMD_ST );
	}

	ahci_enable_intr( tgt );

	return( status );
}

static int intel_init( SIM_HBA *hba )
{
    SIM_EIDE_EXT    *ext;
    pci_bdf_t       bdf;
    pci_vid_t       vid;
    pci_did_t       did;
    uint8_t			mv;
    pci_err_t       pci_err;

	ext			= (SIM_EIDE_EXT *)hba->ext;
    bdf         = ext->pci.bdf;
	vid			= hba->cfg.Device_ID.DevID & 0xffff;
	did			= hba->cfg.Device_ID.DevID >> 16;

	pci_err = pci_device_cfg_rd8( bdf, INTEL_MAP, &mv );
	if( pci_err != PCI_ERR_OK ) {
        eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 2,
            "%s:  Failure to read config %x : %s",
            __FUNCTION__, INTEL_MAP, pci_strerror( pci_err ) );
	}
	eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 2,
        "%s: Intel vid %x, did %x, BDF B%u:D%u:F%u, Map 0x%x",
        __FUNCTION__, vid, did, PCI_BUS(bdf), PCI_DEV(bdf), PCI_FUNC(bdf), mv );
	switch( mv & INTEL_MAP_MV_MSK ) {
		case INTEL_MAP_MV_SATA:
			break;
		case INTEL_MAP_MV_PATA_SATA:		// AHCI not supported in combine mode
		case INTEL_MAP_MV_SATA_PATA:
			return( CAM_FAILURE );
		default:
			break;
	}
		// Note:  ICH6 doesn't support SMS
	if( INTEL_IS_ICH7( did ) ) {
		switch( mv & INTEL_MAP_SMS_MSK ) {
			case INTEL_MAP_SMS_IDE:
				return( CAM_FAILURE );
			case INTEL_MAP_SMS_AHCI:
			case INTEL_MAP_SMS_RAID:
				break;
			default:
				break;
		}
	}

		// See if BIOS has configured HBA.
	if( !mread32( ext->pci.base + AHCI_PI ) ) {
			// Set Staggered Spin Up Capability
		mwrite32( ext->pci.base + AHCI_CAP, mread32( ext->pci.base + AHCI_CAP ) | AHCI_CAP_SSS );
	}

	return( CAM_SUCCESS );
}

static int ati_init( SIM_HBA *hba )
{
	if( ( hba->cfg.Device_ID.LogicalID & ~0xff ) == ( PCI_CLASS_AHCI ) ) {
		return( CAM_SUCCESS );
	}
	return( CAM_FAILURE );
}

static int stmicro_init( SIM_HBA *hba )
{
	SIM_EIDE_EXT		*ext;
	const char                      *env;
	char                            *p;
	unsigned                        rx;
	unsigned                        tx;
	static const unsigned ar[]={
			0, 0, 0, 0, STMICRO_DMACR_BUSRT_DW4, 0, 0, 0,
			STMICRO_DMACR_BUSRT_DW8, 0, 0, 0, 0, 0, 0, 0,
			STMICRO_DMACR_BUSRT_DW16 };

	ext				= (SIM_EIDE_EXT *)hba->ext;

	mread32( ext->pci.base + AHCI_CAP );
	mwrite32( ext->pci.base + AHCI_CAP, 0 );
	mread32( ext->pci.base + AHCI_CAP );
	mwrite32( ext->pci.base + AHCI_PI, mread32( ext->pci.base + AHCI_PI ) | 3 );
	mread32( ext->pci.base + AHCI_PI );

	// By default DMA burst size is 16DW for RX and TX.
	// On some systems this causes trouble with isochronous audio transfer and needs to be set to
	// smaller values of 8DW or 4DW. This however has a negative influence on HDD read/write performance.
	// RX and TS DMA burst size can be set independently, to minimise the impact on HDD throughput.
	// To set smaller DMA burst sizes, set the environment variable AHCI_STMICRO_DMA_BURSTSIZE=RX<:TX>
	// e.g.: AHCI_STMICRO_DMA_BURSTSIZE=8     RX = TX = 8DW
	//       AHCI_STMICRO_DMA_BURSTSIZE=8:16  RX = 8DW, TX = 16DW
	// valid values for RX and TX are 4, 8, and 16.
	env = getenv( "AHCI_STMICRO_DMA_BURSTSIZE" );

	if( env != NULL ) {
		char *env_dup = strdup(env);

		if(env_dup == NULL) {
			(void)eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s: No Memory", __func__ );
			return( CAM_FAILURE );
		}
		rx = strtoul( env_dup, &p, 0 );
		if( ( rx > CAM_ARRAY_SIZE( ar ) - 1 ) || ( ar[rx] == 0 ) ) {
			eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s: Unsupported value for DMA burst size RX %u, supported values are 4, 8, 16", __func__, rx );
			free(env_dup);
			return( CAM_FAILURE );
		}
		// if separate value for TX is specified use it, otherwise use RX value
		if( ( p == NULL ) || ( *p == 0 ) ) {
			tx=rx;
		}
		else {
			if( *p != ':' ) {
				eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s: Unsupported format for AHCI_STMICRO_DMA_BURSTSIZE '%s', valid format is 'RX<:TX>'", __func__, env_dup );
				free(env_dup);
				return( CAM_FAILURE );
			}
			tx = strtoul( p + 1, &p, 0 );
			if( ( p != NULL ) && ( *p != '\0') ) {
				eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s: Unsupported format for AHCI_STMICRO_DMA_BURSTSIZE '%s', valid format is 'RX<:TX>'", __func__, env_dup );
				free(env_dup);
				return( CAM_FAILURE );
			}
			if( ( tx > CAM_ARRAY_SIZE( ar ) - 1 ) || ( ar[tx] == 0 ) ) {
				eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s: Unsupported value for DMA burst size TX %u, supported values are 4, 8, 16", __func__, tx );
				free(env_dup);
				return( CAM_FAILURE );
			}
		}
		// setting DMA burst size
		eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 2, "%s: DMA burst size RX %uDW, TX %uDW", __FUNCTION__, rx, tx );
		mwrite32( ext->pci.base + STMICRO_DMACR, ( ar[rx] << 4 ) | ar[tx] );

		free(env_dup);
	}

	return( CAM_SUCCESS );
}

static int jmicron_init( SIM_HBA *hba )
{
	uint8_t		bios;
	uint32_t	cntl;
	uint32_t	func;
	SIM_EIDE_EXT	*ext;
	pci_err_t	pci_err;

	ext = (SIM_EIDE_EXT *)hba->ext;
	func = PCI_FUNC(ext->pci.bdf);

	pci_err = pci_device_cfg_rd8( ext->pci.bdf, JMB_BIOS_CNTL, &bios );
	if( pci_err != PCI_ERR_OK ) {
        eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 2,
            "%s:  Failure to read config %x : %s",
            __FUNCTION__, JMB_BIOS_CNTL, pci_strerror( pci_err ) );
	}
	if( !( bios & JMB_BCNTL_MFUNC ) && func ) {
		return( CAM_FAILURE );
	}

	pci_err = pci_device_cfg_rd32( ext->pci.bdf, JMB_CNTL, &cntl );
	if( pci_err != PCI_ERR_OK ) {
        eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 2,
            "%s:  Failure to read 32bit to config %x : %s",
            __FUNCTION__, JMB_CNTL, pci_strerror( pci_err ) );
	}
	if( !( cntl & JMB_CNTL_AHCI ) ||
			( ( ( cntl & JMB_CNTL_AHCI_FCN ) >> 9 ) != func ) ) {
		return( CAM_FAILURE );
	}

		// set ports to AHCI
	cntl &= ~JMB_CNTL_PORT_MSK;
	cntl |= JMB_CNTL_AHCI_PORT1 | JMB_CNTL_AHCI_PORT0;
	pci_err = pci_device_cfg_wr32(ext->pci.dev_hdl, JMB_CNTL, cntl, NULL);
	if( pci_err != PCI_ERR_OK ) {
        eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 2,
            "%s:  Failure to write 32bit config %x : %s",
            __FUNCTION__, JMB_CNTL, pci_strerror( pci_err ) );
	}

	return( CAM_SUCCESS );
}

#ifndef BS_AHCI_INIT
int ahci_init( SIM_HBA *hba )
{
	SIM_EIDE_EXT		*ext;
	EIDE_TARGET			*tgt;
	EIDE_REGS			*regs;
	SIM_CONFIG_INFO		*cfg;
	int					cidx;
	uint32_t			port;
	AHCI_PORT			*aport;
	AHCI_CHDR			*chdr;
	uintptr_t			bar;
	uint32_t			s_cap;
	uint64_t			mem_p;
	uint64_t			mem_px;
	int					status;

	ext				= (SIM_EIDE_EXT *)hba->ext;
	cfg				= &hba->cfg;
	tgt				= NULL;
	aport			= NULL;
	status			= CAM_SUCCESS;

	if( cfg->IOPort_Length[0] == 0 ) {
		cfg->IOPort_Length[0] = AHCI_BASE_LEN;
	}

	if( cfg->NumMemWindows > 0 ) {
		const unsigned window = cfg->NumMemWindows - 1;

		bar = (uintptr_t)mmap_device_memory( NULL, cfg->MemLength[window],
				PROT_READ | PROT_WRITE | PROT_NOCACHE, MAP_SHARED, cfg->MemBase[window] );
		if( bar == (uintptr_t)MAP_FAILED ) {
			eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1,
				"%s: mmap_device_memory failed ", __FUNCTION__ );
			ahci_dinit( hba );
			return( CAM_FAILURE );
		}
		ext->pci.base		= bar;
		ext->pci.base_type	= EIDE_BAR_TYPE_MEMORY;
		eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 2,
			"%s: mmap_device_memory @ 0x%"PRIx64" to  0x%"PRIxPTR" from MemBase[%u] = 0x%"PRIx64"",
			__FUNCTION__, cfg->MemBase[window], bar, window, cfg->MemBase[window] );
	}
	else if( cfg->NumIOPorts > 0 ) {
		const unsigned window = cfg->NumIOPorts - 1;

		bar = (uintptr_t)mmap_device_io( cfg->IOPort_Length[window], cfg->IOPort_Base[window] );
		if( bar == (uintptr_t)MAP_DEVICE_FAILED ) {
			eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 2,
				"%s: mmap_device_io failed", __FUNCTION__ );
			ahci_dinit( hba );
			return( CAM_FAILURE );
		}
		ext->pci.base		= bar;
		ext->pci.base_type	= EIDE_BAR_TYPE_IO;
		eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 2,
			"%s: mmap_device_io @ 0x%"PRIx64" to  0x%"PRIxPTR" from IOPort_Base[%u] = 0x%"PRIx64"",
			__FUNCTION__, cfg->IOPort_Base[window], bar, window, cfg->IOPort_Base[window] );

	}
	else {
		eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1,
			"%s: Base address not specified or found for mapping", __FUNCTION__ );
		return( CAM_FAILURE );
	}

	if( bs_init( hba ) != CAM_SUCCESS ) {
		return( CAM_FAILURE );
	}

	switch( ( cfg->Device_ID.DevID & 0xffff ) ) {
		case PCI_VID_Intel_Corp:
			status = intel_init( hba );
			break;

		case PCI_VID_JMicron_Technology_Corp:
			status = jmicron_init( hba );
			break;

		case PCI_VID_Advanced_Micro_Devices_Inc:
			status = ati_init( hba );
			break;

		case PCI_VID_STMicroelectronics:
			status = stmicro_init( hba );
			break;

		case PCI_VID_ULi_Corporation:
		case PCI_VID_VIA_Technologies__Inc:
		case PCI_VID_Silicon_Integrated_Systems:
		case PCI_VID_NVidia_Corporation:
		default:
			break;
	}

	if( status == CAM_FAILURE ) {
		ahci_dinit( hba );
		return( CAM_FAILURE );
	}

	s_cap          = mread32( bar + AHCI_CAP );
	ext->pi        = ext->pi ? ext->pi : mread32( bar + AHCI_PI );

	ext->n_ports   = ext->n_ports ? ext->n_ports : ( max( ( AHCI_CAP_NP( s_cap ) + 1 ), fls( ext->pi ) ) );

	ext->n_cslots  = AHCI_CAP_NCS( s_cap );
	ext->speed     = AHCI_CAP_ISS( s_cap );		// Interface Speed Support
	ext->s_cap     = SATA_CAP_ATAPI;
	if( ( s_cap & AHCI_CAP_S64A ) ) {
		ext->s_cap |= SATA_CAP_S64A;
	}
	if( ( s_cap & AHCI_CAP_SNCQ ) ) {
		ext->s_cap |= SATA_CAP_SNCQ;
	}
	if( ( s_cap & AHCI_CAP_SSS ) ) {
		ext->s_cap |= SATA_CAP_SSS;
	}
	if( ( s_cap & AHCI_CAP_SPM ) ) {
		ext->s_cap |= SATA_CAP_SPM;
	}
	if( ( s_cap & AHCI_CAP_PMD ) ) {
		ext->s_cap |= SATA_CAP_PMD;
	}
	if( !ext->pi ) {
		ext->pi = AHCI_PI_MASK >> ( AHCI_NP_MAX - ext->n_ports );
		mwrite32( bar + AHCI_PI, ext->pi );
	}

#if 0
	if( ahci_hc_reset( hba ) != CAM_SUCCESS ) {
		return( CAM_FAILURE );
	}
#else
	mwrite32( bar + AHCI_GHC, AHCI_GHC_AE );
#endif

		// Check for out of bound array access possibility
	if( ext->n_ports > NELEMENTS( ext->targets ) ) {
		return( CAM_FAILURE );
	}

	for( port = 0; port < ext->n_ports; port++ ) {
		if( !( ext->pi & ( 1 << port ) ) ) {
			continue;
		}
		tgt			= &ext->targets[port];
		tgt->port	= (uint8_t) port;
		regs		= &tgt->regs;
			// setup command block regs
		regs->error	= bar + AHCI_TFD( port ) + AHCI_TFD_ERR;
		regs->features	= bar + AHCI_TFD( port ) + AHCI_TFD_ERR;
		regs->seccnt	= bar + AHCI_SIG( port ) + AHCI_SIG_SCNT;
		regs->secno	= bar + AHCI_SIG( port ) + AHCI_SIG_LBAL;
		regs->cyllo	= bar + AHCI_SIG( port ) + AHCI_SIG_LBAM;
		regs->cylhi	= bar + AHCI_SIG( port ) + AHCI_SIG_LBAH;
		regs->status	= bar + AHCI_TFD( port ) + AHCI_TFD_STS;
		regs->astatus	= bar + AHCI_TFD( port ) + AHCI_TFD_STS;
		regs->sstatus	= bar + AHCI_SSTS( port );
		regs->serror	= bar + AHCI_SERR( port );
		regs->scontrol	= bar + AHCI_SCTL( port );
		regs->sactive	= bar + AHCI_SACT( port );
		aport = eide_alloc( sizeof( *aport ) );
		if( aport == MAP_FAILED ) {
			ahci_dinit( hba );
			return( CAM_FAILURE );
		}
		tgt->aport = aport;

		ahci_disable_port( tgt );
		mem_p	= cam_mphys( aport );
		if( pci_dma_addr_translate( ext->pci.dev_hdl, mem_p, sizeof( *aport ), &mem_px ) != EOK ) {
			return( CAM_FAILURE );
		}
		if( s_cap & AHCI_CAP_S64A ) {
			mwrite32( bar + AHCI_CLBU( port ), ENDIAN_LE32( mem_px >> 32 ) );
		}
		mwrite32( bar + AHCI_CLB( port ), ENDIAN_LE32( mem_px & 0xffffffffUL ) );
		mem_p	+= sizeof( aport->clst );
		if( pci_dma_addr_translate (ext->pci.dev_hdl, mem_p, sizeof( *aport ), &mem_px ) != EOK ) {
			return( CAM_FAILURE );
		}
		if( s_cap & AHCI_CAP_S64A ) {
			mwrite32( bar + AHCI_FBU( port ), ENDIAN_LE32( mem_px >> 32 ) );
		}
		mwrite32( bar + AHCI_FB( port ), ENDIAN_LE32( mem_px & 0xffffffffUL ) );

			// init command list addresses
		mem_p     +=  sizeof( aport->rfis );
		chdr      =   aport->clst;
		for( cidx = 0; cidx < AHCI_MAX_PORTS; cidx++, chdr++ ) {
			if( pci_dma_addr_translate( ext->pci.dev_hdl, mem_p, sizeof( *aport ), &mem_px ) != EOK ) {
				return( CAM_FAILURE );
			}
			chdr->ctbau	= ENDIAN_LE32( mem_px >> 32 );
			chdr->ctba	= ENDIAN_LE32( mem_px & 0xffffffffUL );
			mem_p	+= sizeof( AHCI_CTBL );
		}
#if 0
			// enable FIS reception and spinup device
		mwrite32( bar + AHCI_CMD( port ), AHCI_CMD_FRE );
		mwrite32( bar + AHCI_CMD( port ), AHCI_CMD_FRE | AHCI_CMD_SUD );
		mwrite32( bar + AHCI_CMD( port ), AHCI_CMD_ACTIVE | AHCI_CMD_FRE |
						AHCI_CMD_POD | AHCI_CMD_SUD | AHCI_CMD_ST );
		sata_establish_comm( tgt );
		ahci_enable_intr( tgt );
#else
		ahci_port_reset( tgt );
#endif
	}

	if( hba->verbosity > 3 ) {
		ahci_dump_regs( hba );
	}

	status = bs_init_late( hba );
	if( status != CAM_SUCCESS ) {
		return( CAM_FAILURE );
	}

	return( CAM_SUCCESS );
}
#endif
