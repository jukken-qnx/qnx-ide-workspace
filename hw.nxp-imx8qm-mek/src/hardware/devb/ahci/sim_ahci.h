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


// Module Description:  AHCI interface manifests

#ifndef _SIM_AHCI_H_INCLUDED
#define _SIM_AHCI_H_INCLUDED


#define PCI_CLASS_AHCI		(PCI_CCODE( PCI_CCODE_STORAGE, PCI_CCODE_STORAGE_SUBCLASS_SATA, 0x00 ))
#define PCI_CLASS_WILDCARD	0xffffffff

#define AHCI_NSGELM		512
#define AHCI_DFLT_TAG	0
#define AHCI_MAX_PORTS	32
#define AHCI_MAX_SLOTS	32
#define AHCI_BASE_LEN	0x800

#define AHCI_CAP                    0x00			// Host Capabilities
	#define AHCI_CAP_S64A			0x80000000		// Supports 64-bit Addressing
	#define AHCI_CAP_SNCQ			0x40000000		// Supports Native Command Queuing
	#define AHCI_CAP_SIS			0x10000000		// Supports Interlock Switch
	#define AHCI_CAP_SSS			0x08000000		// Supports Staggered Spin-up
	#define AHCI_CAP_SALP			0x04000000		// Supports Aggressive Link Power Management
	#define AHCI_CAP_SAL			0x02000000		// Supports Activity LED
	#define AHCI_CAP_SCLO			0x01000000		// Supports Command List Override
	#define AHCI_CAP_ISS_MSK		0x00f00000		// Interface Speed Support
	#define AHCI_CAP_ISS( _cap )	( ( (_cap) & AHCI_CAP_ISS_MSK ) >> 20 )
	#define AHCI_CAP_SNZO			0x00080000		// Supports Non-Zero DMA Offsets
	#define AHCI_CAP_SAM			0x00040000		// Supports AHCI mode only
	#define AHCI_CAP_SPM			0x00020000		// Supports Port Multiplier
	#define AHCI_CAP_PMD			0x00008000		// PIO Multiple DRQ Block
	#define AHCI_CAP_SSC			0x00004000		// Slumber State Capable
	#define AHCI_CAP_PSC			0x00002000		// Partial State Capable
	#define AHCI_CAP_NCS( _cap )	( ( (_cap) >> 8 ) & 0x1f ) // Number of Command Slots
	#define AHCI_CAP_NP( _cap )		( (_cap) & 0x1f )
	#define AHCI_PI_MASK			0xffffffff
	#define AHCI_NP_MAX				32

#define AHCI_GHC					0x04			// Global Host Control
	#define AHCI_GHC_AE				0x80000000		// AHCI Enable
	#define AHCI_GHC_IE				0x00000002		// Interrupt Enable
	#define AHCI_GHC_HR				0x00000001		// HBA Reset

#define AHCI_IS						0x08			// Interrupt Status
#define AHCI_PI						0x0c			// Port Implemented
#define AHCI_VS						0x10			// Version
#define AHCI_CCC_CTL				0x14			// Command Completion Coalescing Control
#define AHCI_CCC_PORTS				0x18			// Command Completion Coalescing Ports
#define AHCI_EM_LOC					0x1c			// Enclosure Management Location
#define AHCI_EM_CTL					0x20			// Enclosure Management Control
#define AHCI_CAP2					0x24			// Capabilities Extended


#define AHCI_CLB( _port )			( ( _port ) * 0x80 + 0x100 )
#define AHCI_CLBU( _port )			( ( _port ) * 0x80 + 0x104 )
#define AHCI_FB( _port )			( ( _port ) * 0x80 + 0x108 )
#define AHCI_FBU( _port )			( ( _port ) * 0x80 + 0x10c )
#define AHCI_PIS( _port )			( ( _port ) * 0x80 + 0x110 )
#define AHCI_PIE( _port )			( ( _port ) * 0x80 + 0x114 )
	#define AHCI_ISE_CPD			0x80000000	// Cold Port Detect
	#define AHCI_ISE_TFE			0x40000000	// Task FIle Error Status
	#define AHCI_ISE_HBF			0x20000000	// Host Bus Fatal Error Status
	#define AHCI_ISE_HBD			0x10000000	// Host Bus Data Error Status
	#define AHCI_ISE_IF				0x08000000	// Interface Fatal Error Status
	#define AHCI_ISE_INF			0x04000000	// Interface Non-fatal Error Status
	#define AHCI_ISE_OF				0x01000000	// Overflow Status
	#define AHCI_ISE_IPM			0x00800000	// Incorrect Port Multiplier Status
	#define AHCI_ISE_PRC			0x00400000	// PhyRdy Change Status
	#define AHCI_ISE_DI				0x00000080	// Device Interlock Status
	#define AHCI_ISE_PC				0x00000040	// Port Connect Change Status
	#define AHCI_ISE_DP				0x00000020	// Descriptor Processed
	#define AHCI_ISE_UF				0x00000010	// Unknown FIS Interrupt
	#define AHCI_ISE_SDB			0x00000008	// Set Device Bits Interrupt
	#define AHCI_ISE_DS				0x00000004	// DMA Setup FIS Interrupt
	#define AHCI_ISE_PS				0x00000002	// PIO Setup FIS Interrupt
	#define AHCI_ISE_DHR			0x00000001	// Device to Host Register FIS Interrupt
	#define AHCI_ISE_FATAL_MSK 		( AHCI_ISE_HBF | AHCI_ISE_HBD | AHCI_ISE_TFE |	\
									  AHCI_ISE_IF | AHCI_ISE_OF )
	#define AHCI_ISE_IEN			( AHCI_ISE_CPD | AHCI_ISE_TFE | AHCI_ISE_HBF |	\
							  		  AHCI_ISE_HBD | AHCI_ISE_IF | AHCI_ISE_OF |	\
									  AHCI_ISE_PRC | AHCI_ISE_PC | AHCI_ISE_DP |	\
									  AHCI_ISE_UF | AHCI_ISE_SDB | AHCI_ISE_DS |	\
						  			  AHCI_ISE_PS | AHCI_ISE_DHR )

