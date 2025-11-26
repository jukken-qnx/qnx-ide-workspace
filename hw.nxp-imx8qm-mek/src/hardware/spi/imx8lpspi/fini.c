/*
 * Copyright (c) 2022-2023 BlackBerry Limited.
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

#include "mx8lpspi.h"

/**
 *  @brief             SPI driver cleanup function.
 *  @param  hdl        SPI driver handle.
 *
 *  @return            Void.
 */
void mx8lpspi_fini(void *const hdl)
{
    mx8_spi_t *const spi = hdl;

    if (spi->flags & MX8SPI_FLAGS_DMA) {
        mx8lpspi_fini_dma(spi);
    }

    /* Detach the interrupt */
    if (spi->iid != -1) {
        InterruptDetach(spi->iid);
    }

    /* Disable and unmap SPI */
    mx8lpspi_reset(spi);

    munmap_device_io(spi->vbase, IMX_LPSPI_SIZE);

    free(hdl);
}
