/*
 * Copyright (c) 2014, 2023, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017-2018 NXP
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 * This file may contain contributions from others, either as
 * contributors under the License or as licensors under other terms.
 * Please review this entire file for other proprietary rights or license
 * notices, as well as the QNX Development Suite License Guide at
 * http://licensing.qnx.com/license-guide/ for other information.
 */

#include <startup.h>
#include "board.h"
#include "imx_startup.h"
#if defined (IMX_ARM_TRUSTED_FIRMWARE_ENABLED) && (IMX_ARM_TRUSTED_FIRMWARE_ENABLED == 1)
#include <soc/nxp/imx8/common/imx_smc_call.h>
#endif

#if defined (IMX_ARM_TRUSTED_FIRMWARE_ENABLED) && (IMX_ARM_TRUSTED_FIRMWARE_ENABLED == 1)
const uint64_t imx8x_core_affinity[6] = {
    0x0000,
    0x0001,
    0x0002,
    0x0003,
    0x0100,
    0x0101,
};
#endif

uintptr_t   secondary_start;      /* Start address for cores waiting in cstart.S */
long        secondary_cpu;        /* CPU being woken up */
/**
 * Return CPU core number.
 *
 * @return CPU core number.
 */
unsigned board_smp_num_cpu(void)
{
    unsigned board_smp_max_cpu;
#ifdef VARIANT_qm
    /* i.MX8 QuadMax */
    board_smp_max_cpu = (imx8_startup_data.imx8qp_type) ? (unsigned)IMX_QP_MCU_CORES_NUMBER : (unsigned)IMX_QM_MCU_CORES_NUMBER;
#elif VARIANT_qxp || VARIANT_dxl
    /* i.MX8 QuadXPlus */
    board_smp_max_cpu = (imx8_startup_data.imx8dual_type) ? (unsigned)IMX_DXx_MCU_CORES_NUMBER : (unsigned)IMX_QXP_MCU_CORES_NUMBER;
#else
    #error "Unsupported imx8 variant"
#endif

    return board_smp_max_cpu;
}

/**
 * Perform any board specific SMP initialisation.
 *
 * @param smp      Pointer to smp_entry structure.
 * @param num_cpus CPU cores number.
 */
void board_smp_init(struct smp_entry *smp, const unsigned num_cpus)
{
    smp->send_ipi = (void *)&sendipi_gic_v3_sr;
}

static __inline__ void smp_signal(void)
{
    __asm__ __volatile__(
        "dsb sy\n"
        "sev\n"
        : : : "memory"
    );
}

/**
 * Initialize and start secondary CPU core.
 *
 * @param cpu   CPU core index.
 * @param start CPU reset address.
 *
 * @return  CPU core start status.
 * @retval  0   CPU core start failed.
 * @retval  1   Success, OK.
 */
int board_smp_start(const unsigned cpu, void (*start)(void))
{
#if defined (IMX_ARM_TRUSTED_FIRMWARE_ENABLED) && (IMX_ARM_TRUSTED_FIRMWARE_ENABLED == 1)
    imx_smc_status_t status;
#endif

    /* Disable MMU */
    board_mmu_disable();

#if defined (IMX_ARM_TRUSTED_FIRMWARE_ENABLED) && (IMX_ARM_TRUSTED_FIRMWARE_ENABLED == 1)
    status = imx_sec_firmware_psci(IMX_PSCI_CPU_ON_AARCH64, imx8x_core_affinity[cpu], (uintptr_t)start, 0x00, 0x00);
    if (status != IMX_PSCI_SUCCESS) {
        crash("Cortex-A core %d start failed! Status: 0x%x. \n", cpu, status);
    }
#else
    /*
     * Secondary cores will be spinning in _start.S
     */
    secondary_start = (uintptr_t)start;
    if (cpu <= 3) {
        secondary_cpu = (long)cpu;
    } else {
        secondary_cpu = (long)(0x100 | (cpu - 4));
    }
    smp_signal();
#endif

    return 1;
}

/**
 * Perform any board/cpu-specific actions required to adjust the cpu number.
 *
 * @param cpu CPU core number.
 *
 * @return    Adjusted CPU core number.
 */
unsigned board_smp_adjust_num(const unsigned cpu)
{
    return cpu;
}

