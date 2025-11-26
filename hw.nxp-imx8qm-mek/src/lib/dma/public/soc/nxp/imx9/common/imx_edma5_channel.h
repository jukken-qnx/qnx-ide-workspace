/*
 * Copyright (c) 2024, BlackBerry Limited.
 * Copyright 2023-2024 NXP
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
 */

#ifndef IMX_EDMA5_CHANNEL_H_
#define IMX_EDMA5_CHANNEL_H_

#include "hw/edma.h"

/* eDMA5_Channel registers, offset from base address */
#define IMX_DMA5_CHN_CSR               0       /* Channel Control and Status offset */
#define IMX_DMA5_CHN_ES                0x0004  /* Channel Error Status offset */
#define IMX_DMA5_CHN_INT               0x0008  /* Channel Interrupt Status offset */
#define IMX_DMA5_CHN_SBR               0x000C  /* Channel System Bus offset */
#define IMX_DMA5_CHN_PRI               0x0010  /* Channel Priority offset */
#define IMX_DMA5_CHN_MATTR             0x0018  /* Memory Attributes offset */
#define IMX_DMA5_TCDn_SADDR            0x0020  /* TCD Source Address offset */
#define IMX_DMA5_TCDn_SADDR_HIGH       0x0024  /* TCD Source Address offset */
#define IMX_DMA5_TCDn_SOFF             0x0028  /* TCD Source Address Offset offset */
#define IMX_DMA5_TCDn_ATTR             0x002A  /* TCD Transfer Attributes offset */
#define IMX_DMA5_TCDn_NBYTES_MLOFFNO   0x002C  /* TCD Signed Minor Loop Offset (Minor Loop Mapping Enabled and Offset Disabled) offset */
#define IMX_DMA5_TCDn_NBYTES_MLOFFYES  0x002C  /* TCD Signed Minor Loop Offset (Minor Loop Mapping and Offset Enabled) offset */
#define IMX_DMA5_TCDn_SLAST_SDA        0x0030  /* TCD Last Source Address Adjustment / Store DADDR Address offset */
#define IMX_DMA5_TCDn_SLAST_SDA_HIGH   0x0034  /* TCD Last Source Address Adjustment / Store DADDR Address offset */
#define IMX_DMA5_TCDn_DADDR            0x0038  /* TCD Destination Address offset */
#define IMX_DMA5_TCDn_DADDR_HIGH       0x003C  /* TCD Destination Address offset */
#define IMX_DMA5_TCDn_DLAST_SGA        0x0040  /* TCD Last Destination Address Adjustment/Scatter Gather Address offset */
#define IMX_DMA5_TCDn_DLAST_SGA_HIGH   0x0044  /* TCD Last Destination Address Adjustment/Scatter Gather Address offset */
#define IMX_DMA5_TCDn_DOFF             0x0048  /* TCD Destination Address Offset offset */
#define IMX_DMA5_TCDn_CITER_ELINKYES   0x004A  /* TCD Current Minor Loop Link, Major Loop Count (Channel Linking Enabled) offset */
#define IMX_DMA5_TCDn_CITER_ELINKNO    0x004A  /* TCD Current Minor Loop Link, Major Loop Count (Channel Linking Disabled) offset */
#define IMX_DMA5_TCDn_CSR              0x004C  /* TCD Control and Status offset */
#define IMX_DMA5_TCDn_BITER_ELINKYES   0x004E  /* TCD Beginning Minor Loop Link, Major Loop Count (Channel Linking Enabled) offset */
#define IMX_DMA5_TCDn_BITER_ELINKNO    0x004E  /* TCD Beginning Minor Loop Link, Major Loop Count (Channel Linking Disabled)) offset */

/*
 * DMA5_CHN_CSR register bits *
 */
#define IMX_DMA5_CHN_CSR_ACTIVE_SHIFT               31
#define IMX_DMA5_CHN_CSR_ACTIVE_MASK                (1 << IMX_DMA5_CHN_CSR_ACTIVE_SHIFT)
#define IMX_DMA5_CHN_CSR_DONE_SHIFT                 30
#define IMX_DMA5_CHN_CSR_DONE_MASK                  (1 << IMX_DMA5_CHN_CSR_DONE_SHIFT)
#define IMX_DMA5_CHN_CSR_SIGNEXT_SHIFT              16
#define IMX_DMA5_CHN_CSR_SIGNEXT_MASK               (0x3F << IMX_DMA5_CHN_CSR_SIGNEXT_SHIFT)
#define IMX_DMA5_CHN_CSR_SWAP_SHIFT                 12
#define IMX_DMA5_CHN_CSR_SWAP_MASK                  (0x0F << IMX_DMA5_CHN_CSR_SWAP_SHIFT)
#define IMX_DMA5_CHN_CSR_ECX_SHIFT                  7
#define IMX_DMA5_CHN_CSR_ECX_MASK                   (1 << IMX_DMA5_CHN_CSR_ECX_SHIFT)
#define IMX_DMA5_CHN_CSR_CX_SHIFT                   6
#define IMX_DMA5_CHN_CSR_CX_MASK                    (1 << IMX_DMA5_CHN_CSR_CX_SHIFT)
#define IMX_DMA5_CHN_CSR_EEI_SHIFT                  2
#define IMX_DMA5_CHN_CSR_EEI_MASK                   (1 << IMX_DMA5_CHN_CSR_EEI_SHIFT)
#define IMX_DMA5_CHN_CSR_EARQ_SHIFT                 1
#define IMX_DMA5_CHN_CSR_EARQ_MASK                  (1 << IMX_DMA5_CHN_CSR_EARQ_SHIFT)
#define IMX_DMA5_CHN_CSR_ERQ_SHIFT                  0
#define IMX_DMA5_CHN_CSR_ERQ_MASK                   (1 << IMX_DMA5_CHN_CSR_ERQ_SHIFT)

