-- Fully masters the target weapon in one use. The engine caps proficiency experience at the
-- weapon's own maximum (WeaponProficiency::addExperience), so the largest uint32 value always
-- reaches max level on every XP table, even with a weaponProficiencyGainMultiplier below 1.
local MAX_PROFICIENCY_EXPERIENCE = 4294967295

createProficiencyCatalyst(51589, MAX_PROFICIENCY_EXPERIENCE)
