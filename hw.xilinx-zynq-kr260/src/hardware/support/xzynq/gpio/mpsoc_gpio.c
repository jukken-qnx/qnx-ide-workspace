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

#include <stdint.h>
#include <sys/mman.h>
#include <hw/inout.h>
#include <stdio.h>
#include "mpsoc_gpio.h"

//#define MPSOC_DEBUG

static uintptr_t gpio_virt_base;
static uintptr_t mio_virt_base;

int mpsoc_gpio_init(void) {

	gpio_virt_base = mmap_device_io(MPSOC_GPIO_SIZE, MPSOC_GPIO_BASE);
	if (gpio_virt_base == (uintptr_t) MAP_FAILED) {
		perror("mmap_device_io");
		return -1;
	}

	mio_virt_base = mmap_device_io(MPSOC_IOU_SLCR_SIZE, MPSOC_IOU_SLCR_BASE);
	if (mio_virt_base == (uintptr_t) MAP_FAILED) {
		perror("mmap_device_io");
		return -1;
	}

	return 0;
}

void mpsoc_gpio_fini(void) {
	munmap_device_io(MPSOC_IOU_SLCR_BASE, MPSOC_IOU_SLCR_SIZE);
	munmap_device_io(MPSOC_GPIO_BASE, MPSOC_GPIO_SIZE);
}

/*
 * Pins  0-77  are MIO pins
 * Pins 78-173 are EMIO pins and support has not yet been verified
 */
static unsigned mpsoc_gpio_pin_table[] = {
		 25, /*   0 - 25, Bank 0 */
		 51, /*  26 - 51, Bank 1 */
		 77, /*  52 - 77, Bank 2 */
		109, /*  78 - 109 Bank 3 */
		141, /* 110 - 141 Bank 4 */
		173  /* 142 - 173 Bank 5 */
};

static void mpsoc_get_bank_pin(unsigned pin, unsigned *bank_number,
		unsigned *pin_in_bank) {

	for (*bank_number = 0; *bank_number < MPSOC_NUM_GPIO_BANKS; (*bank_number)++) {
		if (pin <= mpsoc_gpio_pin_table[*bank_number]) {
			break;
		}
	}

	if (*bank_number == 0) {
		*pin_in_bank = pin;
	} else {
		*pin_in_bank = pin % (mpsoc_gpio_pin_table[*bank_number - 1] + 1);
	}

}

int mpsoc_gpio_set_direction(unsigned pin, int dir) {
	unsigned bank_number = 0;
	unsigned pin_in_bank_number = 0;
	uint32_t dir_mode_reg;
	uintptr_t address;

	mpsoc_get_bank_pin(pin, &bank_number, &pin_in_bank_number);

	address = gpio_virt_base + ((uintptr_t)bank_number * MPSOC_GPIOPS_REG_MASK_OFFSET) + MPSOC_GPIOPS_DIRM_OFFSET;

	dir_mode_reg = in32(address);

	if (dir) { /* Output Direction */
		dir_mode_reg |= (1 << pin_in_bank_number);
	} else { /* Input Direction */
		dir_mode_reg &= ~(1 << pin_in_bank_number);
	}

#ifdef MPSOC_DEBUG
	printf("%s: pin: %u bank_number: %u pin_in_bank: %u  address: 0x%tx dir_mode_reg: 0x%08x direction: %s \n",
			__FUNCTION__, pin, bank_number, pin_in_bank_number, address, dir_mode_reg, dir?"OUT":"IN" );
#endif

	out32(address, dir_mode_reg);

	return 0;
}

int mpsoc_gpio_get_direction(unsigned pin) {
	unsigned bank_number = 0;
	unsigned pin_in_bank_number = 0;
	uint32_t dir_mode_reg;
	uint32_t dir = 0;
	uintptr_t address;

	mpsoc_get_bank_pin(pin, &bank_number, &pin_in_bank_number);

	address = gpio_virt_base + ((uintptr_t)bank_number * MPSOC_GPIOPS_REG_MASK_OFFSET) + MPSOC_GPIOPS_DIRM_OFFSET;

	dir_mode_reg = in32(address);

	dir = dir_mode_reg >> pin_in_bank_number;

#ifdef MPSOC_DEBUG
	printf("%s: pin: %u bank_number: %u pin_in_bank: %u  address: 0x%tx dir_mode_reg: 0x%08x direction: %s \n",
			__FUNCTION__, pin, bank_number, pin_in_bank_number, address, dir_mode_reg, (dir & 1)?"OUT":"IN" );
#endif

	return (dir & 1);
}

