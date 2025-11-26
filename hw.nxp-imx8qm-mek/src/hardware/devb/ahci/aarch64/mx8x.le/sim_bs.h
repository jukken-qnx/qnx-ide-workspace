/*
 * $QNXLicenseC:
 * Copyright 2017, 2025, BlackBerry Limited. All rights reserved.
 * Copyright 2017-2019 NXP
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


// Module Description:  board specific

#ifndef _BS_H_INCLUDED
#define _BS_H_INCLUDED

/* Vendor Specific Register Offsets */
#define AHCI_VEND_PCFG  0xA4
#define AHCI_VEND_PPCFG 0xA8
#define AHCI_VEND_PP2C  0xAC
#define AHCI_VEND_PP3C  0xB0
#define AHCI_VEND_PP4C  0xB4
#define AHCI_VEND_PP5C  0xB8
#define AHCI_VEND_AXICC 0xBC
#define AHCI_VEND_PAXIC 0xC0
#define AHCI_VEND_PTC   0xC8		// Port TransCfg (PTC)
    #define PTC_RX_WM_VAL	0x40
    #define PTC_RSVD		(1 << 27)

int bs_init( SIM_HBA *hba );
int bs_init_late( SIM_HBA *hba );
#define bs_dinit( _h )		(CAM_SUCCESS)

#define BUS_SYNC
void bus_sync( SIM_HBA *hba);

#define MREAD8
static __inline__ _Uint8t __attribute__((__unused__))
mread8(_Uintptrt __addr) {
    _Uint32t	__data;
    _Uint32t	__shift;
    _Uintptrt	__base;

    __base =  (__addr & ~0x3ULL);
	__shift = (_Uint32t)(__addr & 0x03ULL) << 3;

    __data = *(volatile _Uint32t *) (__base);
    __data >>= __shift;
    __data &= 0xFF;

    return(__data);
}

#define MWRITE8
static __inline__ void __attribute__((__unused__))
mwrite8(_Uintptrt __addr, _Uint8t __data) {
    _Uint32t	__shift;
    _Uint32t	__regval;
    _Uintptrt	__base;

    __base =  (__addr & ~0x3ULL);
	__shift = (_Uint32t)(__addr & 0x03ULL) << 3;

    __data <<= __shift;

    __regval = *(volatile _Uint32t *)__base;
    __regval &= ~(0xff << __shift);
    __regval |= __data;

    *(volatile _Uint32t *)__base = __regval;
}

#endif
