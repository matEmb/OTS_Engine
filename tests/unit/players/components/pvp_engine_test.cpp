/**
 * Canary - A free and open-source MMORPG server emulator
 * Copyright (c) 2019-present OpenTibiaBR <opentibiabr@outlook.com>
 * Repository: https://github.com/opentibiabr/canary
 * License: https://github.com/opentibiabr/canary/blob/main/LICENSE
 * Contributors: https://github.com/opentibiabr/canary/graphs/contributors
 * Website: https://docs.opentibiabr.com/
 */

#include "creatures/players/components/pvp/pvp_engine.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <map>
#include <numeric>
#include <set>

// One test per scenario of SPEC.md and scenarios.yaml, named after its ID (T-01 becomes T01_...,
// because test names cannot contain '-'). A scenario with `depends_on` replays the scenario it
// continues through the helpers below, so every test can run alone. The clock is injected; no test
// waits in real time.

namespace {
	constexpr uint32_t A = 1;
	constexpr uint32_t B = 2;
	constexpr uint32_t C = 3;
	constexpr uint32_t D = 4;
	constexpr uint32_t E = 5;
	constexpr uint32_t F = 6;

	constexpr int64_t second = 1000;
	constexpr int64_t minute = 60 * second;
	constexpr int64_t day = 24 * 60 * minute;

	class FakeView final : public PvpView {
	public:
		bool sameParty(uint32_t first, uint32_t second) const override {
			return same(party, first, second);
		}
		bool sameGuild(uint32_t first, uint32_t second) const override {
			return same(guild, first, second);
		}
		bool atWar(uint32_t first, uint32_t second) const override {
			const auto a = guild.find(first);
			const auto b = guild.find(second);
			return a != guild.end() && b != guild.end() && wars.contains(std::minmax(a->second, b->second));
		}
		bool guildInActiveWar(uint32_t player) const override {
			const auto it = guild.find(player);
			return it != guild.end() && std::ranges::any_of(wars, [&](const auto &war) {
					   return war.first == it->second || war.second == it->second;
				   });
		}
		bool inProtectionZone(uint32_t player) const override {
			return protectionZone.contains(player);
		}
		Skulls_t persistentSkull(uint32_t player) const override {
			const auto it = skulls.find(player);
			return it != skulls.end() ? it->second : SKULL_NONE;
		}
		std::vector<Kill>* kills(uint32_t player) const override {
			return &records[player];
		}

		std::map<uint32_t, int> party;
		std::map<uint32_t, int> guild;
		std::set<std::pair<int, int>> wars;
		std::set<uint32_t> protectionZone;
		std::map<uint32_t, Skulls_t> skulls;
		mutable std::map<uint32_t, std::vector<Kill>> records;

	private:
		static bool same(const std::map<uint32_t, int> &groups, uint32_t first, uint32_t second) {
			const auto a = groups.find(first);
			const auto b = groups.find(second);
			return a != groups.end() && b != groups.end() && a->second == b->second;
		}
	};

	// Baseline of scenarios.yaml: Open PvP, everyone unmarked, outside any PZ, past login protection,
	// white hand with secure on, each player alone in party and guild, supportRule SAME_SIDE.
	class PvpScenarioTest : public ::testing::Test {
	protected:
		PvpTactics &tactics(uint32_t player) {
			return m_tactics.try_emplace(player, PvpTactics { PVP_MODE_WHITE_HAND, true }).first->second;
		}

		void select(uint32_t player, PvpMode_t mode) {
			auto &current = tactics(player);
			current = engine.resolveTactics(current, mode, current.secure, view.persistentSkull(player));
		}

		void setSecure(uint32_t player, bool secure) {
			auto &current = tactics(player);
			current = engine.resolveTactics(current, current.mode, secure, view.persistentSkull(player));
		}

		PvpAction action(uint32_t attacker, uint32_t victim, PvpSource source = PvpSource::Direct) {
			return { attacker, victim, source, tactics(attacker).mode, tactics(attacker).secure };
		}

		PvpDecision hit(uint32_t attacker, uint32_t victim, uint32_t damage = 100) {
			const auto decision = engine.tryHarm(action(attacker, victim), now);
			if (decision.result == PvpResult::Ok) {
				engine.recordDamage(attacker, victim, damage, now);
			}
			return decision;
		}

		std::vector<PvpDecision> area(uint32_t caster, const std::vector<uint32_t> &victims) {
			return engine.tryHarmArea(action(caster, 0, PvpSource::Area), victims, now);
		}

		PvpDecision walkInto(uint32_t mover, uint32_t blocker) {
			return engine.tryHarm(action(blocker, mover, PvpSource::Block), now);
		}

		void advance(int64_t ms) {
			now += ms;
			engine.sweep(now);
		}

		// Applies a death the way the server does: shares, skulls, then removal of the edges.
		PvpDeathResult kill(uint32_t victim) {
			auto result = engine.judgeDeath(victim, now);
			for (const auto &share : result.shares) {
				view.records[share.player].emplace_back(victim, now / second, true, share.weight);
				view.skulls[share.player] = PvpKills::skullAfterKill(view.records[share.player], view.persistentSkull(share.player), now, engine.getRules());
			}
			engine.clearPlayer(victim);
			return result;
		}

		double shareOf(const PvpDeathResult &result, uint32_t player) const {
			const auto it = std::ranges::find(result.shares, player, &PvpKillShare::player);
			return it != result.shares.end() ? it->weight : 0.0;
		}

		void addKills(uint32_t killer, int count) {
			for (int i = 0; i < count; ++i) {
				view.records[killer].emplace_back(100 + i, now / second - 60, true);
			}
		}

		bool nothingRecordedFor(uint32_t player) const {
			return !engine.inAggression(player, now) && !engine.isLogoutBlocked(player, now) && !engine.isPzBlocked(player, now) && engine.globalSkull(player, now) == SKULL_NONE;
		}

		// F attacks C in red fist and is white-skulled.
		void whiteSkullF() {
			select(F, PVP_MODE_RED_FIST);
			ASSERT_EQ(PvpResult::Ok, hit(F, C).result);
			ASSERT_EQ(SKULL_WHITE, engine.globalSkull(F, now));
		}

		void playT01() {
			select(A, PVP_MODE_RED_FIST);
			ASSERT_EQ(PvpResult::Ok, walkInto(B, A).result);
		}

		void playT07() {
			playT01();
			now += second;
			ASSERT_EQ(PvpResult::Ok, hit(B, A).result);
		}

		void playT33() {
			select(A, PVP_MODE_RED_FIST);
			ASSERT_EQ(PvpResult::Ok, hit(A, B).result);
			ASSERT_DOUBLE_EQ(1.0, shareOf(kill(B), A));
		}

		void playT34() {
			playT33();
			advance(15 * minute);
			ASSERT_EQ(SKULL_NONE, engine.globalSkull(A, now));
			select(B, PVP_MODE_YELLOW_HAND);
			ASSERT_EQ(PvpResult::Ok, hit(B, A).result);
		}

		void playT56() {
			setSecure(A, false);
			ASSERT_EQ(PvpResult::Ok, hit(A, B).result);
		}

		FakeView view;
		PvpEngine engine { view };
		int64_t now = 2000 * day;

	private:
		std::map<uint32_t, PvpTactics> m_tactics;
	};
}

// 1. Red fist block and helping (base case)

TEST_F(PvpScenarioTest, T01_RedFistBlockOpensAggression) {
	select(A, PVP_MODE_RED_FIST);
	const auto decision = walkInto(B, A);

	EXPECT_EQ(PvpResult::Ok, decision.result);
	EXPECT_FALSE(decision.justified);
	EXPECT_TRUE(engine.hasLiveEdge(A, B, now));
	EXPECT_FALSE(engine.hasLiveEdge(B, A, now));
	EXPECT_EQ(SKULL_WHITE, engine.globalSkull(A, now));
	EXPECT_TRUE(engine.isPzBlocked(A, now + minute - 1));
	EXPECT_FALSE(engine.isPzBlocked(A, now + minute));
	EXPECT_FALSE(engine.isPzBlocked(B, now));
	EXPECT_EQ(minute, engine.logoutBlockRemaining(A, now));
	EXPECT_EQ(minute, engine.logoutBlockRemaining(B, now));
	for (const auto viewer : { A, B }) {
		EXPECT_EQ(PvpFrame::Yellow, engine.viewerFrame(viewer, A, now));
		EXPECT_EQ(PvpFrame::Yellow, engine.viewerFrame(viewer, B, now));
	}
	for (const auto viewer : { C, D, E, F }) {
		EXPECT_EQ(PvpFrame::Brown, engine.viewerFrame(viewer, A, now));
		EXPECT_EQ(PvpFrame::Brown, engine.viewerFrame(viewer, B, now));
	}
}

TEST_F(PvpScenarioTest, T02_OutsiderCannotHeal) {
	playT01();

	EXPECT_FALSE(engine.trySupport(C, A, tactics(C).mode, now));
	EXPECT_FALSE(engine.isLogoutBlocked(C, now));
	EXPECT_EQ(PvpFrame::None, engine.viewerFrame(A, C, now));
}

TEST_F(PvpScenarioTest, T03_SameSideCanHeal) {
	playT01();
	select(D, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(D, B).result);
	ASSERT_EQ(SKULL_WHITE, engine.globalSkull(D, now));
	now += 30 * second;

	EXPECT_TRUE(engine.trySupport(D, A, tactics(D).mode, now));
	EXPECT_EQ(minute, engine.logoutBlockRemaining(D, now));
	EXPECT_FALSE(engine.hasLiveEdge(D, A, now));
	EXPECT_FALSE(engine.hasLiveEdge(A, D, now));
	EXPECT_EQ(PvpFrame::Yellow, engine.viewerFrame(A, D, now)); // R-71
}

TEST_F(PvpScenarioTest, T04_SupportRuleDecidesForFighterOfAnotherSituation) {
	playT01();
	select(E, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(E, F).result);
	select(E, PVP_MODE_WHITE_HAND); // red fist may help anyone (R-70a)

	EXPECT_FALSE(engine.canSupport(E, A, tactics(E).mode, now));
	auto rules = engine.getRules();
	rules.supportRule = PvpSupportRule::AnyAggression;
	engine.setRules(rules);
	EXPECT_TRUE(engine.canSupport(E, A, tactics(E).mode, now));
	EXPECT_FALSE(engine.canSupport(C, A, tactics(C).mode, now));
	rules.supportRule = PvpSupportRule::Retail;
	engine.setRules(rules);
	EXPECT_TRUE(engine.canSupport(E, A, tactics(E).mode, now));
	EXPECT_TRUE(engine.canSupport(C, A, tactics(C).mode, now));
}