int mpsoc_gpio_set_output_enable(unsigned pin, int value) {
	unsigned bank_number = 0;
	unsigned pin_in_bank_number = 0;
	uint32_t op_enable_reg;
	uintptr_t address;

	mpsoc_get_bank_pin(pin, &bank_number, &pin_in_bank_number);

	address = gpio_virt_base + ((uintptr_t)bank_number * MPSOC_GPIOPS_REG_MASK_OFFSET) + MPSOC_GPIOPS_OUTEN_OFFSET;

	op_enable_reg = in32(address);

	if (value) { /*  Enable Output Enable */
		op_enable_reg |= (1 << pin_in_bank_number);
	} else { /* Disable Output Enable */
		op_enable_reg &= ~(1 << pin_in_bank_number);
	}

#ifdef MPSOC_DEBUG
	printf("%s: pin: %u bank_number: %u pin_in_bank: %u  address: 0x%tx output_enable_reg: 0x%08x  %s\n",
			__FUNCTION__, pin, bank_number, pin_in_bank_number, address, op_enable_reg, value?"ENABLE":"DISABLE");
#endif

	out32(address, op_enable_reg);

	return 0;
}

int mpsoc_gpio_get_output_enable(unsigned pin) {
	unsigned bank_number = 0;
	unsigned pin_in_bank_number = 0;
	uint32_t op_enable_reg;
	uint32_t op_enable = 0;
	uintptr_t address;

	mpsoc_get_bank_pin(pin, &bank_number, &pin_in_bank_number);

	address = gpio_virt_base + ((uintptr_t)bank_number * MPSOC_GPIOPS_REG_MASK_OFFSET) + MPSOC_GPIOPS_OUTEN_OFFSET;

	op_enable_reg = in32(address);
	op_enable = op_enable_reg >> pin_in_bank_number;

#ifdef MPSOC_DEBUG
	printf("%s: pin: %u bank_number: %u pin_in_bank: %u  address: 0x%tx output_enable_reg: 0x%08x  %s\n",
			__FUNCTION__, pin, bank_number, pin_in_bank_number, address, op_enable_reg, (op_enable & 1)?"ENABLE":"DISABLE");
#endif

	return (op_enable & 1);
}

int mpsoc_gpio_get_input(unsigned pin) {
	unsigned bank_number = 0;
	unsigned pin_in_bank_number = 0;
	uint32_t input_reg;
	uint32_t input;
	uintptr_t address;

	mpsoc_get_bank_pin(pin, &bank_number, &pin_in_bank_number);

	address = gpio_virt_base + ((uintptr_t)bank_number * MPSOC_GPIOPS_DATA_BANK_OFFSET) + MPSOC_GPIOPS_DATA_RO_OFFSET;

	input_reg = in32(address);
	input = input_reg >> pin_in_bank_number;

#ifdef MPSOC_DEBUG
	printf("%s: pin: %u bank_number: %u pin_in_bank: %u  address: 0x%tx input_reg: 0x%08x  %s\n",
			__FUNCTION__, pin, bank_number, pin_in_bank_number, address, input_reg, (input & 1)?"ON":"OFF");
#endif

	return (input & 1);
}

int mpsoc_gpio_set_output(unsigned pin, int data) {
	unsigned bank_number = 0;
	unsigned pin_in_bank_number = 0;
	uint32_t reg_offset, value;
	uintptr_t address;

	mpsoc_get_bank_pin(pin, &bank_number, &pin_in_bank_number);

	if (pin_in_bank_number > (MPSOC_GPIOPS_DATA_REG_SIZE - 1)) {
		/*
		 * There are only 16 data bits in bit maskable register.
		 */
		pin_in_bank_number -= MPSOC_GPIOPS_DATA_REG_SIZE;
		reg_offset = MPSOC_GPIOPS_DATA_MSW_OFFSET;
	} else {
		reg_offset = MPSOC_GPIOPS_DATA_LSW_OFFSET;
	}

	/*
	 * Get the 32 bit value to be written to the Mask/Data register where
	 * the upper 16 bits is the mask and lower 16 bits is the data.
	 */
	data &= 0x01;
	value = ~(1 << (pin_in_bank_number + MPSOC_GPIOPS_DATA_REG_DATA_SHIFT)) & ((data << pin_in_bank_number) | MPSOC_GPIOPS_DATA_REG_DATA_MASK);

	address = gpio_virt_base + ((uintptr_t)bank_number * MPSOC_GPIOPS_DATA_MASK_OFFSET) + reg_offset;

#ifdef MPSOC_DEBUG
	printf("%s: pin: %u bank_number: %u pin_in_bank: %u  address: 0x%tx value: 0x%08x  %s\n",
			__FUNCTION__, pin, bank_number, pin_in_bank_number, address, value, data?"ON":"OFF");
#endif

	out32(address, value);

	return 0;
}

