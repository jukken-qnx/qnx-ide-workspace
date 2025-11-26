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


// Module Description:  board specific interface

#include <sim_eide.h>


void bus_sync( SIM_HBA *hba)
{
	/* Bus synchronization */
	dsb();
}

static int ahci_vend_spec_init( SIM_HBA *hba )
{
	SIM_EIDE_EXT		*ext;

	ext = (SIM_EIDE_EXT *)hba->ext;

	/* Rx Watermark setting  */
	mwrite32( ext->pci.base + AHCI_VEND_PTC, PTC_RX_WM_VAL + PTC_RSVD );

	return CAM_SUCCESS;
}

int bs_init( SIM_HBA *hba )
{
	ahci_vend_spec_init( hba );
	return CAM_SUCCESS;
}

/* HW-20321: NXP provided this code to delay initialization until a
 * valid signature is read from one of the ports. Without it, significant problems
 * are encountered interacting with the device (HW-26315)
 */
#define MX8X_SIGNATURE_WAIT_TIME 1000U
int bs_init_late( SIM_HBA *hba )
{
        SIM_EIDE_EXT *ext = (SIM_EIDE_EXT *)hba->ext;
	unsigned wtime = MX8X_SIGNATURE_WAIT_TIME;

        eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s: AHCI wait for signature (up to %d ms) ", __FUNCTION__, MX8X_SIGNATURE_WAIT_TIME );

        while( wtime != 0U ) {
                if ( mread32( ext->pci.base + AHCI_SIG( 0 ) ) != 0xFFFFFFFFU ) {
                        eide_slogf( NULL, _SLOGC_SIM_AHCI, _SLOG_INFO, 1, "%s: Signature recieved, waited ~%d ms ", __FUNCTION__, (MX8X_SIGNATURE_WAIT_TIME - wtime) );
			return CAM_SUCCESS;
                }
                delay( 1 );
                wtime--;
        }

	return CAM_FAILURE;
}
