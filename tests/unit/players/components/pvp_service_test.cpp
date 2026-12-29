/**
 * Canary - A free and open-source MMORPG server emulator
 * Copyright (c) 2019-present OpenTibiaBR <opentibiabr@outlook.com>
 * Repository: https://github.com/opentibiabr/canary
 * License: https://github.com/opentibiabr/canary/blob/main/LICENSE
 * Contributors: https://github.com/opentibiabr/canary/graphs/contributors
 * Website: https://docs.opentibiabr.com/
 */

#include "creatures/players/components/pvp/pvp_service.hpp"

#include "creatures/monsters/monster.hpp"
#include "creatures/monsters/monsters.hpp"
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

TEST_F(PvpServiceTest, OwnerMayAttackOwnSummonButNotOwnFamiliar) {
	// R-69. Players and summons have no map tile, like the other tests here.
	const auto owner = addPlayer(1, PVP_MODE_DOVE);
	const auto other = addPlayer(2, PVP_MODE_WHITE_HAND);
	const auto makeSummon = [&](bool familiar) {
		auto type = std::make_shared<MonsterType>(familiar ? "test familiar" : "test summon");
		type->info.isFamiliar = familiar;
		auto summon = std::make_shared<Monster>(type);
		summon->setMaster(owner);
		return summon;
	};
	const auto summon = makeSummon(false);
	const auto familiar = makeSummon(true);

	// Dove with secure on: the owner may still hit their summon, by any means, and nothing is recorded.
	for (const auto source : { PvpSource::Direct, PvpSource::Area, PvpSource::Chain }) {
		EXPECT_EQ(RETURNVALUE_NOERROR, pvp.canHarm(owner, summon, source));
		EXPECT_NE(RETURNVALUE_NOERROR, pvp.canHarm(owner, familiar, source));
	}
	EXPECT_TRUE(pvp.tryHarm(owner, summon, PvpSource::Direct));
	EXPECT_FALSE(pvp.isLogoutBlocked(1));
	const auto ownField = ExpertPvp::makeFieldContext(1, PVP_MODE_DOVE, true, ITEM_FIREFIELD_PVP_FULL, true);
	EXPECT_EQ(PvpFieldHit::Damaged, pvp.stepInField(ownField, summon));
	EXPECT_EQ(PvpFieldHit::Ignored, pvp.stepInField(ownField, familiar));

	// Another player: a summon or familiar is attacked exactly when its owner may be.
	for (const auto &target : { std::shared_ptr<Creature>(summon), std::shared_ptr<Creature>(familiar) }) {
		EXPECT_EQ(RETURNVALUE_TURNSECUREMODETOATTACKUNMARKEDPLAYERS, pvp.canHarm(other, target, PvpSource::Direct));
	}
	pvp.requestTactics(other, PVP_MODE_WHITE_HAND, false);
	EXPECT_TRUE(pvp.tryHarm(other, familiar, PvpSource::Direct));
	EXPECT_TRUE(pvp.hasAttacked(2, 1));
	// With the fight open on the owner, secure back on still allows both.
	pvp.requestTactics(other, PVP_MODE_WHITE_HAND, true);
	EXPECT_EQ(RETURNVALUE_NOERROR, pvp.canHarm(other, summon, PvpSource::Direct));
	EXPECT_EQ(RETURNVALUE_NOERROR, pvp.canHarm(other, familiar, PvpSource::Direct));
}

