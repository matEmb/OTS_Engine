/**
 * Canary - A free and open-source MMORPG server emulator
 * Copyright (c) 2019-present OpenTibiaBR <opentibiabr@outlook.com>
 * Repository: https://github.com/opentibiabr/canary
 * License: https://github.com/opentibiabr/canary/blob/main/LICENSE
 * Contributors: https://github.com/opentibiabr/canary/graphs/contributors
 * Website: https://docs.opentibiabr.com/
 */

#include "creatures/players/components/pvp/pvp_service.hpp"

#include "creatures/players/components/pvp/expert_pvp.hpp"
#include "creatures/players/grouping/groups.hpp"
#include "creatures/players/player.hpp"
#include "items/item.hpp"
#include "items/tile.hpp"
#include "utils/const.hpp"

#include <gtest/gtest.h>

// The rules themselves are covered by pvp_engine_test.cpp. These tests cover how the service maps
// players, staff and fields to them. The service starts with the default Open PvP rules.
class PvpServiceTest : public ::testing::Test {
protected:
	std::shared_ptr<Player> addPlayer(uint32_t guid, PvpMode_t mode, bool staff = false) {
		auto player = std::make_shared<Player>();
		auto group = std::make_shared<Group>();
		group->access = staff;
		player->setGroup(group);
		player->setGUID(guid);
		player->setLevel(100);
		player->setPvpMode(mode);
		player->setSecureMode(mode != PVP_MODE_RED_FIST);
		pvp.trackPlayer(player);
		return player;
	}

	PvpService pvp;
};

TEST_F(PvpServiceTest, MapsWorldTypeNames) {
	EXPECT_EQ(PvpWorld::Open, PvpService::worldFromName("Expert-PvP"));
	EXPECT_EQ(PvpWorld::Optional, PvpService::worldFromName("no-pvp"));
	EXPECT_EQ(PvpWorld::Hardcore, PvpService::worldFromName("pvp-enforced"));
	EXPECT_EQ(PvpWorld::RetroOpen, PvpService::worldFromName("retro-pvp"));
	EXPECT_EQ(PvpWorld::RetroOpen, PvpService::worldFromName("pvp"));
	EXPECT_EQ(PvpWorld::RetroHardcore, PvpService::worldFromName("retro-pvp-enforced"));
}

TEST_F(PvpServiceTest, RefusedAttackLeavesNoTrace) {
	const auto attacker = addPlayer(1, PVP_MODE_DOVE);
	const auto victim = addPlayer(2, PVP_MODE_DOVE);

	EXPECT_NE(RETURNVALUE_NOERROR, pvp.canHarm(attacker, victim, PvpSource::Direct));
	EXPECT_FALSE(pvp.tryHarm(attacker, victim, PvpSource::Direct));
	EXPECT_FALSE(pvp.hasAttacked(1, 2));
	EXPECT_FALSE(pvp.isLogoutBlocked(1));
	EXPECT_EQ(SKULL_NONE, attacker->getSkull());
}

TEST_F(PvpServiceTest, UnjustifiedAttackMarksAttackerAndLetsVictimDefend) {
	const auto attacker = addPlayer(1, PVP_MODE_RED_FIST);
	const auto victim = addPlayer(2, PVP_MODE_DOVE);

	EXPECT_TRUE(pvp.tryHarm(attacker, victim, PvpSource::Direct));
	EXPECT_EQ(SKULL_WHITE, attacker->getSkull());
	EXPECT_EQ(SKULL_WHITE, pvp.skullFor(victim, attacker));
	EXPECT_TRUE(pvp.isPzBlocked(1));
	EXPECT_FALSE(pvp.isPzBlocked(2));

	EXPECT_TRUE(pvp.tryHarm(victim, attacker, PvpSource::Direct));
	EXPECT_EQ(SKULL_NONE, victim->getSkull());
	EXPECT_FALSE(pvp.isPzBlocked(2));
}

TEST_F(PvpServiceTest, CheckingAnAttackDoesNotRecordIt) {
	const auto attacker = addPlayer(1, PVP_MODE_RED_FIST);
	const auto victim = addPlayer(2, PVP_MODE_DOVE);

	EXPECT_EQ(RETURNVALUE_NOERROR, pvp.canHarm(attacker, victim, PvpSource::Direct));
	EXPECT_FALSE(pvp.hasAttacked(1, 2));
}

