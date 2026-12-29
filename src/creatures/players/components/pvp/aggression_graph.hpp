/**
 * Canary - A free and open-source MMORPG server emulator
 * Copyright (c) 2019-present OpenTibiaBR <opentibiabr@outlook.com>
 * Repository: https://github.com/opentibiabr/canary
 * License: https://github.com/opentibiabr/canary/blob/main/LICENSE
 * Contributors: https://github.com/opentibiabr/canary/graphs/contributors
 * Website: https://docs.opentibiabr.com/
 */

#pragma once

#ifndef USE_PRECOMPILED_HEADERS
	#include <cstdint>
	#include <unordered_map>
	#include <unordered_set>
	#include <utility>
	#include <vector>
#endif

/**
 * Directed aggression edges `X -> Y` (R-01..R-05). It stores player GUIDs and timestamps only, so it
 * never extends the lifetime of a gameplay object. Every time is passed in by the caller.
 */
class AggressionGraph {
public:
	struct Edge {
		int64_t firstAt = 0;
		int64_t lastAt = 0;
		bool justified = true; // R-82: stays false once an unjustified action used the edge
		bool victimWasMarked = false; // the victim had a global skull when the edge opened
		bool viaJoin = false; // R-72
	};

	using Targets = std::unordered_map<uint32_t, Edge>;

	/// R-02: an edge lives while `now < lastAt + lifetime`.
	void setLifetime(int64_t lifetimeMs);

	/// R-01: creates the edge or refreshes `lastAt`. Returns true when a new edge was opened.
	bool touch(uint32_t from, uint32_t to, int64_t now, bool justified, bool victimWasMarked, bool viaJoin);

	[[nodiscard]] const Edge* findLive(uint32_t from, uint32_t to, int64_t now) const;
	[[nodiscard]] bool hasLive(uint32_t from, uint32_t to, int64_t now) const;
	/// R-16: the pair is opened while an edge in either direction lives.
	[[nodiscard]] bool isOpened(uint32_t first, uint32_t second, int64_t now) const;
	/// Players with a live edge to or from the player.
	[[nodiscard]] std::vector<uint32_t> opponentsOf(uint32_t player, int64_t now) const;
	/// R-03
	[[nodiscard]] bool inAggression(uint32_t player, int64_t now) const;
	/// R-04: connected components over live edges, read as undirected.
	[[nodiscard]] bool sameSituation(uint32_t first, uint32_t second, int64_t now) const;
	/// Stored outgoing edges of a player, live or not. Never null.
	[[nodiscard]] const Targets &outgoing(uint32_t player) const;

	/// Every stored player linked to the player, ignoring edge age, so players leaving a situation are included.
	[[nodiscard]] std::unordered_set<uint32_t> storedComponent(uint32_t player) const;
	[[nodiscard]] std::vector<std::pair<uint32_t, uint32_t>> expiredEdges(int64_t now) const;
	void erase(uint32_t from, uint32_t to);
	/// R-87: removes every edge to and from the player.
	void erasePlayer(uint32_t player);

private:
	/// Calls `visit` for every live opponent, once each, until it returns false.
	template <typename Visitor>
	void forEachOpponent(uint32_t player, int64_t now, const Visitor &visit) const;
	/// Situation of a player at `now`. Players of one situation share the id.
	[[nodiscard]] uint32_t situationOf(uint32_t player, int64_t now) const;

	int64_t m_lifetimeMs = 60 * 1000;
	// Situations already walked, valid for one time and one set of edges. A refresh compares every
	// viewer with every fighter, so walking the graph per pair would be cubic in a mass fight.
	mutable std::unordered_map<uint32_t, uint32_t> m_situations;
	mutable int64_t m_situationsAt = -1;
	std::unordered_map<uint32_t, Targets> m_out;
	std::unordered_map<uint32_t, std::unordered_set<uint32_t>> m_in;
};
