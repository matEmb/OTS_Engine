/**
 * Canary - A free and open-source MMORPG server emulator
 * Copyright (c) 2019-present OpenTibiaBR <opentibiabr@outlook.com>
 * Repository: https://github.com/opentibiabr/canary
 * License: https://github.com/opentibiabr/canary/blob/main/LICENSE
 * Contributors: https://github.com/opentibiabr/canary/graphs/contributors
 * Website: https://docs.opentibiabr.com/
 */

#include "creatures/players/components/pvp/pvp_service.hpp"

#include "config/configmanager.hpp"
#include "creatures/combat/combat.hpp"
#include "creatures/creature.hpp"
#include "creatures/monsters/monster.hpp"
#include "creatures/players/components/pvp/expert_pvp.hpp"
#include "creatures/players/grouping/groups.hpp"
#include "creatures/players/grouping/guild.hpp"
#include "creatures/players/grouping/party.hpp"
#include "creatures/players/player.hpp"
#include "database/database.hpp"
#include "game/game.hpp"
#include "game/scheduling/dispatcher.hpp"
#include "items/item.hpp"
#include "items/tile.hpp"
#include "map/spectators.hpp"
#include "utils/tools.hpp"

#ifndef USE_PRECOMPILED_HEADERS
	#include <utility>
#endif

namespace {
	// Long enough to outlive any field, summon or condition a player can leave behind.
	constexpr int64_t offlineRelationsMs = 30LL * 60 * 1000;
	// Redrawing a fight costs fighters times viewers, so attacks landing together share one redraw.
	constexpr uint32_t appearanceDelayMs = 100;

	[[nodiscard]] std::shared_ptr<Player> ownerOf(const std::shared_ptr<Creature> &creature) {
		if (!creature) {
			return nullptr;
		}
		if (const auto &player = creature->getPlayer()) {
			return player;
		}
		const auto &master = creature->getMaster();
		return master ? master->getPlayer() : nullptr;
	}

	[[nodiscard]] bool isFamiliar(const std::shared_ptr<Creature> &creature) {
		const auto &monster = creature ? creature->getMonster() : nullptr;
		return monster && monster->isFamiliar();
	}

	/// Staff characters neither take part in PvP nor change its state.
	[[nodiscard]] bool ignoresPvp(const std::shared_ptr<Player> &player) {
		const auto &group = player->getGroup();
		return !group || group->access || player->hasFlag(PlayerFlags_t::NotGainInFight);
	}

	[[nodiscard]] bool isProtectedByLevel(const std::shared_ptr<Player> &attacker, const std::shared_ptr<Player> &victim) {
		if (attacker) {
			return Combat::isProtected(attacker, victim);
		}
		return victim->getLevel() < static_cast<uint32_t>(g_configManager().getNumber(PROTECTION_LEVEL));
	}

	[[nodiscard]] CreatureMark_t toCreatureMark(PvpFrame frame) {
		switch (frame) {
			case PvpFrame::Yellow:
				return CREATURE_MARK_YELLOW;
			case PvpFrame::Orange:
				return CREATURE_MARK_ORANGE;
			case PvpFrame::Brown:
				return CREATURE_MARK_BROWN;
			default:
				return CREATURE_MARK_UNMARKED;
		}
	}

	[[nodiscard]] PvpSupportRule supportRuleFromName(const std::string &name) {
		const auto rule = asLowerCaseString(name);
		if (rule == "any-aggression") {
			return PvpSupportRule::AnyAggression;
		}
		return rule == "retail" ? PvpSupportRule::Retail : PvpSupportRule::SameSide;
	}
}

PvpService::PvpService() = default;

PvpWorld PvpService::worldFromName(std::string_view worldType) {
	const auto name = asLowerCaseString(std::string(worldType));
	if (name == "expert-pvp") {
		return PvpWorld::Open;
	}
	if (name == "no-pvp") {
		return PvpWorld::Optional;
	}
	if (name == "pvp-enforced") {
		return PvpWorld::Hardcore;
	}
	return name == "retro-pvp-enforced" ? PvpWorld::RetroHardcore : PvpWorld::RetroOpen;
}

