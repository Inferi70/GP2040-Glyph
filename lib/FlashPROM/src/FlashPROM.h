/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: Copyright (c) 2021 Jason Skuby (mytechtoybox.com)
 */

#ifndef FLASHPROM_H_
#define FLASHPROM_H_

#include <stdint.h>
#include <string.h>
#include <pico/lock_core.h>
#include <pico/multicore.h>
#include <hardware/flash.h>
#include <hardware/timer.h>

#define EEPROM_SIZE_BYTES    0x8000           // Reserve 32k of flash memory (ensure this value is divisible by 256)
#define EEPROM_ADDRESS_START _u(0x101F8000) // The arduino-pico EEPROM lib starts here, so we'll do the same

// A second copy below the first. A write replaces the older one, so that losing power during it keeps the settings.
#define EEPROM_COPY_ADDRESS  (EEPROM_ADDRESS_START - EEPROM_SIZE_BYTES)
// Each copy starts with its number and the inverse of that. The highest number is the newest copy.
#define EEPROM_NUMBER_BYTES  8

// Warning: If the write wait is too long it can stall other processes
#define EEPROM_WRITE_WAIT    50             // Amount of time in ms to wait before blocking core1 and committing to flash

class FlashPROM
{
	public:
		void start();
		void commit();
		// Stops a write that waits. Call it before changing writeCache, or the write may start halfway through
		// that and put its number in the new data. Returns true if there was one: then commit() again.
		bool cancel();
		void reset();

		// The copy to try first, and the one to fall back on
		static uint32_t newest();
		static uint32_t other(uint32_t address);
		// Tells which copy was good. The next write replaces the other one.
		void use(uint32_t address);

		static uint8_t writeCache[EEPROM_SIZE_BYTES];
};

inline FlashPROM EEPROM;

#endif
