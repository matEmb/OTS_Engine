/**
 * Canary - A free and open-source MMORPG server emulator
 * Copyright (c) 2019-present OpenTibiaBR <opentibiabr@outlook.com>
 * Repository: https://github.com/opentibiabr/canary
 * License: https://github.com/opentibiabr/canary/blob/main/LICENSE
 * Contributors: https://github.com/opentibiabr/canary/graphs/contributors
 * Website: https://docs.opentibiabr.com/
 */

#include "creatures/players/components/pvp/pvp_engine.hpp"

#ifndef USE_PRECOMPILED_HEADERS
	#include <algorithm>
	#include <numeric>
	#include <ranges>
#endif

namespace {
	constexpr int64_t secondMs = 1000;
	constexpr int64_t dayMs = 24LL * 60 * 60 * secondMs;
	constexpr double fullShare = 1.0;
	constexpr double shareEpsilon = 1e-6;

	[[nodiscard]] bool isLiveRevenge(const Kill &kill, int64_t nowMs, int64_t revengeMs) {
		return kill.unavenged && nowMs - static_cast<int64_t>(kill.time) * secondMs < revengeMs;
	}

	/// R-75: effects that may hit an ally as friendly fire.
	[[nodiscard]] bool isAreaLike(PvpSource source) {
		return source == PvpSource::Area || source == PvpSource::Field || source == PvpSource::Chain;
	}

	/// R-14: a field cast outside red fist never gives a PZ block.
	[[nodiscard]] bool quietField(const PvpAction &action) {
		return action.source == PvpSource::Field && action.mode != PVP_MODE_RED_FIST;
	}
}

PvpRules PvpRules::preset(PvpWorld world) {
	PvpRules rules;
	rules.world = world;
	rules.expertModes = world == PvpWorld::Open;
	rules.frames = world == PvpWorld::Open || world == PvpWorld::Optional || world == PvpWorld::Hardcore;
	return rules;
}

bool PvpRules::isHardcore() const {
	return world == PvpWorld::Hardcore || world == PvpWorld::RetroHardcore;
}

bool PvpRules::isRetro() const {
	return world == PvpWorld::RetroOpen || world == PvpWorld::RetroHardcore;
}

bool PvpKills::hasRevenge(const std::vector<Kill> &killerRecords, uint32_t victim, int64_t nowMs, int64_t revengeMs) {
	return std::ranges::any_of(killerRecords, [&](const Kill &kill) {
		return kill.target == victim && isLiveRevenge(kill, nowMs, revengeMs);
	});
}

bool PvpKills::hasAnyRevenge(const std::vector<Kill> &killerRecords, int64_t nowMs, int64_t revengeMs) {
	return std::ranges::any_of(killerRecords, [&](const Kill &kill) {
		return isLiveRevenge(kill, nowMs, revengeMs);
	});
}

bool PvpKills::consumeOldestRevenge(std::vector<Kill> &killerRecords, uint32_t victim, int64_t nowMs, int64_t revengeMs) {
	Kill* oldest = nullptr;
	for (auto &kill : killerRecords) {
		if (kill.target == victim && isLiveRevenge(kill, nowMs, revengeMs) && (!oldest || kill.time < oldest->time)) {
			oldest = &kill;
		}
	}
	if (!oldest) {
		return false;
	}
	oldest->unavenged = false;
	return true;
}

PvpKillTally PvpKills::tally(const std::vector<Kill> &records, int64_t nowMs) {
	PvpKillTally result;
	for (const auto &kill : records) {
		const int64_t age = nowMs - static_cast<int64_t>(kill.time) * secondMs;
		if (age <= dayMs) {
			result.day += kill.weight;
		}
		if (age <= 7 * dayMs) {
			result.week += kill.weight;
		}
		if (age <= 30 * dayMs) {
			result.month += kill.weight;
		}
	}
	return result;
}

Skulls_t PvpKills::skullAfterKill(const std::vector<Kill> &records, Skulls_t current, int64_t nowMs, const PvpRules &rules) {
	if (current == SKULL_BLACK) {
		return SKULL_BLACK;
	}

	const auto kills = tally(records, nowMs);
	const auto reaches = [&](uint32_t factor) {
		const auto full = [factor](double value, uint32_t limit) {
			return limit > 0 && value + shareEpsilon >= static_cast<double>(factor) * limit;
		};
		return full(kills.day, rules.dayKillsToRed) || full(kills.week, rules.weekKillsToRed) || full(kills.month, rules.monthKillsToRed);
	};

	// The black bar only exists for a player who is already red.
	if (current == SKULL_RED) {
		return reaches(2) ? SKULL_BLACK : SKULL_RED;
	}
	return reaches(1) ? SKULL_RED : SKULL_NONE;
}