void PvpService::reloadRules() {
	const auto number = [](ConfigKey_t key) {
		return static_cast<int64_t>(std::max<int32_t>(0, g_configManager().getNumber(key)));
	};

	auto rules = PvpRules::preset(worldFromName(g_configManager().getString(WORLD_TYPE)));
	rules.logoutBlockMs = number(PZ_LOCKED);
	rules.killerBlockMs = number(WHITE_SKULL_TIME);
	rules.loginProtectionMs = number(LOGIN_PROTECTION_TIME);
	rules.revengeMs = number(ORANGE_SKULL_DURATION) * 24 * 60 * 60 * 1000;
	rules.redMs = number(RED_SKULL_DURATION) * 24 * 60 * 60 * 1000;
	rules.blackMs = number(BLACK_SKULL_DURATION) * 24 * 60 * 60 * 1000;
	rules.damagePercent = static_cast<uint8_t>(std::min<int64_t>(100, number(PVP_DAMAGE_PERCENT)));
	rules.assistWeight = std::clamp(static_cast<double>(g_configManager().getFloat(PVP_ASSIST_WEIGHT)), 0.0, 1.0);
	rules.maxFullParticipants = static_cast<uint8_t>(std::clamp<int64_t>(number(PVP_MAX_FULL_PARTICIPANTS), 1, 255));
	rules.dayKillsToRed = static_cast<uint32_t>(number(DAY_KILLS_TO_RED));
	rules.weekKillsToRed = static_cast<uint32_t>(number(WEEK_KILLS_TO_RED));
	rules.monthKillsToRed = static_cast<uint32_t>(number(MONTH_KILLS_TO_RED));
	rules.supportRule = supportRuleFromName(g_configManager().getString(PVP_SUPPORT_RULE));
	rules.frames = rules.frames && g_configManager().getBoolean(PVP_FRAMES_ENABLED);
	// R-67: on by default; only Hardcore worlds ignore a config that turns it off.
	rules.fieldHurtsCaster = rules.isHardcore() || g_configManager().getBoolean(PVP_FIELD_HURTS_CASTER);
	m_engine.setRules(rules);
}

const PvpRules &PvpService::getRules() const {
	return m_engine.getRules();
}

void PvpService::tick() {
	const auto now = OTSYS_TIME();
	reloadRules();
	m_engine.sweep(now);
	std::erase_if(m_offline, [now](const auto &entry) {
		return now >= entry.second.expiresAt;
	});
	std::erase_if(m_fields, [](auto &entry) {
		std::erase_if(entry.second, [](const std::weak_ptr<Item> &field) {
			return field.expired();
		});
		return entry.second.empty();
	});
	flush();
}

void PvpService::flush() {
	const auto now = OTSYS_TIME();
	for (const auto guid : m_engine.takeBlocked()) {
		if (const auto &player = findPlayer(guid)) {
			player->applyPvpBlocks(m_engine.logoutBlockRemaining(guid, now), m_engine.isPzBlocked(guid, now));
		}
	}

	const auto dirty = m_engine.takeDirty();
	// Stored skulls first, so nobody is drawn from a half-updated situation.
	for (const auto guid : dirty) {
		if (const auto &player = findPlayer(guid)) {
			player->syncWhiteSkull(m_engine.hasWhiteSkull(guid, now) && !getRules().isHardcore());
		}
	}

	const bool scheduled = !m_pendingAppearance.empty();
	for (const auto guid : dirty) {
		if (const auto &player = findPlayer(guid); player && player->getTile()) {
			m_pendingAppearance.emplace(guid);
		}
	}
	if (scheduled || m_pendingAppearance.empty()) {
		return;
	}
	const auto eventId = g_dispatcher().scheduleEvent(
		appearanceDelayMs, [] { g_game().pvp().sendPendingAppearance(); }, "PvpService::sendPendingAppearance"
	);
	if (eventId == 0) {
		sendPendingAppearance();
	}
}

void PvpService::sendPendingAppearance() {
	// Players are looked up again: anyone may have died or logged out since the redraw was scheduled.
	const auto pending = std::exchange(m_pendingAppearance, {});
	for (const auto guid : pending) {
		if (const auto &player = findPlayer(guid)) {
			refreshAppearance(player);
		}
	}
}

void PvpService::trackPlayer(const std::shared_ptr<Player> &player) {
	if (!player || player->getGUID() == 0) {
		return;
	}
	m_players[player->getGUID()] = player;
	m_offline.erase(player->getGUID());
}

void PvpService::untrackPlayer(const std::shared_ptr<Player> &player) {
	if (!player) {
		return;
	}

	const auto guid = player->getGUID();
	const auto it = m_players.find(guid);
	if (it == m_players.end() || it->second.lock() != player) {
		return;
	}

	// R-66: fields keep sparing the owner's guild after the owner has logged out.
	if (const auto guildId = guildOf(guid); guildId != 0) {
		m_offline[guid] = { guildId, warsOf(guid), OTSYS_TIME() + offlineRelationsMs };
	}
	m_players.erase(it);
}

