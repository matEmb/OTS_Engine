/**
 * Canary - A free and open-source MMORPG server emulator
 * Copyright (c) 2019-present OpenTibiaBR <opentibiabr@outlook.com>
 * Repository: https://github.com/opentibiabr/canary
 * License: https://github.com/opentibiabr/canary/blob/main/LICENSE
 * Contributors: https://github.com/opentibiabr/canary/graphs/contributors
 * Website: https://docs.opentibiabr.com/
 */

#include "creatures/players/components/pvp/expert_pvp.hpp"
#include "utils/utils_definitions.hpp"

#include <gtest/gtest.h>

#include <array>

TEST(ExpertPvpWorldTypeTest, EnablesExpertOnlyForExpertPvpWorldType) {
	EXPECT_TRUE(ExpertPvp::isExpertPvpWorldTypeName("expert-pvp"));
	EXPECT_TRUE(ExpertPvp::isExpertPvpWorldTypeName("EXPERT-PVP"));
	EXPECT_FALSE(ExpertPvp::isExpertPvpWorldTypeName("retro-pvp"));
	EXPECT_FALSE(ExpertPvp::isExpertPvpWorldTypeName("pvp"));
	EXPECT_FALSE(ExpertPvp::isExpertPvpWorldTypeName("no-pvp"));
	EXPECT_FALSE(ExpertPvp::isExpertPvpWorldTypeName("pvp-enforced"));
}

TEST(ExpertPvpWorldTypeTest, TreatsLegacyPvpAsRetroCompatibilityAlias) {
	EXPECT_TRUE(ExpertPvp::isRetroPvpWorldTypeName("retro-pvp"));
	EXPECT_TRUE(ExpertPvp::isRetroPvpWorldTypeName("RETRO-PVP"));
	EXPECT_TRUE(ExpertPvp::isRetroPvpWorldTypeName("pvp"));
	EXPECT_FALSE(ExpertPvp::isRetroPvpWorldTypeName("expert-pvp"));
	EXPECT_FALSE(ExpertPvp::isRetroPvpWorldTypeName("no-pvp"));
	EXPECT_FALSE(ExpertPvp::isRetroPvpWorldTypeName("pvp-enforced"));
	EXPECT_TRUE(ExpertPvp::isRetroPvpWorldTypeName("retro-pvp-enforced"));
}

TEST(ExpertPvpModeTest, AcceptsKnownClientModes) {
	const auto dove = ExpertPvp::modeFromClientByte(0);
	EXPECT_EQ(PVP_MODE_DOVE, dove.mode);
	EXPECT_EQ(ExpertPvpModeSource::ClientByte, dove.source);
	EXPECT_TRUE(dove.accepted);
	EXPECT_FALSE(dove.normalized);

	const auto redFist = ExpertPvp::modeFromClientByte(3);
	EXPECT_EQ(PVP_MODE_RED_FIST, redFist.mode);
	EXPECT_EQ(ExpertPvpModeSource::ClientByte, redFist.source);
	EXPECT_TRUE(redFist.accepted);
	EXPECT_FALSE(redFist.normalized);
}

TEST(ExpertPvpModeTest, NormalizesUnknownClientModeToDove) {
	const auto result = ExpertPvp::modeFromClientByte(99);

	EXPECT_EQ(PVP_MODE_DOVE, result.mode);
	EXPECT_EQ(ExpertPvpModeSource::ClientByte, result.source);
	EXPECT_FALSE(result.accepted);
	EXPECT_TRUE(result.normalized);
}

TEST(ExpertPvpModeTest, DefaultClientModeIsDove) {
	const auto result = ExpertPvp::defaultModeForClient();

	EXPECT_EQ(PVP_MODE_DOVE, result.mode);
	EXPECT_EQ(ExpertPvpModeSource::DefaultForClient, result.source);
	EXPECT_TRUE(result.accepted);
	EXPECT_FALSE(result.normalized);
}

TEST(ExpertPvpFieldContextTest, BuildsMagicWallVisualIds) {
	const auto context = ExpertPvp::makeFieldContext(100, PVP_MODE_RED_FIST, false, ITEM_MAGICWALL_SAFE, true);

	EXPECT_EQ(100, context.ownerGuid);
	EXPECT_EQ(PVP_MODE_RED_FIST, context.ownerMode);
	EXPECT_EQ(ITEM_MAGICWALL, context.canonicalItemId);
	EXPECT_EQ(ITEM_MAGICWALL_SAFE, context.safeVisualItemId);
	EXPECT_EQ(ITEM_MAGICWALL, context.blockingVisualItemId);
	EXPECT_TRUE(context.ownerWasPlayerOrSummon);
}