#define AHCI_CMD( _port )			( ( _port ) * 0x80 + 0x118 )
	#define AHCI_CMD_ICC_MSK		0xf0000000
	#define AHCI_CMD_ICC( _icc )	( (_icc) << 28 )
	#define AHCI_CMD_SLUMPER		0x6
	#define AHCI_CMD_PARTIAL		0x2
	#define AHCI_CMD_ACTIVE			0x1
	#define AHCI_CMD_NOOP			0x0
	#define AHCI_CMD_ASP			0x08000000
	#define AHCI_CMD_ALPE			0x04000000
	#define AHCI_CMD_DLAE			0x02000000
	#define AHCI_CMD_ATAPI			0x01000000
	#define AHCI_CMD_CLO			0x00000008
	#define AHCI_CMD_POD			0x00000004
	#define AHCI_CMD_SUD			0x00000002
	#define AHCI_CMD_ST				0x00000001
	#define AHCI_CMD_CPD			0x00100000
	#define AHCI_CMD_ISP			0x00080000
	#define AHCI_CMD_HPCP			0x00040000
	#define AHCI_CMD_PMA			0x00020000
	#define AHCI_CMD_CPS			0x00010000
	#define AHCI_CMD_CR				0x00008000
	#define AHCI_CMD_FR				0x00004000
	#define AHCI_CMD_ISS			0x00002000
	#define AHCI_CMD_CCS_MSK		0x00001f00
	#define AHCI_CMD_CCS( _cmd )	( ( (_cmd) >> 8 ) & 0x1f )
	#define AHCI_CMD_FRE			0x00000010

#define AHCI_TFD( _port )			( ( _port ) * 0x80 + 0x120 )
	#define AHCI_TFD_STS	0
	#define AHCI_TFD_ERR	1
#define AHCI_SIG( _port )			( ( _port ) * 0x80 + 0x124 )
	#define AHCI_SIG_LBAH	3
	#define AHCI_SIG_LBAM	2
	#define AHCI_SIG_LBAL	1
	#define AHCI_SIG_SCNT	0
#define AHCI_SSTS( _port )			( ( _port ) * 0x80 + 0x128 )
#define AHCI_SCTL( _port )			( ( _port ) * 0x80 + 0x12c )
#define AHCI_SERR( _port )			( ( _port ) * 0x80 + 0x130 )
#define AHCI_SACT( _port )			( ( _port ) * 0x80 + 0x134 )
#define AHCI_CI( _port )			( ( _port ) * 0x80 + 0x138 )

#define AHCI_CSPEED_SIZE			10
#define AHCI_SSTAT_SIZE				25
#define AHCI_PWR_SIZE				25

typedef struct _ahci_prd {
#define AHCI_PRD_DBA_ALIGN	0x00000001ULL
	uint32_t				dba;
	uint32_t				dbau;
	uint32_t				rsvd;
	uint32_t				dbc;				// 0 based ( 1 = 2 bytes)
#define AHCI_PRD_MSK		0x003fffff
#define AHCI_PRD_IOC        0x80000000
} AHCI_PRD;

typedef struct _ahci_command_table {
	uint8_t						cfis[64];
	uint8_t						acmd[32];
	uint8_t						rsvd[32];
	struct _ahci_prd			prdt[AHCI_NSGELM];	// Physical Region Descriptor Table
} AHCI_CTBL;

#define AHCI_CHDR_PRDTL( _len )	( ( _len ) << 16 )
#define AHCI_CHDR_PMP( _pmp )	( ( ( _pmp ) & 0xf ) << 12 )
#define AHCI_CHDR_CLR_BSY		0x400
#define AHCI_CHDR_BIST			0x200
#define AHCI_CHDR_RESET			0x100
#define AHCI_CHDR_PREFETCH		0x80
#define AHCI_CHDR_WRITE			0x40
#define AHCI_CHDR_ATAPI			0x20
#define AHCI_CHDR_CFL( _cfl )	( ( _cfl ) & 0x1f )
typedef struct _ahci_command_header {
	uint32_t					prdtl_copts;	// Length of sg descriptor table entries/command options
	uint32_t					prdbc;			// Physical Region Descriptor Byte Count
	uint32_t					ctba;			// Command Table Address (128 byte aligned)
	uint32_t					ctbau;			// Command Table Address (128 byte aligned)
	uint32_t					rsvd[4];
} AHCI_CHDR;

