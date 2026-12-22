/**
 * Canary - A free and open-source MMORPG server emulator
 * Copyright (©) 2019-2024 OpenTibiaBR
 * Repository: https://github.com/opentibiabr/canary
 * License: https://github.com/opentibiabr/canary/blob/main/LICENSE
 * Contributors: https://github.com/opentibiabr/canary/graphs/contributors
 * Website: https://docs.opentibiabr.com/
 */

#include "creatures/players/player.hpp"
#include "utils/tools.hpp"

// Leaving a protection zone, changing floor or being teleported delays only area attacks.
// Melee and single-target attacks never wait, so nothing pacifies the creature.
class AreaAttackDelayTest : public ::testing::Test {
protected:
	void SetUp() override {
		UPDATE_OTSYS_TIME();
	}

	const Position ground { 100, 100, 7 };
};

TEST_F(AreaAttackDelayTest, LeavingProtectionZoneChangingFloorOrTeleportingDelays) {
	EXPECT_TRUE(Creature::moveDelaysAreaAttacks(ground, ZONE_PROTECTION, { 101, 100, 7 }, ZONE_NORMAL, false));
	EXPECT_TRUE(Creature::moveDelaysAreaAttacks(ground, ZONE_NORMAL, { 100, 100, 6 }, ZONE_NORMAL, false));
	EXPECT_TRUE(Creature::moveDelaysAreaAttacks(ground, ZONE_NORMAL, { 100, 100, 8 }, ZONE_NORMAL, false));
	EXPECT_TRUE(Creature::moveDelaysAreaAttacks(ground, ZONE_NORMAL, { 110, 100, 7 }, ZONE_NORMAL, true));
}

TEST_F(AreaAttackDelayTest, OrdinaryStepsAndEnteringProtectionZoneDoNotDelay) {
	EXPECT_FALSE(Creature::moveDelaysAreaAttacks(ground, ZONE_NORMAL, { 101, 101, 7 }, ZONE_NORMAL, false));
	EXPECT_FALSE(Creature::moveDelaysAreaAttacks(ground, ZONE_NORMAL, { 101, 100, 7 }, ZONE_PROTECTION, false));
	EXPECT_FALSE(Creature::moveDelaysAreaAttacks(ground, ZONE_PROTECTION, { 101, 100, 7 }, ZONE_PROTECTION, false));
	EXPECT_FALSE(Creature::moveDelaysAreaAttacks(ground, ZONE_NORMAL, { 101, 100, 7 }, ZONE_PVP, false));
}

TEST_F(AreaAttackDelayTest, DelayEndsOnTimeAndNeverShortens) {
	const auto player = std::make_shared<Player>();
	EXPECT_FALSE(player->areaAttacksDelayed());

	player->delayAreaAttacks(0);
	EXPECT_FALSE(player->areaAttacksDelayed());

	player->delayAreaAttacks(60 * 1000);
	EXPECT_TRUE(player->areaAttacksDelayed());
	player->delayAreaAttacks(1);
	EXPECT_TRUE(player->areaAttacksDelayed()); // a shorter delay does not cut the longer one

	EXPECT_FALSE(player->hasCondition(CONDITION_PACIFIED)); // melee and single-target attacks stay allowed
}
