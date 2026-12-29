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
#include "creatures/players/components/pvp/pvp_engine.hpp"

#ifndef USE_PRECOMPILED_HEADERS
	#include <memory>
	#include <string_view>
	#include <unordered_map>
	#include <unordered_set>
	#include <vector>
#endif

class Creature;
class Item;
class Player;
enum CreatureMark_t : uint8_t;
enum ReturnValue : uint16_t;

/// A judged harmful action. Unmanaged actions do not involve two players and are always allowed.
struct PvpHarm {
	bool managed = false;
	PvpAction action {};
	PvpDecision decision {};

	[[nodiscard]] bool applies() const {
		return !managed || decision.applies();
	}
};

enum class PvpFieldHit : uint8_t {
	NotOwned = 0, // no player owns the field, so PvP rules do not apply
	Ignored,
	Damaged,
};

/**
 * Connects the PvP engine to online players: it reads party, guild, zone and skull facts for the
 * engine and pushes the resulting blocks, skulls and frames to the clients. Owned by Game.
 */
class PvpService final : private PvpView {
public:
	static constexpr auto supportRefusedMessage = "You are not part of this fight.";

	PvpService();
	~PvpService() override = default;

	PvpService(const PvpService &) = delete;
	PvpService &operator=(const PvpService &) = delete;

	void reloadRules();
	[[nodiscard]] const PvpRules &getRules() const;
	[[nodiscard]] static PvpWorld worldFromName(std::string_view worldType);
	/// Expires old state and sends the result to the clients.
	void tick();
	/// Applies changed blocks and skulls now and schedules the redraw for the clients.
	void flush();
	/// Redraws everyone whose skull, frame or walkthrough may have changed since the last redraw.
	void sendPendingAppearance();

	void trackPlayer(const std::shared_ptr<Player> &player);
	void untrackPlayer(const std::shared_ptr<Player> &player);
	void onLogin(const std::shared_ptr<Player> &player);
	/// Party or guild of this player changed.
	void onRelationsChanged(const std::shared_ptr<Player> &player);
	void refreshPlayer(const std::shared_ptr<Player> &player);

	[[nodiscard]] PvpTactics tacticsOf(const std::shared_ptr<Creature> &creature) const;
	void restoreTactics(const std::shared_ptr<Player> &player, bool hasExpertClient) const;
	void requestTactics(const std::shared_ptr<Player> &player, PvpMode_t mode, bool secure);

	[[nodiscard]] PvpHarm judgeHarm(const std::shared_ptr<Creature> &attacker, const std::shared_ptr<Creature> &target, PvpSource source) const;
	/// Records a judged action. Call flush() once all victims of the action are done.
	void commit(const PvpHarm &harm);
	bool tryHarm(const std::shared_ptr<Creature> &attacker, const std::shared_ptr<Creature> &target, PvpSource source);
	[[nodiscard]] ReturnValue canHarm(const std::shared_ptr<Creature> &attacker, const std::shared_ptr<Creature> &target, PvpSource source) const;
	/// `ownerGuid` names the attacker when the creature is gone, for example a field owner who logged out.
	void recordDamage(const std::shared_ptr<Creature> &attacker, uint32_t ownerGuid, const std::shared_ptr<Creature> &target, int32_t amount);
	/// An aggressive condition reached the target without damage.
	void recordHarm(const std::shared_ptr<Creature> &attacker, const std::shared_ptr<Creature> &target);
	/// Percent of the PvE damage a player takes from another player or their summon.
	[[nodiscard]] uint8_t damagePercent(const std::shared_ptr<Creature> &attacker, uint32_t ownerGuid, const std::shared_ptr<Creature> &target) const;

	void castField(const std::shared_ptr<Creature> &caster);
	PvpFieldHit stepInField(const ExpertFieldContext &field, const std::shared_ptr<Creature> &creature);
	[[nodiscard]] bool wallBlocks(const ExpertFieldContext &field, const std::shared_ptr<Player> &walker) const;
	/**
	 * Whether the viewer sees a player's wall or field in its active look (blocking wall, PvP field) or
	 * in its harmless look. Own fields always look active. A field made in red fist, and a wall that
	 * would open a new fight, look harmless until the viewer and the owner are in aggression, even
	 * though stepping on them still hurts or blocks and opens the fight (R-17, R-60, R-65). Other
	 * fields look active exactly when they would hurt the viewer.
	 */
	[[nodiscard]] bool fieldLooksActive(const ExpertFieldContext &field, const std::shared_ptr<Player> &viewer) const;
	/// Records the block when the wall stops the walker.
	bool tryWallStep(const ExpertFieldContext &field, const std::shared_ptr<Player> &walker);
	/**
	 * Whether the cutter may cut (remove) this wall (R-89). Own walls, map walls and monster walls may
	 * always be cut. Another player's wall counts as a direct attack on its owner: allowed while the
	 * pair is open, or when the cutter's mode and secure switch allow opening it, which records the
	 * edge cutter -> owner. Returns the refusal to show otherwise.
	 */
	ReturnValue tryCutWall(const ExpertFieldContext &wall, const std::shared_ptr<Player> &cutter);

