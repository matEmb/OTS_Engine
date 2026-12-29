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
#include "creatures/players/components/pvp/aggression_graph.hpp"
#include "utils/utils_definitions.hpp"

#ifndef USE_PRECOMPILED_HEADERS
	#include <cstdint>
	#include <deque>
	#include <unordered_map>
	#include <unordered_set>
	#include <utility>
	#include <vector>
#endif

// Rule IDs (R-xx) and scenario IDs (T-xx) refer to the Open PvP technical specification.

enum class PvpWorld : uint8_t {
	Optional = 0,
	Open,
	Hardcore,
	RetroOpen,
	RetroHardcore,
};

enum class PvpSupportRule : uint8_t {
	SameSide = 0,
	AnyAggression,
	Retail,
};

enum class PvpSource : uint8_t {
	Direct = 0, // chosen single target: melee, distance, targeted spell or rune (R-56)
	Area, // R-64
	Field, // R-65
	Summon, // R-68
	Block, // R-60
	Debuff, // R-74: a single-target debuff, judged as a direct attack; an area debuff uses Area
	Chain, // R-17: the bounces of a chain spell, judged as indirect harm
};

enum class PvpResult : uint8_t {
	Ok = 0,
	FriendlyFire, // R-75: the effect applies, nothing is recorded
	RefuseProtected, // R-10
	SkipMode, // R-17, R-55: indirect harm skips a player outside the caster's fights
	RefuseSecure, // R-56
	RefuseBlackSkull, // R-45
	PassThrough, // R-62: the blocker's mode lets the walker through
};

enum class PvpFrame : uint8_t {
	None = 0,
	Yellow,
	Orange,
	Brown,
};

struct PvpRules {
	PvpWorld world = PvpWorld::Open;
	int64_t logoutBlockMs = 60 * 1000;
	int64_t killerBlockMs = 15 * 60 * 1000;
	int64_t loginProtectionMs = 10 * 1000;
	int64_t deathWindowMs = 5 * 60 * 1000;
	int64_t revengeMs = 7LL * 24 * 60 * 60 * 1000;
	int64_t redMs = 30LL * 24 * 60 * 60 * 1000; // R-34
	int64_t blackMs = 45LL * 24 * 60 * 60 * 1000; // R-35
	uint8_t damagePercent = 50;
	double assistWeight = 0.5;
	uint8_t maxFullParticipants = 5;
	uint32_t dayKillsToRed = 3;
	uint32_t weekKillsToRed = 5;
	uint32_t monthKillsToRed = 10;
	PvpSupportRule supportRule = PvpSupportRule::SameSide;
	bool expertModes = true;
	bool frames = true;
	bool fieldHurtsCaster = true; // R-67

	[[nodiscard]] static PvpRules preset(PvpWorld world);
	[[nodiscard]] bool isHardcore() const;
	[[nodiscard]] bool isRetro() const;
};

/// Live facts the engine does not own. They are read on every decision and never cached (R-05).
class PvpView {
public:
	virtual ~PvpView() = default;

	[[nodiscard]] virtual bool sameParty(uint32_t first, uint32_t second) const = 0;
	[[nodiscard]] virtual bool sameGuild(uint32_t first, uint32_t second) const = 0;
	[[nodiscard]] virtual bool atWar(uint32_t first, uint32_t second) const = 0;
	[[nodiscard]] virtual bool guildInActiveWar(uint32_t player) const = 0;
	[[nodiscard]] virtual bool inProtectionZone(uint32_t player) const = 0;
	/// SKULL_RED, SKULL_BLACK or SKULL_NONE. The white skull belongs to the engine.
	[[nodiscard]] virtual Skulls_t persistentSkull(uint32_t player) const = 0;
	/// Unjustified kill records of a player, or nullptr when the player is not loaded.
	[[nodiscard]] virtual std::vector<Kill>* kills(uint32_t player) const = 0;
};

struct PvpAction {
	uint32_t attacker = 0;
	uint32_t victim = 0;
	PvpSource source = PvpSource::Direct;
	// For fields and summons these are the values stored when they were created (R-57, R-65, R-68).
	PvpMode_t mode = PVP_MODE_DOVE;
	bool secure = true;
};

struct PvpDecision {
	PvpResult result = PvpResult::RefuseProtected;
	bool justified = true;
	bool pzBlock = false;

	[[nodiscard]] bool applies() const {
		return result == PvpResult::Ok || result == PvpResult::FriendlyFire;
	}
};

struct PvpTactics {
	PvpMode_t mode = PVP_MODE_DOVE;
	bool secure = true;
};

struct PvpKillShare {
	uint32_t player = 0;
	double weight = 0;
	bool dealtDamage = false;
};

struct PvpDeathResult {
	std::vector<PvpKillShare> shares;
	std::vector<uint32_t> avengers; // R-33: consumed one revenge record on the victim
};

struct PvpKillTally {
	double day = 0;
	double week = 0;
	double month = 0;
};