TEST_F(PvpScenarioTest, T05_WhiteHandCannotJoinAgainstUnmarkedPlayer) {
	playT01();
	view.party = { { A, 1 }, { C, 1 } };

	EXPECT_FALSE(engine.tryJoin(C, A, tactics(C), now));
	EXPECT_TRUE(nothingRecordedFor(C));
}

TEST_F(PvpScenarioTest, T06_SecureOffJoinCountsAsAttackAndAllowsHealing) {
	playT01();
	view.party = { { A, 1 }, { C, 1 } };
	ASSERT_FALSE(engine.tryJoin(C, A, tactics(C), now));
	setSecure(C, false);
	ASSERT_EQ(PVP_MODE_WHITE_HAND, tactics(C).mode);

	EXPECT_TRUE(engine.tryJoin(C, A, tactics(C), now));
	EXPECT_TRUE(engine.hasLiveEdge(C, B, now));
	EXPECT_EQ(SKULL_WHITE, engine.globalSkull(C, now));
	EXPECT_TRUE(engine.isPzBlocked(C, now));
	EXPECT_TRUE(engine.trySupport(C, A, tactics(C).mode, now));
}

TEST_F(PvpScenarioTest, R70a_WhiteHandHealsATeammateInAFightWithoutJoining) {
	view.party = { { B, 1 }, { C, 1 } };
	select(A, PVP_MODE_RED_FIST);
	// A opens a fight on B without damage: being in the fight is enough.
	ASSERT_EQ(PvpResult::Ok, engine.tryHarm(action(A, B), now).result);

	EXPECT_FALSE(engine.canSupport(C, B, PVP_MODE_DOVE, now));
	EXPECT_TRUE(engine.trySupport(C, B, PVP_MODE_WHITE_HAND, now));
	EXPECT_FALSE(engine.hasLiveEdge(C, A, now)); // healing joins nobody in white hand
	EXPECT_FALSE(engine.isPzBlocked(C, now));
	EXPECT_EQ(SKULL_NONE, engine.globalSkull(C, now));
	EXPECT_TRUE(engine.isLogoutBlocked(C, now));
	// A stranger may not heal B in white hand.
	EXPECT_FALSE(engine.canSupport(E, B, PVP_MODE_WHITE_HAND, now));
}

TEST_F(PvpScenarioTest, R70a_WhiteHandHealsABlockedTeammate) {
	view.party = { { B, 1 }, { C, 1 } };
	select(A, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, walkInto(B, A).result); // A blocks B

	EXPECT_TRUE(engine.canSupport(C, B, PVP_MODE_WHITE_HAND, now));
}

TEST_F(PvpScenarioTest, R70a_WhiteHandHealsAnUnmarkedTeammateWhoAttacked) {
	view.party = { { B, 1 }, { C, 1 } };
	select(A, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(A, F).result); // A is skulled
	select(B, PVP_MODE_YELLOW_HAND);
	ASSERT_EQ(PvpResult::Ok, hit(B, A).result); // justified: B stays unmarked, and nobody attacks B
	ASSERT_EQ(SKULL_NONE, engine.globalSkull(B, now));
	ASSERT_TRUE(engine.isPzBlocked(B, now));

	EXPECT_TRUE(engine.trySupport(C, B, PVP_MODE_WHITE_HAND, now));
	EXPECT_FALSE(engine.hasLiveEdge(C, A, now));
	EXPECT_TRUE(engine.isPzBlocked(C, now)); // R-71: B is PZ-blocked
}

TEST_F(PvpScenarioTest, R70a_YellowHandHealJoinsAgainstTheAttackers) {
	view.party = { { B, 1 }, { C, 1 } };
	select(A, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, engine.tryHarm(action(A, B), now).result); // no damage yet
	ASSERT_EQ(SKULL_WHITE, engine.globalSkull(A, now));

	EXPECT_TRUE(engine.trySupport(C, B, PVP_MODE_YELLOW_HAND, now));
	EXPECT_TRUE(engine.hasLiveEdge(C, A, now)); // C entered the fight against A
	EXPECT_EQ(SKULL_YELLOW, engine.viewerSkull(A, C, now)); // A sees C yellow
	EXPECT_EQ(SKULL_NONE, engine.globalSkull(C, now));
	EXPECT_FALSE(engine.isPzBlocked(C, now)); // B is not PZ-blocked: C only defends
	EXPECT_TRUE(engine.sameSituation(C, B, now));
}

TEST_F(PvpScenarioTest, R70a_HealingAPzBlockedPlayerGivesPzBlock) {
	view.party = { { A, 1 }, { C, 1 } };
	select(A, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result); // A is white-skulled and PZ-blocked

	// White hand never helps a skulled ally; yellow hand and red fist do, and take a PZ block.
	EXPECT_FALSE(engine.canSupport(C, A, PVP_MODE_WHITE_HAND, now));
	EXPECT_TRUE(engine.trySupport(C, A, PVP_MODE_YELLOW_HAND, now));
	EXPECT_TRUE(engine.isPzBlocked(C, now));
	EXPECT_FALSE(engine.hasLiveEdge(C, B, now)); // no fight with the victim, so no skull
	EXPECT_EQ(SKULL_NONE, engine.globalSkull(C, now));

	// Yellow hand heals a skulled stranger too; if A then kills unjustly, the helper takes an assist share.
	EXPECT_TRUE(engine.trySupport(D, A, PVP_MODE_YELLOW_HAND, now));
	EXPECT_DOUBLE_EQ(engine.getRules().assistWeight, shareOf(kill(B), D));
}

TEST_F(PvpScenarioTest, R70a_RedFistHealsAnyone) {
	select(A, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);

	// B is an unmarked stranger in a fight: only red fist may help, without joining.
	EXPECT_FALSE(engine.canSupport(C, B, PVP_MODE_YELLOW_HAND, now));
	EXPECT_TRUE(engine.trySupport(C, B, PVP_MODE_RED_FIST, now));
	EXPECT_FALSE(engine.hasLiveEdge(C, A, now));
	EXPECT_FALSE(engine.isPzBlocked(C, now));
}

TEST_F(PvpScenarioTest, R70_PlayerMayHealTheirOwnOpponent) {
	select(A, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);
	const auto logoutBlock = engine.logoutBlockRemaining(A, now);
	advance(10 * second);

	// In any mode, A may heal B, whom A is attacking, and B may heal A. It records nothing.
	for (const auto mode : { PVP_MODE_DOVE, PVP_MODE_WHITE_HAND, PVP_MODE_YELLOW_HAND, PVP_MODE_RED_FIST }) {
		EXPECT_TRUE(engine.trySupport(A, B, mode, now));
		EXPECT_TRUE(engine.trySupport(B, A, mode, now));
	}
	EXPECT_EQ(logoutBlock - 10 * second, engine.logoutBlockRemaining(A, now));
}

TEST_F(PvpScenarioTest, R72_JoinOnlyAPartyOrGuildMembersFight) {
	select(B, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(B, C).result);
	view.party = { { C, 1 }, { D, 1 } };
	view.guild = { { C, 7 }, { F, 7 } };
	select(E, PVP_MODE_RED_FIST);

	// A stranger cannot join, even in red fist.
	EXPECT_FALSE(engine.tryJoin(E, C, tactics(E), now));
	EXPECT_TRUE(nothingRecordedFor(E));

	// White hand defends the party member: justified, no skull, no PZ block, and the same fight.
	EXPECT_TRUE(engine.tryJoin(D, C, tactics(D), now));
	EXPECT_TRUE(engine.hasLiveEdge(D, B, now));
	EXPECT_EQ(SKULL_NONE, engine.globalSkull(D, now));
	EXPECT_FALSE(engine.isPzBlocked(D, now));
	EXPECT_TRUE(engine.isLogoutBlocked(D, now));
	EXPECT_TRUE(engine.sameSituation(D, C, now));

	// A guild member may join too; dove only against players who attacked them directly.
	select(F, PVP_MODE_DOVE);
	EXPECT_FALSE(engine.tryJoin(F, C, tactics(F), now));
	select(F, PVP_MODE_WHITE_HAND);
	EXPECT_TRUE(engine.tryJoin(F, C, tactics(F), now));
}

TEST_F(PvpScenarioTest, T07_HittingBackGivesYellowSkullToAttackerOnly) {
	playT07();

	EXPECT_TRUE(engine.hasLiveEdge(B, A, now));
	EXPECT_EQ(SKULL_YELLOW, engine.viewerSkull(A, B, now));
	EXPECT_EQ(SKULL_NONE, engine.globalSkull(B, now));
	for (const auto viewer : { C, D, E, F }) {
		EXPECT_EQ(SKULL_NONE, engine.viewerSkull(viewer, B, now));
	}
	EXPECT_TRUE(engine.isLogoutBlocked(B, now));
	EXPECT_FALSE(engine.isPzBlocked(B, now));
}

TEST_F(PvpScenarioTest, T08_YellowSkullDoesNotExposeToThirdPlayers) {
	playT07();

	EXPECT_EQ(PvpResult::RefuseSecure, hit(E, B).result);
	EXPECT_FALSE(engine.isJustified(E, B, now));
	EXPECT_FALSE(engine.hasLiveEdge(E, B, now));
}

TEST_F(PvpScenarioTest, T09_OpenerStaysUnjustifiedAfterTheAnswer) {
	// A opened the fight by blocking B; B hit back. A's next hit on B is still unjustified (R-30).
	playT07();
	now += 10 * second;

	const auto decision = hit(A, B);
	EXPECT_EQ(PvpResult::Ok, decision.result);
	EXPECT_FALSE(decision.justified);
	EXPECT_TRUE(engine.isPzBlocked(A, now + minute - 1));
	EXPECT_TRUE(engine.hasWhiteSkull(A, now + minute - 1));
	EXPECT_TRUE(view.records[A].empty());
}

TEST_F(PvpScenarioTest, T10_EverythingEndsAfterSixtyQuietSeconds) {
	playT07();
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);
	advance(minute - 1);
	EXPECT_EQ(PvpFrame::Yellow, engine.viewerFrame(A, B, now));
	advance(1);

	for (const auto player : { A, B }) {
		EXPECT_FALSE(engine.inAggression(player, now));
		EXPECT_FALSE(engine.isLogoutBlocked(player, now));
		EXPECT_FALSE(engine.isPzBlocked(player, now));
		EXPECT_EQ(PvpFrame::None, engine.viewerFrame(C, player, now));
	}
	EXPECT_EQ(SKULL_NONE, engine.viewerSkull(A, B, now));
	EXPECT_EQ(SKULL_NONE, engine.globalSkull(A, now));
}

// 2. Mode eligibility

TEST_F(PvpScenarioTest, T11_DoveCannotTargetUnmarked) {
	select(A, PVP_MODE_DOVE);
	EXPECT_EQ(PvpResult::RefuseSecure, hit(A, B).result);
	EXPECT_TRUE(nothingRecordedFor(A));
}

