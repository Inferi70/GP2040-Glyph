/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: Copyright (c) 2021 Jason Skuby (mytechtoybox.com)
 */

#include "FlashPROM.h"

uint8_t FlashPROM::writeCache[EEPROM_SIZE_BYTES];
volatile static alarm_id_t flashWriteAlarm = 0;
volatile static spin_lock_t *flashLock = nullptr;
static uint32_t currentAddress = EEPROM_ADDRESS_START;
static uint32_t currentNumber = 0;
static bool wipe = false;

// Firmware from before the second copy leaves zeros there. It only knows the first copy, so what it wrote is the newest.
static constexpr uint32_t NOT_NUMBERED = UINT32_MAX;

static uint32_t numberOf(uint32_t address)
{
	const uint32_t *start = reinterpret_cast<const uint32_t *>(address);
	if (start[0] == 0 && start[1] == 0)
		return NOT_NUMBERED;
	return start[1] == ~start[0] ? start[0] : 0; // an erase that was cut short leaves anything
}

int64_t writeToFlash(alarm_id_t id, void *flashCache)
{
	while (is_spin_locked(flashLock));

	multicore_lockout_start_blocking();
	uint32_t interrupts = spin_lock_blocking(flashLock);

	if (wipe) {
		flash_range_erase(EEPROM_COPY_ADDRESS - XIP_BASE, 2 * EEPROM_SIZE_BYTES);
		currentAddress = EEPROM_ADDRESS_START;
		currentNumber = 0;
		wipe = false;
	} else {
		const uint32_t target = FlashPROM::other(currentAddress);
		const uint32_t number[2] = { currentNumber + 1, ~(currentNumber + 1) };
		static_assert(sizeof(number) == EEPROM_NUMBER_BYTES);
		memcpy(flashCache, number, sizeof(number));
		flash_range_erase(target - XIP_BASE, EEPROM_SIZE_BYTES);
		flash_range_program(target - XIP_BASE, reinterpret_cast<uint8_t *>(flashCache), EEPROM_SIZE_BYTES);
		// A copy without a number would still count as the newest
		if (currentNumber == 0)
			flash_range_erase(currentAddress - XIP_BASE, EEPROM_SIZE_BYTES);
		currentAddress = target;
		currentNumber++;
	}

	flashWriteAlarm = 0;

	multicore_lockout_end_blocking();
	spin_unlock(flashLock, interrupts);

	return 0;
}

void FlashPROM::start()
{
	if (flashLock == nullptr)
		flashLock = spin_lock_instance(spin_lock_claim_unused(true));

	use(EEPROM_ADDRESS_START);
}

uint32_t FlashPROM::newest()
{
	return numberOf(EEPROM_COPY_ADDRESS) > numberOf(EEPROM_ADDRESS_START) ? EEPROM_COPY_ADDRESS : EEPROM_ADDRESS_START;
}

uint32_t FlashPROM::other(uint32_t address)
{
	return address == EEPROM_ADDRESS_START ? EEPROM_COPY_ADDRESS : EEPROM_ADDRESS_START;
}

void FlashPROM::use(uint32_t address)
{
	const uint32_t number = numberOf(address);
	currentAddress = address;
	currentNumber = number == NOT_NUMBERED ? 0 : number;
	memcpy(writeCache, reinterpret_cast<uint8_t *>(address), EEPROM_SIZE_BYTES);
}

/* We don't have an actual EEPROM, so we need to be extra careful about minimizing writes. Instead
	of writing when a commit is requested, we update a time to actually commit. That way, if we receive multiple requests
	to commit in that timeframe, we'll hold off until the user is done sending changes. */
void FlashPROM::commit()
{
	while (is_spin_locked(flashLock));
	if (flashWriteAlarm != 0)
		cancel_alarm(flashWriteAlarm);
	flashWriteAlarm = add_alarm_in_ms(EEPROM_WRITE_WAIT, writeToFlash, writeCache, true);
}

bool FlashPROM::cancel()
{
	if (flashWriteAlarm == 0)
		return false;
	cancel_alarm(flashWriteAlarm);
	flashWriteAlarm = 0;
	return true;
}

void FlashPROM::reset()
{
	memset(writeCache, 0, EEPROM_SIZE_BYTES);
	wipe = true; // both copies, or the older one would come back
	commit();
}
