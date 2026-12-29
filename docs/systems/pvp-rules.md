# PvP Rules

This document describes how the server decides who may harm, block, or support
whom, and what that costs them. Rule numbers (`R-xx`) and scenario numbers
(`T-xx`) in the code refer to `SPEC.md` and `scenarios.yaml`.
`docs/pvp/IMPLEMENTATION.md` lists the function behind each rule.

## Components

- `AggressionGraph` stores who attacked whom and when, and finds fights.
- `PvpEngine` holds every rule and the rest of the live state: logout and
  protection zone blocks, white skulls, and damage dealt. It knows only player
  GUIDs and timestamps, so it can be tested without a running server.
- `PvpService` connects the engine to online players. It is owned by `Game` and
  reached through `g_game().pvp()`. It reads party, guild, war, zone, and skull
  facts, and sends blocks, skulls, and frames to the clients.
- `ExpertPvp` parses world types and hand modes, and stores the owner and their
  tactics on fields and walls.

## Adding A Combat Path

Every path by which one player can affect another must go through `PvpService`:

| Action | Call |
| --- | --- |
| Harm a chosen target | `tryHarm(attacker, target, PvpSource::Direct)` |
| Harm an area | `judgeHarm` for all victims, then `commit` for each, then `flush` |
| Only check, for example before spending mana | `canHarm` |
| Heal, buff, or cure | `trySupport`, or `canSupport` to only check |
| Step on a field or against a wall | `stepInField`, `tryWallStep` |

In Lua, call `player:trySupport(target)` before healing or buffing another
player without a `Combat` object. It returns `false` and tells the player when
the rules refuse the action.

Judge all victims of an area before recording any hit. Otherwise, the first
victim can change the verdict on the next one.

## World Types

| `worldType` | Rules |
| --- | --- |
| `expert-pvp` | Open PvP with hand modes, frames, and per-viewer walls |
| `retro-pvp`, `pvp` | Open PvP with the secure switch only; on acts as yellow hand, off as red fist |
| `no-pvp` | Optional PvP; only guild wars and arenas allow fighting |
| `pvp-enforced` | Hardcore PvP without unjustified kills |
| `retro-pvp-enforced` | Hardcore PvP with the retro client controls |

Players and walls block everyone's path outside `expert-pvp`.

## Interpretations

The specification leaves these points open. The code settles them as follows:

- **Kill shares (R-83):** up to `pvpMaxFullParticipants` damage dealers split one
  kill by damage. More of them split that many kills, with at most one kill each.
  `splitKillByDamage` contains the whole rule.
- **Walking in aggression (R-59):** only opponents (a live edge either way) block
  each other, both ways and in any mode. Fighters on the same side and players of
  separate fights pass each other; the blocker's mode may still block a stranger
  and open the fight (R-60).
- **Field looks (R-24):** players' walls and fields look active or harmless per
  viewer. A red-fist field looks harmless until its owner and the viewer fight.
- **Field PZ blocks (R-14):** only a field cast in red fist gives a PZ block, at
  casting and on its hits. A new field hits players already on its tiles.
- **Damage over time:** ticks are not judged again and do not extend a fight. They
  count toward kill shares and never get Wheel of Destiny bonuses (R-80). Summon
  hits get none either, because their attacker is the summon, not the player.
- **Healing (R-70a, R-71):** a helper outside the fight is judged by hand mode,
  which `PvpService` passes to the engine. White hand helps an unmarked
  teammate who is in a fight, even before any damage; yellow hand also helps skulled players and joins a
  teammate's fight by healing; red fist helps anyone. Helping a PZ-blocked player
  PZ-blocks the helper.
- **Walls (R-60a):** a wall blocks whom its owner's body would block, in the
  owner's mode at casting time (`judgeWall`, `PvpSource::Block`). A refused step
  opens the fight and gives the PZ block of a body block; the field rules do not
  apply. A wall that would open a new fight looks open until the fight exists.
- **Open fights (R-60b):** the mode only decides whether a block, wall, field or
  summon may open a new fight. Once the owner and the other player have a live
  edge either way, `PvpEngine::evaluate` lets `PvpSource::Block` through in any
  mode (dove included), and area, field, summon and chain harm already pass on
  `isOpened`.
- **Death (R-87, R-87a):** `PvpEngine::clearPlayer` drops the dead player's
  fights, blocks, white skull and their part in any other player's death.
  `PvpService` keeps weak references to every wall and field a player or their
  summon creates (`trackField`, from `Combat`, and from `Item:setExpertPvpFieldContext`
  for rune walls); at death it removes those still on the map and the player's
  summons, so none can act for the player again.
- **Magic walls on the map (R-88):** a creature on a wall's tile can be attacked
  (`Tile::blocksProjectilesOnlyByMagicWalls` in `Combat::canDoCombat`). A rune with
  `Spell:stacksOnWalls(true)` (the magic wall rune) may be cast on a tile holding
  only other players' magic walls (`Tile::canStackMagicWall`); `Tile::addThing`
  stacks the new wall on top instead of replacing the old one. Non-blocking items
  can be thrown onto a wall tile and lie under the walls; they can be taken only
  through Browse Field by a player first on their own tile's stack.
- **Cutting wild growth (R-89):** `onUseMachete` asks `Item:tryCutExpertPvpWall`
  (`PvpService::tryCutWall`). Own, staff, map and monster walls are always cut.
  Another player's wall is a direct attack on its owner without damage: allowed
  while the pair is open, or when the cutter's mode and secure switch let them
  open it, which records the edge cutter -> owner.

## Configuration

`config.lua.dist` documents the keys `pvpDamagePercent`, `pvpAssistWeight`,
`pvpMaxFullParticipants`, `pvpSupportRule`, `pvpFramesEnabled`, and
`pvpFieldHurtsCaster`. The existing skull, kill threshold, and block duration keys
still apply.

Unjustified kills are stored in `player_kills`. The `weight` column, added by
database version 60, holds the player's share of the kill.

## Tests

`tests/unit/players/components/pvp_engine_test.cpp` contains one test per
scenario of `scenarios.yaml` (`T01_...` for T-01) and one per rule without a
scenario (`R05_...`). Add a test there when you change a rule.