TEST_F(PvpServiceTest, StaffStaysOutOfPvpState) {
	const auto staff = addPlayer(1, PVP_MODE_DOVE, true);
	const auto victim = addPlayer(2, PVP_MODE_DOVE);

	EXPECT_TRUE(pvp.tryHarm(staff, victim, PvpSource::Direct));
	EXPECT_FALSE(pvp.hasAttacked(1, 2));
	EXPECT_FALSE(pvp.isLogoutBlocked(1));
}

TEST_F(PvpServiceTest, DamageIsReducedForOtherPlayersOnly) {
	const auto attacker = addPlayer(1, PVP_MODE_RED_FIST);
	const auto victim = addPlayer(2, PVP_MODE_DOVE);

	EXPECT_EQ(50, pvp.damagePercent(attacker, 0, victim));
	EXPECT_EQ(50, pvp.damagePercent(nullptr, 1, victim)); // the attacker is offline
	EXPECT_EQ(100, pvp.damagePercent(nullptr, 2, victim)); // own field
	EXPECT_EQ(100, pvp.damagePercent(nullptr, 0, victim)); // no player involved

	victim->setSkull(SKULL_BLACK);
	EXPECT_EQ(100, pvp.damagePercent(attacker, 0, victim));
}

TEST_F(PvpServiceTest, FieldKeepsOwnersModeAfterOwnerLeaves) {
	const auto owner = addPlayer(1, PVP_MODE_RED_FIST);
	const auto victim = addPlayer(2, PVP_MODE_DOVE);
	const auto redField = ExpertPvp::makeFieldContext(1, PVP_MODE_RED_FIST, false, ITEM_FIREFIELD_PVP_FULL, true);
	const auto doveField = ExpertPvp::makeFieldContext(1, PVP_MODE_DOVE, true, ITEM_FIREFIELD_PVP_FULL, true);
	pvp.untrackPlayer(owner);

	EXPECT_EQ(PvpFieldHit::Ignored, pvp.stepInField(doveField, victim));
	EXPECT_FALSE(pvp.hasAttacked(1, 2));
	EXPECT_EQ(PvpFieldHit::Damaged, pvp.stepInField(redField, victim));
	EXPECT_TRUE(pvp.hasAttacked(1, 2));
}

TEST_F(PvpServiceTest, OwnFieldAndWorldFieldAreNotPlayerAttacks) {
	const auto owner = addPlayer(1, PVP_MODE_RED_FIST);
	const auto ownField = ExpertPvp::makeFieldContext(1, PVP_MODE_RED_FIST, false, ITEM_FIREFIELD_PVP_FULL, true);

	// R-67: the owner's own field hurts them, but it is no player attack: nothing is recorded.
	EXPECT_EQ(PvpFieldHit::Damaged, pvp.stepInField(ownField, owner));
	EXPECT_FALSE(pvp.hasAttacked(1, 1));
	EXPECT_FALSE(pvp.isLogoutBlocked(1));
	EXPECT_EQ(SKULL_NONE, owner->getSkull());
	EXPECT_EQ(PvpFieldHit::NotOwned, pvp.stepInField(ExpertFieldContext {}, owner));
}

TEST_F(PvpServiceTest, ClientWithoutExpertControlsStartsSecure) {
	const auto player = addPlayer(1, PVP_MODE_RED_FIST);

	pvp.restoreTactics(player, false);
	EXPECT_EQ(PVP_MODE_YELLOW_HAND, player->getPvpMode());
	EXPECT_TRUE(player->hasSecureMode());
}

TEST_F(PvpServiceTest, SecureModeStaysOffInRedFist) {
	const auto player = addPlayer(1, PVP_MODE_YELLOW_HAND);

	pvp.requestTactics(player, PVP_MODE_RED_FIST, true);
	EXPECT_EQ(PVP_MODE_RED_FIST, player->getPvpMode());
	EXPECT_FALSE(player->hasSecureMode());

	pvp.requestTactics(player, PVP_MODE_RED_FIST, true);
	EXPECT_EQ(PVP_MODE_RED_FIST, player->getPvpMode());
	EXPECT_FALSE(player->hasSecureMode());
}

