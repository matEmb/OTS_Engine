/**
 * Canary - A free and open-source MMORPG server emulator
 * Copyright (c) 2019-present OpenTibiaBR <opentibiabr@outlook.com>
 * Repository: https://github.com/opentibiabr/canary
 * License: https://github.com/opentibiabr/canary/blob/main/LICENSE
 * Contributors: https://github.com/opentibiabr/canary/graphs/contributors
 * Website: https://docs.opentibiabr.com/
 */

#include "creatures/players/components/pvp/aggression_graph.hpp"

#ifndef USE_PRECOMPILED_HEADERS
	#include <algorithm>
	#include <ranges>
#endif

void AggressionGraph::setLifetime(int64_t lifetimeMs) {
	if (m_lifetimeMs != lifetimeMs) {
		m_lifetimeMs = lifetimeMs;
		m_situations.clear();
	}
}

bool AggressionGraph::touch(uint32_t from, uint32_t to, int64_t now, bool justified, bool victimWasMarked, bool viaJoin) {
	const bool opens = !hasLive(from, to, now);
	if (opens) {
		m_situations.clear();
	}
	auto &edge = m_out[from][to];
	m_in[to].emplace(from);
	if (opens) {
		edge = { now, now, justified, victimWasMarked, viaJoin };
	} else {
		edge.lastAt = now;
		// R-82: an unjustified edge never becomes justified, but a later unjustified action does count.
		edge.justified = edge.justified && justified;
	}
	return opens;
}

const AggressionGraph::Edge* AggressionGraph::findLive(uint32_t from, uint32_t to, int64_t now) const {
	const auto fromIt = m_out.find(from);
	if (fromIt == m_out.end()) {
		return nullptr;
	}
	const auto edgeIt = fromIt->second.find(to);
	if (edgeIt == fromIt->second.end() || now >= edgeIt->second.lastAt + m_lifetimeMs) {
		return nullptr;
	}
	return &edgeIt->second;
}

bool AggressionGraph::hasLive(uint32_t from, uint32_t to, int64_t now) const {
	return findLive(from, to, now) != nullptr;
}

bool AggressionGraph::isOpened(uint32_t first, uint32_t second, int64_t now) const {
	return hasLive(first, second, now) || hasLive(second, first, now);
}

template <typename Visitor>
void AggressionGraph::forEachOpponent(uint32_t player, int64_t now, const Visitor &visit) const {
	if (const auto out = m_out.find(player); out != m_out.end()) {
		for (const auto &[other, edge] : out->second) {
			if (now < edge.lastAt + m_lifetimeMs && !visit(other)) {
				return;
			}
		}
	}
	if (const auto in = m_in.find(player); in != m_in.end()) {
		for (const auto other : in->second) {
			if (hasLive(other, player, now) && !hasLive(player, other, now) && !visit(other)) {
				return;
			}
		}
	}
}

std::vector<uint32_t> AggressionGraph::opponentsOf(uint32_t player, int64_t now) const {
	std::vector<uint32_t> opponents;
	forEachOpponent(player, now, [&](uint32_t other) {
		opponents.emplace_back(other);
		return true;
	});
	return opponents;
}

bool AggressionGraph::inAggression(uint32_t player, int64_t now) const {
	bool found = false;
	forEachOpponent(player, now, [&](uint32_t) {
		found = true;
		return false;
	});
	return found;
}

bool AggressionGraph::sameSituation(uint32_t first, uint32_t second, int64_t now) const {
	if (first == second) {
		return inAggression(first, now);
	}

	return situationOf(first, now) == situationOf(second, now);
}

uint32_t AggressionGraph::situationOf(uint32_t player, int64_t now) const {
	if (m_situationsAt != now) {
		m_situations.clear();
		m_situationsAt = now;
	}
	if (const auto it = m_situations.find(player); it != m_situations.end()) {
		return it->second;
	}

	// The whole situation is labelled with the player it was first reached from.
	m_situations.emplace(player, player);
	std::vector<uint32_t> pending { player };
	while (!pending.empty()) {
		const auto current = pending.back();
		pending.pop_back();
		forEachOpponent(current, now, [&](uint32_t other) {
			if (m_situations.emplace(other, player).second) {
				pending.emplace_back(other);
			}
			return true;
		});
	}
	return player;
}

const AggressionGraph::Targets &AggressionGraph::outgoing(uint32_t player) const {
	static const Targets none;
	const auto it = m_out.find(player);
	return it != m_out.end() ? it->second : none;
}

std::unordered_set<uint32_t> AggressionGraph::storedComponent(uint32_t player) const {
	std::unordered_set<uint32_t> visited { player };
	std::vector<uint32_t> pending { player };
	const auto visit = [&](uint32_t other) {
		if (visited.emplace(other).second) {
			pending.emplace_back(other);
		}
	};
	while (!pending.empty()) {
		const auto current = pending.back();
		pending.pop_back();
		if (const auto out = m_out.find(current); out != m_out.end()) {
			std::ranges::for_each(out->second | std::views::keys, visit);
		}
		if (const auto in = m_in.find(current); in != m_in.end()) {
			std::ranges::for_each(in->second, visit);
		}
	}
	return visited;
}

std::vector<std::pair<uint32_t, uint32_t>> AggressionGraph::expiredEdges(int64_t now) const {
	std::vector<std::pair<uint32_t, uint32_t>> expired;
	for (const auto &[from, targets] : m_out) {
		for (const auto to : targets | std::views::keys) {
			if (!hasLive(from, to, now)) {
				expired.emplace_back(from, to);
			}
		}
	}
	return expired;
}

void AggressionGraph::erase(uint32_t from, uint32_t to) {
	m_situations.clear();
	if (const auto out = m_out.find(from); out != m_out.end()) {
		out->second.erase(to);
		if (out->second.empty()) {
			m_out.erase(out);
		}
	}
	if (const auto in = m_in.find(to); in != m_in.end()) {
		in->second.erase(from);
		if (in->second.empty()) {
			m_in.erase(in);
		}
	}
}

void AggressionGraph::erasePlayer(uint32_t player) {
	std::vector<std::pair<uint32_t, uint32_t>> edges;
	if (const auto out = m_out.find(player); out != m_out.end()) {
		for (const auto other : out->second | std::views::keys) {
			edges.emplace_back(player, other);
		}
	}
	if (const auto in = m_in.find(player); in != m_in.end()) {
		for (const auto other : in->second) {
			edges.emplace_back(other, player);
		}
	}
	for (const auto &[from, to] : edges) {
		erase(from, to);
	}
}