	/// Opponents (a live edge either way) block each other in any mode; otherwise the blocker's mode decides (R-59, R-60).
	[[nodiscard]] bool blocksStep(const std::shared_ptr<Player> &blocker, const std::shared_ptr<Player> &walker) const;
	/// Records the block when the blocker stops the walker.
	bool tryBlockStep(const std::shared_ptr<Player> &blocker, const std::shared_ptr<Player> &walker);
	[[nodiscard]] bool canPush(const std::shared_ptr<Player> &pusher, const std::shared_ptr<Player> &target) const;

	[[nodiscard]] bool canSupport(const std::shared_ptr<Creature> &helper, const std::shared_ptr<Creature> &target) const;
	bool trySupport(const std::shared_ptr<Creature> &helper, const std::shared_ptr<Creature> &target);
	bool tryJoin(const std::shared_ptr<Player> &joiner, const std::shared_ptr<Player> &target);

	/// Judges the death, charges the killers and clears the victim. Removes the victim's walls, fields
	/// and summons (R-87a). Returns players with an unjustified kill.
	std::unordered_set<uint32_t> onPlayerDeath(const std::shared_ptr<Player> &victim);
	/// Remembers a wall or field that a player or their summon put on the map (R-87a).
	void trackField(uint32_t ownerGuid, const std::shared_ptr<Item> &item);
	/// The owner's tracked walls and fields that are still on the map. Forgets all of them.
	[[nodiscard]] std::vector<std::shared_ptr<Item>> takeFields(uint32_t ownerGuid);

	[[nodiscard]] bool isAtWar(const std::shared_ptr<Player> &first, const std::shared_ptr<Player> &second) const;
	[[nodiscard]] bool isLogoutBlocked(uint32_t playerGuid) const;
	[[nodiscard]] bool isPzBlocked(uint32_t playerGuid) const;
	[[nodiscard]] bool hasAttacked(uint32_t attackerGuid, uint32_t victimGuid) const;
	[[nodiscard]] size_t countOpponents(uint32_t playerGuid) const;
	[[nodiscard]] Skulls_t skullFor(const std::shared_ptr<Player> &viewer, const std::shared_ptr<Player> &target) const;
	[[nodiscard]] CreatureMark_t markFor(const std::shared_ptr<Player> &viewer, const std::shared_ptr<Creature> &target) const;

private:
	struct OfflineRelations {
		uint32_t guildId = 0;
		std::vector<uint32_t> wars;
		int64_t expiresAt = 0;
	};

	[[nodiscard]] bool sameParty(uint32_t first, uint32_t second) const override;
	[[nodiscard]] bool sameGuild(uint32_t first, uint32_t second) const override;
	[[nodiscard]] bool atWar(uint32_t first, uint32_t second) const override;
	[[nodiscard]] bool guildInActiveWar(uint32_t player) const override;
	[[nodiscard]] bool inProtectionZone(uint32_t player) const override;
	[[nodiscard]] Skulls_t persistentSkull(uint32_t player) const override;
	[[nodiscard]] std::vector<Kill>* kills(uint32_t player) const override;

	[[nodiscard]] std::shared_ptr<Player> findPlayer(uint32_t guid) const;
	[[nodiscard]] uint32_t guildOf(uint32_t guid) const;
	[[nodiscard]] std::vector<uint32_t> warsOf(uint32_t guid) const;
	[[nodiscard]] PvpHarm judgeField(const ExpertFieldContext &field, const std::shared_ptr<Creature> &creature) const;
	[[nodiscard]] PvpHarm judgeWall(const ExpertFieldContext &field, const std::shared_ptr<Player> &walker) const;
	[[nodiscard]] PvpHarm judgeBlock(const std::shared_ptr<Player> &blocker, const std::shared_ptr<Player> &walker) const;
	void charge(const PvpKillShare &share, const std::shared_ptr<Player> &victim, int64_t now) const;
	void sendAppearance(const std::shared_ptr<Player> &viewer, const std::shared_ptr<Player> &target) const;
	void refreshAppearance(const std::shared_ptr<Player> &player) const;
	/// Walls look open or closed depending on the viewer, so they change with the viewer's situation.
	void refreshFields(const std::shared_ptr<Player> &viewer) const;
	void removeLeftovers(const std::shared_ptr<Player> &player);

	std::unordered_map<uint32_t, std::weak_ptr<Player>> m_players; // by GUID
	// Weak: a field that decays or is removed is simply skipped.
	std::unordered_map<uint32_t, std::vector<std::weak_ptr<Item>>> m_fields; // by owner GUID
	std::unordered_map<uint32_t, OfflineRelations> m_offline;
	std::unordered_set<uint32_t> m_pendingAppearance; // by GUID; not empty while a redraw is scheduled
	PvpEngine m_engine { *this };
};