void PvpService::onLogin(const std::shared_ptr<Player> &player) {
	m_engine.login(player->getGUID(), OTSYS_TIME());
	flush();
}

void PvpService::onRelationsChanged(const std::shared_ptr<Player> &player) {
	if (!player || !findPlayer(player->getGUID())) {
		return;
	}

	m_engine.markDirty(player->getGUID());
	flush();
	if (!player->getTile()) {
		return;
	}
	for (const auto &spectator : Spectators().find<Player>(player->getPosition(), true)) {
		const auto &other = spectator->getPlayer();
		if (other && other != player) {
			sendAppearance(player, other);
		}
	}
}

void PvpService::refreshPlayer(const std::shared_ptr<Player> &player) {
	if (player && findPlayer(player->getGUID())) {
		m_engine.markDirty(player->getGUID());
		flush();
	}
}

PvpTactics PvpService::tacticsOf(const std::shared_ptr<Creature> &creature) const {
	const auto &rules = getRules();
	if (const auto &player = creature ? creature->getPlayer() : nullptr) {
		const auto mode = player->getPvpMode();
		if (rules.expertModes) {
			return { mode, mode != PVP_MODE_RED_FIST && player->hasSecureMode() };
		}
		return m_engine.resolveTactics({ mode, player->hasSecureMode() }, mode, player->hasSecureMode(), player->getSkull());
	}

	if (rules.isHardcore()) {
		return { PVP_MODE_RED_FIST, false };
	}
	return creature ? creature->getSummonTactics() : PvpTactics {};
}

void PvpService::restoreTactics(const std::shared_ptr<Player> &player, bool hasExpertClient) const {
	if (!getRules().expertModes) {
		return;
	}

	// R-58: a client without expert controls starts with the secure switch on.
	auto mode = hasExpertClient ? player->getPvpMode() : PVP_MODE_YELLOW_HAND;
	if (mode == PVP_MODE_RED_FIST && player->getSkull() == SKULL_BLACK) {
		mode = PVP_MODE_YELLOW_HAND;
	}
	player->setPvpMode(mode);
	player->setSecureMode(mode != PVP_MODE_RED_FIST);
}

void PvpService::requestTactics(const std::shared_ptr<Player> &player, PvpMode_t mode, bool secure) {
	const auto current = PvpTactics { player->getPvpMode(), player->hasSecureMode() };
	const auto resolved = m_engine.resolveTactics(current, mode, secure, player->getSkull());

	player->setSecureMode(resolved.secure);
	if (!getRules().expertModes) {
		if (resolved.secure != secure) {
			player->sendFightModes();
		}
		return;
	}

	player->setPvpMode(resolved.mode);
	if (resolved.mode != mode || resolved.secure != secure) {
		player->sendFightModes();
	}
	if (resolved.mode != current.mode && player->getTile()) {
		// R-60: the blocker's mode decides who can walk through them.
		g_game().updateCreatureWalkthrough(player);
	}
}

PvpHarm PvpService::judgeHarm(const std::shared_ptr<Creature> &attacker, const std::shared_ptr<Creature> &target, PvpSource source) const {
	PvpHarm harm;
	const auto attackerOwner = ownerOf(attacker);
	const auto targetOwner = ownerOf(target);
	if (!attackerOwner || !targetOwner || ignoresPvp(attackerOwner) || ignoresPvp(targetOwner) || Combat::isInPvpZone(attacker, target)) {
		return harm;
	}

	const auto tactics = tacticsOf(attacker);
	if (attackerOwner == targetOwner) {
		// R-69: a player may always hit their own summon, in any mode and with secure on, but never
		// their own familiar. Nothing is recorded.
		if (attacker->getPlayer() && !target->getPlayer()) {
			harm.managed = true;
			harm.decision.result = isFamiliar(target) ? PvpResult::RefuseProtected : PvpResult::Ok;
		}
		return harm;
	}

	harm.managed = true;
	harm.action = {
		attackerOwner->getGUID(),
		targetOwner->getGUID(),
		attacker->getPlayer() || source == PvpSource::Area ? source : PvpSource::Summon,
		tactics.mode,
		tactics.secure,
	};
	harm.decision = m_engine.evaluate(harm.action, OTSYS_TIME());
	if (harm.decision.result == PvpResult::FriendlyFire && !target->getPlayer()) {
		harm.decision.result = PvpResult::RefuseProtected; // R-76
	}
	return harm;
}

void PvpService::commit(const PvpHarm &harm) {
	if (harm.managed && harm.action.attacker != harm.action.victim) {
		m_engine.commit(harm.action, harm.decision, OTSYS_TIME());
	}
}

