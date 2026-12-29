-- Run from the repository root: luajit tests/lua/test_guild_war_kills.lua
-- A kill between two guilds at war must be stored, scored and announced without a blocking query.

TALKTYPE_CHANNEL_R1, CHANNEL_GUILD = 1, 0
SCREENSHOT_TYPE_DEATHPVP, SCREENSHOT_TYPE_DEATHPVE, SCREENSHOT_TYPE_PLAYERKILL = 1, 2, 3
announcementChannels = {}
Webhook = { sendMessage = function() end }

local death
function CreatureEvent()
	death = { register = function() end }
	return death
end

local broadcasts, messages, queries, pending = {}, {}, {}, {}
local kills, war = {}, nil
Game = {
	broadcastMessage = function(text)
		broadcasts[#broadcasts + 1] = text
	end,
}
Result = {
	getNumber = function(row, column)
		return assert(row[column], column)
	end,
	free = function() end,
}

local function run(query)
	queries[#queries + 1] = query
	if query:find("INSERT INTO `guildwar_kills`", 1, true) then
		local killer, target, guild = query:match("VALUES %('([^']+)', '([^']+)', (%d+), %d+, %d+, 9%)$")
		assert(killer and target, "malformed insert: " .. query)
		kills[#kills + 1] = tonumber(guild)
	elseif query:find("^UPDATE `guild_wars`") then
		war = nil
	end
	return true
end

local function store(query)
	queries[#queries + 1] = query
	if not war then
		return false
	end
	if query:find("^SELECT `id`") then
		return { id = 9 }
	end
	local killerGuild = tonumber(query:match("`killerguild` = (%d+)%) AS `killer_kills`"))
	local row = { frags_limit = war.limit, killer_kills = 0, target_kills = 0 }
	for _, guild in ipairs(kills) do
		local column = guild == killerGuild and "killer_kills" or "target_kills"
		row[column] = row[column] + 1
	end
	return row
end

db = {
	escapeString = function(text)
		return "'" .. text .. "'"
	end,
	query = function()
		error("blocking query during a death")
	end,
	storeQuery = function()
		error("blocking query during a death")
	end,
	asyncQuery = function(query, callback)
		pending[#pending + 1] = function()
			local success = run(query)
			if callback then
				callback(success)
			end
		end
	end,
	asyncStoreQuery = function(query, callback)
		pending[#pending + 1] = function()
			callback(store(query))
		end
	end,
}

local function finishQueries()
	while #pending > 0 do
		table.remove(pending, 1)()
	end
end

local guilds = {}
function Guild(id)
	return guilds[id]
end

local function newGuild(id, name)
	local member = {
		sendChannelMessage = function(_, author, text)
			assert(author == "")
			messages[#messages + 1] = text
		end,
	}
	guilds[id] = {
		getId = function()
			return id
		end,
		getName = function()
			return name
		end,
		getMembersOnline = function()
			return { member }
		end,
	}
	return guilds[id]
end

local function newPlayer(name, guild)
	local values = { isPlayer = true, isMonster = false, getName = name, getGuild = guild or false, getGuid = 1, getLevel = 100, getMarkdownLink = name }
	local player = { takeScreenshot = function() end }
	for method, value in pairs(values) do
		player[method] = function()
			return value
		end
	end
	player.getKillers = function()
		return {}
	end
	return player
end

dofile("data/scripts/creaturescripts/player/death.lua")

local red, blue = newGuild(1, "Red"), newGuild(2, "Blue")
local alice, bob, loner = newPlayer("Alice", red), newPlayer("Bob", blue), newPlayer("Loner", nil)

local function kill(killer, target)
	messages, broadcasts, queries = {}, {}, {}
	death.onDeath(target, nil, killer, killer, false, false)
	finishQueries()
end

-- No war, no guild or the same guild: the death is recorded and nothing else happens.
kill(alice, bob)
assert(#kills == 0 and #messages == 0 and queries[1]:find("INSERT INTO `player_deaths`", 1, true))
war = { limit = 2 }
kill(loner, bob)
kill(alice, loner)
kill(alice, alice)
kill(nil, bob)
assert(#kills == 0 and #messages == 0)

-- Both guilds see the score, from the side of the player who died.
kill(alice, bob)
assert(#kills == 1 and #messages == 2 and #broadcasts == 0)
assert(messages[1] == "Bob was killed by Alice. The new score is: Blue 0:1 Red (frags limit: 2)", messages[1])
kill(bob, alice)
assert(messages[1] == "Alice was killed by Bob. The new score is: Red 1:1 Blue (frags limit: 2)", messages[1])

-- Reaching the limit ends the war once, even when more deaths are already being handled.
messages, broadcasts = {}, {}
for _ = 1, 3 do
	death.onDeath(bob, nil, alice, alice, false, false)
end
finishQueries()
assert(#broadcasts == 1 and broadcasts[1] == "Red has just won the war against Blue.", #broadcasts)
assert(war == nil and #pending == 0)

print("test_guild_war_kills: OK")
