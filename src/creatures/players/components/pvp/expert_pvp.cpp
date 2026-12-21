/**
 * Canary - A free and open-source MMORPG server emulator
 * Copyright (c) 2019-present OpenTibiaBR <opentibiabr@outlook.com>
 * Repository: https://github.com/opentibiabr/canary
 * License: https://github.com/opentibiabr/canary/blob/main/LICENSE
 * Contributors: https://github.com/opentibiabr/canary/graphs/contributors
 * Website: https://docs.opentibiabr.com/
 */

#include "creatures/players/components/pvp/expert_pvp.hpp"

#include "config/configmanager.hpp"
#include "creatures/creature.hpp"
#include "creatures/players/components/pvp/pvp_service.hpp"
#include "creatures/players/player.hpp"
#include "game/game.hpp"
#include "items/item.hpp"
#include "utils/tools.hpp"
#include "utils/utils_definitions.hpp"

#ifndef USE_PRECOMPILED_HEADERS
	#include <string>
	#include <string_view>
#endif
namespace {
	constexpr auto expertFieldOwnerGuidAttribute = "expertPvpOwnerGuid";
	constexpr auto expertFieldOwnerModeAttribute = "expertPvpOwnerMode";
	constexpr auto expertFieldCanonicalItemIdAttribute = "expertPvpCanonicalItemId";
	constexpr auto expertFieldSafeVisualItemIdAttribute = "expertPvpSafeVisualItemId";
	constexpr auto expertFieldBlockingVisualItemIdAttribute = "expertPvpBlockingVisualItemId";
	constexpr auto expertFieldOwnerSecureAttribute = "expertPvpOwnerSecure";
	constexpr auto expertFieldOwnerWasPlayerOrSummonAttribute = "expertPvpOwnerWasPlayerOrSummon";
	constexpr auto expertPvpWorldType = "expert-pvp";
	constexpr auto legacyRetroPvpWorldType = "pvp";
	constexpr auto retroPvpWorldType = "retro-pvp";
	constexpr auto retroHardcoreWorldType = "retro-pvp-enforced";

	[[nodiscard]] std::string getConfiguredWorldType() {
		return asLowerCaseString(g_configManager().getString(WORLD_TYPE));
	}

	[[nodiscard]] std::shared_ptr<Player> getOwnerPlayer(const std::shared_ptr<Creature> &creature) {
		if (!creature) {
			return nullptr;
		}

		if (const auto &player = creature->getPlayer()) {
			return player;
		}

		const auto &master = creature->getMaster();
		return master ? master->getPlayer() : nullptr;
	}

	[[nodiscard]] uint32_t getCustomAttributeU32(const std::shared_ptr<Item> &item, const char* attributeName, uint32_t fallback = 0) {
		const auto* attribute = item ? item->getCustomAttribute(attributeName) : nullptr;
		return attribute ? attribute->getAttribute<uint32_t>() : fallback;
	}

	[[nodiscard]] uint16_t getCustomAttributeU16(const std::shared_ptr<Item> &item, const char* attributeName, uint16_t fallback = 0) {
		const auto* attribute = item ? item->getCustomAttribute(attributeName) : nullptr;
		return attribute ? attribute->getAttribute<uint16_t>() : fallback;
	}

	[[nodiscard]] bool getCustomAttributeBool(const std::shared_ptr<Item> &item, const char* attributeName, bool fallback = false) {
		const auto* attribute = item ? item->getCustomAttribute(attributeName) : nullptr;
		return attribute ? attribute->getAttribute<bool>() : fallback;
	}

	ExpertPvpModeResult makeModeResult(PvpMode_t mode, ExpertPvpModeSource source) {
		ExpertPvpModeResult result;
		result.mode = mode;
		result.source = source;
		return result;
	}

	[[nodiscard]] bool isMagicWallOrWildGrowthField(const ExpertFieldContext &fieldContext) {
		return fieldContext.canonicalItemId == ITEM_MAGICWALL || fieldContext.canonicalItemId == ITEM_WILDGROWTH;
	}
} // namespace

bool ExpertPvp::isEnabled() {
	return isExpertPvpWorldType();
}

bool ExpertPvp::isExpertPvpWorldType() {
	return isExpertPvpWorldTypeName(getConfiguredWorldType());
}

bool ExpertPvp::isRetroPvpWorldType() {
	return isRetroPvpWorldTypeName(getConfiguredWorldType());
}

bool ExpertPvp::isExpertPvpWorldTypeName(std::string_view worldType) {
	return asLowerCaseString(std::string(worldType)) == expertPvpWorldType;
}