TEST_F(PvpScenarioTest, T12_YellowHandMayAttackSkulledPlayer) {
	whiteSkullF();
	select(A, PVP_MODE_DOVE);
	EXPECT_EQ(PvpResult::RefuseSecure, hit(A, F).result);

	select(A, PVP_MODE_YELLOW_HAND);
	const auto decision = hit(A, F);
	EXPECT_EQ(PvpResult::Ok, decision.result);
	EXPECT_TRUE(decision.justified);
	EXPECT_TRUE(engine.isPzBlocked(A, now));
	EXPECT_EQ(SKULL_NONE, engine.globalSkull(A, now));
}

TEST_F(PvpScenarioTest, T13_DoveDefendsWithoutPzBlock) {
	select(B, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(B, A).result);
	ASSERT_EQ(SKULL_WHITE, engine.globalSkull(B, now));
	select(A, PVP_MODE_DOVE);

	const auto decision = hit(A, B);
	EXPECT_EQ(PvpResult::Ok, decision.result);
	EXPECT_TRUE(decision.justified);
	EXPECT_TRUE(engine.isLogoutBlocked(A, now));
	EXPECT_FALSE(engine.isPzBlocked(A, now));
	EXPECT_EQ(SKULL_NONE, engine.globalSkull(A, now));
}

TEST_F(PvpScenarioTest, T14_WhiteHandDefendsPartyMember) {
	view.party = { { A, 1 }, { C, 1 } };
	select(B, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(B, C).result);
	advance(2 * second);

	const auto white = hit(A, B);
	EXPECT_EQ(PvpResult::Ok, white.result);
	EXPECT_TRUE(white.justified);
	EXPECT_FALSE(engine.isPzBlocked(A, now));

	// Dove does not end the fight A opened (R-56): A may keep attacking B, but not open a new fight.
	select(A, PVP_MODE_DOVE);
	EXPECT_EQ(PvpResult::Ok, engine.evaluate(action(A, B), now).result);
	EXPECT_EQ(PvpResult::RefuseSecure, engine.evaluate(action(A, D), now).result);
}

TEST_F(PvpScenarioTest, T15_YellowHandAttacksRedSkull) {
	view.skulls[F] = SKULL_RED;
	select(A, PVP_MODE_YELLOW_HAND);

	const auto decision = hit(A, F);
	EXPECT_EQ(PvpResult::Ok, decision.result);
	EXPECT_TRUE(decision.justified);
	EXPECT_TRUE(engine.isPzBlocked(A, now));
}

TEST_F(PvpScenarioTest, T16_YellowHandAreaHitsNobodyOutsideItsFights) {
	view.party = { { A, 1 }, { C, 1 } };
	whiteSkullF();
	select(A, PVP_MODE_YELLOW_HAND);

	const auto decisions = area(A, { B, F, C });
	for (const auto &decision : decisions) {
		EXPECT_FALSE(decision.applies());
	}
	EXPECT_EQ(PvpResult::SkipMode, decisions[0].result);
	EXPECT_EQ(PvpResult::SkipMode, decisions[1].result);
	EXPECT_TRUE(nothingRecordedFor(A));
	EXPECT_FALSE(engine.inAggression(B, now));
}

TEST_F(PvpScenarioTest, T17_RedFistAreaOpensAggressionAndSparesParty) {
	view.party = { { A, 1 }, { C, 1 } };
	whiteSkullF();
	select(A, PVP_MODE_RED_FIST);

	const auto decisions = area(A, { B, F, C });
	EXPECT_EQ(PvpResult::Ok, decisions[0].result);
	EXPECT_FALSE(decisions[0].justified);
	EXPECT_EQ(PvpResult::Ok, decisions[1].result);
	EXPECT_TRUE(decisions[1].justified);
	EXPECT_FALSE(decisions[2].applies());
	EXPECT_TRUE(engine.hasLiveEdge(A, B, now));
	EXPECT_TRUE(engine.hasLiveEdge(A, F, now));
	EXPECT_FALSE(engine.hasLiveEdge(A, C, now));
	EXPECT_EQ(SKULL_WHITE, engine.globalSkull(A, now));
	EXPECT_TRUE(engine.isPzBlocked(A, now));
}

TEST_F(PvpScenarioTest, T18_RedFistForcesSecureOffAndLeavingKeepsItOff) {
	select(A, PVP_MODE_YELLOW_HAND);
	select(A, PVP_MODE_RED_FIST);
	EXPECT_EQ(PVP_MODE_RED_FIST, tactics(A).mode);
	EXPECT_FALSE(tactics(A).secure);

	select(A, PVP_MODE_YELLOW_HAND);
	EXPECT_EQ(PVP_MODE_YELLOW_HAND, tactics(A).mode);
	EXPECT_FALSE(tactics(A).secure);
	// The toggle works again outside red fist.
	setSecure(A, true);
	EXPECT_TRUE(tactics(A).secure);
}

TEST_F(PvpScenarioTest, T19_BlackSkullCannotUseRedFistOrAttackUnmarked) {
	view.skulls[E] = SKULL_BLACK;
	select(E, PVP_MODE_YELLOW_HAND);
	select(E, PVP_MODE_RED_FIST);

	EXPECT_EQ(PVP_MODE_YELLOW_HAND, tactics(E).mode);
	EXPECT_FALSE(hit(E, B).applies());
	EXPECT_EQ(SKULL_NONE, engine.viewerSkull(E, B, now));
	EXPECT_FALSE(engine.inAggression(B, now));
}

TEST_F(PvpScenarioTest, T20_TurningBlackForcesYellowHandWithSecureOn) {
	select(A, PVP_MODE_RED_FIST);
	view.skulls[A] = SKULL_RED;
	addKills(A, 5);
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);
	kill(B);
	ASSERT_EQ(SKULL_BLACK, view.skulls[A]);

	// The server asks for red fist again on the player's behalf (Player::addUnjustifiedKill).
	select(A, tactics(A).mode);
	EXPECT_EQ(PVP_MODE_YELLOW_HAND, tactics(A).mode);
	EXPECT_TRUE(tactics(A).secure);
}

// 3. Blocking

TEST_F(PvpScenarioTest, T21_DoveNeverBlocks) {
	select(A, PVP_MODE_DOVE);
	EXPECT_EQ(PvpResult::PassThrough, walkInto(B, A).result);
	EXPECT_TRUE(nothingRecordedFor(A));
	EXPECT_TRUE(nothingRecordedFor(B));

	// R-60b: the mode only opens a fight. Once B attacked A, dove A blocks B like any other mode.
	select(B, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(B, A).result);
	const auto decision = walkInto(B, A);
	EXPECT_EQ(PvpResult::Ok, decision.result);
	EXPECT_TRUE(decision.justified);
	EXPECT_TRUE(engine.hasLiveEdge(A, B, now));
	EXPECT_FALSE(engine.isPzBlocked(A, now));
	// Nobody outside that fight is blocked.
	EXPECT_EQ(PvpResult::PassThrough, walkInto(C, A).result);
}

TEST_F(PvpScenarioTest, R60b_OpenFightBlocksWhateverTheMode) {
	// White hand A, secure off, opens a fight with unmarked B. B never attacked A or A's allies, so the
	// mode table alone would let B pass; the open fight blocks B anyway.
	setSecure(A, false);
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);
	EXPECT_EQ(PvpResult::Ok, walkInto(B, A).result);

	// Switching to dove changes nothing while the fight lasts.
	select(A, PVP_MODE_DOVE);
	EXPECT_EQ(PvpResult::Ok, walkInto(B, A).result);

	// Once every edge has expired, dove lets B through again.
	advance(minute + second);
	EXPECT_EQ(PvpResult::PassThrough, walkInto(B, A).result);
}

TEST_F(PvpScenarioTest, R31_WhiteSkullAlwaysKeepsPzBlock) {
	// A attacks unmarked B; B hits back; A keeps hitting B, now justified. A's skull and PZ block last
	// together until 60 s after A's last fight action.
	setSecure(A, false);
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);
	advance(30 * second);
	ASSERT_EQ(PvpResult::Ok, hit(B, A).result);
	advance(20 * second);
	// A opened the fight: B hitting back does not make A's later hits justified.
	const auto lastHit = hit(A, B);
	ASSERT_EQ(PvpResult::Ok, lastHit.result);
	EXPECT_FALSE(lastHit.justified);
	EXPECT_TRUE(lastHit.pzBlock);

	advance(50 * second); // 100 s after the unjustified hit, 50 s after the last one
	EXPECT_EQ(SKULL_WHITE, engine.globalSkull(A, now));
	EXPECT_TRUE(engine.isPzBlocked(A, now));
	advance(10 * second + 1);
	EXPECT_EQ(SKULL_NONE, engine.globalSkull(A, now));
	EXPECT_FALSE(engine.isPzBlocked(A, now));
}

TEST_F(PvpScenarioTest, R30_TheOpenerStaysUnjustifiedUntilTheirEdgeExpires) {
	setSecure(A, false);
	ASSERT_FALSE(hit(A, B).justified);
	advance(10 * second);
	EXPECT_TRUE(hit(B, A).justified); // B defends
	advance(10 * second);
	EXPECT_FALSE(hit(A, B).justified); // A opened the fight

	// A stops; A's edge expires while B keeps attacking. Now B is the one attacking, and A may defend.
	for (int i = 0; i < 4; ++i) {
		advance(20 * second);
		ASSERT_EQ(PvpResult::Ok, hit(B, A).result);
	}
	ASSERT_FALSE(engine.hasLiveEdge(A, B, now));
	const auto defence = hit(A, B);
	EXPECT_TRUE(defence.justified);
	EXPECT_FALSE(defence.pzBlock);
}

TEST_F(PvpScenarioTest, R31_DefendingASkulledAllyStillPzBlocksTheWhiteSkull) {
	// F is already white-skulled when unmarked D attacks F. E, F's party member, defends F: that is
	// unjustified (F was marked), so E gets a white skull, and with it a PZ block.
	whiteSkullF();
	view.party[E] = 1;
	view.party[F] = 1;
	setSecure(D, false);
	ASSERT_EQ(PvpResult::Ok, hit(D, F).result);
	setSecure(E, false);
	const auto defence = hit(E, D);
	ASSERT_EQ(PvpResult::Ok, defence.result);
	ASSERT_FALSE(defence.justified);
	EXPECT_EQ(SKULL_WHITE, engine.globalSkull(E, now));
	EXPECT_TRUE(engine.isPzBlocked(E, now));
}

