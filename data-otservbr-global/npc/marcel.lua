local internalNpcName = "Marcel"
local npcType = Game.createNpcType(internalNpcName)
local npcConfig = {}

npcConfig.name = internalNpcName
npcConfig.description = internalNpcName

npcConfig.health = 100
npcConfig.maxHealth = npcConfig.health
npcConfig.walkInterval = 2000
npcConfig.walkRadius = 1

npcConfig.outfit = {
	lookType = 128,
	lookHead = 78,
	lookBody = 94,
	lookLegs = 114,
	lookFeet = 95,
	lookAddons = 0,
}

npcConfig.flags = {
	floorchange = false,
}

npcConfig.voices = {
	interval = 15000,
	chance = 50,
	{ text = "Equipment, weapons and sweet treats! Come and have a look!", yell = false },
}

-- Every item in this shop costs the same amount of gold. Change it here.
local PRICE = 1000
-- Ammunition is bought per piece, so it has its own (lower) price.
local AMMO_PRICE = 10

-- Shop categories. Say the category name to the NPC to open the matching trade window.
-- Each list is a hand-picked selection; weak, cosmetic and empty items were left out on purpose.
local itemsTable = {
	["ammunition"] = {
		{ itemName = "crystalline arrow", clientId = 15793, buy = AMMO_PRICE },
		{ itemName = "diamond arrow", clientId = 25757, buy = AMMO_PRICE },
		{ itemName = "infernal bolt", clientId = 6528, buy = AMMO_PRICE },
		{ itemName = "spectral bolt", clientId = 25758, buy = AMMO_PRICE },
		{ itemName = "tarsal arrow", clientId = 14251, buy = AMMO_PRICE },
	},
	["armors"] = {
		{ itemName = "arcane dragon robe", clientId = 44623, buy = PRICE },
		{ itemName = "bear skin", clientId = 31578, buy = PRICE },
		{ itemName = "burial shroud", clientId = 32585, buy = PRICE },
		{ itemName = "calopteryx cape", clientId = 14086, buy = PRICE },
		{ itemName = "dauntless dragon scale armor", clientId = 44621, buy = PRICE },
		{ itemName = "dawnfire sherwani", clientId = 39164, buy = PRICE },
		{ itemName = "death oyoroi", clientId = 50260, buy = PRICE },
		{ itemName = "demon armor", clientId = 3388, buy = PRICE },
		{ itemName = "depth lorica", clientId = 13994, buy = PRICE },
		{ itemName = "divine plate", clientId = 8057, buy = PRICE },
		{ itemName = "dream shroud", clientId = 29423, buy = PRICE },
		{ itemName = "dwarven armor", clientId = 3397, buy = PRICE },
		{ itemName = "earthheart cuirass", clientId = 22521, buy = PRICE },
		{ itemName = "earthheart hauberk", clientId = 22522, buy = PRICE },
		{ itemName = "earthheart platemail", clientId = 22523, buy = PRICE },
		{ itemName = "earthmind raiment", clientId = 22535, buy = PRICE },
		{ itemName = "earthsoul tabard", clientId = 22531, buy = PRICE },
		{ itemName = "eldritch cuirass", clientId = 36663, buy = PRICE },
		{ itemName = "elite draken mail", clientId = 11651, buy = PRICE },
		{ itemName = "elven mail", clientId = 3399, buy = PRICE },
		{ itemName = "energy robe", clientId = 50279, buy = PRICE },
		{ itemName = "falcon plate", clientId = 28719, buy = PRICE },
		{ itemName = "fireheart cuirass", clientId = 22518, buy = PRICE },
		{ itemName = "fireheart hauberk", clientId = 22519, buy = PRICE },
		{ itemName = "fireheart platemail", clientId = 22520, buy = PRICE },
		{ itemName = "firemind raiment", clientId = 22534, buy = PRICE },
		{ itemName = "firesoul tabard", clientId = 22530, buy = PRICE },
		{ itemName = "focus cape", clientId = 8043, buy = PRICE },
		{ itemName = "frostheart cuirass", clientId = 22527, buy = PRICE },
		{ itemName = "frostheart hauberk", clientId = 22528, buy = PRICE },
		{ itemName = "frostheart platemail", clientId = 22529, buy = PRICE },
		{ itemName = "frostmind raiment", clientId = 22537, buy = PRICE },
		{ itemName = "frostsoul tabard", clientId = 22533, buy = PRICE },
		{ itemName = "genesis serenity armor", clientId = 51295, buy = PRICE },
		{ itemName = "ghost chestplate", clientId = 32628, buy = PRICE },
		{ itemName = "gill coat", clientId = 16105, buy = PRICE },
		{ itemName = "gnome armor", clientId = 27648, buy = PRICE },
		{ itemName = "gnomish cuirass", clientId = 50276, buy = PRICE },
		{ itemName = "ice robe", clientId = 50280, buy = PRICE },
		{ itemName = "lion plate", clientId = 34157, buy = PRICE },
		{ itemName = "magic plate armor", clientId = 3366, buy = PRICE },
		{ itemName = "merudri battle mail", clientId = 50264, buy = PRICE },
		{ itemName = "midnight tunic", clientId = 39165, buy = PRICE },
		{ itemName = "mutated skin armor", clientId = 40591, buy = PRICE },
		{ itemName = "mystical dragon robe", clientId = 44624, buy = PRICE },
		{ itemName = "naga tanko", clientId = 50262, buy = PRICE },
		{ itemName = "norcferatu bloodhide", clientId = 51263, buy = PRICE },
		{ itemName = "norcferatu bonecloak", clientId = 51264, buy = PRICE },
		{ itemName = "norcferatu tuskplate", clientId = 51262, buy = PRICE },
		{ itemName = "ornate chestplate", clientId = 13993, buy = PRICE },
		{ itemName = "prismatic armor", clientId = 16110, buy = PRICE },
		{ itemName = "soulgarb", clientId = 50254, buy = PRICE },
		{ itemName = "soulmantle", clientId = 34095, buy = PRICE },
		{ itemName = "soulshell", clientId = 34094, buy = PRICE },
		{ itemName = "soulshroud", clientId = 34096, buy = PRICE },
		{ itemName = "spiritthorn armor", clientId = 39147, buy = PRICE },
		{ itemName = "stoic iks chestplate", clientId = 44620, buy = PRICE },
		{ itemName = "stoic iks cuirass", clientId = 44619, buy = PRICE },
		{ itemName = "stoic iks robe", clientId = 50255, buy = PRICE },
		{ itemName = "swan feather cloak", clientId = 25779, buy = PRICE },
		{ itemName = "thunderheart cuirass", clientId = 22524, buy = PRICE },
		{ itemName = "thunderheart hauberk", clientId = 22525, buy = PRICE },
		{ itemName = "thunderheart platemail", clientId = 22526, buy = PRICE },
		{ itemName = "thundermind raiment", clientId = 22536, buy = PRICE },
		{ itemName = "thundersoul tabard", clientId = 22532, buy = PRICE },
		{ itemName = "toga mortis", clientId = 31583, buy = PRICE },
		{ itemName = "unerring dragon scale armor", clientId = 44622, buy = PRICE },
		{ itemName = "zaoan armor", clientId = 10384, buy = PRICE },
	},
	["axes"] = {
		{ itemName = "amber axe", clientId = 47375, buy = PRICE },
		{ itemName = "amber greataxe", clientId = 47369, buy = PRICE },
		{ itemName = "angelic axe", clientId = 7436, buy = PRICE },
		{ itemName = "beastslayer axe", clientId = 3344, buy = PRICE },
		{ itemName = "cobra axe", clientId = 30396, buy = PRICE },
		{ itemName = "crude umbral axe", clientId = 20070, buy = PRICE },
		{ itemName = "crude umbral chopper", clientId = 20073, buy = PRICE },
		{ itemName = "crystalline axe", clientId = 16161, buy = PRICE },
		{ itemName = "daramian waraxe", clientId = 3328, buy = PRICE },
		{ itemName = "deepling axe", clientId = 13991, buy = PRICE },
		{ itemName = "demonwing axe", clientId = 8098, buy = PRICE },
		{ itemName = "double axe", clientId = 3275, buy = PRICE },
		{ itemName = "dragon lance", clientId = 3302, buy = PRICE },
		{ itemName = "draining inferniarch battleaxe", clientId = 49865, buy = PRICE },
		{ itemName = "draining inferniarch greataxe", clientId = 49868, buy = PRICE },
		{ itemName = "drakinata", clientId = 10388, buy = PRICE },
		{ itemName = "dreaded cleaver", clientId = 7419, buy = PRICE },
		{ itemName = "dwarven axe", clientId = 3323, buy = PRICE },
		{ itemName = "earth headchopper", clientId = 787, buy = PRICE },
		{ itemName = "earth heroic axe", clientId = 786, buy = PRICE },
		{ itemName = "earth knight axe", clientId = 785, buy = PRICE },
		{ itemName = "earth war axe", clientId = 788, buy = PRICE },
		{ itemName = "eldritch greataxe", clientId = 36661, buy = PRICE },
		{ itemName = "energy headchopper", clientId = 804, buy = PRICE },
		{ itemName = "energy heroic axe", clientId = 803, buy = PRICE },
		{ itemName = "energy knight axe", clientId = 802, buy = PRICE },
		{ itemName = "energy war axe", clientId = 805, buy = PRICE },
		{ itemName = "execowtioner axe", clientId = 21176, buy = PRICE },
		{ itemName = "executioner", clientId = 7453, buy = PRICE },
		{ itemName = "falcon battleaxe", clientId = 28724, buy = PRICE },
		{ itemName = "fiery headchopper", clientId = 668, buy = PRICE },
		{ itemName = "fiery heroic axe", clientId = 667, buy = PRICE },
		{ itemName = "fiery knight axe", clientId = 666, buy = PRICE },
		{ itemName = "fiery war axe", clientId = 669, buy = PRICE },
		{ itemName = "fire axe", clientId = 3320, buy = PRICE },
		{ itemName = "gilded eldritch greataxe", clientId = 36662, buy = PRICE },
		{ itemName = "glooth axe", clientId = 21180, buy = PRICE },
		{ itemName = "glorious axe", clientId = 7454, buy = PRICE },
		{ itemName = "grand sanguine battleaxe", clientId = 43875, buy = PRICE },
		{ itemName = "grand sanguine hatchet", clientId = 43869, buy = PRICE },
		{ itemName = "great axe", clientId = 3303, buy = PRICE },
		{ itemName = "guardian axe", clientId = 14043, buy = PRICE },
		{ itemName = "guardian halberd", clientId = 3315, buy = PRICE },
		{ itemName = "halberd", clientId = 3269, buy = PRICE },
		{ itemName = "headchopper", clientId = 7380, buy = PRICE },
		{ itemName = "heavy trident", clientId = 12683, buy = PRICE },
		{ itemName = "hellforged axe", clientId = 8096, buy = PRICE },
		{ itemName = "heroic axe", clientId = 7389, buy = PRICE },
		{ itemName = "hive scythe", clientId = 14089, buy = PRICE },
		{ itemName = "icy headchopper", clientId = 687, buy = PRICE },
		{ itemName = "icy heroic axe", clientId = 686, buy = PRICE },
		{ itemName = "icy knight axe", clientId = 685, buy = PRICE },
		{ itemName = "icy war axe", clientId = 688, buy = PRICE },
		{ itemName = "impaler", clientId = 7435, buy = PRICE },
		{ itemName = "inferniarch battleaxe", clientId = 49523, buy = PRICE },
		{ itemName = "inferniarch greataxe", clientId = 49524, buy = PRICE },
		{ itemName = "knight axe", clientId = 3318, buy = PRICE },
		{ itemName = "lion axe", clientId = 34253, buy = PRICE },
		{ itemName = "mino lance", clientId = 21174, buy = PRICE },
		{ itemName = "mythril axe", clientId = 7455, buy = PRICE },
		{ itemName = "naga axe", clientId = 39156, buy = PRICE },
		{ itemName = "naginata", clientId = 3314, buy = PRICE },
		{ itemName = "noble axe", clientId = 7456, buy = PRICE },
		{ itemName = "obsidian lance", clientId = 3313, buy = PRICE },
		{ itemName = "ogre choppa", clientId = 22172, buy = PRICE },
		{ itemName = "ornamented axe", clientId = 7411, buy = PRICE },
		{ itemName = "phantasmal axe", clientId = 32616, buy = PRICE },
		{ itemName = "plague bite", clientId = 22759, buy = PRICE },
		{ itemName = "ravenwing", clientId = 7433, buy = PRICE },
		{ itemName = "rending inferniarch battleaxe", clientId = 49864, buy = PRICE },
		{ itemName = "rending inferniarch greataxe", clientId = 49867, buy = PRICE },
		{ itemName = "rift lance", clientId = 22727, buy = PRICE },
		{ itemName = "royal axe", clientId = 7434, buy = PRICE },
		{ itemName = "ruthless axe", clientId = 6553, buy = PRICE },
		{ itemName = "sanguine battleaxe", clientId = 43874, buy = PRICE },
		{ itemName = "sanguine hatchet", clientId = 43868, buy = PRICE },
		{ itemName = "siphoning inferniarch battleaxe", clientId = 49866, buy = PRICE },
		{ itemName = "siphoning inferniarch greataxe", clientId = 49869, buy = PRICE },
		{ itemName = "solar axe", clientId = 8097, buy = PRICE },
		{ itemName = "soulbiter", clientId = 34084, buy = PRICE },
		{ itemName = "stonecutter axe", clientId = 3319, buy = PRICE },
		{ itemName = "throwing axe", clientId = 35515, buy = PRICE },
		{ itemName = "titan axe", clientId = 7413, buy = PRICE },
		{ itemName = "twin axe", clientId = 3335, buy = PRICE },
		{ itemName = "umbral axe", clientId = 20071, buy = PRICE },
		{ itemName = "umbral chopper", clientId = 20074, buy = PRICE },
		{ itemName = "umbral master axe", clientId = 20072, buy = PRICE },
		{ itemName = "umbral master chopper", clientId = 20075, buy = PRICE },
		{ itemName = "vile axe", clientId = 7388, buy = PRICE },
		{ itemName = "war axe", clientId = 3342, buy = PRICE },
		{ itemName = "zaoan halberd", clientId = 10406, buy = PRICE },
	},
	["boots"] = {
		{ itemName = "cobra boots", clientId = 30394, buy = PRICE },
		{ itemName = "depth calcei", clientId = 13997, buy = PRICE },
		{ itemName = "draken boots", clientId = 4033, buy = PRICE },
		{ itemName = "eldritch monk boots", clientId = 50266, buy = PRICE },
		{ itemName = "feverbloom boots", clientId = 39161, buy = PRICE },
		{ itemName = "firewalker boots", clientId = 9019, buy = PRICE },
		{ itemName = "frostflower boots", clientId = 39158, buy = PRICE },
		{ itemName = "glacier shoes", clientId = 819, buy = PRICE },
		{ itemName = "gnomish footwraps", clientId = 50290, buy = PRICE },
		{ itemName = "guardian boots", clientId = 10323, buy = PRICE },
		{ itemName = "iks footwraps", clientId = 50291, buy = PRICE },
		{ itemName = "lightning boots", clientId = 820, buy = PRICE },
		{ itemName = "magma boots", clientId = 818, buy = PRICE },
		{ itemName = "make-do boots", clientId = 35520, buy = PRICE },
		{ itemName = "makeshift boots", clientId = 35519, buy = PRICE },
		{ itemName = "mutant bone boots", clientId = 40593, buy = PRICE },
		{ itemName = "norcferatu fangstompers", clientId = 51269, buy = PRICE },
		{ itemName = "norcferatu goretrampers", clientId = 51268, buy = PRICE },
		{ itemName = "oriental shoes", clientId = 21981, buy = PRICE },
		{ itemName = "prismatic boots", clientId = 16112, buy = PRICE },
		{ itemName = "sanguine boots", clientId = 43884, buy = PRICE },
		{ itemName = "sanguine galoshes", clientId = 43887, buy = PRICE },
		{ itemName = "soulsoles", clientId = 50240, buy = PRICE },
		{ itemName = "stoic iks boots", clientId = 44648, buy = PRICE },
		{ itemName = "stoic iks sandals", clientId = 44649, buy = PRICE },
		{ itemName = "terra boots", clientId = 813, buy = PRICE },
		{ itemName = "void boots", clientId = 23477, buy = PRICE },
		{ itemName = "winged boots", clientId = 31617, buy = PRICE },
		{ itemName = "yalahari footwraps", clientId = 50289, buy = PRICE },
	},
	["clubs"] = {
		{ itemName = "abyss hammer", clientId = 7414, buy = PRICE },
		{ itemName = "amber bludgeon", clientId = 47370, buy = PRICE },
		{ itemName = "amber cudgel", clientId = 47376, buy = PRICE },
		{ itemName = "amber staff", clientId = 7426, buy = PRICE },
		{ itemName = "arcane staff", clientId = 3341, buy = PRICE },
		{ itemName = "blessed sceptre", clientId = 7429, buy = PRICE },
		{ itemName = "bonebreaker", clientId = 7428, buy = PRICE },
		{ itemName = "chaos mace", clientId = 7427, buy = PRICE },
		{ itemName = "cobra club", clientId = 30395, buy = PRICE },
		{ itemName = "cranial basher", clientId = 7415, buy = PRICE },
		{ itemName = "crude umbral hammer", clientId = 20079, buy = PRICE },
		{ itemName = "crude umbral mace", clientId = 20076, buy = PRICE },
		{ itemName = "crystal mace", clientId = 3333, buy = PRICE },
		{ itemName = "dark trinity mace", clientId = 8099, buy = PRICE },
		{ itemName = "deepling squelcher", clientId = 14250, buy = PRICE },
		{ itemName = "deepling staff", clientId = 13987, buy = PRICE },
		{ itemName = "demonbone", clientId = 7431, buy = PRICE },
		{ itemName = "diamond sceptre", clientId = 7387, buy = PRICE },
		{ itemName = "dragon hammer", clientId = 3322, buy = PRICE },
		{ itemName = "dragonbone staff", clientId = 7430, buy = PRICE },
		{ itemName = "draining inferniarch flail", clientId = 49871, buy = PRICE },
		{ itemName = "draining inferniarch warhammer", clientId = 49874, buy = PRICE },
		{ itemName = "earth cranial basher", clientId = 791, buy = PRICE },
		{ itemName = "earth crystal mace", clientId = 790, buy = PRICE },
		{ itemName = "earth orcish maul", clientId = 792, buy = PRICE },
		{ itemName = "earth war hammer", clientId = 793, buy = PRICE },
		{ itemName = "eldritch warmace", clientId = 36659, buy = PRICE },
		{ itemName = "enchanted staff", clientId = 3321, buy = PRICE },
		{ itemName = "energized demonbone", clientId = 28830, buy = PRICE },
		{ itemName = "energy cranial basher", clientId = 808, buy = PRICE },
		{ itemName = "energy crystal mace", clientId = 807, buy = PRICE },
		{ itemName = "energy orcish maul", clientId = 809, buy = PRICE },
		{ itemName = "energy war hammer", clientId = 810, buy = PRICE },
		{ itemName = "falcon mace", clientId = 28725, buy = PRICE },
		{ itemName = "fiery cranial basher", clientId = 672, buy = PRICE },
		{ itemName = "fiery crystal mace", clientId = 671, buy = PRICE },
		{ itemName = "fiery orcish maul", clientId = 673, buy = PRICE },
		{ itemName = "fiery war hammer", clientId = 674, buy = PRICE },
		{ itemName = "furry club", clientId = 7432, buy = PRICE },
		{ itemName = "gilded eldritch warmace", clientId = 36660, buy = PRICE },
		{ itemName = "glooth club", clientId = 21178, buy = PRICE },
		{ itemName = "glooth whip", clientId = 21172, buy = PRICE },
		{ itemName = "grand sanguine bludgeon", clientId = 43873, buy = PRICE },
		{ itemName = "grand sanguine cudgel", clientId = 43867, buy = PRICE },
		{ itemName = "heavy mace", clientId = 3340, buy = PRICE },
		{ itemName = "icy cranial basher", clientId = 691, buy = PRICE },
		{ itemName = "icy crystal mace", clientId = 690, buy = PRICE },
		{ itemName = "icy orcish maul", clientId = 692, buy = PRICE },
		{ itemName = "icy war hammer", clientId = 693, buy = PRICE },
		{ itemName = "inferniarch flail", clientId = 49525, buy = PRICE },
		{ itemName = "inferniarch warhammer", clientId = 49526, buy = PRICE },
		{ itemName = "jade hammer", clientId = 7422, buy = PRICE },
		{ itemName = "jungle flail", clientId = 35514, buy = PRICE },
		{ itemName = "lich staff", clientId = 3343, buy = PRICE },
		{ itemName = "lion hammer", clientId = 34254, buy = PRICE },
		{ itemName = "lunar staff", clientId = 7424, buy = PRICE },
		{ itemName = "maimer", clientId = 22762, buy = PRICE },
		{ itemName = "mammoth whopper", clientId = 7381, buy = PRICE },
		{ itemName = "metal bat", clientId = 21171, buy = PRICE },
		{ itemName = "moohtant cudgel", clientId = 21173, buy = PRICE },
		{ itemName = "mortal mace", clientId = 31580, buy = PRICE },
		{ itemName = "mycological mace", clientId = 16162, buy = PRICE },
		{ itemName = "naga club", clientId = 39157, buy = PRICE },
		{ itemName = "northern star", clientId = 7409, buy = PRICE },
		{ itemName = "obsidian truncheon", clientId = 8100, buy = PRICE },
		{ itemName = "ogre klubba", clientId = 22171, buy = PRICE },
		{ itemName = "one hit wonder", clientId = 21219, buy = PRICE },
		{ itemName = "onyx flail", clientId = 7421, buy = PRICE },
		{ itemName = "orcish maul", clientId = 7392, buy = PRICE },
		{ itemName = "ornate mace", clientId = 14001, buy = PRICE },
		{ itemName = "rending inferniarch flail", clientId = 49870, buy = PRICE },
		{ itemName = "rending inferniarch warhammer", clientId = 49873, buy = PRICE },
		{ itemName = "resizer", clientId = 29419, buy = PRICE },
		{ itemName = "rotten demonbone", clientId = 28829, buy = PRICE },
		{ itemName = "sanguine bludgeon", clientId = 43872, buy = PRICE },
		{ itemName = "sanguine cudgel", clientId = 43866, buy = PRICE },
		{ itemName = "sapphire hammer", clientId = 7437, buy = PRICE },
		{ itemName = "shadow sceptre", clientId = 7451, buy = PRICE },
		{ itemName = "silver mace", clientId = 3312, buy = PRICE },
		{ itemName = "siphoning inferniarch flail", clientId = 49872, buy = PRICE },
		{ itemName = "siphoning inferniarch warhammer", clientId = 49875, buy = PRICE },
		{ itemName = "skull staff", clientId = 3324, buy = PRICE },
		{ itemName = "skullcrusher", clientId = 7423, buy = PRICE },
		{ itemName = "soulcrusher", clientId = 34086, buy = PRICE },
		{ itemName = "soulmaimer", clientId = 34087, buy = PRICE },
		{ itemName = "spiked squelcher", clientId = 7452, buy = PRICE },
		{ itemName = "spiky club", clientId = 17859, buy = PRICE },
		{ itemName = "sulphurous demonbone", clientId = 28832, buy = PRICE },
		{ itemName = "taurus mace", clientId = 7425, buy = PRICE },
		{ itemName = "thunder hammer", clientId = 3309, buy = PRICE },
		{ itemName = "umbral hammer", clientId = 20080, buy = PRICE },
		{ itemName = "umbral mace", clientId = 20077, buy = PRICE },
		{ itemName = "umbral master hammer", clientId = 20081, buy = PRICE },
		{ itemName = "umbral master mace", clientId = 20078, buy = PRICE },
		{ itemName = "unliving demonbone", clientId = 28831, buy = PRICE },
		{ itemName = "war hammer", clientId = 3279, buy = PRICE },
	},
	["distance weapons"] = {
		{ itemName = "amber bow", clientId = 47371, buy = PRICE },
		{ itemName = "amber crossbow", clientId = 47377, buy = PRICE },
		{ itemName = "arbalest", clientId = 5803, buy = PRICE },
		{ itemName = "assassin star", clientId = 7368, buy = PRICE },
		{ itemName = "chain bolter", clientId = 8022, buy = PRICE },
		{ itemName = "cobra crossbow", clientId = 30393, buy = PRICE },
		{ itemName = "composite hornbow", clientId = 8027, buy = PRICE },
		{ itemName = "crude umbral bow", clientId = 20082, buy = PRICE },
		{ itemName = "crude umbral crossbow", clientId = 20085, buy = PRICE },
		{ itemName = "crystal crossbow", clientId = 16163, buy = PRICE },
		{ itemName = "draining inferniarch arbalest", clientId = 49862, buy = PRICE },
		{ itemName = "draining inferniarch bow", clientId = 49859, buy = PRICE },
		{ itemName = "eldritch bow", clientId = 36664, buy = PRICE },
		{ itemName = "enchanted spear", clientId = 7367, buy = PRICE },
		{ itemName = "falcon bow", clientId = 28718, buy = PRICE },
		{ itemName = "gilded eldritch bow", clientId = 36665, buy = PRICE },
		{ itemName = "glooth spear", clientId = 21158, buy = PRICE },
		{ itemName = "grand sanguine bow", clientId = 43878, buy = PRICE },
		{ itemName = "grand sanguine crossbow", clientId = 43880, buy = PRICE },
		{ itemName = "hive bow", clientId = 14246, buy = PRICE },
		{ itemName = "hunting spear", clientId = 3347, buy = PRICE },
		{ itemName = "inferniarch arbalest", clientId = 49522, buy = PRICE },
		{ itemName = "inferniarch bow", clientId = 49520, buy = PRICE },
		{ itemName = "jungle bow", clientId = 35518, buy = PRICE },
		{ itemName = "leaf star", clientId = 25735, buy = PRICE },
		{ itemName = "lion longbow", clientId = 34150, buy = PRICE },
		{ itemName = "living vine bow", clientId = 29417, buy = PRICE },
		{ itemName = "modified crossbow", clientId = 8021, buy = PRICE },
		{ itemName = "mycological bow", clientId = 16164, buy = PRICE },
		{ itemName = "naga crossbow", clientId = 39159, buy = PRICE },
		{ itemName = "ornate crossbow", clientId = 14247, buy = PRICE },
		{ itemName = "rending inferniarch arbalest", clientId = 49861, buy = PRICE },
		{ itemName = "rending inferniarch bow", clientId = 49858, buy = PRICE },
		{ itemName = "rift bow", clientId = 22866, buy = PRICE },
		{ itemName = "rift crossbow", clientId = 22867, buy = PRICE },
		{ itemName = "royal crossbow", clientId = 8023, buy = PRICE },
		{ itemName = "royal spear", clientId = 7378, buy = PRICE },
		{ itemName = "royal star", clientId = 25759, buy = PRICE },
		{ itemName = "sanguine bow", clientId = 43877, buy = PRICE },
		{ itemName = "sanguine crossbow", clientId = 43879, buy = PRICE },
		{ itemName = "shimmer bow", clientId = 12733, buy = PRICE },
		{ itemName = "silkweaver bow", clientId = 8029, buy = PRICE },
		{ itemName = "siphoning inferniarch arbalest", clientId = 49863, buy = PRICE },
		{ itemName = "siphoning inferniarch bow", clientId = 49860, buy = PRICE },
		{ itemName = "soulbleeder", clientId = 34088, buy = PRICE },
		{ itemName = "soulpiercer", clientId = 34089, buy = PRICE },
		{ itemName = "thorn spitter", clientId = 14768, buy = PRICE },
		{ itemName = "triple bolt crossbow", clientId = 19356, buy = PRICE },
		{ itemName = "umbral bow", clientId = 20083, buy = PRICE },
		{ itemName = "umbral crossbow", clientId = 20086, buy = PRICE },
		{ itemName = "umbral master bow", clientId = 20084, buy = PRICE },
		{ itemName = "umbral master crossbow", clientId = 20087, buy = PRICE },
		{ itemName = "warsinger bow", clientId = 8026, buy = PRICE },
	},
	["fist weapons"] = {
		{ itemName = "amber kusarigama", clientId = 50239, buy = PRICE },
		{ itemName = "bambus jo", clientId = 50270, buy = PRICE },
		{ itemName = "cobra bo", clientId = 50167, buy = PRICE },
		{ itemName = "draining inferniarch claws", clientId = 50252, buy = PRICE },
		{ itemName = "eldritch crescent moon spade", clientId = 50169, buy = PRICE },
		{ itemName = "falcon sai", clientId = 50161, buy = PRICE },
		{ itemName = "gilded eldritch crescent moon spade", clientId = 50170, buy = PRICE },
		{ itemName = "grand sanguine claws", clientId = 50158, buy = PRICE },
		{ itemName = "inferniarch claws", clientId = 50250, buy = PRICE },
		{ itemName = "lion claws", clientId = 50162, buy = PRICE },
		{ itemName = "naga katar", clientId = 50160, buy = PRICE },
		{ itemName = "nunchaku of destruction", clientId = 50168, buy = PRICE },
		{ itemName = "rending inferniarch claws", clientId = 50251, buy = PRICE },
		{ itemName = "sanguine claws", clientId = 50157, buy = PRICE },
		{ itemName = "siphoning inferniarch claws", clientId = 50253, buy = PRICE },
		{ itemName = "soulkamas", clientId = 50159, buy = PRICE },
		{ itemName = "umbral master katar", clientId = 50165, buy = PRICE },
	},
	["helmets"] = {
		{ itemName = "alicorn headguard", clientId = 39149, buy = PRICE },
		{ itemName = "amazon helmet", clientId = 3393, buy = PRICE },
		{ itemName = "antler-horn helmet", clientId = 40588, buy = PRICE },
		{ itemName = "arboreal crown", clientId = 39153, buy = PRICE },
		{ itemName = "arcanomancer regalia", clientId = 39151, buy = PRICE },
		{ itemName = "batwing hat", clientId = 9103, buy = PRICE },
		{ itemName = "bonelord helmet", clientId = 3408, buy = PRICE },
		{ itemName = "ceremonial mask", clientId = 3395, buy = PRICE },
		{ itemName = "cobra crown", clientId = 11674, buy = PRICE },
		{ itemName = "cobra hood", clientId = 30397, buy = PRICE },
		{ itemName = "coned hat of enlightenment", clientId = 50274, buy = PRICE },
		{ itemName = "crown helmet", clientId = 3385, buy = PRICE },
		{ itemName = "crusader helmet", clientId = 3391, buy = PRICE },
		{ itemName = "dark vision bandana", clientId = 50190, buy = PRICE },
		{ itemName = "dark whispers", clientId = 29427, buy = PRICE },
		{ itemName = "demon helmet", clientId = 3387, buy = PRICE },
		{ itemName = "demon mengu", clientId = 50189, buy = PRICE },
		{ itemName = "demonfang mask", clientId = 49534, buy = PRICE },
		{ itemName = "depth galea", clientId = 13995, buy = PRICE },
		{ itemName = "devil helmet", clientId = 3356, buy = PRICE },
		{ itemName = "dragon scale helmet", clientId = 3400, buy = PRICE },
		{ itemName = "dreadfire headpiece", clientId = 49533, buy = PRICE },
		{ itemName = "dwarven helmet", clientId = 3396, buy = PRICE },
		{ itemName = "eldritch cowl", clientId = 36670, buy = PRICE },
		{ itemName = "eldritch hood", clientId = 36671, buy = PRICE },
		{ itemName = "elite draken helmet", clientId = 11689, buy = PRICE },
		{ itemName = "ethereal coned hat", clientId = 50188, buy = PRICE },
		{ itemName = "falcon circlet", clientId = 28714, buy = PRICE },
		{ itemName = "falcon coif", clientId = 28715, buy = PRICE },
		{ itemName = "galea mortis", clientId = 31582, buy = PRICE },
		{ itemName = "gill gugel", clientId = 16104, buy = PRICE },
		{ itemName = "glacier mask", clientId = 829, buy = PRICE },
		{ itemName = "gnome helmet", clientId = 27647, buy = PRICE },
		{ itemName = "golden helmet", clientId = 3365, buy = PRICE },
		{ itemName = "green demon helmet", clientId = 37609, buy = PRICE },
		{ itemName = "hellstalker visor", clientId = 49532, buy = PRICE },
		{ itemName = "horned helmet", clientId = 3390, buy = PRICE },
		{ itemName = "jade conical hat", clientId = 50193, buy = PRICE },
		{ itemName = "jade hat", clientId = 10451, buy = PRICE },
		{ itemName = "light bandana", clientId = 50194, buy = PRICE },
		{ itemName = "lightning headband", clientId = 828, buy = PRICE },
		{ itemName = "lion spangenhelm", clientId = 34156, buy = PRICE },
		{ itemName = "mage hat", clientId = 7992, buy = PRICE },
		{ itemName = "magma monocle", clientId = 827, buy = PRICE },
		{ itemName = "maliceforged helmet", clientId = 49531, buy = PRICE },
		{ itemName = "norcferatu bonehood", clientId = 51261, buy = PRICE },
		{ itemName = "norcferatu skullguard", clientId = 51260, buy = PRICE },
		{ itemName = "porcelain mask", clientId = 25088, buy = PRICE },
		{ itemName = "prismatic helmet", clientId = 16109, buy = PRICE },
		{ itemName = "royal helmet", clientId = 3392, buy = PRICE },
		{ itemName = "rubber cap", clientId = 21165, buy = PRICE },
		{ itemName = "skull helmet", clientId = 5741, buy = PRICE },
		{ itemName = "spiritthorn helmet", clientId = 39148, buy = PRICE },
		{ itemName = "stoic iks casque", clientId = 44636, buy = PRICE },
		{ itemName = "stoic iks headpiece", clientId = 44637, buy = PRICE },
		{ itemName = "terra helmet", clientId = 31577, buy = PRICE },
		{ itemName = "terra hood", clientId = 830, buy = PRICE },
		{ itemName = "warrior helmet", clientId = 3369, buy = PRICE },
		{ itemName = "werewolf helmet", clientId = 22062, buy = PRICE },
		{ itemName = "winged helmet", clientId = 3368, buy = PRICE },
		{ itemName = "witch hat", clientId = 9653, buy = PRICE },
		{ itemName = "wood cape", clientId = 3575, buy = PRICE },
		{ itemName = "yalahari mask", clientId = 8864, buy = PRICE },
		{ itemName = "zaoan helmet", clientId = 10385, buy = PRICE },
	},
	["legs"] = {
		{ itemName = "alloy legs", clientId = 21168, buy = PRICE },
		{ itemName = "bast legs", clientId = 35517, buy = PRICE },
		{ itemName = "blue legs", clientId = 645, buy = PRICE },
		{ itemName = "crown legs", clientId = 3382, buy = PRICE },
		{ itemName = "dawnfire pantaloons", clientId = 39166, buy = PRICE },
		{ itemName = "demon legs", clientId = 3389, buy = PRICE },
		{ itemName = "depth ocrea", clientId = 13996, buy = PRICE },
		{ itemName = "dragon scale legs", clientId = 3363, buy = PRICE },
		{ itemName = "dwarven legs", clientId = 3398, buy = PRICE },
		{ itemName = "eldritch breeches", clientId = 36667, buy = PRICE },
		{ itemName = "exotic legs", clientId = 35516, buy = PRICE },
		{ itemName = "fabulous legs", clientId = 32617, buy = PRICE },
		{ itemName = "falcon greaves", clientId = 28720, buy = PRICE },
		{ itemName = "genesis serenity legs", clientId = 51299, buy = PRICE },
		{ itemName = "gill legs", clientId = 16106, buy = PRICE },
		{ itemName = "glacier kilt", clientId = 823, buy = PRICE },
		{ itemName = "gnome legs", clientId = 27649, buy = PRICE },
		{ itemName = "golden legs", clientId = 3364, buy = PRICE },
		{ itemName = "grasshopper legs", clientId = 14087, buy = PRICE },
		{ itemName = "green demon legs", clientId = 37607, buy = PRICE },
		{ itemName = "icy culottes", clientId = 19366, buy = PRICE },
		{ itemName = "jade legs", clientId = 50185, buy = PRICE },
		{ itemName = "jungle survivor legs", clientId = 50186, buy = PRICE },
		{ itemName = "knight legs", clientId = 3371, buy = PRICE },
		{ itemName = "legs of enlightenment", clientId = 50269, buy = PRICE },
		{ itemName = "legs of wisdom", clientId = 50187, buy = PRICE },
		{ itemName = "lightning legs", clientId = 822, buy = PRICE },
		{ itemName = "magma legs", clientId = 821, buy = PRICE },
		{ itemName = "midnight sarong", clientId = 39167, buy = PRICE },
		{ itemName = "mutant bone kilt", clientId = 40595, buy = PRICE },
		{ itemName = "mutant hide trousers", clientId = 50184, buy = PRICE },
		{ itemName = "mutated skin legs", clientId = 40590, buy = PRICE },
		{ itemName = "norcferatu bloodstrider", clientId = 51266, buy = PRICE },
		{ itemName = "norcferatu fleshguards", clientId = 51267, buy = PRICE },
		{ itemName = "norcferatu thornwraps", clientId = 51265, buy = PRICE },
		{ itemName = "ornate legs", clientId = 13999, buy = PRICE },
		{ itemName = "prismatic legs", clientId = 16111, buy = PRICE },
		{ itemName = "ranger legs", clientId = 8095, buy = PRICE },
		{ itemName = "sanguine greaves", clientId = 43881, buy = PRICE },
		{ itemName = "sanguine legs", clientId = 43876, buy = PRICE },
		{ itemName = "sanguine trousers", clientId = 50146, buy = PRICE },
		{ itemName = "soulful legs", clientId = 32618, buy = PRICE },
		{ itemName = "soulshanks", clientId = 34092, buy = PRICE },
		{ itemName = "soulstrider", clientId = 34093, buy = PRICE },
		{ itemName = "stitched mutant hide legs", clientId = 40589, buy = PRICE },
		{ itemName = "stoic iks culet", clientId = 44642, buy = PRICE },
		{ itemName = "stoic iks faulds", clientId = 44643, buy = PRICE },
		{ itemName = "terra legs", clientId = 812, buy = PRICE },
		{ itemName = "yalahari leg piece", clientId = 8863, buy = PRICE },
		{ itemName = "zaoan legs", clientId = 10387, buy = PRICE },
	},
	["necklaces"] = {
		{ itemName = "beetle necklace", clientId = 10457, buy = PRICE },
		{ itemName = "bonfire amulet", clientId = 9301, buy = PRICE },
		{ itemName = "bronze amulet", clientId = 3056, buy = PRICE },
		{ itemName = "candy necklace", clientId = 45641, buy = PRICE },
		{ itemName = "dragon necklace", clientId = 3085, buy = PRICE },
		{ itemName = "elven amulet", clientId = 3082, buy = PRICE },
		{ itemName = "enchanted merudri brooch", clientId = 50154, buy = PRICE },
		{ itemName = "enchanted pendulet", clientId = 30344, buy = PRICE },
		{ itemName = "enchanted sleep shawl", clientId = 30342, buy = PRICE },
		{ itemName = "enchanted theurgic amulet", clientId = 30403, buy = PRICE },
		{ itemName = "enchanted turtle amulet", clientId = 39233, buy = PRICE },
		{ itemName = "enchanted werewolf amulet", clientId = 22061, buy = PRICE },
		{ itemName = "exotic amulet", clientId = 35523, buy = PRICE },
		{ itemName = "ferumbras' amulet", clientId = 22767, buy = PRICE },
		{ itemName = "foxtail amulet", clientId = 27565, buy = PRICE },
		{ itemName = "garlic necklace", clientId = 3083, buy = PRICE },
		{ itemName = "gearwheel chain", clientId = 21170, buy = PRICE },
		{ itemName = "gill necklace", clientId = 16108, buy = PRICE },
		{ itemName = "glacier amulet", clientId = 815, buy = PRICE },
		{ itemName = "glooth amulet", clientId = 21183, buy = PRICE },
		{ itemName = "harmony amulet", clientId = 50195, buy = PRICE },
		{ itemName = "lightning pendant", clientId = 816, buy = PRICE },
		{ itemName = "lion amulet", clientId = 34158, buy = PRICE },
		{ itemName = "magma amulet", clientId = 817, buy = PRICE },
		{ itemName = "onyx pendant", clientId = 22195, buy = PRICE },
		{ itemName = "ornamented brooch", clientId = 11468, buy = PRICE },
		{ itemName = "platinum amulet", clientId = 3055, buy = PRICE },
		{ itemName = "prismatic necklace", clientId = 16113, buy = PRICE },
		{ itemName = "protection amulet", clientId = 3084, buy = PRICE },
		{ itemName = "rainbow amulet", clientId = 31556, buy = PRICE },
		{ itemName = "rainbow necklace", clientId = 30323, buy = PRICE },
		{ itemName = "sacred tree amulet", clientId = 9302, buy = PRICE },
		{ itemName = "scarf", clientId = 3572, buy = PRICE },
		{ itemName = "shockwave amulet", clientId = 9304, buy = PRICE },
		{ itemName = "shrunken head necklace", clientId = 19357, buy = PRICE },
		{ itemName = "silver amulet", clientId = 3054, buy = PRICE },
		{ itemName = "stone skin amulet", clientId = 3081, buy = PRICE },
		{ itemName = "strange talisman", clientId = 3045, buy = PRICE },
		{ itemName = "terra amulet", clientId = 814, buy = PRICE },
	},
	["quivers"] = {
		{ itemName = "alicorn quiver", clientId = 39150, buy = PRICE },
		{ itemName = "candy-coated quiver", clientId = 45644, buy = PRICE },
		{ itemName = "eldritch quiver", clientId = 36666, buy = PRICE },
		{ itemName = "naga quiver", clientId = 39160, buy = PRICE },
	},
	["rings"] = {
		{ itemName = "axe ring", clientId = 3092, buy = PRICE },
		{ itemName = "butterfly ring", clientId = 25698, buy = PRICE },
		{ itemName = "charged alicorn ring", clientId = 39180, buy = PRICE },
		{ itemName = "charged arboreal ring", clientId = 39186, buy = PRICE },
		{ itemName = "charged arcanomancer sigil", clientId = 39183, buy = PRICE },
		{ itemName = "charged ethereal ring", clientId = 50147, buy = PRICE },
		{ itemName = "charged spiritthorn ring", clientId = 39177, buy = PRICE },
		{ itemName = "club ring", clientId = 3093, buy = PRICE },
		{ itemName = "death ring", clientId = 6299, buy = PRICE },
		{ itemName = "dwarven ring", clientId = 3097, buy = PRICE },
		{ itemName = "enchanted blister ring", clientId = 31557, buy = PRICE },
		{ itemName = "energy ring", clientId = 3051, buy = PRICE },
		{ itemName = "life ring", clientId = 3052, buy = PRICE },
		{ itemName = "might ring", clientId = 3048, buy = PRICE },
		{ itemName = "power ring", clientId = 3050, buy = PRICE },
		{ itemName = "prismatic ring", clientId = 16114, buy = PRICE },
		{ itemName = "ring of temptation", clientId = 45642, buy = PRICE },
		{ itemName = "stealth ring", clientId = 3049, buy = PRICE },
		{ itemName = "sword ring", clientId = 3091, buy = PRICE },
		{ itemName = "time ring", clientId = 3053, buy = PRICE },
	},
	["rods"] = {
		{ itemName = "amber rod", clientId = 47373, buy = PRICE },
		{ itemName = "draining inferniarch rod", clientId = 49886, buy = PRICE },
		{ itemName = "falcon rod", clientId = 28716, buy = PRICE },
		{ itemName = "grand sanguine rod", clientId = 43886, buy = PRICE },
		{ itemName = "inferniarch rod", clientId = 49529, buy = PRICE },
		{ itemName = "rending inferniarch rod", clientId = 49885, buy = PRICE },
		{ itemName = "sanguine rod", clientId = 43885, buy = PRICE },
		{ itemName = "siphoning inferniarch rod", clientId = 49887, buy = PRICE },
		{ itemName = "soulhexer", clientId = 34091, buy = PRICE },
	},
	["shields"] = {
		{ itemName = "amazon shield", clientId = 3437, buy = PRICE },
		{ itemName = "biscuit barrier", clientId = 45643, buy = PRICE },
		{ itemName = "blessed shield", clientId = 3423, buy = PRICE },
		{ itemName = "carapace shield", clientId = 14088, buy = PRICE },
		{ itemName = "crown shield", clientId = 3419, buy = PRICE },
		{ itemName = "death gaze", clientId = 22758, buy = PRICE },
		{ itemName = "demon shield", clientId = 3420, buy = PRICE },
		{ itemName = "depth scutum", clientId = 13998, buy = PRICE },
		{ itemName = "dragon shield", clientId = 3416, buy = PRICE },
		{ itemName = "eagle shield", clientId = 3438, buy = PRICE },
		{ itemName = "ectoplasmic shield", clientId = 29430, buy = PRICE },
		{ itemName = "eldritch shield", clientId = 36656, buy = PRICE },
		{ itemName = "falcon escutcheon", clientId = 28722, buy = PRICE },
		{ itemName = "falcon shield", clientId = 28721, buy = PRICE },
		{ itemName = "fiery rainbow shield", clientId = 8078, buy = PRICE },
		{ itemName = "gnome shield", clientId = 27650, buy = PRICE },
		{ itemName = "great shield", clientId = 3422, buy = PRICE },
		{ itemName = "guardian shield", clientId = 3415, buy = PRICE },
		{ itemName = "haunted mirror piece", clientId = 19373, buy = PRICE },
		{ itemName = "icy rainbow shield", clientId = 8079, buy = PRICE },
		{ itemName = "lion shield", clientId = 34154, buy = PRICE },
		{ itemName = "mastermind shield", clientId = 3414, buy = PRICE },
		{ itemName = "medusa shield", clientId = 3436, buy = PRICE },
		{ itemName = "mino shield", clientId = 21175, buy = PRICE },
		{ itemName = "necromancer shield", clientId = 6432, buy = PRICE },
		{ itemName = "nightmare shield", clientId = 6390, buy = PRICE },
		{ itemName = "ornate shield", clientId = 14000, buy = PRICE },
		{ itemName = "phoenix shield", clientId = 3439, buy = PRICE },
		{ itemName = "prismatic shield", clientId = 16116, buy = PRICE },
		{ itemName = "rainbow shield", clientId = 8077, buy = PRICE },
		{ itemName = "rift shield", clientId = 22726, buy = PRICE },
		{ itemName = "runic ice shield", clientId = 19363, buy = PRICE },
		{ itemName = "soulbastion", clientId = 34099, buy = PRICE },
		{ itemName = "sparking rainbow shield", clientId = 8080, buy = PRICE },
		{ itemName = "tempest shield", clientId = 3442, buy = PRICE },
		{ itemName = "terran rainbow shield", clientId = 8081, buy = PRICE },
		{ itemName = "tower shield", clientId = 3428, buy = PRICE },
		{ itemName = "vampire shield", clientId = 3434, buy = PRICE },
	},
	["spellbooks"] = {
		{ itemName = "arboreal tome", clientId = 39154, buy = PRICE },
		{ itemName = "arcanomancer folio", clientId = 39152, buy = PRICE },
		{ itemName = "creamy grimoire", clientId = 45640, buy = PRICE },
		{ itemName = "eldritch folio", clientId = 36672, buy = PRICE },
		{ itemName = "eldritch tome", clientId = 36673, buy = PRICE },
		{ itemName = "lion spellbook", clientId = 34153, buy = PRICE },
		{ itemName = "shoulder plate", clientId = 29420, buy = PRICE },
		{ itemName = "spirit guide", clientId = 29431, buy = PRICE },
		{ itemName = "umbral master spellbook", clientId = 20090, buy = PRICE },
	},
	["swords"] = {
		{ itemName = "amber sabre", clientId = 47374, buy = PRICE },
		{ itemName = "amber slayer", clientId = 47368, buy = PRICE },
		{ itemName = "assassin dagger", clientId = 7404, buy = PRICE },
		{ itemName = "berserker", clientId = 7403, buy = PRICE },
		{ itemName = "blacksteel sword", clientId = 7406, buy = PRICE },
		{ itemName = "bloody edge", clientId = 7416, buy = PRICE },
		{ itemName = "bright sword", clientId = 3295, buy = PRICE },
		{ itemName = "cobra sword", clientId = 30398, buy = PRICE },
		{ itemName = "cowtana", clientId = 21177, buy = PRICE },
		{ itemName = "crude umbral blade", clientId = 20064, buy = PRICE },
		{ itemName = "crude umbral slayer", clientId = 20067, buy = PRICE },
		{ itemName = "crystal sword", clientId = 7449, buy = PRICE },
		{ itemName = "crystalline sword", clientId = 16160, buy = PRICE },
		{ itemName = "demonrage sword", clientId = 7382, buy = PRICE },
		{ itemName = "djinn blade", clientId = 3339, buy = PRICE },
		{ itemName = "dragon slayer", clientId = 7402, buy = PRICE },
		{ itemName = "draining inferniarch blade", clientId = 49877, buy = PRICE },
		{ itemName = "draining inferniarch slayer", clientId = 49880, buy = PRICE },
		{ itemName = "earth blacksteel sword", clientId = 782, buy = PRICE },
		{ itemName = "earth dragon slayer", clientId = 783, buy = PRICE },
		{ itemName = "earth mystic blade", clientId = 781, buy = PRICE },
		{ itemName = "earth relic sword", clientId = 780, buy = PRICE },
		{ itemName = "eldritch claymore", clientId = 36657, buy = PRICE },
		{ itemName = "emerald sword", clientId = 8102, buy = PRICE },
		{ itemName = "energy blacksteel sword", clientId = 797, buy = PRICE },
		{ itemName = "energy dragon slayer", clientId = 798, buy = PRICE },
		{ itemName = "energy mystic blade", clientId = 796, buy = PRICE },
		{ itemName = "energy relic sword", clientId = 795, buy = PRICE },
		{ itemName = "epee", clientId = 3326, buy = PRICE },
		{ itemName = "falcon longsword", clientId = 28723, buy = PRICE },
		{ itemName = "fiery blacksteel sword", clientId = 663, buy = PRICE },
		{ itemName = "fiery dragon slayer", clientId = 664, buy = PRICE },
		{ itemName = "fiery mystic blade", clientId = 662, buy = PRICE },
		{ itemName = "fiery relic sword", clientId = 661, buy = PRICE },
		{ itemName = "fire sword", clientId = 3280, buy = PRICE },
		{ itemName = "giant sword", clientId = 3281, buy = PRICE },
		{ itemName = "gilded eldritch claymore", clientId = 36658, buy = PRICE },
		{ itemName = "glooth blade", clientId = 21179, buy = PRICE },
		{ itemName = "gnome sword", clientId = 27651, buy = PRICE },
		{ itemName = "grand sanguine blade", clientId = 43865, buy = PRICE },
		{ itemName = "grand sanguine razor", clientId = 43871, buy = PRICE },
		{ itemName = "haunted blade", clientId = 7407, buy = PRICE },
		{ itemName = "havoc blade", clientId = 7405, buy = PRICE },
		{ itemName = "ice rapier", clientId = 3284, buy = PRICE },
		{ itemName = "icy blacksteel sword", clientId = 682, buy = PRICE },
		{ itemName = "icy dragon slayer", clientId = 683, buy = PRICE },
		{ itemName = "icy mystic blade", clientId = 681, buy = PRICE },
		{ itemName = "icy relic sword", clientId = 680, buy = PRICE },
		{ itemName = "inferniarch blade", clientId = 49527, buy = PRICE },
		{ itemName = "inferniarch slayer", clientId = 49530, buy = PRICE },
		{ itemName = "lion longsword", clientId = 34155, buy = PRICE },
		{ itemName = "magic longsword", clientId = 3278, buy = PRICE },
		{ itemName = "magic sword", clientId = 3288, buy = PRICE },
		{ itemName = "mercenary sword", clientId = 7386, buy = PRICE },
		{ itemName = "mystic blade", clientId = 7384, buy = PRICE },
		{ itemName = "naga sword", clientId = 39155, buy = PRICE },
		{ itemName = "nightmare blade", clientId = 7418, buy = PRICE },
		{ itemName = "pharaoh sword", clientId = 3334, buy = PRICE },
		{ itemName = "relic sword", clientId = 7383, buy = PRICE },
		{ itemName = "rending inferniarch blade", clientId = 49876, buy = PRICE },
		{ itemName = "rending inferniarch slayer", clientId = 49879, buy = PRICE },
		{ itemName = "runed sword", clientId = 7417, buy = PRICE },
		{ itemName = "sanguine blade", clientId = 43864, buy = PRICE },
		{ itemName = "sanguine razor", clientId = 43870, buy = PRICE },
		{ itemName = "shimmer sword", clientId = 12731, buy = PRICE },
		{ itemName = "shiny blade", clientId = 16175, buy = PRICE },
		{ itemName = "siphoning inferniarch blade", clientId = 49878, buy = PRICE },
		{ itemName = "siphoning inferniarch slayer", clientId = 49881, buy = PRICE },
		{ itemName = "soulcutter", clientId = 34082, buy = PRICE },
		{ itemName = "soulshredder", clientId = 34083, buy = PRICE },
		{ itemName = "summerblade", clientId = 29421, buy = PRICE },
		{ itemName = "tagralt blade", clientId = 31614, buy = PRICE },
		{ itemName = "thaian sword", clientId = 7391, buy = PRICE },
		{ itemName = "twiceslicer", clientId = 11657, buy = PRICE },
		{ itemName = "twin hooks", clientId = 10392, buy = PRICE },
		{ itemName = "two handed sword", clientId = 3265, buy = PRICE },
		{ itemName = "umbral blade", clientId = 20065, buy = PRICE },
		{ itemName = "umbral master slayer", clientId = 20069, buy = PRICE },
		{ itemName = "umbral masterblade", clientId = 20066, buy = PRICE },
		{ itemName = "umbral slayer", clientId = 20068, buy = PRICE },
		{ itemName = "warlord sword", clientId = 3296, buy = PRICE },
		{ itemName = "winterblade", clientId = 29422, buy = PRICE },
		{ itemName = "wyvern fang", clientId = 7408, buy = PRICE },
		{ itemName = "zaoan sword", clientId = 10390, buy = PRICE },
	},
	["wands"] = {
		{ itemName = "amber wand", clientId = 47372, buy = PRICE },
		{ itemName = "cobra wand", clientId = 30399, buy = PRICE },
		{ itemName = "draining inferniarch wand", clientId = 49883, buy = PRICE },
		{ itemName = "eldritch wand", clientId = 36668, buy = PRICE },
		{ itemName = "falcon wand", clientId = 28717, buy = PRICE },
		{ itemName = "gilded eldritch wand", clientId = 36669, buy = PRICE },
		{ itemName = "grand sanguine coil", clientId = 43883, buy = PRICE },
		{ itemName = "inferniarch wand", clientId = 49528, buy = PRICE },
		{ itemName = "jungle wand", clientId = 35522, buy = PRICE },
		{ itemName = "lion wand", clientId = 34152, buy = PRICE },
		{ itemName = "naga wand", clientId = 39162, buy = PRICE },
		{ itemName = "rending inferniarch wand", clientId = 49882, buy = PRICE },
		{ itemName = "sanguine coil", clientId = 43882, buy = PRICE },
		{ itemName = "siphoning inferniarch wand", clientId = 49884, buy = PRICE },
		{ itemName = "soultainter", clientId = 34090, buy = PRICE },
	},
	-- Using one of these gives the player its blessing (data/scripts/actions/items/blessing_charms.lua)
	["blessings"] = {
		{ itemName = "spiritual charm", clientId = 10343, buy = PRICE }, -- The Spiritual Shielding
		{ itemName = "unity charm", clientId = 10342, buy = PRICE }, -- The Embrace of Tibia
		{ itemName = "twin sun charm", clientId = 10344, buy = PRICE }, -- The Fire of the Suns
		{ itemName = "phoenix charm", clientId = 10341, buy = PRICE }, -- The Spark of the Phoenix
		{ itemName = "solitude charm", clientId = 10345, buy = PRICE }, -- The Wisdom of Solitude
		{ itemName = "blood of the mountain", clientId = 25361, buy = PRICE }, -- Blood of the Mountain
		{ itemName = "heart of the mountain", clientId = 25360, buy = PRICE }, -- Heart of the Mountain
	},
	["containers"] = {
		{ itemName = "25 years backpack", clientId = 39693, buy = PRICE },
		{ itemName = "artefact box", clientId = 36810, buy = PRICE },
		{ itemName = "backpack", clientId = 2854, buy = PRICE },
		{ itemName = "backpack of holding", clientId = 3253, buy = PRICE },
		{ itemName = "beach backpack", clientId = 5949, buy = PRICE },
		{ itemName = "birthday backpack", clientId = 24395, buy = PRICE },
		{ itemName = "blossom bag", clientId = 25780, buy = PRICE },
		{ itemName = "blue backpack", clientId = 2869, buy = PRICE },
		{ itemName = "book backpack", clientId = 28571, buy = PRICE },
		{ itemName = "brocade backpack", clientId = 8860, buy = PRICE },
		{ itemName = "buggy backpack", clientId = 14249, buy = PRICE },
		{ itemName = "cake backpack", clientId = 20347, buy = PRICE },
		{ itemName = "camouflage backpack", clientId = 2872, buy = PRICE },
		{ itemName = "changing backpack", clientId = 37536, buy = PRICE },
		{ itemName = "crown backpack", clientId = 9605, buy = PRICE },
		{ itemName = "crystal backpack", clientId = 16100, buy = PRICE },
		{ itemName = "deepling backpack", clientId = 14248, buy = PRICE },
		{ itemName = "demon backpack", clientId = 9601, buy = PRICE },
		{ itemName = "dragon backpack", clientId = 10326, buy = PRICE },
		{ itemName = "energetic backpack", clientId = 23525, buy = PRICE },
		{ itemName = "expedition backpack", clientId = 10324, buy = PRICE },
		{ itemName = "feedbag", clientId = 21292, buy = PRICE },
		{ itemName = "festive backpack", clientId = 30197, buy = PRICE },
		{ itemName = "fur backpack", clientId = 7342, buy = PRICE },
		{ itemName = "Galthen's satchel", clientId = 36813, buy = PRICE },
		{ itemName = "ghost backpack", clientId = 32620, buy = PRICE },
		{ itemName = "glooth backpack", clientId = 21295, buy = PRICE },
		{ itemName = "golden backpack", clientId = 2871, buy = PRICE },
		{ itemName = "green backpack", clientId = 2865, buy = PRICE },
		{ itemName = "grey backpack", clientId = 2870, buy = PRICE },
		{ itemName = "heart backpack", clientId = 10202, buy = PRICE },
		{ itemName = "jewelled backpack", clientId = 5801, buy = PRICE },
		{ itemName = "lilypad backpack", clientId = 39754, buy = PRICE },
		{ itemName = "minotaur backpack", clientId = 10327, buy = PRICE },
		{ itemName = "moon backpack", clientId = 9604, buy = PRICE },
		{ itemName = "mushroom backpack", clientId = 16099, buy = PRICE },
		{ itemName = "orange backpack", clientId = 9602, buy = PRICE },
		{ itemName = "pannier backpack", clientId = 19159, buy = PRICE },
		{ itemName = "peppermint backpack", clientId = 48114, buy = PRICE },
		{ itemName = "pillow backpack", clientId = 24393, buy = PRICE },
		{ itemName = "pirate backpack", clientId = 5926, buy = PRICE },
		{ itemName = "purple backpack", clientId = 2868, buy = PRICE },
		{ itemName = "raccoon backpack", clientId = 35577, buy = PRICE },
		{ itemName = "red backpack", clientId = 2867, buy = PRICE },
		{ itemName = "santa backpack", clientId = 10346, buy = PRICE },
		{ itemName = "shopping bag", clientId = 21411, buy = PRICE },
		{ itemName = "winged backpack", clientId = 31625, buy = PRICE },
		{ itemName = "wolf backpack", clientId = 22084, buy = PRICE },
		{ itemName = "yellow backpack", clientId = 2866, buy = PRICE },
	},
	-- Wheel of destiny gems and the fragments they are crushed into (data/scripts/actions/tools/crushers.lua)
	["gems"] = {
		{ itemName = "lesser guardian gem", clientId = 44602, buy = PRICE },
		{ itemName = "guardian gem", clientId = 44603, buy = PRICE },
		{ itemName = "greater guardian gem", clientId = 44604, buy = PRICE },
		{ itemName = "lesser marksman gem", clientId = 44605, buy = PRICE },
		{ itemName = "marksman gem", clientId = 44606, buy = PRICE },
		{ itemName = "greater marksman gem", clientId = 44607, buy = PRICE },
		{ itemName = "lesser sage gem", clientId = 44608, buy = PRICE },
		{ itemName = "sage gem", clientId = 44609, buy = PRICE },
		{ itemName = "greater sage gem", clientId = 44610, buy = PRICE },
		{ itemName = "lesser mystic gem", clientId = 44611, buy = PRICE },
		{ itemName = "mystic gem", clientId = 44612, buy = PRICE },
		{ itemName = "greater mystic gem", clientId = 44613, buy = PRICE },
		{ itemName = "lesser spiritualist gem", clientId = 49371, buy = PRICE },
		{ itemName = "spiritualist gem", clientId = 49372, buy = PRICE },
		{ itemName = "greater spiritualist gem", clientId = 49373, buy = PRICE },
		{ itemName = "lesser fragment", clientId = 46625, buy = PRICE },
		{ itemName = "greater fragment", clientId = 46626, buy = PRICE },
	},
	["imbuement"] = {
		{ itemName = "etcher", clientId = 51443, buy = PRICE },
		{ itemName = "powerful bash scroll", clientId = 51444, buy = PRICE },
		{ itemName = "powerful blockade scroll", clientId = 51445, buy = PRICE },
		{ itemName = "powerful chop scroll", clientId = 51446, buy = PRICE },
		{ itemName = "powerful cloud fabric scroll", clientId = 51447, buy = PRICE },
		{ itemName = "powerful demon presence scroll", clientId = 51448, buy = PRICE },
		{ itemName = "powerful dragon hide scroll", clientId = 51449, buy = PRICE },
		{ itemName = "powerful electrify scroll", clientId = 51450, buy = PRICE },
		{ itemName = "powerful epiphany scroll", clientId = 51451, buy = PRICE },
		{ itemName = "powerful featherweight scroll", clientId = 51452, buy = PRICE },
		{ itemName = "powerful frost scroll", clientId = 51453, buy = PRICE },
		{ itemName = "powerful lich shroud scroll", clientId = 51454, buy = PRICE },
		{ itemName = "powerful precision scroll", clientId = 51455, buy = PRICE },
		{ itemName = "powerful punch scroll", clientId = 51456, buy = PRICE },
		{ itemName = "powerful quara scale scroll", clientId = 51457, buy = PRICE },
		{ itemName = "powerful reap scroll", clientId = 51458, buy = PRICE },
		{ itemName = "powerful scorch scroll", clientId = 51459, buy = PRICE },
		{ itemName = "powerful slash scroll", clientId = 51460, buy = PRICE },
		{ itemName = "powerful snake skin scroll", clientId = 51461, buy = PRICE },
		{ itemName = "powerful strike scroll", clientId = 51462, buy = PRICE },
		{ itemName = "powerful swiftness scroll", clientId = 51463, buy = PRICE },
		{ itemName = "powerful vampirism scroll", clientId = 51464, buy = PRICE },
		{ itemName = "powerful venom scroll", clientId = 51465, buy = PRICE },
		{ itemName = "powerful vibrancy scroll", clientId = 51466, buy = PRICE },
		{ itemName = "powerful void scroll", clientId = 51467, buy = PRICE },
	},
	["others"] = {
		{ itemName = "banana chocolate shake", clientId = 9083, buy = PRICE },
		{ itemName = "blessed steak", clientId = 9086, buy = PRICE },
		{ itemName = "blueberry cupcake", clientId = 28484, buy = PRICE },
		{ itemName = "carrion casserole", clientId = 29414, buy = PRICE },
		{ itemName = "carrot cake", clientId = 9087, buy = PRICE },
		{ itemName = "carrot pie", clientId = 29409, buy = PRICE },
		{ itemName = "chilli con carniphila", clientId = 29412, buy = PRICE },
		{ itemName = "coconut shrimp bake", clientId = 11584, buy = PRICE },
		{ itemName = "consecrated beef", clientId = 29415, buy = PRICE },
		{ itemName = "delicatessen salad", clientId = 29411, buy = PRICE },
		{ itemName = "demonic candy ball", clientId = 11587, buy = PRICE },
		{ itemName = "filled jalapeno peppers", clientId = 9085, buy = PRICE },
		{ itemName = "god flowers", clientId = 2981, buy = PRICE },
		{ itemName = "gold token", clientId = 22721, buy = PRICE },
		{ itemName = "greater proficiency catalyst", clientId = 51589, buy = PRICE },
		{ itemName = "hydra tongue salad", clientId = 9080, buy = PRICE },
		{ itemName = "lemon cupcake", clientId = 28486, buy = PRICE },
		{ itemName = "northern fishburger", clientId = 9088, buy = PRICE },
		{ itemName = "overcooked noodles", clientId = 29416, buy = PRICE },
		{ itemName = "pot of blackjack", clientId = 11586, buy = PRICE },
		{ itemName = "roasted dragon wings", clientId = 9081, buy = PRICE },
		{ itemName = "roasted wyvern wings", clientId = 29408, buy = PRICE },
		{ itemName = "rotworm stew", clientId = 9079, buy = PRICE },
		{ itemName = "silver token", clientId = 22516, buy = PRICE },
		{ itemName = "strawberry cupcake", clientId = 28485, buy = PRICE },
		{ itemName = "svargrond salmon filet", clientId = 29413, buy = PRICE },
		{ itemName = "sweet mangonaise elixir", clientId = 11588, buy = PRICE },
		{ itemName = "tropical fried terrorbird", clientId = 9082, buy = PRICE },
		{ itemName = "tropical marinated tiger", clientId = 29410, buy = PRICE },
		{ itemName = "veggie casserole", clientId = 9084, buy = PRICE },
	},
	-- Potions and runes use the regular supply shop prices (data/scripts/lib/shops.lua)
	["potions"] = SupplyShopConfigTable["potions"],
	["runes"] = SupplyShopConfigTable["runes"],
	["tools"] = {
		{ itemName = "blessed wooden stake", clientId = 5942, buy = PRICE },
		{ itemName = "elvenhair rope", clientId = 646, buy = PRICE },
		{ itemName = "etcher", clientId = 51443, buy = PRICE },
		{ itemName = "fire bug", clientId = 5467, buy = PRICE },
		{ itemName = "fireproof horn", clientId = 20356, buy = PRICE },
		{ itemName = "fishing rod", clientId = 3483, buy = PRICE },
		{ itemName = "gold converter", clientId = 23722, buy = PRICE },
		{ itemName = "hammer", clientId = 3460, buy = PRICE },
		{ itemName = "machete", clientId = 3308, buy = PRICE },
		{ itemName = "obsidian knife", clientId = 5908, buy = PRICE },
		{ itemName = "pick", clientId = 3456, buy = PRICE },
		{ itemName = "rake", clientId = 3452, buy = PRICE },
		{ itemName = "rope", clientId = 3003, buy = PRICE },
		{ itemName = "saw", clientId = 3461, buy = PRICE },
		{ itemName = "shovel", clientId = 3457, buy = PRICE },
		{ itemName = "sneaky stabber of eliteness", clientId = 9594, buy = PRICE },
		{ itemName = "squeezing gear of girlpower", clientId = 9596, buy = PRICE },
		{ itemName = "temple teleport scroll", clientId = 25718, buy = PRICE },
		{ itemName = "whacking driller of fate", clientId = 9598, buy = PRICE },
	},
}
-- The order Marcel lists his categories in: equipment alphabetically, then everything else alphabetically.
-- Lua tables have no key order, so every category in itemsTable must also be listed here.
local categoryOrder = {
	"ammunition", "armors", "axes", "boots", "clubs", "distance weapons", "fist weapons", "helmets", "legs",
	"necklaces", "quivers", "rings", "rods", "shields", "spellbooks", "swords", "wands",
	"blessings", "containers", "gems", "imbuement", "others", "potions", "runes", "tools",
}