/// Rules over stored kill records. One record is both a share of points and a revenge right (R-85).
namespace PvpKills {
	[[nodiscard]] bool hasRevenge(const std::vector<Kill> &killerRecords, uint32_t victim, int64_t nowMs, int64_t revengeMs);
	[[nodiscard]] bool hasAnyRevenge(const std::vector<Kill> &killerRecords, int64_t nowMs, int64_t revengeMs);
	bool consumeOldestRevenge(std::vector<Kill> &killerRecords, uint32_t victim, int64_t nowMs, int64_t revengeMs);
	[[nodiscard]] PvpKillTally tally(const std::vector<Kill> &records, int64_t nowMs);
	/// Skull after a new unjustified share (R-34, R-35, R-84).
	[[nodiscard]] Skulls_t skullAfterKill(const std::vector<Kill> &records, Skulls_t current, int64_t nowMs, const PvpRules &rules);
	/// Full life of a red or black skull, restarted by every new unjustified share (R-34, R-35). Zero otherwise.
	[[nodiscard]] int64_t skullDurationMs(Skulls_t skull, const PvpRules &rules);
}

struct PvpDeathPenalty {
	bool dropsEverything = false; // blessings and amulet of loss are ignored
	bool crippledRespawn = false; // 40 hit points and no mana
};

/// Death penalty by persistent skull (R-47, R-86).
[[nodiscard]] PvpDeathPenalty deathPenaltyFor(Skulls_t skull);

/// Splits one death into unjustified shares (R-83). `damage` holds every player damage dealer.
[[nodiscard]] std::vector<double> splitKillByDamage(const std::vector<double> &damage, uint8_t maxFullParticipants);

/**
 * The PvP rules of SPEC.md over an `AggressionGraph` and a small state per player. It stores player
 * GUIDs and timestamps only, so it never extends the lifetime of a gameplay object. All times are
 * milliseconds and are passed in by the caller. `PvpRules` is the spec's `PvpConfig`.
 */
class PvpEngine {
public:
	explicit PvpEngine(const PvpView &view) :
		m_view(view) { }

	PvpEngine(const PvpEngine &) = delete;
	PvpEngine &operator=(const PvpEngine &) = delete;

	void setRules(const PvpRules &rules);
	[[nodiscard]] const PvpRules &getRules() const;

	/// Resolves a mode/secure request from the client (R-51, R-54, R-58).
	[[nodiscard]] PvpTactics resolveTactics(const PvpTactics &current, PvpMode_t requestedMode, bool requestedSecure, Skulls_t persistentSkull) const;

	[[nodiscard]] PvpDecision evaluate(const PvpAction &action, int64_t now) const;
	void commit(const PvpAction &action, const PvpDecision &decision, int64_t now);
	PvpDecision tryHarm(const PvpAction &action, int64_t now);
	/// Judges every victim before recording anything, so one victim cannot change the next one's result.
	std::vector<PvpDecision> tryHarmArea(const PvpAction &action, const std::vector<uint32_t> &victims, int64_t now);
	void recordDamage(uint32_t attacker, uint32_t victim, uint32_t amount, int64_t now);
	/// A debuff without damage (paralyse, slow): counts like damage for assists (R-81) and white-hand healing (R-70a).
	void recordHarm(uint32_t attacker, uint32_t victim, int64_t now);
	/// R-14: casting a field that can damage players; only red fist gives a PZ block.
	void castField(uint32_t caster, PvpMode_t mode, int64_t now);

	/// R-70: `mode` is the helper's current hand mode; it decides whom they may heal or buff.
	[[nodiscard]] bool canSupport(uint32_t helper, uint32_t target, PvpMode_t mode, int64_t now) const;
	bool trySupport(uint32_t helper, uint32_t target, PvpMode_t mode, int64_t now);
	bool tryJoin(uint32_t joiner, uint32_t target, const PvpTactics &tactics, int64_t now);
	[[nodiscard]] bool canPush(uint32_t pusher, uint32_t target, int64_t now) const;

	PvpDeathResult judgeDeath(uint32_t victim, int64_t now);
	/// Death (R-87, R-87a): drops every fight, block and skull of the player and their part in any
	/// other player's death, so nothing from before the death can be charged to them later.
	void clearPlayer(uint32_t player);
	void login(uint32_t player, int64_t now);
	/// Drops everything that has expired and marks the affected players dirty.
	void sweep(int64_t now);