int64_t PvpKills::skullDurationMs(Skulls_t skull, const PvpRules &rules) {
	switch (skull) {
		case SKULL_RED:
			return rules.redMs;
		case SKULL_BLACK:
			return rules.blackMs;
		default:
			return 0;
	}
}

PvpDeathPenalty deathPenaltyFor(Skulls_t skull) {
	return { skull == SKULL_RED || skull == SKULL_BLACK, skull == SKULL_BLACK };
}

std::vector<double> splitKillByDamage(const std::vector<double> &damage, uint8_t maxFullParticipants) {
	std::vector<double> shares(damage.size(), 0.0);
	// Up to the limit the attackers split one kill (T-45). A larger group splits `limit` kills, with
	// nobody above one full share (T-46).
	double pool = damage.size() > maxFullParticipants ? maxFullParticipants : fullShare;
	std::vector<bool> capped(damage.size(), false);

	while (pool > shareEpsilon) {
		double openDamage = 0;
		for (size_t i = 0; i < damage.size(); ++i) {
			openDamage += capped[i] ? 0 : damage[i];
		}
		if (openDamage <= 0) {
			break;
		}

		bool cappedAny = false;
		for (size_t i = 0; i < damage.size(); ++i) {
			if (!capped[i] && pool * damage[i] / openDamage >= fullShare) {
				capped[i] = true;
				shares[i] = fullShare;
				cappedAny = true;
			}
		}
		if (!cappedAny) {
			for (size_t i = 0; i < damage.size(); ++i) {
				if (!capped[i]) {
					shares[i] = pool * damage[i] / openDamage;
				}
			}
			break;
		}

		pool = (damage.size() > maxFullParticipants ? maxFullParticipants : fullShare) - static_cast<double>(std::ranges::count(capped, true));
	}
	return shares;
}

void PvpEngine::setRules(const PvpRules &rules) {
	m_rules = rules;
	m_graph.setLifetime(rules.logoutBlockMs);
}

const PvpRules &PvpEngine::getRules() const {
	return m_rules;
}

PvpTactics PvpEngine::resolveTactics(const PvpTactics &current, PvpMode_t requestedMode, bool requestedSecure, Skulls_t persistentSkull) const {
	if (m_rules.isHardcore()) {
		return { PVP_MODE_RED_FIST, false };
	}

	if (!m_rules.expertModes) {
		// R-58: the classic switch is yellow hand (on) or red fist (off).
		const bool secure = requestedSecure || persistentSkull == SKULL_BLACK;
		return { secure ? PVP_MODE_YELLOW_HAND : PVP_MODE_RED_FIST, secure };
	}

	if (requestedMode == PVP_MODE_RED_FIST) {
		if (persistentSkull == SKULL_BLACK) {
			// R-54: refused; a player who turned black inside red fist falls back to yellow hand.
			return { current.mode == PVP_MODE_RED_FIST ? PVP_MODE_YELLOW_HAND : current.mode, true };
		}
		return { PVP_MODE_RED_FIST, false };
	}

	if (current.mode == PVP_MODE_RED_FIST) {
		// R-51: leaving red fist keeps secure mode off; only the player turns it back on.
		return { requestedMode, false };
	}
	return { requestedMode, requestedSecure };
}

bool PvpEngine::isAlly(uint32_t first, uint32_t second) const {
	return m_view.sameParty(first, second) || m_view.sameGuild(first, second);
}

const PvpEngine::State* PvpEngine::findState(uint32_t player) const {
	const auto it = m_states.find(player);
	return it != m_states.end() ? &it->second : nullptr;
}

bool PvpEngine::hasLiveEdge(uint32_t from, uint32_t to, int64_t now) const {
	return m_graph.hasLive(from, to, now);
}

std::vector<uint32_t> PvpEngine::opponentsOf(uint32_t player, int64_t now) const {
	return m_graph.opponentsOf(player, now);
}

bool PvpEngine::inAggression(uint32_t player, int64_t now) const {
	return m_graph.inAggression(player, now);
}

bool PvpEngine::sameSituation(uint32_t first, uint32_t second, int64_t now) const {
	return m_graph.sameSituation(first, second, now);
}

void PvpEngine::markComponentDirty(uint32_t player) {
	m_dirtySituations.emplace(player);
}

void PvpEngine::resolveDirty() {
	std::unordered_set<uint32_t> walked;
	for (const auto player : m_dirtySituations) {
		if (!walked.contains(player)) {
			walked.merge(m_graph.storedComponent(player));
		}
	}
	m_dirtySituations.clear();
	m_dirty.merge(walked);
}

