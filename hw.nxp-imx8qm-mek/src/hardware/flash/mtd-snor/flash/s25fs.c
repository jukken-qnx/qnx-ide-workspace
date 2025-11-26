/*
 * Copyright (c) 2024, BlackBerry Limited.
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

#include "f3s_snor.h"

#define S25FS_ID_LEN        8

#define S25FS_MANID         0x01    /* JEDEC ID, Cypress */
#define S25FS_FID           0x81    /* Family ID, S25FS-S */

#define S25FS_CMD_RDCR      0x35
#define S25FS_CMD_RDAR      0x65
#define S25FS_CMD_WRAR      0x71
#define S25FS_CMD_WRR       0x01

/* Configuration register (Nonvolatile) */
#define S25FS_CR1NV         0x00000002
#define S25FS_CR2NV         0x00000003
#define S25FS_CR3NV         0x00000004
#define S25FS_CR4NV         0x00000005

/* Configuration register (Volatile) */
#define S25FS_CR1V          0x00800002
#define S25FS_CR2V          0x00800003
#define S25FS_CR3V          0x00800004
#define S25FS_CR4V          0x00800005

/* CR1V bit definitions */
#define S25FS_CR1V_TB4KBS   (1 << 2)  /* 4KB Physical Sectors at memory address : 1 = top; 0 = bottom */
#define S25FS_CR1V_QUAD     (1 << 1)  /* Default mode: 1 = QUAD; 0 =Dual or serial */
/* CR2V bit definitions */
#define S25FS_CR2V_ADDLEN   (1 << 7)  /* Address length: 1 = 4-byte address; 0 = 3-byte address */
#define S25FS_CR2V_QSPI     (1 << 6)  /* QSPI mode enable: 1 = Enabled QSPI(4-4-4) protocol;
                                                           0 = Disabled, serial in use */
#define S25FS_CR2V_RL_MASK  (0xF)     /* Read latency mask */

/* CR3V bit definitions */
#define S25FS_CR3V_BLKCHK   (1 << 5)  /* 1: Blank Check evaluation is enabled before executing an erase operation;
                                         0: disabled */
#define S25FS_CR3V_PGMBUF   (1 << 4)  /* Page Buffer: 1 = 512 Bytes; 0 = 256 Bytes */
#define S25FS_CR3V_4KER     (1 << 3)  /* 4KB Erase: 1 = disable (Uniform Sector Architecture)
                                                    0 = enabled (Hybrid Sector  Architecture) */
#define S25FS_CR3V_SWRST    (1 << 0)  /* F0h Softer Reset: 1 = enable; 0 = disabled */
/* CR4V bit definitions */
#define S25FS_CR4V_WE       (1 << 4)  /* Wrap Enable: 1 = Wrap Disable; 0 = Wrap Enable */
#define S25FS_CR4V_WLEN(x)  ((x) << 0)/* Wrap Length: 00 = 8b-bytes; 01 = 16b-bytes; 10 = 32b-bytes; 11 = 64b-bytes */

/* Status register (Volatile) */
#define S25FS_SR1V          0x00800000
#define S25FS_SR2V          0x00800001

#define PAGE_SIZE_256B      (256)
#define PAGE_SIZE_512B      (512)

static int s25fs_fill_dbase(f3s_dbase_t *dbase, f3s_access_t *access, snor_chip_t *chip,  const uint32_t cs)
{
    const uint8_t     alen = chip->op_rd.adrlen;

    /* The snor_chip structure is filled by sfdp_parse_bfpt() based on SFDP table
     * We can use the SFDP table to fill the dbase.
     */
    int i, pow2 = 0;
    /* Choose the largest sector size as unit_size */
    for (i = 0; i < SNOR_MAX_ERSCFG; i++) {
        pow2 = max(pow2, chip->blkers[i].blksz_pow2);
    }
    const uint32_t unit_size = (1 << pow2);

    const uint32_t chip_size = chip->chipsz;
    const uint32_t unit_num = chip_size / unit_size;

    /* The page size in SFDP table (512B) is incorrect.
     *  Read CR3NV register, CR3NV[4]: 1 = 512B; 0 = 256B.
     *  This value also match ID-CFI[2B]=00h/ID-CFI[2A]=08h
     *  0008h = 256B page
     */
    uint32_t page_size;
    uint8_t cr3[2];
    int32_t err = snor_read_register(chip, S25FS_CMD_RDAR, S25FS_CR3V, alen, cr3, sizeof(cr3));
    if (err != EOK) {
        return (err);
    }
    if ((cr3[1] & S25FS_CR3V_PGMBUF) != 0) {
        page_size = PAGE_SIZE_512B;
    } else {
        page_size = PAGE_SIZE_256B;
    }

    access->socket.array_size = chip_size;
    access->socket.window_size = chip_size;
    access->socket.unit_size = unit_size;

    /* Fill dbase */
    /* See S25FS-S Programming Guide (Page 6):
     * The sector architecture is very flexible. It provides:
     * - "normal" sectors                    : 64KB or 256KB    (Erase: 4SE or SE)
     * - "mid-size" sector                   : 1 x 224KB        (Not support by flash file system)
     * - "parameter" sectors (bottom or top) : 8 x 4KB          (Erase: 4P4E or P4E)
     * We will report flash as uniformed sector device, 256KB sector size.
     */
    dbase->geo_num = 1;
    dbase->geo_vect[0].unit_num = unit_num;
    dbase->geo_vect[0].unit_pow2 = pow2;
    dbase->buffer_size = page_size;
    dbase->flags = F3S_ERASE_FOR_READ | F3S_ERASE_FOR_WRITE;

    /* Correct pagesz and erase comand as 4SE */
    chip->pagesz = page_size;
    for (int i = 0; i < SNOR_MAX_ERSCFG; i++) {
        chip->blkers[i].opcode = SNOR_CMD_SE_4B;
    }

    return (EOK);
}

