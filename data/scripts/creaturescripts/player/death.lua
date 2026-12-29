local deathListEnabled = true

local function getKillerInfo(killer)
	local byPlayer = 0
	local killerName

	if killer then
		if killer:isPlayer() then
			byPlayer = 1
		else
			local master = killer:getMaster()
			if master and master ~= killer and master:isPlayer() then
				killer = master
				byPlayer = 1
			end
		end

		killerName = killer:isMonster() and killer:getType():getNameDescription() or killer:getName()
	else
		killerName = "field item"
	end

	return killerName, byPlayer
end

local function getMostDamageInfo(mostDamageKiller)
	local byPlayerMostDamage = 0
	local mostDamageKillerName

	if mostDamageKiller then
		if mostDamageKiller:isPlayer() then
			byPlayerMostDamage = 1
		else
			local master = mostDamageKiller:getMaster()
			if master and master ~= mostDamageKiller and master:isPlayer() then
				mostDamageKiller = master
				byPlayerMostDamage = 1
			end
		end

		mostDamageKillerName = mostDamageKiller:isMonster() and mostDamageKiller:getType():getNameDescription() or mostDamageKiller:getName()
	else
		mostDamageKillerName = "field item"
	end

	return mostDamageKillerName, byPlayerMostDamage
end

local function serializeParticipants(participants)
	if not participants or #participants == 0 then
		return ""
	end

	local result = {}
	for _, participant in ipairs(participants) do
		local entry = string.format("Name: %s\nType: %s", participant.name, participant.type)
		result[#result + 1] = entry
	end
	return table.concat(result, "\n\n")
end

local function saveDeathRecord(playerGuid, player, killerName, byPlayer, mostDamageName, byPlayerMostDamage, unjustified, mostDamageUnjustified, participants)
	local participantsString = serializeParticipants(participants)
	local query = string.format(
		"INSERT INTO `player_deaths` (`player_id`, `time`, `level`, `killed_by`, `is_player`, `mostdamage_by`, `mostdamage_is_player`, `unjustified`, `mostdamage_unjustified`, `participants`) " .. "VALUES (%d, %d, %d, %s, %d, %s, %d, %d, %d, %s)",
		playerGuid,
		os.time(),
		player:getLevel(),
		db.escapeString(killerName),
		byPlayer,
		db.escapeString(mostDamageName),
		byPlayerMostDamage,
		unjustified and 1 or 0,
		mostDamageUnjustified and 1 or 0,
		db.escapeString(participantsString)
	)
	-- Nothing reads this row back during the death, so the game does not wait for it.
	db.asyncQuery(query)
end

-- Wars this server run has already announced as won; deaths handled while the war is being closed must not announce it again.
local finishedWars = {}

local function sendToGuild(guild, message)
	if not guild then
		return
	end

	for _, member in ipairs(guild:getMembersOnline()) do
		member:sendChannelMessage("", message, TALKTYPE_CHANNEL_R1, CHANNEL_GUILD)
	end
end

local function updateGuildWarScore(war)
	db.asyncStoreQuery(
		string.format(
			"SELECT `frags_limit`, "
				.. "(SELECT COUNT(1) FROM `guildwar_kills` WHERE `warid` = %d AND `killerguild` = %d) AS `killer_kills`, "
				.. "(SELECT COUNT(1) FROM `guildwar_kills` WHERE `warid` = %d AND `killerguild` = %d) AS `target_kills` "
				.. "FROM `guild_wars` WHERE `id` = %d AND `status` = 1",
			war.id,
			war.killerGuildId,
			war.id,
			war.targetGuildId,
			war.id
		),
		function(resultId)
			if not resultId then
				return
			end

			local killerKills = Result.getNumber(resultId, "killer_kills")
			local targetKills = Result.getNumber(resultId, "target_kills")
			local fragsLimit = Result.getNumber(resultId, "frags_limit")
			Result.free(resultId)

			if finishedWars[war.id] then
				return
			end

			local limitText = fragsLimit > 0 and string.format(" (frags limit: %d)", fragsLimit) or ""
			local message = string.format("%s was killed by %s. The new score is: %s %d:%d %s%s", war.targetName, war.killerName, war.targetGuildName, targetKills, killerKills, war.killerGuildName, limitText)
			-- The members may have logged out while the queries ran, so the guilds are looked up again.
			sendToGuild(Guild(war.killerGuildId), message)
			sendToGuild(Guild(war.targetGuildId), message)

			-- A limit of 0 means the war has none.
			if fragsLimit > 0 and killerKills >= fragsLimit then
				finishedWars[war.id] = true
				db.asyncQuery(string.format("UPDATE `guild_wars` SET `status` = 4, `ended` = %d WHERE `status` = 1 AND `id` = %d", os.time(), war.id))
				Game.broadcastMessage(string.format("%s has just won the war against %s.", war.killerGuildName, war.targetGuildName))
			end
		end
	)
end

local function handleGuildWar(player, killer)
	if not killer or not killer:isPlayer() then
		return
	end

	local targetGuild, killerGuild = player:getGuild(), killer:getGuild()
	if not targetGuild or not killerGuild or targetGuild:getId() == killerGuild:getId() then
		return
	end

	-- Plain values only: the players can be gone by the time the queries finish.
	local war = {
		killerName = killer:getName(),
		killerGuildId = killerGuild:getId(),
		killerGuildName = killerGuild:getName(),
		targetName = player:getName(),
		targetGuildId = targetGuild:getId(),
		targetGuildName = targetGuild:getName(),
	}
	local killTime = os.time()

	db.asyncStoreQuery(
		string.format("SELECT `id` FROM `guild_wars` WHERE `status` = 1 AND ((`guild1` = %d AND `guild2` = %d) OR (`guild1` = %d AND `guild2` = %d))", war.killerGuildId, war.targetGuildId, war.targetGuildId, war.killerGuildId),
		function(resultId)
			if not resultId then
				return
			end

			war.id = Result.getNumber(resultId, "id")
			Result.free(resultId)
			if finishedWars[war.id] then
				return
			end

			local insert = string.format(
				"INSERT INTO `guildwar_kills` (`killer`, `target`, `killerguild`, `targetguild`, `time`, `warid`) VALUES (%s, %s, %d, %d, %d, %d)",
				db.escapeString(war.killerName),
				db.escapeString(war.targetName),
				war.killerGuildId,
				war.targetGuildId,
				killTime,
				war.id
			)
			-- The score counts these rows, so it is read only once this one is stored.
			db.asyncQuery(insert, function(success)
				if success then
					updateGuildWarScore(war)
				end
			end)
		end
	)
end

local playerDeath = CreatureEvent("PlayerDeath")

function playerDeath.onDeath(player, corpse, killer, mostDamageKiller, unjustified, mostDamageUnjustified)
	if not deathListEnabled then
		return
	end

	local killers = player:getKillers(false)
	local participants = {}
	for _, entry in ipairs(killers) do
		local name = entry:isMonster() and entry:getType():getNameDescription() or entry:getName()
		local type = entry:isPlayer() and "player" or "monster"
		participants[#participants + 1] = { name = name, type = type }
	end

	local killerName, byPlayer = getKillerInfo(killer)
	local mostDamageName, byPlayerMostDamage = getMostDamageInfo(mostDamageKiller)

	player:takeScreenshot(byPlayer == 1 and SCREENSHOT_TYPE_DEATHPVP or SCREENSHOT_TYPE_DEATHPVE)

	if mostDamageKiller and mostDamageKiller:isPlayer() then
		mostDamageKiller:takeScreenshot(SCREENSHOT_TYPE_PLAYERKILL)
	end

	local playerGuid = player:getGuid()
	saveDeathRecord(playerGuid, player, killerName, byPlayer, mostDamageName, byPlayerMostDamage, unjustified, mostDamageUnjustified, participants)

	Webhook.sendMessage(":skull_crossbones: " .. player:getMarkdownLink() .. " has died. Killed at level _" .. player:getLevel() .. "_ by **" .. killerName .. "**.", announcementChannels["player-kills"])
	handleGuildWar(player, killer)
end

playerDeath:register()