bool PvpEngine::hasWhiteSkull(uint32_t player, int64_t now) const {
	const auto* state = findState(player);
	return state && state->white && now < state->logoutBlockUntil;
}

Skulls_t PvpEngine::globalSkull(uint32_t player, int64_t now) const {
	if (m_rules.isHardcore()) {
		return SKULL_NONE;
	}
	const auto persistent = m_view.persistentSkull(player);
	if (persistent == SKULL_RED || persistent == SKULL_BLACK) {
		return persistent;
	}
	return hasWhiteSkull(player, now) ? SKULL_WHITE : SKULL_NONE;
}

bool PvpEngine::isMarked(uint32_t player, int64_t now) const {
	return globalSkull(player, now) != SKULL_NONE;
}

bool PvpEngine::holdsRevenge(uint32_t victim, uint32_t killer, int64_t now) const {
	const auto* records = m_rules.isHardcore() ? nullptr : m_view.kills(killer);
	return records && PvpKills::hasRevenge(*records, victim, now, m_rules.revengeMs);
}

bool PvpEngine::hasJoined(uint32_t player, uint32_t joined, int64_t now) const {
	const auto* state = findState(player);
	if (!state) {
		return false;
	}
	const auto it = state->joinedSides.find(joined);
	return it != state->joinedSides.end() && std::ranges::any_of(it->second, [&](uint32_t opponent) {
		return hasLiveEdge(player, opponent, now);
	});
}

bool PvpEngine::attackedAllyOf(uint32_t attacker, uint32_t victim, int64_t now) const {
	return std::ranges::any_of(m_graph.outgoing(victim) | std::views::keys, [&](uint32_t target) {
		return target != attacker && hasLiveEdge(victim, target, now) && isAlly(attacker, target);
	});
}

bool PvpEngine::fightsAllyOf(uint32_t viewer, uint32_t target, int64_t now) const {
	const auto opponents = opponentsOf(target, now);
	return std::ranges::any_of(opponents, [&](uint32_t opponent) {
		return opponent != viewer && isAlly(viewer, opponent);
	});
}

bool PvpEngine::shareLiveOpponent(uint32_t first, uint32_t second, int64_t now) const {
	const auto opponents = opponentsOf(first, now);
	return std::ranges::any_of(opponents, [&](uint32_t opponent) {
		return opponent != second && (hasLiveEdge(second, opponent, now) || hasLiveEdge(opponent, second, now));
	});
}

bool PvpEngine::defendsSelf(uint32_t attacker, uint32_t victim, int64_t now) const {
	const auto* answer = m_graph.findLive(victim, attacker, now);
	if (!answer) {
		return false;
	}
	// A fight is opened by whoever's live edge is older. Their own later hits on the victim stay
	// unjustified, even after the victim hits back.
	const auto* own = m_graph.findLive(attacker, victim, now);
	return !own || own->firstAt > answer->firstAt;
}

bool PvpEngine::isJustified(uint32_t attacker, uint32_t victim, int64_t now) const {
	if (m_rules.isHardcore() || isMarked(victim, now) || defendsSelf(attacker, victim, now) || holdsRevenge(attacker, victim, now) || m_view.atWar(attacker, victim)) {
		return true;
	}

	// R-30, R-72: defending an ally or a joined player counts only if they were unmarked when attacked.
	return std::ranges::any_of(m_graph.outgoing(victim) | std::views::keys, [&](uint32_t target) {
		const auto* edge = m_graph.findLive(victim, target, now);
		return edge && !edge->victimWasMarked && (isAlly(attacker, target) || hasJoined(attacker, target, now));
	});
}

bool PvpEngine::modeAllows(PvpMode_t mode, uint32_t attacker, uint32_t victim, int64_t now) const {
	if (isAlly(attacker, victim)) {
		return false;
	}
	if (hasLiveEdge(victim, attacker, now)) {
		return true;
	}

	switch (mode) {
		case PVP_MODE_WHITE_HAND:
			return attackedAllyOf(attacker, victim, now) || m_view.atWar(attacker, victim);
		case PVP_MODE_YELLOW_HAND:
			return attackedAllyOf(attacker, victim, now) || m_view.atWar(attacker, victim) || isMarked(victim, now) || holdsRevenge(attacker, victim, now);
		case PVP_MODE_RED_FIST:
			return true;
		default:
			return false;
	}
}