bool PvpService::tryHarm(const std::shared_ptr<Creature> &attacker, const std::shared_ptr<Creature> &target, PvpSource source) {
	const auto harm = judgeHarm(attacker, target, source);
	if (!harm.applies()) {
		return false;
	}
	commit(harm);
	flush();
	return true;
}

ReturnValue PvpService::canHarm(const std::shared_ptr<Creature> &attacker, const std::shared_ptr<Creature> &target, PvpSource source) const {
	const auto harm = judgeHarm(attacker, target, source);
	if (harm.applies()) {
		return RETURNVALUE_NOERROR;
	}
	if (harm.decision.result == PvpResult::RefuseSecure) {
		return RETURNVALUE_TURNSECUREMODETOATTACKUNMARKEDPLAYERS;
	}
	return target->getPlayer() ? RETURNVALUE_YOUMAYNOTATTACKTHISPLAYER : RETURNVALUE_YOUMAYNOTATTACKTHISCREATURE;
}

void PvpService::recordDamage(const std::shared_ptr<Creature> &attacker, uint32_t ownerGuid, const std::shared_ptr<Creature> &target, int32_t amount) {
	const auto &victim = target ? target->getPlayer() : nullptr;
	if (!victim || amount <= 0) {
		return;
	}
	const auto owner = ownerOf(attacker);
	m_engine.recordDamage(owner ? owner->getGUID() : ownerGuid, victim->getGUID(), static_cast<uint32_t>(amount), OTSYS_TIME());
}

void PvpService::recordHarm(const std::shared_ptr<Creature> &attacker, const std::shared_ptr<Creature> &target) {
	const auto &victim = target ? target->getPlayer() : nullptr;
	const auto owner = ownerOf(attacker);
	if (victim && owner && owner != victim) {
		m_engine.recordHarm(owner->getGUID(), victim->getGUID(), OTSYS_TIME());
	}
}

uint8_t PvpService::damagePercent(const std::shared_ptr<Creature> &attacker, uint32_t ownerGuid, const std::shared_ptr<Creature> &target) const {
	const auto &victim = target ? target->getPlayer() : nullptr;
	const auto owner = ownerOf(attacker);
	const auto attackerGuid = owner ? owner->getGUID() : ownerGuid;
	if (!victim || attackerGuid == 0 || attackerGuid == victim->getGUID()) {
		return 100;
	}
	return m_engine.damagePercentAgainst(victim->getGUID());
}

void PvpService::castField(const std::shared_ptr<Creature> &caster) {
	const auto owner = ownerOf(caster);
	if (!owner || ignoresPvp(owner)) {
		return;
	}
	m_engine.castField(owner->getGUID(), tacticsOf(owner).mode, OTSYS_TIME());
	flush();
}

PvpHarm PvpService::judgeField(const ExpertFieldContext &field, const std::shared_ptr<Creature> &creature) const {
	const auto victim = ownerOf(creature);
	PvpHarm harm { true, { field.ownerGuid, victim->getGUID(), PvpSource::Field, field.ownerMode, field.ownerSecure }, {} };
	harm.decision = m_engine.evaluate(harm.action, OTSYS_TIME());
	if (harm.decision.result == PvpResult::FriendlyFire && !creature->getPlayer()) {
		harm.decision.result = PvpResult::RefuseProtected;
	}
	return harm;
}

PvpFieldHit PvpService::stepInField(const ExpertFieldContext &field, const std::shared_ptr<Creature> &creature) {
	const auto victim = ownerOf(creature);
	if (!field || field.ownerGuid == 0 || !field.ownerWasPlayerOrSummon || !victim || ignoresPvp(victim)) {
		return PvpFieldHit::NotOwned;
	}

	if (victim->getGUID() == field.ownerGuid) {
		if (isFamiliar(creature)) {
			return PvpFieldHit::Ignored; // R-69: the owner's attacks never hurt their own familiar
		}
		return !creature->getPlayer() || getRules().fieldHurtsCaster ? PvpFieldHit::Damaged : PvpFieldHit::Ignored; // R-67
	}

	const auto owner = findPlayer(field.ownerGuid);
	if (owner && Combat::isInPvpZone(owner, creature)) {
		return PvpFieldHit::Damaged;
	}
	if (isProtectedByLevel(owner, victim)) {
		return PvpFieldHit::Ignored;
	}

	const auto harm = judgeField(field, creature);
	if (!harm.applies()) {
		return PvpFieldHit::Ignored;
	}
	commit(harm);
	flush();
	return PvpFieldHit::Damaged;
}