TEST_F(PvpScenarioTest, R59_OnlyOpponentsBlockEachOther) {
	// Checks without recording, so one refused step does not open a pair the next check reads.
	const auto blocks = [&](uint32_t mover, uint32_t blocker) {
		return engine.evaluate(action(blocker, mover, PvpSource::Block), now).result == PvpResult::Ok;
	};
	const auto expectOnly = [&](const std::set<std::pair<uint32_t, uint32_t>> &opponents) {
		for (const auto mover : { A, B, C, D }) {
			for (const auto blocker : { A, B, C, D }) {
				if (mover != blocker) {
					const bool opposed = opponents.contains(std::minmax(mover, blocker));
					EXPECT_EQ(opposed, blocks(mover, blocker)) << mover << " into " << blocker;
				}
			}
		}
	};

	// A (white hand, secure off) attacks B: only A and B block each other; C and D pass both.
	setSecure(A, false);
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);
	expectOnly({ { A, B } });

	// C and D (yellow hand) attack white-skulled A: each blocks A both ways, while B, C and D, on the
	// same side, pass each other.
	select(C, PVP_MODE_YELLOW_HAND);
	ASSERT_EQ(PvpResult::Ok, hit(C, A).result);
	expectOnly({ { A, B }, { A, C } });
	select(D, PVP_MODE_YELLOW_HAND);
	ASSERT_EQ(PvpResult::Ok, hit(D, A).result);
	expectOnly({ { A, B }, { A, C }, { A, D } });
}

TEST_F(PvpScenarioTest, R59_OneAttackerOfTwoVictimsIsBlockedByBoth) {
	const auto blocks = [&](uint32_t mover, uint32_t blocker) {
		return engine.evaluate(action(blocker, mover, PvpSource::Block), now).result == PvpResult::Ok;
	};
	setSecure(A, false);
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);
	ASSERT_EQ(PvpResult::Ok, hit(A, C).result);

	EXPECT_TRUE(blocks(A, B));
	EXPECT_TRUE(blocks(A, C));
	EXPECT_TRUE(blocks(B, A));
	EXPECT_TRUE(blocks(C, A));
	EXPECT_FALSE(blocks(B, C));
	EXPECT_FALSE(blocks(C, B));
}

TEST_F(PvpScenarioTest, R59_SeparateFightsDoNotBlockEachOther) {
	const auto blocks = [&](uint32_t mover, uint32_t blocker) {
		return engine.evaluate(action(blocker, mover, PvpSource::Block), now).result == PvpResult::Ok;
	};
	setSecure(A, false);
	setSecure(C, false);
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);
	ASSERT_EQ(PvpResult::Ok, hit(C, D).result);

	EXPECT_TRUE(blocks(A, B));
	EXPECT_TRUE(blocks(B, A));
	EXPECT_TRUE(blocks(C, D));
	EXPECT_TRUE(blocks(D, C));
	for (const auto first : { A, B }) {
		for (const auto second : { C, D }) {
			EXPECT_FALSE(blocks(first, second)) << first << " into " << second;
			EXPECT_FALSE(blocks(second, first)) << second << " into " << first;
		}
	}

	// The mode still blocks strangers on top: a red-fist C stops A even though they do not fight.
	select(C, PVP_MODE_RED_FIST);
	EXPECT_TRUE(blocks(A, C));
}

TEST_F(PvpScenarioTest, T22_WhiteHandBlocksPartyAttacker) {
	view.party = { { A, 1 }, { C, 1 } };
	select(B, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(B, C).result);

	const auto decision = walkInto(B, A);
	EXPECT_EQ(PvpResult::Ok, decision.result);
	EXPECT_TRUE(decision.justified);
	EXPECT_TRUE(engine.hasLiveEdge(A, B, now));
	EXPECT_FALSE(engine.isPzBlocked(A, now));
}

TEST_F(PvpScenarioTest, T23_YellowHandBlocksSkulled) {
	whiteSkullF();
	select(A, PVP_MODE_YELLOW_HAND);

	const auto decision = walkInto(F, A);
	EXPECT_EQ(PvpResult::Ok, decision.result);
	EXPECT_TRUE(decision.justified);
	EXPECT_TRUE(engine.hasLiveEdge(A, F, now));
	EXPECT_TRUE(engine.isPzBlocked(A, now));
}

TEST_F(PvpScenarioTest, T24_PartyMemberPassesThroughRedFist) {
	view.party = { { A, 1 }, { C, 1 } };
	select(A, PVP_MODE_RED_FIST);
	EXPECT_FALSE(walkInto(C, A).applies());

	// R-60: also while both fight the same opponent.
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);
	select(B, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(B, C).result);
	EXPECT_FALSE(walkInto(C, A).applies());
}

TEST_F(PvpScenarioTest, T25_HoldingWalkKeyKeepsEdgeAlive) {
	select(A, PVP_MODE_RED_FIST);
	for (int step = 0; step < 10; ++step) {
		EXPECT_EQ(PvpResult::Ok, walkInto(B, A).result);
		advance(second / 2);
	}

	EXPECT_TRUE(engine.hasLiveEdge(A, B, now + minute - second));
	EXPECT_TRUE(engine.hasWhiteSkull(A, now + minute - second));
}

TEST_F(PvpScenarioTest, T26_BlackSkullDoesNotBlockUnmarked) {
	view.skulls[E] = SKULL_BLACK;
	select(E, PVP_MODE_YELLOW_HAND);
	EXPECT_EQ(PvpResult::PassThrough, walkInto(B, E).result);
	EXPECT_FALSE(engine.inAggression(E, now));
}

// 4. Fields and summons

TEST_F(PvpScenarioTest, T27_FieldKeepsRedFistAfterOwnerSwitchesToDove) {
	select(A, PVP_MODE_RED_FIST);
	const auto field = action(A, B, PvpSource::Field); // R-65: snapshot at creation
	select(A, PVP_MODE_DOVE);

	const auto decision = engine.tryHarm(field, now);
	EXPECT_EQ(PvpResult::Ok, decision.result);
	EXPECT_FALSE(decision.justified);
	EXPECT_EQ(SKULL_WHITE, engine.globalSkull(A, now));
	EXPECT_TRUE(engine.isPzBlocked(A, now));
}

TEST_F(PvpScenarioTest, T28_DoveFieldHitsPlayerAlreadyFighting) {
	select(B, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(B, A).result);
	select(A, PVP_MODE_DOVE);
	const auto field = action(A, B, PvpSource::Field);

	const auto decision = engine.tryHarm(field, now);
	EXPECT_EQ(PvpResult::Ok, decision.result);
	EXPECT_TRUE(decision.justified);
	EXPECT_TRUE(engine.hasLiveEdge(A, B, now));
}

TEST_F(PvpScenarioTest, T29_FieldKillIsChargedToOfflineOwner) {
	playT56();
	const auto field = action(A, B, PvpSource::Field);
	engine.castField(A, field.mode, now);
	// A disconnects; the field acts on the stored snapshot.
	now += 30 * second;

	ASSERT_EQ(PvpResult::Ok, engine.tryHarm(field, now).result);
	engine.recordDamage(A, B, 100, now);
	EXPECT_DOUBLE_EQ(1.0, shareOf(kill(B), A));
	advance(15 * minute);
	EXPECT_EQ(SKULL_ORANGE, engine.viewerSkull(B, A, now));
}

TEST_F(PvpScenarioTest, T30_FieldCastGivesPzBlockOnlyInRedFist) {
	for (const auto mode : { PVP_MODE_DOVE, PVP_MODE_WHITE_HAND, PVP_MODE_YELLOW_HAND }) {
		engine.castField(A, mode, now);
		EXPECT_FALSE(engine.isPzBlocked(A, now)) << static_cast<int>(mode);
	}

	engine.castField(A, PVP_MODE_RED_FIST, now);
	EXPECT_TRUE(engine.isPzBlocked(A, now + minute - 1));
	EXPECT_FALSE(engine.isPzBlocked(A, now + minute));
	EXPECT_FALSE(engine.inAggression(A, now));
}

TEST_F(PvpScenarioTest, R14_FieldHitGivesPzBlockOnlyInRedFist) {
	// A (yellow hand) opens the pair with a justified hit on white-skulled F, so A gets a PZ block but no
	// white skull (a white skull would keep the PZ block, R-31). Then F walks into A's dove field.
	whiteSkullF();
	select(A, PVP_MODE_YELLOW_HAND);
	ASSERT_EQ(PvpResult::Ok, hit(A, F).result);
	advance(minute - second);
	ASSERT_FALSE(engine.isPzBlocked(A, now + 2 * second));

	select(A, PVP_MODE_DOVE);
	const auto doveField = engine.tryHarm(action(A, F, PvpSource::Field), now);
	ASSERT_EQ(PvpResult::Ok, doveField.result);
	EXPECT_FALSE(doveField.pzBlock);
	EXPECT_TRUE(engine.isLogoutBlocked(A, now + 2 * second));
	EXPECT_FALSE(engine.isPzBlocked(A, now + 2 * second));

	select(A, PVP_MODE_RED_FIST);
	const auto redField = engine.tryHarm(action(A, F, PvpSource::Field), now);
	ASSERT_EQ(PvpResult::Ok, redField.result);
	EXPECT_TRUE(redField.pzBlock);
	EXPECT_TRUE(engine.isPzBlocked(A, now + 2 * second));
}

TEST_F(PvpScenarioTest, T31_SummonAttacksOnlyAfterOwnerOpensThePair) {
	setSecure(A, false);
	const auto summon = action(A, B, PvpSource::Summon);

	EXPECT_EQ(PvpResult::SkipMode, engine.tryHarm(summon, now).result);
	EXPECT_TRUE(nothingRecordedFor(A));

	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);
	advance(30 * second);
	EXPECT_EQ(PvpResult::Ok, engine.tryHarm(summon, now).result);
	EXPECT_TRUE(engine.hasLiveEdge(A, B, now + minute - 1));
}

TEST_F(PvpScenarioTest, T32_AttackingSummonIsAttackingOwner) {
	// The server passes the summon's owner as the victim (PvpService::judgeHarm).
	setSecure(B, false);
	EXPECT_EQ(PvpResult::Ok, hit(B, A).result);
	EXPECT_TRUE(engine.hasLiveEdge(B, A, now));
	EXPECT_EQ(SKULL_WHITE, engine.globalSkull(B, now));
}

// 5. Yellow, orange, red and black skulls

TEST_F(PvpScenarioTest, T33_UnjustifiedKill) {
	playT33();

	EXPECT_EQ(15 * minute, engine.logoutBlockRemaining(A, now));
	EXPECT_TRUE(engine.isPzBlocked(A, now + 15 * minute - 1));
	EXPECT_TRUE(engine.hasWhiteSkull(A, now + 15 * minute - 1));
	advance(15 * minute);
	EXPECT_EQ(SKULL_ORANGE, engine.viewerSkull(B, A, now));
	EXPECT_EQ(SKULL_ORANGE, engine.viewerSkull(A, A, now));
	EXPECT_EQ(SKULL_NONE, engine.viewerSkull(C, A, now));
	advance(7 * day - 15 * minute - 1);
	EXPECT_EQ(SKULL_ORANGE, engine.viewerSkull(B, A, now));
}

