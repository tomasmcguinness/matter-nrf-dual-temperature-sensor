/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#pragma once

#include <lib/support/BytesToHex.h>
#include <lib/support/CodeUtils.h>
#include <platform/nrfconnect/FactoryDataProvider.h>

#include <zephyr/drivers/hwinfo.h>

/**
 * Factory data provider whose Basic Information SerialNumber is derived at
 * runtime from the chip's unique hardware ID (FICR DEVICEID on the nRF54L15,
 * read through Zephyr hwinfo) rather than the single value baked into the
 * factory data partition. Every board therefore reports a distinct serial
 * number without needing a per-device factory data image.
 *
 * Everything else (DAC/PAI, passcode, discriminator, vendor/product IDs, ...)
 * still comes from the factory data partition.
 */
class SerialNumberFactoryDataProvider : public chip::DeviceLayer::FactoryDataProvider<chip::DeviceLayer::InternalFlashFactoryData>
{
public:
	CHIP_ERROR GetSerialNumber(char *buf, size_t bufSize) override
	{
		uint8_t deviceId[8];
		ssize_t len = hwinfo_get_device_id(deviceId, sizeof(deviceId));

		if (len <= 0) {
			// No hardware ID available: fall back to the factory data value.
			return FactoryDataProvider::GetSerialNumber(buf, bufSize);
		}

		// Upper-case hex, e.g. "1A2B3C4D5E6F7081" (16 chars + NUL for 8 bytes).
		return chip::Encoding::BytesToUppercaseHexString(deviceId, static_cast<size_t>(len), buf, bufSize);
	}
};