do
	local listed = {}
	for _, categoryName in ipairs(categoryOrder) do
		if not itemsTable[categoryName] then
			logger.error("[Marcel] categoryOrder lists unknown category '{}'", categoryName)
		end
		listed[categoryName] = true
	end
	for categoryName in pairs(itemsTable) do
		if not listed[categoryName] then
			logger.error("[Marcel] category '{}' is missing from categoryOrder and will not be offered", categoryName)
		end
	end
end

local function formatCategories(excludedCategory, separator, lastSeparator)
	local names = {}
	for _, categoryName in ipairs(categoryOrder) do
		if categoryName ~= excludedCategory and itemsTable[categoryName] then
			table.insert(names, "{" .. categoryName .. "}")
		end
	end
	if #names > 1 then
		local last = table.remove(names)
		return table.concat(names, separator) .. lastSeparator .. last
	end
	return names[1] or ""
end

npcConfig.shop = {}
for _, categoryName in ipairs(categoryOrder) do
	for _, itemTable in ipairs(itemsTable[categoryName] or {}) do
		table.insert(npcConfig.shop, itemTable)
	end
end

-- On buy npc shop message
npcType.onBuyItem = function(npc, player, itemId, subType, amount, ignore, inBackpacks, totalCost)
	npc:sellItem(player, itemId, amount, subType, 0, ignore, inBackpacks)
