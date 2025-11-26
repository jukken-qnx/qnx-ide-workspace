/*
 * Copyright (c) 2014, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017-2018, 2025 NXP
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
 * $
 */

/*
 * i.MX General Interrupt Controller support.
 */

#include <stdbool.h>
#include <aarch64/gic.h>
#include <soc/nxp/imx8/qm/mx8m.h>
#include <soc/nxp/imx8/common/imx_pcie.h>
#include <soc/nxp/imx8/common/imx_intmux.h>
#include "imx_startup.h"

/**
 * <h2 class="groupheader"> Interrupt vector mapping</h2>
 * <div class="memitem">
 * <div class="memproto">
 * Interrupt vector:<br/>
 * </div>
 *  <div class="memdoc">
 *   <UL>
 *    <li> 32 - 543: ARM General Interrupt Controller (same IRQs as defined in corresponding reference manual)
 *    <li>544 - 575: GPIO 0 interrupts, device GPIO0[0 - 31]
 *    <li>576 - 607: GPIO 1 interrupts, device GPIO1[0 - 31]
 *    <li>608 - 639: GPIO 2 interrupts, device GPIO2[0 - 31]
 *    <li>640 - 671: GPIO 3 interrupts, device GPIO3[0 - 31]
 *    <li>672 - 703: GPIO 4 interrupts, device GPIO4[0 - 31]
 *    <li>704 - 735: GPIO 5 interrupts, device GPIO5[0 - 31]
 *    <li>736 - 767: GPIO 6 interrupts, device GPIO6[0 - 31]
 *    <li>768 - 799: GPIO 7 interrupts, device GPIO7[0 - 31]
 *    <li>800 - 831: DC0 LVDS steer interrupts
 *    <li>832 - 863: DC1 LVDS steer interrupts
 *    <li>864 - 895: DC0 MIPI steer interrupts
 *    <li>896 - 927: DC1 MIPI steer interrupts
 *    <li>928 - 959: MIPI CSI0 steer interrupts
 *    <li>960 - 991: MIPI CSI1 steer interrupts
 *    <li>992 - 1023: HDMI RX steer interrupts
 *    <li>992 - 1055: HDMI TX steer interrupts
 *    <li>1056 - 1087: CM4_0 INTMUX channel 0 interrupts
 *    <li>1088 - 1119: CM4_0 INTMUX channel 1 interrupts
 *    <li>1120 - 1151: CM4_0 INTMUX channel 2 interrupts
 *    <li>1152 - 1183: CM4_0 INTMUX channel 3 interrupts
 *    <li>1184 - 1215: CM4_0 INTMUX channel 4 interrupts
 *    <li>1216 - 1247: CM4_0 INTMUX channel 5 interrupts
 *    <li>1248 - 1279: CM4_0 INTMUX channel 6 interrupts
 *    <li>1280 - 1311: CM4_0 INTMUX channel 7 interrupts
 *    <li>1312 - 1343: CM4_1 INTMUX channel 0 interrupts
 *    <li>1344 - 1375: CM4_1 INTMUX channel 1 interrupts
 *    <li>1376 - 1407: CM4_1 INTMUX channel 2 interrupts
 *    <li>1408 - 1439: CM4_1 INTMUX channel 3 interrupts
 *    <li>1440 - 1471: CM4_1 INTMUX channel 4 interrupts
 *    <li>1472 - 1503: CM4_1 INTMUX channel 5 interrupts
 *    <li>1504 - 1535: CM4_1 INTMUX channel 6 interrupts
 *    <li>1536 - 1567: CM4_1 INTMUX channel 7 interrupts
 *    <li>4096 - 4351: PCIeA MSI interrupts, device MSI[0 - 255]
 *    <li>4352 - 4607: PCIeB MSI interrupts, device MSI[0 - 255]
 *   </UL>
 *  </div>
 * </div>
 */

/*
 *
 * Prioritizing them within the callouts will be done as follows
 *
 * highest priority - bit 0 in set 0 (return 0)
 *     :
 *               - bit 31 in set 0 (return 31)
 *               - bit 0 in set 1 (return 32)
 *     :
 *               - bit 31 in set 6 (return 223)
 *               - bit 0 in set 7 (return 224)
 *     :
 * 2nd lowest priority - bit 31 in set 7 (return 255)
 * lowest priority - (if no bits set in any of the 8 status registers) return 256 corresponding to PCI INTA
 *
 * This prioritization scheme ensures that MSI/MSI-X vectors are assigned in highest
 * priority order on a FIFO basis by the PCI server
 *
 */

/**
 * Initialize Generic Interrupt Controller (GIC).
 */
