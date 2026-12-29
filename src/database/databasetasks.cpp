/**
 * Canary - A free and open-source MMORPG server emulator
 * Copyright (©) 2019–present OpenTibiaBR <opentibiabr@outlook.com>
 * Repository: https://github.com/opentibiabr/canary
 * License: https://github.com/opentibiabr/canary/blob/main/LICENSE
 * Contributors: https://github.com/opentibiabr/canary/graphs/contributors
 * Website: https://docs.opentibiabr.com/
 */

#include "database/databasetasks.hpp"

#include "game/scheduling/dispatcher.hpp"
#include "lib/thread/thread_pool.hpp"
#include "lib/di/container.hpp"

DatabaseTasks::DatabaseTasks(ThreadPool &threadPool, Database &db) :
	db(db), threadPool(threadPool) {
}

DatabaseTasks &DatabaseTasks::getInstance() {
	return inject<DatabaseTasks>();
}

void DatabaseTasks::execute(const std::string &query, const std::function<void(DBResult_ptr, bool)> &callback /* nullptr */) {
	enqueue([this, query, callback]() {
		bool success = db.executeQuery(query);
		if (callback != nullptr) {
			g_dispatcher().addEvent([callback, success]() { callback(nullptr, success); }, __FUNCTION__);
		}
	});
}

void DatabaseTasks::store(const std::string &query, const std::function<void(DBResult_ptr, bool)> &callback /* nullptr */) {
	enqueue([this, query, callback]() {
		DBResult_ptr result = db.storeQuery(query);
		if (callback != nullptr) {
			g_dispatcher().addEvent([callback, result]() { callback(result, true); }, __FUNCTION__);
		}
	});
}

void DatabaseTasks::flushDeferred() {
	enqueue([this]() {
		db.flushDeferred();
	});
}

void DatabaseTasks::enqueue(std::function<void()> task) {
	{
		std::scoped_lock lock(tasksLock);
		tasks.emplace_back(std::move(task));
		if (running) {
			return;
		}
		running = true;
	}
	threadPool.detach_task([this]() {
		runTasks();
	});
}

void DatabaseTasks::runTasks() {
	while (true) {
		std::function<void()> task;
		{
			std::scoped_lock lock(tasksLock);
			if (tasks.empty()) {
				running = false;
				return;
			}
			task = std::move(tasks.front());
			tasks.pop_front();
		}

		try {
			task();
		} catch (const std::exception &e) {
			g_logger().error("[{}] Database task failed: {}", __FUNCTION__, e.what());
		}
	}
}
