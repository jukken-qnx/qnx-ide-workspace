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

#ifndef IMX_EDMA5_MP_H_
#define IMX_EDMA5_MP_H_

#include "hw/edma.h"

/* eDMA_MP v5 registers, offset from base address */
#define IMX_DMA5_MP_CSR                         0       /* Management Page Control offset */
#define IMX_DMA5_MP_ES                          0x0004  /* Management Page Error Status offset */
#define IMX_DMA5_MP_INT_LOW                     0x0008  /* Management Page Interrupt Request Status offset */
#define IMX_DMA5_MP_INT_HIGH                    0x000C  /* Management Page Interrupt Request Status offset */
#define IMX_DMA5_MP_HRS_LOW                     0x0010  /* Management Page Hardware Request Status offset */
#define IMX_DMA5_MP_HRS_HIGH                    0x0014  /* Management Page Hardware Request Status offset */
#define IMX_DMA5_MP_STOPCH                      0x0020  /* Management Page Stop Channel offset */
#define IMX_DMA5_MP_SSR_LOW                     0x0030  /* Management Page Stop Status offset */
#define IMX_DMA5_MP_SSR_HIGH                    0x0034  /* Management Page Stop Status offset */
#define IMX_DMA5_CH_GRPRI(chnl)                 (0x0100 + ((chnl) * 0x04))    /* Channel Arbitration Group offset */
#define IMX_DMA5_CH_MUX(chnl)                   (0x0200 + ((chnl) * 0x04))    /* Channel Multiplexor offset */
#define IMX_DMA5_CH_PROT(chnl)                  (0x0400 + ((chnl) * 0x04))    /* Channel Protection offset */

/*
 * IMX_DMA5_MP_CSR register bits *
 */
#define IMX_DMA5_MP_CSR_ACTIVE_SHIFT            31
#define IMX_DMA5_MP_CSR_ACTIVE_MASK             (1 << IMX_DMA5_MP_CSR_ACTIVE_SHIFT)
#define IMX_DMA5_MP_CSR_ACTIVE_ID_SHIFT         24
#define IMX_DMA5_MP_CSR_ACTIVE_ID_MASK          (0x3F << IMX_DMA5_MP_CSR_ACTIVE_ID_SHIFT)
#define IMX_DMA5_MP_CSR_VERSION_SHIFT           16
#define IMX_DMA5_MP_CSR_VERSION_MASK            (0xFF << IMX_DMA5_MP_CSR_VERSION_SHIFT)
#define IMX_DMA5_MP_CSR_GMRC_SHIFT              7
#define IMX_DMA5_MP_CSR_GMRC_MASK               (1 << IMX_DMA5_MP_CSR_GMRC_SHIFT)
#define IMX_DMA5_MP_CSR_GCLG_SHIFT              6
#define IMX_DMA5_MP_CSR_GCLC_MASK               (1 << IMX_DMA5_MP_CSR_GCLG_SHIFT)
#define IMX_DMA5_MP_CSR_HALT_SHIFT              5
#define IMX_DMA5_MP_CSR_HALT_MASK               (1 << IMX_DMA5_MP_CSR_HALT_SHIFT)
#define IMX_DMA5_MP_CSR_HAE_SHIFT               4
#define IMX_DMA5_MP_CSR_HAE_MASK                (1 << IMX_DMA5_MP_CSR_HAE_SHIFT)
#define IMX_DMA5_MP_CSR_GCPC_SHIFT              3
#define IMX_DMA5_MP_CSR_GCPC_MASK               (1 << IMX_DMA5_MP_CSR_GCPC_SHIFT)
#define IMX_DMA5_MP_CSR_ERCA_SHIFT              2
#define IMX_DMA5_MP_CSR_ERCA_MASK               (1 << IMX_DMA5_MP_CSR_ERCA_SHIFT)
#define IMX_DMA5_MP_CSR_EDBG_SHIFT              1
#define IMX_DMA5_MP_CSR_EDBG_MASK               (1 << IMX_DMA5_MP_CSR_EDBG_SHIFT)

/*
 * DMA5_MP_ES register bits *
 */