TEST_F(PvpServiceTest, CuttingAWildGrowthAttacksItsOwner) {
	// R-89. The players have no map tile, like the other tests here.
	const auto owner = addPlayer(1, PVP_MODE_DOVE);
	const auto cutter = addPlayer(2, PVP_MODE_WHITE_HAND);
	const auto staff = addPlayer(3, PVP_MODE_DOVE, true);
	const auto wall = ExpertPvp::makeFieldContext(1, PVP_MODE_DOVE, true, ITEM_WILDGROWTH_SAFE, true);
	ASSERT_TRUE(ExpertPvp::isOwnedWall(wall));

	// Own, staff and map walls: always, and nothing is recorded.
	EXPECT_EQ(RETURNVALUE_NOERROR, pvp.tryCutWall(wall, owner));
	EXPECT_EQ(RETURNVALUE_NOERROR, pvp.tryCutWall(wall, staff));
	EXPECT_EQ(RETURNVALUE_NOERROR, pvp.tryCutWall(ExpertFieldContext {}, cutter));
	EXPECT_FALSE(pvp.isLogoutBlocked(1));
	EXPECT_FALSE(pvp.isLogoutBlocked(3));

	// Secure on, and white hand does not allow attacking the unmarked owner: refused, nothing recorded.
	EXPECT_EQ(RETURNVALUE_TURNSECUREMODETOATTACKUNMARKEDPLAYERS, pvp.tryCutWall(wall, cutter));
	EXPECT_FALSE(pvp.hasAttacked(2, 1));

	// Secure off: cutting opens the fight like a direct attack, with a white skull.
	pvp.requestTactics(cutter, PVP_MODE_WHITE_HAND, false);
	EXPECT_EQ(RETURNVALUE_NOERROR, pvp.tryCutWall(wall, cutter));
	EXPECT_TRUE(pvp.hasAttacked(2, 1));
	EXPECT_EQ(SKULL_WHITE, cutter->getSkull());

	// Back on secure, the open fight still lets the cutter cut the owner's walls.
	pvp.requestTactics(cutter, PVP_MODE_DOVE, true);
	EXPECT_EQ(RETURNVALUE_NOERROR, pvp.tryCutWall(wall, cutter));
}