end
-- On sell npc shop message
npcType.onSellItem = function(npc, player, itemId, subtype, amount, ignore, name, totalCost)
	player:sendTextMessage(MESSAGE_TRADE, string.format("Sold %ix %s for %i gold.", amount, name, totalCost))
end
-- On check npc shop message (look item)
npcType.onCheckItem = function(npc, player, clientId, subType) end

-- Supply kit: a backpack of holding holding
--   * a blue backpack with one of every rune Marcel sells,
--   * a wolf backpack with KIT_SCROLL_COUNT of every powerful imbuement scroll he sells,
--   * a Galthen's satchel with one of every equipment item he sells that is dedicated to the buyer's vocation.
-- When a list does not fit, the last slot of each container holds another container of the same kind.
local KIT_PRICE = PRICE
local KIT_SCROLL_COUNT = 20
local BACKPACK_OF_HOLDING = 3253
local BLUE_BACKPACK = 2869
local WOLF_BACKPACK = 22084
local GALTHENS_SATCHEL = 36813

-- Equipment categories that go into the satchel. Only items whose items.xml professions name the
-- buyer's vocation are packed; items any vocation may use (no professions listed) are left out.
local KIT_EQUIPMENT_CATEGORIES = {
	["armors"] = true,
	["axes"] = true,
	["boots"] = true,
	["clubs"] = true,
	["distance weapons"] = true,
	["fist weapons"] = true,
	["helmets"] = true,
	["legs"] = true,
	["quivers"] = true,
	["rods"] = true,
	["shields"] = true,
	["spellbooks"] = true,
	["swords"] = true,
	["wands"] = true,
}