#define IMX_DMA5_MP_ES_VLD_SHIFT                31
#define IMX_DMA5_MP_ES_VLD_MASK                 (1 << IMX_DMA5_MP_ES_VLD_SHIFT)
#define IMX_DMA5_MP_ES_ERRCHN_SHIFT             24
#define IMX_DMA5_MP_ES_ERRCHN_MASK              (0x3F << IMX_DMA5_MP_ES_ERRCHN_SHIFT)
#define IMX_DMA5_MP_ES_UCE_SHIFT                9
#define IMX_DMA5_MP_ES_UCE_MASK                 (1 << IMX_DMA5_MP_ES_UCE_SHIFT)
#define IMX_DMA5_MP_ES_ECX_SHIFT                8
#define IMX_DMA5_MP_ES_ECX_MASK                 (1 << IMX_DMA5_MP_ES_ECX_SHIFT)
#define IMX_DMA5_MP_ES_SAE_SHIFT                7
#define IMX_DMA5_MP_ES_SAE_MASK                 (1 << IMX_DMA5_MP_ES_SAE_SHIFT)
#define IMX_DMA5_MP_ES_SOE_SHIFT                6
#define IMX_DMA5_MP_ES_SOE_MASK                 (1 << IMX_DMA5_MP_ES_SOE_SHIFT)
#define IMX_DMA5_MP_ES_DAE_SHIFT                5
#define IMX_DMA5_MP_ES_DAE_MASK                 (1 << IMX_DMA5_MP_ES_DAE_SHIFT)
#define IMX_DMA5_MP_ES_DOE_SHIFT                4
#define IMX_DMA5_MP_ES_DOE_MASK                 (1 << IMX_DMA5_MP_ES_DOE_SHIFT)
#define IMX_DMA5_MP_ES_NCE_SHIFT                3
#define IMX_DMA5_MP_ES_NCE_MASK                 (1 << IMX_DMA5_MP_ES_NCE_SHIFT)
#define IMX_DMA5_MP_ES_SGE_SHIFT                2
#define IMX_DMA5_MP_ES_SGE_MASK                 (1 << IMX_DMA5_MP_ES_SGE_SHIFT)
#define IMX_DMA5_MP_ES_SBE_SHIFT                1
#define IMX_DMA5_MP_ES_SBE_MASK                 (1 << IMX_DMA5_MP_ES_SBE_SHIFT)
#define IMX_DMA5_MP_ES_DBE_SHIFT                0
#define IMX_DMA5_MP_ES_DBE_MASK                 (1 << IMX_DMA5_MP_ES_DBE_SHIFT)

/*
 * IMX_DMA5_MP_STOPCH register bits *
 */
#define IMX_DMA5_MP_STOPCH_ERR_SHIFT            7
#define IMX_DMA5_MP_STOPCH_ERR_MASK             (1 << IMX_DMA5_MP_STOPCH_ERR_SHIFT)
#define IMX_DMA5_MP_STOPCH_STOPCH_SHIFT         0
#define IMX_DMA5_MP_STOPCH_STOPCH_MASK          (0x3F << IMX_DMA5_MP_STOPCH_STOPCH_SHIFT)

/*
 * IMX_DMA5_CH_GRPRI register bits *
 */
#define IMX_DMA5_CH_GRPRI_GRPRI_SHIFT           0
#define IMX_DMA5_CH_GRPRI_GRPRI_MASK            (0x3F << IMX_DMA5_CH_GRPRI_GRPRI_SHIFT)

/*
 * IMX_DMA5_CH_MUX register bits *
 */
#define IMX_DMA5_CH_MUX_SRC_SHIFT               0
#define IMX_DMA5_CH_MUX_SRC_MASK                (0x7F << IMX_DMA5_CH_MUX_SRC_SHIFT)

/*
 * IMX_DMA5_CH_PROT register bits *
 */
#define IMX_DMA5_CH_PROT_EMI_SHIFT               16
#define IMX_DMA5_CH_PROT_EMI_MASK                (1 << IMX_DMA5_CH_PROT_EMI_SHIFT)
#define IMX_DMA5_CH_PROT_PAL_SHIFT               15
#define IMX_DMA5_CH_PROT_PAL_MASK                (1 << IMX_DMA5_CH_PROT_PAL_SHIFT)
#define IMX_DMA5_CH_PROT_SEC_SHIFT               14
#define IMX_DMA5_CH_PROT_SEC_MASK                (1 << IMX_DMA5_CH_PROT_SEC_SHIFT)
#define IMX_DMA5_CH_PROT_INSTR_SHIFT             13
#define IMX_DMA5_CH_PROT_INSTR_MASK              (1 << IMX_DMA5_CH_PROT_INSTR_SHIFT)
#define IMX_DMA5_CH_PROT_MID_SHIFT               0
#define IMX_DMA5_CH_PROT_MID_MASK                (0x0F << IMX_DMA5_CH_PROT_MID_SHIFT)