bool ExpertPvp::isRetroPvpWorldTypeName(std::string_view worldType) {
	const auto normalizedWorldType = asLowerCaseString(std::string(worldType));
	return normalizedWorldType == retroPvpWorldType || normalizedWorldType == legacyRetroPvpWorldType || normalizedWorldType == retroHardcoreWorldType;
}

bool ExpertPvp::isValidMode(PvpMode_t mode) {
	switch (mode) {
		case PVP_MODE_DOVE:
		case PVP_MODE_WHITE_HAND:
		case PVP_MODE_YELLOW_HAND:
		case PVP_MODE_RED_FIST:
			return true;
		default:
			return false;
	}
}

ExpertPvpModeResult ExpertPvp::defaultModeForClient() {
	return makeModeResult(PVP_MODE_DOVE, ExpertPvpModeSource::DefaultForClient);
}

ExpertPvpModeResult ExpertPvp::modeFromClientByte(uint8_t rawMode) {
	return normalizeMode(static_cast<PvpMode_t>(rawMode), ExpertPvpModeSource::ClientByte);
}

ExpertPvpModeResult ExpertPvp::normalizeMode(PvpMode_t requestedMode, ExpertPvpModeSource source) {
	if (isValidMode(requestedMode)) {
		return makeModeResult(requestedMode, source);
	}

	ExpertPvpModeResult result = makeModeResult(PVP_MODE_DOVE, source);
	result.accepted = false;
	result.normalized = true;
	return result;
}

bool ExpertPvp::isExpertFieldItem(uint16_t itemId) {
	switch (itemId) {
		case ITEM_FIREFIELD_PVP_FULL:
		case ITEM_FIREFIELD_PVP_MEDIUM:
		case ITEM_FIREFIELD_PVP_SMALL:
		case ITEM_FIREFIELD_PERSISTENT_FULL:
		case ITEM_FIREFIELD_PERSISTENT_MEDIUM:
		case ITEM_FIREFIELD_PERSISTENT_SMALL:
		case ITEM_FIREFIELD_NOPVP:
		case ITEM_POISONFIELD_PVP:
		case ITEM_POISONFIELD_PERSISTENT:
		case ITEM_POISONFIELD_NOPVP:
		case ITEM_ENERGYFIELD_PVP:
		case ITEM_ENERGYFIELD_PERSISTENT:
		case ITEM_ENERGYFIELD_NOPVP:
		case ITEM_MAGICWALL:
		case ITEM_MAGICWALL_PERSISTENT:
		case ITEM_MAGICWALL_SAFE:
		case ITEM_WILDGROWTH:
		case ITEM_WILDGROWTH_PERSISTENT:
		case ITEM_WILDGROWTH_SAFE:
			return true;
		default:
			return false;
	}
}

ExpertFieldContext ExpertPvp::makeFieldContext(uint32_t ownerGuid, PvpMode_t ownerMode, bool ownerSecure, uint16_t itemId, bool ownerWasPlayerOrSummon) {
	ExpertFieldContext context;
	context.ownerGuid = ownerGuid;
	context.ownerMode = normalizeMode(ownerMode, ExpertPvpModeSource::CastTimeFieldContext).mode;
	context.ownerSecure = ownerSecure;
	context.ownerWasPlayerOrSummon = ownerWasPlayerOrSummon;

	switch (itemId) {
		case ITEM_FIREFIELD_PVP_FULL:
		case ITEM_FIREFIELD_PVP_MEDIUM:
		case ITEM_FIREFIELD_PVP_SMALL:
		case ITEM_FIREFIELD_PERSISTENT_FULL:
		case ITEM_FIREFIELD_PERSISTENT_MEDIUM:
		case ITEM_FIREFIELD_PERSISTENT_SMALL:
		case ITEM_FIREFIELD_NOPVP:
		case ITEM_POISONFIELD_PVP:
		case ITEM_POISONFIELD_PERSISTENT:
		case ITEM_POISONFIELD_NOPVP:
		case ITEM_ENERGYFIELD_PVP:
		case ITEM_ENERGYFIELD_PERSISTENT:
		case ITEM_ENERGYFIELD_NOPVP:
			context.canonicalItemId = itemId;
			context.safeVisualItemId = itemId;
			context.blockingVisualItemId = itemId;
			break;
		case ITEM_MAGICWALL:
		case ITEM_MAGICWALL_PERSISTENT:
		case ITEM_MAGICWALL_SAFE:
			context.canonicalItemId = ITEM_MAGICWALL;
			context.safeVisualItemId = ITEM_MAGICWALL_SAFE;
			context.blockingVisualItemId = ITEM_MAGICWALL;
			break;
		case ITEM_WILDGROWTH:
		case ITEM_WILDGROWTH_PERSISTENT:
		case ITEM_WILDGROWTH_SAFE:
			context.canonicalItemId = ITEM_WILDGROWTH;
			context.safeVisualItemId = ITEM_WILDGROWTH_SAFE;
			context.blockingVisualItemId = ITEM_WILDGROWTH;
			break;
		default:
			break;
	}

	return context;
}

