local internalNpcName = "Kurwa nie plyne nigdzie z Toba"
local npcType = Game.createNpcType(internalNpcName)
local npcConfig = {}

npcConfig.name = internalNpcName
npcConfig.description = internalNpcName

npcConfig.health = 100
npcConfig.maxHealth = npcConfig.health
-- Stays on the Yalahar harbour tile
npcConfig.walkInterval = 0
npcConfig.walkRadius = 0

npcConfig.outfit = {
	lookType = 129,
	lookHead = 95,
	lookBody = 86,
	lookLegs = 114,
	lookFeet = 76,
	lookAddons = 0,
}

npcConfig.flags = {
	floorchange = false,
	profession = "sailor",
}
npcConfig.speechBubble = SPEECHBUBBLE_SAILOR

npcConfig.voices = {
	interval = 15000,
	chance = 50,
	{ text = "Passages from Yalahar to every harbour of the realm!" },
}

local keywordHandler = KeywordHandler:new()
local npcHandler = NpcHandler:new(keywordHandler)

npcType.onThink = function(npc, interval)
	npcHandler:onThink(npc, interval)
end

npcType.onAppear = function(npc, creature)
	npcHandler:onAppear(npc, creature)
end

npcType.onDisappear = function(npc, creature)
	npcHandler:onDisappear(npc, creature)
end

npcType.onMove = function(npc, creature, fromPosition, toPosition)
	npcHandler:onMove(npc, creature, fromPosition, toPosition)
end

npcType.onSay = function(npc, creature, type, message)
	npcHandler:onSay(npc, creature, type, message)
end

npcType.onCloseChannel = function(npc, creature)
	npcHandler:onCloseChannel(npc, creature)
end

-- Travel: arrival positions are the harbour tiles used by the other captains
local destinations = {
	{ keyword = "thais", cost = 200, position = Position(32310, 32210, 6) },
	{ keyword = "carlin", cost = 185, position = Position(32387, 31820, 6) },
	{ keyword = "ab'dendriel", cost = 160, position = Position(32734, 31668, 6) },
	{ keyword = "venore", cost = 185, position = Position(32954, 32022, 6) },
	{ keyword = "edron", cost = 180, position = Position(33175, 31764, 6) },
	{ keyword = "darashia", cost = 210, position = Position(33289, 32480, 6) },
	{ keyword = "ankrahmun", cost = 230, position = Position(33092, 32883, 6) },
	{ keyword = "port hope", cost = 260, position = Position(32527, 32784, 6) },
	{ keyword = "liberty bay", cost = 275, position = Position(32285, 32892, 6) },
	{ keyword = "svargrond", cost = 180, position = Position(32341, 31108, 6) },
	{ keyword = "issavi", cost = 230, position = Position(33902, 31462, 6) },
	{ keyword = "krailos", cost = 230, position = Position(33492, 31712, 6) },
	{ keyword = "oramond", cost = 200, position = Position(33479, 31985, 7) },
	{ keyword = "roshamuul", cost = 210, position = Position(33494, 32567, 7) },
}

local destinationNames = {}
for _, destination in ipairs(destinations) do
	local name = destination.keyword:titleCase()
	destinationNames[#destinationNames + 1] = "{" .. name .. "}"

	local travelKeyword = keywordHandler:addKeyword({ destination.keyword }, StdModule.say, { npcHandler = npcHandler, text = "Do you seek a passage to " .. name .. " for |TRAVELCOST|?", cost = destination.cost })
	travelKeyword:addChildKeyword({ "yes" }, StdModule.travel, { npcHandler = npcHandler, premium = false, cost = destination.cost, destination = destination.position })
	travelKeyword:addChildKeyword({ "no" }, StdModule.say, { npcHandler = npcHandler, text = "We would like to serve you some time.", reset = true })
end

local routeText = "Where do you want to go? To " .. table.concat(destinationNames, ", ", 1, #destinationNames - 1) .. " or " .. destinationNames[#destinationNames] .. "?"
for _, keyword in ipairs({ "sail", "passage", "trip", "route", "town", "destination", "go" }) do
	keywordHandler:addKeyword({ keyword }, StdModule.say, { npcHandler = npcHandler, text = routeText })
end

-- Basic
keywordHandler:addKeyword({ "name" }, StdModule.say, { npcHandler = npcHandler, text = "I am " .. internalNpcName .. "." })
keywordHandler:addKeyword({ "job" }, StdModule.say, { npcHandler = npcHandler, text = "I am the captain of this ship. I sail from Yalahar to every harbour of the realm." })
keywordHandler:addKeyword({ "captain" }, StdModule.say, { npcHandler = npcHandler, text = "I am the captain of this ship." })
keywordHandler:addKeyword({ "yalahar" }, StdModule.say, { npcHandler = npcHandler, text = "This is Yalahar. Where do you want to go?" })

npcHandler:setMessage(MESSAGE_GREET, "Welcome on board, |PLAYERNAME|. Where can I {sail} you today?")
npcHandler:setMessage(MESSAGE_FAREWELL, "Good bye. Recommend us if you were satisfied with our service.")
npcHandler:setMessage(MESSAGE_WALKAWAY, "Good bye then.")

npcHandler:addModule(FocusModule:new(), npcConfig.name, true, true, true)

-- npcType registering the npcConfig table
npcType:register(npcConfig)
