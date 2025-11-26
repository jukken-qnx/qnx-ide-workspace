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


// Module Description:	 PCI interface

#include <sim_pci.h>

static EIDE_PRODUCT eide_intel_products[] = {
	{ .did = PCI_DEVICE_ID_INTEL_6300ESB_SATA_A, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel 6300ESB", .init = ahci_init },
/* RAID
	{ .did = PCI_DEVICE_ID_INTEL_6300ESB_SATA_R, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel 630ESB", .init = ahci_init },
*/
	{ .did = PCI_DEVICE_ID_INTEL_63XXESB_SATA_A, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel 63XXESB", .init = ahci_init },
/* RAID
	{ .did = PCI_DEVICE_ID_INTEL_63XXESB_SATA_A, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel 63XXESB", .init = ahci_init },
	{ .did = PCI_DEVICE_ID_INTEL_63XXESB_SATA2_A, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel 63XXESB", .init = ahci_init },
*/
	{ .did = PCI_DEVICE_ID_INTEL_82801FB_SATA, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel ICH6 AHCI", .init = ahci_init },
	{ .did = PCI_DEVICE_ID_INTEL_82801FBM_SATA, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel ICH6 AHCI", .init = ahci_init },
/* RAID
	{ .did = PCI_DEVICE_ID_INTEL_82801FR_SATA_R, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel ICH6 AHCI", .init = ahci_init },
*/
	{ .did = PCI_DEVICE_ID_INTEL_82801GB_SATA_A, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel ICH7 AHCI", .init = ahci_init },
	{ .did = PCI_DEVICE_ID_INTEL_82801GB_SATA_AM, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel ICH7 AHCI", .init = ahci_init },
/* RAID
	{ .did = PCI_DEVICE_ID_INTEL_82801GB_SATA_R, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel ICH7 AHCI", .init = ahci_init },
*/
	{ .did = PCI_DEVICE_ID_INTEL_82801HB_SATA_A, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel ICH8 AHCI", .init = ahci_init },
	{ .did = PCI_DEVICE_ID_INTEL_82801HB_SATA_A2, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel ICH8 AHCI", .init = ahci_init },
	{ .did = PCI_DEVICE_ID_INTEL_82801HBM_SATA_A, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel ICH8 AHCI", .init = ahci_init },
/* RAID
	{ .did = PCI_DEVICE_ID_INTEL_82801HB_SATA_R, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel ICH8 AHCI", .init = ahci_init },
*/
	{ .did = PCI_DEVICE_ID_INTEL_82801IB_SATA_A, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel ICH9 AHCI", .init = ahci_init },
	{ .did = PCI_DEVICE_ID_INTEL_82801IB_SATA_A2, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel ICH9 AHCI", .init = ahci_init },
	{ .did = PCI_DEVICE_ID_INTEL_82801IB_SATA_A3, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel ICH9 AHCI", .init = ahci_init },
/* RAID
	{ .did = PCI_DEVICE_ID_INTEL_82801JD_SATA_R, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel ICH10 AHCI", .init = ahci_init },
*/
	{ .did = PCI_DEVICE_ID_INTEL_82801JD_SATA_A, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel ICH10 AHCI", .init = ahci_init },
	{ .did = PCI_DEVICE_ID_INTEL_82801JI_SATA_A, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel ICH10 AHCI", .init = ahci_init },
/* RAID
	{ .did = PCI_DEVICE_ID_INTEL_82801JI_SATA_R, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel ICH10 AHCI", .init = ahci_init },
*/
	{ .did = PCI_DEVICE_ID_INTEL_PCH_SATA_A, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel PCH AHCI", .init = ahci_init },
	{ .did = PCI_DEVICE_ID_INTEL_PCH_SATA_A2, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel PCH AHCI", .init = ahci_init },
	{ .did = PCI_DEVICE_ID_INTEL_PCH_SATA_AM, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel PCH AHCI", .init = ahci_init },
	{ .did = PCI_DEVICE_ID_INTEL_PCH_SATA_AM2, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel PCH AHCI", .init = ahci_init },

	{ .did = PCI_DEVICE_ID_INTEL_IOH_SATA_A, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Intel IOH AHCI", .init = ahci_init },

	{ .did = 0, .class = 0, .pflags = 0, .aflags = 0, .name = NULL, .init = NULL }
};

static EIDE_PRODUCT eide_acer_products[] = {
	{ .did = PCI_DEVICE_ID_AL_M5287_SATA, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "ULI M5287 SATA", .init = ahci_init	},
	{ .did = 0, .class = 0, .pflags = 0, .aflags = 0, .name = NULL, .init = NULL }
};

static EIDE_PRODUCT eide_ati_products[] = {
	{ .did = PCI_DEVICE_ID_ATI_SB400_SATA_A, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "ATI IXP600 SATA", .init = ahci_init	},
//	{ .did = PCI_DEVICE_ID_ATI_SB400_SATA_R, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "ATI IXP600 SATA", .init = ahci_init	},
	{ .did = PCI_DEVICE_ID_ATI_SB600_SATA_A, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "ATI IXP600 SATA", .init = ahci_init	},
//	{ .did = PCI_DEVICE_ID_ATI_SB600_SATA_R, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "ATI IXP600 SATA", .init = ahci_init	},
	{ .did = 0, .class = 0, .pflags = 0, .aflags = 0, .name = NULL, .init = NULL }
};

static EIDE_PRODUCT eide_jmicron_products[] = {
	{ .did = PCI_DEVICE_ID_JMICRON_JMB360, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "JMicron JMB360", .init = ahci_init	 },
	{ .did = PCI_DEVICE_ID_JMICRON_JMB361, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "JMicron JMB361", .init = ahci_init	 },
	{ .did = PCI_DEVICE_ID_JMICRON_JMB362, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "JMicron JMB362", .init = ahci_init	 },
	{ .did = PCI_DEVICE_ID_JMICRON_JMB363, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "JMicron JMB363", .init = ahci_init	 },
	{ .did = PCI_DEVICE_ID_JMICRON_JMB364, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "JMicron JMB364", .init = ahci_init	 },
	{ .did = PCI_DEVICE_ID_JMICRON_JMB365, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "JMicron JMB365", .init = ahci_init	 },
	{ .did = PCI_DEVICE_ID_JMICRON_JMB366, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "JMicron JMB366", .init = ahci_init	 },
	{ .did = 0, .class = 0, .pflags = 0, .aflags = 0, .name = NULL, .init = NULL }
};

#if 0
static EIDE_PRODUCT eide_marvell_products[] = {
	{ .did = PCI_DEVICE_ID_MARVELL_88SX6101, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Marvell 88SX6101", .init = ahci_init	 },
	{ .did = PCI_DEVICE_ID_MARVELL_88SX6145, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Marvell 88SX6145", .init = ahci_init	 },
	{ .did = 0, .class = 0, .pflags = 0, .aflags = 0, .name = NULL, .init = NULL }
};
#endif

#define EIDE_STA2X11_AFLGS			(pci_attachFlags_DEFAULT)
static EIDE_PRODUCT eide_stm_products[] = {
	{ .did = PCI_DEVICE_ID_STMICRO_SATAII, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_STA2X11_AFLGS, .name = "STM STA2X11 AHCI", .init = ahci_init  },
	{ .did = 0, .class = 0, .pflags = 0, .aflags = 0, .name = NULL, .init = NULL }
};

#if 0
static EIDE_PRODUCT eide_sis_products[] = {
	{ .did = PCI_DEVICE_ID_SIS_88SX6101, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "SiS", .init = ahci_init	},
	{ .did = 0, .class = 0, .pflags = 0, .aflags = 0, .name = NULL, .init = NULL }
};

static EIDE_PRODUCT eide_via_products[] = {
	{ .did = PCI_DEVICE_ID_SIS_88SX6101, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Via", .init = ahci_init	},
	{ .did = 0, .class = 0, .pflags = 0, .aflags = 0, .name = NULL, .init = NULL }
};

static EIDE_PRODUCT eide_nvidia_products[] = {
	{ .did = PCI_DEVICE_ID_SIS_88SX6101, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "Nvidia", .init = ahci_init  },
	{ .did = 0, .class = 0, .pflags = 0, .aflags = 0, .name = NULL, .init = NULL }
};
#endif

static EIDE_PRODUCT eide_dflt_product[] = {
	{ .did = EIDE_PCI_DEVICE_ID_WILDCARD, .class = PCI_CLASS_AHCI, .pflags = 0, .aflags = EIDE_AHCI_AFLGS, .name = "AHCI (generic)", .init = ahci_init	},
	{ .did = 0, .class = 0, .pflags = 0, .aflags = 0, .name = NULL, .init = NULL }
};

static EIDE_VENDOR eide_vendors[] = {
	{ .vid = PCI_VID_Intel_Corp, .rsvd = 0, .chipsets = eide_intel_products },
	{ .vid = PCI_VID_ULi_Corporation, .rsvd = 0, .chipsets = eide_acer_products },
	{ .vid = PCI_VID_Advanced_Micro_Devices_Inc, .rsvd = 0, .chipsets = eide_ati_products },
	{ .vid = PCI_VID_STMicroelectronics, .rsvd = 0, .chipsets = eide_stm_products },
//	{ .vid = PCI_VID_VIA_Technologies__Inc, .rsvd = 0, .chipsets = eide_via_products },
//	{ .vid = PCI_VID_Silicon_Integrated_Systems, .rsvd = 0, .chipsets = eide_sis_products },
//	{ .vid = PCI_VID_NVidia_Corporation, .rsvd = 0, .chipsets = eide_nvidia_products },
	{ .vid = PCI_VID_JMicron_Technology_Corp, .rsvd = 0, .chipsets = eide_jmicron_products },
	{ .vid = 0, .rsvd = 0, .chipsets = NULL }
};

static int pci_server_available( void )
{
	const char	*pci_server_dev;
	int			status;

	pci_server_dev = getenv( PCI_DEVNODE_ENVVAR_NAME );
	if( pci_server_dev == NULL ) {
		pci_server_dev = PCI_DEVNODE_DEFAULT_NAME;
	}
#ifdef PCI_ENVVAR_PCI_PARTITION_NAME
	else {
		static char _pci_server_dev[PATH_MAX] = {'\0'};
		snprintf(_pci_server_dev, sizeof(_pci_server_dev), "/dev/%s", pci_server_dev);
		pci_server_dev = _pci_server_dev;
	}
#endif

	status = ( eaccess( pci_server_dev, F_OK ) != 0 ) ? errno : EOK;

	if( status ) {
		eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s: eaccess %s %s", __FUNCTION__, pci_server_dev, strerror( status ) ) ;
	}

	return( status );

}

void eide_pci_init( void )
{
		// check if pci-server is running and if an AHCI device can be found
	if( pci_server_available( ) ) {
		eide_ctrl.pci_status = EFAULT;
	}
	else {
		if( pci_device_find( 0, PCI_VID_ANY, PCI_DID_ANY, PCI_CCODE_STORAGE_SATA_ANY ) == PCI_BDF_NONE ) {
			eide_ctrl.pci_status = EFAULT;
		}
		else {
			eide_ctrl.pci_status = EOK;
		}
	}
}

static int check_capabilities( SIM_HBA *hba )
{
	int idx;
	pci_err_t pci_err;
	SIM_EIDE_EXT *ext;
	SIM_CONFIG_INFO *cfg;

	ext = (SIM_EIDE_EXT *)hba->ext;
	cfg = &hba->cfg;

	/* make sure that all of the capability pointers are initialized to NULL */
	memset( &ext->pci.cap, 0, sizeof( ext->pci.cap ) );
	/* ====	 PCIe capability  ==== */
	idx = pci_device_find_capid( ext->pci.bdf, CAPID_PCIe );
	if( idx >= 0 ) {
		pci_err = pci_device_read_cap( ext->pci.bdf, &ext->pci.cap.pcie, idx );
		if( pci_err != PCI_ERR_OK ) {
			ext->pci.cap.pcie = NULL;
			eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 6,
				"%s:  Unable to read PCIe capabilities %s",
				__FUNCTION__, pci_strerror( pci_err ) );
		}
		else {
			pci_err = pci_device_cfg_cap_enable( ext->pci.dev_hdl, pci_reqType_e_MANDATORY, ext->pci.cap.pcie );
			if( pci_err == PCI_ERR_OK ) {
				eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 5,
					"%s:  PCIe capabilities enabled",
					__FUNCTION__ );
			}
			else if( pci_err == PCI_ERR_EALREADY ) {
				eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 6,
					"%s:  PCIe capabilities already enabled",
					__FUNCTION__);
			}
			else {
				ext->pci.cap.pcie = NULL;
				eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 6,
					"%s: Unable to enable PCIe capabilities, %s",
					__FUNCTION__, pci_strerror( pci_err ) );
			}
		}
	}
	else {
		eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 6,
			"%s:  Unable to find PCIe capability",
			__FUNCTION__ );
	}
	if( cfg->IRQRegisters[0] != 0 ) {
		eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 2,
			"%s: Driver started with 'irq=%d', skipping MSI/MSI-X capability check",
			__FUNCTION__, cfg->IRQRegisters[0] );
	}
	else {


/* The MSI-X capability check is disabled due to a lack of hardware to test the behaviour
 * NOTE: Only enable the following block after testing on an ahci device with MSI-X capabilities
 */
#if 0
		/* ====	 MSI-X capability  ==== (try to use MSI-X before MSI) */
		idx = pci_device_find_capid( ext->pci.bdf, CAPID_MSIX );
		if( idx >= 0 ) {
			pci_err = pci_device_read_cap( ext->pci.bdf, &ext->pci.cap.msix, idx );
			if( pci_err != PCI_ERR_OK ) {
			  ext->pci.cap.msix = NULL;
			  eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 2,
				  "%s: Unable to read MSI-X capabilities, %s",
				  __FUNCTION__, pci_strerror( pci_err ) );

			}
			else {
				const uint_t max_device_supported_interrupts = cap_msix_get_nirq( ext->pci.cap.msix );
				uint_t i;
				/*
				 * For MSI-X, the current driver only uses interrupt source (ie. entry) 0 so set the
				 * disposition of all other device interrupt sources to unused. This will result in 1
				 * vector being allocated and returned by pci_device_read_irq() in cfg,irq[0]
				 */
				for( i = 1; i < max_device_supported_interrupts; i++ ) {
					pci_err = cap_msix_set_irq_entry( ext->pci.dev_hdl, ext->pci.cap.msix, i, -1 );
					if( pci_err != PCI_ERR_OK ) {
						eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 2,
							"%s: Disable of MSI-X interrupt entry %u failed: %s",
							__FUNCTION__, i, pci_strerror( pci_err ) );
					}
					else {
						eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 5,
							"%s: MSI-X interrupt entry %u disabled", __FUNCTION__, i );
					}
				}
				/* now enable the capability */
				pci_err = pci_device_cfg_cap_enable( ext->pci.dev_hdl, pci_reqType_e_MANDATORY, ext->pci.cap.msix );
				if( pci_err != PCI_ERR_OK ) {
					free( ext->pci.cap.msix );
					ext->pci.cap.msix = NULL;
					eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 2,
						"%s: Unable to enable MSI-X capabilities, %s", __FUNCTION__, pci_strerror( pci_err ) );
				}
				else {
					slogf (_SLOGC_NETWORK, _SLOG_INFO, "%s: MSI-X capabilities enabled", __FUNCTION__);
					/* unmask the interrupts we are interested in */
					pci_err = cap_msix_unmask_irq_entry( ext->pci.dev_hdl, ext->pci.cap.msix, 0 );
					if( pci_err != PCI_ERR_OK ) {
						eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 2,
							"%s: Unmask of MSI-X interrupt entry 0 failed: %s",
							__FUNCTION__, pci_strerror( pci_err ) );
					}
					else {
						eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 5,
							"%s: MSI-X interrupt entry 0 unmasked", __FUNCTION__ );
					}
				}
			}
		}
		else {
			eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 6,
				"%s:  Unable to find MSI-X capability",
				__FUNCTION__ );
		}
#endif
		/* ====	 MSI capability	 ==== (only if MSI-X not enabled) */
		if( !pci_device_cfg_cap_isenabled( ext->pci.dev_hdl, ext->pci.cap.msix ) ) {
			idx = pci_device_find_capid( ext->pci.bdf, CAPID_MSI );
			if( idx >= 0 ) {
				pci_err = pci_device_read_cap( ext->pci.bdf, &ext->pci.cap.msi, idx );
				if( pci_err != PCI_ERR_OK ) {
					ext->pci.cap.msi = NULL;
					eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 2,
						"%s: Unable to read MSI capabilities, %s",
						__FUNCTION__, pci_strerror( pci_err ) );
				}
				else {
/*
 * The current driver code only supports 1 MSI interrupt.
 *
 * Adding support for multiple interrupts can be accomplished by setting this to "NELEMENTS(cfg->IRQRegisters)".
 * However, doing so previously caused issues on some AMD boards so this change should be made with care.
 */
					const uint_t max_driver_supported_interrupts = 1; //NELEMENTS (cfg->IRQRegisters);

					const uint_t max_device_supported_interrupts = cap_msi_get_nirq( ext->pci.cap.msi );
					/* before enabling the MSI capability, configure the desired number of interrupts */
					if( max_device_supported_interrupts > max_driver_supported_interrupts ) {
						pci_err = cap_msi_set_nirq( ext->pci.dev_hdl, ext->pci.cap.msi, max_driver_supported_interrupts );
						if( pci_err != PCI_ERR_OK ) {
							free( ext->pci.cap.msi );
							ext->pci.cap.msi = NULL;
							eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 2,
								"%s: Device supports %u MSI interrupts but we can handle only %u and attempt to limit failed, %s",
								__FUNCTION__, max_device_supported_interrupts, max_driver_supported_interrupts, pci_strerror( pci_err ) );
						}
					}
					if( pci_err == PCI_ERR_OK ) {
						pci_err = pci_device_cfg_cap_enable( ext->pci.dev_hdl, pci_reqType_e_MANDATORY, ext->pci.cap.msi );
						if( pci_err != PCI_ERR_OK ) {
							free( ext->pci.cap.msi );
							ext->pci.cap.msi = NULL;
							eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 5,
								"%s: Unable to enable MSI capabilities, %s",
								__FUNCTION__, pci_strerror( pci_err ) );
						}
						else {
							eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 5,
								"%s: MSI capabilities enabled",
								__FUNCTION__ );
							const uint_t num_irq = min( max_driver_supported_interrupts, max_device_supported_interrupts );
							uint_t i;
							for( i = 0; i < num_irq; i++ ) {
								pci_err = cap_msi_unmask_irq_entry( ext->pci.dev_hdl, ext->pci.cap.msi, i );
								/* if pci_err == PCI_ERR_ENOTSUP, it just means per vector masking is not supported */
								if( pci_err == PCI_ERR_OK ) {
									eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 5,
										"%s: PVM supported. MSI interrupt entry %u unmasked",
										__FUNCTION__, i );
								}
								else if( pci_err != PCI_ERR_ENOTSUP ) {
									eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 5,
										"%s: Attempt to unmask MSI interrupt entry %u failed, %s",
										__FUNCTION__, i, pci_strerror( pci_err ) );
								}
								else {
									// nothing
								}
							}
						}
					}
				}
			}
			else {
				eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 6,
					"%s: Unable to find MSI capability",
					__FUNCTION__ );
			}
		}
	}
	return( EOK );
}

#ifndef BS_AHCI_PCI_CONFIG
static int eide_pci_config( SIM_HBA *hba, EIDE_PRODUCT *prod, pci_vid_t vid, pci_did_t did )
{
	SIM_EIDE_EXT		*ext;
	SIM_CONFIG_INFO		*cfg;
	int					idx;
	pci_revid_t			rev_id;
	pci_ba_t			ba[max(NELEMENTS(cfg->IOPort_Base), 7)];
	int_t				nba = NELEMENTS(ba);
	pci_irq_t			irq[NELEMENTS(cfg->IRQRegisters)];
	int_t				nirq = NELEMENTS(irq);
	pci_cmd_t			cmd;
	pci_err_t			pci_err;

	ext = (SIM_EIDE_EXT *)hba->ext;
	cfg = &hba->cfg;

	if( ( eide_ctrl.gflags & EIDE_GFLG_SCAN ) ) {
		cfg->Device_ID.DevID = vid;
		cfg->Device_ID.DevID |= (did << 16);
	}

	cfg->Device_ID.LogicalID = prod->class;
	pci_device_read_revid( ext->pci.bdf, &rev_id );
	cfg->Device_ID.SerialNum |= rev_id;
	pci_err = pci_device_read_ba( ext->pci.dev_hdl, &nba, ba, pci_reqType_e_UNSPECIFIED );
	if( pci_err != PCI_ERR_OK ) {
		eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 2,
			"%s: pci_device_read_ba failed: %s",
			__FUNCTION__, pci_strerror( pci_err ) );
		return( CAM_FAILURE );
	}
	/* assign base addresses */
	for( idx = 0; idx < nba; idx++ ) {
		switch( ba[idx].type) {
			case pci_asType_e_NONE:
				break;
			case pci_asType_e_MEM:
				if( ( ba[idx].attr & pci_asAttr_e_EXPANSION_ROM) != 0 ) {
					eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_WARNING, 4,
						"%s: ROM BAR detected on ba idx %d, ignoring",
						__FUNCTION__, idx );
					break;
				}
				else {
					if( cfg->NumMemWindows < NELEMENTS( cfg->MemBase ) ) {
						cfg->MemBase[cfg->NumMemWindows] = ba[idx].addr;
						cfg->MemLength[cfg->NumMemWindows] = ba[idx].size;
						cfg->MemAttrib[cfg->NumMemWindows] = ba[idx].attr;

						eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 1,
								 "%s: MemBase[%u] = 0x%"PRIx64", MemLength[%u] = %u, MemAttrib[%u] = 0x%x",
								 __FUNCTION__, cfg->NumMemWindows, cfg->MemBase[cfg->NumMemWindows],
								 cfg->NumMemWindows, cfg->MemLength[cfg->NumMemWindows],
								 cfg->NumMemWindows,  cfg->MemAttrib[cfg->NumMemWindows] );

						cfg->NumMemWindows++;
					}
					else {
						eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_WARNING, 1,
									"Too many BAR's, ignoring BAR %d @ idx: %u", ba[idx].bar_num, idx );
					}
				}
				break;
			case pci_asType_e_IO:
				if( cfg->NumIOPorts < NELEMENTS( cfg->IOPort_Base ) ) {
					cfg->IOPort_Base[cfg->NumIOPorts] = ba[idx].addr;
					cfg->IOPort_Length[cfg->NumIOPorts] = ba[idx].size;

					eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 1,
							 "%s: IOBase[%u] = 0x%"PRIx64", IOLength[%u] = %u",
							 __FUNCTION__, cfg->NumIOPorts, cfg->IOPort_Base[cfg->NumIOPorts],
							 cfg->NumIOPorts, cfg->IOPort_Length[cfg->NumIOPorts] );

					cfg->NumIOPorts++;
				}
				else {
					eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_WARNING, 1,
								"Too many BAR's, ignoring BAR %d @ idx: %u", ba[idx].bar_num, idx );
				}
				break;
			default:
				eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_WARNING, 3,
					"%s: Unknown BA type %d.",
					__FUNCTION__, idx );
				break;
		}
	}

	check_capabilities( hba );

		// need to ensure bus master is enabled
	eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s: B%u:D%u:F%u, Check bus mastering is enabled", __FUNCTION__,
			PCI_BUS( ext->pci.bdf ), PCI_DEV( ext->pci.bdf ), PCI_FUNC( ext->pci.bdf ) );

	pci_err = pci_device_read_cmd( ext->pci.bdf, &cmd );
	if( pci_err != PCI_ERR_OK ) {
		eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 2,
				"%s: pci_device_read_cmd() failed: %s", __FUNCTION__, pci_strerror( pci_err ) );
		return( ENXIO );
	}
	else if( ( cmd & ( 1u << 2 ) ) == 0 ) {
		pci_err = pci_device_write_cmd( ext->pci.dev_hdl, cmd | ( 1u << 2 ), &cmd );
		if( pci_err != PCI_ERR_OK ) {
			eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 2,
					"%s: pci_device_write_cmd() failed: %s", __FUNCTION__, pci_strerror( pci_err ) );
			return( ENXIO );
		}
		else if( ( cmd & ( 1u << 2 ) ) == 0 ) {
			eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_WARNING, 2,
					"%s: pci_device_write_cmd() ok but cmd reg is 0x%x", __FUNCTION__, cmd );
		}
		else {
			eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s: bus mastering is now enabled", __FUNCTION__ );
		}
	}
	else {
		eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s: bus mastering already enabled", __FUNCTION__ );
	}

	if( cfg->NumIRQs == 0 ) {
		pci_err = pci_device_read_irq( ext->pci.dev_hdl, &nirq, irq );
		if( pci_err != PCI_ERR_OK ) {
			eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 2,
				"%s: pci_device_read_irq failed: %s",
				__FUNCTION__, pci_strerror( pci_err ) );
			return( CAM_FAILURE );
		}
		else if( nirq < 0 ) {
			eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 2,
				"%s: Device configured for %d more IRQ's than the %u the driver can handle",
				__FUNCTION__, -nirq, NELEMENTS( irq ) );
			return( CAM_FAILURE );
		}
		else {
			// nothing
		}
		eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 5,
			"%s: Number of irqs: %u",
			__FUNCTION__, nirq );
		cfg->NumIRQs = nirq;
		for( idx = 0; idx < nirq; idx++ ) {
			cfg->IRQRegisters[idx] = irq[idx];
		}
	}
	return( CAM_SUCCESS );
}
#endif

