/**
 * Canary - A free and open-source MMORPG server emulator
 * Copyright (c) 2019-present OpenTibiaBR <opentibiabr@outlook.com>
 * Repository: https://github.com/opentibiabr/canary
 * License: https://github.com/opentibiabr/canary/blob/main/LICENSE
 * Contributors: https://github.com/opentibiabr/canary/graphs/contributors
 * Website: https://docs.opentibiabr.com/
 */

#pragma once

#include "creatures/creatures_definitions.hpp"

#ifndef USE_PRECOMPILED_HEADERS
	#include <cstdint>
#endif

enum class ExpertPvpModeSource : uint8_t {
	ClientByte = 0,
	DefaultForClient,
	StoredPlayerState,
	CastTimeFieldContext,
};

struct ExpertPvpModeResult {
	PvpMode_t mode = PVP_MODE_DOVE;
	ExpertPvpModeSource source = ExpertPvpModeSource::DefaultForClient;
	bool accepted = true;
	bool normalized = false;
};

/// Who created a field and with which tactics. Stored on the item, so it outlives the owner's session.
struct ExpertFieldContext {
	uint32_t ownerGuid = 0;
	PvpMode_t ownerMode = PVP_MODE_DOVE;
	bool ownerSecure = true;
	uint16_t canonicalItemId = 0;
	uint16_t safeVisualItemId = 0;
	uint16_t blockingVisualItemId = 0;
	bool ownerWasPlayerOrSummon = false;

	explicit operator bool() const {
		return canonicalItemId != 0;
	}
};
