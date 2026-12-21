function onUpdateDatabase()
	logger.info("Updating database to version 60 (add player kill weight column)")

	local column = db.storeQuery("SHOW COLUMNS FROM `player_kills` LIKE 'weight';")
	if column then
		logger.warn("Column player_kills.weight already exists, skipping migration")
		Result.free(column)
		return true
	end

	if not db.query("ALTER TABLE `player_kills` ADD COLUMN `weight` decimal(5,4) UNSIGNED NOT NULL DEFAULT '1.0000' AFTER `unavenged`;") then
		logger.error("Failed to add player_kills.weight column.")
		return false
	end

	return true
end