TEST_F(PvpScenarioTest, T34_RevengeAttackGivesYellowSkull) {
	playT34();

	EXPECT_EQ(SKULL_YELLOW, engine.viewerSkull(A, B, now));
	EXPECT_EQ(SKULL_NONE, engine.viewerSkull(C, B, now));
	EXPECT_TRUE(engine.isPzBlocked(B, now));
	EXPECT_EQ(SKULL_NONE, engine.globalSkull(B, now));
}

TEST_F(PvpScenarioTest, T35_FightingBackAgainstRevengeIsJustified) {
	playT34();

	EXPECT_TRUE(hit(A, B).justified);
	EXPECT_EQ(SKULL_NONE, engine.globalSkull(A, now));
}

TEST_F(PvpScenarioTest, T36_RevengeKillRemovesOrangeSkull) {
	playT34();

	const auto result = kill(A);
	EXPECT_TRUE(result.shares.empty());
	EXPECT_EQ(std::vector<uint32_t> { B }, result.avengers);
	EXPECT_EQ(SKULL_NONE, engine.viewerSkull(B, A, now));
}

TEST_F(PvpScenarioTest, T37_RevengeConsumesOldestRecordOnly) {
	view.records[A] = { Kill(B, now / second - 200, true), Kill(B, now / second - 100, true) };
	select(B, PVP_MODE_YELLOW_HAND);
	ASSERT_EQ(PvpResult::Ok, hit(B, A).result);
	kill(A);

	EXPECT_FALSE(view.records[A][0].unavenged);
	EXPECT_TRUE(view.records[A][1].unavenged);
	EXPECT_EQ(SKULL_ORANGE, engine.viewerSkull(B, A, now));
}

TEST_F(PvpScenarioTest, T38_OrangeSkullLastsSevenDays) {
	view.records[A] = { Kill(B, now / second, true) };
	EXPECT_EQ(SKULL_ORANGE, engine.viewerSkull(B, A, now + 7 * day - 1));
	EXPECT_EQ(SKULL_NONE, engine.viewerSkull(B, A, now + 7 * day));
}

TEST_F(PvpScenarioTest, T39_ThirdKillInADayGivesRedSkull) {
	addKills(A, 2);
	EXPECT_EQ(SKULL_NONE, PvpKills::skullAfterKill(view.records[A], SKULL_NONE, now, engine.getRules()));
	playT33();
	EXPECT_EQ(SKULL_RED, view.skulls[A]);
	EXPECT_EQ(30 * day, PvpKills::skullDurationMs(SKULL_RED, engine.getRules()));
}

TEST_F(PvpScenarioTest, T40_SixthKillInADayGivesBlackSkull) {
	view.skulls[A] = SKULL_RED;
	addKills(A, 5);
	EXPECT_EQ(SKULL_RED, PvpKills::skullAfterKill(view.records[A], SKULL_RED, now, engine.getRules()));
	playT33();
	EXPECT_EQ(SKULL_BLACK, view.skulls[A]);
	EXPECT_EQ(45 * day, PvpKills::skullDurationMs(SKULL_BLACK, engine.getRules()));
}

TEST_F(PvpScenarioTest, T41_RedSkullDropsEverythingButRespawnsNormally) {
	EXPECT_TRUE(deathPenaltyFor(SKULL_RED).dropsEverything);
	EXPECT_FALSE(deathPenaltyFor(SKULL_RED).crippledRespawn);
	EXPECT_FALSE(deathPenaltyFor(SKULL_WHITE).dropsEverything);
	EXPECT_FALSE(deathPenaltyFor(SKULL_NONE).dropsEverything);
}

TEST_F(PvpScenarioTest, T42_BlackSkullDropsEverythingAndRespawnsCrippled) {
	EXPECT_TRUE(deathPenaltyFor(SKULL_BLACK).dropsEverything);
	EXPECT_TRUE(deathPenaltyFor(SKULL_BLACK).crippledRespawn);
}

TEST_F(PvpScenarioTest, T43_BlackSkullTakesFullDamage) {
	view.skulls[E] = SKULL_BLACK;
	select(F, PVP_MODE_YELLOW_HAND);
	EXPECT_EQ(PvpResult::Ok, hit(F, E).result);
	EXPECT_EQ(100, engine.damagePercentAgainst(E));
	EXPECT_EQ(50, engine.damagePercentAgainst(B));
}

TEST_F(PvpScenarioTest, T44_WhiteSkullShowsWhenRedEnds) {
	view.skulls[A] = SKULL_RED;
	select(A, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);
	EXPECT_EQ(SKULL_RED, engine.globalSkull(A, now));

	view.skulls[A] = SKULL_NONE;
	EXPECT_EQ(SKULL_WHITE, engine.globalSkull(A, now));
}

// 6. Kill shares, assists, friendly fire, war

TEST_F(PvpScenarioTest, T45_TwoAttackersSplitOneKill) {
	select(A, PVP_MODE_RED_FIST);
	select(D, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(A, B, 70).result);
	ASSERT_EQ(PvpResult::Ok, hit(D, B, 30).result);

	const auto result = kill(B);
	EXPECT_NEAR(0.7, shareOf(result, A), 1e-9);
	EXPECT_NEAR(0.3, shareOf(result, D), 1e-9);
	advance(15 * minute);
	EXPECT_EQ(SKULL_ORANGE, engine.viewerSkull(B, A, now));
	EXPECT_EQ(SKULL_ORANGE, engine.viewerSkull(B, D, now));
}

TEST_F(PvpScenarioTest, T46_SevenAttackersShareFiveKills) {
	const std::vector<uint32_t> damage { 300, 250, 200, 150, 120, 40, 20 };
	for (size_t i = 0; i < damage.size(); ++i) {
		const auto attacker = static_cast<uint32_t>(10 + i);
		select(attacker, PVP_MODE_RED_FIST);
		ASSERT_EQ(PvpResult::Ok, hit(attacker, B, damage[i]).result);
	}

	const auto result = kill(B);
	double total = 0;
	double topFive = 0;
	for (const auto &share : result.shares) {
		EXPECT_LE(share.weight, 1.0);
		total += share.weight;
		topFive += share.player < 15 ? share.weight : 0;
	}
	EXPECT_EQ(7, result.shares.size());
	EXPECT_NEAR(5.0, total, 1e-6);
	EXPECT_GT(topFive, total / 2);
}

TEST_F(PvpScenarioTest, T47_HealerOfKillerGetsAssistShare) {
	select(A, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);
	select(D, PVP_MODE_RED_FIST);
	view.party = { { A, 1 }, { D, 1 } };
	ASSERT_TRUE(engine.tryJoin(D, A, tactics(D), now));
	ASSERT_TRUE(engine.trySupport(D, A, tactics(D).mode, now));
	advance(4 * minute);
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);

	const auto result = kill(B);
	EXPECT_DOUBLE_EQ(1.0, shareOf(result, A));
	EXPECT_DOUBLE_EQ(0.5, shareOf(result, D));
}

TEST_F(PvpScenarioTest, T48_HealerOfVictimGetsNoShare) {
	select(A, PVP_MODE_RED_FIST);
	select(D, PVP_MODE_RED_FIST);
	select(F, PVP_MODE_YELLOW_HAND);
	ASSERT_EQ(PvpResult::Ok, hit(A, B, 70).result);
	ASSERT_EQ(PvpResult::Ok, hit(D, B, 30).result);
	view.party = { { B, 1 }, { F, 1 } };
	ASSERT_TRUE(engine.tryJoin(F, B, tactics(F), now));
	ASSERT_TRUE(engine.trySupport(F, B, tactics(F).mode, now));

	const auto result = kill(B);
	EXPECT_EQ(2, result.shares.size());
	EXPECT_DOUBLE_EQ(0.0, shareOf(result, F));
}

TEST_F(PvpScenarioTest, T49_FriendlyFireLeavesNoRecord) {
	view.party = { { A, 1 }, { C, 1 } };
	select(B, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(B, A).result);
	ASSERT_EQ(PvpResult::Ok, hit(B, C).result);
	select(A, PVP_MODE_RED_FIST);

	const auto decisions = area(A, { C, B });
	EXPECT_EQ(PvpResult::FriendlyFire, decisions[0].result);
	EXPECT_TRUE(decisions[0].applies());
	EXPECT_EQ(PvpResult::Ok, decisions[1].result);
	EXPECT_FALSE(engine.hasLiveEdge(A, C, now));
	EXPECT_EQ(SKULL_NONE, engine.globalSkull(A, now));
	EXPECT_FALSE(engine.isPzBlocked(A, now));
	EXPECT_EQ(PvpResult::RefuseProtected, hit(A, C).result);
}

TEST_F(PvpScenarioTest, T50_GuildWarIsJustifiedExceptInDove) {
	view.guild = { { A, 1 }, { F, 2 } };
	view.wars = { { 1, 2 } };

	const auto white = hit(A, F);
	EXPECT_EQ(PvpResult::Ok, white.result);
	EXPECT_TRUE(white.justified);
	EXPECT_EQ(SKULL_NONE, engine.globalSkull(A, now));
	EXPECT_TRUE(kill(F).shares.empty());

	select(A, PVP_MODE_DOVE);
	EXPECT_FALSE(hit(A, F).applies());
}

// 7. Timers and state

TEST_F(PvpScenarioTest, T51_LoginProtection) {
	select(A, PVP_MODE_RED_FIST);
	select(B, PVP_MODE_RED_FIST);
	engine.login(A, now);
	now += 5 * second;

	EXPECT_EQ(PvpResult::RefuseProtected, hit(A, B).result);
	EXPECT_EQ(PvpResult::Ok, hit(B, A).result);
	EXPECT_EQ(PvpResult::Ok, hit(A, B).result);
	EXPECT_EQ(PvpResult::RefuseProtected, hit(A, C).result);
	now += 5 * second;
	EXPECT_EQ(PvpResult::Ok, hit(A, C).result);
}

TEST_F(PvpScenarioTest, T52_AggressorCannotLogOutOrEnterPz) {
	select(A, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);

	EXPECT_TRUE(engine.isLogoutBlocked(A, now));
	EXPECT_TRUE(engine.isPzBlocked(A, now));
	view.protectionZone = { B };
	EXPECT_EQ(PvpResult::RefuseProtected, hit(A, B).result);
}

