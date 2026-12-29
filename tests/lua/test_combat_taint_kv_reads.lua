-- Run from the repository root: luajit tests/lua/test_combat_taint_kv_reads.lua
-- The taint callback runs on every hit in the game, so it must not read the KV store for ordinary hits.

local callbacks = {}
local scheduled = 0

function EventCallback(name)
	local callback = { register = function() end }
	callbacks[name] = callback
	return callback
end
function addEvent()
	scheduled = scheduled + 1
end
logger = { debug = function() end }
CONST_ME_TELEPORT = 11

local roll = 1
math.random = function()
	return roll
end

dofile("data-otservbr-global/scripts/quests/soul_war/eventcallback_on_combat_taint.lua")
local onCombat = callbacks.CreatureOnCombatTaint.creatureOnCombat

local function newPlayer(zoneMonster, taints)
	local player = { taintReads = 0 }
	function player:getPlayer()
		return self
	end
	function player:getMonster() end
	function player:isMonster()
		return false
	end
	function player:getId()
		return 1
	end
	function player:getName()
		return "Player"
	end
	function player:getPosition()
		return {}
	end
	function player:getSoulWarZoneMonster()
		return zoneMonster
	end
	function player:getTaintNameByNumber(number)
		self.taintReads = self.taintReads + 1
		return taints[number]
	end
	return player
end

local monster = {}
function monster:getPlayer() end
function monster:getMonster()
	return self
end
function monster:isMonster()
	return true
end
function monster:getId()
	return 2
end

local function hit(caster, target)
	scheduled = 0
	local damage = { primary = { value = -100 }, secondary = { value = -10 } }
	onCombat(caster, target, damage)
	return damage.primary.value, damage.secondary.value, scheduled
end

local TAINTS = { [2] = "taints-spawn", [3] = "taints-damage" }

-- Outside Soul War: no taint read in either direction, even on the winning roll.
local outside = newPlayer(nil, TAINTS)
roll = 1
local primary, secondary, events = hit(outside, monster)
assert(events == 0 and outside.taintReads == 0)
primary, secondary = hit(monster, outside)
assert(primary == -100 and secondary == -10 and outside.taintReads == 0)

-- Second taint: only the winning roll reads the taint and schedules the spawn.
local tainted = newPlayer("Cloak of Terror", TAINTS)
roll = 2
primary, secondary, events = hit(tainted, monster)
assert(events == 0 and tainted.taintReads == 0)
roll = 1
primary, secondary, events = hit(tainted, monster)
assert(events == 4 and tainted.taintReads == 1)

-- Third taint: 15% more damage inside the zone, on both components.
primary, secondary = hit(monster, tainted)
assert(primary == -115 and secondary == -11, primary .. "/" .. secondary)

-- Inside the zone without taints nothing changes.
local clean = newPlayer("Cloak of Terror", {})
primary, secondary, events = hit(clean, monster)
assert(events == 0)
primary, secondary = hit(monster, clean)
assert(primary == -100 and secondary == -10)

-- The zone check is off by default and then looks up no zone; switched on, it finds the zone's monster.
local file = assert(io.open("data-otservbr-global/lib/quests/soul_war.lua", "r"))
local library = file:read("*a"):gsub("\r\n", "\n")
file:close()
assert(library:find("\n\ttaintZoneChecksEnabled = false,\n", 1, true))
local source = assert(library:match("\n(function Player:getSoulWarZoneMonster%(%).-\nend)\n"))

local lookups = 0
Player = {}
SoulWarQuest = { taintZoneChecksEnabled = false, areaZones = { monsters = { ["zone.furious-crater"] = "Cloak of Terror" } } }
Zone = {
	getByName = function()
		lookups = lookups + 1
		return {
			isInZone = function()
				return true
			end,
		}
	end,
}
assert(loadstring(source))()
function Player:getPosition()
	return {}
end
assert(Player:getSoulWarZoneMonster() == nil and lookups == 0)
SoulWarQuest.taintZoneChecksEnabled = true
assert(Player:getSoulWarZoneMonster() == "Cloak of Terror" and lookups == 1)

print("test_combat_taint_kv_reads: OK")