local function getVocationKey(player)
	if player:isKnight() then
		return "knight"
	elseif player:isPaladin() then
		return "paladin"
	elseif player:isSorcerer() then
		return "sorcerer"
	elseif player:isDruid() then
		return "druid"
	elseif player:isMonk() then
		return "monk"
	end
	return nil
end

-- items.xml professions become e.g. "knights" or "sorcerers and druids"; empty means anyone may use it,
-- which does not count as dedicated
local function isDedicatedTo(clientId, vocationKey)
	local professions = ItemType(clientId):getVocationString()
	return professions:lower():find(vocationKey .. "s", 1, true) ~= nil
end

-- One entry per container slot. Non-stackable items need a slot for every piece.
local function buildSlotList(shopItems, countEach)
	local slots = {}
	for _, shopItem in ipairs(shopItems) do
		if ItemType(shopItem.clientId):isStackable() then
			table.insert(slots, { id = shopItem.clientId, count = countEach })
		else
			for _ = 1, countEach do
				table.insert(slots, { id = shopItem.clientId, count = 1 })
			end
		end
	end
	return slots
end

-- Packs the slot list into a chain of containers of one kind; returns the outermost one, or nil on failure.
-- Items that are never handed out are discarded with the script environment's temporary items.
local function packIntoChain(containerId, slots)
	local capacity = ItemType(containerId):getCapacity()
	if capacity < 2 then
		return nil
	end
	local root = Game.createItem(containerId, 1)
	if not root then
		return nil
	end
	local current, index = root, 1
	while index <= #slots do
		local remaining = #slots - index + 1
		local nested
		if remaining > capacity then
			-- added first, so it ends up in the last slot once the items are added in front of it
			nested = current:addItem(containerId, 1)
			if not nested then
				return nil
			end
		end
		for _ = 1, nested and capacity - 1 or remaining do
			if not current:addItem(slots[index].id, slots[index].count) then
				return nil
			end
			index = index + 1
		end
		current = nested or current
	end
	return root