TEST(ExpertPvpFieldContextTest, BuildsWildGrowthVisualIds) {
	const auto context = ExpertPvp::makeFieldContext(100, PVP_MODE_WHITE_HAND, false, ITEM_WILDGROWTH_PERSISTENT, true);

	EXPECT_EQ(PVP_MODE_WHITE_HAND, context.ownerMode);
	EXPECT_EQ(ITEM_WILDGROWTH, context.canonicalItemId);
	EXPECT_EQ(ITEM_WILDGROWTH_SAFE, context.safeVisualItemId);
	EXPECT_EQ(ITEM_WILDGROWTH, context.blockingVisualItemId);
}

TEST(ExpertPvpFieldContextTest, IgnoresUnsupportedFieldItems) {
	EXPECT_FALSE(ExpertPvp::isExpertFieldItem(ITEM_GOLD_COIN));

	const auto context = ExpertPvp::makeFieldContext(100, PVP_MODE_RED_FIST, false, ITEM_GOLD_COIN, true);
	EXPECT_FALSE(context);
}

TEST(ExpertPvpFieldContextTest, BuildsDamagingFieldOwnershipContext) {
	const auto context = ExpertPvp::makeFieldContext(100, PVP_MODE_DOVE, false, ITEM_FIREFIELD_PVP_FULL, true);

	EXPECT_TRUE(ExpertPvp::isExpertFieldItem(ITEM_FIREFIELD_PVP_FULL));
	EXPECT_EQ(100, context.ownerGuid);
	EXPECT_EQ(PVP_MODE_DOVE, context.ownerMode);
	EXPECT_EQ(ITEM_FIREFIELD_PVP_FULL, context.canonicalItemId);
	EXPECT_EQ(ITEM_FIREFIELD_PVP_FULL, context.safeVisualItemId);
	EXPECT_EQ(ITEM_FIREFIELD_PVP_FULL, context.blockingVisualItemId);
}

TEST(ExpertPvpFieldContextTest, OnlyPlayerWallsDependOnTactics) {
	EXPECT_TRUE(ExpertPvp::isOwnedWall(ExpertPvp::makeFieldContext(100, PVP_MODE_DOVE, true, ITEM_MAGICWALL_SAFE, true)));
	EXPECT_TRUE(ExpertPvp::isOwnedWall(ExpertPvp::makeFieldContext(100, PVP_MODE_DOVE, true, ITEM_WILDGROWTH, true)));
	EXPECT_FALSE(ExpertPvp::isOwnedWall(ExpertPvp::makeFieldContext(100, PVP_MODE_DOVE, true, ITEM_FIREFIELD_PVP_FULL, true)));
	EXPECT_FALSE(ExpertPvp::isOwnedWall(ExpertPvp::makeFieldContext(0, PVP_MODE_DOVE, true, ITEM_MAGICWALL, true)));
	EXPECT_FALSE(ExpertPvp::isOwnedWall(ExpertPvp::makeFieldContext(100, PVP_MODE_DOVE, true, ITEM_MAGICWALL, false)));
}

TEST(ExpertPvpFieldContextTest, HarmlessLookKeepsTheDecayStage) {
	EXPECT_EQ(ITEM_FIREFIELD_NOPVP, ExpertPvp::harmlessFieldLook(ITEM_FIREFIELD_PVP_FULL));
	EXPECT_EQ(ITEM_FIREFIELD_NOPVP_MEDIUM, ExpertPvp::harmlessFieldLook(ITEM_FIREFIELD_PVP_MEDIUM));
	EXPECT_EQ(ITEM_FIREFIELD_NOPVP_SMALL, ExpertPvp::harmlessFieldLook(ITEM_FIREFIELD_PVP_SMALL));
	EXPECT_EQ(ITEM_POISONFIELD_NOPVP, ExpertPvp::harmlessFieldLook(ITEM_POISONFIELD_PVP));
	EXPECT_EQ(ITEM_ENERGYFIELD_NOPVP, ExpertPvp::harmlessFieldLook(ITEM_ENERGYFIELD_PVP));
	EXPECT_EQ(ITEM_MAGICWALL, ExpertPvp::harmlessFieldLook(ITEM_MAGICWALL));
	EXPECT_TRUE(ExpertPvp::isOwnedField(ExpertPvp::makeFieldContext(7, PVP_MODE_RED_FIST, false, ITEM_FIREFIELD_PVP_FULL, true)));
	EXPECT_FALSE(ExpertPvp::isOwnedField(ExpertPvp::makeFieldContext(0, PVP_MODE_RED_FIST, false, ITEM_FIREFIELD_PVP_FULL, false)));
}