/*
 * DMA5_CHN_ES register bits *
 */
#define IMX_DMA5_CHN_ES_ERR_SHIFT                   31
#define IMX_DMA5_CHN_ES_ERR_MASK                    (1 << IMX_DMA5_CHN_ES_ERR_SHIFT)
#define IMX_DMA5_CHN_ES_UCE_SHIFT                   9
#define IMX_DMA5_CHN_ES_UCE_MASK                    (1 << IMX_DMA5_CHN_ES_UCE_SHIFT)
#define IMX_DMA5_CHN_ES_ECX_SHIFT                   8
#define IMX_DMA5_CHN_ES_ECX_MASK                    (1 << IMX_DMA5_CHN_ES_ECX_SHIFT)
#define IMX_DMA5_CHN_ES_SAE_SHIFT                   7
#define IMX_DMA5_CHN_ES_SAE_MASK                    (1 << IMX_DMA5_CHN_ES_SAE_SHIFT)
#define IMX_DMA5_CHN_ES_SOE_SHIFT                   6
#define IMX_DMA5_CHN_ES_SOE_MASK                    (1 << IMX_DMA5_CHN_ES_SOE_SHIFT)
#define IMX_DMA5_CHN_ES_DAE_SHIFT                   5
#define IMX_DMA5_CHN_ES_DAE_MASK                    (1 << IMX_DMA5_CHN_ES_DAE_SHIFT)
#define IMX_DMA5_CHN_ES_DOE_SHIFT                   4
#define IMX_DMA5_CHN_ES_DOE_MASK                    (1 << IMX_DMA5_CHN_ES_DOE_SHIFT)
#define IMX_DMA5_CHN_ES_NCE_SHIFT                   3
#define IMX_DMA5_CHN_ES_NCE_MASK                    (1 << IMX_DMA5_CHN_ES_NCE_SHIFT)
#define IMX_DMA5_CHN_ES_SGE_SHIFT                   2
#define IMX_DMA5_CHN_ES_SGE_MASK                    (1 << IMX_DMA5_CHN_ES_SGE_SHIFT)
#define IMX_DMA5_CHN_ES_SBE_SHIFT                   1
#define IMX_DMA5_CHN_ES_SBE_MASK                    (1 << IMX_DMA5_CHN_ES_SBE_SHIFT)
#define IMX_DMA5_CHN_ES_DBE_SHIFT                   0
#define IMX_DMA5_CHN_ES_DBE_MASK                    (1 << IMX_DMA5_CHN_ES_DBE_SHIFT)

/*
 * DMA5_CHN_INT register bits *
 */
#define IMX_DMA5_CHN_INT_INT_SHIFT                  0
#define IMX_DMA5_CHN_INT_INT_MASK                   (1 << IMX_DMA5_CHN_INT_INT_SHIFT)

/*
 * DMA5_CHN_SBR register bits *
 */
#define IMX_DMA5_CHN_SBR_ATTR_SHIFT                 17
#define IMX_DMA5_CHN_SBR_ATTR_MASK                  (0x3F << IMX_DMA5_CHN_SBR_ATTR_SHIFT)
#define IMX_DMA5_CHN_SBR_EMI_SHIFT                  16
#define IMX_DMA5_CHN_SBR_EMI_MASK                   (1 << IMX_DMA5_CHN_SBR_EMI_SHIFT)
#define IMX_DMA5_CHN_SBR_PAL_SHIFT                  15
#define IMX_DMA5_CHN_SBR_PAL_MASK                   (1 << IMX_DMA5_CHN_SBR_PAL_SHIFT)
#define IMX_DMA5_CHN_SBR_INSTR_SHIFT                13
#define IMX_DMA5_CHN_SBR_INSTR_MASK                 (1 << IMX_DMA5_CHN_SBR_INSTR_SHIFT)
#define IMX_DMA5_CHN_SBR_MID_SHIFT                  0
#define IMX_DMA5_CHN_SBR_MID_MASK                   (0x0F << IMX_DMA5_CHN_SBR_MID_SHIFT)

