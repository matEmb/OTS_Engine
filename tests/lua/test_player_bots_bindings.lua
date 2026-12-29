-- Run from the repository root: luajit tests/lua/test_player_bots_bindings.lua
-- Every method the bot script calls on a player must be registered in C++. A binding that is written but not
-- registered still compiles, and only fails on the running server.

local function read(path)
	local file = assert(io.open(path, "rb"))
	local content = file:read("*a")
	file:close()
	return content
end

local script = read("data/scripts/globalevents/player_bots.lua")
local bindings = read("src/lua/functions/creatures/player/player_functions.cpp") .. read("src/lua/functions/creatures/creature_functions.cpp")

local registered = {}
for class, method in bindings:gmatch('\n%s*Lua::registerMethod%(L, "(%w+)", "(%w+)"') do
	if class == "Player" or class == "Creature" then
		registered[method] = true
	end
end

local checked, missing = 0, {}
for method in script:gmatch("player:(%w+)%s*%(") do
	checked = checked + 1
	if not registered[method] then
		missing[#missing + 1] = method
	end
end

assert(checked > 0, "no player method calls found in player_bots.lua")
assert(#missing == 0, "player_bots.lua calls unregistered player methods: " .. table.concat(missing, ", "))
print("player bots bindings: ok (" .. checked .. " calls)")
