#include "database/database.hpp"

#include <gtest/gtest.h>

namespace {
	class DeferredQueriesDBTest : public ::testing::Test {
	protected:
		void SetUp() override {
			ASSERT_TRUE(db.executeQuery("DROP TABLE IF EXISTS `deferred_queries_test`"));
			ASSERT_TRUE(db.executeQuery("CREATE TABLE `deferred_queries_test` (`id` INT PRIMARY KEY, `value` INT NOT NULL) ENGINE=InnoDB"));
			ASSERT_TRUE(db.executeQuery("INSERT INTO `deferred_queries_test` VALUES (1, 10)"));
		}

		void TearDown() override {
			db.executeQuery("DROP TABLE IF EXISTS `deferred_queries_test`");
		}

		bool defer(const std::string &query) {
			return db.deferQueries([&] { return db.executeQuery(query); });
		}

		/// Reads over a second connection, which sees only what has really been written.
		int storedValue(int id = 1) {
			int value = -1;
			std::thread([&] {
				MYSQL* other = mysql_init(nullptr);
				const char* host = std::getenv("TEST_DB_HOST");
				const char* port = std::getenv("TEST_DB_PORT");
				const char* password = std::getenv("TEST_DB_PASSWORD");
				if (mysql_real_connect(other, host ? host : "127.0.0.1", "root", password ? password : "root", schema.c_str(), port ? std::atoi(port) : 3306, nullptr, 0)) {
					mysql_query(other, fmt::format("SELECT `value` FROM `deferred_queries_test` WHERE `id` = {}", id).c_str());
					if (MYSQL_RES* result = mysql_store_result(other)) {
						if (const auto row = mysql_fetch_row(result)) {
							value = std::atoi(row[0]);
						}
						mysql_free_result(result);
					}
				}
				mysql_close(other);
			}).join();
			return value;
		}

		int readValue(int id = 1) {
			const auto result = db.storeQuery(fmt::format("SELECT `value` FROM `deferred_queries_test` WHERE `id` = {}", id));
			return result ? result->getNumber<int>("value") : -1;
		}

		Database &db = g_database();
		std::string schema = db.storeQuery("SELECT DATABASE() AS `v`")->getString("v");
	};
}

TEST_F(DeferredQueriesDBTest, IsWrittenOnlyByAFlush) {
	ASSERT_TRUE(defer("UPDATE `deferred_queries_test` SET `value` = 20"));
	EXPECT_FALSE(Database::isDeferring());
	EXPECT_EQ(10, storedValue());
	std::thread([this] { db.flushDeferred(); }).join();
	EXPECT_EQ(20, storedValue());
}

TEST_F(DeferredQueriesDBTest, LaterReadsSeeTheQueuedWrite) {
	ASSERT_TRUE(defer("UPDATE `deferred_queries_test` SET `value` = 20"));
	EXPECT_EQ(20, readValue());
}

TEST_F(DeferredQueriesDBTest, LaterWritesAreAppliedOnTop) {
	ASSERT_TRUE(defer("UPDATE `deferred_queries_test` SET `value` = 20"));
	ASSERT_TRUE(db.executeQuery("UPDATE `deferred_queries_test` SET `value` = `value` + 5"));
	EXPECT_EQ(25, readValue());

	ASSERT_TRUE(defer("UPDATE `deferred_queries_test` SET `value` = 40"));
	EXPECT_TRUE(DBTransaction::executeWithinTransaction([this] {
		return db.executeQuery("UPDATE `deferred_queries_test` SET `value` = `value` + 2");
	}));
	EXPECT_EQ(42, readValue());
}

TEST_F(DeferredQueriesDBTest, QueuedWritesKeepTheirOrder) {
	for (int i = 1; i <= 20; ++i) {
		ASSERT_TRUE(defer(fmt::format("UPDATE `deferred_queries_test` SET `value` = `value` * 3 % 1009 + {}", i)));
	}
	int expected = 10;
	for (int i = 1; i <= 20; ++i) {
		expected = expected * 3 % 1009 + i;
	}
	EXPECT_EQ(expected, readValue());
}

TEST_F(DeferredQueriesDBTest, FailedTransactionLeavesNothingBehind) {
	ASSERT_TRUE(db.deferQueries([this] {
		return db.executeQuery("UPDATE `deferred_queries_test` SET `value` = 99")
			&& db.executeQuery("INSERT INTO `deferred_queries_test` VALUES (1, 1)");
	}));
	ASSERT_TRUE(defer("INSERT INTO `deferred_queries_test` VALUES (2, 7)"));
	EXPECT_EQ(10, readValue()) << "a duplicate key must roll back the whole transaction";
	EXPECT_EQ(7, readValue(2)) << "the next queued transaction is still written";
}

TEST_F(DeferredQueriesDBTest, RejectedCallbackQueuesNothing) {
	EXPECT_FALSE(db.deferQueries([this] {
		db.executeQuery("UPDATE `deferred_queries_test` SET `value` = 99");
		return false;
	}));
	EXPECT_THROW(db.deferQueries([this]() -> bool {
		db.executeQuery("UPDATE `deferred_queries_test` SET `value` = 98");
		throw DatabaseException("stop");
	}),
	             DatabaseException);
	EXPECT_FALSE(Database::isDeferring());
	EXPECT_EQ(10, readValue());
}

TEST_F(DeferredQueriesDBTest, QueuedWritesStayOutOfAnOpenTransaction) {
	EXPECT_FALSE(DBTransaction::executeWithinTransactionRollbackOnFailure([this] {
		db.executeQuery("UPDATE `deferred_queries_test` SET `value` = 50");
		defer("INSERT INTO `deferred_queries_test` VALUES (3, 30)");
		db.executeQuery("UPDATE `deferred_queries_test` SET `value` = 51");
		return false;
	}));
	EXPECT_EQ(10, readValue()) << "the rollback must still cover both updates";
	EXPECT_EQ(30, readValue(3));
}

TEST_F(DeferredQueriesDBTest, EscapingDoesNotWaitForARunningQuery) {
	std::thread slow([this] { db.executeQuery("SELECT SLEEP(1)"); });
	std::this_thread::sleep_for(std::chrono::milliseconds(200));
	const auto start = std::chrono::steady_clock::now();
	EXPECT_EQ("'it\\'s'", db.escapeString("it's"));
	EXPECT_LT(std::chrono::steady_clock::now() - start, std::chrono::milliseconds(300));
	slow.join();
}