int mpsoc_gpio_get_irq_type(unsigned pin) {
	int     irq_type;
	unsigned bank_number = 0;
	unsigned pin_in_bank_number = 0;
	uint32_t intr_type_reg;
	uint32_t intr_pol_reg;
	uint32_t intr_on_any_reg;
	uintptr_t address;

	mpsoc_get_bank_pin(pin, &bank_number, &pin_in_bank_number);

	address = gpio_virt_base + ((uintptr_t)bank_number* MPSOC_GPIOPS_REG_MASK_OFFSET);

	intr_type_reg = in32(address + MPSOC_GPIOPS_INTTYPE_OFFSET);
	intr_type_reg &= (1 << pin_in_bank_number);

	intr_pol_reg = in32(address + MPSOC_GPIOPS_INTPOL_OFFSET);
	intr_pol_reg &= (1 << pin_in_bank_number);

	intr_on_any_reg = in32(address + MPSOC_GPIOPS_INTANY_OFFSET);
	intr_on_any_reg &= (1 << pin_in_bank_number);

	if (intr_type_reg) {
		if (intr_on_any_reg) {
			irq_type = MPSOC_GPIOPS_IRQ_TYPE_EDGE_BOTH;
		} else if (intr_pol_reg) {
			irq_type = MPSOC_GPIOPS_IRQ_TYPE_EDGE_RISING;
		} else {
			irq_type = MPSOC_GPIOPS_IRQ_TYPE_EDGE_FALLING;
		}
	} else {
		if (intr_pol_reg) {
			irq_type = MPSOC_GPIOPS_IRQ_TYPE_LEVEL_HIGH;
		} else {
			irq_type = MPSOC_GPIOPS_IRQ_TYPE_LEVEL_LOW;
		}
	}

#ifdef MPSOC_DEBUG
	{
		char* type_str = "UNDEFINED";

		switch (irq_type) {
		case MPSOC_GPIOPS_IRQ_TYPE_EDGE_BOTH:
			type_str = "EDGE BOTH";
			break;
		case MPSOC_GPIOPS_IRQ_TYPE_EDGE_RISING:
			type_str = "EDGE RISING";
			break;
		case MPSOC_GPIOPS_IRQ_TYPE_EDGE_FALLING:
			type_str = "EDGE FALLING";
			break;
		case MPSOC_GPIOPS_IRQ_TYPE_LEVEL_HIGH:
			type_str = "LEVEL HIGH";
			break;
		case MPSOC_GPIOPS_IRQ_TYPE_LEVEL_LOW:
			type_str = "LEVEL LOW";
			break;
		default:
			type_str = "UNKNOWN";
			break;
		}
		printf("%s: pin: %u bank_number: %u pin_in_bank: %u  int_type_reg: 0x%tx val: 0x%08x int_pol_reg: 0x%tx val: 0x%08x int_on_any_reg: 0x%tx val: 0x%08x  type: %s\n",
				__FUNCTION__, pin, bank_number, pin_in_bank_number, address + MPSOC_GPIOPS_INTTYPE_OFFSET, intr_type_reg, address + MPSOC_GPIOPS_INTPOL_OFFSET,
				intr_pol_reg, address + MPSOC_GPIOPS_INTANY_OFFSET, intr_on_any_reg, type_str);
	}
#endif

	return irq_type;
}