TEST_F(PvpServiceTest, TurningSecureModeOffAllowsChosenTargetOnly) {
	const auto attacker = addPlayer(1, PVP_MODE_DOVE);
	const auto victim = addPlayer(2, PVP_MODE_DOVE);
	EXPECT_EQ(RETURNVALUE_TURNSECUREMODETOATTACKUNMARKEDPLAYERS, pvp.canHarm(attacker, victim, PvpSource::Direct));

	pvp.requestTactics(attacker, PVP_MODE_DOVE, false);
	EXPECT_FALSE(attacker->hasSecureMode());
	// R-17: area and chain harm cannot open a fight outside red fist.
	EXPECT_EQ(RETURNVALUE_YOUMAYNOTATTACKTHISPLAYER, pvp.canHarm(attacker, victim, PvpSource::Area));
	EXPECT_EQ(RETURNVALUE_YOUMAYNOTATTACKTHISPLAYER, pvp.canHarm(attacker, victim, PvpSource::Chain));
	EXPECT_EQ(RETURNVALUE_NOERROR, pvp.canHarm(attacker, victim, PvpSource::Direct));
	EXPECT_TRUE(pvp.tryHarm(attacker, victim, PvpSource::Direct));
	EXPECT_EQ(SKULL_WHITE, attacker->getSkull());
}

TEST_F(PvpServiceTest, PlayersInFightsCannotWalkThroughEachOther) {
	// The players here have no map tile, so the zone lookup in blocksStep cannot run; bothInFight is
	// the whole project rule that blocksStep adds to R-60.
	const auto attacker = addPlayer(1, PVP_MODE_RED_FIST);
	const auto victim = addPlayer(2, PVP_MODE_DOVE);
	const auto other = addPlayer(3, PVP_MODE_RED_FIST);
	const auto otherVictim = addPlayer(4, PVP_MODE_DOVE);
	const auto staff = addPlayer(5, PVP_MODE_DOVE, true);

	EXPECT_FALSE(pvp.bothInFight(attacker, victim));
	ASSERT_TRUE(pvp.tryHarm(attacker, victim, PvpSource::Direct));
	EXPECT_TRUE(pvp.bothInFight(attacker, victim));
	EXPECT_TRUE(pvp.bothInFight(victim, attacker));
	// A player outside any fight is not affected, in either role.
	EXPECT_FALSE(pvp.bothInFight(attacker, other));
	EXPECT_FALSE(pvp.bothInFight(other, victim));

	// Fighters of two separate fights block each other too.
	ASSERT_TRUE(pvp.tryHarm(other, otherVictim, PvpSource::Direct));
	EXPECT_TRUE(pvp.bothInFight(victim, otherVictim));
	EXPECT_TRUE(pvp.bothInFight(other, attacker));
	// The rule records nothing between them.
	EXPECT_FALSE(pvp.hasAttacked(2, 4));
	EXPECT_FALSE(pvp.hasAttacked(4, 2));

	EXPECT_FALSE(pvp.bothInFight(staff, attacker));
	EXPECT_FALSE(pvp.bothInFight(attacker, nullptr));
}

