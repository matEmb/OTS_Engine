--[[
	Player bots ("dummy players")

	Each bot is a real database character logged into the world without a client
	(Game.createPlayerBot). It is a normal Player, not an NPC: other players can
	target, attack and kill it under the usual PvP rules, and it dies, respawns and
	is saved like any other character.

	Behaviour, driven by one global tick:
	- patrols back and forth between `route.from` and `route.to`, walking like a
	  client map-click (player:autoWalk) along paths from the server pathfinder;
	- heals itself every tick like a real player: one healing spell
	  (player:castSpell: real mana, level, vocation and cooldown checks) plus one
	  built-in potion (health when hurt, otherwise mana);
	- respawns after death at a random point of the route and recovers lost levels.

	Caster bots (`casters`) stand in groups, each stacked on one tile in red fist
	mode. A group casts the same area spell in the same tick, to load-test
	simultaneous area combat; each group has its own moment (`castAt`).
	They hit every player in range, so real players nearby can be killed.

	Characters and their accounts are created at startup when missing. Each bot
	gets its own account whose password cannot authenticate, so nobody can log
	into a bot. A name that already belongs to another account is never touched.
]]

local PlayerBots = {
	enabled = true,
	count = 100, -- at most #FIRST_NAMES * #LAST_NAMES
	level = 1000,
	route = { from = Position(32391, 32215, 7), to = Position(32355, 32215, 7) },

	casters = {
		enabled = true,
		vocation = 1, -- sorcerer
		-- `count` is at most #FIRST_NAMES per last name; a last name belongs to one group only.
		-- `castAt` is the group's second within each volleyInterval; keep groups at least 3 apart.
		groups = {
			{ position = Position(32370, 32215, 7), count = 20, lastNames = { "Emberfall", "Ashfall" }, castAt = 0 },
			{ position = Position(32372, 32163, 7), count = 10, lastNames = { "Cinderfall" }, castAt = 14 },
			{ position = Position(32368, 32163, 7), count = 10, lastNames = { "Flamefall" }, castAt = 28 },
		},
		words = "exevo gran mas flam", -- Hell's Core
		volleyInterval = 42, -- seconds between a group's volleys; must exceed the spell cooldown (40s) by 2, see castVolley
		settleDelay = 15, -- seconds a full group must be in place first; outlasts loginProtectionTime
	},

	tickInterval = 1000, -- ms; also the healing reaction time (spell and potion exhaust are 1s)
	respawnDelay = 10 * 1000, -- ms after death before the bot logs back in
	spawnsPerTick = 5, -- staggers logins so 100 bots do not appear in one frame
	pathSearchesPerTick = 25, -- bounds pathfinding cost per tick across all bots
	stuckTicks = 30, -- ticks without progress before the bot is put back on its route
	endpointPause = { 1, 3 }, -- ticks to idle at each end of the route (min, max)
	accountPrefix = "playerbot_",

	-- Per base vocation id. Spells are tried top to bottom and the first one that
	-- casts wins; `below` is the health percent trigger. The potion is used in the
	-- same tick as the spell, as players do, since potions have their own exhaust.
	vocations = {
		[4] = { -- knight
			lookType = 131,
			magicLevel = 12,
			spells = { { words = "exura gran ico", below = 40 }, { words = "exura med ico", below = 95 } },
			healthPotion = { below = 80, min = 875, max = 1125 }, -- supreme health potion
		},
		[3] = { -- paladin
			lookType = 129,
			magicLevel = 35,
			spells = { { words = "exura gran san", below = 70 }, { words = "exura san", below = 95 } },
			healthPotion = { below = 75, min = 420, max = 580 }, -- ultimate spirit potion
		},
		[2] = { -- druid
			lookType = 130,
			magicLevel = 110,
			spells = { { words = "exura max vita", below = 60 }, { words = "exura vita", below = 95 } },
			healthPotion = { below = 50, min = 425, max = 575 }, -- great health potion
		},
		[1] = { -- sorcerer (casters only)
			lookType = 130,
			-- Kept low on purpose: the stacked casters also hit each other, and at a higher magic level
			-- one volley would kill the whole group, which earns skulls and ends red fist.
			magicLevel = 15,
			fixedMagicLevel = true,
			spells = { { words = "exura max vita", below = 60 }, { words = "exura vita", below = 95 } },
			healthPotion = { below = 50, min = 425, max = 575 }, -- great health potion
		},
	},
	-- Vocation cycle across bots (by first name), so the crowd is mixed.
	vocationCycle = { 4, 3, 2 },

	-- Used when no health potion was needed this tick.
	manaPotion = { below = 50, restorePercent = 25, say = "Aaaah..." },
}