TEST_F(PvpScenarioTest, T53_OutsiderCannotPushUntilJoining) {
	playT01();
	EXPECT_FALSE(engine.canPush(E, B, now));
	EXPECT_TRUE(engine.canPush(E, C, now));

	select(E, PVP_MODE_RED_FIST);
	view.party = { { A, 1 }, { E, 1 } };
	ASSERT_TRUE(engine.tryJoin(E, A, tactics(E), now));
	EXPECT_TRUE(engine.canPush(E, B, now));
}

TEST_F(PvpScenarioTest, T54_SituationSplitsWhenMiddleEdgeDies) {
	for (const auto player : { A, B }) {
		select(player, PVP_MODE_RED_FIST);
	}
	ASSERT_EQ(PvpResult::Ok, hit(B, C).result);
	advance(30 * second);
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);
	EXPECT_TRUE(engine.sameSituation(A, C, now));
	(void)engine.takeDirty();
	advance(30 * second);

	EXPECT_TRUE(engine.sameSituation(A, B, now));
	EXPECT_FALSE(engine.inAggression(C, now));
	EXPECT_EQ(PvpFrame::None, engine.viewerFrame(B, C, now));
	EXPECT_EQ(PvpFrame::Brown, engine.viewerFrame(C, B, now));
	const auto dirty = engine.takeDirty();
	for (const auto player : { A, B, C }) {
		EXPECT_NE(dirty.end(), std::ranges::find(dirty, player));
	}
}

TEST_F(PvpScenarioTest, T55_DeathClearsEdgesButNotKillersWhiteSkull) {
	playT07();
	engine.clearPlayer(B);

	EXPECT_FALSE(engine.hasLiveEdge(A, B, now));
	EXPECT_FALSE(engine.hasLiveEdge(B, A, now));
	EXPECT_EQ(PvpFrame::None, engine.viewerFrame(A, B, now));
	EXPECT_EQ(SKULL_NONE, engine.viewerSkull(A, B, now));
	EXPECT_EQ(SKULL_WHITE, engine.globalSkull(A, now));
}

TEST_F(PvpScenarioTest, R87a_DeadAttackerHasNoPartInALaterKill) {
	// A and D, red fist, both attack unmarked B; A also blocks B. A dies; D finishes B two minutes later.
	select(A, PVP_MODE_RED_FIST);
	select(D, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(A, B, 70).result);
	ASSERT_EQ(PvpResult::Ok, walkInto(B, A).result);
	ASSERT_EQ(PvpResult::Ok, hit(D, B, 30).result);
	kill(A);
	EXPECT_FALSE(engine.hasWhiteSkull(A, now));
	EXPECT_FALSE(engine.isPzBlocked(A, now));

	advance(2 * minute);
	ASSERT_EQ(PvpResult::Ok, hit(D, B, 30).result);
	const auto result = kill(B);

	// Only D is charged, with the whole kill. A gets nothing back: no share, skull or block.
	EXPECT_DOUBLE_EQ(0.0, shareOf(result, A));
	EXPECT_DOUBLE_EQ(1.0, shareOf(result, D));
	EXPECT_FALSE(engine.hasWhiteSkull(A, now));
	EXPECT_FALSE(engine.isPzBlocked(A, now));
	EXPECT_FALSE(engine.isLogoutBlocked(A, now));
}

// 8. Secure mode, opening aggression and frames

TEST_F(PvpScenarioTest, T56_SecureOffDirectAttackOpensAggression) {
	setSecure(A, false);
	const auto decision = hit(A, B);

	EXPECT_EQ(PvpResult::Ok, decision.result);
	EXPECT_FALSE(decision.justified);
	EXPECT_TRUE(engine.hasLiveEdge(A, B, now));
	EXPECT_EQ(SKULL_WHITE, engine.globalSkull(A, now));
	EXPECT_TRUE(engine.isPzBlocked(A, now));
	for (const auto viewer : { A, B }) {
		EXPECT_EQ(PvpFrame::Yellow, engine.viewerFrame(viewer, A, now));
		EXPECT_EQ(PvpFrame::Yellow, engine.viewerFrame(viewer, B, now));
	}
}

TEST_F(PvpScenarioTest, T57_SecureOnRefusesUnmarkedTarget) {
	EXPECT_EQ(PvpResult::RefuseSecure, hit(A, B).result);
	EXPECT_TRUE(nothingRecordedFor(A));
	EXPECT_TRUE(nothingRecordedFor(B));
}

TEST_F(PvpScenarioTest, R56_TurningSecureOnKeepsAnOpenFight) {
	playT56();
	setSecure(A, true);
	ASSERT_TRUE(tactics(A).secure);

	// A opened the fight with secure off; turning secure on does not stop A attacking B.
	advance(30 * second);
	EXPECT_EQ(PvpResult::Ok, hit(A, B).result);
	// Other unmarked players stay protected.
	EXPECT_EQ(PvpResult::RefuseSecure, hit(A, C).result);
	// Once the fight has ended, secure mode protects B again.
	advance(minute);
	EXPECT_FALSE(engine.hasLiveEdge(A, B, now));
	EXPECT_EQ(PvpResult::RefuseSecure, hit(A, B).result);
}

TEST_F(PvpScenarioTest, T58_SecureOffAreaCannotOpenAggression) {
	setSecure(A, false);
	EXPECT_EQ(PvpResult::SkipMode, area(A, { B })[0].result);
	EXPECT_TRUE(nothingRecordedFor(A));
	EXPECT_EQ(PvpFrame::None, engine.viewerFrame(A, B, now));
}

TEST_F(PvpScenarioTest, T59_AreaHitsPlayerOpenedByDirectAttack) {
	playT56();
	advance(40 * second);

	const auto decisions = area(A, { B });
	EXPECT_EQ(PvpResult::Ok, decisions[0].result);
	EXPECT_TRUE(engine.hasLiveEdge(A, B, now + minute - 1));
}

TEST_F(PvpScenarioTest, T60_AreaHitsOnlyOpenedPlayers) {
	playT56();

	const auto decisions = area(A, { B, E });
	EXPECT_EQ(PvpResult::Ok, decisions[0].result);
	EXPECT_EQ(PvpResult::SkipMode, decisions[1].result);
	EXPECT_FALSE(engine.inAggression(E, now));
}

TEST_F(PvpScenarioTest, T61_AreaHitsAttackerOfDove) {
	select(B, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(B, A).result);
	select(A, PVP_MODE_DOVE);
	ASSERT_TRUE(tactics(A).secure);

	const auto decisions = area(A, { B });
	EXPECT_EQ(PvpResult::Ok, decisions[0].result);
	EXPECT_TRUE(decisions[0].justified);
}

TEST_F(PvpScenarioTest, T62_FramesFollowBothDirections) {
	view.party = { { A, 1 }, { C, 1 }, { B, 2 }, { D, 2 } };
	select(B, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(B, A).result);

	for (const auto viewer : { A, B }) {
		EXPECT_EQ(PvpFrame::Yellow, engine.viewerFrame(viewer, A, now));
		EXPECT_EQ(PvpFrame::Yellow, engine.viewerFrame(viewer, B, now));
	}
	EXPECT_EQ(PvpFrame::Orange, engine.viewerFrame(C, B, now));
	EXPECT_EQ(PvpFrame::Orange, engine.viewerFrame(D, A, now));
	EXPECT_EQ(PvpFrame::Brown, engine.viewerFrame(E, A, now));
	EXPECT_EQ(PvpFrame::Brown, engine.viewerFrame(E, B, now));
}

TEST_F(PvpScenarioTest, T63_FramesLastWhileEitherEdgeLives) {
	playT56();
	const auto firstHit = now;
	advance(40 * second);
	ASSERT_EQ(PvpResult::Ok, hit(B, A).result);
	const auto secondHit = now;

	advance(firstHit + minute - now);
	EXPECT_FALSE(engine.hasLiveEdge(A, B, now));
	EXPECT_EQ(PvpFrame::Yellow, engine.viewerFrame(A, B, now));
	EXPECT_EQ(PvpFrame::Yellow, engine.viewerFrame(B, A, now));

	advance(secondHit + minute - now);
	EXPECT_EQ(PvpFrame::None, engine.viewerFrame(A, B, now));
	EXPECT_EQ(PvpFrame::None, engine.viewerFrame(B, A, now));
}

TEST_F(PvpScenarioTest, T64_SecureCannotBeTurnedOnInRedFist) {
	select(A, PVP_MODE_RED_FIST);
	setSecure(A, true);
	EXPECT_EQ(PVP_MODE_RED_FIST, tactics(A).mode);
	EXPECT_FALSE(tactics(A).secure);
}

TEST_F(PvpScenarioTest, T65_LeavingRedFistKeepsSecureOff) {
	select(A, PVP_MODE_RED_FIST);
	select(A, PVP_MODE_WHITE_HAND);
	ASSERT_FALSE(tactics(A).secure);

	EXPECT_EQ(PvpResult::Ok, hit(A, B).result);
	EXPECT_EQ(SKULL_WHITE, engine.globalSkull(A, now));
}

TEST_F(PvpScenarioTest, T66_BlackSkullCannotAttackUnmarkedWithSecureOff) {
	view.skulls[E] = SKULL_BLACK;
	setSecure(E, false);
	EXPECT_EQ(PvpResult::RefuseBlackSkull, hit(E, B).result);
	EXPECT_EQ(SKULL_NONE, engine.viewerSkull(E, B, now));
	EXPECT_FALSE(engine.inAggression(B, now));
}

TEST_F(PvpScenarioTest, T67_RedFistAreaOpensAggressionWithEveryone) {
	select(A, PVP_MODE_RED_FIST);

	const auto decisions = area(A, { B, E });
	for (const auto &decision : decisions) {
		EXPECT_EQ(PvpResult::Ok, decision.result);
		EXPECT_FALSE(decision.justified);
	}
	EXPECT_TRUE(engine.hasLiveEdge(A, B, now));
	EXPECT_TRUE(engine.hasLiveEdge(A, E, now));
	EXPECT_EQ(SKULL_WHITE, engine.globalSkull(A, now));
	EXPECT_TRUE(engine.isPzBlocked(A, now));
	for (const auto player : { A, B, E }) {
		EXPECT_EQ(PvpFrame::Yellow, engine.viewerFrame(player, player, now));
		EXPECT_EQ(PvpFrame::Yellow, engine.viewerFrame(A, player, now));
		EXPECT_EQ(PvpFrame::Yellow, engine.viewerFrame(player, A, now));
	}
}

TEST_F(PvpScenarioTest, T68_WhiteHandSecureOffAreaHitsNobody) {
	setSecure(A, false);

	for (const auto &decision : area(A, { B, E })) {
		EXPECT_EQ(PvpResult::SkipMode, decision.result);
	}
	EXPECT_TRUE(nothingRecordedFor(A));
}