PvpDecision PvpEngine::evaluate(const PvpAction &action, int64_t now) const {
	PvpDecision decision;
	const auto attacker = action.attacker;
	const auto victim = action.victim;
	if (attacker == 0 || victim == 0 || attacker == victim || m_view.inProtectionZone(attacker) || m_view.inProtectionZone(victim)) {
		return decision;
	}

	const auto* state = findState(attacker);
	if (state && now < state->loginProtectionUntil && !hasLiveEdge(victim, attacker, now)) {
		return decision;
	}

	if (isAlly(attacker, victim)) {
		if (isAreaLike(action.source) && shareLiveOpponent(attacker, victim, now)) {
			decision.result = PvpResult::FriendlyFire;
		}
		return decision;
	}

	if (m_rules.world == PvpWorld::Optional && !m_view.atWar(attacker, victim)) {
		return decision;
	}

	decision.justified = isJustified(attacker, victim, now);
	switch (action.source) {
		case PvpSource::Direct:
		case PvpSource::Debuff:
			// R-56: with secure mode on, a chosen target must be justified and allowed by the mode table.
			// With it off, anyone outside party and guild may be chosen. A fight already open between them
			// (the victim's edge makes the attack justified, the attacker's own edge continues it) stays
			// open whatever the switch says.
			if (action.secure && !hasLiveEdge(attacker, victim, now) && !(decision.justified && modeAllows(action.mode, attacker, victim, now))) {
				decision.result = PvpResult::RefuseSecure;
				return decision;
			}
			break;
		case PvpSource::Block:
			// R-50, R-60, R-62: only the blocker's mode decides, and dove never blocks. The mode only
			// opens a fight: once the pair is open, the blocker (or their wall) blocks in any mode.
			if (!m_graph.isOpened(attacker, victim, now) && (action.mode == PVP_MODE_DOVE || !modeAllows(action.mode, attacker, victim, now))) {
				decision.result = PvpResult::PassThrough;
				return decision;
			}
			break;
		case PvpSource::Area:
		case PvpSource::Field:
		case PvpSource::Summon:
		case PvpSource::Chain:
			// R-17, R-55: indirect harm opens a pair only in red fist (for fields and summons, the
			// stored mode). Otherwise it reaches only players already in aggression with the caster,
			// whatever mode it was cast in.
			if (action.mode != PVP_MODE_RED_FIST && !m_graph.isOpened(attacker, victim, now)) {
				decision.result = PvpResult::SkipMode;
				return decision;
			}
			break;
	}

	if (!decision.justified && globalSkull(attacker, now) == SKULL_BLACK) {
		decision.result = PvpResult::RefuseBlackSkull; // R-45
		return decision;
	}

	// R-12, R-13: no PZ block for self-defence, or for defending an ally in white hand or above.
	// R-14: a field gives a PZ block only when it was cast in red fist.
	const bool defendsAlly = action.mode != PVP_MODE_DOVE && attackedAllyOf(attacker, victim, now);
	decision.pzBlock = !defendsSelf(attacker, victim, now) && !defendsAlly && !quietField(action);
	decision.result = PvpResult::Ok;
	return decision;
}

void PvpEngine::extendLogoutBlock(uint32_t player, int64_t until) {
	auto &state = m_states[player];
	state.logoutBlockUntil = std::max(state.logoutBlockUntil, until);
	if (state.white) {
		// R-31: a white skull lasts as long as the logout block, and keeps the PZ block that long too.
		state.pzBlockUntil = std::max(state.pzBlockUntil, state.logoutBlockUntil);
	}
	m_blocked.emplace(player);
}

void PvpEngine::extendPzBlock(uint32_t player, int64_t until) {
	auto &state = m_states[player];
	state.pzBlockUntil = std::max(state.pzBlockUntil, until);
	m_blocked.emplace(player);
}

void PvpEngine::giveWhiteSkull(uint32_t player) {
	auto &state = m_states[player];
	if (!state.white) {
		state.white = true;
		markComponentDirty(player);
	}
	// R-31: a white-skulled player is always PZ-blocked, until the skull ends with the logout block.
	if (state.pzBlockUntil < state.logoutBlockUntil) {
		state.pzBlockUntil = state.logoutBlockUntil;
		m_blocked.emplace(player);
	}
}