-- Bot names are every first-name/last-name pair, in order, so names stay stable
-- across restarts and the first three match the original bots.
local FIRST_NAMES = { "Aldric", "Bryn", "Cedric", "Doran", "Edric", "Falk", "Garen", "Hale", "Ivor", "Joren" }
local LAST_NAMES = { "Vane", "Marlowe", "Holt", "Ashby", "Brandt", "Corwin", "Dunmore", "Ellery", "Fenwick", "Graves" }

-- Vocation stat gains (data/XML/vocations.xml) used when creating characters.
local VOCATION_GAINS = {
	[1] = { hp = 5, mana = 30, cap = 10 },
	[2] = { hp = 5, mana = 30, cap = 10 },
	[3] = { hp = 10, mana = 15, cap = 20 },
	[4] = { hp = 15, mana = 5, cap = 25 },
}

-- Never equal to a SHA1 hex digest nor a valid Argon2 hash: login is impossible.
local LOCKED_PASSWORD = "!playerbot-login-disabled"
local MAX_AUTOWALK_STEPS = 200
local RESPAWN_TICKS = math.max(1, math.ceil(PlayerBots.respawnDelay / PlayerBots.tickInterval))

local bots = {}
local botState = {}
local pathBudget = 0

local function buildCasters()
	local list = {}
	local casters = PlayerBots.casters
	if casters.enabled then
		for _, group in ipairs(casters.groups) do
			group.size = math.min(group.count, #FIRST_NAMES * #group.lastNames)
			for index = 0, group.size - 1 do
				local firstName = FIRST_NAMES[index % #FIRST_NAMES + 1]
				local lastName = group.lastNames[math.floor(index / #FIRST_NAMES) + 1]
				list[#list + 1] = { name = firstName .. " " .. lastName, vocation = casters.vocation, group = group }
			end
		end
	end
	return list
end

local function buildPatrolBots()
	local list = {}
	for lastIndex, lastName in ipairs(LAST_NAMES) do
		for firstIndex, firstName in ipairs(FIRST_NAMES) do
			if #list >= PlayerBots.count then
				return list
			end
			-- Pair i-th first with i-th last first, so "Aldric Vane", "Bryn Marlowe"... come early.
			local name = firstName .. " " .. LAST_NAMES[(lastIndex + firstIndex - 2) % #LAST_NAMES + 1]
			local vocation = PlayerBots.vocationCycle[(firstIndex - 1) % #PlayerBots.vocationCycle + 1]
			list[#list + 1] = { name = name, vocation = vocation }
		end
	end
	return list
end

local function experienceForLevel(level)
	return math.floor((((level - 6) * level + 17) * level - 12) / 6) * 100
end

local function distance(a, b)
	if a.z ~= b.z then
		return math.huge
	end
	return math.max(math.abs(a.x - b.x), math.abs(a.y - b.y))
end

local function isStandable(position)
	local tile = Tile(position)
	return tile and tile:getGround() and not tile:hasFlag(TILESTATE_BLOCKSOLID) and not tile:hasFlag(TILESTATE_BLOCKPATH)
end

-- A random walkable, unoccupied tile on the straight line between the route ends.
local function randomRoutePosition()
	local from, to = PlayerBots.route.from, PlayerBots.route.to
	for _ = 1, 10 do
		local t = math.random()
		local position = Position(from.x + math.floor((to.x - from.x) * t + 0.5), from.y + math.floor((to.y - from.y) * t + 0.5), from.z)
		local tile = Tile(position)
		if isStandable(position) and tile:getCreatureCount() == 0 then
			return position
		end
	end
	return from
end

-- Database provisioning ------------------------------------------------------

local function accountNameFor(bot)
	local slug = bot.name:lower():gsub("[^%w]", "")
	return (PlayerBots.accountPrefix .. slug):sub(1, 32)
end

local function selectId(query)
	local resultId = db.storeQuery(query)
	if not resultId then
		return nil
	end
	local id = Result.getNumber(resultId, "id")
	Result.free(resultId)
	return id
end

local function findAccount(bot)
	return selectId("SELECT `id` FROM `accounts` WHERE `name` = " .. db.escapeString(accountNameFor(bot)))
end

local function ensureAccount(bot)
	local accountId = findAccount(bot)
	if accountId then
		return accountId
	end

	db.query(string.format("INSERT INTO `accounts` (`name`, `password`, `type`, `creation`) VALUES (%s, %s, 1, %d)", db.escapeString(accountNameFor(bot)), db.escapeString(LOCKED_PASSWORD), os.time()))
	return findAccount(bot)
end

local function defaultTownId()
	local towns = Game.getTowns()
	return towns[1] and towns[1]:getId() or 1
end

local function ensureCharacter(bot)
	local vocation = PlayerBots.vocations[bot.vocation]
	local gains = VOCATION_GAINS[bot.vocation]
	if not vocation or not gains then
		logger.error("[PlayerBots] Bot '{}' has unsupported vocation {}", bot.name, bot.vocation)
		return false
	end

	local resultId = db.storeQuery("SELECT `account_id` FROM `players` WHERE `name` = " .. db.escapeString(bot.name))
	if resultId then
		local ownerId = Result.getNumber(resultId, "account_id")
		Result.free(resultId)
		if ownerId ~= findAccount(bot) then
			logger.warn("[PlayerBots] Character '{}' belongs to another account; it will not be used as a bot", bot.name)
			return false
		end
		-- Existing bots catch up with a raised magic level; level is restored on login.
		if vocation.fixedMagicLevel then
			db.query(string.format("UPDATE `players` SET `maglevel` = %d, `manaspent` = 0 WHERE `account_id` = %d", vocation.magicLevel, ownerId))
		else
			db.query(string.format("UPDATE `players` SET `maglevel` = GREATEST(`maglevel`, %d) WHERE `account_id` = %d", vocation.magicLevel, ownerId))
		end
		return true
	end

	local accountId = ensureAccount(bot)
	if not accountId then
		logger.error("[PlayerBots] Could not create account for bot '{}'", bot.name)
		return false
	end

	local level = math.max(8, PlayerBots.level)
	local health = 185 + (level - 8) * gains.hp
	local mana = 90 + (level - 8) * gains.mana
	local cap = 470 + (level - 8) * gains.cap
	local from = PlayerBots.route.from

	-- `lastlogin` is set so first-login scripts (welcome items, outfit window) never run for bots.
	db.query(string.format(
		"INSERT INTO `players` (`name`, `group_id`, `account_id`, `level`, `vocation`, `health`, `healthmax`, `experience`, "
			.. "`lookbody`, `lookfeet`, `lookhead`, `looklegs`, `looktype`, `maglevel`, `mana`, `manamax`, `town_id`, "
			.. "`posx`, `posy`, `posz`, `conditions`, `cap`, `sex`, `lastlogin`) VALUES "
			.. "(%s, 1, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, '', %d, 1, %d)",
		db.escapeString(bot.name), accountId, level, bot.vocation, health, health, experienceForLevel(level),
		math.random(0, 132), math.random(0, 132), math.random(0, 132), math.random(0, 132), vocation.lookType,
		vocation.magicLevel, mana, mana, defaultTownId(), from.x, from.y, from.z, cap, os.time()
	))
	return true
end

local function provision()
	local created = 0
	local ready = 0
	for _, bot in ipairs(bots) do
		local existed = db.storeQuery("SELECT `id` FROM `players` WHERE `name` = " .. db.escapeString(bot.name))
		if existed then
			Result.free(existed)
		end
		local ok = ensureCharacter(bot)
		botState[bot.name] = { ready = ok }
		if ok then
			ready = ready + 1
			if not existed then
				created = created + 1
			end
		end
	end
	logger.info("[PlayerBots] {} bots ready ({} created)", ready, created)
end

-- Healing --------------------------------------------------------------------

local function usePotion(player, vocation, healthPercent)
	local potion = vocation.healthPotion
	if potion and healthPercent < potion.below then
		player:addHealth(math.random(potion.min, potion.max))
		player:getPosition():sendMagicEffect(CONST_ME_MAGIC_BLUE)
		player:say(PlayerBots.manaPotion.say, TALKTYPE_MONSTER_SAY)
		return
	end

	local maxMana = player:getMaxMana()
	if maxMana > 0 and player:getMana() * 100 < maxMana * PlayerBots.manaPotion.below then
		player:addMana(math.ceil(maxMana * PlayerBots.manaPotion.restorePercent / 100))
		player:getPosition():sendMagicEffect(CONST_ME_MAGIC_BLUE)
		player:say(PlayerBots.manaPotion.say, TALKTYPE_MONSTER_SAY)
	end
end

local function heal(player)
	local vocation = PlayerBots.vocations[player:getVocation():getBaseId()]
	if not vocation then
		return
	end

	local healthPercent = player:getHealth() * 100 / math.max(1, player:getMaxHealth())
	for _, rule in ipairs(vocation.spells) do
		if healthPercent < rule.below and player:castSpell(rule.words) then
			break
		end
	end
	usePotion(player, vocation, healthPercent)
end

-- Pathfinding ----------------------------------------------------------------

local CANDIDATE_OFFSETS = { { 0, 0 }, { 0, -1 }, { 0, 1 }, { -1, 0 }, { 1, 0 }, { -1, -1 }, { 1, -1 }, { -1, 1 }, { 1, 1 } }

local function stepToward(from, to, maxStep)
	local dx = math.max(-maxStep, math.min(maxStep, to.x - from.x))
	local dy = math.max(-maxStep, math.min(maxStep, to.y - from.y))
	return Position(from.x + dx, from.y + dy, from.z)
end

-- One budgeted A* search. Returns the path, false when none, nil when out of budget.
local function search(player, target, minDist, maxDist, maxSearchDist)
	if pathBudget <= 0 then
		return nil
	end
	pathBudget = pathBudget - 1
	local result = player:getPathTo(target, minDist, maxDist, true, true, maxSearchDist)
	if type(result) == "table" and #result > 0 then
		return result
	end
	return false
end

-- Finds the next stretch of path toward `target`. The server's A* is bounded,
-- so a long route that cannot be solved in one search is walked in segments
-- toward intermediate goals along the line to the target. Other players block
-- tiles, so in a crowd the search routes around them where the map allows.
local function findPath(player, target)
	local position = player:getPosition()
	local span = distance(position, target)

	local path = search(player, target, 0, 1, span + 8)
	if path ~= false then
		return path
	end

	for _, segment in ipairs({ 12, 6 }) do
		if segment < span then
			local goal = stepToward(position, target, segment)
			for _, offset in ipairs(CANDIDATE_OFFSETS) do
				local candidate = Position(goal.x + offset[1], goal.y + offset[2], goal.z)
				if isStandable(candidate) then
					path = search(player, candidate, 0, 0, segment + 4)
					if path ~= false then
						return path
					end
				end
			end
		end
	end
	return false
end

local function walk(player, path)
	if #path > MAX_AUTOWALK_STEPS then
		local trimmed = {}
		for i = 1, MAX_AUTOWALK_STEPS do
			trimmed[i] = path[i]
		end
		path = trimmed
	end
	return player:autoWalk(path)
end

-- Lifecycle ------------------------------------------------------------------

local function resetPatrol(state, position)
	local route = PlayerBots.route
	-- Head for the farther end, so bots spread out in both directions.
	state.target = distance(position, route.from) > distance(position, route.to) and route.from or route.to
	state.lastPosition = nil
	state.idleTicks = 0
	state.pauseTicks = 0
end

local function spawn(bot, state)
	local player = Game.createPlayerBot(bot.name, bot.group and bot.group.position or randomRoutePosition())
	if not player then
		return false
	end

	-- Deaths cost experience; a bot always comes back at its configured level.
	local targetExperience = experienceForLevel(math.max(8, PlayerBots.level))
	if player:getExperience() < targetExperience then
		player:addExperience(targetExperience - player:getExperience(), false)
	end
	player:addHealth(player:getMaxHealth())
	player:addMana(player:getMaxMana())

	if not bot.group then
		resetPatrol(state, player:getPosition())
	end
	return true
end

-- Keeps a caster on its group's tile in red fist mode. Returns whether it can join the volley.
local function holdPosition(bot, state, player)
	local position = bot.group.position
	-- Logging in puts stacked characters on neighbouring tiles; teleporting ignores the tile limit.
	if player:getPosition() ~= position and not player:teleportTo(position) then
		return false
	end

	-- Bots log in with yellow hand and secure mode on, so this is needed after every respawn.
	local redFist = player:getPvpMode() == PVP_MODE_RED_FIST or player:setPvpMode(PVP_MODE_RED_FIST)
	if not redFist and not state.warnedPvpMode then
		state.warnedPvpMode = true
		logger.warn("[PlayerBots] Caster '{}' cannot use red fist mode (black skull?)", bot.name)
	end
	return redFist
end

-- Casts with every caster of the group in this same tick, once the whole group is in place.
local function castVolley(group, ready)
	local casters = PlayerBots.casters
	local now = os.time()
	if #ready == 0 or #ready < group.size then
		group.readySince = nil
		return
	end

	group.readySince = group.readySince or now
	-- The moment comes from the clock, not from the previous volley, so groups never drift together.
	-- The second after it also counts, in case a late tick skipped it.
	local onTime = (now - group.castAt) % casters.volleyInterval <= 1
	if not onTime or now - group.readySince < casters.settleDelay or now - (group.lastCast or 0) <= 1 then
		return
	end

	group.lastCast = now
	local cast = 0
	for _, player in ipairs(ready) do
		if player:castSpell(casters.words) then
			cast = cast + 1
		end
	end
	if cast < #ready then
		logger.warn("[PlayerBots] Only {} of {} casters could cast '{}'", cast, #ready, casters.words)
	end
end

local function patrol(state, player)
	local route = PlayerBots.route
	local position = player:getPosition()

	if distance(position, state.target) <= 1 then
		state.target = (state.target == route.to) and route.from or route.to
		state.pauseTicks = math.random(PlayerBots.endpointPause[1], PlayerBots.endpointPause[2])
	end

	if state.pauseTicks > 0 then
		state.pauseTicks = state.pauseTicks - 1
		state.lastPosition = position
		return
	end

	-- Still walking the previous path: let it finish.
	if state.lastPosition and state.lastPosition ~= position then
		state.lastPosition = position
		state.idleTicks = 0
		return
	end

	local path = findPath(player, state.target)
	if path == nil then
		-- Out of pathfinding budget this tick; plan next tick without counting as stuck.
		state.lastPosition = nil
		return
	end
	state.lastPosition = position

	if path and walk(player, path) then
		state.idleTicks = state.idleTicks + 1
	else
		state.idleTicks = state.idleTicks + 2
	end

	if state.idleTicks >= PlayerBots.stuckTicks then
		-- Boxed in or pushed off the route: move to a free spot on it.
		local destination = randomRoutePosition()
		if player:teleportTo(destination) then
			destination:sendMagicEffect(CONST_ME_TELEPORT)
		end
		resetPatrol(state, player:getPosition())
	end
end

local function tick()
	pathBudget = PlayerBots.pathSearchesPerTick
	local spawnBudget = PlayerBots.spawnsPerTick
	local readyCasters = {} -- by group

	for _, bot in ipairs(bots) do
		local state = botState[bot.name]
		if state and state.ready then
			local player = Player(bot.name)
			if player and not player:isPlayerBot() then
				-- Only server-driven bots are controlled; leave any other session alone.
				state.offlineTicks = 0
			elseif player then
				state.offlineTicks = 0
				heal(player)
				if bot.group then
					if holdPosition(bot, state, player) then
						local ready = readyCasters[bot.group] or {}
						ready[#ready + 1] = player
						readyCasters[bot.group] = ready
					end
				else
					if not state.target then
						-- Bot was already online (script reload).
						resetPatrol(state, player:getPosition())
					end
					patrol(state, player)
				end
			else
				-- First login happens as soon as the spawn budget allows; after a death the bot waits respawnDelay.
				state.offlineTicks = math.min((state.offlineTicks or RESPAWN_TICKS) + 1, RESPAWN_TICKS)
				if state.offlineTicks >= RESPAWN_TICKS and spawnBudget > 0 then
					spawnBudget = spawnBudget - 1
					-- On failure this also restarts the wait instead of retrying every tick.
					state.offlineTicks = 0
					spawn(bot, state)
				end
			end
		end
	end

	if PlayerBots.casters.enabled then
		for _, group in ipairs(PlayerBots.casters.groups) do
			castVolley(group, readyCasters[group] or {})
		end
	end
end

if not PlayerBots.enabled then
	return
end

-- Casters first, so they are in place before the patrol crowd fills the route.
bots = buildCasters()
for _, bot in ipairs(buildPatrolBots()) do
	bots[#bots + 1] = bot
end

local playerBotsStartup = GlobalEvent("PlayerBotsStartup")

function playerBotsStartup.onStartup()
	provision()
	return true
end

playerBotsStartup:register()

local playerBotsThink = GlobalEvent("PlayerBotsThink")

function playerBotsThink.onThink(interval)
	-- After a script reload the startup event does not run again; provision lazily.
	if next(botState) == nil then
		provision()
	end
	tick()
	return true
end

playerBotsThink:interval(PlayerBots.tickInterval)
playerBotsThink:register()