/*
 *  s25fs_cfg_chip
 *  Set device specific configurations
 */
static int32_t s25fs_cfg_chip(struct _snor_chip_t* const chip, const uint32_t proto)
{
    int32_t err;
    uint8_t cr1[2], cr2[2], cr3[2];
    const uint32_t cflags = 0;
    const uint8_t alen = (uint8_t)((chip->flags & SNOR_CFLG_4B_ADDR) ? 4 : 3);

    /* Read_register only support 8 dummy cycles */
    /* Read two bytes and discard the first byte */
    err = snor_read_register(chip, S25FS_CMD_RDAR, S25FS_CR1V, alen, cr1, sizeof(cr1));
    if (err != EOK) {
        return (err);
    }

    if ((proto & 0x0F) == 4) {
        cr1[0] = (uint8_t)(cr1[1] | S25FS_CR1V_QUAD);
    } else {
        cr1[0] = (uint8_t)(cr1[1] & ~S25FS_CR1V_QUAD);
    }
    if (cr1[0] != cr1[1]) {
        err = snor_write_register(chip, S25FS_CMD_WRAR, S25FS_CR1V, alen, &cr1[0], 1);
        if (err != EOK) {
            snor_slogf(_SLOG_ERROR, 0, 0, "%s: error to write CR1V register", __func__);
            return (err);
        }
    }

    /* QSPI */
    err = snor_read_register(chip, S25FS_CMD_RDAR, S25FS_CR2V, alen, cr2, sizeof(cr2));
    if (err != EOK) {
        return (err);
    }

    const uint8_t dcycle = (uint8_t)( (cr2[1] & S25FS_CR2V_RL_MASK) + 2);
    chip->rdops[SNOR_BPI_4_4_4].dcycle = dcycle;
    chip->rdops[SNOR_BPI_1_4_4].dcycle = dcycle;

    if ((cflags & SNOR_CFLG_QUAD) != 0) {
        cr2[0] = (uint8_t)(cr2[1] | S25FS_CR2V_QSPI);
    } else {
        cr2[0] = (uint8_t)(cr2[1] & ~S25FS_CR2V_QSPI);
    }
    if (cr1[0] != cr1[1]) {
        err = snor_write_register(chip, S25FS_CMD_WRAR, S25FS_CR2V, alen, &cr2[0], 1);
        if (err != EOK) {
            snor_slogf(_SLOG_ERROR, 0, 0, "%s: error to write CR2V register", __func__);
            return (err);
        }
    }

    /* Overwrite chip opcode */
    if ((proto & SNOR_BUSPROTO_BUS_MASK) == SNOR_BUSPROTO_4_4_4) {
        chip->op_rd.opcode = SNOR_CMD_READ_144_4B;
        chip->op_wr.opcode = SNOR_CMD_PP_4B;
        chip->flags       |= SNOR_CFLG_4B_ADDR;
        chip->op_rd.adrlen = 4;
        chip->op_wr.adrlen = 4;

    } else {
        chip->op_rd.opcode = SNOR_CMD_READ_FAST;
        chip->op_wr.opcode = SNOR_CMD_PP_4B;
    }

    /* Enable blank check during erase*/
    err = snor_read_register(chip, S25FS_CMD_RDAR, S25FS_CR3V, alen, cr3, sizeof(cr3));
    if (err != EOK) {
        return (err);
    }

    if ((cr3[1] & S25FS_CR3V_BLKCHK) == 0) {
        cr3[0] = cr3[1] | S25FS_CR3V_BLKCHK;
        err = snor_write_register(chip, S25FS_CMD_WRAR, S25FS_CR3V, alen, &cr3[0], 1);
        if (err != EOK) {
            snor_slogf(_SLOG_ERROR, 0, 0, "%s: error to write CR3V register", __func__);
            return (err);
        }
    }

    return EOK;
}