void PvpEngine::record(const PvpAction &action, const PvpDecision &decision, bool viaJoin, int64_t now) {
	const auto attacker = action.attacker;
	const auto victim = action.victim;
	// R-01, R-82
	if (m_graph.touch(attacker, victim, now, decision.justified, isMarked(victim, now), viaJoin)) {
		markComponentDirty(attacker); // R-20: frames are redrawn when an edge appears
	}

	auto &participation = m_participants[victim][attacker];
	if (now - participation.lastAt > m_rules.deathWindowMs) {
		participation = {};
	}
	participation.lastAt = now;
	participation.unjustified = participation.unjustified || !decision.justified;
	participation.harmed = participation.harmed || action.source == PvpSource::Block || action.source == PvpSource::Debuff;

	const auto blockUntil = now + m_rules.logoutBlockMs;
	extendLogoutBlock(attacker, blockUntil);
	extendLogoutBlock(victim, blockUntil);
	const bool retroBlocks = m_rules.world == PvpWorld::RetroOpen && !quietField(action);
	if (decision.pzBlock || retroBlocks) {
		extendPzBlock(attacker, blockUntil);
	}
	if (retroBlocks) {
		extendPzBlock(victim, blockUntil);
	}
	if (!decision.justified) {
		giveWhiteSkull(attacker);
	}
}

void PvpEngine::commit(const PvpAction &action, const PvpDecision &decision, int64_t now) {
	if (decision.result == PvpResult::Ok) {
		record(action, decision, false, now);
	}
}

PvpDecision PvpEngine::tryHarm(const PvpAction &action, int64_t now) {
	const auto decision = evaluate(action, now);
	commit(action, decision, now);
	return decision;
}

std::vector<PvpDecision> PvpEngine::tryHarmArea(const PvpAction &action, const std::vector<uint32_t> &victims, int64_t now) {
	std::vector<PvpDecision> decisions;
	decisions.reserve(victims.size());
	auto single = action;
	for (const auto victim : victims) {
		single.victim = victim;
		decisions.emplace_back(evaluate(single, now));
	}
	for (size_t i = 0; i < victims.size(); ++i) {
		single.victim = victims[i];
		commit(single, decisions[i], now);
	}
	return decisions;
}

void PvpEngine::recordDamage(uint32_t attacker, uint32_t victim, uint32_t amount, int64_t now) {
	const auto victimIt = m_participants.find(victim);
	if (amount == 0 || victimIt == m_participants.end()) {
		return;
	}
	const auto it = victimIt->second.find(attacker);
	if (it == victimIt->second.end()) {
		return;
	}

	it->second.harmed = true;
	// One bucket per second bounds the history to the length of the death window.
	auto &damage = it->second.damage;
	if (!damage.empty() && now - damage.back().first < secondMs) {
		damage.back().second += amount;
	} else {
		damage.emplace_back(now, amount);
	}
	while (!damage.empty() && now - damage.front().first > m_rules.deathWindowMs) {
		damage.pop_front();
	}
}

void PvpEngine::recordHarm(uint32_t attacker, uint32_t victim, int64_t now) {
	const auto victimIt = m_participants.find(victim);
	if (victimIt == m_participants.end()) {
		return;
	}
	if (const auto it = victimIt->second.find(attacker); it != victimIt->second.end() && now - it->second.lastAt <= m_rules.deathWindowMs) {
		it->second.harmed = true;
	}
}

void PvpEngine::castField(uint32_t caster, PvpMode_t mode, int64_t now) {
	// R-14: only a field cast in red fist, even if nobody is hit. On an Optional world fields cannot hurt players.
	if (m_rules.world == PvpWorld::Optional || mode != PVP_MODE_RED_FIST) {
		return;
	}
	extendPzBlock(caster, now + m_rules.logoutBlockMs);
}

bool PvpEngine::attackedByOpponent(uint32_t target, int64_t now) const {
	const auto opponents = opponentsOf(target, now);
	return std::ranges::any_of(opponents, [&](uint32_t opponent) {
		return hasLiveEdge(opponent, target, now);
	});
}

bool PvpEngine::harmedByOpponent(uint32_t target, int64_t now) const {
	const auto victimIt = m_participants.find(target);
	if (victimIt == m_participants.end()) {
		return false;
	}
	return std::ranges::any_of(victimIt->second, [&](const auto &entry) {
		return entry.second.harmed && hasLiveEdge(entry.first, target, now);
	});
}