/*
 * DMA5_CHN_PRI register bits *
 */
#define IMX_DMA5_CHN_PRI_ECP_SHIFT                  31
#define IMX_DMA5_CHN_PRI_ECP_MASK                   (1 << IMX_DMA5_CHN_PRI_ECP_SHIFT)
#define IMX_DMA5_CHN_PRI_DPA_SHIFT                  30
#define IMX_DMA5_CHN_PRI_DPA_MASK                   (1 << IMX_DMA5_CHN_PRI_DPA_SHIFT)
#define IMX_DMA5_CHN_PRI_APL_SHIFT                  0
#define IMX_DMA5_CHN_PRI_APL_MASK                   (0x07 << IMX_DMA5_CHN_PRI_APL_SHIFT)

/*
 * DMA5_CHN_MATTR register bits *
 */
#define IMX_DMA5_CHN_MATTR_WCACHE_SHIFT             4
#define IMX_DMA5_CHN_MATTR_WCACHE_MASK              (0x0F << IMX_DMA5_CHN_MATTR_WCACHE_SHIFT)
#define IMX_DMA5_CHN_MATTR_RCACHE_SHIFT             0
#define IMX_DMA5_CHN_MATTR_RCACHE_MASK              (0x0F << IMX_DMA5_CHN_MATTR_RCACHE_SHIFT)

/*
 * DMA5_TCDn_ATTR register bits *
 */
#define IMX_DMA5_TCDn_ATTR_SMOD_SHIFT               11
#define IMX_DMA5_TCDn_ATTR_SMOD_MASK                (0x1F << IMX_DMA5_TCDn_ATTR_SMOD_SHIFT)
#define IMX_DMA5_TCDn_ATTR_SSIZE_SHIFT              8
#define IMX_DMA5_TCDn_ATTR_SSIZE_MASK               (0x07 << IMX_DMA5_TCDn_ATTR_SSIZE_SHIFT)
#define IMX_DMA5_TCDn_ATTR_DMOD_SHIFT               3
#define IMX_DMA5_TCDn_ATTR_DMOD_MASK                (0x1F << IMX_DMA5_TCDn_ATTR_DMOD_SHIFT)
#define IMX_DMA5_TCDn_ATTR_DSIZE_SHIFT              0
#define IMX_DMA5_TCDn_ATTR_DSIZE_MASK               (0x07 << IMX_DMA5_TCDn_ATTR_DSIZE_SHIFT)

/*
 * DMA5_TCDn_NBYTES_MLOFFNO register bits *
 */
#define IMX_DMA5_TCDn_NBYTES_MLOFFNO_SMLOE_SHIFT    31
#define IMX_DMA5_TCDn_NBYTES_MLOFFNO_SMLOE_MASK     (1 << IMX_DMA5_TCDn_NBYTES_MLOFFNO_SMLOE_SHIFT)
#define IMX_DMA5_TCDn_NBYTES_MLOFFNO_DMLOE_SHIFT    30
#define IMX_DMA5_TCDn_NBYTES_MLOFFNO_DMLOE_MASK     (1 << IMX_DMA5_TCDn_NBYTES_MLOFFNO_DMLOE_SHIFT)
#define IMX_DMA5_TCDn_NBYTES_MLOFFNO_NBYTES_SHIFT   0
#define IMX_DMA5_TCDn_NBYTES_MLOFFNO_NBYTES_MASK    (0x3FFFFFFF << IMX_DMA5_TCDn_NBYTES_MLOFFNO_NBYTES_SHIFT)

/*
 * DMA5_TCDn_NBYTES_MLOFFYES register bits *
 */
#define IMX_DMA5_TCDn_NBYTES_MLOFFYES_SMLOE_SHIFT   31
#define IMX_DMA5_TCDn_NBYTES_MLOFFYES_SMLOE_MASK    (1 << IMX_DMA5_TCDn_NBYTES_MLOFFYES_SMLOE_SHIFT)
#define IMX_DMA5_TCDn_NBYTES_MLOFFYES_DMLOE_SHIFT   30
#define IMX_DMA5_TCDn_NBYTES_MLOFFYES_DMLOE_MASK    (1 << IMX_DMA5_TCDn_NBYTES_MLOFFYES_DMLOE_SHIFT)
#define IMX_DMA5_TCDn_NBYTES_MLOFFYES_MLOFF_SHIFT   10
#define IMX_DMA5_TCDn_NBYTES_MLOFFYES_MLOFF_MASK    (0xFFFF << IMX_DMA5_TCDn_NBYTES_MLOFFYES_MLOFF_SHIFT)
#define IMX_DMA5_TCDn_NBYTES_MLOFFYES_NBYTES_SHIFT  0
#define IMX_DMA5_TCDn_NBYTES_MLOFFYES_NBYTES_MASK   (0x03FF << IMX_DMA5_TCDn_NBYTES_MLOFFYES_NBYTES_SHIFT)