/**
 *  @brief             Set protocol callout for Cypress S25FS serial NOR flash.
 *  @param chip        Chip handle.
 *  @param proto       Protocol.
 *
 *  @return            EOK --success otherwise fail.
 */
static int s25fs_set_protocol(struct _snor_chip_t* const chip, const uint32_t proto)
{
    const snor_ctrl_t* const ctrl = chip->ctrl;
    int32_t     err;
    if (ctrl->verbosity > 3) {
        snor_slogf(_SLOG_INFO, ctrl->verbosity, 1, "%s: set protocol %x%s%s", __func__,
            proto & SNOR_BUSPROTO_BUS_MASK,
            (proto & SNOR_BUSPROTO_DTR_MODE) ? "-DTR" : "",
            (proto & SNOR_BUSPROTO_DQS) ? "-DQS" : "");
    }

    switch (proto & SNOR_BUSPROTO_BUS_MASK) {
        case SNOR_BUSPROTO_4_4_4:
            chip->flags |= SNOR_CFLG_QUAD;
            break;
        case SNOR_BUSPROTO_1_4_4:
            break;
        case SNOR_BUSPROTO_1_1_1:
            break;
        case SNOR_BUSPROTO_1_2_2:
            break;
        default:
            return (ENOTSUP);
    }

    err = s25fs_cfg_chip(chip, proto);
    if (err != EOK) {
        snor_slogf(_SLOG_ERROR, ctrl->verbosity, 0, "%s: s25fs_cfg_chip failed", __func__);
        return err;
    }
    return (EOK);
}

/**
 *  @brief             Ident callout for Cypress S25FS serial NOR flash.
 *  @param dbase       F3S data base handle.
 *  @param access      F3S access handle.
 *  @param flags       Ident flags.
 *  @param cs          Chip select
 *
 *  @return            EOK --success otherwise fail.
 */
int32_t f3s_s25fs_ident(f3s_dbase_t *dbase, f3s_access_t *const access, const uint32_t flags, uint32_t cs)
{
    snor_ctrl_t *ctrl;
    snor_chip_t *chip;
    uint8_t     ids[S25FS_ID_LEN];
    int ret;

    if (access == NULL) {
        return (ENODEV);
    }

    ctrl = (snor_ctrl_t *)access->socket.memory;
    chip = &ctrl->chip[cs];

    if ((chip->vid != 0) && (chip->did != 0)) {
        ids[0] = chip->vid;
        ids[1] = chip->did;
    } else {
        if (snor_read_id(chip, ids, S25FS_ID_LEN) != EOK) {
            return (EIO);
        }
    }

    if ((ids[0] == S25FS_MANID) && (ids[5] == S25FS_FID)) {
        snor_slogf(_SLOG_ERROR, ctrl->verbosity, 0, "%s: supported ID[%02x:%02x]", __func__, ids[0], ids[1]);

        chip->hcaps = SNOR_HCAPS_RD_1_1_1 | SNOR_HCAPS_RD_1_1_1_FAST | SNOR_HCAPS_PP_1_1_1;
        ret = f3s_sfdp_ident(dbase, access, flags, cs);

        chip->op_pr = 0x8A;
        chip->op_ps = 0x85;
        chip->op_er = 0x7A;
        chip->op_es = 0x75;

        /* Add chip specific erase suspend calllout, generic resume callout should work. */
        chip->asr2  = 0x07;
        chip->sr2_esbit = 1;
    } else {
        snor_slogf(_SLOG_ERROR, ctrl->verbosity, 0, "%s: unsupported ID[%02x:%02x]", __func__, ids[0], ids[1]);
        return (ENOTSUP);
    }

    if (dbase != NULL) {
        dbase->jedec_hi    = ids[0];
        dbase->jedec_lo    = (uint16_t)(ids[1] << 8);
        dbase->jedec_lo   |= (uint16_t)ids[2];
        dbase->name        = "S25FS-S";

        /* On S25FS512S (Infineon-S25FS512S_512_Mb_1-DataSheet-v16_00-EN.pdf)
         * Read the value the Sector Map Parameter Table (SMTP Table 71),
         * the Index Value can not be set as 0x1h (Table 70) based on CR1NV[2] and CR3NV[3] values.
         * sfdp_parse_smpt() get the error: Failed to find the current config map.
         * So sfdp_build_dbase() will be skipped.
         * For S25FS512S, will read ID_CFI register to fill dbase manually
         */
        if (ret != EOK) {
            dbase->struct_size = sizeof(*dbase);
            if (s25fs_fill_dbase(dbase, access, chip, cs) != EOK) {
                snor_slogf(_SLOG_ERROR, ctrl->verbosity, 0, "%s:  fill dbase failed", __func__);
                return (ENOTSUP);
            }
        }
    }
    chip->set_protocol = s25fs_set_protocol;

    return (EOK);
}
