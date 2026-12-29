/**
 * Canary - A free and open-source MMORPG server emulator
 * Copyright (©) 2019-2023 OpenTibiaBR <opentibiabr@outlook.com>
 * Repository: https://github.com/opentibiabr/canary
 * License: https://github.com/opentibiabr/canary/blob/main/LICENSE
 * Contributors: https://github.com/opentibiabr/canary/graphs/contributors
 * Website: https://docs.opentibiabr.com/
 */

#include "kv/kv.hpp"
#include "utils/tools.hpp"
#include "injection_fixture.hpp"

class KVTest : public ::testing::Test {
public:
	InjectionFixture &fixture() {
		return fixture_;
	}

private:
	InjectionFixture fixture_ {};
};

namespace {
	/// Store backed by a plain map that counts how often the backing storage is read.
	class CountingKV final : public KVStore {
	public:
		using KVStore::KVStore;

		std::unordered_map<std::string, ValueWrapper> backing;
		std::function<void()> duringLoad;
		std::function<void()> duringSave;
		int loads = 0;
		int prefixLoads = 0;
		bool failValues = false;

	private:
		std::optional<std::vector<std::pair<std::string, ValueWrapper>>> loadValues(const std::string &prefix) override {
			std::vector<std::pair<std::string, ValueWrapper>> values;
			for (const auto &[key, value] : backing) {
				if (key.starts_with(prefix)) {
					values.emplace_back(key, value);
				}
			}
			if (duringLoad) {
				std::exchange(duringLoad, nullptr)();
			}
			return failValues ? std::nullopt : std::optional(values);
		}

		std::optional<ValueWrapper> load(const std::string &key) override {
			++loads;
			const auto it = backing.find(key);
			const auto result = it != backing.end() ? std::optional(it->second) : std::nullopt;
			if (duringLoad) {
				std::exchange(duringLoad, nullptr)();
			}
			return result;
		}

		bool save(const std::string &key, const ValueWrapper &value) override {
			if (duringSave) {
				std::exchange(duringSave, nullptr)();
			}
			if (value.isDeleted()) {
				backing.erase(key);
			} else {
				backing.insert_or_assign(key, value);
			}
			return true;
		}

		std::vector<std::string> loadPrefix(const std::string &) override {
			++prefixLoads;
			return {};
		}
	};
}

TEST_F(KVTest, PreloadedScopeNeedsNoFurtherReads) {
	auto [logger] = fixture().get<Logger>();
	CountingKV kv(logger);
	kv.backing = { { "player.7.a", ValueWrapper(1) }, { "player.7.gems.b", ValueWrapper(2) }, { "player.77.a", ValueWrapper(3) } };
	kv.preload("player.7.");

	const auto player = kv.scoped("player")->scoped("7");
	ASSERT_TRUE(player->get("a").has_value());
	EXPECT_EQ(1, player->get("a")->get<int>());
	EXPECT_EQ(2, player->scoped("gems")->get("b")->get<int>());
	EXPECT_EQ(2, player->get("Gems.B")->get<int>()) << "the database compares keys without case";
	EXPECT_FALSE(player->get("unset").has_value());
	EXPECT_EQ((std::unordered_set<std::string> { "b" }), player->scoped("gems")->keys());
	EXPECT_EQ(0, kv.loads);
	EXPECT_EQ(0, kv.prefixLoads);

	EXPECT_EQ(3, kv.get("player.77.a")->get<int>()) << "other players are not part of the scope";
	EXPECT_EQ(1, kv.loads);
}

TEST_F(KVTest, PreloadNeverReplacesUnsavedChanges) {
	auto [logger] = fixture().get<Logger>();
	CountingKV kv(logger);
	kv.backing = { { "player.7.changed", ValueWrapper(1) }, { "player.7.removed", ValueWrapper(1) } };
	kv.set("player.7.changed", 2);
	kv.remove("player.7.removed");
	kv.preload("player.7.");
	kv.set("player.7.added", 3);

	EXPECT_EQ(2, kv.get("player.7.changed")->get<int>());
	EXPECT_FALSE(kv.get("player.7.removed").has_value());
	EXPECT_EQ(3, kv.get("player.7.added")->get<int>());
	EXPECT_EQ((std::unordered_set<std::string> { "changed", "added" }), kv.keys("player.7."));
}

TEST_F(KVTest, PreloadIsForgottenOnFlush) {
	auto [logger] = fixture().get<Logger>();
	CountingKV kv(logger);
	kv.backing = { { "player.7.a", ValueWrapper(1) } };
	kv.preload("player.7.");
	kv.set("player.7.a", 2);
	kv.set("player.7.b", 3);
	kv.flush();
	EXPECT_EQ(2, kv.get("player.7.a")->get<int>());
	ASSERT_TRUE(kv.get("player.7.b").has_value());

	// A flush while the rows are being read makes them outdated.
	kv.duringLoad = [&kv] {
		kv.set("player.7.a", 5);
		kv.flush();
	};
	kv.preload("player.7.");
	EXPECT_EQ(5, kv.get("player.7.a")->get<int>());
}