int mpsoc_gpio_set_irq_type(unsigned pin, int irq_type) {
	unsigned bank_number = 0;
	unsigned pin_in_bank_number = 0;
	uint32_t intr_type_reg;
	uint32_t intr_pol_reg;
	uint32_t intr_on_any_reg;
#ifdef MPSOC_DEBUG
	uint32_t intr_type_reg_raw;
	uint32_t intr_pol_reg_raw;
	uint32_t intr_on_any_reg_raw;
#endif
	uintptr_t address;

	mpsoc_get_bank_pin(pin, &bank_number, &pin_in_bank_number);

	address = gpio_virt_base + (((uintptr_t)bank_number) * MPSOC_GPIOPS_REG_MASK_OFFSET);

	intr_type_reg = in32(address + MPSOC_GPIOPS_INTTYPE_OFFSET);
	intr_pol_reg = in32(address	+ MPSOC_GPIOPS_INTPOL_OFFSET);
	intr_on_any_reg = in32(address + MPSOC_GPIOPS_INTANY_OFFSET);

#ifdef MPSOC_DEBUG
	intr_type_reg_raw = intr_type_reg;
	intr_pol_reg_raw = intr_pol_reg;
	intr_on_any_reg_raw = intr_on_any_reg;
#endif

	switch (irq_type) {
	case MPSOC_GPIOPS_IRQ_TYPE_EDGE_RISING:
		intr_type_reg |= (1 << pin_in_bank_number);
		intr_pol_reg |= (1 << pin_in_bank_number);
		intr_on_any_reg &= ~(1 << pin_in_bank_number);
		break;
	case MPSOC_GPIOPS_IRQ_TYPE_EDGE_FALLING:
		intr_type_reg |= (1 << pin_in_bank_number);
		intr_pol_reg &= ~(1 << pin_in_bank_number);
		intr_on_any_reg &= ~(1 << pin_in_bank_number);
		break;
	case MPSOC_GPIOPS_IRQ_TYPE_EDGE_BOTH:
		intr_type_reg |= (1 << pin_in_bank_number);
		intr_on_any_reg |= (1 << pin_in_bank_number);
		break;
	case MPSOC_GPIOPS_IRQ_TYPE_LEVEL_HIGH:
		intr_type_reg &= ~(1 << pin_in_bank_number);
		intr_pol_reg |= (1 << pin_in_bank_number);
		break;
	case MPSOC_GPIOPS_IRQ_TYPE_LEVEL_LOW:
		intr_type_reg &= ~(1 << pin_in_bank_number);
		intr_pol_reg &= ~(1 << pin_in_bank_number);
		break;
	default:
#ifdef MPSOC_DEBUG
		fprintf(strerr, "%%s: pin: %u irq_type %d not supported\n",
			__FUNCTION__, pin, irq_type);
#endif
		return -1;
	}

#ifdef MPSOC_DEBUG
	printf("%s: pin: %u bank_number: %u pin_in_bank: %u  int_type_reg: 0x%tx val: 0x%08x  raw: 0x%08x int_pol_reg: 0x%tx val: 0x%08x  raw: 0x%08x int_on_any_reg: 0x%tx val: 0x%08x raw: 0x%08x\n",
				__FUNCTION__, pin, bank_number, pin_in_bank_number, address + MPSOC_GPIOPS_INTTYPE_OFFSET, intr_type_reg, intr_type_reg_raw, address + MPSOC_GPIOPS_INTPOL_OFFSET,
				intr_pol_reg, intr_pol_reg_raw, address + MPSOC_GPIOPS_INTANY_OFFSET, intr_on_any_reg, intr_on_any_reg_raw);
#endif

	out32(address + MPSOC_GPIOPS_INTTYPE_OFFSET, intr_type_reg);
	out32(address + MPSOC_GPIOPS_INTPOL_OFFSET, intr_pol_reg);
	out32(address + MPSOC_GPIOPS_INTANY_OFFSET, intr_on_any_reg);

	return 0;
}

int mpsoc_gpio_irq_clear(unsigned pin) {
	unsigned bank_number = 0;
	unsigned pin_in_bank_number = 0;
	uintptr_t address;

	mpsoc_get_bank_pin(pin, &bank_number, &pin_in_bank_number);

	address = gpio_virt_base + ((uintptr_t)bank_number * MPSOC_GPIOPS_REG_MASK_OFFSET) + MPSOC_GPIOPS_INTSTS_OFFSET;
	/*
	 * Clear the specified pending interrupts.
	 */
	out32(address, (uint32_t)(1 << pin_in_bank_number));

#ifdef MPSOC_DEBUG
	printf("%s: pin: %u bank_number: %u pin_in_bank: %u  address: 0x%tx \n",
				__FUNCTION__, pin, bank_number, pin_in_bank_number, address);
#endif

	return 0;
}