ExpertFieldContext ExpertPvp::getFieldContext(const std::shared_ptr<Item> &item) {
	if (!item || !isExpertFieldItem(item->getID())) {
		return {};
	}

	const auto* ownerGuidAttribute = item->getCustomAttribute(expertFieldOwnerGuidAttribute);
	const auto ownerGuid = ownerGuidAttribute ? ownerGuidAttribute->getAttribute<uint32_t>() : 0;
	const auto ownerMode = static_cast<PvpMode_t>(getCustomAttributeU32(item, expertFieldOwnerModeAttribute, PVP_MODE_DOVE));
	auto context = makeFieldContext(ownerGuid, ownerMode, getCustomAttributeBool(item, expertFieldOwnerSecureAttribute, true), item->getID(), getCustomAttributeBool(item, expertFieldOwnerWasPlayerOrSummonAttribute, ownerGuidAttribute != nullptr));
	context.canonicalItemId = getCustomAttributeU16(item, expertFieldCanonicalItemIdAttribute, context.canonicalItemId);
	context.safeVisualItemId = getCustomAttributeU16(item, expertFieldSafeVisualItemIdAttribute, context.safeVisualItemId);
	context.blockingVisualItemId = getCustomAttributeU16(item, expertFieldBlockingVisualItemIdAttribute, context.blockingVisualItemId);
	return context;
}

bool ExpertPvp::isOwnedWall(const ExpertFieldContext &context) {
	return context.ownerGuid != 0 && context.ownerWasPlayerOrSummon && isMagicWallOrWildGrowthField(context);
}

bool ExpertPvp::isOwnedField(const ExpertFieldContext &context) {
	return context && context.ownerGuid != 0 && context.ownerWasPlayerOrSummon;
}

uint16_t ExpertPvp::harmlessFieldLook(uint16_t itemId) {
	// Each PvP field stage has a non-PvP item with the same decay stage (items.xml: 21465 -> 2132 -> 2133).
	switch (itemId) {
		case ITEM_FIREFIELD_PVP_FULL:
			return ITEM_FIREFIELD_NOPVP;
		case ITEM_FIREFIELD_PVP_MEDIUM:
			return ITEM_FIREFIELD_NOPVP_MEDIUM;
		case ITEM_FIREFIELD_PVP_SMALL:
			return ITEM_FIREFIELD_NOPVP_SMALL;
		case ITEM_POISONFIELD_PVP:
			return ITEM_POISONFIELD_NOPVP;
		case ITEM_ENERGYFIELD_PVP:
			return ITEM_ENERGYFIELD_NOPVP;
		default:
			return itemId;
	}
}

ExpertFieldContext ExpertPvp::attachFieldContext(const std::shared_ptr<Item> &item, const std::shared_ptr<Creature> &owner) {
	if (!item || !isExpertFieldItem(item->getID())) {
		return {};
	}

	const auto ownerPlayer = getOwnerPlayer(owner);
	if (!ownerPlayer) {
		return {};
	}

	const auto tactics = g_game().pvp().tacticsOf(owner);
	const auto context = makeFieldContext(ownerPlayer->getGUID(), tactics.mode, tactics.secure, item->getID(), true);
	item->setCustomAttribute(expertFieldOwnerGuidAttribute, static_cast<int64_t>(context.ownerGuid));
	item->setCustomAttribute(expertFieldOwnerModeAttribute, static_cast<int64_t>(context.ownerMode));
	item->setCustomAttribute(expertFieldCanonicalItemIdAttribute, static_cast<int64_t>(context.canonicalItemId));
	item->setCustomAttribute(expertFieldSafeVisualItemIdAttribute, static_cast<int64_t>(context.safeVisualItemId));
	item->setCustomAttribute(expertFieldBlockingVisualItemIdAttribute, static_cast<int64_t>(context.blockingVisualItemId));
	item->setCustomAttribute(expertFieldOwnerSecureAttribute, context.ownerSecure);
	item->setCustomAttribute(expertFieldOwnerWasPlayerOrSummonAttribute, context.ownerWasPlayerOrSummon);
	return context;
}