	[[nodiscard]] bool hasLiveEdge(uint32_t from, uint32_t to, int64_t now) const;
	[[nodiscard]] bool inAggression(uint32_t player, int64_t now) const;
	[[nodiscard]] bool sameSituation(uint32_t first, uint32_t second, int64_t now) const;
	[[nodiscard]] std::vector<uint32_t> opponentsOf(uint32_t player, int64_t now) const;
	[[nodiscard]] bool isJustified(uint32_t attacker, uint32_t victim, int64_t now) const;
	/// R-12, R-30: the victim attacked the attacker first. The player who opened the pair never defends
	/// themself against the victim's answer while their own edge lives.
	[[nodiscard]] bool defendsSelf(uint32_t attacker, uint32_t victim, int64_t now) const;
	[[nodiscard]] bool modeAllows(PvpMode_t mode, uint32_t attacker, uint32_t victim, int64_t now) const;
	[[nodiscard]] bool isLogoutBlocked(uint32_t player, int64_t now) const;
	[[nodiscard]] bool isPzBlocked(uint32_t player, int64_t now) const;
	[[nodiscard]] int64_t logoutBlockRemaining(uint32_t player, int64_t now) const;
	[[nodiscard]] bool hasWhiteSkull(uint32_t player, int64_t now) const;
	[[nodiscard]] Skulls_t globalSkull(uint32_t player, int64_t now) const;
	/// R-39: computed per viewer on demand, never stored.
	[[nodiscard]] Skulls_t viewerSkull(uint32_t viewer, uint32_t target, int64_t now) const;
	/// Frames table, R-20, R-23. Visual only: no rule reads it (R-22).
	[[nodiscard]] PvpFrame viewerFrame(uint32_t viewer, uint32_t target, int64_t now) const;
	[[nodiscard]] uint8_t damagePercentAgainst(uint32_t victim) const;

	/// Schedules a visual refresh for a player and everyone in the same situation.
	void markDirty(uint32_t player);
	/// Players whose skull or frames may have changed since the last call.
	[[nodiscard]] std::vector<uint32_t> takeDirty();
	/// Players whose logout or PZ block changed or was extended since the last call.
	[[nodiscard]] std::vector<uint32_t> takeBlocked();

private:
	struct Participation {
		int64_t lastAt = 0;
		bool unjustified = false;
		bool harmed = false; // dealt damage or blocked the victim (R-70)
		std::deque<std::pair<int64_t, uint32_t>> damage;
	};

	/// R-70: what a heal or buff on a player does.
	enum class SupportKind : uint8_t {
		Refused,
		Free, // the target is not fighting, or helps themselves
		Support, // helps a fighter: logout block, assist credit
		Join, // Support, and enters the fight against the target's attackers (R-70a)
	};

	struct State {
		int64_t logoutBlockUntil = 0;
		int64_t pzBlockUntil = 0;
		int64_t loginProtectionUntil = 0;
		int64_t supportedUntil = 0;
		bool white = false;
		std::unordered_map<uint32_t, std::vector<uint32_t>> joinedSides; // joined player -> opponents
		std::unordered_map<uint32_t, int64_t> assisted; // helped player -> last help
	};

	[[nodiscard]] bool isAlly(uint32_t first, uint32_t second) const;
	[[nodiscard]] bool isMarked(uint32_t player, int64_t now) const;
	[[nodiscard]] bool holdsRevenge(uint32_t victim, uint32_t killer, int64_t now) const;
	[[nodiscard]] bool attackedAllyOf(uint32_t attacker, uint32_t victim, int64_t now) const;
	[[nodiscard]] bool fightsAllyOf(uint32_t viewer, uint32_t target, int64_t now) const;
	[[nodiscard]] bool shareLiveOpponent(uint32_t first, uint32_t second, int64_t now) const;
	[[nodiscard]] bool hasJoined(uint32_t player, uint32_t joined, int64_t now) const;
	[[nodiscard]] bool attackedByOpponent(uint32_t target, int64_t now) const;
	[[nodiscard]] bool harmedByOpponent(uint32_t target, int64_t now) const;
	[[nodiscard]] SupportKind supportKind(uint32_t helper, uint32_t target, PvpMode_t mode, int64_t now) const;
	void joinAttackersByHealing(uint32_t helper, uint32_t target, PvpMode_t mode, int64_t now);
	[[nodiscard]] const State* findState(uint32_t player) const;
	/// Marks the player's whole situation. It is walked later, once for all marks, by resolveDirty().
	void markComponentDirty(uint32_t player);
	/// Must run before an edge is erased: erasing splits situations, and both halves need the refresh.
	void resolveDirty();
	void record(const PvpAction &action, const PvpDecision &decision, bool viaJoin, int64_t now);
	void extendLogoutBlock(uint32_t player, int64_t until);
	void extendPzBlock(uint32_t player, int64_t until);
	void giveWhiteSkull(uint32_t player);

	const PvpView &m_view;
	PvpRules m_rules;
	AggressionGraph m_graph;
	std::unordered_map<uint32_t, std::unordered_map<uint32_t, Participation>> m_participants; // by victim
	std::unordered_map<uint32_t, State> m_states;
	std::unordered_set<uint32_t> m_dirty;
	std::unordered_set<uint32_t> m_dirtySituations; // one or more players of each marked situation
	std::unordered_set<uint32_t> m_blocked;
};