int mpsoc_gpio_get_irq_status(unsigned pin) {
	int status;
	unsigned bank_number = 0;
	unsigned pin_in_bank_number = 0;
	uint32_t intr_reg;
	uintptr_t address;

	mpsoc_get_bank_pin(pin, &bank_number, &pin_in_bank_number);

	address = gpio_virt_base + ((uintptr_t)bank_number * MPSOC_GPIOPS_REG_MASK_OFFSET) + MPSOC_GPIOPS_INTSTS_OFFSET;
	intr_reg = in32(address);
	status = (int)(intr_reg & (1 << pin_in_bank_number));

#ifdef MPSOC_DEBUG
	printf("%s: pin: %u bank_number: %u pin_in_bank: %u  address: 0x%tx intr_reg: 0x%08x  %s\n",
				__FUNCTION__, pin, bank_number, pin_in_bank_number, address, intr_reg, status?"SET":"UNSET");
#endif

	return (status?1:0);
}

int mpsoc_gpio_get_irq_enable(unsigned pin) {
	int irq_enable;
	unsigned bank_number = 0;
	unsigned pin_in_bank_number = 0;
	uint32_t intr_reg;
	uintptr_t address;

	mpsoc_get_bank_pin(pin, &bank_number, &pin_in_bank_number);

	address = gpio_virt_base + ((uintptr_t)bank_number * MPSOC_GPIOPS_REG_MASK_OFFSET) + MPSOC_GPIOPS_INTMASK_OFFSET;
	intr_reg = in32(address);
	irq_enable = ((intr_reg & (1 << pin_in_bank_number)) == 0);

#ifdef MPSOC_DEBUG
	printf("%s: pin: %u bank_number: %u pin_in_bank: %u  address: 0x%tx intr_reg: 0x%08x  %s\n",
				__FUNCTION__, pin, bank_number, pin_in_bank_number, address, intr_reg, irq_enable?"SET":"UNSET");
#endif

	return (irq_enable?1:0);
}

int mpsoc_gpio_irq_enable(unsigned pin) {
	unsigned bank_number = 0;
	unsigned pin_in_bank_number = 0;
	uint32_t intr_reg;
	uintptr_t address;

	mpsoc_get_bank_pin(pin, &bank_number, &pin_in_bank_number);

	address = gpio_virt_base + ((uintptr_t)bank_number * MPSOC_GPIOPS_REG_MASK_OFFSET) + MPSOC_GPIOPS_INTEN_OFFSET;
	intr_reg = (uint32_t)(1 << pin_in_bank_number);
	out32(address, intr_reg);

#ifdef MPSOC_DEBUG
	printf("%s: pin: %u bank_number: %u pin_in_bank: %u  address: 0x%tx intr_reg: 0x%08x\n",
				__FUNCTION__, pin, bank_number, pin_in_bank_number, address, intr_reg);
#endif

	return 0;
}

int mpsoc_gpio_irq_disable(unsigned pin) {
	unsigned bank_number = 0;
	unsigned pin_in_bank_number = 0;
	uint32_t intr_reg;
	uintptr_t address;

	mpsoc_get_bank_pin(pin, &bank_number, &pin_in_bank_number);

	address = gpio_virt_base + ((uintptr_t)bank_number * MPSOC_GPIOPS_REG_MASK_OFFSET) + MPSOC_GPIOPS_INTDIS_OFFSET;
	intr_reg = (uint32_t)(1 << pin_in_bank_number);
	out32(address, intr_reg);

#ifdef MPSOC_DEBUG
	printf("%s: pin: %u bank_number: %u pin_in_bank: %u  address: 0x%tx intr_reg: 0x%08x\n",
				__FUNCTION__, pin, bank_number, pin_in_bank_number, address, intr_reg);
#endif

	return 0;
}


int mpsoc_get_mux_tri_state(unsigned pin) {
	uint32_t mio_reg;
	uintptr_t address;
	int value;

	address = MPSOC_MIO_TRI_ADDR(mio_virt_base, (uintptr_t)pin);
	/* Get the value of the pin MIO */
	mio_reg = in32(address);

	value = (mio_reg & (1 << (pin % MPSOC_MIO_TRI_REG_SIZE)))?1:0;

#ifdef MPSOC_DEBUG
	printf("%s: pin: %d value: %s address: 0x%tx mio_reg: 0x%08x\n", __FUNCTION__, pin, value?"ENABLED":"DISABLED", address, mio_reg);
#endif

	return value;
}

