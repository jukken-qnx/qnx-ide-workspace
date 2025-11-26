/*
 * $QNXLicenseC:
 * Copyright 2016, QNX Software Systems.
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
#ifndef    AHCI_PCI_H
#define    AHCI_PCI_H

#include <sim_eide.h>
#include <pci/pci.h>
#include <sys/siginfo.h>
#include <sys/slogcodes.h>
#include <libgen.h>
#include <unistd.h>

#ifdef    __cplusplus
extern "C" {
#endif

// Set up the PCI_DEVNODE_* defines based on compiling against PCIv3 or pre PCIv3
#if defined(PCI_ENVVAR_PCI_PARTITION_NAME)
// PCIv3
#define PCI_DEVNODE_ENVVAR_NAME (PCI_ENVVAR_PCI_PARTITION_NAME)
#define PCI_DEVNODE_DEFAULT_NAME "/dev/"PCI_SERVER_PARTITION_NAME_DEFAULT
#elif defined(PCI_ENVVAR_PCI_SERVER_NODE_NAME)
// pre PCIv3
#define PCI_DEVNODE_ENVVAR_NAME (PCI_ENVVAR_PCI_SERVER_NODE_NAME)
#define PCI_DEVNODE_DEFAULT_NAME PCI_SERVER_NODE_NAME_DEFAULT
#else
#error "Unknown PCI version"
#endif		// PCI_ENVVAR_PCI_PARTITION_NAME

#define PCI_DEVICE_ID_AL_M5287_SATA             0x5287
#define PCI_DEVICE_ID_ATI_SB400_SATA_A          0x4379
#define PCI_DEVICE_ID_ATI_SB400_SATA_R          0x437a
#define PCI_DEVICE_ID_ATI_SB600_SATA_A          0x4380
#define PCI_DEVICE_ID_ATI_SB600_SATA_R          0x4381
#define PCI_DEVICE_ID_INTEL_6300ESB_SATA_A      0x25a3
#define PCI_DEVICE_ID_INTEL_6300ESB_SATA_R      0x25b0
#define PCI_DEVICE_ID_INTEL_63XXESB_SATA_A      0x2681
#define PCI_DEVICE_ID_INTEL_82801FB_SATA        0x2651
#define PCI_DEVICE_ID_INTEL_82801FBM_SATA       0x2653
#define PCI_DEVICE_ID_INTEL_82801GB_SATA_A      0x27c1
#define PCI_DEVICE_ID_INTEL_82801GB_SATA_AM     0x27c5
#define PCI_DEVICE_ID_INTEL_82801GB_SATA_R      0x27c3
#define PCI_DEVICE_ID_INTEL_82801HB_SATA_A      0x2821
#define PCI_DEVICE_ID_INTEL_82801HB_SATA_A2     0x2824
#define PCI_DEVICE_ID_INTEL_82801HB_SATA_R      0x2822
#define PCI_DEVICE_ID_INTEL_82801HBM_SATA_A     0x2829
#define PCI_DEVICE_ID_INTEL_82801IB_SATA_A      0x2922
#define PCI_DEVICE_ID_INTEL_82801IB_SATA_A2     0x2923
#define PCI_DEVICE_ID_INTEL_82801IB_SATA_A3     0x2929
#define PCI_DEVICE_ID_INTEL_82801JD_SATA_A      0x3a02
#define PCI_DEVICE_ID_INTEL_82801JD_SATA_R      0x3a05
#define PCI_DEVICE_ID_INTEL_82801JI_SATA_A      0x3a22
#define PCI_DEVICE_ID_INTEL_82801JI_SATA_R      0x3a25
#define PCI_DEVICE_ID_INTEL_IOH_SATA_A          0x880b
#define PCI_DEVICE_ID_INTEL_PCH_SATA_A          0x3b22
#define PCI_DEVICE_ID_INTEL_PCH_SATA_A2         0x3b23
#define PCI_DEVICE_ID_INTEL_PCH_SATA_AM         0x3b29
#define PCI_DEVICE_ID_INTEL_PCH_SATA_AM2        0x3b2f
#define PCI_DEVICE_ID_JMICRON_JMB360            0x2360
#define PCI_DEVICE_ID_JMICRON_JMB361            0x2361
#define PCI_DEVICE_ID_JMICRON_JMB362            0x2362
#define PCI_DEVICE_ID_JMICRON_JMB363            0x2363
#define PCI_DEVICE_ID_JMICRON_JMB364            0x2364
#define PCI_DEVICE_ID_JMICRON_JMB365            0x2365
#define PCI_DEVICE_ID_JMICRON_JMB366            0x2366
#define PCI_DEVICE_ID_MARVELL_88SX6101          0x6101
#define PCI_DEVICE_ID_MARVELL_88SX6145          0x6145
#define PCI_DEVICE_ID_STMICRO_SATAII            0xcc06

#define PCI_BA_FILL( _ba_addr, _ba_size) \
    {\
        .addr = (_ba_addr), \
        .size = (_ba_size), \
        .attr = pci_asAttr_e_64BIT | pci_asAttr_e_INBOUND | pci_asAttr_e_CONTIG,\
        .type = pci_asType_e_MEM\
    }

void eide_pci_init( void );
int eide_pci_scan( void );
int eide_pci_device_find( SIM_HBA *hba, pci_vid_t _vid, pci_did_t _did, pci_ccode_t class );
int pci_dma_addr_translate (pci_devhdl_t hdl, uint64_t addr, uint64_t size, uint64_t* x_addr);
int eide_pci_device( SIM_HBA *hba );

#ifdef __cplusplus
};
#endif

#endif