TEST_F(PvpServiceTest, RedFistFieldLooksHarmlessUntilTheFightStarts) {
	// The owner is offline, as in FieldKeepsOwnersModeAfterOwnerLeaves, so no tile lookup is needed.
	const auto owner = addPlayer(1, PVP_MODE_RED_FIST);
	const auto viewer = addPlayer(2, PVP_MODE_DOVE);
	const auto staff = addPlayer(3, PVP_MODE_DOVE, true);
	const auto redBomb = ExpertPvp::makeFieldContext(1, PVP_MODE_RED_FIST, false, ITEM_FIREFIELD_PVP_FULL, true);
	const auto redWall = ExpertPvp::makeFieldContext(1, PVP_MODE_RED_FIST, false, ITEM_MAGICWALL, true);
	const auto doveBomb = ExpertPvp::makeFieldContext(1, PVP_MODE_DOVE, true, ITEM_POISONFIELD_PVP, true);
	const auto monsterBomb = ExpertPvp::makeFieldContext(0, PVP_MODE_DOVE, true, ITEM_FIREFIELD_PVP_FULL, false);
	pvp.untrackPlayer(owner);

	EXPECT_TRUE(pvp.fieldLooksActive(redBomb, owner)); // own fields
	EXPECT_TRUE(pvp.fieldLooksActive(redWall, owner));
	EXPECT_TRUE(pvp.fieldLooksActive(monsterBomb, viewer));
	EXPECT_FALSE(pvp.fieldLooksActive(redBomb, viewer));
	EXPECT_FALSE(pvp.fieldLooksActive(redWall, viewer));
	EXPECT_FALSE(pvp.fieldLooksActive(doveBomb, viewer));

	// Stepping on the red-fist field still hurts and opens the fight; from then on everything looks active.
	ASSERT_EQ(PvpFieldHit::Damaged, pvp.stepInField(redBomb, viewer));
	EXPECT_TRUE(pvp.fieldLooksActive(redBomb, viewer));
	EXPECT_TRUE(pvp.fieldLooksActive(redWall, viewer));
	EXPECT_TRUE(pvp.fieldLooksActive(doveBomb, viewer));
	EXPECT_FALSE(pvp.fieldLooksActive(redBomb, staff));
}

TEST_F(PvpServiceTest, WallBlocksWhomItsOwnersBodyWould) {
	// A (white skull) attacks B; C made walls in several modes. C is offline, so no tile lookup is needed.
	const auto attacker = addPlayer(1, PVP_MODE_RED_FIST);
	const auto victim = addPlayer(2, PVP_MODE_DOVE);
	const auto owner = addPlayer(3, PVP_MODE_YELLOW_HAND);
	const auto yellowWall = ExpertPvp::makeFieldContext(3, PVP_MODE_YELLOW_HAND, true, ITEM_MAGICWALL, true);
	const auto whiteWall = ExpertPvp::makeFieldContext(3, PVP_MODE_WHITE_HAND, true, ITEM_WILDGROWTH, true);
	const auto doveWall = ExpertPvp::makeFieldContext(3, PVP_MODE_DOVE, true, ITEM_MAGICWALL, true);
	pvp.untrackPlayer(owner);
	ASSERT_TRUE(pvp.tryHarm(attacker, victim, PvpSource::Direct));
	ASSERT_EQ(SKULL_WHITE, attacker->getSkull());

	// The unmarked victim passes the yellow-hand wall, and nothing is recorded.
	EXPECT_FALSE(pvp.tryWallStep(yellowWall, victim));
	EXPECT_FALSE(pvp.hasAttacked(3, 2));
	// White hand and dove do not block a skulled player who attacked none of the owner's allies.
	EXPECT_FALSE(pvp.wallBlocks(whiteWall, attacker));
	EXPECT_FALSE(pvp.wallBlocks(doveWall, attacker));
	// The yellow-hand wall would open a new fight, so it looks open until the fight exists.
	EXPECT_FALSE(pvp.fieldLooksActive(yellowWall, attacker));

	// R-60 for walls: the skulled attacker is refused, and the owner opens the fight and gets a PZ block.
	EXPECT_TRUE(pvp.tryWallStep(yellowWall, attacker));
	EXPECT_TRUE(pvp.hasAttacked(3, 1));
	EXPECT_TRUE(pvp.isPzBlocked(3));
	EXPECT_TRUE(pvp.isLogoutBlocked(3));
	EXPECT_TRUE(pvp.fieldLooksActive(yellowWall, attacker));

	// The victim, who has no fight with the owner, still passes.
	EXPECT_FALSE(pvp.wallBlocks(yellowWall, victim));
	EXPECT_FALSE(pvp.fieldLooksActive(yellowWall, victim));
	// R-60b: the mode only opens the fight. Now every wall of the owner blocks the attacker and looks active.
	EXPECT_TRUE(pvp.wallBlocks(whiteWall, attacker));
	EXPECT_TRUE(pvp.wallBlocks(doveWall, attacker));
	EXPECT_TRUE(pvp.fieldLooksActive(doveWall, attacker));
	EXPECT_TRUE(pvp.tryWallStep(doveWall, attacker));
}