bool PvpService::wallBlocks(const ExpertFieldContext &field, const std::shared_ptr<Player> &walker) const {
	if (walker->getGUID() == field.ownerGuid) {
		return true;
	}
	const auto owner = findPlayer(field.ownerGuid);
	if (ignoresPvp(walker) || isProtectedByLevel(owner, walker)) {
		return false;
	}
	if (owner && Combat::isInPvpZone(owner, walker)) {
		return true;
	}
	return judgeWall(field, walker).decision.result == PvpResult::Ok;
}

bool PvpService::fieldLooksActive(const ExpertFieldContext &field, const std::shared_ptr<Player> &viewer) const {
	if (!ExpertPvp::isOwnedField(field) || viewer->getGUID() == field.ownerGuid) {
		return true; // monster and map fields, and the viewer's own fields
	}
	const auto owner = findPlayer(field.ownerGuid);
	if (ignoresPvp(viewer) || isProtectedByLevel(owner, viewer)) {
		return false;
	}
	if (owner && Combat::isInPvpZone(owner, viewer)) {
		return true;
	}

	const auto now = OTSYS_TIME();
	const bool fightExists = m_engine.hasLiveEdge(field.ownerGuid, viewer->getGUID(), now) || m_engine.hasLiveEdge(viewer->getGUID(), field.ownerGuid, now);
	if (ExpertPvp::isOwnedWall(field)) {
		// A wall that would open a new fight looks open until the fight exists, like a red-fist field.
		return fightExists && judgeWall(field, viewer).decision.result == PvpResult::Ok;
	}

	const auto decision = judgeField(field, viewer).decision;
	if (decision.result == PvpResult::FriendlyFire) {
		return true; // R-75: an ally's field hurts
	}
	if (decision.result != PvpResult::Ok) {
		return false;
	}
	// A red-fist field would open a new fight; it looks active only once the fight exists.
	return field.ownerMode != PVP_MODE_RED_FIST || fightExists;
}

bool PvpService::tryWallStep(const ExpertFieldContext &field, const std::shared_ptr<Player> &walker) {
	if (!wallBlocks(field, walker)) {
		return false;
	}
	const auto owner = findPlayer(field.ownerGuid);
	if (walker->getGUID() != field.ownerGuid && !(owner && Combat::isInPvpZone(owner, walker))) {
		commit(judgeWall(field, walker));
		flush();
	}
	return true;
}

ReturnValue PvpService::tryCutWall(const ExpertFieldContext &wall, const std::shared_ptr<Player> &cutter) {
	// R-89: cutting another player's wall is a direct attack on its owner, without damage.
	if (!ExpertPvp::isOwnedWall(wall) || wall.ownerGuid == cutter->getGUID() || ignoresPvp(cutter)) {
		return RETURNVALUE_NOERROR;
	}
	const auto owner = findPlayer(wall.ownerGuid);
	if (owner && (ignoresPvp(owner) || Combat::isInPvpZone(owner, cutter))) {
		return RETURNVALUE_NOERROR;
	}
	if (cutter->getLevel() < static_cast<uint32_t>(g_configManager().getNumber(PROTECTION_LEVEL))) {
		return RETURNVALUE_YOUMAYNOTATTACKTHISPLAYER;
	}

	const auto tactics = tacticsOf(cutter);
	PvpHarm harm { true, { cutter->getGUID(), wall.ownerGuid, PvpSource::Direct, tactics.mode, tactics.secure }, {} };
	harm.decision = m_engine.evaluate(harm.action, OTSYS_TIME());
	if (harm.decision.result == PvpResult::RefuseSecure) {
		return RETURNVALUE_TURNSECUREMODETOATTACKUNMARKEDPLAYERS;
	}
	if (!harm.applies()) {
		return RETURNVALUE_YOUMAYNOTATTACKTHISPLAYER;
	}
	commit(harm);
	flush();
	return RETURNVALUE_NOERROR;
}

PvpHarm PvpService::judgeWall(const ExpertFieldContext &field, const std::shared_ptr<Player> &walker) const {
	// R-60, R-65: a wall blocks whom its owner's body would block, in the owner's mode at casting time.
	// It opens the fight and gives the PZ block of a body block, not the quieter ones of a field (R-14).
	PvpHarm harm { true, { field.ownerGuid, walker->getGUID(), PvpSource::Block, field.ownerMode, field.ownerSecure }, {} };
	harm.decision = m_engine.evaluate(harm.action, OTSYS_TIME());
	return harm;
}