/*
 * DMA5_TCDn_CITER_ELINKYES register bits *
 */
#define IMX_DMA5_TCDn_CITER_ELINKYES_ELINK_SHIFT    15
#define IMX_DMA5_TCDn_CITER_ELINKYES_ELINK_MASK     (1 << IMX_DMA5_TCDn_CITER_ELINKYES_ELINK_SHIFT)
#define IMX_DMA5_TCDn_CITER_ELINKYES_LINKCH_SHIFT   9
#define IMX_DMA5_TCDn_CITER_ELINKYES_LINKCH_MASK    (0x3F << IMX_DMA5_TCDn_CITER_ELINKYES_LINKCH_SHIFT)
#define IMX_DMA5_TCDn_CITER_ELINKYES_CITER_SHIFT    0
#define IMX_DMA5_TCDn_CITER_ELINKYES_CITER_MASK     (0x01FF << IMX_DMA5_TCDn_CITER_ELINKYES_CITER_SHIFT)

/*
 * DMA5_TCDn_CITER_ELINKNO register bits *
 */
#define IMX_DMA5_TCDn_CITER_ELINKNO_ELINK_SHIFT     15
#define IMX_DMA5_TCDn_CITER_ELINKNO_ELINK_MASK      (1 << IMX_DMA5_TCDn_CITER_ELINKNO_ELINK_SHIFT)
#define IMX_DMA5_TCDn_CITER_ELINKNO_CITER_SHIFT     0
#define IMX_DMA5_TCDn_CITER_ELINKNO_CITER_MASK      (0x7FFF << IMX_DMA5_TCDn_CITER_ELINKNO_CITER_SHIFT)

/*
 * DMA5_TCDn_CSR register bits *
 */
#define IMX_DMA5_TCDn_CSR_TMC_SHIFT                 14
#define IMX_DMA5_TCDn_CSR_TMC_MASK                  (0x03 << IMX_DMA5_TCDn_CSR_TMC_SHIFT)
#define IMX_DMA5_TCDn_CSR_MAJORLINKCH_SHIFT         8
#define IMX_DMA5_TCDn_CSR_MAJORLINKCH_MASK          (0x3F << IMX_DMA5_TCDn_CSR_MAJORLINKCH_SHIFT)
#define IMX_DMA5_TCDn_CSR_ESDA_SHIFT                7
#define IMX_DMA5_TCDn_CSR_ESDA_MASK                 (1 << IMX_DMA5_TCDn_CSR_ESDA_SHIFT)
#define IMX_DMA5_TCDn_CSR_EEOP_SHIFT                6
#define IMX_DMA5_TCDn_CSR_EEOP_MASK                 (1 << IMX_DMA5_TCDn_CSR_EEOP_SHIFT)
#define IMX_DMA5_TCDn_CSR_MAJORELINK_SHIFT          5
#define IMX_DMA5_TCDn_CSR_MAJORELINK_MASK           (1 << IMX_DMA5_TCDn_CSR_MAJORELINK_SHIFT)
#define IMX_DMA5_TCDn_CSR_ESG_SHIFT                 4
#define IMX_DMA5_TCDn_CSR_ESG_MASK                  (1 << IMX_DMA5_TCDn_CSR_ESG_SHIFT)
#define IMX_DMA5_TCDn_CSR_DREQ_SHIFT                3
#define IMX_DMA5_TCDn_CSR_DREQ_MASK                 (1 << IMX_DMA5_TCDn_CSR_DREQ_SHIFT)
#define IMX_DMA5_TCDn_CSR_INTHALF_SHIFT             2
#define IMX_DMA5_TCDn_CSR_INTHALF_MASK              (1 << IMX_DMA5_TCDn_CSR_INTHALF_SHIFT)
#define IMX_DMA5_TCDn_CSR_INTMAJOR_SHIFT            1
#define IMX_DMA5_TCDn_CSR_INTMAJOR_MASK             (1 << IMX_DMA5_TCDn_CSR_INTMAJOR_SHIFT)
#define IMX_DMA5_TCDn_CSR_START_SHIFT               0
#define IMX_DMA5_TCDn_CSR_START_MASK                (1 << IMX_DMA5_TCDn_CSR_START_SHIFT)

/*
 * DMA5_TCDn_BITER_ELINKYES register bits *
 */