TEST_F(PvpScenarioTest, T69_SummonKeepsRedFistAfterOwnerSwitchesToDove) {
	select(A, PVP_MODE_RED_FIST);
	const auto summon = action(A, B, PvpSource::Summon); // R-68: snapshot at creation
	select(A, PVP_MODE_DOVE);

	const auto decision = engine.tryHarm(summon, now);
	EXPECT_EQ(PvpResult::Ok, decision.result);
	EXPECT_FALSE(decision.justified);
	EXPECT_TRUE(engine.hasLiveEdge(A, B, now));
	EXPECT_EQ(SKULL_WHITE, engine.globalSkull(A, now));
}

// Rules without a numbered scenario

TEST_F(PvpScenarioTest, R01_EveryOffensiveSourceRefreshesTheEdge) {
	select(A, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);
	for (const auto source : { PvpSource::Area, PvpSource::Field, PvpSource::Summon, PvpSource::Block, PvpSource::Debuff, PvpSource::Direct }) {
		advance(50 * second);
		ASSERT_EQ(PvpResult::Ok, engine.tryHarm(action(A, B, source), now).result);
		EXPECT_TRUE(engine.hasLiveEdge(A, B, now + minute - 1));
		EXPECT_FALSE(engine.hasLiveEdge(A, B, now + minute));
	}
}

TEST_F(PvpScenarioTest, R03_AttackerAndVictimAreBothInAggression) {
	EXPECT_FALSE(engine.inAggression(A, now));
	playT56();
	EXPECT_TRUE(engine.inAggression(A, now));
	EXPECT_TRUE(engine.inAggression(B, now));
	EXPECT_FALSE(engine.inAggression(C, now));
}

TEST_F(PvpScenarioTest, R05_PartyIsReadLiveOnEveryDecision) {
	setSecure(A, false);
	view.party = { { A, 1 }, { B, 1 } };
	EXPECT_EQ(PvpResult::RefuseProtected, engine.evaluate(action(A, B), now).result);
	view.party.clear();
	EXPECT_EQ(PvpResult::Ok, engine.evaluate(action(A, B), now).result);
}

TEST_F(PvpScenarioTest, R22_FramesDoNotChangeAnyDecision) {
	const auto play = [this] {
		std::vector<PvpResult> results;
		select(A, PVP_MODE_RED_FIST);
		results.emplace_back(walkInto(B, A).result);
		results.emplace_back(hit(B, A).result);
		results.emplace_back(hit(E, B).result);
		results.emplace_back(walkInto(E, A).result);
		results.emplace_back(area(B, { A, E })[1].result);
		results.emplace_back(engine.canPush(C, A, now) ? PvpResult::Ok : PvpResult::RefuseProtected);
		results.emplace_back(engine.canSupport(C, A, tactics(C).mode, now) ? PvpResult::Ok : PvpResult::RefuseProtected);
		return results;
	};
	const auto withFrames = play();

	auto rules = engine.getRules();
	rules.frames = false;
	engine.setRules(rules);
	engine.clearPlayer(A);
	engine.clearPlayer(B);
	engine.clearPlayer(E);
	now += day;
	const auto withoutFrames = play();

	// Pushing is the only rule tied to frames: without frames there is no brown frame to keep pushers away (R-21).
	EXPECT_EQ(std::vector<PvpResult>(withFrames.begin(), withFrames.end() - 2), std::vector<PvpResult>(withoutFrames.begin(), withoutFrames.end() - 2));
	EXPECT_EQ(withFrames.back(), withoutFrames.back());
}

TEST_F(PvpScenarioTest, R34_RedSkullLastsThirtyDaysFromTheLastPoint) {
	EXPECT_EQ(30 * day, PvpKills::skullDurationMs(SKULL_RED, engine.getRules()));
	EXPECT_EQ(0, PvpKills::skullDurationMs(SKULL_WHITE, engine.getRules()));
	// Shares older than 30 days no longer count (R-84).
	addKills(A, 2);
	view.records[A].emplace_back(200, now / second - 31 * day / second, true);
	EXPECT_EQ(SKULL_NONE, PvpKills::skullAfterKill(view.records[A], SKULL_NONE, now, engine.getRules()));
}

TEST_F(PvpScenarioTest, R35_BlackSkullNeedsRedAndLastsFortyFiveDays) {
	addKills(A, 6);
	EXPECT_EQ(SKULL_RED, PvpKills::skullAfterKill(view.records[A], SKULL_NONE, now, engine.getRules()));
	EXPECT_EQ(SKULL_BLACK, PvpKills::skullAfterKill(view.records[A], SKULL_RED, now, engine.getRules()));
	EXPECT_EQ(45 * day, PvpKills::skullDurationMs(SKULL_BLACK, engine.getRules()));
}

TEST_F(PvpScenarioTest, R36_GreenSkullForPartyAndForGuildAtWar) {
	view.party = { { A, 1 }, { B, 1 } };
	view.guild = { { A, 1 }, { C, 1 }, { E, 2 } };
	EXPECT_EQ(SKULL_GREEN, engine.viewerSkull(A, B, now));
	EXPECT_EQ(SKULL_NONE, engine.viewerSkull(A, C, now));
	view.wars = { { 1, 2 } };
	EXPECT_EQ(SKULL_GREEN, engine.viewerSkull(A, C, now));
	EXPECT_EQ(SKULL_NONE, engine.viewerSkull(A, E, now));
}

TEST_F(PvpScenarioTest, R39_SkullDisplayPriority) {
	view.party = { { A, 1 }, { B, 1 } };
	view.records[B] = { Kill(A, now / second, true) };
	EXPECT_EQ(SKULL_ORANGE, engine.viewerSkull(A, B, now)); // orange above green
	view.party.clear();
	select(B, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(B, C).result);
	EXPECT_EQ(SKULL_WHITE, engine.viewerSkull(A, B, now)); // white above orange
	view.skulls[B] = SKULL_RED;
	EXPECT_EQ(SKULL_RED, engine.viewerSkull(A, B, now));
	view.skulls[B] = SKULL_BLACK;
	EXPECT_EQ(SKULL_BLACK, engine.viewerSkull(A, B, now));
}

TEST_F(PvpScenarioTest, R57_ModeChangeKeepsWhatWasEarned) {
	select(A, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);
	select(A, PVP_MODE_DOVE);

	EXPECT_TRUE(engine.hasLiveEdge(A, B, now));
	EXPECT_EQ(SKULL_WHITE, engine.globalSkull(A, now));
	EXPECT_TRUE(engine.isPzBlocked(A, now));
	EXPECT_EQ(PvpResult::SkipMode, area(A, { E })[0].result);
}

TEST_F(PvpScenarioTest, R58_ClassicSwitchIsYellowHandOrRedFist) {
	auto rules = engine.getRules();
	rules.expertModes = false;
	engine.setRules(rules);

	const auto on = engine.resolveTactics({}, PVP_MODE_DOVE, true, SKULL_NONE);
	EXPECT_EQ(PVP_MODE_YELLOW_HAND, on.mode);
	EXPECT_TRUE(on.secure);
	const auto off = engine.resolveTactics({}, PVP_MODE_DOVE, false, SKULL_NONE);
	EXPECT_EQ(PVP_MODE_RED_FIST, off.mode);
	EXPECT_FALSE(off.secure);
	EXPECT_TRUE(engine.resolveTactics({}, PVP_MODE_DOVE, false, SKULL_BLACK).secure);
}

TEST_F(PvpScenarioTest, R63_BlockerGetsAssistShare) {
	select(A, PVP_MODE_RED_FIST);
	select(D, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, walkInto(B, D).result);
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);

	const auto result = kill(B);
	EXPECT_DOUBLE_EQ(1.0, shareOf(result, A));
	EXPECT_DOUBLE_EQ(0.5, shareOf(result, D));
}

TEST_F(PvpScenarioTest, R64_AreaIsJudgedPerVictimBeforeRecording) {
	// One decision per player in the area; the party member is skipped on its own.
	select(A, PVP_MODE_RED_FIST);
	view.party = { { A, 1 }, { C, 1 } };
	const auto decisions = area(A, { B, C, E });
	ASSERT_EQ(3, decisions.size());
	EXPECT_EQ(PvpResult::Ok, decisions[0].result);
	EXPECT_FALSE(decisions[1].applies());
	EXPECT_EQ(PvpResult::Ok, decisions[2].result);

	// The caster gets a logout block only when somebody was hit.
	select(F, PVP_MODE_YELLOW_HAND);
	(void)area(F, { B, E });
	EXPECT_FALSE(engine.isLogoutBlocked(F, now));
}

TEST_F(PvpScenarioTest, R67_OwnFieldHurtsCasterOnEveryWorld) {
	for (const auto world : { PvpWorld::Optional, PvpWorld::Open, PvpWorld::Hardcore, PvpWorld::RetroOpen, PvpWorld::RetroHardcore }) {
		EXPECT_TRUE(PvpRules::preset(world).fieldHurtsCaster);
	}
}

TEST_F(PvpScenarioTest, R74_DebuffIsAnOffensiveAction) {
	EXPECT_EQ(PvpResult::RefuseSecure, engine.tryHarm(action(A, B, PvpSource::Debuff), now).result);
	setSecure(A, false);
	const auto decision = engine.tryHarm(action(A, B, PvpSource::Debuff), now);
	EXPECT_EQ(PvpResult::Ok, decision.result);
	EXPECT_TRUE(engine.hasLiveEdge(A, B, now));
	EXPECT_EQ(SKULL_WHITE, engine.globalSkull(A, now));
}

TEST_F(PvpScenarioTest, R76_PartyMembersCannotTargetBlockOrAreaHitEachOther) {
	view.party = { { A, 1 }, { B, 1 } };
	select(A, PVP_MODE_RED_FIST);
	EXPECT_EQ(PvpResult::RefuseProtected, hit(A, B).result);
	EXPECT_FALSE(walkInto(B, A).applies());
	EXPECT_FALSE(area(A, { B })[0].applies()); // no shared opponent, so no friendly fire
	EXPECT_TRUE(nothingRecordedFor(A));
}

TEST_F(PvpScenarioTest, R81_OpeningAFightWithoutHarmIsNoPartInTheKill) {
	select(A, PVP_MODE_RED_FIST);
	select(D, PVP_MODE_RED_FIST);
	select(E, PVP_MODE_RED_FIST);
	// D and E target B from a distance: both fights open, nobody is harmed yet.
	ASSERT_EQ(PvpResult::Ok, engine.tryHarm(action(D, B), now).result);
	ASSERT_EQ(PvpResult::Ok, engine.tryHarm(action(E, B), now).result);
	EXPECT_TRUE(engine.hasLiveEdge(D, B, now));
	EXPECT_EQ(SKULL_WHITE, engine.globalSkull(D, now));
	// E then paralyses B: a debuff takes part in the kill.
	engine.recordHarm(E, B, now);
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);

	const auto result = kill(B);
	EXPECT_DOUBLE_EQ(1.0, shareOf(result, A));
	EXPECT_DOUBLE_EQ(0.0, shareOf(result, D));
	EXPECT_DOUBLE_EQ(engine.getRules().assistWeight, shareOf(result, E));
}