TEST_F(PvpServiceTest, FieldOfAnyModeHurtsOnceTheFightIsOpen) {
	// C made a dove poison field before any fight. It skips A until A and C fight, then it hurts A.
	const auto attacker = addPlayer(1, PVP_MODE_RED_FIST);
	const auto owner = addPlayer(3, PVP_MODE_DOVE);
	const auto doveBomb = ExpertPvp::makeFieldContext(3, PVP_MODE_DOVE, true, ITEM_POISONFIELD_PVP, true);
	pvp.untrackPlayer(owner);

	EXPECT_EQ(PvpFieldHit::Ignored, pvp.stepInField(doveBomb, attacker));
	ASSERT_TRUE(pvp.tryHarm(attacker, owner, PvpSource::Direct));
	EXPECT_EQ(PvpFieldHit::Damaged, pvp.stepInField(doveBomb, attacker));
	EXPECT_TRUE(pvp.fieldLooksActive(doveBomb, attacker));
}

TEST_F(PvpServiceTest, TakesOnlyTheDeadOwnersPlacedFields) {
	// R-87a: at death the owner's walls and fields still on the map are removed, nothing else.
	const auto tile = std::make_shared<DynamicTile>(Position(100, 100, 7));
	const auto wall = std::make_shared<Item>(ITEM_MAGICWALL_SAFE, 1);
	const auto field = std::make_shared<Item>(ITEM_FIREFIELD_PVP_FULL, 1);
	const auto gone = std::make_shared<Item>(ITEM_POISONFIELD_PVP, 1); // already removed from the map
	auto decayed = std::make_shared<Item>(ITEM_ENERGYFIELD_PVP, 1);
	const auto othersField = std::make_shared<Item>(ITEM_FIREFIELD_PVP_FULL, 1);
	for (const auto &item : { wall, field, decayed, othersField }) {
		item->setParent(tile);
	}
	pvp.trackField(1, wall);
	pvp.trackField(1, field);
	pvp.trackField(1, gone);
	pvp.trackField(1, decayed);
	pvp.trackField(2, othersField);
	decayed.reset();

	const auto taken = pvp.takeFields(1);
	ASSERT_EQ(2U, taken.size());
	EXPECT_EQ(wall, taken[0]);
	EXPECT_EQ(field, taken[1]);
	EXPECT_TRUE(pvp.takeFields(1).empty());
	EXPECT_EQ(1U, pvp.takeFields(2).size());
}

TEST_F(PvpServiceTest, LeavingRedFistKeepsSecureOff) {
	const auto player = addPlayer(1, PVP_MODE_RED_FIST);

	pvp.requestTactics(player, PVP_MODE_WHITE_HAND, true);
	EXPECT_EQ(PVP_MODE_WHITE_HAND, player->getPvpMode());
	EXPECT_FALSE(player->hasSecureMode()); // R-51

	pvp.requestTactics(player, PVP_MODE_WHITE_HAND, true);
	EXPECT_TRUE(player->hasSecureMode());
}

TEST_F(PvpServiceTest, FieldCastGivesPzBlockOnlyInRedFist) {
	const auto dove = addPlayer(1, PVP_MODE_DOVE);
	pvp.castField(dove);
	EXPECT_FALSE(pvp.isPzBlocked(1)); // R-14, T-30

	const auto redFist = addPlayer(2, PVP_MODE_RED_FIST);
	pvp.castField(redFist);
	EXPECT_TRUE(pvp.isPzBlocked(2));
	EXPECT_FALSE(pvp.isLogoutBlocked(2));
}

TEST_F(PvpServiceTest, BlackSkullCannotKeepRedFist) {
	const auto player = addPlayer(1, PVP_MODE_RED_FIST);
	player->setSkull(SKULL_BLACK);

	pvp.requestTactics(player, PVP_MODE_RED_FIST, false);
	EXPECT_EQ(PVP_MODE_YELLOW_HAND, player->getPvpMode());
	EXPECT_TRUE(player->hasSecureMode());
}