#define IMX_DMA5_TCDn_BITER_ELINKYES_ELINK_SHIFT    15
#define IMX_DMA5_TCDn_BITER_ELINKYES_ELINK_MASK     (1 << IMX_DMA5_TCDn_BITER_ELINKYES_ELINK_SHIFT)
#define IMX_DMA5_TCDn_BITER_ELINKYES_LINKCH_SHIFT   9
#define IMX_DMA5_TCDn_BITER_ELINKYES_LINKCH_MASK    (0x3F << IMX_DMA5_TCDn_BITER_ELINKYES_LINKCH_SHIFT)
#define IMX_DMA5_TCDn_BITER_ELINKYES_BITER_SHIFT    0
#define IMX_DMA5_TCDn_BITER_ELINKYES_BITER_MASK     (0x01FF << IMX_DMA5_TCDn_BITER_ELINKYES_BITER_SHIFT)

/*
 * DMA5_TCDn_BITER_ELINKNO register bits *
 */
#define IMX_DMA5_TCDn_BITER_ELINKNO_ELINK_SHIFT     15
#define IMX_DMA5_TCDn_BITER_ELINKNO_ELINK_MASK      (1 << IMX_DMA5_TCDn_BITER_ELINKNO_ELINK_SHIFT)
#define IMX_DMA5_TCDn_BITER_ELINKNO_BITER_SHIFT     0
#define IMX_DMA5_TCDn_BITER_ELINKNO_BITER_MASK      (0x7FFF << IMX_DMA5_TCDn_BITER_ELINKNO_BITER_SHIFT)


/*
 * DMA5_CHN_CSR register bits definition *
 */
typedef union IMX_DMA5_CHN_CSR_union_t {
    vuint32_t R;
    struct {
        vuint32_t ERQ         :  1;  /* Enable DMA Request. */
        vuint32_t EARQ        :  1;  /* Enable Asynchronous DMA Request in stop mode for channel */
        vuint32_t EEI         :  1;  /* Enable Error Interrupt */
        vuint32_t Reserved_3  :  3;  /* Reserved */
        vuint32_t CX          :  1;  /* Stop transferring data. */
        vuint32_t ECX         :  1;  /* Stop transferring data and set an error flag. */
        vuint32_t Reserved_8  :  4;  /* Reserved */
        vuint32_t SWAP        :  4;  /* Swap size. */
        vuint32_t SIGNEXT     :  7;  /* Sign Extension. */
        vuint32_t Reserved_23 :  7;  /* Reserved */
        vuint32_t DONE        :  1;  /* Channel Done. */
        vuint32_t ACTIVE      :  1;  /* Channel Active. */
    } B;
} IMX_DMA5_CHN_CSR_t;

/*
 * DMA5_CHN_ES register bits definition *
 */
typedef union IMX_DMA5_CHN_ES_union_t {
    vuint32_t R;
    struct {
        vuint32_t DBE         :  1;  /* Destination Bus Error. */
        vuint32_t SBE         :  1;  /* Source Bus Error. */
        vuint32_t SGE         :  1;  /* Scatter/Gather Configuration Error. */
        vuint32_t NCE         :  1;  /* NBYTES/CITER Configuration Error. */
        vuint32_t DOE         :  1;  /* Destination Offset Error. */
        vuint32_t DAE         :  1;  /* Destination Address Error. */
        vuint32_t SOE         :  1;  /* Source Offset Error. */
        vuint32_t SAE         :  1;  /* Source Address Error. */
        vuint32_t ECX         :  1;  /* Transfer Canceled. */
        vuint32_t UCE         :  1;  /* Uncorrectable TCD error during channel execution. */
        vuint32_t Reserved_10 : 21;  /* Reserved */
        vuint32_t ERR         :  1;  /* Error In Channel */
    } B;
} IMX_DMA5_CHN_ES_t;

/*
 * DMA5_CHN_INT register bits definition *
 */
typedef union IMX_DMA5_CHN_INT_union_t {
    vuint32_t R;
    struct {
        vuint32_t INT         :  1;  /* Interrupt Request. */
        vuint32_t Reserved_1  : 31;  /* Reserved */
    } B;
} IMX_DMA5_CHN_INT_t;

/*
 * DMA5_CHN_SBR register bits definition *
 */
typedef union IMX_DMA5_CHN_SBR_union_t {
    vuint32_t R;
    struct {
        vuint32_t MID          :  4;  /* Master ID. */
        vuint32_t Reserved_4   :  9;  /* Reserved */
        vuint32_t INSTR        :  1;  /* Instruction/Data Access. */
        vuint32_t Reserved_14  :  1;  /* Reserved */
        vuint32_t PAL          :  1;  /* Privileged Access Level. */
        vuint32_t EMI          :  1;  /* Enable Master ID replication. */
        vuint32_t ATTR         :  6;  /* Attribute Output. */
        vuint32_t Reserved_23  :  9;  /* Reserved */
    } B;
} IMX_DMA5_CHN_SBR_t;

/*
 * DMA5_CHN_PRI register bits definition *
 */
