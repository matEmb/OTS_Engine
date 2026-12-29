/**
 * Canary - A free and open-source MMORPG server emulator
 * Copyright (©) 2019–present OpenTibiaBR <opentibiabr@outlook.com>
 * Repository: https://github.com/opentibiabr/canary
 * License: https://github.com/opentibiabr/canary/blob/main/LICENSE
 * Contributors: https://github.com/opentibiabr/canary/graphs/contributors
 * Website: https://docs.opentibiabr.com/
 */

#include "kv/kv.hpp"

#include "lib/di/container.hpp"
#include "database/database.hpp"

namespace {
	/// The kv_store collation compares keys without case or trailing spaces; preloaded lookups must match the same rows.
	/// Returns nullopt for non-ASCII keys, whose collation rules are left to the database.
	std::optional<std::string> foldKey(std::string key) {
		while (!key.empty() && key.back() == ' ') {
			key.pop_back();
		}
		for (char &c : key) {
			if (static_cast<unsigned char>(c) >= 0x80) {
				return std::nullopt;
			}
			if (c >= 'A' && c <= 'Z') {
				c = static_cast<char>(c - 'A' + 'a');
			}
		}
		return key;
	}
}

int64_t KV::lastTimestamp_ = 0;
uint64_t KV::counter_ = 0;
std::mutex KV::mutex_ = {};

KVStore &KVStore::getInstance() {
	return inject<KVStore>();
}

void KVStore::set(const std::string &key, const std::initializer_list<ValueWrapper> &init_list) {
	const ValueWrapper wrappedInitList(init_list);
	set(key, wrappedInitList);
}

void KVStore::set(const std::string &key, const std::initializer_list<std::pair<const std::string, ValueWrapper>> &init_list) {
	const ValueWrapper wrappedInitList(init_list);
	set(key, wrappedInitList);
}

void KVStore::set(const std::string &key, const ValueWrapper &value) {
	{
		std::scoped_lock lock(mutex_);
		setLocked(key, value);
	}
	processEvictions();
}

void KVStore::setLocked(const std::string &key, const ValueWrapper &value) {
	missingKeys_.erase(key);
	++missEpoch_;

	auto it = store_.find(key);
	if (it != store_.end()) {
		it->second.first = value;
		lruQueue_.splice(lruQueue_.begin(), lruQueue_, it->second.second);
	} else {
		std::string evictKey;
		ValueWrapper evictValue;
		bool needsEviction = false;

		if (store_.size() >= MAX_SIZE && !lruQueue_.empty()) {
			logger.debug("KVStore::set() - MAX_SIZE reached, removing last element");
			auto last = std::prev(lruQueue_.end());
			evictKey = *last;
			evictValue = store_[*last].first;
			needsEviction = true;
			store_.erase(*last);
			lruQueue_.pop_back();
			forgetPreloadedLocked();
		}

		lruQueue_.push_front(key);
		store_.try_emplace(key, std::make_pair(value, lruQueue_.begin()));

		if (needsEviction) {
			pendingEvictions_.emplace_back(evictKey, evictValue);
		}
	}
}