TEST_F(KVTest, PreloadingAgainFindsNewRows) {
	auto [logger] = fixture().get<Logger>();
	CountingKV kv(logger);
	kv.preload("player.7.");
	EXPECT_FALSE(kv.get("player.7.a").has_value());
	kv.backing.insert_or_assign("player.7.a", ValueWrapper(4));
	kv.preload("player.7.");
	ASSERT_TRUE(kv.get("player.7.a").has_value());
	EXPECT_EQ(4, kv.get("player.7.a")->get<int>());
}

TEST_F(KVTest, FailedPreloadFallsBackToSingleReads) {
	auto [logger] = fixture().get<Logger>();
	CountingKV kv(logger);
	kv.backing = { { "player.7.a", ValueWrapper(1) } };
	kv.failValues = true;
	kv.preload("player.7.");
	ASSERT_TRUE(kv.get("player.7.a").has_value());
	EXPECT_EQ(1, kv.loads);
}

TEST_F(KVTest, MissingKeyIsLoadedOnlyOnce) {
	auto [logger] = fixture().get<Logger>();
	CountingKV kv(logger);
	EXPECT_FALSE(kv.get("missing").has_value());
	EXPECT_FALSE(kv.get("missing").has_value());
	EXPECT_EQ(1, kv.loads);
	EXPECT_FALSE(kv.keys().contains("missing"));

	kv.flush();
	EXPECT_TRUE(kv.backing.empty()) << "misses must never be persisted";
}

TEST_F(KVTest, SettingAMissingKeyMakesItVisible) {
	auto [logger] = fixture().get<Logger>();
	CountingKV kv(logger);
	EXPECT_FALSE(kv.get("key").has_value());
	kv.set("key", 7);
	ASSERT_TRUE(kv.get("key").has_value());
	EXPECT_EQ(7, kv.get("key")->get<int>());
}

TEST_F(KVTest, ForceLoadBypassesAKnownMiss) {
	auto [logger] = fixture().get<Logger>();
	CountingKV kv(logger);
	EXPECT_FALSE(kv.get("key").has_value());
	kv.backing.insert_or_assign("key", ValueWrapper(5));
	ASSERT_TRUE(kv.get("key", true).has_value());
	EXPECT_TRUE(kv.get("key").has_value());
}

TEST_F(KVTest, KeySetWhileLoadingIsNotCachedAsMissing) {
	auto [logger] = fixture().get<Logger>();
	CountingKV kv(logger);
	kv.duringLoad = [&kv] {
		kv.set("key", 9);
		kv.flush();
	};
	EXPECT_FALSE(kv.get("key").has_value());
	ASSERT_TRUE(kv.get("key").has_value());
	EXPECT_EQ(9, kv.get("key")->get<int>());
}

TEST_F(KVTest, MissDuringFlushIsForgottenOnceSaved) {
	auto [logger] = fixture().get<Logger>();
	CountingKV kv(logger);
	kv.set("key", 3);
	kv.duringSave = [&kv] { EXPECT_FALSE(kv.get("key").has_value()); };
	kv.flush();
	ASSERT_TRUE(kv.get("key").has_value());
	EXPECT_EQ(3, kv.get("key")->get<int>());
}

TEST_F(KVTest, SetAndGetIntegerValue) {
	auto [kv] = fixture().get<KVStore>();
	kv.set("keyInt", 42);
	ASSERT_TRUE(kv.get("keyInt").has_value());
	EXPECT_EQ(42, kv.get("keyInt")->get<int>());
}

TEST_F(KVTest, SetAndGetBooleanValue) {
	auto [kv] = fixture().get<KVStore>();
	kv.set("keyBool", true);
	ASSERT_TRUE(kv.get("keyBool").has_value());
	EXPECT_TRUE(kv.get("keyBool")->get<bool>());
}

TEST_F(KVTest, SetAndGetStringValue) {
	auto [kv] = fixture().get<KVStore>();
	kv.set("keyString", std::string("hello"));
	ASSERT_TRUE(kv.get("keyString").has_value());
	EXPECT_EQ(std::string("hello"), kv.get("keyString")->get<std::string>());
}

TEST_F(KVTest, SetAndGetDoubleValue) {
	auto [kv] = fixture().get<KVStore>();
	kv.set("keyDouble", 3.14);
	ASSERT_TRUE(kv.get("keyDouble").has_value());
	EXPECT_DOUBLE_EQ(3.14, kv.get("keyDouble")->get<double>());
}

TEST_F(KVTest, OverwriteExistingKey) {
	auto [kv] = fixture().get<KVStore>();
	kv.set("keyInt", 42);
	kv.set("keyInt", 43);
	ASSERT_TRUE(kv.get("keyInt").has_value());
	EXPECT_EQ(43, kv.get("keyInt")->get<int>());
}

TEST_F(KVTest, MultipleKeyValuePairs) {
	auto [kv] = fixture().get<KVStore>();
	kv.set("key1", 1);
	kv.set("key2", 2);
	kv.set("key3", 3);
	ASSERT_TRUE(kv.get("key1").has_value());
	ASSERT_TRUE(kv.get("key2").has_value());
	ASSERT_TRUE(kv.get("key3").has_value());
	EXPECT_EQ(1, kv.get("key1")->get<int>());
	EXPECT_EQ(2, kv.get("key2")->get<int>());
	EXPECT_EQ(3, kv.get("key3")->get<int>());
}

