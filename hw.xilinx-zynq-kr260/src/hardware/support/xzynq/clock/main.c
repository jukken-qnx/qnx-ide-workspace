/*
 * Copyright 2018, 2023, 2024 BlackBerry Limited.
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

#include <proto.h>
#include <secpol/ids.h>
#include <secpol/secpol.h>

static clk_dev_t *dev;

int main(int argc, char *argv[])
{
    int id;
    int option;
    int verbose = 0;

    resmgr_connect_funcs_t connect_funcs;
    resmgr_io_funcs_t io_funcs;
    dispatch_t *dpp;
    resmgr_attr_t rattr;
    dispatch_context_t *ctp;
    iofunc_attr_t ioattr;

    /* Initialize the dispatch interface */
    dpp = dispatch_create();
    if (!dpp)
    {
        slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_INFO,
                "Clock error: Failed to create dispatch interface\n");
        goto fail;
    }

    /* Initialize the resource manager attributes */
    memset(&rattr, 0, sizeof(rattr));

    /* Initialize the connect functions */
    iofunc_func_init(_RESMGR_CONNECT_NFUNCS, &connect_funcs,
            _RESMGR_IO_NFUNCS, &io_funcs);
    io_funcs.devctl = clk_io_devctl;
    iofunc_attr_init(&ioattr, S_IFCHR | 0666, NULL, NULL);

    secpol_open(NULL, SECPOL_USE_AS_DEFAULT);
    /* Attach the device name */
    id = secpol_resmgr_attach(NULL, dpp, &rattr, "/dev/clock", _FTYPE_ANY, 0,
            &connect_funcs, &io_funcs, &ioattr, NULL);
    if (id == -1)
    {
        slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_INFO,
                "Clock error: Failed to attach pathname\n");
        goto fail;
    }

    /* Allocate a context structure */
    ctp = dispatch_context_alloc(dpp);

    dev = malloc(sizeof(clk_dev_t));
    if (!dev)
    {
        goto fail;
    }

    clk_dev_init(dev);

    while ( (option = getopt(argc, argv, "v")) != -1)
    {
        switch (option)
        {
            case 'v':
                verbose++;
                break;
            default:
                fprintf(stderr,"Unsupported option '-%c'\n",option);
                goto fail;
                break;
        }
    }

    if (verbose >= 1)
    {
        sloginfo("IOPLL actual frequency %luHz", clk_dev_get_pll_freq(dev,IOPLL_T));
        sloginfo("RPLL actual frequency %luHz", clk_dev_get_pll_freq(dev,RPLL_T));
        sloginfo("VPLL actual frequency %luHz", clk_dev_get_pll_freq(dev,VPLL_T));
        sloginfo("APLL actual frequency %luHz", clk_dev_get_pll_freq(dev,APLL_T));
        sloginfo("DPLL actual frequency %luHz", clk_dev_get_pll_freq(dev,RPLL_T));
        sloginfo("IOPLL_TO_FPD actual frequency %luHz", clk_dev_get_pll_freq(dev,IOPLL_TO_FPD_T));
        sloginfo("RPLL_TO_FPD actual frequency %luHz", clk_dev_get_pll_freq(dev,RPLL_TO_FPD_T));
    }

    /* Run in the background */
    if (procmgr_daemon(EXIT_SUCCESS, PROCMGR_DAEMON_NOCLOSE
            | PROCMGR_DAEMON_NODEVNULL ) == -1)
    {
        slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_INFO, "%s:  procmgr_daemon",
                argv[0]);
        goto fail;
    }

    secpol_transition_type(NULL, NULL, 0);

    while (1)
    {
        if (dispatch_block(ctp) == NULL)
        {
            slogf(_SLOG_SETCODE(_SLOGC_CHAR, 0), _SLOG_INFO,
                    "Clock error: Block error\n");
            goto fail;
        }
        dispatch_handler(ctp);
    }

fail:
    free(dev);

    return EXIT_SUCCESS;
}

int clk_io_devctl(resmgr_context_t *ctp, io_devctl_t *msg, RESMGR_OCB_T *ocb)
{
    int status;
    unsigned nbytes;
    clk_freq_t *clk;
    ctrl_id_t control_id;
    int clock_action;
    unsigned long freq;
    clk_info_t* info;
    pll_freq_t* pll_freq;
    int err = EOK;
    clk_enable_disable_t* clk_enable_disable;

    status = iofunc_devctl_default(ctp, msg, ocb);
    if (status != _RESMGR_DEFAULT)
    {
        return status;
    }

    nbytes = 0;
    switch(msg->i.dcmd)
    {
        case DCMD_CLOCK_ENABLE:
        case DCMD_CLOCK_DISABLE:
            clock_action = ( ((msg->i.dcmd) == DCMD_CLOCK_ENABLE) ? CLK_ENABLE : CLK_DISABLE );
            clk_enable_disable = _IO_INPUT_PAYLOAD(msg);
            control_id = clk_enable_disable->id;
            if (xzynq_clk_control(dev, control_id, clock_action) != 0)
            {
                err = EINVAL;
            }
            break;

        case DCMD_CLOCK_SET_FREQ:
            clk = _IO_INPUT_PAYLOAD(msg);
            control_id = clk->id;
            freq = clk->freq;
            if (xzynq_clk_set_freq(dev, control_id, freq) != 0)
            {
                err = EINVAL;
            }
            break;

        case DCMD_CLOCK_GET_FREQ:
            clk = _IO_INPUT_PAYLOAD(msg);
            clk->freq = (uint32_t)xzynq_clk_get_freq(dev, clk->id);
            if (clk->freq == 0)
            {
                err = EIO;
            }
            else
            {
                nbytes = sizeof(*clk);
            }
            break;

        case DCMD_CLOCK_INFO:
            info = _IO_INPUT_PAYLOAD(msg);
            if (xzynq_get_info(dev, info->id, info) != 0)
            {
                err = EIO;
            }
            else
            {
                nbytes = sizeof(*info);
            }
            break;

        case DCMD_CLOCK_GET_PLL_FREQ:
            pll_freq = _IO_INPUT_PAYLOAD(msg);
            pll_freq->freq = (uint32_t)clk_dev_get_pll_freq(dev, pll_freq->id);
            if (pll_freq->freq == 0)
            {
                err = EIO;
            }
            else
            {
                nbytes = sizeof(*pll_freq);
            }
            break;

        default:
            slogerr("%s() : unsupported DCMD(0x%x)",__FUNCTION__,
                msg->i.dcmd);
            err = ENOSYS;
            break;
    }

    if (err != EOK)
    {
        /* If an error occurred, return the error code and nothing else. */
        return (err);
    }
    else
    {
        /*
         * If no error, clear the msg structure and then populate it with the
         * return code (EOK) and size of the message coming back (this value was
         * set in the switch case above).
         */
        memset(&msg->o, 0, sizeof(msg->o));
        msg->o.ret_val = EOK;
        msg->o.nbytes = nbytes;
        return (_RESMGR_PTR(ctp, &msg->o, sizeof(msg->o) + nbytes));
    }
}