PvpEngine::SupportKind PvpEngine::supportKind(uint32_t helper, uint32_t target, PvpMode_t mode, int64_t now) const {
	if (helper == target || m_rules.supportRule == PvpSupportRule::Retail || !inAggression(target, now)) {
		return SupportKind::Free;
	}
	// Healing someone you fight helps nobody against you: allowed, and it changes nothing.
	if (hasLiveEdge(helper, target, now) || hasLiveEdge(target, helper, now)) {
		return SupportKind::Free;
	}
	if (m_rules.supportRule == PvpSupportRule::AnyAggression) {
		return inAggression(helper, now) ? SupportKind::Support : SupportKind::Refused;
	}

	// Already on the target's side: any mode may help.
	const auto opponents = opponentsOf(target, now);
	if (hasJoined(helper, target, now) || std::ranges::any_of(opponents, [&](uint32_t opponent) { return hasLiveEdge(helper, opponent, now); })) {
		return SupportKind::Support;
	}

	// R-70a: an outsider's mode decides. An unmarked party or guild member under attack can be defended.
	const bool defendsAlly = isAlly(helper, target) && !isMarked(target, now);
	switch (mode) {
		case PVP_MODE_WHITE_HAND:
			// Only once an attacker really damaged or blocked them; this joins nobody.
			return defendsAlly && harmedByOpponent(target, now) ? SupportKind::Support : SupportKind::Refused;
		case PVP_MODE_YELLOW_HAND:
			if (isMarked(target, now)) {
				return SupportKind::Support;
			}
			return defendsAlly && attackedByOpponent(target, now) ? SupportKind::Join : SupportKind::Refused;
		case PVP_MODE_RED_FIST:
			return defendsAlly && attackedByOpponent(target, now) ? SupportKind::Join : SupportKind::Support;
		default:
			return SupportKind::Refused; // dove helps only inside its own fight
	}
}

void PvpEngine::joinAttackersByHealing(uint32_t helper, uint32_t target, PvpMode_t mode, int64_t now) {
	// R-70a: the helper enters the fight against every attacker of the target they may justly attack.
	// That gives the helper a yellow skull for those attackers but never a skull of their own. The PZ
	// block comes only from healing a PZ-blocked player (trySupport).
	std::vector<uint32_t> joined;
	for (const auto opponent : opponentsOf(target, now)) {
		if (!hasLiveEdge(opponent, target, now)) {
			continue;
		}
		const PvpAction action { helper, opponent, PvpSource::Direct, mode, mode != PVP_MODE_RED_FIST };
		auto decision = evaluate(action, now);
		if (decision.result != PvpResult::Ok || !decision.justified) {
			continue;
		}
		decision.pzBlock = false;
		record(action, decision, true, now);
		joined.emplace_back(opponent);
	}
	if (!joined.empty()) {
		auto &side = m_states[helper].joinedSides[target];
		side.insert(side.end(), joined.begin(), joined.end());
	}
}

bool PvpEngine::canSupport(uint32_t helper, uint32_t target, PvpMode_t mode, int64_t now) const {
	return supportKind(helper, target, mode, now) != SupportKind::Refused;
}

bool PvpEngine::trySupport(uint32_t helper, uint32_t target, PvpMode_t mode, int64_t now) {
	const auto kind = supportKind(helper, target, mode, now);
	if (kind == SupportKind::Refused) {
		return false;
	}
	if (kind == SupportKind::Free) {
		return true;
	}

	if (kind == SupportKind::Join) {
		joinAttackersByHealing(helper, target, mode, now);
	}
	extendLogoutBlock(helper, now + m_rules.logoutBlockMs);
	// Helping a player who is PZ-blocked (an aggressor) PZ-blocks the helper; defending does not.
	if (isPzBlocked(target, now)) {
		extendPzBlock(helper, now + m_rules.logoutBlockMs);
	}
	auto &state = m_states[helper];
	if (now >= state.supportedUntil) {
		m_dirty.emplace(helper);
	}
	state.supportedUntil = now + m_rules.logoutBlockMs;
	state.assisted[target] = now;
	return true;
}

bool PvpEngine::tryJoin(uint32_t joiner, uint32_t target, const PvpTactics &tactics, int64_t now) {
	// R-72: only a party or guild member's fight can be joined.
	const auto opponents = opponentsOf(target, now);
	if (joiner == target || !isAlly(joiner, target) || opponents.empty() || m_view.inProtectionZone(joiner) || hasLiveEdge(joiner, target, now) || hasLiveEdge(target, joiner, now)) {
		return false;
	}

	std::vector<std::pair<PvpAction, PvpDecision>> actions;
	for (const auto opponent : opponents) {
		const PvpAction action { joiner, opponent, PvpSource::Direct, tactics.mode, tactics.secure };
		const auto decision = evaluate(action, now);
		if (decision.result != PvpResult::Ok) {
			return false;
		}
		actions.emplace_back(action, decision);
	}

	for (const auto &[action, decision] : actions) {
		record(action, decision, true, now);
	}
	m_states[joiner].joinedSides[target] = opponents;
	return true;
}

bool PvpEngine::canPush(uint32_t pusher, uint32_t target, int64_t now) const {
	return pusher == target || !m_rules.frames || !inAggression(target, now) || sameSituation(pusher, target, now);
}