TEST_F(PvpServiceTest, OwnersOpponentMayCutTheWallInAnyMode) {
	const auto owner = addPlayer(1, PVP_MODE_RED_FIST);
	const auto victim = addPlayer(2, PVP_MODE_DOVE);
	const auto wall = ExpertPvp::makeFieldContext(1, PVP_MODE_RED_FIST, false, ITEM_WILDGROWTH_SAFE, true);

	EXPECT_EQ(RETURNVALUE_TURNSECUREMODETOATTACKUNMARKEDPLAYERS, pvp.tryCutWall(wall, victim));
	ASSERT_TRUE(pvp.tryHarm(owner, victim, PvpSource::Direct));
	// The owner attacked the victim: the victim, even in dove with secure on, may cut back, justified.
	EXPECT_EQ(RETURNVALUE_NOERROR, pvp.tryCutWall(wall, victim));
	EXPECT_EQ(SKULL_NONE, victim->getSkull());
	EXPECT_FALSE(pvp.isPzBlocked(2));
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

// R-88: players on magic walls can be attacked, walls stack, and items lie under them.
// The item types are set up here and put back after each test.
class MagicWallTileTest : public ::testing::Test {
protected:
	static constexpr uint16_t groundId = 65020;
	static constexpr uint16_t blockerId = 65021; // a solid, projectile-blocking item that is not a wall
	static constexpr uint16_t coinId = 65022;

	void SetUp() override {
		auto &items = Item::items.getItems();
		originalSize = items.size();
		if (items.size() <= blockerId + 2U) {
			items.resize(blockerId + 2U);
		}
		for (const uint16_t id : { static_cast<uint16_t>(ITEM_MAGICWALL), static_cast<uint16_t>(ITEM_MAGICWALL_SAFE), groundId, blockerId, coinId }) {
			saved.emplace_back(id, std::move(items[id]));
			items[id] = ItemType {};
			items[id].id = id;
		}
		for (const uint16_t id : { static_cast<uint16_t>(ITEM_MAGICWALL), static_cast<uint16_t>(ITEM_MAGICWALL_SAFE) }) {
			items[id].type = ITEM_TYPE_MAGICFIELD;
			items[id].blockSolid = true;
			items[id].blockProjectile = true;
		}
		items[groundId].group = ITEM_GROUP_GROUND;
		items[blockerId].blockSolid = true;
		items[blockerId].blockProjectile = true;
		items[coinId].movable = true;
		items[coinId].pickupable = true;
	}

	void TearDown() override {
		auto &items = Item::items.getItems();
		for (auto &[id, type] : saved) {
			items[id] = std::move(type);
		}
		items.resize(originalSize);
	}

	static std::shared_ptr<Tile> makeTile() {
		auto tile = std::make_shared<DynamicTile>(Position(100, 100, 7));
		tile->internalAddThing(Item::CreateItem(groundId));
		return tile;
	}

	static std::shared_ptr<Item> makeWall(uint32_t ownerGuid) {
		auto wall = Item::CreateItem(ITEM_MAGICWALL_SAFE);
		wall->setCustomAttribute("expertPvpOwnerGuid", static_cast<int64_t>(ownerGuid));
		return wall;
	}

	static std::shared_ptr<Player> makePlayer(uint32_t guid) {
		auto player = std::make_shared<Player>();
		player->setGUID(guid);
		return player;
	}

	size_t originalSize = 0;
	std::vector<std::pair<uint16_t, ItemType>> saved;
};

TEST_F(MagicWallTileTest, ACreatureOnAMagicWallCanBeAttacked) {
	const auto tile = makeTile();
	EXPECT_FALSE(tile->blocksProjectilesOnlyByMagicWalls()); // nothing blocks

	tile->internalAddThing(makeWall(1));
	EXPECT_TRUE(tile->hasProperty(CONST_PROP_BLOCKPROJECTILE));
	EXPECT_TRUE(tile->blocksProjectilesOnlyByMagicWalls());

	tile->internalAddThing(Item::CreateItem(blockerId));
	EXPECT_FALSE(tile->blocksProjectilesOnlyByMagicWalls()); // something else blocks too
}

TEST_F(MagicWallTileTest, AWallStacksOnlyOnOtherPlayersWalls) {
	const auto tile = makeTile();
	const auto caster = makePlayer(1);
	EXPECT_FALSE(tile->canStackMagicWall(caster)); // no wall: the usual rules apply

	tile->internalAddThing(makeWall(2));
	EXPECT_TRUE(tile->canStackMagicWall(caster));
	EXPECT_FALSE(tile->canStackMagicWall(makePlayer(2))); // the owner's own wall

	tile->internalAddThing(makeWall(3));
	EXPECT_TRUE(tile->canStackMagicWall(caster));

	tile->internalAddThing(makeWall(1));
	EXPECT_FALSE(tile->canStackMagicWall(caster)); // one of the walls is already the caster's

	const auto blocked = makeTile();
	blocked->internalAddThing(makeWall(2));
	blocked->internalAddThing(Item::CreateItem(blockerId));
	EXPECT_FALSE(blocked->canStackMagicWall(caster)); // a non-wall blocks the tile
}

TEST_F(MagicWallTileTest, NewWallGoesOnTopAndItemsUnderTheWalls) {
	const auto tile = makeTile();
	const auto first = makeWall(1);
	const auto second = makeWall(2);
	const auto coin = Item::CreateItem(coinId);
	const auto blocker = Item::CreateItem(blockerId);

	tile->addThing(first);
	EXPECT_EQ(RETURNVALUE_NOERROR, tile->queryAdd(0, coin, 1, 0, nullptr));
	EXPECT_NE(RETURNVALUE_NOERROR, tile->queryAdd(0, blocker, 1, 0, nullptr));

	tile->addThing(second); // stacks: the first wall is not replaced
	tile->addThing(coin);

	const auto* items = tile->getItemList();
	ASSERT_NE(nullptr, items);
	ASSERT_EQ(3U, items->getDownItemCount());
	EXPECT_EQ(second, items->at(0)); // the newest wall is on top
	EXPECT_EQ(first, items->at(1));
	EXPECT_EQ(coin, items->at(2)); // the coin lies under both walls
	EXPECT_EQ(second, tile->getTopDownItem()); // so it cannot be picked from the map
	EXPECT_TRUE(tile->hasMagicWall());
}