end

-- One of every equipment item dedicated to the vocation, in Marcel's category order.
local function buildEquipmentSlotList(vocationKey)
	local slots = {}
	if not vocationKey then
		return slots
	end
	for _, categoryName in ipairs(categoryOrder) do
		if KIT_EQUIPMENT_CATEGORIES[categoryName] then
			local dedicated = {}
			for _, shopItem in ipairs(itemsTable[categoryName] or {}) do
				if isDedicatedTo(shopItem.clientId, vocationKey) then
					table.insert(dedicated, shopItem)
				end
			end
			for _, slot in ipairs(buildSlotList(dedicated, 1)) do
				table.insert(slots, slot)
			end
		end
	end
	return slots
end

local function buildSupplyKit(player)
	local scrolls = {}
	for _, shopItem in ipairs(itemsTable["imbuement"] or {}) do
		if shopItem.itemName:find("^powerful ") then
			table.insert(scrolls, shopItem)
		end
	end

	local runeChain = packIntoChain(BLUE_BACKPACK, buildSlotList(itemsTable["runes"] or {}, 1))
	local scrollChain = packIntoChain(WOLF_BACKPACK, buildSlotList(scrolls, KIT_SCROLL_COUNT))
	local equipmentChain = packIntoChain(GALTHENS_SATCHEL, buildEquipmentSlotList(getVocationKey(player)))
	local kit = Game.createItem(BACKPACK_OF_HOLDING, 1)
	if not runeChain or not scrollChain or not equipmentChain or not kit then
		return nil
	end
	for _, chain in ipairs({ equipmentChain, scrollChain, runeChain }) do
		if kit:addItemEx(chain) ~= RETURNVALUE_NOERROR then
			return nil
		end
	end
	return kit