PvpDeathResult PvpEngine::judgeDeath(uint32_t victim, int64_t now) {
	PvpDeathResult result;
	const auto victimIt = m_participants.find(victim);
	if (victimIt == m_participants.end()) {
		return result;
	}

	std::vector<uint32_t> dealers;
	std::vector<double> damage;
	std::vector<uint32_t> assistants;
	const auto addAssistant = [&](uint32_t player) {
		if (player != victim && std::ranges::find(dealers, player) == dealers.end() && std::ranges::find(assistants, player) == assistants.end()) {
			assistants.emplace_back(player);
		}
	};

	for (const auto &[player, participation] : victimIt->second) {
		double total = 0;
		for (const auto &[time, amount] : participation.damage) {
			total += now - time <= m_rules.deathWindowMs ? amount : 0;
		}
		if (total > 0) {
			dealers.emplace_back(player);
			damage.emplace_back(total);
		}
	}

	if (!dealers.empty() && !m_rules.isHardcore()) {
		const auto isCharged = [&](uint32_t player) {
			const auto it = victimIt->second.find(player);
			return it != victimIt->second.end() && it->second.unjustified && now - it->second.lastAt <= m_rules.deathWindowMs && !m_view.atWar(player, victim);
		};

		const auto split = splitKillByDamage(damage, m_rules.maxFullParticipants);
		for (size_t i = 0; i < dealers.size(); ++i) {
			if (isCharged(dealers[i])) {
				result.shares.push_back({ dealers[i], split[i], true });
			}
		}

		// R-63, R-81: blocks and debuffs without damage. Only opening the fight (targeting from a
		// distance, joining) is no part in the kill.
		for (const auto &[player, participation] : victimIt->second) {
			if (participation.harmed && isCharged(player)) {
				addAssistant(player);
			}
		}
		// R-73: help given to an unjustified killer.
		const auto killers = result.shares;
		for (const auto &[helper, state] : m_states) {
			const bool ownGuildAtWar = m_view.sameGuild(helper, victim) && m_view.guildInActiveWar(helper);
			if (!ownGuildAtWar && std::ranges::any_of(killers, [&](const PvpKillShare &killer) {
					const auto it = state.assisted.find(killer.player);
					return it != state.assisted.end() && now - it->second <= m_rules.deathWindowMs;
				})) {
				addAssistant(helper);
			}
		}
		for (const auto player : assistants) {
			result.shares.push_back({ player, m_rules.assistWeight, false });
		}

		const double total = std::accumulate(result.shares.begin(), result.shares.end(), 0.0, [](double sum, const PvpKillShare &share) {
			return sum + share.weight;
		});
		if (total > m_rules.maxFullParticipants) {
			for (auto &share : result.shares) {
				share.weight *= m_rules.maxFullParticipants / total;
			}
		}
	}

	if (auto* records = m_view.kills(victim)) {
		for (const auto dealer : dealers) {
			if (PvpKills::consumeOldestRevenge(*records, dealer, now, m_rules.revengeMs)) {
				result.avengers.emplace_back(dealer);
			}
		}
	}

	// R-15: the killers are blocked for longer and keep the white skull for that time.
	for (const auto &share : result.shares) {
		if (share.dealtDamage) {
			extendLogoutBlock(share.player, now + m_rules.killerBlockMs);
			extendPzBlock(share.player, now + m_rules.killerBlockMs);
			giveWhiteSkull(share.player);
		}
	}
	return result;
}

void PvpEngine::clearPlayer(uint32_t player) {
	markComponentDirty(player);
	resolveDirty();
	m_graph.erasePlayer(player); // R-87
	m_participants.erase(player);
	// R-87a: death also ends the player's part in other players' deaths. A kill their team lands later
	// gives them no share, no skull and no block.
	std::erase_if(m_participants, [player](auto &entry) {
		entry.second.erase(player);
		return entry.second.empty();
	});
	m_states.erase(player);
	m_blocked.emplace(player);
}

void PvpEngine::login(uint32_t player, int64_t now) {
	m_states[player].loginProtectionUntil = now + m_rules.loginProtectionMs;
	m_dirty.emplace(player);
	m_blocked.emplace(player);
}