void imx_init_intrinfo(imx_startup_data_t *startup_data)
{
    static paddr_t imx_pciea_msi_base = (IMX_PCIEA_BASE + IMX_PCIE_PL_MSICIn_ENB);
    static paddr_t imx_pcieb_msi_base = (IMX_PCIEB_BASE + IMX_PCIE_PL_MSICIn_ENB);

    static paddr_t imx_dc0_lvds_base = IMX_DC0_LVDS_BASE;
    static paddr_t imx_dc1_lvds_base = IMX_DC1_LVDS_BASE;
    static paddr_t imx_dc0_mipi_base = IMX_DC0_MIPI_BASE;
    static paddr_t imx_dc1_mipi_base = IMX_DC1_MIPI_BASE;
    static paddr_t imx_mipi_csi0_base = IMX_MIPI_CSI0_BASE;
    static paddr_t imx_mipi_csi1_base = IMX_MIPI_CSI1_BASE;
    static paddr_t imx_hdmi_rx_base = IMX_HDMI_RX_BASE;
    static paddr_t imx_hdmi_tx_base = IMX_HDMI_TX_BASE;

    static paddr_t imx_gpio0_base = IMX_GPIO0_BASE;
    static paddr_t imx_gpio1_base = IMX_GPIO1_BASE;
    static paddr_t imx_gpio2_base = IMX_GPIO2_BASE;
    static paddr_t imx_gpio3_base = IMX_GPIO3_BASE;
    static paddr_t imx_gpio4_base = IMX_GPIO4_BASE;
    static paddr_t imx_gpio5_base = IMX_GPIO5_BASE;
    static paddr_t imx_gpio6_base = IMX_GPIO6_BASE;
    static paddr_t imx_gpio7_base = IMX_GPIO7_BASE;

    static paddr_t imx_m40_intmux_chn0_base = IMX_M40_INTMUX_BASE + IMX_INTMUX_CHAN(0);
    static paddr_t imx_m40_intmux_chn1_base = IMX_M40_INTMUX_BASE + IMX_INTMUX_CHAN(1);
    static paddr_t imx_m40_intmux_chn2_base = IMX_M40_INTMUX_BASE + IMX_INTMUX_CHAN(2);
    static paddr_t imx_m40_intmux_chn3_base = IMX_M40_INTMUX_BASE + IMX_INTMUX_CHAN(3);
    static paddr_t imx_m40_intmux_chn4_base = IMX_M40_INTMUX_BASE + IMX_INTMUX_CHAN(4);
    static  paddr_t imx_m40_intmux_chn5_base = IMX_M40_INTMUX_BASE + IMX_INTMUX_CHAN(5);
    static paddr_t imx_m40_intmux_chn6_base = IMX_M40_INTMUX_BASE + IMX_INTMUX_CHAN(6);
    static paddr_t imx_m40_intmux_chn7_base = IMX_M40_INTMUX_BASE + IMX_INTMUX_CHAN(7);

    static paddr_t imx_m41_intmux_chn0_base = IMX_M41_INTMUX_BASE + IMX_INTMUX_CHAN(0);
    static paddr_t imx_m41_intmux_chn1_base = IMX_M41_INTMUX_BASE + IMX_INTMUX_CHAN(1);
    static paddr_t imx_m41_intmux_chn2_base = IMX_M41_INTMUX_BASE + IMX_INTMUX_CHAN(2);
    static paddr_t imx_m41_intmux_chn3_base = IMX_M41_INTMUX_BASE + IMX_INTMUX_CHAN(3);
    static paddr_t imx_m41_intmux_chn4_base = IMX_M41_INTMUX_BASE + IMX_INTMUX_CHAN(4);
    static paddr_t imx_m41_intmux_chn5_base = IMX_M41_INTMUX_BASE + IMX_INTMUX_CHAN(5);
    static paddr_t imx_m41_intmux_chn6_base = IMX_M41_INTMUX_BASE + IMX_INTMUX_CHAN(6);
    static paddr_t imx_m41_intmux_chn7_base = IMX_M41_INTMUX_BASE + IMX_INTMUX_CHAN(7);

    const static struct startup_intrinfo pci_steer_intr[] = {
        /* PCIeA MSI/MSI-X interrupts (256) starting at 0x1000) */
        {   .vector_base     = 0x1000,              /* Vector base (MSI/MSI-X 0x1000 - 0x10FF) */
            .num_vectors     = 256,                 /* 256 MSI's */
            .cascade_vector  = IMX_PCIEA_MSI,       /* MSI vector number */
            .cpu_intr_base   = 0,                   /* CPU vector base (MSI/MSI-X from 0 - 255) */
            .cpu_intr_stride = 0,
            .flags           = INTR_FLAG_MSI,
            .id              = { .genflags = INTR_GENFLAG_NOGLITCH, .size = 0, .rtn = &interrupt_id_imx_msi },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_msi },
            .mask            = &interrupt_mask_imx_msi,
            .unmask          = &interrupt_unmask_imx_msi,
            .config          = 0,
            .patch_data      = (paddr_t*)&imx_pciea_msi_base,
            .local_stride    = 0,
        },
        /* PCIeB MSI/MSI-X interrupts (256) starting at 0x1100) */
        {   .vector_base     = 0x1100,              /* Vector base (MSI/MSI-X 0x1100 - 0x11FF) */
            .num_vectors     = 256,                 /* 256 MSI's */
            .cascade_vector  = IMX_PCIEB_MSI,       /* MSI vector number */
            .cpu_intr_base   = 256,                 /* CPU vector base (MSI/MSI-X from 256 - 512) */
            .cpu_intr_stride = 0,
            .flags           = INTR_FLAG_MSI,
            .id              = { .genflags = INTR_GENFLAG_NOGLITCH, .size = 0, .rtn = &interrupt_id_imx_msi },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_msi },
            .mask            = &interrupt_mask_imx_msi,
            .unmask          = &interrupt_unmask_imx_msi,
            .config          = 0,
            .patch_data      = (paddr_t*)&imx_pcieb_msi_base,
            .local_stride    = 0,
        },
        /* GPIO 0 interrupt vectors 544 - 575 (device: GPIO0[0 - 31]) */
        {   .vector_base     = 544,                 /* Vector base */
            .num_vectors     = 32,                  /* Number of vectors */
            .cascade_vector  = IMX_GPIO0_IRQ,       /* Cascade vector */
            .cpu_intr_base   = 0,                   /* CPU vector base */
            .cpu_intr_stride = 0,                   /* CPU vector stride */
            .flags           = 0,                   /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_gpio },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_gpio },
            .mask            = &interrupt_mask_imx_gpio, /* Mask callout */
            .unmask          = &interrupt_unmask_imx_gpio, /* Unmask callout */
            .config          = 0,                   /* Config callout */
            .patch_data      = (paddr_t*)&imx_gpio0_base,
            .local_stride    = 0,
        },
        /* GPIO 1 interrupt vectors 576 - 607 (device: GPIO1[0 - 31]) */
        {   .vector_base     = 576,                 /* Vector base */
            .num_vectors     = 32,                  /* Number of vectors */
            .cascade_vector  = IMX_GPIO1_IRQ,       /* Cascade vector */
            .cpu_intr_base   = 0,                   /* CPU vector base */
            .cpu_intr_stride = 0,                   /* CPU vector stride */
            .flags           = 0,                   /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_gpio },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_gpio },
            .mask            = &interrupt_mask_imx_gpio, /* Mask callout */
            .unmask          = &interrupt_unmask_imx_gpio, /* Unmask callout */
            .config          = 0,                   /* Config callout */
            .patch_data      = (paddr_t*)&imx_gpio1_base,
            .local_stride    = 0,
        },
        /* GPIO 2 interrupt vectors 608 - 639 (device: GPIO2[0 - 31]) */
        {   .vector_base     = 608,                 /* Vector base */
            .num_vectors     = 32,                  /* Number of vectors */
            .cascade_vector  = IMX_GPIO2_IRQ,       /* Cascade vector */
            .cpu_intr_base   = 0,                   /* CPU vector base */
            .cpu_intr_stride = 0,                   /* CPU vector stride */
            .flags           = 0,                   /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_gpio },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_gpio },
            .mask            = &interrupt_mask_imx_gpio, /* Mask callout */
            .unmask          = &interrupt_unmask_imx_gpio, /* Unmask callout */
            .config          = 0,                   /* Config callout */
            .patch_data      = (paddr_t*)&imx_gpio2_base,
            .local_stride    = 0,
        },
        /* GPIO 3 interrupt vectors 640 - 671 (device: GPIO3[0 - 31]) */
        {   .vector_base     = 640,                 /* Vector base */
            .num_vectors     = 32,                  /* Number of vectors */
            .cascade_vector  = IMX_GPIO3_IRQ,       /* Cascade vector */
            .cpu_intr_base   = 0,                   /* CPU vector base */
            .cpu_intr_stride = 0,                   /* CPU vector stride */
            .flags           = 0,                   /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_gpio },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_gpio },
            .mask            = &interrupt_mask_imx_gpio, /* Mask callout */
            .unmask          = &interrupt_unmask_imx_gpio, /* Unmask callout */
            .config          = 0,                   /* Config callout */
            .patch_data      = (paddr_t*)&imx_gpio3_base,
            .local_stride    = 0,
        },
        /* GPIO 4 interrupt vectors 672 - 703 (device: GPIO4[0 - 31]) */
        {   .vector_base     = 672,                 /* Vector base */
            .num_vectors     = 32,                  /* Number of vectors */
            .cascade_vector  = IMX_GPIO4_IRQ,       /* Cascade vector */
            .cpu_intr_base   = 0,                   /* CPU vector base */
            .cpu_intr_stride = 0,                   /* CPU vector stride */
            .flags           = 0,                   /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_gpio },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_gpio },
            .mask            = &interrupt_mask_imx_gpio, /* Mask callout */
            .unmask          = &interrupt_unmask_imx_gpio, /* Unmask callout */
            .config          = 0,                   /* Config callout */
            .patch_data      = (paddr_t*)&imx_gpio4_base,
            .local_stride    = 0,
        },
        /* GPIO 5 interrupt vectors 704 - 735 (device: GPIO5[0 - 31]) */
        {   .vector_base     = 704,                 /* Vector base */
            .num_vectors     = 32,                  /* Number of vectors */
            .cascade_vector  = IMX_GPIO5_IRQ,       /* Cascade vector */
            .cpu_intr_base   = 0,                   /* CPU vector base */
            .cpu_intr_stride = 0,                   /* CPU vector stride */
            .flags           = 0,                   /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_gpio },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_gpio },
            .mask            = &interrupt_mask_imx_gpio, /* Mask callout */
            .unmask          = &interrupt_unmask_imx_gpio, /* Unmask callout */
            .config          = 0,                   /* Config callout */
            .patch_data      = (paddr_t*)&imx_gpio5_base,
            .local_stride    = 0,
        },
        /* GPIO 6 interrupt vectors 736 - 767 (device: GPIO6[0 - 31]) */
        {   .vector_base     = 736,                 /* Vector base */
            .num_vectors     = 32,                  /* Number of vectors */
            .cascade_vector  = IMX_GPIO6_IRQ,       /* Cascade vector */
            .cpu_intr_base   = 0,                   /* CPU vector base */
            .cpu_intr_stride = 0,                   /* CPU vector stride */
            .flags           = 0,                   /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_gpio },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_gpio },
            .mask            = &interrupt_mask_imx_gpio, /* Mask callout */
            .unmask          = &interrupt_unmask_imx_gpio, /* Unmask callout */
            .config          = 0,                   /* Config callout */
            .patch_data      = (paddr_t*)&imx_gpio6_base,
            .local_stride    = 0,
        },
        /* GPIO 7 interrupt vectors 768 - 799 (device: GPIO7[0 - 31]) */
        {   .vector_base     = 768,                 /* Vector base */
            .num_vectors     = 32,                  /* Number of vectors */
            .cascade_vector  = IMX_GPIO7_IRQ,       /* Cascade vector */
            .cpu_intr_base   = 0,                   /* CPU vector base */
            .cpu_intr_stride = 0,                   /* CPU vector stride */
            .flags           = 0,                   /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_gpio },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_gpio },
            .mask            = &interrupt_mask_imx_gpio, /* Mask callout */
            .unmask          = &interrupt_unmask_imx_gpio, /* Unmask callout */
            .config          = 0,                   /* Config callout */
            .patch_data      = (paddr_t*)&imx_gpio7_base,
            .local_stride    = 0,
        },
        /* STEER interrupt vectors */
        {   .vector_base     = IMX_DC0_LVDS_STEER_IRQ0,                /* Vector base */
            .num_vectors     = 32,                                     /* Number of vectors */
            .cascade_vector  = IMX_DC0_LVDS_IRQ,                       /* Cascade vector */
            .cpu_intr_base   = 0,                                      /* CPU vector base */
            .cpu_intr_stride = 0,                                      /* CPU vector stride */
            .flags           = 0,                                      /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_irqsteer },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_irqsteer },
            .mask            = &interrupt_mask_imx_irqsteer,           /* Mask callout */
            .unmask          = &interrupt_unmask_imx_irqsteer,         /* Unmask callout */
            .config          = 0,                                      /* Config callout */
            .patch_data      = (paddr_t*)&imx_dc0_lvds_base,
            .local_stride    = 0,
        },
        /* STEER interrupt vectors */
        {   .vector_base     = IMX_DC1_LVDS_STEER_IRQ0,                /* Vector base */
            .num_vectors     = 32,                                     /* Number of vectors */
            .cascade_vector  = IMX_DC1_LVDS_IRQ,                       /* Cascade vector */
            .cpu_intr_base   = 0,                                      /* CPU vector base */
            .cpu_intr_stride = 0,                                      /* CPU vector stride */
            .flags           = 0,                                      /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_irqsteer },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_irqsteer },
            .mask            = &interrupt_mask_imx_irqsteer,           /* Mask callout */
            .unmask          = &interrupt_unmask_imx_irqsteer,         /* Unmask callout */
            .config          = 0,                                      /* Config callout */
            .patch_data      = (paddr_t*)&imx_dc1_lvds_base,
            .local_stride    = 0,
        },
        /* STEER interrupt vectors */
        {   .vector_base     = IMX_DC0_MIPI_STEER_IRQ0,                /* Vector base */
            .num_vectors     = 32,                                     /* Number of vectors */
            .cascade_vector  = IMX_DC0_MIPI_IRQ,                       /* Cascade vector */
            .cpu_intr_base   = 0,                                      /* CPU vector base */
            .cpu_intr_stride = 0,                                      /* CPU vector stride */
            .flags           = 0,                                      /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_irqsteer },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_irqsteer },
            .mask            = &interrupt_mask_imx_irqsteer,           /* Mask callout */
            .unmask          = &interrupt_unmask_imx_irqsteer,         /* Unmask callout */
            .config          = 0,                                      /* Config callout */
            .patch_data      = (paddr_t*)&imx_dc0_mipi_base,
            .local_stride    = 0,
        },
        /* STEER interrupt vectors */
        {   .vector_base     = IMX_DC1_MIPI_STEER_IRQ0,                /* Vector base */
            .num_vectors     = 32,                                     /* Number of vectors */
            .cascade_vector  = IMX_DC1_MIPI_IRQ,                       /* Cascade vector */
            .cpu_intr_base   = 0,                                      /* CPU vector base */
            .cpu_intr_stride = 0,                                      /* CPU vector stride */
            .flags           = 0,                                      /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_irqsteer },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_irqsteer },
            .mask            = &interrupt_mask_imx_irqsteer,           /* Mask callout */
            .unmask          = &interrupt_unmask_imx_irqsteer,         /* Unmask callout */
            .config          = 0,                                      /* Config callout */
            .patch_data      = (paddr_t*)&imx_dc1_mipi_base,
            .local_stride    = 0,
        },
        /* STEER interrupt vectors */
        {   .vector_base     = IMX_MIPI_CSI0_STEER_IRQ0,                /* Vector base */
            .num_vectors     = 32,                                     /* Number of vectors */
            .cascade_vector  = IMX_MIPI_CSI0_IRQ,                       /* Cascade vector */
            .cpu_intr_base   = 0,                                      /* CPU vector base */
            .cpu_intr_stride = 0,                                      /* CPU vector stride */
            .flags           = 0,                                      /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_irqsteer },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_irqsteer },
            .mask            = &interrupt_mask_imx_irqsteer,           /* Mask callout */
            .unmask          = &interrupt_unmask_imx_irqsteer,         /* Unmask callout */
            .config          = 0,                                      /* Config callout */
            .patch_data      = (paddr_t*)&imx_mipi_csi0_base,
            .local_stride    = 0,
        },
        /* STEER interrupt vectors */
        {   .vector_base     = IMX_MIPI_CSI1_STEER_IRQ0,                /* Vector base */
            .num_vectors     = 32,                                     /* Number of vectors */
            .cascade_vector  = IMX_MIPI_CSI1_IRQ,                       /* Cascade vector */
            .cpu_intr_base   = 0,                                      /* CPU vector base */
            .cpu_intr_stride = 0,                                      /* CPU vector stride */
            .flags           = 0,                                      /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_irqsteer },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_irqsteer },
            .mask            = &interrupt_mask_imx_irqsteer,           /* Mask callout */
            .unmask          = &interrupt_unmask_imx_irqsteer,         /* Unmask callout */
            .config          = 0,                                      /* Config callout */
            .patch_data      = (paddr_t*)&imx_mipi_csi1_base,
            .local_stride    = 0,
        },
        /* STEER interrupt vectors */
        {   .vector_base     = IMX_HDMI_RX_STEER_IRQ0,                /* Vector base */
            .num_vectors     = 32,                                     /* Number of vectors */
            .cascade_vector  = IMX_HDMI_RX_IRQ,                        /* Cascade vector */
            .cpu_intr_base   = 0,                                      /* CPU vector base */
            .cpu_intr_stride = 0,                                      /* CPU vector stride */
            .flags           = 0,                                      /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_irqsteer },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_irqsteer },
            .mask            = &interrupt_mask_imx_irqsteer,           /* Mask callout */
            .unmask          = &interrupt_unmask_imx_irqsteer,         /* Unmask callout */
            .config          = 0,                                      /* Config callout */
            .patch_data      = (paddr_t*)&imx_hdmi_rx_base,
            .local_stride    = 0,
        },
        /* STEER interrupt vectors */
        {   .vector_base     = IMX_HDMI_TX_STEER_IRQ0,                 /* Vector base */
            .num_vectors     = 32,                                     /* Number of vectors */
            .cascade_vector  = IMX_HDMI_TX_IRQ,                        /* Cascade vector */
            .cpu_intr_base   = 0,                                      /* CPU vector base */
            .cpu_intr_stride = 0,                                      /* CPU vector stride */
            .flags           = 0,                                      /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_irqsteer },
            .eoi             = { .genflags =INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_irqsteer },
            .mask            = &interrupt_mask_imx_irqsteer,           /* Mask callout */
            .unmask          = &interrupt_unmask_imx_irqsteer,         /* Unmask callout */
            .config          = 0,                                      /* Config callout */
            .patch_data      = (paddr_t*)&imx_hdmi_tx_base,
            .local_stride    = 0,
        },
    };
    const static struct startup_intrinfo m40_steer_intr[] = {
        /* M40 INTMUX CHN0 interrupt vectors */
        {   .vector_base     = IMX_M40_INTMUX_BASE_IRQ0,               /* Vector base */
            .num_vectors     = 32,                                     /* Number of vectors */
            .cascade_vector  = IMX_M40_INTMUX_IRQ0,                    /* Cascade vector */
            .cpu_intr_base   = 0,                                      /* CPU vector base */
            .cpu_intr_stride = 0,                                      /* CPU vector stride */
            .flags           = 0,                                      /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_intmux },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_intmux },
            .mask            = &interrupt_mask_imx_intmux,             /* Mask callout */
            .unmask          = &interrupt_unmask_imx_intmux,           /* Unmask callout */
            .config          = 0,                                      /* Config callout */
            .patch_data      = (paddr_t*)&imx_m40_intmux_chn0_base,
            .local_stride    = 0,
        },
        /* M40 INTMUX CHN1 interrupt vectors */
        {   .vector_base     = IMX_M40_INTMUX_BASE_IRQ1,               /* Vector base */
            .num_vectors     = 32,                                     /* Number of vectors */
            .cascade_vector  = IMX_M40_INTMUX_IRQ1,                    /* Cascade vector */
            .cpu_intr_base   = 0,                                      /* CPU vector base */
            .cpu_intr_stride = 0,                                      /* CPU vector stride */
            .flags           = 0,                                      /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_intmux },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_intmux },
            .mask            = &interrupt_mask_imx_intmux,             /* Mask callout */
            .unmask          = &interrupt_unmask_imx_intmux,           /* Unmask callout */
            .config          = 0,                                      /* Config callout */
            .patch_data      = (paddr_t*)&imx_m40_intmux_chn1_base,
            .local_stride    = 0,
        },
        /* M40 INTMUX CHN2 interrupt vectors */
        {   .vector_base     = IMX_M40_INTMUX_BASE_IRQ2,               /* Vector base */
            .num_vectors     = 32,                                     /* Number of vectors */
            .cascade_vector  = IMX_M40_INTMUX_IRQ2,                    /* Cascade vector */
            .cpu_intr_base   = 0,                                      /* CPU vector base */
            .cpu_intr_stride = 0,                                      /* CPU vector stride */
            .flags           = 0,                                      /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn =&interrupt_id_imx_intmux },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_intmux },
            .mask            = &interrupt_mask_imx_intmux,             /* Mask callout */
            .unmask          = &interrupt_unmask_imx_intmux,           /* Unmask callout */
            .config          = 0,                                      /* Config callout */
            .patch_data      = (paddr_t*)&imx_m40_intmux_chn2_base,
            .local_stride    = 0,
        },
        /* M40 INTMUX CHN3 interrupt vectors */
        {   .vector_base     = IMX_M40_INTMUX_BASE_IRQ3,               /* Vector base */
            .num_vectors     = 32,                                     /* Number of vectors */
            .cascade_vector  = IMX_M40_INTMUX_IRQ3,                    /* Cascade vector */
            .cpu_intr_base   = 0,                                      /* CPU vector base */
            .cpu_intr_stride = 0,                                      /* CPU vector stride */
            .flags           = 0,                                      /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_intmux },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_intmux },
            .mask            = &interrupt_mask_imx_intmux,             /* Mask callout */
            .unmask          = &interrupt_unmask_imx_intmux,           /* Unmask callout */
            .config          = 0,                                      /* Config callout */
            .patch_data      = (paddr_t*)&imx_m40_intmux_chn3_base,
            .local_stride    = 0,
        },
        /* M40 INTMUX CHN4 interrupt vectors */
        {   .vector_base     = IMX_M40_INTMUX_BASE_IRQ4,               /* Vector base */
            .num_vectors     = 32,                                     /* Number of vectors */
            .cascade_vector  = IMX_M40_INTMUX_IRQ4,                    /* Cascade vector */
            .cpu_intr_base   = 0,                                      /* CPU vector base */
            .cpu_intr_stride = 0,                                      /* CPU vector stride */
            .flags           = 0,                                      /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_intmux },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_intmux },
            .mask            = &interrupt_mask_imx_intmux,             /* Mask callout */
            .unmask          = &interrupt_unmask_imx_intmux,           /* Unmask callout */
            .config          = 0,                                      /* Config callout */
            .patch_data      = (paddr_t*)&imx_m40_intmux_chn4_base,
            .local_stride    = 0,
        },
        /* M40 INTMUX CHN5 interrupt vectors */
        {   .vector_base     = IMX_M40_INTMUX_BASE_IRQ5,               /* Vector base */
            .num_vectors     = 32,                                     /* Number of vectors */
            .cascade_vector  = IMX_M40_INTMUX_IRQ5,                    /* Cascade vector */
            .cpu_intr_base   = 0,                                      /* CPU vector base */
            .cpu_intr_stride = 0,                                      /* CPU vector stride */
            .flags           = 0,                                      /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_intmux },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_intmux },
            .mask            = &interrupt_mask_imx_intmux,             /* Mask callout */
            .unmask          = &interrupt_unmask_imx_intmux,           /* Unmask callout */
            .config          = 0,                                      /* Config callout */
            .patch_data      = (paddr_t*)&imx_m40_intmux_chn5_base,
            .local_stride    = 0,
        },
        /* M40 INTMUX CHN6 interrupt vectors */
        {   .vector_base     = IMX_M40_INTMUX_BASE_IRQ6,               /* Vector base */
            .num_vectors     = 32,                                     /* Number of vectors */
            .cascade_vector  = IMX_M40_INTMUX_IRQ6,                    /* Cascade vector */
            .cpu_intr_base   = 0,                                      /* CPU vector base */
            .cpu_intr_stride = 0,                                      /* CPU vector stride */
            .flags           = 0,                                      /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_intmux },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_intmux },
            .mask            = &interrupt_mask_imx_intmux,             /* Mask callout */
            .unmask          = &interrupt_unmask_imx_intmux,           /* Unmask callout */
            .config          = 0,                                      /* Config callout */
            .patch_data      = (paddr_t*)&imx_m40_intmux_chn6_base,
            .local_stride    = 0,
        },
        /* M40 INTMUX CHN7 interrupt vectors */
        {   .vector_base     = IMX_M40_INTMUX_BASE_IRQ7,               /* Vector base */
            .num_vectors     = 32,                                     /* Number of vectors */
            .cascade_vector  = IMX_M40_INTMUX_IRQ7,                    /* Cascade vector */
            .cpu_intr_base   = 0,                                      /* CPU vector base */
            .cpu_intr_stride = 0,                                      /* CPU vector stride */
            .flags           = 0,                                      /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_intmux },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_intmux },
            .mask            = &interrupt_mask_imx_intmux,             /* Mask callout */
            .unmask          = &interrupt_unmask_imx_intmux,           /* Unmask callout */
            .config          = 0,                                      /* Config callout */
            .patch_data      = (paddr_t*)&imx_m40_intmux_chn7_base,
            .local_stride    = 0,
        }
    };
    const static struct startup_intrinfo m41_steer_intr[] = {
        /* M41 INTMUX CHN0 interrupt vectors */
        {   .vector_base     = IMX_M41_INTMUX_BASE_IRQ0,               /* Vector base */
            .num_vectors     = 32,                                     /* Number of vectors */
            .cascade_vector  = IMX_M41_INTMUX_IRQ0,                    /* Cascade vector */
            .cpu_intr_base   = 0,                                      /* CPU vector base */
            .cpu_intr_stride = 0,                                      /* CPU vector stride */
            .flags           = 0,                                      /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_intmux },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_intmux },
            .mask            = &interrupt_mask_imx_intmux,             /* Mask callout */
            .unmask          = &interrupt_unmask_imx_intmux,           /* Unmask callout */
            .config          = 0,                                      /* Config callout */
            .patch_data      = (paddr_t*)&imx_m41_intmux_chn0_base,
            .local_stride    = 0,
        },
        /* M41 INTMUX CHN1 interrupt vectors */
        {   .vector_base     = IMX_M41_INTMUX_BASE_IRQ1,               /* Vector base */
            .num_vectors     = 32,                                     /* Number of vectors */
            .cascade_vector  = IMX_M41_INTMUX_IRQ1,                    /* Cascade vector */
            .cpu_intr_base   = 0,                                      /* CPU vector base */
            .cpu_intr_stride = 0,                                      /* CPU vector stride */
            .flags           = 0,                                      /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_intmux },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_intmux },
            .mask            = &interrupt_mask_imx_intmux,             /* Mask callout */
            .unmask          = &interrupt_unmask_imx_intmux,           /* Unmask callout */
            .config          = 0,                                      /* Config callout */
            .patch_data      = (paddr_t*)&imx_m41_intmux_chn1_base,
            .local_stride    = 0,
        },
        /* M41 INTMUX CHN2 interrupt vectors */
        {   .vector_base     = IMX_M41_INTMUX_BASE_IRQ2,               /* Vector base */
            .num_vectors     = 32,                                     /* Number of vectors */
            .cascade_vector  = IMX_M41_INTMUX_IRQ2,                    /* Cascade vector */
            .cpu_intr_base   = 0,                                      /* CPU vector base */
            .cpu_intr_stride = 0,                                      /* CPU vector stride */
            .flags           = 0,                                      /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_intmux },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_intmux },
            .mask            = &interrupt_mask_imx_intmux,             /* Mask callout */
            .unmask          = &interrupt_unmask_imx_intmux,           /* Unmask callout */
            .config          = 0,                                      /* Config callout */
            .patch_data      = (paddr_t*)&imx_m41_intmux_chn2_base,
            .local_stride    = 0,
        },
        /* M41 INTMUX CHN3 interrupt vectors */
        {   .vector_base     = IMX_M41_INTMUX_BASE_IRQ3,               /* Vector base */
            .num_vectors     = 32,                                     /* Number of vectors */
            .cascade_vector  = IMX_M41_INTMUX_IRQ3,                    /* Cascade vector */
            .cpu_intr_base   = 0,                                      /* CPU vector base */
            .cpu_intr_stride = 0,                                      /* CPU vector stride */
            .flags           = 0,                                      /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_intmux },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_intmux },
            .mask            = &interrupt_mask_imx_intmux,             /* Mask callout */
            .unmask          = &interrupt_unmask_imx_intmux,           /* Unmask callout */
            .config          = 0,                                      /* Config callout */
            .patch_data      = (paddr_t*)&imx_m41_intmux_chn3_base,
            .local_stride    = 0,
        },
        /* M41 INTMUX CHN4 interrupt vectors */
        {   .vector_base     = IMX_M41_INTMUX_BASE_IRQ4,               /* Vector base */
            .num_vectors     = 32,                                     /* Number of vectors */
            .cascade_vector  = IMX_M41_INTMUX_IRQ4,                    /* Cascade vector */
            .cpu_intr_base   = 0,                                      /* CPU vector base */
            .cpu_intr_stride = 0,                                      /* CPU vector stride */
            .flags           = 0,                                      /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_intmux },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn  =&interrupt_eoi_imx_intmux },
            .mask            = &interrupt_mask_imx_intmux,             /* Mask callout */
            .unmask          = &interrupt_unmask_imx_intmux,           /* Unmask callout */
            .config          = 0,                                      /* Config callout */
            .patch_data      = (paddr_t*)&imx_m41_intmux_chn4_base,
            .local_stride    = 0,
        },
        /* M41 INTMUX CHN5 interrupt vectors */
        {   .vector_base     = IMX_M41_INTMUX_BASE_IRQ5,               /* Vector base */
            .num_vectors     = 32,                                     /* Number of vectors */
            .cascade_vector  = IMX_M41_INTMUX_IRQ5,                    /* Cascade vector */
            .cpu_intr_base   = 0,                                      /* CPU vector base */
            .cpu_intr_stride = 0,                                      /* CPU vector stride */
            .flags           = 0,                                      /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_intmux },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_intmux },
            .mask            = &interrupt_mask_imx_intmux,             /* Mask callout */
            .unmask          = &interrupt_unmask_imx_intmux,           /* Unmask callout */
            .config          = 0,                                      /* Config callout */
            .patch_data      = (paddr_t*)&imx_m41_intmux_chn5_base,
            .local_stride    = 0,
        },
        /* M41 INTMUX CHN6 interrupt vectors */
        {   .vector_base     = IMX_M41_INTMUX_BASE_IRQ6,               /* Vector base */
            .num_vectors     = 32,                                     /* Number of vectors */
            .cascade_vector  = IMX_M41_INTMUX_IRQ6,                    /* Cascade vector */
            .cpu_intr_base   = 0,                                      /* CPU vector base */
            .cpu_intr_stride = 0,                                      /* CPU vector stride */
            .flags           = 0,                                      /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_intmux },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_intmux },
            .mask            = &interrupt_mask_imx_intmux,             /* Mask callout */
            .unmask          = &interrupt_unmask_imx_intmux,           /* Unmask callout */
            .config          = 0,                                      /* Config callout */
            .patch_data      = (paddr_t*)&imx_m41_intmux_chn6_base,
            .local_stride    = 0,
        },
        /* M41 INTMUX CHN7 interrupt vectors */
        {   .vector_base     = IMX_M41_INTMUX_BASE_IRQ7,               /* Vector base */
            .num_vectors     = 32,                                     /* Number of vectors */
            .cascade_vector  = IMX_M41_INTMUX_IRQ7,                    /* Cascade vector */
            .cpu_intr_base   = 0,                                      /* CPU vector base */
            .cpu_intr_stride = 0,                                      /* CPU vector stride */
            .flags           = 0,                                      /* Flags */
            .id              = { .genflags = 0, .size = 0, .rtn = &interrupt_id_imx_intmux },
            .eoi             = { .genflags = INTR_GENFLAG_LOAD_INTRMASK, .size = 0, .rtn = &interrupt_eoi_imx_intmux },
            .mask            = &interrupt_mask_imx_intmux,             /* Mask callout */
            .unmask          = &interrupt_unmask_imx_intmux,           /* Unmask callout */
            .config          = 0,                                      /* Config callout */
            .patch_data      = (paddr_t*)&imx_m41_intmux_chn7_base,
            .local_stride    = 0,
        },
    };
    /* Initialize GIC  */
    gic_v3_set_paddr(IMX_GIC_GICD_BASE, IMX_GIC_GICR_BASE, NULL_PADDR);
    gic_v3_use_mm_reg_callouts(IMX_GIC_GICC_BASE, false);
    gic_v3_initialize();

    /* The imx8 chip put the GICV/GICH registers at different paddrs for
     * the A53 and A72 clusters :-(. We can't represent that in the asinfo and
     * the hypervisor can't handle it anyway (we'd need multiple versions of the
     * stage 2 page tables). Don't add the "gicv" and "gich" entries to the
     * asinfo section so qvm doesn't try using them
     * gicv_asinfo(IMX_GIC_GICC_BASE+0x20000, IMX_GIC_GICC_BASE+0x10000, NULL_PADDR, 0, 0);
     */

    /* Add the interrupt callouts */
    add_interrupt_array(pci_steer_intr, sizeof(pci_steer_intr));

    if (startup_data->m40_intmux_en == SC_TRUE) {
        add_interrupt_array(m40_steer_intr, sizeof(m40_steer_intr));
    }
    if (startup_data->m41_intmux_en == SC_TRUE) {
        add_interrupt_array(m41_steer_intr, sizeof(m41_steer_intr));
    }
}

