/*
 * Copyright 2010, 2018, 2023, BlackBerry Limited.
 * Copyright 2013, Adeneo Embedded.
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
 */

#ifndef MPSOC_GPIO_H
#define MPSOC_GPIO_H

#include <hw/gpio.h>
#include <soc/xilinx/mpsoc.h>

#define MPSOC_NUM_GPIO_BANKS 6

/** @name Register offsets for the GPIO. Each register is 32 bits.
 *  @{
 */
#define MPSOC_GPIOPS_DATA_LSW_OFFSET  0x000  /* Mask and Data Register LSW, WO */
#define MPSOC_GPIOPS_DATA_MSW_OFFSET  0x004  /* Mask and Data Register MSW, WO */
#define MPSOC_GPIOPS_DATA_OFFSET      0x040  /* Output Data Register, RW */
#define MPSOC_GPIOPS_DATA_RO_OFFSET   0x060  /* Input Data Register, RO */
#define MPSOC_GPIOPS_DIRM_OFFSET      0x204  /* Direction Mode Register, RW */
#define MPSOC_GPIOPS_OUTEN_OFFSET     0x208  /* Output Enable Register, RW */
#define MPSOC_GPIOPS_INTMASK_OFFSET   0x20C  /* Interrupt Mask Register, RO */
#define MPSOC_GPIOPS_INTEN_OFFSET     0x210  /* Interrupt Enable Register, WO */
#define MPSOC_GPIOPS_INTDIS_OFFSET    0x214  /* Interrupt Disable Register, WO*/
#define MPSOC_GPIOPS_INTSTS_OFFSET    0x218  /* Interrupt Status Register, RO */
#define MPSOC_GPIOPS_INTTYPE_OFFSET   0x21C  /* Interrupt Type Register, RW */
#define MPSOC_GPIOPS_INTPOL_OFFSET    0x220  /* Interrupt Polarity Register, RW */
#define MPSOC_GPIOPS_INTANY_OFFSET    0x224  /* Interrupt On Any Register, RW */
/* @} */

/** @name Register offsets for each Bank.
 *  @{
 */
#define MPSOC_GPIOPS_DATA_MASK_OFFSET   0x8   /* Data/Mask Registers offset */
#define MPSOC_GPIOPS_DATA_BANK_OFFSET   0x4   /* Data Registers offset */
#define MPSOC_GPIOPS_REG_MASK_OFFSET   0x40   /* Registers offset */
/* @} */

#define MPSOC_GPIOPS_DATA_REG_SIZE       16   /* Number of pins per data register */
#define MPSOC_GPIOPS_DATA_REG_DATA_SHIFT 16   /* Upper 16 bits in data register is mask */
#define MPSOC_GPIOPS_DATA_REG_DATA_MASK  0xFFFF0000 /* Upper 16 bits in data register is mask */

#define MPSOC_MIO_OFFSET	            0x0   /* Offset MIO_PIN_0 */
#define MPSOC_MIO_REG_ADDR(base, pin) ((base) + (MPSOC_MIO_OFFSET) + ((pin) * 4))

#define MPSOC_MIO_TRI0_OFFSET         0x204   /* Offset for MIO_MST_TRI0 register */
#define MPSOC_MIO_TRI_REG_SIZE           32   /* MIO_MST_TRI0 pin 0:31, */
                                              /* MIO_MST_TRI1 pin 32:63 */
                                              /* MIO_MST_TRI2 pin 64:77 */
#define MPSOC_MIO_TRI_ADDR(base, pin) ((base) + (MPSOC_MIO_TRI0_OFFSET) + (((pin) / (MPSOC_MIO_TRI_REG_SIZE)) * 4))

#define MPSOC_MIO_BANK0_CTRL0_OFFSET     0x138   /* Offset for MIO Bank0 control register */
#define MPSOC_MIO_BANKx_BANK_OFFSET      0x01C   /* Offset between Bank control registers */
#define MPSOC_MIO_BANKx_DRIVE0_OFFSET    0x000   /* Offset for drive 0 control */
#define MPSOC_MIO_BANKx_DRIVE1_OFFSET    0x004   /* Offset for drive 1 control */
#define MPSOC_MIO_BANKx_IN_TYPE_OFFSET   0x008   /* Offset for input type control */
#define MPSOC_MIO_BANKx_PULL_SEL_OFFSET  0x00C   /* Offset for pull up/down select control */
#define MPSOC_MIO_BANKx_PULL_ENA_OFFSET  0x010   /* Offset for pull up/down enable control */
#define MPSOC_MIO_BANKx_OUT_SLEW_OFFSET  0x014   /* Offset for slew rate control */
#define MPSOC_MIO_BANKx_STATUS_OFFSET    0x018   /* Offset for voltage detection */
#define MPSOC_MIO_BANK_CTRL_ADDR(base, ctrl_reg_off, bank) ((base) + (MPSOC_MIO_BANK0_CTRL0_OFFSET) + ((bank) * (MPSOC_MIO_BANKx_BANK_OFFSET)) + (ctrl_reg_off))

#define MPSOC_MIO_L0_SEL_SHIFT           1
#define MPSOC_MIO_L1_SEL_SHIFT           2
#define MPSOC_MIO_L2_SEL_SHIFT           3
#define MPSOC_MIO_L3_SEL_SHIFT           5

#define MPSOC_MIO_L0_SEL_MASK            0x00000002
#define MPSOC_MIO_L1_SEL_MASK            0x00000004
#define MPSOC_MIO_L2_SEL_MASK            0x00000018
#define MPSOC_MIO_L3_SEL_MASK            0x000000E0

#endif