PvpHarm PvpService::judgeBlock(const std::shared_ptr<Player> &blocker, const std::shared_ptr<Player> &walker) const {
	const auto tactics = tacticsOf(blocker);
	PvpHarm harm { true, { blocker->getGUID(), walker->getGUID(), PvpSource::Block, tactics.mode, tactics.secure }, {} };
	harm.decision = m_engine.evaluate(harm.action, OTSYS_TIME());
	return harm;
}

bool PvpService::blocksStep(const std::shared_ptr<Player> &blocker, const std::shared_ptr<Player> &walker) const {
	if (ignoresPvp(blocker) || ignoresPvp(walker)) {
		return false;
	}
	if (Combat::isInPvpZone(blocker, walker)) {
		return true;
	}
	if (Combat::isProtected(blocker, walker)) {
		return false;
	}
	// R-59: players who fight each other (a live edge either way) block each other in any mode (R-60b);
	// otherwise the blocker's mode decides (R-60). Players of separate fights, and fighters on the same
	// side, pass each other.
	return judgeBlock(blocker, walker).decision.result == PvpResult::Ok;
}

bool PvpService::tryBlockStep(const std::shared_ptr<Player> &blocker, const std::shared_ptr<Player> &walker) {
	if (!blocksStep(blocker, walker)) {
		return false;
	}
	if (!Combat::isInPvpZone(blocker, walker)) {
		// R-61: one tryHarm per step attempt. A PassThrough decision records nothing.
		commit(judgeBlock(blocker, walker));
		flush();
	}
	return true;
}

bool PvpService::canPush(const std::shared_ptr<Player> &pusher, const std::shared_ptr<Player> &target) const {
	return ignoresPvp(pusher) || m_engine.canPush(pusher->getGUID(), target->getGUID(), OTSYS_TIME());
}

bool PvpService::canSupport(const std::shared_ptr<Creature> &helper, const std::shared_ptr<Creature> &target) const {
	const auto helperOwner = ownerOf(helper);
	const auto &targetPlayer = target ? target->getPlayer() : nullptr;
	if (!helperOwner || !targetPlayer || helperOwner == targetPlayer || ignoresPvp(helperOwner) || ignoresPvp(targetPlayer)) {
		return true;
	}
	return m_engine.canSupport(helperOwner->getGUID(), targetPlayer->getGUID(), tacticsOf(helperOwner).mode, OTSYS_TIME());
}

bool PvpService::trySupport(const std::shared_ptr<Creature> &helper, const std::shared_ptr<Creature> &target) {
	if (!canSupport(helper, target)) {
		return false;
	}

	const auto helperOwner = ownerOf(helper);
	const auto &targetPlayer = target ? target->getPlayer() : nullptr;
	if (helperOwner && targetPlayer && helperOwner != targetPlayer && !ignoresPvp(helperOwner) && !ignoresPvp(targetPlayer)) {
		(void)m_engine.trySupport(helperOwner->getGUID(), targetPlayer->getGUID(), tacticsOf(helperOwner).mode, OTSYS_TIME());
		flush();
	}
	return true;
}

bool PvpService::tryJoin(const std::shared_ptr<Player> &joiner, const std::shared_ptr<Player> &target) {
	if (!joiner || !target || ignoresPvp(joiner) || ignoresPvp(target)) {
		return false;
	}

	const auto now = OTSYS_TIME();
	for (const auto guid : m_engine.opponentsOf(target->getGUID(), now)) {
		const auto &opponent = findPlayer(guid);
		if (opponent && Combat::isProtected(joiner, opponent)) {
			return false;
		}
	}
	if (!m_engine.tryJoin(joiner->getGUID(), target->getGUID(), tacticsOf(joiner), now)) {
		return false;
	}
	flush();
	return true;
}

std::unordered_set<uint32_t> PvpService::onPlayerDeath(const std::shared_ptr<Player> &victim) {
	std::unordered_set<uint32_t> charged;
	const auto now = OTSYS_TIME();
	if (victim->getZoneType() != ZONE_PVP) {
		const auto result = m_engine.judgeDeath(victim->getGUID(), now);
		for (const auto &share : result.shares) {
			charge(share, victim, now);
			charged.emplace(share.player);
		}
		if (!result.avengers.empty()) {
			victim->sendUnjustifiedPoints();
		}
	}

	m_engine.clearPlayer(victim->getGUID()); // R-87
	flush();
	removeLeftovers(victim);
	return charged;
}

void PvpService::removeLeftovers(const std::shared_ptr<Player> &player) {
	// R-87a: nothing from before the death may act for the player any more, so their walls, fields,
	// bombs and summons disappear with them. Death runs in its own dispatcher task, outside any walk
	// over a tile's items.
	for (const auto &item : takeFields(player->getGUID())) {
		g_game().internalRemoveItem(item);
	}
	const auto summons = player->getSummons(); // a copy: removing a summon edits the list
	for (const auto &summon : summons) {
		if (summon && !summon->isRemoved()) {
			g_game().addMagicEffect(summon->getPosition(), CONST_ME_POFF);
			g_game().removeCreature(summon);
		}
	}
}

