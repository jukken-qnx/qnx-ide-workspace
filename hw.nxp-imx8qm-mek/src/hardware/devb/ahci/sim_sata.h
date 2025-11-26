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


// Module Description:  SATA interface manifests

#ifndef _SIM_SATA_H_INCLUDED
#define _SIM_SATA_H_INCLUDED


struct _eide_target;

// SATA HBA capabilities
#define SATA_CAP_S64A			0x00000020		// Supports 64 bit Address
#define SATA_CAP_SNCQ			0x00000010		// Supports Native Command Queuing
#define SATA_CAP_SSS			0x00000008		// Supports Staggered Spin-up
#define SATA_CAP_SPM			0x00000004		// Supports Port Multiplier
#define SATA_CAP_PMD			0x00000002		// PIO Multiple DRQ Block
#define SATA_CAP_ATAPI			0x00000001		// Supports ATAPI devices

#define SATA_COMM_INIT_DELAY	1				// 1ms
#define SATA_COMM_INIT_RETRIES	2
#define SATA_COMM_INIT_PWAIT	200				// 200ms

#define SSTATUS				0
	#define SS_DET_MSK          0x0000000f
	#define SS_DET_NO_DEVICE    0x00000000
	#define SS_DET_DEV_PRESENT  0x00000001
	#define SS_DET_PHY_ONLINE   0x00000003
	#define SS_DET_PHY_OFFLINE  0x00000004
	#define SS_SPD_MSK          0x000000f0
	#define SS_SPD_GEN1         0x00000010
	#define SS_SPD_GEN2         0x00000020
	#define SS_SPD_GEN3         0x00000030
	#define SS_IPM_MSK          0x00000f00
	#define SS_IPM_NO_DEVICE    0x00000000
	#define SS_IPM_ACTIVE       0x00000100
	#define SS_IPM_PARTIAL      0x00000200
	#define SS_IPM_SLUMBER      0x00000600

#define SERROR				1
	#define SE_DATA_CORRECTED   0x00000001
	#define SE_COMM_CORRECTED   0x00000002
	#define SE_DATA_ERR         0x00000100
	#define SE_COMM_ERR         0x00000200
	#define SE_PROT_ERR         0x00000400
	#define SE_HOST_ERR         0x00000800
	#define SE_PHY_CHANGED      0x00010000
	#define SE_PHY_IERROR       0x00020000
	#define SE_COMM_WAKE        0x00040000
	#define SE_DECODE_ERR       0x00080000
	#define SE_PARITY_ERR       0x00100000
	#define SE_CRC_ERR          0x00200000
	#define SE_HANDSHAKE_ERR    0x00400000
	#define SE_LINKSEQ_ERR      0x00800000
	#define SE_TRANSPORT_ERR    0x01000000
	#define SE_UNKNOWN_FIS      0x02000000

#define SCONTROL					2
	#define SC_DET_MSK					0x0000000f
	#define SC_DET_IDLE					0x00000000
	#define SC_DET_RESET				0x00000001
	#define SC_DET_DISABLE				0x00000004
	#define SC_SPD_MSK					0x000000f0
	#define SC_SPD_ANY					0x00000000
	#define SC_SPD_GEN1					0x00000010
	#define SC_SPD_GEN2					0x00000020
	#define SC_SPD_GEN3					0x00000030
	#define SC_IPM_MSK					0x00000f00
	#define SC_IPM_NONE					0x00000000
	#define SC_IPM_DIS_PARTIAL			0x00000100
	#define SC_IPM_DIS_SLUMBER			0x00000200
	#define SC_IPM_DIS_PARTIAL_SLUMBER	0x00000300

#define SACTIVE                     3

#define SNOTIFICATION				4

#define FIS_BA			0x58
typedef struct _bafis {			// BIST Activate (12 bytes)
	uint8_t		ftype;
	uint8_t		rsvd1;
	uint8_t		pattern;
	uint8_t		rsvd3;
	uint8_t		data0_3[4];
	uint8_t		data4_7[4];
} BAFIS;

#define FIS_DA			0x39
typedef struct _dafis {			// DMA Activate (4 bytes)
	uint8_t		ftype;
	uint8_t		rsvd1_3[3];
} DAFIS;

#define FIS_DS			0x41
typedef struct _dsfis {			// DMA Setup FIS (28 bytes)
	uint8_t		ftype;
	uint8_t		interrupt;
	uint8_t		rsvd2_3[2];
	uint32_t	dma_buffer_ident_low;
	uint32_t	dma_buffer_ident_high;
	uint8_t		rsvd12_15[4];
	uint32_t	dma_buffer_offset;
	uint32_t	dma_transfer_count;
	uint8_t		rsvd24_27[4];
} DSFIS;

#define FIS_PS			0x5f
typedef struct _psfis {			// PIO Setup FIS (20 bytes)
	uint8_t		ftype;
	uint8_t		direction;
	uint8_t		status;
	uint8_t		error;
	uint8_t		sector_num;
	uint8_t		cyl_low;
	uint8_t		cyl_high;
	uint8_t		dev_head;
	uint8_t		sector_num_exp;
	uint8_t		cyl_low_exp;
	uint8_t		cyl_high_exp;
	uint8_t		rsvd11;
	uint8_t		sector_count;
	uint8_t		sector_count_exp;
	uint8_t		rsvd14;
	uint8_t		e_status;
	uint8_t		transfer_count[2];
	uint8_t		rsvd18_19[2];
} PSFIS;

#define FIS_RD2H		0x34
typedef struct _rd2hfis {			// Device to Host Register FIS (20 bytes)
	uint8_t		ftype;
	uint8_t		rsvd1;
	uint8_t		status;
	uint8_t		error;
	uint8_t		sector_num;
	uint8_t		cyl_low;
	uint8_t		cyl_high;
	uint8_t		dev_head;
	uint8_t		sector_num_exp;
	uint8_t		cyl_low_exp;
	uint8_t		cyl_high_exp;
	uint8_t		rsvd11;
	uint8_t		sector_count;
	uint8_t		sector_count_exp;
	uint8_t		rsvd14_19[6];
} RD2HFIS;

#define FIS_RH2D		0x27
typedef struct _rh2dfis {			// Device to Host Register FIS (20 bytes)
	uint8_t		ftype;
	uint8_t		cupdate;
	uint8_t		command;
	uint8_t		features;
	uint8_t		sector_num;
	uint8_t		cyl_low;
	uint8_t		cyl_high;
	uint8_t		dev_head;
	uint8_t		sector_num_exp;
	uint8_t		cyl_low_exp;
	uint8_t		cyl_high_exp;
	uint8_t		features_exp;
	uint8_t		sector_count;
	uint8_t		sector_count_exp;
	uint8_t		rsvd14;
	uint8_t		control;
	uint8_t		rsvd16_19[4];
} RH2DFIS;

#define FIS_SDB		0xA1
typedef struct _sdbfis {		// Set Device Bits FIS (8 bytes)
	uint8_t		ftype;			// 0xa1
	uint8_t		rsvd1;
	uint8_t		status;
	uint8_t		error;
	uint8_t		rsvd4_7[4];
} SDBFIS;

typedef struct _ufis {			// Unknown FIS
	uint8_t		ftype;
	uint8_t		data[0x3f];
} UFIS;

extern void *sata_device_connect( void *data );
extern void *sata_device_disconnect( void *data );
extern void sata_enumerate_port( struct _eide_target *tgt, void *(*efunc)( void *tgt ) );
extern int sata_establish_comm( struct _eide_target *tgt );

#endif
