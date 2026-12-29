# PvP implementation map

Where each rule of `SPEC.md` (version 1.0) is implemented. Paths are relative to
`src/creatures/players/components/pvp/` unless they start with `src/`. Tests are in
`tests/unit/players/components/pvp_engine_test.cpp` (named `T01_...`, `R05_...`)
and `pvp_service_test.cpp`.

## Pieces

| Spec piece | Code |
| --- | --- |
| `AggressionGraph` | `AggressionGraph` in `aggression_graph.hpp` / `.cpp` |
| `PvpState` | `PvpEngine::State`, plus the player's own mode, secure flag and red/black skull (`Player`) |
| `isJustified` | `PvpEngine::isJustified` |
| `modeAllows` | `PvpEngine::modeAllows` |
| `tryHarm` | `PvpEngine::evaluate` (decision) + `PvpEngine::commit` (record); server entry `PvpService::tryHarm`, `judgeHarm` + `commit` for areas |
| `trySupport` | `PvpEngine::canSupport` / `trySupport`; server entry `PvpService::trySupport`, Lua `player:trySupport` |
| `joinAggression` | `PvpEngine::tryJoin`; server entry `PvpService::tryJoin` (`Game::playerJoinAggression`) |
| `resolveDeath` | `PvpEngine::judgeDeath`, `splitKillByDamage`, `PvpKills`; server entry `PvpService::onPlayerDeath` |
| `viewerSkull`, `viewerFrame` | `PvpEngine::viewerSkull`, `PvpEngine::viewerFrame` |
| `PvpConfig` | `PvpRules` and `PvpRules::preset`; read from config by `PvpService::reloadRules` |
| Clock | Every engine function takes `now`; only `PvpService` reads `OTSYS_TIME()` |

## Rules

| Rule | Implemented in |
| --- | --- |
| R-01 | `AggressionGraph::touch`, called by `PvpEngine::record` for every source |
| R-02 | `AggressionGraph::findLive`, `expiredEdges`; removal in `PvpEngine::sweep` |
| R-03 | `AggressionGraph::inAggression` |
| R-04 | `AggressionGraph::sameSituation`, `storedComponent`; sides in `PvpEngine::canSupport` |
| R-05 | `PvpView` (implemented by `PvpService`) is read on every decision |
| R-10 | `PvpEngine::evaluate` (zone, login protection, allies, Optional world); level protection in `PvpService` |
| R-11 | `PvpEngine::record` → `extendLogoutBlock` for both players |
| R-12, R-13 | `PvpEngine::evaluate` (`pzBlock`), applied in `record` |
| R-14 | `PvpEngine::castField` (red fist only), called from `Combat::combatTileEffects` when a damaging field is created, which also hits the players already on the tile; `quietField` in `PvpEngine::evaluate` and `record` keeps other fields' hits free of PZ blocks |
| R-15 | `PvpEngine::judgeDeath` (killer blocks and white skull) |
| R-16, R-17 | `PvpEngine::evaluate`, branch per `PvpSource` |
| R-20 | `PvpEngine::sweep` and `record` mark players dirty; `PvpService::flush` redraws |
| R-21 | `PvpEngine::canPush`; `Game` move checks via `PvpService::canPush` |
| R-22 | Frames are only produced by `viewerFrame` → `PvpService::markFor` → client packet |
| R-23 | `PvpEngine::viewerFrame` (`isOpened` reads both directions) |
| R-24 | `PvpService::fieldLooksActive`, `ExpertPvp::harmlessFieldLook`; client look in `protocolgame.cpp` `getViewerAwareItemId`; redrawn by `PvpService::refreshFields` |
| R-59 | `PvpEngine::evaluate` (Block: an open pair blocks in any mode), used by `PvpService::blocksStep`; tests `R59_*` in `pvp_engine_test.cpp` |
| R-30 | `PvpEngine::isJustified` |
| R-31 | `PvpEngine::giveWhiteSkull`, ends in `sweep` with the logout block; `giveWhiteSkull` and `extendLogoutBlock` keep the PZ block as long as the logout block while white |
| R-32, R-37, R-38 | `PvpEngine::viewerSkull` (yellow) |
| R-33, R-85 | `PvpKills::hasRevenge`, `consumeOldestRevenge`; records stored in `player_kills` |
| R-34, R-35, R-84 | `PvpKills::tally`, `skullAfterKill`, `skullDurationMs`; applied in `Player::addUnjustifiedKill` |
| R-36, R-39, R-40 | `PvpEngine::viewerSkull`, `globalSkull` |
| R-45 | `PvpEngine::evaluate` (`RefuseBlackSkull`) |
| R-46, R-80 | `PvpEngine::damagePercentAgainst`; `PvpEngine::resolveTactics`; `Game::applyWheelOfDestinyEffectsToDamage` (flat bonus scaled; no Wheel bonus for `ORIGIN_CONDITION` or summons) |
| R-47, R-86 | `deathPenaltyFor`; applied in `Player` death handling |
| R-50..R-54 | `PvpEngine::modeAllows`, `resolveTactics` |
| R-55 | `PvpEngine::tryHarmArea`; `Combat` area path (`judgeHarm` for every victim, then `commit`) |
| R-56 | `PvpEngine::evaluate` (`Direct`); message `RETURNVALUE_TURNSECUREMODETOATTACKUNMARKEDPLAYERS` from `PvpService::canHarm` |
| R-57 | Tactics are read on every action; fields and summons keep their snapshot |
| R-58 | `PvpEngine::resolveTactics` without expert modes; `PvpService::restoreTactics` |
| R-60..R-62 | `PvpEngine::evaluate` (`Block`); `PvpService::blocksStep` / `tryBlockStep`; `Player::canWalkthrough` |
| R-60a, R-60b | `PvpService::judgeWall`, `wallBlocks`, `tryWallStep`; `PvpEngine::evaluate` (`Block` passes on `isOpened`) |
| R-63, R-73, R-81..R-83 | `PvpEngine::judgeDeath`, `splitKillByDamage` |
| R-64 | `Combat` area path; `PvpEngine::tryHarmArea` |
| R-65, R-66 | `ExpertPvp::makeFieldContext` stores the snapshot; `PvpService::stepInField`, `wallBlocks`, `tryWallStep` |
| R-67 | `PvpRules::fieldHurtsCaster`; `PvpService::stepInField` |
| R-68 | `Creature::getSummonTactics` snapshot; `PvpService::judgeHarm` maps summon hits to the owner |
| R-69 | `PvpService::judgeHarm` (summon or familiar target → owner; own summon always, own familiar never); `PvpService::stepInField` (own field spares own familiar) |
| R-70..R-72 | `PvpEngine::canSupport`, `trySupport`, `tryJoin`; R-70a in `PvpEngine::supportKind` and `joinAttackersByHealing`; "harmed" is `Participation::harmed` (set by damage and blocks) |
| R-74 | `PvpSource::Debuff`; targeted debuffs pass `Combat`'s targeted path as `Direct` |
| R-75, R-76 | `PvpEngine::evaluate` (`FriendlyFire`); `PvpService::judgeHarm` |
| R-77 | `PvpView::atWar` in `isJustified`, `modeAllows`, `judgeDeath` |
| R-87 | `PvpEngine::clearPlayer` → `AggressionGraph::erasePlayer` |
| R-87a | `PvpEngine::clearPlayer` drops the player's participations; `Combat` item creation and `Item:setExpertPvpFieldContext` (rune walls) → `PvpService::trackField`; `PvpService::onPlayerDeath` → `removeLeftovers` |
| R-88 | `Tile::blocksProjectilesOnlyByMagicWalls` in `Combat::canDoCombat`; `Tile::canStackMagicWall` in `Spell::playerRuneSpellCheck` (`Spell:stacksOnWalls`); `Tile::addThing` stacks walls and puts items under them; `Tile::queryAdd`; Browse Field check in `Game::playerMoveItem` |
| R-89 | `PvpService::tryCutWall` via `Item:tryCutExpertPvpWall` in `onUseMachete` (`scripts/lib/register_actions.lua`, both datapacks; wild growth 10182 added) |