typedef union IMX_DMA5_CHN_PRI_union_t {
    vuint32_t R;
    struct {
        vuint32_t APL         :  3;  /* Channel n Arbitration Priority Level */
        vuint32_t Reserved_3  : 27;  /* Reserved */
        vuint32_t DPA         :  1;  /* Disable Preempt Ability. */
        vuint32_t ECP         :  1;  /* Enable Channel Preemption. */
    } B;
} IMX_DMA5_CHN_PRI_t;

/*
 * DMA5_CHN_MATTR register bits definition *
 */
typedef union IMX_DMA5_CHN_MATTR_union_t {
    vuint16_t R;
    struct {
        vuint16_t RCACHE      :  4;  /* Read Cache Attributes */
        vuint16_t WCACHE      :  4;  /* Write Cache Attributes */
        vuint16_t Reserved_1  :  8;  /* Reserved */
    } B4;
} IMX_DMA5_CHN_MATTR_t;

/*
 * DMA5_TCDn_SADDR register bits definition *
 */
//typedef union IMX_DMA5_TCDn_SADDR_union_t {
//    vuint64_t R64;
//    vuint32_t SADDR_L  : 32;
//    vuint32_t SADDR_H  : 32;
//} IMX_DMA5_TCDn_SADDR_t;

/*
 * DMA5_TCDn_SOFF register bits definition *
 */
typedef union IMX_DMA5_TCDn_SOFF_union_t {
    vuint16_t R;
    struct {
        vuint16_t SOF  : 16;  /* Source address signed offset. */
    } B;
} IMX_DMA5_TCDn_SOFF_t;

/*
 * DMA5_TCDn_ATTR register bits definition *
 */
typedef union IMX_DMA5_TCDn_ATTR_union_t {
    vuint16_t R;
    struct {
        vuint16_t DSIZE  :  3;  /* Destination data transfer size. */
        vuint16_t DMOD   :  5;  /* Destination Address Modulo. */
        vuint16_t SSIZE  :  3;  /* Source data transfer size. */
        vuint16_t SMOD   :  5;  /* Source Address Modulo. */
    } B;
} IMX_DMA5_TCDn_ATTR_t;

/*
 * DMA5_TCDn_NBYTES_MLOFF register bits definition *
 */
typedef union IMX_DMA5_TCDn_NBYTES_MLOFF_union_t {
    union {
        vuint32_t R;
        struct {
            vuint32_t NBYTES  : 30;  /* Minor Byte Transfer Count. */
            vuint32_t DMLOE   :  1;  /* Destination Minor Loop Offset enable. */
            vuint32_t SMLOE   :  1;  /* Source Minor Loop Offset Enable. */
        } NO;
        struct {
            vuint32_t NBYTES  : 10;  /* Minor Byte Transfer Count. */
            vuint32_t MLOFF   : 20;  /* Minor Loop Offset. */
            vuint32_t DMLOE   :  1;  /* Destination Minor Loop Offset enable. */
            vuint32_t SMLOE   :  1;  /* Source Minor Loop Offset Enable. */
        } YES;
    };
} IMX_DMA5_TCDn_NBYTES_MLOFF_t;

/*
 * DMA5_TCDn_SLAST_SDA register bits definition *
 */
//typedef union IMX_DMA5_TCDn_SLAST_SDA_union_t {
//    vuint64_t R64;
//    vuint32_t SLAST_L  : 32;
//    vuint32_t SLAST_H  : 32;
//} IMX_DMA5_TCDn_SLAST_SDA_t;

/*
 * DMA5_TCDn_DADDR register bits definition *
 */
//typedef union IMX_DMA5_TCDn_DADDR_union_t {
//    vuint64_t R64;
//    vuint32_t DADDR_L  : 32;
//    vuint32_t DADDR_H  : 32;
//} IMX_DMA5_TCDn_DADDR_t;

/*
 * DMA5_TCDn_DLAST_SGA register bits definition *
 */
//typedef union IMX_DMA5_TCDn_DLAST_SGA_union_t {
//    vuint64_t R64;
//    vuint32_t DLAST_SGA_L  : 32;
//    vuint32_t DLAST_SGA_H  : 32;
//} IMX_DMA5_TCDn_DLAST_SGA_t;

/*
 * DMA5_TCDn_DOFF register bits definition *
 */
typedef union IMX_DMA5_TCDn_DOFF_union_t {
    vuint16_t R;
    struct {
        vuint16_t DOFF  : 16;  /* Source address signed offset. */
    } B;
} IMX_DMA5_TCDn_DOFF_t;

/*
 * DMA5_TCDn_CITER_ELINK register bits definition *
 */