int mpsoc_get_mux_output_speed(unsigned pin) {
	unsigned bank_number = 0;
	unsigned pin_in_bank_number = 0;
	uint32_t mio_reg;
	uintptr_t address;
	int value;

	mpsoc_get_bank_pin(pin, &bank_number, &pin_in_bank_number);

	address = MPSOC_MIO_BANK_CTRL_ADDR(mio_virt_base, MPSOC_MIO_BANKx_OUT_SLEW_OFFSET, (uintptr_t)bank_number);

	/* Get the value of the bank ctrl register */
	mio_reg = in32(address);

	value = (mio_reg & (1 << pin_in_bank_number))?1:0;

#ifdef MPSOC_DEBUG
	printf("%s: pin: %d value: %s address: 0x%tx mio_reg: 0x%08x\n", __FUNCTION__, pin, (value==MPSOC_GPIOPS_OUT_SLEW_SLOW)?"SLOW":"FAST", address, mio_reg);
#endif

	return value;
}

int mpsoc_get_mux_input_type(unsigned pin) {
	unsigned bank_number = 0;
	unsigned pin_in_bank_number = 0;
	uint32_t mio_reg;
	uintptr_t address;
	int value;

	mpsoc_get_bank_pin(pin, &bank_number, &pin_in_bank_number);

	address = MPSOC_MIO_BANK_CTRL_ADDR(mio_virt_base, MPSOC_MIO_BANKx_IN_TYPE_OFFSET, (uintptr_t)bank_number);

	/* Get the value of the bank ctrl register */
	mio_reg = in32(address);

	value = (mio_reg & (1 << pin_in_bank_number))?1:0;

#ifdef MPSOC_DEBUG
	printf("%s: pin: %d value: %s address: 0x%tx mio_reg: 0x%08x\n", __FUNCTION__, pin, (value==MPSOC_GPIOPS_IN_TYPE_HYST)?"HYSTERESIS":"CMOS", address, mio_reg);
#endif

	return value;
}

int mpsoc_get_mux_pull_enable(unsigned pin) {
	unsigned bank_number = 0;
	unsigned pin_in_bank_number = 0;
	uint32_t mio_reg;
	uintptr_t address;
	int value;

	mpsoc_get_bank_pin(pin, &bank_number, &pin_in_bank_number);

	address = MPSOC_MIO_BANK_CTRL_ADDR(mio_virt_base, MPSOC_MIO_BANKx_PULL_ENA_OFFSET, (uintptr_t)bank_number);

	/* Get the value of the bank ctrl register */
	mio_reg = in32(address);

	value = (mio_reg & (1 << pin_in_bank_number))?1:0;

#ifdef MPSOC_DEBUG
	printf("%s: pin: %d value: %d address: 0x%tx mio_reg: 0x%08x\n", __FUNCTION__, pin, value, address, mio_reg);
#endif

	return value;
}

int mpsoc_get_mux_pull_updown(unsigned pin) {
	unsigned bank_number = 0;
	unsigned pin_in_bank_number = 0;
	uint32_t mio_reg;
	uintptr_t address;
	int value;

	mpsoc_get_bank_pin(pin, &bank_number, &pin_in_bank_number);

	address = MPSOC_MIO_BANK_CTRL_ADDR(mio_virt_base, MPSOC_MIO_BANKx_PULL_SEL_OFFSET, (uintptr_t)bank_number);

	/* Get the value of the bank ctrl register */
	mio_reg = in32(address);

	value = (mio_reg & (1 << pin_in_bank_number))?1:0;

#ifdef MPSOC_DEBUG
	printf("%s: pin: %d value: %d address: 0x%tx mio_reg: 0x%08x\n", __FUNCTION__, pin, value, address, mio_reg);
#endif

	return value;
}

int mpsoc_get_mux_select(unsigned pin) {
	uint32_t mio_reg;
#ifdef MPSOC_DEBUG
	uint32_t mio_reg_raw;
#endif
	uintptr_t address;

	if ((pin < 0) || (pin > MPSOC_GPIO_BANK2_END)) {
		return -1;
	}

	address = MPSOC_MIO_REG_ADDR(mio_virt_base, (uintptr_t)pin);
	/* Get the value of the pin MIO */
	mio_reg = in32(address);

#ifdef MPSOC_DEBUG
	printf("%s: pin: %d address: 0x%tx mio_reg: 0x%08x\n", __FUNCTION__, pin, address, mio_reg);
#endif

	return mio_reg;
}