typedef struct _ahci_received_fis {
	DSFIS						dsfis;
	uint8_t						rsvd1[4];
	PSFIS						psfis;
	uint8_t						rsvd2[12];
	RD2HFIS						rd2hfis;
	uint8_t						rsvd3[4];
	SDBFIS						sdbfis;
	UFIS						ufis;
	uint8_t						rsvd4[96];
} AHCI_RECEIVED_FIS;

typedef struct _ahci_port {
	AHCI_CHDR			clst[AHCI_MAX_SLOTS];
	AHCI_RECEIVED_FIS	rfis;
	AHCI_CTBL			ctbl[AHCI_MAX_SLOTS];
} AHCI_PORT;

// Intel

// MAP address map register (ICH6+)
#define INTEL_MAP							0x90
	#define INTEL_MAP_SMS_MSK				0xc0
	#define INTEL_MAP_SMS_RAID				0x80
	#define INTEL_MAP_SMS_AHCI				0x40
	#define INTEL_MAP_SMS_IDE				0x00
	#define INTEL_MAP_MV_MSK				0x03
	#define INTEL_MAP_MV_SATA				0x00
	#define INTEL_MAP_MV_PATA_SATA			0x01
	#define INTEL_MAP_MV_SATA_PATA			0x02

#define INTEL_IS_ICH6( devid )	(		( ( devid ) == PCI_DEVICE_ID_INTEL_82801FBM_SATA ) )

#define INTEL_IS_ICH7( devid )	(		( ( devid ) == PCI_DEVICE_ID_INTEL_82801GB_SATA_A ) || \
										( ( devid ) == PCI_DEVICE_ID_INTEL_82801GB_SATA_AM ) || \
										( ( devid ) == PCI_DEVICE_ID_INTEL_82801HB_SATA_A ) || \
										( ( devid ) == PCI_DEVICE_ID_INTEL_82801HB_SATA_A2 ) || \
										( ( devid ) == PCI_DEVICE_ID_INTEL_82801HBM_SATA_A ) )

// JMicron
#define JMB_CNTL						0x40
	#define JMB_CNTL_PORT_MSK			0xf000
	#define JMB_CNTL_AHCI_PORT1			0x8000
	#define JMB_CNTL_IDE_PORT1			0x4000
	#define JMB_CNTL_AHCI_PORT0			0x2000
	#define JMB_CNTL_IDE_PORT0			0x1000
	#define JMB_CNTL_AHCI_FCN			0x0200
	#define JMB_CNTL_AHCI				0x0100
	#define JMB_CNTL_RST_PATA			0x0040
	#define JMB_CNTL_PATA				0x0020
	#define JMB_CNTL_IDE_SEC			0x0010
	#define JMB_CNTL_IDE_FCN			0x0002
	#define JMB_CNTL_IDE_PRI			0x0001
	#define JMB_CNTL_IDE_ENB( _chnl )	( 1 << ( (_chnl) * 4) )

#define JMB_BIOS_CNTL					0xdf	// defined in BIOS Programming Note
	#define JMB_BCNTL_MFUNC				0x40
	#define JMB_BCNTL_CLASS_MSK			0x03
	#define JMB_BCNTL_CLASS_RAID		0x00
	#define JMB_BCNTL_CLASS_IDE			0x01
	#define JMB_BCNTL_CLASS_AHCI		0x02

#define STMICRO_DMACR					0x170
	#define STMICRO_DMACR_BUSRT_DW4 	0x2
	#define STMICRO_DMACR_BUSRT_DW8		0x3
	#define STMICRO_DMACR_BUSRT_DW16 	0x4

typedef enum {
	SS_DET_NO_DEVICE_MSK_BIT,
	SS_DET_DEV_PRESENT_MSK_BIT,
	SS_DET_PHY_ONLINE_MSK_BIT,
	SS_DET_PHY_OFFLINE_MSK_BIT,
	SS_DET_MSK_MAX
} ss_det_msk_bits_t;

typedef enum {
	SS_SPD_GEN1_MSK_BIT,
	SS_SPD_GEN2_MSK_BIT,
	SS_SPD_GEN3_MSK_BIT,
	SS_SPD_MSK_MAX
} ss_spd_msk_bits_t;

typedef enum {
	SS_IPM_NO_DEVICE_MSK_BIT,
	SS_IPM_ACTIVE_MSK_BIT,
	SS_IPM_PARTIAL_MSK_BIT,
	SS_IPM_SLUMBER_MSK_BIT,
	SS_IPM_MSK_MAX
} ss_ipm_msk_bits_t;


#endif //_SIM_AHCI_H_INCLUDED