void PvpService::trackField(uint32_t ownerGuid, const std::shared_ptr<Item> &item) {
	if (ownerGuid == 0 || !item) {
		return;
	}
	auto &fields = m_fields[ownerGuid];
	std::erase_if(fields, [](const std::weak_ptr<Item> &field) {
		return field.expired();
	});
	fields.emplace_back(item);
}

std::vector<std::shared_ptr<Item>> PvpService::takeFields(uint32_t ownerGuid) {
	std::vector<std::shared_ptr<Item>> placed;
	const auto it = m_fields.find(ownerGuid);
	if (it == m_fields.end()) {
		return placed;
	}
	for (const auto &field : it->second) {
		if (const auto item = field.lock(); item && !item->isRemoved()) {
			placed.emplace_back(item);
		}
	}
	m_fields.erase(it);
	return placed;
}

void PvpService::charge(const PvpKillShare &share, const std::shared_ptr<Player> &victim, int64_t now) const {
	if (const auto &killer = findPlayer(share.player)) {
		killer->addUnjustifiedKill(victim, share.weight, share.dealtDamage);
		return;
	}

	// The killer logged out and only their field, summon or condition finished the victim.
	const auto query = fmt::format(
		"INSERT INTO `player_kills` (`player_id`, `target`, `time`, `unavenged`, `weight`) VALUES ({}, {}, {}, 1, {:.4f})",
		share.player, victim->getGUID(), now / 1000, share.weight
	);
	if (!Database::getInstance().executeQuery(query)) {
		g_logger().error("[{}] failed to store the unjustified kill of offline player {}", __FUNCTION__, share.player);
	}
}

void PvpService::sendAppearance(const std::shared_ptr<Player> &viewer, const std::shared_ptr<Player> &target) const {
	if (!viewer->getClient()) {
		return;
	}
	viewer->sendCreatureSkull(target);
	if (getRules().frames) {
		viewer->sendCreatureMark(target, markFor(viewer, target));
	}
	if (getRules().expertModes && viewer != target) {
		viewer->sendCreatureWalkthrough(target, viewer->canWalkthroughEx(target));
	}
}

void PvpService::refreshAppearance(const std::shared_ptr<Player> &player) const {
	if (!player->getTile()) {
		return;
	}

	for (const auto &spectator : Spectators().find<Player>(player->getPosition(), true)) {
		if (const auto &viewer = spectator->getPlayer()) {
			sendAppearance(viewer, player);
		}
	}
	if (!player->getClient()) {
		return; // the rest is what this player sees
	}
	if (getRules().frames) {
		for (const auto &summon : player->getSummons()) {
			player->sendCreatureMark(summon, markFor(player, summon));
		}
	}
	player->sendOpenPvpSituations();
	if (getRules().expertModes) {
		refreshFields(player);
		// Entering or leaving aggression changes which fighters this player can walk through.
		for (const auto &spectator : Spectators().find<Player>(player->getPosition(), true)) {
			const auto &other = spectator->getPlayer();
			if (other && other != player) {
				player->sendCreatureWalkthrough(other, player->canWalkthroughEx(other));
			}
		}
	}
}

void PvpService::refreshFields(const std::shared_ptr<Player> &viewer) const {
	const auto center = viewer->getPosition();
	for (int32_t offsetY = -MAP_MAX_CLIENT_VIEW_PORT_Y; offsetY <= MAP_MAX_CLIENT_VIEW_PORT_Y + 1; ++offsetY) {
		for (int32_t offsetX = -MAP_MAX_CLIENT_VIEW_PORT_X; offsetX <= MAP_MAX_CLIENT_VIEW_PORT_X + 1; ++offsetX) {
			const auto x = center.x + offsetX;
			const auto y = center.y + offsetY;
			if (x < 0 || y < 0 || x > std::numeric_limits<uint16_t>::max() || y > std::numeric_limits<uint16_t>::max()) {
				continue;
			}

			const Position position(static_cast<uint16_t>(x), static_cast<uint16_t>(y), center.z);
			const auto &tile = g_game().map.getTile(position);
			const auto &field = tile ? tile->getFieldItem() : nullptr;
			if (field && ExpertPvp::isOwnedField(ExpertPvp::getFieldContext(field))) {
				viewer->sendUpdateTileItem(tile, position, field);
			}
		}
	}
}