static EIDE_PRODUCT *eide_is_supported( pci_vid_t vid, pci_did_t did, pci_ccode_t class )
{
	EIDE_VENDOR		*vend;
	EIDE_PRODUCT	*prod;

	class &= ~0xff;
	for( vend = eide_vendors; vend->vid; vend++ ) {
		if( vend->vid == vid ) {
			for( prod = vend->chipsets; prod->did; prod++ ) {
				if( ( prod->did == did ) && ( ( prod->class == class ) ||
						( prod->class == PCI_CLASS_WILDCARD ) ) ) {
					return( prod );
				}
			}
		}
	}
	if( class == PCI_CLASS_AHCI ) {
		return( &eide_dflt_product[0] );
	}

	return( NULL );
}

int eide_pci_device_find( SIM_HBA *hba, pci_vid_t _vid, pci_did_t _did, pci_ccode_t class )
{
	SIM_EIDE_EXT	*ext;
	EIDE_PRODUCT	*prod;
	bool_t			device_found;
	int_t			idx;
	pci_err_t		pci_err;
	pci_bdf_t		bdf;
	pci_devhdl_t	dev_hdl;
	pci_vid_t		vid;
	pci_did_t		did;

	device_found	= false;
	idx				= hba ? hba->cfg.Device_ID.SerialNum >> 16 : 0;
	vid				= _vid;
	did				= _did;

	while( ( bdf = pci_device_find( idx, _vid, _did, class ) ) != PCI_BDF_NONE ) {
		eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 5,
			"%s: Found device B%u:D%u:F%u",
			__FUNCTION__, PCI_BUS(bdf), PCI_DEV(bdf), PCI_FUNC(bdf));
		if( class == PCI_CCODE_STORAGE_SATA_ANY ) {
			pci_err = pci_device_read_vid( bdf, &vid );
			if( pci_err != PCI_ERR_OK ) {
				eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 2, "%s: Failure to read VID: %s",
						__FUNCTION__, pci_strerror( pci_err ) );
				return( pci_err );
			}

			pci_err = pci_device_read_did( bdf, &did );
			if( pci_err != PCI_ERR_OK ) {
				eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 2, "%s: Failure to read DID: %s",
						__FUNCTION__, pci_strerror( pci_err ) );
				return( pci_err );
			}
		}
			// The interface type of the class, last 2 bytes, will be ignored within eide_is_supported.
		prod = eide_is_supported( vid, did, class );
		if( prod != NULL ) {
			dev_hdl = pci_device_attach( bdf, prod->aflags, &pci_err );
			if( pci_err == PCI_ERR_OK ) {
				if( hba == NULL ) {
					hba = eide_alloc_hba( );
				}
				if( hba ) {
					ext = (SIM_EIDE_EXT *)hba->ext;
					ext->pci.bdf = bdf;
					ext->pci.dev_hdl = dev_hdl;
					eide_pci_config( hba, prod, vid, did );

					eide_xpt_device_notify( hba, CAM_TRUE );

					if( prod->init( hba ) != CAM_SUCCESS ) {
						eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1,
							"%s: Failure to complete device initialization", __FUNCTION__ );

						eide_xpt_device_notify( hba, CAM_FALSE );

						pci_err = pci_device_detach( ext->pci.dev_hdl );
						if( pci_err != PCI_ERR_OK ) {
							eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s: Failure to detach device: %s",
									__FUNCTION__, pci_strerror( pci_err ) );
							return( pci_err );
						}

						eide_free_hba( hba );
						hba = NULL;
						return( CAM_FAILURE );
					}
					strlcpy( (char *)hba->cfg.Description, prod->name, sizeof( hba->cfg.Description ) );
					hba = NULL;
					device_found = true;
				}
			}
			else {
					// don't error out on owned, when we are scanning based on class
				if( ( eide_ctrl.nhba == 1 ) || ( pci_err != PCI_ERR_ATTACH_OWNED ) || ( ( _vid != PCI_VID_ANY ) && ( _did != PCI_DID_ANY ) ) ) {
					  eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1,
							"%s: Failure to attach device: %s",
							__FUNCTION__, pci_strerror( pci_err ) );
					return( pci_err );
				}
				device_found = true;
			}
		
		}
		idx++;
	}
	return( device_found ? CAM_SUCCESS : PCI_BDF_NONE );
}