TEST_F(PvpScenarioTest, R81_EveryoneWithAnEdgeInTheLastFiveMinutesTakesPart) {
	select(A, PVP_MODE_RED_FIST);
	select(D, PVP_MODE_RED_FIST);
	select(E, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(E, B).result);
	advance(5 * minute + 1);
	ASSERT_EQ(PvpResult::Ok, engine.tryHarm(action(D, B, PvpSource::Debuff), now).result);
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);

	const auto result = kill(B);
	EXPECT_DOUBLE_EQ(1.0, shareOf(result, A));
	EXPECT_DOUBLE_EQ(0.5, shareOf(result, D));
	EXPECT_DOUBLE_EQ(0.0, shareOf(result, E));
}

TEST_F(PvpScenarioTest, R82_FightingBackDoesNotClearTheKill) {
	playT07();
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);
	EXPECT_DOUBLE_EQ(1.0, shareOf(kill(B), A));
}

TEST_F(PvpScenarioTest, R83_DamageOlderThanTheWindowIsIgnored) {
	select(A, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);
	advance(5 * minute + 1);
	EXPECT_TRUE(kill(B).shares.empty());
}

TEST(PvpKillSplitTest, R83_SplitsByGroupSize) {
	EXPECT_EQ((std::vector<double> { 1.0 }), splitKillByDamage({ 10 }, 5));
	for (const size_t count : { 2, 3, 4, 5 }) {
		const auto shares = splitKillByDamage(std::vector<double>(count, 10.0), 5);
		EXPECT_NEAR(1.0, std::accumulate(shares.begin(), shares.end(), 0.0), 1e-9);
	}
	// One dominant attacker keeps one full share; the rest share what is left.
	const auto shares = splitKillByDamage({ 900, 20, 20, 20, 20, 20 }, 5);
	EXPECT_DOUBLE_EQ(1.0, shares[0]);
	EXPECT_NEAR(5.0, std::accumulate(shares.begin(), shares.end(), 0.0), 1e-6);
}

TEST_F(PvpScenarioTest, R12_DoveDefendingAnAllyGetsPzBlock) {
	view.party = { { A, 1 }, { C, 1 } };
	select(B, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(B, C).result);
	select(A, PVP_MODE_DOVE);
	setSecure(A, false);

	const auto decision = hit(A, B);
	EXPECT_EQ(PvpResult::Ok, decision.result);
	EXPECT_TRUE(decision.justified);
	EXPECT_TRUE(engine.isPzBlocked(A, now));
}

TEST_F(PvpScenarioTest, R30_DefendingSkulledFriendIsUnjustified) {
	view.party = { { A, 1 }, { C, 1 } };
	view.skulls[C] = SKULL_RED;
	select(B, PVP_MODE_YELLOW_HAND);
	ASSERT_EQ(PvpResult::Ok, hit(B, C).result);

	EXPECT_EQ(PvpResult::RefuseSecure, hit(A, B).result);
	setSecure(A, false);
	const auto decision = hit(A, B);
	EXPECT_EQ(PvpResult::Ok, decision.result);
	EXPECT_FALSE(decision.justified);
}

TEST_F(PvpScenarioTest, R30_RepeatedRedFistHitsStayUnjustified) {
	select(A, PVP_MODE_RED_FIST);
	hit(A, B);
	now += 10 * second;
	EXPECT_FALSE(hit(A, B).justified);
}

TEST_F(PvpScenarioTest, R56_YellowHandWithSecureOnContinuesAgainstUnmarkedVictim) {
	select(A, PVP_MODE_RED_FIST);
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);
	select(A, PVP_MODE_YELLOW_HAND);
	setSecure(A, true);
	EXPECT_EQ(PvpResult::Ok, hit(A, B).result);
	EXPECT_EQ(PvpResult::RefuseSecure, hit(A, C).result);
	// Indirect harm still reaches B: the pair is open (R-17).
	EXPECT_EQ(PvpResult::Ok, area(A, { B })[0].result);
}

TEST_F(PvpScenarioTest, PlayersOfOneSituationWithoutAnEdgeHaveNoFrame) {
	// A attacks B, and B attacks C. A and C are in one situation but share no edge.
	for (const auto player : { A, B }) {
		select(player, PVP_MODE_RED_FIST);
	}
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);
	ASSERT_EQ(PvpResult::Ok, hit(B, C).result);

	EXPECT_EQ(PvpFrame::None, engine.viewerFrame(A, C, now));
	EXPECT_EQ(PvpFrame::None, engine.viewerFrame(C, A, now));
	EXPECT_EQ(PvpFrame::Yellow, engine.viewerFrame(C, B, now));
	EXPECT_EQ(PvpFrame::Brown, engine.viewerFrame(E, C, now));
}

TEST_F(PvpScenarioTest, HardcorePresetHasNoSkullsOrPoints) {
	engine.setRules(PvpRules::preset(PvpWorld::Hardcore));
	select(A, PVP_MODE_DOVE);
	EXPECT_EQ(PVP_MODE_RED_FIST, tactics(A).mode);
	EXPECT_FALSE(tactics(A).secure);
	EXPECT_EQ(PvpResult::Ok, hit(A, B).result);
	EXPECT_EQ(SKULL_NONE, engine.globalSkull(A, now));
	EXPECT_TRUE(kill(B).shares.empty());
}

TEST_F(PvpScenarioTest, OptionalPresetAllowsOnlyWar) {
	engine.setRules(PvpRules::preset(PvpWorld::Optional));
	tactics(A) = { PVP_MODE_RED_FIST, false };
	EXPECT_EQ(PvpResult::RefuseProtected, hit(A, B).result);
	view.guild = { { A, 1 }, { B, 2 } };
	view.wars = { { 1, 2 } };
	EXPECT_EQ(PvpResult::Ok, hit(A, B).result);
}

TEST_F(PvpScenarioTest, RetroOpenPresetUsesClassicSwitchAndBlocksEveryone) {
	engine.setRules(PvpRules::preset(PvpWorld::RetroOpen));
	EXPECT_EQ(PVP_MODE_YELLOW_HAND, engine.resolveTactics({}, PVP_MODE_DOVE, true, SKULL_NONE).mode);
	tactics(A) = engine.resolveTactics({}, PVP_MODE_DOVE, false, SKULL_NONE);
	EXPECT_EQ(PVP_MODE_RED_FIST, tactics(A).mode);
	ASSERT_EQ(PvpResult::Ok, hit(A, B).result);
	EXPECT_TRUE(engine.isPzBlocked(A, now));
	EXPECT_TRUE(engine.isPzBlocked(B, now));
	EXPECT_EQ(PvpFrame::None, engine.viewerFrame(A, B, now));
	EXPECT_TRUE(engine.canPush(C, B, now));
}

// A refresh walks each situation once and remembers it. These compare that with walking the graph anew.

TEST_F(PvpScenarioTest, SituationsFollowEveryChangeOfTheGraph) {
	constexpr uint32_t players = 12;
	std::map<std::pair<uint32_t, uint32_t>, int64_t> edges;
	uint32_t seed = 7;
	const auto random = [&seed](uint32_t limit) {
		seed = seed * 1103515245 + 12345;
		return (seed >> 16) % limit;
	};
	const auto reachable = [&](uint32_t from, uint32_t to) {
		std::set<uint32_t> seen { from };
		for (bool grew = true; grew;) {
			grew = false;
			for (const auto &[edge, last] : edges) {
				if (now < last + minute && seen.contains(edge.first) != seen.contains(edge.second)) {
					seen.insert(edge.first);
					seen.insert(edge.second);
					grew = true;
				}
			}
		}
		return from == to ? std::ranges::any_of(edges, [&](const auto &entry) {
			return now < entry.second + minute && (entry.first.first == from || entry.first.second == from);
		})
						  : seen.contains(to);
	};

	for (int step = 0; step < 400; ++step) {
		const auto first = random(players) + 1;
		const auto second = random(players) + 1;
		const auto event = random(10);
		if (event < 6 && first != second) {
			select(first, PVP_MODE_RED_FIST);
			if (hit(first, second).result == PvpResult::Ok) {
				edges[{ first, second }] = now;
			}
		} else if (event < 8) {
			advance(random(20) * 1000);
		} else if (event == 8) {
			engine.clearPlayer(first);
			std::erase_if(edges, [first](const auto &entry) { return entry.first.first == first || entry.first.second == first; });
		}
		for (uint32_t a = 1; a <= players; ++a) {
			for (uint32_t b = 1; b <= players; ++b) {
				ASSERT_EQ(reachable(a, b), engine.sameSituation(a, b, now)) << "step " << step << ": " << a << ", " << b;
			}
		}
	}
}

TEST_F(PvpScenarioTest, NewEdgeMarksTheWholeSituation) {
	select(A, PVP_MODE_RED_FIST);
	select(C, PVP_MODE_RED_FIST);
	hit(A, B);
	hit(C, D);
	(void)engine.takeDirty();

	hit(C, B); // joins both situations
	auto dirty = engine.takeDirty();
	std::ranges::sort(dirty);
	EXPECT_EQ((std::vector<uint32_t> { A, B, C, D }), dirty);
	EXPECT_TRUE(engine.takeDirty().empty());
}

TEST_F(PvpScenarioTest, DeathMarksBothHalvesOfTheSplitSituation) {
	select(A, PVP_MODE_RED_FIST);
	select(B, PVP_MODE_RED_FIST);
	hit(A, B);
	hit(B, C);
	(void)engine.takeDirty();

	engine.clearPlayer(B);
	auto dirty = engine.takeDirty();
	std::ranges::sort(dirty);
	EXPECT_EQ((std::vector<uint32_t> { A, B, C }), dirty);
	EXPECT_FALSE(engine.sameSituation(A, C, now));
}

TEST_F(PvpScenarioTest, ExpiryMarksEveryoneInTheOldSituation) {
	select(A, PVP_MODE_RED_FIST);
	select(B, PVP_MODE_RED_FIST);
	hit(A, B);
	now += 30 * second;
	hit(B, C);
	(void)engine.takeDirty();

	advance(30 * second); // A -> B ends, B -> C lives
	auto dirty = engine.takeDirty();
	std::ranges::sort(dirty);
	EXPECT_EQ((std::vector<uint32_t> { A, B, C }), dirty);
	EXPECT_FALSE(engine.sameSituation(A, B, now));
	EXPECT_TRUE(engine.sameSituation(B, C, now));
}