void PvpEngine::sweep(int64_t now) {
	// R-02: dead edges are removed. Mark first: erasing splits the situation, and both halves need a
	// refresh (R-04, R-20).
	const auto expired = m_graph.expiredEdges(now);
	for (const auto &[from, to] : expired) {
		markComponentDirty(from);
	}
	resolveDirty();
	for (const auto &[from, to] : expired) {
		m_graph.erase(from, to);
	}

	std::erase_if(m_participants, [&](auto &entry) {
		std::erase_if(entry.second, [&](const auto &participant) {
			return now - participant.second.lastAt > m_rules.deathWindowMs;
		});
		return entry.second.empty();
	});

	std::erase_if(m_states, [&](auto &entry) {
		auto &[player, state] = entry;
		if (state.logoutBlockUntil != 0 && now >= state.logoutBlockUntil) {
			state.logoutBlockUntil = 0;
			m_blocked.emplace(player);
			if (state.white) {
				// Opponents see a yellow skull only while this player is marked.
				markComponentDirty(player);
				state.white = false;
			}
		}
		if (state.pzBlockUntil != 0 && now >= state.pzBlockUntil) {
			state.pzBlockUntil = 0;
			m_blocked.emplace(player);
		}
		if (state.supportedUntil != 0 && now >= state.supportedUntil) {
			state.supportedUntil = 0;
			m_dirty.emplace(player);
		}
		std::erase_if(state.assisted, [&](const auto &assist) {
			return now - assist.second > m_rules.deathWindowMs;
		});
		std::erase_if(state.joinedSides, [&](const auto &side) {
			return !hasJoined(player, side.first, now);
		});
		return state.logoutBlockUntil == 0 && state.pzBlockUntil == 0 && state.supportedUntil == 0 && now >= state.loginProtectionUntil && state.assisted.empty() && state.joinedSides.empty();
	});
}

bool PvpEngine::isLogoutBlocked(uint32_t player, int64_t now) const {
	return logoutBlockRemaining(player, now) > 0;
}

int64_t PvpEngine::logoutBlockRemaining(uint32_t player, int64_t now) const {
	const auto* state = findState(player);
	return state ? std::max<int64_t>(0, state->logoutBlockUntil - now) : 0;
}

bool PvpEngine::isPzBlocked(uint32_t player, int64_t now) const {
	const auto* state = findState(player);
	return state && now < state->pzBlockUntil;
}

Skulls_t PvpEngine::viewerSkull(uint32_t viewer, uint32_t target, int64_t now) const {
	// R-39: black, red, white, orange (T killed V, R-33), yellow (R-32), green.
	if (m_rules.isHardcore()) {
		return SKULL_NONE;
	}

	if (const auto skull = globalSkull(target, now); skull != SKULL_NONE) {
		return skull;
	}
	if (viewer == target) {
		const auto* records = m_view.kills(target);
		if (records && PvpKills::hasAnyRevenge(*records, now, m_rules.revengeMs)) {
			return SKULL_ORANGE;
		}
	} else if (holdsRevenge(viewer, target, now)) {
		return SKULL_ORANGE;
	} else if (hasLiveEdge(target, viewer, now) && (isMarked(viewer, now) || holdsRevenge(target, viewer, now))) {
		return SKULL_YELLOW;
	}

	if (m_view.sameParty(viewer, target) || (m_view.sameGuild(viewer, target) && m_view.guildInActiveWar(viewer))) {
		return SKULL_GREEN;
	}
	return SKULL_NONE;
}

PvpFrame PvpEngine::viewerFrame(uint32_t viewer, uint32_t target, int64_t now) const {
	if (!m_rules.frames || !inAggression(target, now)) {
		return PvpFrame::None;
	}
	// R-23: an edge frames both of its players, whichever direction it has.
	if (viewer == target || m_graph.isOpened(viewer, target, now)) {
		return PvpFrame::Yellow;
	}

	const bool inViewerSituation = sameSituation(viewer, target, now);
	const auto* state = findState(target);
	if (inViewerSituation && state && now < state->supportedUntil) {
		return PvpFrame::Yellow; // R-71
	}
	if (fightsAllyOf(viewer, target, now)) {
		return PvpFrame::Orange;
	}
	// Two players of one situation who share no edge get no frame from each other.
	return inViewerSituation ? PvpFrame::None : PvpFrame::Brown;
}

uint8_t PvpEngine::damagePercentAgainst(uint32_t victim) const {
	return m_view.persistentSkull(victim) == SKULL_BLACK ? 100 : m_rules.damagePercent;
}

void PvpEngine::markDirty(uint32_t player) {
	markComponentDirty(player);
}

std::vector<uint32_t> PvpEngine::takeDirty() {
	resolveDirty();
	std::vector<uint32_t> dirty(m_dirty.begin(), m_dirty.end());
	m_dirty.clear();
	return dirty;
}

std::vector<uint32_t> PvpEngine::takeBlocked() {
	std::vector<uint32_t> blocked(m_blocked.begin(), m_blocked.end());
	m_blocked.clear();
	return blocked;
}
