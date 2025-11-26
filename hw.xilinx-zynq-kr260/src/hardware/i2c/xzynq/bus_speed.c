/*
 * Copyright 2018, 2023 BlackBerry Limited.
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

#include "proto.h"

int xzynq_set_bus_speed(void *hdl, unsigned int speed, unsigned int *ospeed) {
    xzynq_dev_t *dev = hdl;
    uint16_t ctrl_reg;

    uint16_t best_div_a = (uint16_t)~0;
    uint16_t best_div_b = (uint16_t)~0;

    /* Used to calculate the optimal div_a and div_b values. */
    uint16_t tmp_div_a, tmp_div_b = 0;
    uint32_t current_error = (uint32_t)~0;
    uint32_t best_error = (uint32_t)~0;

    /* Min and max speeds are used to issue a warning before exiting this function if necessary. */
    uint32_t max_speed = dev->ref_clk / (XZYNQ_XIICPS_DIV_A_COEF * XZYNQ_XIICPS_DIV_A_MIN * XZYNQ_XIICPS_DIV_B_MIN);
    uint32_t min_speed = dev->ref_clk / (XZYNQ_XIICPS_DIV_A_COEF * XZYNQ_XIICPS_DIV_A_MAX * XZYNQ_XIICPS_DIV_B_MAX);

    /* We don't support bus speeds >400 kHz. */
    if (speed > XZYNQ_I2C_MAX_SPEED) {
        i2c_slogf(dev->verbose, _SLOG_ERROR,
            "%s: This driver does not support bus speeds > %d Hz. Please try a lower bus speed.",
            __FUNCTION__, XZYNQ_I2C_MAX_SPEED);
        errno = EINVAL;
        return -1;
    }

    /* Calculate optimal values for divisors A and B. */
    for (tmp_div_a = XZYNQ_XIICPS_DIV_A_MIN; tmp_div_a <= XZYNQ_XIICPS_DIV_A_MAX; tmp_div_a++) {

        /*
         * Given div_a, try to calculate the ideal value for div_b.
         * Add 0.5 to round to the nearest integer.
         */
        tmp_div_b = (uint16_t)(((double)dev->ref_clk / (double) (speed * XZYNQ_XIICPS_DIV_A_COEF * tmp_div_a)) + 0.5);

        /* Make sure tmp_div_b is in range. If not, move on to the next tmp_div_a value. */
        if ((tmp_div_b < XZYNQ_XIICPS_DIV_B_MIN) || (tmp_div_b > XZYNQ_XIICPS_DIV_B_MAX)) {
            continue;
        }

        /* Check how far off our current divisors are from the desired clock speed. */
        current_error = (uint32_t)abs((int)(speed - (dev->ref_clk  / ((unsigned int)XZYNQ_XIICPS_DIV_A_COEF * tmp_div_a * tmp_div_b))));

        if (current_error < best_error) {
            best_div_a = tmp_div_a;
            best_div_b = tmp_div_b;
            best_error = current_error;
        }
    }

    /*
     * If we couldn't calculate an optimal value, set the divisors to their min or max values
     * depending on if the user's requested speed was too high or too low.
     */
    if ((best_div_a == (uint16_t) ~0) || (best_div_b == (uint16_t) ~0)) {
        if (speed > max_speed) {
            best_div_a = XZYNQ_XIICPS_DIV_A_MIN;
            best_div_b = XZYNQ_XIICPS_DIV_B_MIN;
        } else {
            best_div_a = XZYNQ_XIICPS_DIV_A_MAX;
            best_div_b = XZYNQ_XIICPS_DIV_B_MAX;
        }
    }

    /* Set new values for divisor A/B */
    ctrl_reg = in16(dev->regbase + XZYNQ_XIICPS_CR_OFFSET);
    ctrl_reg &= ~(XZYNQ_XIICPS_CR_DIV_A_MASK);
    ctrl_reg &= ~(XZYNQ_XIICPS_CR_DIV_B_MASK);

    ctrl_reg |= ((best_div_a - 1) << XZYNQ_XIICPS_CR_DIV_A_SHIFT) & XZYNQ_XIICPS_CR_DIV_A_MASK;
    ctrl_reg |= ((best_div_b - 1) << XZYNQ_XIICPS_CR_DIV_B_SHIFT) & XZYNQ_XIICPS_CR_DIV_B_MASK;

    XZYNQ_I2C_OUT16(dev->regbase + XZYNQ_XIICPS_CR_OFFSET, ctrl_reg);

    dev->speed = dev->ref_clk / ((unsigned int)XZYNQ_XIICPS_DIV_A_COEF * best_div_a * best_div_b);

    if (ospeed) {
        *ospeed = dev->speed;
    }

    /* Check the actual speed vs. desired speed and display a warning if nesssary. */
    if ((speed < min_speed) || (speed > max_speed)) {
        i2c_slogf(dev->verbose, _SLOG_WARNING,
            "%s: The specified bus speed could not be achieved with the current reference clock frequency."\
            " Actual bus speed may be %s than desired.",
            __FUNCTION__, (speed < min_speed) ? "faster":"slower");
        i2c_slogf(dev->verbose, _SLOG_WARNING,
            "%s: Desired bus speed %d Hz, actual (calculated) %d Hz, reference clk %d Hz",
            __FUNCTION__, speed, dev->speed, dev->ref_clk);
    }

    /* Print the clock speeds if verbosity is enabled. */
    if (dev->verbose) {
        i2c_slogf(dev->verbose, _SLOG_WARNING,
            "%s: Desired bus speed %d Hz, actual (calculated) %d Hz, reference clk %d Hz",
            __FUNCTION__, speed, dev->speed, dev->ref_clk);
    }

    return 0;
}