int mpsoc_set_mux_tri_enable(unsigned pin, int value) {
	uint32_t mio_reg;
	uintptr_t address;

	if ((pin < 0) || (pin > MPSOC_GPIO_BANK2_END)) {
		return -1;
	}

	address = MPSOC_MIO_TRI_ADDR(mio_virt_base, (uintptr_t)pin);
	/* Get the value of the pin MIO */
	mio_reg = in32(address);
	value &= 0x1;

	mio_reg &= ~(1 << (pin % MPSOC_MIO_TRI_REG_SIZE));

	if (value) {
		mio_reg |= (value << (pin % MPSOC_MIO_TRI_REG_SIZE));
	}

	out32(address, mio_reg);

#ifdef MPSOC_DEBUG
	printf("%s: pin: %d value: %d address: 0x%tx mio_reg: 0x%08x\n", __FUNCTION__, pin, value, address, mio_reg);
#endif

	return 0;
}

int mpsoc_set_mux_select(unsigned pin, int level0, int level1, int level2, int level3) {
	uint32_t mio_reg;
#ifdef MPSOC_DEBUG
	uint32_t mio_reg_raw;
#endif
	uintptr_t address;

	if ((pin < 0) || (pin > MPSOC_GPIO_BANK2_END)) {
		return -1;
	}

	address = MPSOC_MIO_REG_ADDR(mio_virt_base, (uintptr_t)pin);
	/* Get the value of the pin MIO */
	mio_reg = in32(address);
#ifdef MPSOC_DEBUG
	mio_reg_raw = mio_reg;
#endif

	/* make sure mux level settings are within range */
	level0 &= 0x1;
	level1 &= 0x1;
	level2 &= 0x3;
	level3 &= 0x7;

	/* Clear existing MUX settings */
	mio_reg &= ~((0x1 << MPSOC_MIO_L0_SEL_SHIFT) |
				 (0x1 << MPSOC_MIO_L1_SEL_SHIFT) |
				 (0x3 << MPSOC_MIO_L2_SEL_SHIFT) |
				 (0x7 << MPSOC_MIO_L3_SEL_SHIFT));

	/* Set new MUX settings */
	mio_reg |= (level0 << MPSOC_MIO_L0_SEL_SHIFT) |
			   (level1 << MPSOC_MIO_L1_SEL_SHIFT) |
			   (level2 << MPSOC_MIO_L2_SEL_SHIFT) |
			   (level3 << MPSOC_MIO_L3_SEL_SHIFT);

	out32(address, mio_reg);

#ifdef MPSOC_DEBUG
	printf("%s: pin: %d level0: %d level1: %d level2: %d level3: %d - address: 0x%tx mio_reg_raw: 0x%08x mio_reg: 0x%08x\n",
			__FUNCTION__, pin, level0, level1, level2, level3, value, address, mio_reg_raw, mio_reg);
#endif

	return 0;
}

int mpsoc_set_mux_output_speed(unsigned pin, int value) {
	unsigned bank_number = 0;
	unsigned pin_in_bank_number = 0;
	uint32_t mio_reg;
	uintptr_t address;

	if ((pin < 0) || (pin > MPSOC_GPIO_BANK2_END)) {
		return -1;
	}

	mpsoc_get_bank_pin(pin, &bank_number, &pin_in_bank_number);

	address = MPSOC_MIO_BANK_CTRL_ADDR(mio_virt_base, MPSOC_MIO_BANKx_OUT_SLEW_OFFSET, (uintptr_t)bank_number);

	/* Get the value of the bank ctrl register */
	mio_reg = in32(address);
	value &= 0x1;
	mio_reg &= ~(1 << pin_in_bank_number);

	if (value) {
		mio_reg |= (value << pin_in_bank_number);
	}

	out32(address, mio_reg);

#ifdef MPSOC_DEBUG
	printf("%s: pin: %d bank_number: %d pin_in_bank: %d value %s address: 0x%tx mio_reg: 0x%08x\n", __FUNCTION__,
			pin, bank_number, pin_in_bank_number, (value==MPSOC_GPIOPS_OUTPUT_SLEW_SLOW)?"SLOW":"FAST", address, mio_reg);
#endif

	return 0;
}