int eide_pci_scan( void )
{
	SIM_HBA				*hba;
	EIDE_PRODUCT		*prod;
	pci_vid_t			ven_id;
	int_t				dev_idx;
	int_t				ven_idx;
	int_t				result;

	if( eide_ctrl.pci_status != EOK ) {
		return( CAM_FAILURE );
	}
	hba = TAILQ_FIRST( &eide_ctrl.hlist );

		// Search for known devices
	eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 5, "%s: Scanning for known devices", __FUNCTION__);

	for( ven_idx = 0; eide_vendors[ven_idx].vid != 0; ven_idx++ ) {
		ven_id = eide_vendors[ven_idx].vid;
		for( dev_idx = 0; eide_vendors[ven_idx].chipsets[dev_idx].did != 0; dev_idx++ ) {
			prod = &eide_vendors[ven_idx].chipsets[dev_idx];
			result = eide_pci_device_find( hba, ven_id, prod->did, prod->class );
			if( result != CAM_SUCCESS ) {
				if( result != PCI_BDF_NONE ) {
					eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s: Unexpected result from scanning known devices: %d",
							__FUNCTION__, result );
				}
			}
			else {
				hba = NULL;
			}

		}
	}

		// Search for generic devices
	eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 5, "%s: Scanning for generic devices", __FUNCTION__ );
	result = eide_pci_device_find( hba, PCI_VID_ANY, PCI_DID_ANY, PCI_CCODE_STORAGE_SATA_ANY );
	if( result != CAM_SUCCESS ) {
		if( result != PCI_BDF_NONE ) {
			eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s: Unexpected result from scanning generic devices: %d",
					__FUNCTION__, result );
		}
	}
	return( CAM_SUCCESS );
}