typedef union IMX_DMA5_TCDn_CITER_ELINK_union_t {
    union {
        vuint16_t R;
        struct {
            vuint16_t CITER        :  9;  /* Current Major Iteration Count. */
            vuint16_t LINKCH       :  6;  /* Link Channel Number. */
            vuint16_t ELINK        :  1;  /* Enable channel-to-channel linking on minor-loop complete. */
        } YES;
        struct {
            vuint16_t CITER        : 15;  /* Current Major Iteration Count. */
            vuint16_t ELINK        :  1;  /* Enable channel-to-channel linking on minor-loop complete. */
        } NO;
    };
} IMX_DMA5_TCDn_CITER_ELINK_t;

/*
 * DMA5_TCDn_CSR register bits definition *
 */
typedef union IMX_DMA5_TCDn_CSR_union_t {
    vuint16_t R;
    struct {
        vuint16_t START        :  1;  /* Channel Start */
        vuint16_t INTMAJOR     :  1;  /* Enable an interrupt when major iteration count completes */
        vuint16_t INTHALF      :  1;  /* Enable an interrupt when major counter is half complete. */
        vuint16_t DREQ         :  1;  /* Disable Request */
        vuint16_t ESG          :  1;  /* Enable Scatter/Gather Processing */
        vuint16_t MAJORELINK   :  1;  /* Enable channel-to-channel linking on major loop complete */
        vuint16_t EEOP         :  1;  /* Enable end-of-packet processing */
        vuint16_t ESDA         :  1;  /* Enable store destination address */
        vuint16_t MAJORLINKCH  :  6;  /* Link Channel Number */
        vuint16_t TMC          :  2;  /* Transfer Mode Control */
    } B;
} IMX_DMA5_TCDn_CSR_t;

/*
 * DMA5_TCDn_BITER_ELINK register bits definition *
 */
typedef union IMX_DMA5_TCDn_BITER_ELINK_union_t {
    union {
        vuint16_t R;
        struct {
            vuint16_t BITER        :  9;  /* Starting Major Iteration Count. */
            vuint16_t LINKCH       :  6;  /* Link Channel Number. */
            vuint16_t ELINK        :  1;  /* Enable channel-to-channel linking on minor-loop complete. */
        } YES;
        struct {
            vuint16_t BITER        : 15;  /* Starting Major Iteration Count. */
            vuint16_t ELINK        :  1;  /* Enable channel-to-channel linking on minor-loop complete. */
        } NO;
    } ;
} IMX_DMA5_TCDn_BITER_ELINK_t;

typedef struct IMX_eDMA5_TCD_struct_t {
    vuint32_t                           DMA5_TCDn_SADDR_L;          /* 0x00000020 TCD Source Address */
    vuint32_t                           DMA5_TCDn_SADDR_H;
    IMX_DMA5_TCDn_SOFF_t                DMA5_TCDn_SOFF;             /* 0x00000028 TCD Source Address Offset */
    IMX_DMA5_TCDn_ATTR_t                DMA5_TCDn_ATTR;             /* 0x0000002A TCD Transfer Attributes */
    IMX_DMA5_TCDn_NBYTES_MLOFF_t        DMA5_TCDn_NBYTES_MLOFF;     /* 0x0000002C TCD Signed Minor Loop Offset */
    vuint32_t                           DMA5_TCDn_SLAST_SDA_L;      /* 0x00000030 TCD Last Source Address Adjustment / Store DADDR Address */
    vuint32_t                           DMA5_TCDn_SLAST_SDA_H;
    vuint32_t                           DMA5_TCDn_DADDR_L;          /* 0x00000038 TCD Destination Address */
    vuint32_t                           DMA5_TCDn_DADDR_H;
    vuint32_t                           DMA5_TCDn_DLAST_SGA_L;      /* 0x00000040 TCD Last Destination Address Adjustment/Scatter Gather Address */
    vuint32_t                           DMA5_TCDn_DLAST_SGA_H;
    IMX_DMA5_TCDn_DOFF_t                DMA5_TCDn_DOFF;             /* 0x00000048 TCD Destination Address Offset */
    IMX_DMA5_TCDn_CITER_ELINK_t         DMA5_TCDn_CITER_ELINK;      /* 0x0000004A TCD Current Minor Loop Link, Major Loop Count */
    IMX_DMA5_TCDn_CSR_t                 DMA5_TCDn_CSR;              /* 0x0000004C TCD Control and Status */
    IMX_DMA5_TCDn_BITER_ELINK_t         DMA5_TCDn_BITER_ELINK;      /* 0x0000004E TCD Beginning Minor Loop Link, Major Loop Count */

} IMX_eDMA5_TCD_t;

typedef struct IMX_eDMA5_TCD64_struct_t {
    IMX_eDMA5_TCD_t                     TCD;
    vuint32_t                           reserved[4];                /* 0x00000050 reserved area to align TCD to 64 bytes */
} IMX_eDMA5_TCD64_t;