bool PvpService::isAtWar(const std::shared_ptr<Player> &first, const std::shared_ptr<Player> &second) const {
	return first && second && first->isInWar(second);
}

bool PvpService::isLogoutBlocked(uint32_t playerGuid) const {
	return m_engine.isLogoutBlocked(playerGuid, OTSYS_TIME());
}

bool PvpService::isPzBlocked(uint32_t playerGuid) const {
	return m_engine.isPzBlocked(playerGuid, OTSYS_TIME());
}

bool PvpService::hasAttacked(uint32_t attackerGuid, uint32_t victimGuid) const {
	return m_engine.hasLiveEdge(attackerGuid, victimGuid, OTSYS_TIME());
}

size_t PvpService::countOpponents(uint32_t playerGuid) const {
	return m_engine.opponentsOf(playerGuid, OTSYS_TIME()).size();
}

Skulls_t PvpService::skullFor(const std::shared_ptr<Player> &viewer, const std::shared_ptr<Player> &target) const {
	if (!viewer || !target) {
		return SKULL_NONE;
	}
	return m_engine.viewerSkull(viewer->getGUID(), target->getGUID(), OTSYS_TIME());
}

CreatureMark_t PvpService::markFor(const std::shared_ptr<Player> &viewer, const std::shared_ptr<Creature> &target) const {
	if (!viewer || !target) {
		return CREATURE_MARK_UNMARKED;
	}

	const auto now = OTSYS_TIME();
	if (const auto &targetPlayer = target->getPlayer()) {
		return toCreatureMark(m_engine.viewerFrame(viewer->getGUID(), targetPlayer->getGUID(), now));
	}
	// Frames table: V sees yellow on their own summon while V is in aggression.
	return ownerOf(target) == viewer ? toCreatureMark(m_engine.viewerFrame(viewer->getGUID(), viewer->getGUID(), now)) : CREATURE_MARK_UNMARKED;
}

std::shared_ptr<Player> PvpService::findPlayer(uint32_t guid) const {
	const auto it = m_players.find(guid);
	return it != m_players.end() ? it->second.lock() : nullptr;
}

uint32_t PvpService::guildOf(uint32_t guid) const {
	if (const auto &player = findPlayer(guid)) {
		const auto guild = player->getGuild();
		return guild ? guild->getId() : 0;
	}
	const auto it = m_offline.find(guid);
	return it != m_offline.end() ? it->second.guildId : 0;
}

std::vector<uint32_t> PvpService::warsOf(uint32_t guid) const {
	if (const auto &player = findPlayer(guid)) {
		const auto &wars = player->getGuildWarVector();
		return { wars.begin(), wars.end() };
	}
	const auto it = m_offline.find(guid);
	return it != m_offline.end() ? it->second.wars : std::vector<uint32_t> {};
}

bool PvpService::sameParty(uint32_t first, uint32_t second) const {
	const auto &firstPlayer = findPlayer(first);
	const auto &secondPlayer = findPlayer(second);
	const auto party = firstPlayer ? firstPlayer->getParty() : nullptr;
	return party && secondPlayer && party == secondPlayer->getParty();
}

bool PvpService::sameGuild(uint32_t first, uint32_t second) const {
	const auto guildId = guildOf(first);
	return guildId != 0 && guildId == guildOf(second);
}

bool PvpService::atWar(uint32_t first, uint32_t second) const {
	const auto firstGuild = guildOf(first);
	const auto secondGuild = guildOf(second);
	if (firstGuild == 0 || secondGuild == 0) {
		return false;
	}
	const auto firstWars = warsOf(first);
	const auto secondWars = warsOf(second);
	return std::ranges::find(firstWars, secondGuild) != firstWars.end() && std::ranges::find(secondWars, firstGuild) != secondWars.end();
}

bool PvpService::guildInActiveWar(uint32_t player) const {
	return !warsOf(player).empty();
}

bool PvpService::inProtectionZone(uint32_t player) const {
	const auto &found = findPlayer(player);
	const auto tile = found ? found->getTile() : nullptr;
	return tile && tile->hasFlag(TILESTATE_PROTECTIONZONE);
}

Skulls_t PvpService::persistentSkull(uint32_t player) const {
	const auto &found = findPlayer(player);
	const auto skull = found ? found->getSkull() : SKULL_NONE;
	return skull == SKULL_RED || skull == SKULL_BLACK ? skull : SKULL_NONE;
}

std::vector<Kill>* PvpService::kills(uint32_t player) const {
	const auto &found = findPlayer(player);
	return found ? &found->unjustifiedKills : nullptr;
}