int eide_pci_device( SIM_HBA *hba )
{
	int_t			result;
	pci_did_t		dev_id;
	pci_vid_t		ven_id;

	if( eide_ctrl.pci_status != EOK ) {
		return( CAM_FAILURE );
	}

	ven_id	= hba->cfg.Device_ID.DevID & 0xffff;
	dev_id	= hba->cfg.Device_ID.DevID >> 16;

	result = eide_pci_device_find( hba, ven_id, dev_id, PCI_CCODE_STORAGE_SATA_ANY );
	if( result == CAM_SUCCESS ) {
		return( CAM_SUCCESS );
	}

	if( result != PCI_BDF_NONE ) {
		eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1, "%s: Unexpected result from scanning specific device: %d",
				__FUNCTION__, result );
	}
	return( CAM_FAILURE );
}

int pci_dma_addr_translate( pci_devhdl_t hdl, uint64_t addr, uint64_t size, uint64_t* x_addr )
{
	pci_ba_t as_xlate;

	if( eide_ctrl.pci_status != EOK ) {
		*x_addr = addr;
		return( EOK );
	}

	const pci_ba_t as_bm = PCI_BA_FILL( addr, size );

	pci_err_t pci_err = pci_device_map_as( hdl, &as_bm, &as_xlate );
	if( pci_err != PCI_ERR_OK ) {
		eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_ERROR, 1,
			"%s: Unable to obtain buffer translation information: %s",
			__FUNCTION__, pci_strerror( pci_err ) );
		return( pci_err );
	}
	*x_addr = as_xlate.addr;
	return( EOK );
}
