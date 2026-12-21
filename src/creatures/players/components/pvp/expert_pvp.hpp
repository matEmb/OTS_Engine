/**
 * Canary - A free and open-source MMORPG server emulator
 * Copyright (c) 2019-present OpenTibiaBR <opentibiabr@outlook.com>
 * Repository: https://github.com/opentibiabr/canary
 * License: https://github.com/opentibiabr/canary/blob/main/LICENSE
 * Contributors: https://github.com/opentibiabr/canary/graphs/contributors
 * Website: https://docs.opentibiabr.com/
 */

#pragma once

#include "creatures/players/components/pvp/expert_pvp_definitions.hpp"

#ifndef USE_PRECOMPILED_HEADERS
	#include <memory>
	#include <string_view>
#endif

class Creature;
class Item;

class ExpertPvp {
public:
	ExpertPvp() = delete;

	[[nodiscard]] static bool isEnabled();
	[[nodiscard]] static bool isExpertPvpWorldType();
	[[nodiscard]] static bool isRetroPvpWorldType();
	[[nodiscard]] static bool isExpertPvpWorldTypeName(std::string_view worldType);
	[[nodiscard]] static bool isRetroPvpWorldTypeName(std::string_view worldType);
	[[nodiscard]] static bool isValidMode(PvpMode_t mode);

	[[nodiscard]] static ExpertPvpModeResult defaultModeForClient();
	[[nodiscard]] static ExpertPvpModeResult modeFromClientByte(uint8_t rawMode);
	[[nodiscard]] static ExpertPvpModeResult normalizeMode(PvpMode_t requestedMode, ExpertPvpModeSource source = ExpertPvpModeSource::StoredPlayerState);

	[[nodiscard]] static bool isExpertFieldItem(uint16_t itemId);
	[[nodiscard]] static ExpertFieldContext makeFieldContext(uint32_t ownerGuid, PvpMode_t ownerMode, bool ownerSecure, uint16_t itemId, bool ownerWasPlayerOrSummon);
	[[nodiscard]] static ExpertFieldContext getFieldContext(const std::shared_ptr<Item> &item);
	/// True for a player's magic wall or wild growth, whose blocking depends on the owner's tactics.
	[[nodiscard]] static bool isOwnedWall(const ExpertFieldContext &context);
	/// True for any wall or damaging field created by a player or a player's summon.
	[[nodiscard]] static bool isOwnedField(const ExpertFieldContext &context);
	/// Client look of a damaging field that cannot hurt the viewer: the non-PvP item of the same stage.
	/// Returns `itemId` when there is none.
	[[nodiscard]] static uint16_t harmlessFieldLook(uint16_t itemId);
	[[nodiscard]] static ExpertFieldContext attachFieldContext(const std::shared_ptr<Item> &item, const std::shared_ptr<Creature> &owner);
};