end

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

-- "trade" / "offers": list the categories instead of opening one big shop window
local function onTradeRequest(npc, creature, message)
	npcHandler:say("I have many wares. Which category would you like to see: " .. formatCategories(nil, ", ", " and ") .. "?", npc, creature)
	return false
end

local function creatureSayCallback(npc, creature, type, message)
	local player = Player(creature)
	if not player then
		return false
	end

	if not npcHandler:checkInteraction(npc, creature) then
		return false
	end

	local playerId = player:getId()
	if MsgContains(message, "backpack") or MsgContains(message, "kit") then
		npcHandler:say("I can pack you a backpack of holding with one of every rune I sell in a blue backpack, " .. KIT_SCROLL_COUNT .. " of every powerful imbuement scroll in a wolf backpack, and every piece of equipment for your vocation in Galthen's satchel. It costs " .. FormatNumber(KIT_PRICE) .. " gold. Do you want it?", npc, player)
		npcHandler:setTopic(playerId, 1)
		return true
	end

	if npcHandler:getTopic(playerId) == 1 then
		npcHandler:setTopic(playerId, 0)
		if MsgContains(message, "yes") then
			local kit = buildSupplyKit(player)
			if not kit then
				logger.error("[Marcel] failed to build the supply kit for player {}", player:getName())
				npcHandler:say("Sorry, I could not pack the backpack right now.", npc, player)
				return true
			end
			if not player:removeMoneyBank(KIT_PRICE) then
				npcHandler:say("You do not have enough gold.", npc, player)
				return true
			end
			-- canDropOnMap: if the player cannot carry it, the kit is placed at their feet
			if player:addItemEx(kit, true) ~= RETURNVALUE_NOERROR then
				player:setBankBalance(player:getBankBalance() + KIT_PRICE)
				npcHandler:say("I could not hand you the backpack, so I put the gold into your bank account.", npc, player)
				return true
			end
			npcHandler:say("Here you are. If it is too heavy for you, it is lying at your feet.", npc, player)
		else
			npcHandler:say("Maybe another time.", npc, player)
		end
		return true
	end

	local category = message:lower()
	local categoryTable = itemsTable[category]
	if categoryTable then
		local remainingCategories = formatCategories(category, " or ", " or ")
		npcHandler:say("Of course, just browse through my wares. You can also look at " .. remainingCategories .. ".", npc, player)
		npc:openShopWindowTable(player, categoryTable)
	end
	return true
end

npcHandler:setMessage(MESSAGE_GREET, "Welcome, |PLAYERNAME|! I offer equipment, weapons, runes, potions and more. Just ask me for a {trade}, or for a supply {backpack}.")
npcHandler:setMessage(MESSAGE_FAREWELL, "Good bye, |PLAYERNAME|. Come back soon!")
npcHandler:setMessage(MESSAGE_WALKAWAY, "Good bye.")
npcHandler:setCallback(CALLBACK_ON_TRADE_REQUEST, onTradeRequest)
npcHandler:setCallback(CALLBACK_MESSAGE_DEFAULT, creatureSayCallback)
npcHandler:addModule(FocusModule:new(), npcConfig.name, true, true, true)

-- npcType registering the npcConfig table
npcType:register(npcConfig)