int mpsoc_set_mux_input_type(unsigned pin, int value) {
	unsigned bank_number = 0;
	unsigned pin_in_bank_number = 0;
	uint32_t mio_reg;
	uintptr_t address;

	if ((pin < 0) || (pin > MPSOC_GPIO_BANK2_END)) {
		return -1;
	}

	mpsoc_get_bank_pin(pin, &bank_number, &pin_in_bank_number);

	address = MPSOC_MIO_BANK_CTRL_ADDR(mio_virt_base, MPSOC_MIO_BANKx_IN_TYPE_OFFSET, (uintptr_t)bank_number);

	/* Get the value of the bank ctrl register */
	mio_reg = in32(address);
	value &= 0x1;
	mio_reg &= ~(1 << pin_in_bank_number);

	if (value) {
		mio_reg |= (value << pin_in_bank_number);
	}

	out32(address, mio_reg);

#ifdef MPSOC_DEBUG
	printf("%s: pin: %d bank_number: %d pin_in_bank: %d value: %s address: 0x%tx mio_reg: 0x%08x\n", __FUNCTION__,
			pin, bank_number, pin_in_bank_number, (value==MPSOC_GPIOPS_INPUT_TYPE_HYST)?"HYSTERESIS":"CMOS", address, mio_reg);
#endif

	return 0;
}

int mpsoc_set_mux_pull_updown(unsigned pin, int up_down) {
	unsigned bank_number = 0;
	unsigned pin_in_bank_number = 0;
	uint32_t mio_reg;
#ifdef MPSOC_DEBUG
	uint32_t mio_reg_raw;
#endif
	uintptr_t address;

	if ((pin < 0) || (pin > MPSOC_GPIO_BANK2_END)) {
		return -1;
	}

	mpsoc_get_bank_pin(pin, &bank_number, &pin_in_bank_number);

	address = MPSOC_MIO_BANK_CTRL_ADDR(mio_virt_base, MPSOC_MIO_BANKx_PULL_SEL_OFFSET, (uintptr_t)bank_number);

	/* Get the values of the pull up/down ctrl register */
	mio_reg = in32(address);
#ifdef MPSOC_DEBUG
	mio_reg_raw = mio_reg;
#endif

	mio_reg &= ~(0x1 << pin_in_bank_number);
	mio_reg |= (up_down << pin_in_bank_number);
	out32(address, mio_reg);

#ifdef MPSOC_DEBUG
	printf("%s: pin: %d bank_number: %d pin_in_bank: %d new value: %s old value: %s address: 0x%tx mio_reg_raw: 0x%08x mio_reg: 0x%08x\n",
			__FUNCTION__, pin, bank_number, pin_in_bank_number, (up_down==MPSOC_GPIOPS_PULL_UP)?"UP":"DOWN", (mio_reg_raw & (0x1 << pin_in_bank_number))?"UP":"DOWN", address, mio_reg_raw, mio_reg);
#endif

	return 0;
}

int mpsoc_set_mux_pull_enable(unsigned pin, int enable) {
	unsigned bank_number = 0;
	unsigned pin_in_bank_number = 0;
	uint32_t mio_reg;
#ifdef MPSOC_DEBUG
	uint32_t mio_reg_raw;
#endif
	uintptr_t address;

	if ((pin < 0) || (pin > MPSOC_GPIO_BANK2_END)) {
		return -1;
	}

	mpsoc_get_bank_pin(pin, &bank_number, &pin_in_bank_number);

	address = MPSOC_MIO_BANK_CTRL_ADDR(mio_virt_base, MPSOC_MIO_BANKx_PULL_ENA_OFFSET, (uintptr_t)bank_number);

	/* Get the values of the pull enable/disable ctrl registers */
	mio_reg = in32(address);
#ifdef MPSOC_DEBUG
	mio_reg_raw = mio_reg;
#endif

	/* Enable or disable the pull up/down resistor */
	enable &= MPSOC_GPIOPS_PULL_ENABLE;
	mio_reg &= ~(0x1 << pin_in_bank_number);
	mio_reg |= (enable << pin_in_bank_number);

	out32(address, mio_reg);

#ifdef MPSOC_DEBUG
	printf("%s: pin: %d bank_number: %d pin_in_bank: %d new value: %s old value: %s address: 0x%tx mio_reg_raw: 0x%08x mio_reg: 0x%08x\n",
			__FUNCTION__, pin, bank_number, pin_in_bank_number, (enable==MPSOC_GPIOPS_PULL_ENABLE)?"ENABLE":"DISABLE", (mio_reg_raw & (0x1 << pin_in_bank_number))?"ENABLE":"DISABLE", address, mio_reg_raw, mio_reg);
#endif

	return 0;
}