/*
 * DMA5_MP_CSR register bits definition *
 */
typedef union IMX_DMA5_MP_CSR_union_t {
    vuint32_t R;
    struct {
        vuint32_t Reserved_0  :  1;  /* Reserved */
        vuint32_t EDBG        :  1;  /* Enable Debug. */
        vuint32_t ERCA        :  1;  /* Enable Round Robin Channel Arbitration. */
        vuint32_t GCPC        :  1;  /* Global Channel Preemption Control. */
        vuint32_t HAE         :  1;  /* Halt After Error. */
        vuint32_t HALT        :  1;  /* Halt DMA Operations. */
        vuint32_t GCLC        :  1;  /* Global Channel Linking Control. */
        vuint32_t GMRC        :  1;  /* Global Master ID Replication Control. */
        vuint32_t Reserved_8  :  8;  /* Reserved. */
        vuint32_t VER         :  8;  /* eDMA version. */
        vuint32_t ACTIVE_ID   :  6;  /* Active Channel ID. */
        vuint32_t Reserved_30 :  1;  /* Reserved. */
        vuint32_t ACTIVE      :  1;  /* Channel Active. */
    } B;
} IMX_DMA5_MP_CSR_t;

/*
 * DMA5_MP_ES register bits definition *
 */
typedef union IMX_DMA5_MP_ES_union_t {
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
        vuint32_t Reserved_10 : 14;  /* Reserved. */
        vuint32_t ERRCHN      :  6;  /* Error Channel Number or Canceled Channel Number. */
        vuint32_t Reserved_30 :  1;  /* Reserved. */
        vuint32_t VLD         :  1;  /* Logical OR of all ERR status bits. */
    } B;
} IMX_DMA5_MP_ES_t;

/*
 * DMA5_MP_INT register bits definition *
 */
typedef union IMX_DMA5_MP_INT_union_t {
    vuint64_t R64;
    vuint32_t INT_L : 32;
    vuint32_t INT_H : 32;
} IMX_DMA5_MP_INT_t;

/*
 * DMA5_MP_HRS register bits definition *
 */
typedef union IMX_DMA5_MP_HRS_union_t {
    vuint64_t R64;
    vuint32_t HRS_L : 32;
    vuint32_t HRS_H : 32;
} IMX_DMA5_MP_HRS_t;

/*
 * DMA5_MP_STOPCH register bits definition *
 */
typedef union IMX_DMA5_MP_STOPCH_union_t {
    vuint32_t R;
    struct {
        vuint32_t STOPCH      :  6;  /* Stop Channel. */
        vuint32_t Reserved_6  :  1;  /* Reserved. */
        vuint32_t ERR         :  1;  /* Stop channel with error exit. */
        vuint32_t Reserved_8  : 24;  /* Reserved. */
    } B;
} IMX_DMA5_MP_STOPCH_t;

/*
 * DMA5_MP_SSR register bits definition *
 */
typedef union IMX_DMA5_MP_SSR_union_t {
    vuint64_t R64;
    vuint32_t SSR_L : 32;
    vuint32_t SSR_H : 32;
} IMX_DMA5_MP_SSR_t;

/*
 * DMA5_CH_GRPRI register bits definition *
 */
typedef union IMX_DMA5_CH_GRPRI_union_t {
    vuint32_t R;
    struct {
        vuint32_t GRPRI       :  6;  /* Arbitration group per channel. */
        vuint32_t Reserved_6  : 26;  /* Reserved. */
    } B;
} IMX_DMA5_CH_GRPRI_t;

/*
 * DMA5_CH_MUX register bits definition *
 */
typedef union IMX_DMA5_CH_MUX_union_t {
    vuint32_t R;
    struct {
        vuint32_t SRC         :  7;  /* Service Request Source. */
        vuint32_t Reserved_7  : 25;  /* Reserved. */
    } B;
} IMX_DMA5_CH_MUX_t;

/*
 * DMA5_CH_PROT register bits definition *
 */
