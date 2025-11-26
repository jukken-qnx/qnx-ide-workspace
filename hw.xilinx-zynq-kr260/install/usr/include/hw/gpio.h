/*
 * Copyright 2007, 2008, 2018, 2023, BlackBerry Limited.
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

#ifndef _HW_GPIO_DRIVER_H_INCLUDED
#define _HW_GPIO_DRIVER_H_INCLUDED
#ifndef __PLATFORM_H_INCLUDED
#include <sys/platform.h>
#endif
#ifndef __NEUTRINO_H_INCLUDED
#include <sys/neutrino.h>
#endif

/* Bank division for the GPIO pins. */
#define MPSOC_GPIO_BANK0_END  25 /*   0 -  25, Bank 0 */
#define MPSOC_GPIO_BANK1_END  51 /*  26 -  51, Bank 1 */
#define MPSOC_GPIO_BANK2_END  77 /*  52 -  77, Bank 2 */
/* Banks 3-5 are EMIO pins and not tested, yet */
#define MPSOC_GPIO_BANK3_END 109 /*  78 - 109, Bank 3 */
#define MPSOC_GPIO_BANK4_END 141 /* 110 - 141, Bank 4 */
#define MPSOC_GPIO_BANK5_END 173 /* 142 - 173, Bank 5 */


/* IRQ Types */
#define MPSOC_GPIOPS_IRQ_TYPE_EDGE_RISING 0  /**< Interrupt on Rising edge */
#define MPSOC_GPIOPS_IRQ_TYPE_EDGE_FALLING 1  /**< Interrupt Falling edge */
#define MPSOC_GPIOPS_IRQ_TYPE_EDGE_BOTH 2  /**< Interrupt on both edges */
#define MPSOC_GPIOPS_IRQ_TYPE_LEVEL_HIGH 3  /**< Interrupt on high level */
#define MPSOC_GPIOPS_IRQ_TYPE_LEVEL_LOW 4  /**< Interrupt on low level */

/* MIO pins (0-77) input types */
#define MPSOC_GPIOPS_INPUT_TYPE_CMOS     0
#define MPSOC_GPIOPS_INPUT_TYPE_HYST     1

/* MIO pins (0-77) output slew rate speed */
#define MPSOC_GPIOPS_OUTPUT_SLEW_FAST    0
#define MPSOC_GPIOPS_OUTPUT_SLEW_SLOW    1

/* MIO pins (0-77) pull up/down resistor configuration */
/* The resistor can be enabled or disabled and either of pull-up or -down */
#define MPSOC_GPIOPS_PULL_DISABLE     0
#define MPSOC_GPIOPS_PULL_ENABLE      1
#define MPSOC_GPIOPS_PULL_DOWN        0
#define MPSOC_GPIOPS_PULL_UP          1

#define XZYNQ_GPIOPS_DIR_IN 0  /* Set GPIO as Input */
#define XZYNQ_GPIOPS_DIR_OUT 1  /* Set GPIO as Output */

int mpsoc_gpio_init(void);
void mpsoc_gpio_fini(void);

int mpsoc_gpio_set_direction(unsigned pin, int dir);
int mpsoc_gpio_get_direction(unsigned pin);
int mpsoc_gpio_set_output_enable(unsigned pin, int value);
int mpsoc_gpio_get_output_enable(unsigned pin);
int mpsoc_gpio_get_input(unsigned pin);
int mpsoc_gpio_set_output(unsigned pin, int data);
int mpsoc_gpio_get_irq_type(unsigned pin);
int mpsoc_gpio_set_irq_type(unsigned pin, int irq_type);
int mpsoc_gpio_irq_clear(unsigned pin);
int mpsoc_gpio_get_irq_status(unsigned pin);
int mpsoc_gpio_get_irq_enable(unsigned pin);
int mpsoc_gpio_irq_enable(unsigned pin);
int mpsoc_gpio_irq_disable(unsigned pin);

int mpsoc_get_mux_tri_state(unsigned pin);
int mpsoc_get_mux_select(unsigned pin);
int mpsoc_get_mux_output_speed(unsigned pin);
int mpsoc_get_mux_input_type(unsigned pin);
int mpsoc_get_mux_pull_updown(unsigned pin);
int mpsoc_get_mux_pull_enable(unsigned pin);
int mpsoc_set_mux_tri_enable(unsigned pin, int value);
int mpsoc_set_mux_select(unsigned pin, int level0, int level1, int level2, int level3);
int mpsoc_set_mux_output_speed(unsigned pin, int value);
int mpsoc_set_mux_input_type(unsigned pin, int value);
int mpsoc_set_mux_pull_updown(unsigned pin, int up_down);
int mpsoc_set_mux_pull_enable(unsigned pin, int enable);

#endif /* _HW_GPIO_H_INCLUDED */