## Gate audit

Every harmful action reaches `tryHarm` and every help reaches `trySupport`. Check
with:

```
rg -n "pvp\(\)\.(tryHarm|canHarm|judgeHarm|stepInField|tryWallStep|wallBlocks|tryBlockStep|blocksStep|trySupport|canSupport|tryJoin|canPush)|pvp\.(judgeHarm|commit|canHarm|trySupport|canSupport)" src
```

| Path | Gate |
| --- | --- |
| Targeted weapon, spell, rune and debuff (`Combat` `acceptTarget`) | `tryHarm(Direct)` / `trySupport` |
| Choosing an attack target (`Combat::canTargetCreature`) and spell targets (`spells.cpp`) | `canHarm(Direct)` / `canSupport` |
| Area spells, runes and waves (`Combat` area path) | `judgeHarm(Area)` for all, then `commit`; `canSupport` / `trySupport` for area support |
| Chain spells (`Combat::isValidChainTarget`) | `canHarm(Direct or Chain)` |
| Area weapons (`weapons.cpp`) | `canHarm(Area)` |
| Summon hits | `judgeHarm` maps them to `Summon` with the summon's snapshot |
| Fields (`MagicField::onStepInField`) | `stepInField` |
| Walls (`Tile`, client wall visual) | `tryWallStep` / `wallBlocks` |
| Walking into a player (`Player::canWalkthrough`) | `tryBlockStep` / `blocksStep` |
| Pushing (`Game`) | `canPush` |
| Join aggression (`Game`) | `tryJoin` |
| Lua help without a combat object | `player:trySupport` |

Damage-over-time ticks are not judged again: the hit that applied the condition
was.

## Spec questions

The three questions raised against version 1.0 (debuffs, chain spells, R-39
orange wording) are answered in SPEC.md 1.1 (R-74, R-17, R-39).