typedef union IMX_DMA5_CH_PROT_union_t {
    vuint32_t R;
    struct {
        vuint32_t MID         :  4;  /* Master ID. */
        vuint32_t Reserved_4  :  8;  /* Reserved. */
        vuint32_t INSTR       :  1;  /* Instruction/Data Access. */
        vuint32_t SEC         :  1;  /* Security Level. */
        vuint32_t PAL         :  1;  /* Privileged Access Level. */
        vuint32_t EMI         :  1;  /* Enable Master ID replication. */
        vuint32_t Reserved_17 : 15;  /* Reserved. */
    } B;
} IMX_DMA5_CH_PROT_t;


/*
 * DMA5 Management Page Control structure
 */
typedef struct IMX_eDMA5_MP_struct_t {
    IMX_DMA5_MP_CSR_t       DMA5_MP_CSR;                /* 0x00000000 Management Page Control */
    IMX_DMA5_MP_ES_t        DMA5_MP_ES;                 /* 0x00000004 Management Page Error Status */
    IMX_DMA5_MP_INT_t       DMA5_MP_INT;                /* 0x00000008 Management Page Interrupt Request Status */
    IMX_DMA5_MP_HRS_t       DMA5_MP_HRS;                /* 0x00000010 Management Page Hardware Request Status */
    vuint8_t                Reserved18[8];              /* 0x00000018 Reserved */
    IMX_DMA5_MP_STOPCH_t    DMA5_MP_STOPCH;             /* 0x00000020 Management Page Stop Channel */
    vuint8_t                Reserved24[12];             /* 0x00000024 Reserved */
    IMX_DMA5_MP_SSR_t       DMA5_MP_SSR;                /* 0x00000030 Management Page Stop Status */
    vuint8_t                Reserved38[200];            /* 0x00000038 Reserved */
    IMX_DMA5_CH_GRPRI_t     DMA5_CH_GRPRI[64];          /* 0x00000100 - 0x000001FC Channel Arbitration Group */
    IMX_DMA5_CH_MUX_t       DMA5_CH_MUX[64];            /* 0x00000200 - 0x000002FC Channel Multiplexor */
    vuint8_t                Reserved300[256];           /* 0x00000300 Reserved */
    IMX_DMA5_CH_PROT_t      DMA5_CH_PROT[64];           /* 0x00000400 - 0x000004FC Channel Protection */
} IMX_eDMA5_MP_t;

#define IMX_DMA5_MP_SIZE (sizeof(IMX_eDMA5_MP_t))

/*
 * DMA5 Management page peripheral register pointers structure *
 */
typedef struct IMX_eDMA5_MP_ptr_struct_t {
    IMX_DMA5_MP_CSR_t       *pDMA5_MP_CSR;                /* 0x00000000 Management Page Control */
    IMX_DMA5_MP_ES_t        *pDMA5_MP_ES;                 /* 0x00000004 Management Page Error Status */
    IMX_DMA5_MP_INT_t       *pDMA5_MP_INT;                /* 0x00000008 Management Page Interrupt Request Status */
    IMX_DMA5_MP_HRS_t       *pDMA5_MP_HRS;                /* 0x00000010 Management Page Hardware Request Status */
    vuint8_t                *p_reserved_18[8];              /* 0x00000018 Reserved */
    IMX_DMA5_MP_STOPCH_t    *pDMA5_MP_STOPCH;             /* 0x00000020 Management Page Stop Channel */
    vuint8_t                *p_reserved_24[12];             /* 0x00000024 Reserved */
    IMX_DMA5_MP_SSR_t       *pDMA5_MP_SSR;                /* 0x00000030 Management Page Stop Status */
    vuint8_t                *p_reserved_38[200];            /* 0x00000038 Reserved */
    IMX_DMA5_CH_GRPRI_t     *pDMA5_CH_GRPRI[64];          /* 0x00000100 - 0x000001FC Channel Arbitration Group */
    IMX_DMA5_CH_MUX_t       *pDMA5_CH_MUX[64];            /* 0x00000200 - 0x000002FC Channel Multiplexor */
    vuint8_t                *p_reserved_300[256];           /* 0x00000300 Reserved */
    IMX_DMA5_CH_PROT_t      *pDMA5_CH_PROT[64];           /* 0x00000400 - 0x000004FC Channel Protection */
} IMX_eDMA5_MP_ptr_t;

#endif /* IMX_EDMA5_MP_H_ */