TEST_F(KVTest, NonExistantKey) {
	auto [kv] = fixture().get<KVStore>();
	EXPECT_FALSE(kv.get("non-existant").has_value());
	EXPECT_FALSE(kv.get("non-existant2").has_value());
}

TEST_F(KVTest, SetAndGetMapTypeValue) {
	auto [kv] = fixture().get<KVStore>();
	ValueWrapper mapValue { { "key1", 1 }, { "key2", 2 } };
	kv.set("keyMap", mapValue);
	ASSERT_TRUE(kv.get("keyMap").has_value());
	EXPECT_EQ(kv.get("keyMap")->get<MapType>(), mapValue.getVariant());
}

TEST_F(KVTest, SetAndGetArrayTypeValue) {
	auto [kv] = fixture().get<KVStore>();
	ValueWrapper arrayValue(ArrayType({ 1, 2, 3 }));
	kv.set("keyArray", arrayValue);
	ASSERT_TRUE(kv.get("keyArray").has_value());
	EXPECT_EQ(kv.get("keyArray")->get<ArrayType>(), arrayValue.getVariant());
}

TEST_F(KVTest, MixedTypesInMapType) {
	auto [kv] = fixture().get<KVStore>();
	ValueWrapper mixedMap { { "keyInt", 1 }, { "keyString", std::string("hello") }, { "keyDouble", 3.14 } };
	kv.set("keyMixedMap", mixedMap);
	ASSERT_TRUE(kv.get("keyMixedMap").has_value());
	EXPECT_EQ(kv.get("keyMixedMap")->get<MapType>(), mixedMap.getVariant());
}

TEST_F(KVTest, NestedMapTypeAndArrayType) {
	auto [kv] = fixture().get<KVStore>();
	ValueWrapper nestedMap { { "keyArray", ValueWrapper { 1, 2 } }, { "keyInnerMap", ValueWrapper { { "key3", 3 } } } };
	kv.set("keyNested", nestedMap);
	ASSERT_TRUE(kv.get("keyNested").has_value());
	EXPECT_EQ(kv.get("keyNested")->get<MapType>(), nestedMap.getVariant());
}

TEST_F(KVTest, ScopedKv) {
	auto [kv] = fixture().get<KVStore>();
	auto scoped = kv.scoped("scope-name");
	scoped->set("key1", 1);
	ASSERT_TRUE(scoped->get("key1").has_value());
	ASSERT_TRUE(kv.get("scope-name.key1").has_value());
	EXPECT_EQ(1, scoped->get("key1")->get<int>());
	EXPECT_EQ(1, kv.get("scope-name.key1")->get<int>());
}

TEST_F(KVTest, NestedScopedKv) {
	auto [kv] = fixture().get<KVStore>();
	auto scoped = kv.scoped("scope-name");
	auto nestedScoped = scoped->scoped("nested-scope-name");
	auto nestedScoped2 = nestedScoped->scoped("nested-scope-name2");
	nestedScoped2->set("key1", 1);
	ASSERT_TRUE(nestedScoped2->get("key1").has_value());
	ASSERT_TRUE(nestedScoped->get("nested-scope-name2.key1").has_value());
	ASSERT_TRUE(scoped->get("nested-scope-name.nested-scope-name2.key1").has_value());
	ASSERT_TRUE(kv.get("scope-name.nested-scope-name.nested-scope-name2.key1").has_value());
	EXPECT_EQ(1, nestedScoped2->get("key1")->get<int>());
	EXPECT_EQ(1, nestedScoped->get("nested-scope-name2.key1")->get<int>());
	EXPECT_EQ(1, scoped->get("nested-scope-name.nested-scope-name2.key1")->get<int>());
	EXPECT_EQ(1, kv.get("scope-name.nested-scope-name.nested-scope-name2.key1")->get<int>());
}

TEST_F(KVTest, RemovingAnElement) {
	auto [kv] = fixture().get<KVStore>();
	kv.set("key1", 1);
	kv.set("key2", 2);
	ASSERT_TRUE(kv.get("key1").has_value());
	ASSERT_TRUE(kv.get("key2").has_value());
	kv.set("key1", ValueWrapper::deleted());
	EXPECT_FALSE(kv.get("key1").has_value());
	ASSERT_TRUE(kv.get("key2").has_value());
	EXPECT_EQ(2, kv.get("key2")->get<int>());
	kv.remove("key2");
	EXPECT_FALSE(kv.get("key2").has_value());
}

TEST_F(KVTest, KeysSkipDeletedEntries) {
	auto [kv] = fixture().get<KVStore>();
	kv.set("key1", 1);
	kv.set("key2", 2);
	kv.remove("key1");
	auto keys = kv.keys();
	EXPECT_FALSE(keys.contains("key1"));
	EXPECT_TRUE(keys.contains("key2"));
}
