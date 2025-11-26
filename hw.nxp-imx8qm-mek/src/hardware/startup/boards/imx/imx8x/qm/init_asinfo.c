/*
 * Copyright (c) 2016, BlackBerry Limited.
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2017 NXP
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
 * i.MX8 board physical address space information
 */

#include <startup.h>

/**
 * Initialize the asinfo section of the system page.
 *
 * @param mem Offset of the memory entry in the section.
 */
void init_asinfo(const unsigned mem)
{
    /*
     * Add the GPU controller registers
     */
    as_add(0x53100000, 0x5313ffff, AS_ATTR_DEV+AS_OVERLAY_IO, "gpu-reg-base-3D", mem);
    as_add(0x54100000, 0x5413ffff, AS_ATTR_DEV+AS_OVERLAY_IO, "gpu-reg-base-3D1", mem);
}