#define IMX_DMA5_TCD_SIZE (sizeof(IMX_eDMA5_TCD_t))
#define IMX_DMA5_TCD_SIZE_64 (sizeof(IMX_eDMA5_TCD64_t))
//#define IMX_DMA5_TCD_SIZE_64 (sizeof(IMX_eDMA5_TCD_t) + (64 - (sizeof(IMX_eDMA5_TCD_t) % 64)))

typedef struct IMX_eDMA5_Channel_struct_t {
    IMX_DMA5_CHN_CSR_t                  DMA5_CHN_CSR;               /* 0x00000000 Channel Control and Status */
    IMX_DMA5_CHN_ES_t                   DMA5_CHN_ES;                /* 0x00000004 Channel Error Status */
    IMX_DMA5_CHN_INT_t                  DMA5_CHN_INT;               /* 0x00000008 Channel Interrupt Status */
    IMX_DMA5_CHN_SBR_t                  DMA5_CHN_SBR;               /* 0x0000000C Channel System Bus */
    IMX_DMA5_CHN_PRI_t                  DMA5_CHN_PRI;               /* 0x00000010 Channel Priority */
    vuint8_t                            Reserved_14[4];             /* 0x00000014 Reserved */
    IMX_DMA5_CHN_MATTR_t                DMA5_CHN_MATTR;             /* 0x00000018 Memory Attributes */
    vuint8_t                            Reserved_20[4];             /* 0x0000001C Reserved */
    IMX_eDMA5_TCD_t                     TCD;                        /* 0x00000020 TCD */
} IMX_eDMA5_Channel_t;

#define IMX_DMA5_CHANNEL_SIZE (sizeof(IMX_eDMA5_Channel_t))

/*
 * eDMA5_Channel peripheral register pointers structure *
 */
typedef struct IMX_eDMA5_Channel_Ptr_struct_t {
    IMX_DMA5_CHN_CSR_t              *pDMA5_CHN_CSR;             /* 0x00000000 Channel Control and Status */
    IMX_DMA5_CHN_ES_t               *pDMA5_CHN_ES;              /* 0x00000004 Channel Error Status */
    IMX_DMA5_CHN_INT_t              *pDMA5_CHN_INT;             /* 0x00000008 Channel Interrupt Status */
    IMX_DMA5_CHN_SBR_t              *pDMA5_CHN_SBR;             /* 0x0000000C Channel System Bus */
    IMX_DMA5_CHN_PRI_t              *pDMA5_CHN_PRI;             /* 0x00000010 Channel Priority */
    IMX_DMA5_CHN_MATTR_t            *pDMA5_CHN_MATTR;           /* 0x00000018 Memory Attributes */
    vuint32_t                       *pDMA5_TCDn_SADDR_L;        /* 0x00000020 TCD Source Address */
    vuint32_t                       *pDMA5_TCDn_SADDR_H;
    IMX_DMA5_TCDn_SOFF_t            *pDMA5_TCDn_SOFF;           /* 0x00000028 TCD Source Address Offset */
    IMX_DMA5_TCDn_ATTR_t            *pDMA5_TCDn_ATTR;           /* 0x0000002A TCD Transfer Attributes */
    IMX_DMA5_TCDn_NBYTES_MLOFF_t    *pDMA5_TCDn_NBYTES_MLOFF;   /* 0x0000002C TCD Signed Minor Loop Offset */
    vuint32_t                       *pDMA5_TCDn_SLAST_SDA_L;    /* 0x00000030 TCD Last Source Address Adjustment / Store DADDR Address */
    vuint32_t                       *pDMA5_TCDn_SLAST_SDA_H;
    vuint32_t                       *pDMA5_TCDn_DADDR_L;        /* 0x00000038 TCD Destination Address */
    vuint32_t                       *pDMA5_TCDn_DADDR_H;
    vuint32_t                       *pDMA5_TCDn_DLAST_SGA_L;    /* 0x00000040 TCD Last Destination Address Adjustment/Scatter Gather Address */
    vuint32_t                       *pDMA5_TCDn_DLAST_SGA_H;
    IMX_DMA5_TCDn_DOFF_t            *pDMA5_TCDn_DOFF;           /* 0x00000048 TCD Destination Address Offset */
    IMX_DMA5_TCDn_CITER_ELINK_t     *pDMA5_TCDn_CITER_ELINK;    /* 0x0000004A TCD Current Minor Loop Link, Major Loop Count */
    IMX_DMA5_TCDn_CSR_t             *pDMA5_TCDn_CSR;            /* 0x0000004C TCD Control and Status */
    IMX_DMA5_TCDn_BITER_ELINK_t     *pDMA5_TCDn_BITER_ELINK;    /* 0x0000004E TCD Beginning Minor Loop Link, Major Loop Count */
} IMX_eDMA5_Channel_Ptr_t;

#endif /* IMX_EDMA5_CHANNEL_H_ */