std::optional<ValueWrapper> KVStore::get(const std::string &key, bool forceLoad /*= false*/) {
	logger.trace("KVStore::get({})", key);

	uint64_t epoch = 0;
	std::optional<ValueWrapper> preloaded;
	{
		std::scoped_lock lock(mutex_);
		epoch = missEpoch_;
		if (!forceLoad) {
			auto it = store_.find(key);
			if (it != store_.end()) {
				auto &[value, lruIt] = it->second;
				if (value.isDeleted()) {
					lruQueue_.splice(lruQueue_.end(), lruQueue_, lruIt);
					return std::nullopt;
				}
				lruQueue_.splice(lruQueue_.begin(), lruQueue_, lruIt);
				return value;
			}
			if (const auto* rows = findPreloadedLocked(key)) {
				if (const auto folded = foldKey(key)) {
					const auto row = rows->find(*folded);
					if (row == rows->end()) {
						return std::nullopt;
					}
					// Copied first: setLocked() may drop the preloaded rows.
					preloaded = row->second.second;
					setLocked(key, *preloaded);
				}
			}
			if (!preloaded && missingKeys_.contains(key)) {
				return std::nullopt;
			}
		}
	}
	if (preloaded) {
		processEvictions();
		return preloaded;
	}

	auto value = load(key);
	if (value) {
		{
			std::scoped_lock lock(mutex_);
			setLocked(key, *value);
		}
		processEvictions();
	} else {
		std::scoped_lock lock(mutex_);
		if (epoch == missEpoch_) {
			if (missingKeys_.size() >= MAX_SIZE) {
				missingKeys_.clear();
			}
			missingKeys_.insert(key);
		}
	}
	return value;
}

std::unordered_set<std::string> KVStore::keys(const std::string &prefix /*= ""*/) {
	std::unordered_set<std::string> keys;

	{
		std::scoped_lock lock(mutex_);
		for (const auto &[key, value] : store_) {
			if (key.find(prefix) == 0 && !value.first.isDeleted()) {
				std::string suffix = key.substr(prefix.size());
				keys.insert(suffix);
			}
		}
		if (const auto* rows = findPreloadedLocked(prefix)) {
			for (const auto &[folded, row] : *rows) {
				// Anything in store_ was handled above, including keys removed but not saved yet.
				if (row.first.starts_with(prefix) && !store_.contains(row.first)) {
					keys.insert(row.first.substr(prefix.size()));
				}
			}
			return keys;
		}
	}

	for (const auto &key : loadPrefix(prefix)) {
		keys.insert(key);
	}

	return keys;
}

void KVStore::preload(const std::string &scope) {
	uint64_t epoch = 0;
	{
		std::scoped_lock lock(mutex_);
		epoch = preloadEpoch_;
	}

	auto values = loadValues(scope);
	if (!values) {
		return;
	}

	PreloadedRows rows;
	rows.reserve(values->size());
	for (auto &[key, value] : *values) {
		// Non-ASCII keys are always looked up in the database, but keys() still has to list them.
		auto folded = foldKey(key).value_or(key);
		rows.insert_or_assign(std::move(folded), std::make_pair(key, std::move(value)));
	}

	std::scoped_lock lock(mutex_);
	if (epoch == preloadEpoch_) {
		preloaded_.insert_or_assign(scope, std::move(rows));
	}
}

const KVStore::PreloadedRows* KVStore::findPreloadedLocked(const std::string &key) const {
	if (preloaded_.empty()) {
		return nullptr;
	}
	for (auto dot = key.find('.'); dot != std::string::npos; dot = key.find('.', dot + 1)) {
		const auto it = preloaded_.find(key.substr(0, dot + 1));
		if (it != preloaded_.end()) {
			return &it->second;
		}
	}
	return nullptr;
}

void KVStore::forgetPreloadedLocked() {
	preloaded_.clear();
	++preloadEpoch_;
}

void KV::remove(const std::string &key) {
	set(key, ValueWrapper::deleted());
}

std::shared_ptr<KV> KVStore::scoped(const std::string &scope) {
	logger.trace("KVStore::scoped({})", scope);
	return std::make_shared<ScopedKV>(logger, *this, scope);
}

void KVStore::processEvictions() {
	std::vector<std::pair<std::string, ValueWrapper>> evictions;
	{
		std::scoped_lock lock(mutex_);
		if (!pendingEvictions_.empty()) {
			evictions = std::move(pendingEvictions_);
			pendingEvictions_.clear();
		}
	}

	for (const auto &[key, value] : evictions) {
		save(key, value);
		// A get() between the eviction and this save may have missed the key.
		std::scoped_lock lock(mutex_);
		missingKeys_.erase(key);
		++missEpoch_;
		forgetPreloadedLocked();
	}
}
