# Tibia PvP mechanics — technical specification

Version 1.1 · 2026-12-21 · Source of truth for the PvP implementation. Test scenarios live in `scenarios.yaml`; the task brief is `docs/pvp/IMPLEMENTATION.md` maps every rule to its code.

**Changes in 1.1** (the spec now matches the server): R-24 field and wall looks; R-59 only opponents (a live edge either way) block each other, not every two fighters; chain spells and debuffs placed in `tryHarm` (R-17, R-74); R-39 orange wording fixed to match R-33; R-83 share split spelled out; R-67 own fields hurt the caster on every world; R-14 only red-fist fields give a PZ block, and a new field hits players already on its tiles; R-80 flat damage bonuses; R-60a walls block like their owner; R-60b modes only open a fight, and inside an open fight bodies, walls, fields and summons act whatever the mode; R-87a death drops the player's part in later kills and removes their walls (rune walls included), fields and summons; R-88 players on magic walls can be attacked, magic walls stack on other players' walls, and items lie under them; R-89 cutting another player's wild growth attacks its owner; R-69 own summons may be attacked in any mode, own familiars never; R-31 a white skull always keeps the PZ block until the logout block ends; R-72 only a party or guild member's fight can be joined; R-70a healing by mode, and joining a fight by healing; R-71 helping a PZ-blocked player gives a PZ block; R-56 turning secure on keeps an open fight; R-16 choosing a target opens the fight; R-81 only harm or help takes part in a kill; damage-over-time ticks (Edge cases); Config table uses the real `config.lua` keys.

This spec defines Open PvP combat for implementation: who may harm whom, how aggression is recorded, which skulls and frames each viewer sees, and how kills are judged. Rules carry IDs (R-xx) so code and tests can cite them. Where the project rule differs from retail Tibia, a **Retail note** says so and a config flag picks the behaviour.

## Scope and terms

The target world type is **Open PvP**. Optional, Hardcore and Retro worlds are config presets that switch rules off (section Config). Retail figures come from the official Tibia manual combat section, checked 20 Dec 2026.

| Term | Meaning |
| --- | --- |
| Offensive action | Any action that can harm a player: melee/distance hit, targeted spell or rune, area hit, field damage, summon hit, paralyse or other debuff, a block (R-60) |
| Support action | Any action that helps a player: heal, buff, haste, condition removal, mana transfer |
| Aggression edge | A directed record `X -> Y`: X performed an offensive action on Y. Lives 60 s after the last such action |
| In aggression | The player has at least one live edge, in or out |
| PvP situation | A connected group of players linked by live edges (edges read as undirected) |
| Side | Within a situation, players who are never in an edge against each other and share an opponent |
| Marked | Has a skull every player sees: white, red or black |
| Unmarked | Has none of those. May still carry viewer-only skulls (yellow, orange, green) |
| Justified attack | An attack that gives the attacker no white skull and no unjustified points (R-30) |
| Logout block | Cannot log out. 60 s after the last offensive action given or taken |
| PZ block | Cannot enter a protection zone. Same length as the logout block, given only to some participants (R-13) |
| Expert mode | One of dove, white hand, yellow hand, red fist. Decides whom you block and, while secure mode is on, whom you may target directly |
| Secure mode | On/off switch, available in every mode. On: a direct attack must be justified. Off: a direct single-target attack can open aggression with anyone outside your party and guild. Red fist forces it off |

## Data model

All PvP state hangs off one server-side aggression graph plus a small per-player record. Skulls and frames are never stored per viewer; they are computed from this state when a viewer's client is updated.

```ts
type PlayerId = number;

enum ExpertMode { DOVE, WHITE_HAND, YELLOW_HAND, RED_FIST }
enum GlobalSkull { NONE, WHITE, RED, BLACK }          // seen by everyone
enum ViewerSkull { NONE, GREEN, YELLOW, ORANGE }      // computed per viewer
enum Frame { NONE, YELLOW, ORANGE, BROWN }            // computed per viewer

interface PvpState {
  mode: ExpertMode;
  secureMode: boolean;            // forced false while mode == RED_FIST (R-51)
  globalSkull: GlobalSkull;
  whiteSkullUntil: number;        // ms epoch
  redOrBlackUntil: number;        // ms epoch
  logoutBlockUntil: number;
  pzBlockUntil: number;
  loginProtectionUntil: number;   // login + 10 s
  unjustifiedKills: { at: number; weight: number }[]; // weight 0..1 (R-83)
  joinedSides: Set<PlayerId>;     // players whose side we joined (R-72)
}

interface AggressionEdge {
  from: PlayerId; to: PlayerId;
  firstAt: number; lastAt: number;  // live while now < lastAt + LOGOUT_BLOCK_MS
  justified: boolean;               // R-30 result; stays false once an unjustified action used it (R-82)
  victimWasMarked: boolean;         // victim had a global skull when the edge opened (R-30, R-72)
  viaJoin: boolean;                 // created by join/support, not a hit
}

interface RevengeRecord {          // orange skull
  killer: PlayerId; victim: PlayerId; at: number; // live 7 days, one per unjustified kill
}
```

**R-01** An edge `X -> Y` is created or refreshed (`lastAt = now`) every time X performs an offensive action on Y, including through a summon or field X owns.

**R-02** An edge is live while `now < lastAt + 60 s`. A dead edge is removed; it never revives on its own.

**R-03** A player is *in aggression* when they have one or more live edges, in either direction.

**R-04** A PvP situation is recomputed as connected components over live edges. Two players are on the *same side* when neither has a live edge to the other and they share at least one opponent, or one joined the other (R-72).

**R-05** Party and guild membership are read live from the party and guild systems; nothing is cached in `PvpState`.

## Aggression, blocks and frames

Aggression between two players opens through a direct single-target attack, a block, a join, or red-fist area harm. Area attacks, fields and summons open it only in red fist; in every other mode, secure off included, they hit only players already in aggression with the attacker. Every harmful action runs through `tryHarm`, which either refuses it with nothing recorded or applies it and updates edges, blocks and skulls.

```ts
function tryHarm(att: Player, vic: Player, src: Source): Result {
  if (protectedPair(att, vic, src)) return REFUSE;            // R-10 (PZ, login, party/guild)
  const opened = liveEdgeEither(att, vic);                    // pair already in aggression (R-16)
  const just = isJustified(att, vic);                         // R-30
  switch (src.kind) {
    case DIRECT: case DEBUFF:                                 // single-target attack or debuff (R-56, R-74)
      if (att.secureMode && !(just && modeAllows(att, vic))) return REFUSE_SECURE;
      break;
    case BLOCK:                                               // R-60, R-60b; att is the blocker
      if (!opened && (src.mode === DOVE || !modeAllows(att, vic))) return PASS_THROUGH;
      break;
    case AREA: case FIELD: case SUMMON: case CHAIN:           // R-17: opens aggression only in red fist
      if (!opened && src.mode !== RED_FIST) return SKIP;    // src.mode: caster's mode, or field/summon snapshot
      break;
  }
  if (!just && att.globalSkull === BLACK) return REFUSE;      // R-45
  applyDamageOrEffect(att, vic, src);                         // 50% PvP damage, R-80
  recordEdge(att, vic, just);                                 // R-01
  applyBlocks(att, vic, just);                                // R-11..R-13
  applySkulls(att, vic, just);                                // R-31..R-36
  return OK;
}
```

**R-10 Protected pairs.** Refuse any offensive action when: either player stands in a protection zone; the attacker is inside the 10 s login protection and the victim has no live edge to the attacker; both are in the same party or guild (except friendly fire, R-75); the world is Optional PvP and the pair is not at war.

**R-11 Logout block.** Both attacker and victim get `logoutBlockUntil = now + 60 s` on every offensive action. Being damaged by a field or summon counts.

**R-12 PZ block for the aggressor.** The attacker gets `pzBlockUntil = now + 60 s` when the attack is not self-defence. Self-defence means the victim has a live edge to the attacker, or to the attacker's party or guild member while the attacker is in white hand mode or higher.

**R-13 No PZ block for the defender.** A defender in dove or white hand mode who only fights back gets a logout block but no PZ block. In yellow hand or red fist, attacking anyone who did not attack you or your party/guild gives a PZ block, even when justified.

**R-14 Field runes.** Casting a field rune that can damage players in red fist gives the caster a 60 s PZ block at creation, even if nobody is hit. A field cast in any other mode never gives a PZ block: not when cast, and not when it hurts a player (R-12 does not apply to it); its hits still give the logout block (R-11). A new field hits every player already standing on its tiles, the caster included (R-67), as if they had stepped on it.

**R-15 Killers.** A player who lands an unjustified kill gets logout and PZ block for 15 min. Any offensive action in the final minute extends it.

**R-16 Opening aggression.** A pair is *opened* while a live edge exists between them in either direction. Four actions can open a pair: a direct single-target attack (melee, distance, targeted spell or rune), a block (R-60), join aggression (R-72), and area, field or summon harm from red fist (R-17). Choosing a player as attack target is a direct attack: it opens the pair at once, from any distance and without damage, and keeps it open while the target stays chosen.

**R-17 Indirect harm opens only in red fist.** Area spells, area runes, waves, chain spells, fields and summon attacks are indirect harm. A chain spell's first target, when it is the caster's chosen target, is a direct attack.

- **Red fist:** indirect harm hits every player in reach outside the caster's party and guild and opens aggression with each one, like a direct attack. An unmarked player hit this way gives the caster a white skull and PZ block. Fields and summons use the mode stored when they were created (R-65, R-68).
- **Dove, white hand, yellow hand, with secure on or off:** indirect harm hits only players already in aggression with the caster. Everyone else is skipped with nothing recorded: no damage, edge, frame, skull or block. Turning secure off does not change this; it only lets a direct single-target attack open a fight (R-56).

### Frames

Frames are computed per viewer V for every visible character T, and redrawn whenever an edge appears or dies. Highest row wins.

| Priority | Frame | V sees it on T when |
| --- | --- | --- |
| 1 | Yellow | T == V and V is in aggression; or a live edge exists `V -> T` or `T -> V`; or T is V's summon while V is in aggression |
| 2 | Orange | A live edge exists between T and a member of V's party or guild, in either direction, and none between T and V |
| 3 | Brown | T is in aggression, in a situation V is not part of |
| 4 | None | Otherwise |

**R-20** A frame disappears the moment its last supporting edge dies (60 s after the last hit), not on a separate timer.

**R-21** A brown-framed player cannot be pushed by V unless V joins the aggression (R-72).

**R-22** Frames are visual only. Every rule decides from edges, never from the frame value.

**R-23 Frames follow both directions.** An edge `X -> Y` frames X and Y alike: the attacker and the attacked both show the yellow frame, to themselves and to each other, from the first action. Who struck first never matters for frames. The same holds for orange and brown frames for other viewers. A pair keeps its frames while an edge in either direction is live. Two players of one situation who share no edge get no frame from each other.

**R-24 Field and wall looks.** Like frames, the look of a player's field or wall is computed per viewer and is visual only. Walls (magic wall, wild growth) have an active look (blocking) and a harmless look; damaging fields (fire, poison, energy) show their PvP item when active and the non-PvP item of the same decay stage when harmless.

| Field or wall made by | Viewer V sees it active when |
| --- | --- |
| A monster, or the map | Always |
| V or V's summon | Always |
| Another player or their summon: a wall, any stored mode | It would block V (R-60, R-65) **and** V and the owner already have a live edge in either direction |
| Another player or their summon: a field, stored mode red fist | It would hurt V (R-65, R-66) **and** V and the owner already have a live edge in either direction |
| Another player or their summon: a field, any other stored mode | It would hurt V |

A red-fist field, and any wall that would open a new fight, therefore looks harmless to a player outside the owner's fight, yet stepping on it still hurts or blocks and opens aggression (R-17, R-60); from that moment it looks active. A field of an ally that hurts through friendly fire (R-75) looks active; inside a PvP arena every field looks active; staff and level-protected players see every player's field as harmless. Looks are redrawn with frames, whenever an edge appears or dies.

**Retail note.** Retail Tibia defines exactly these three frame colours (yellow, orange, brown). There is no white frame.

## Skull system

One function, `isJustified`, decides every attack; skulls are its consequences. White, red and black are global. Yellow, orange and green exist only in relation to one viewer.

```ts
function isJustified(att: Player, vic: Player): boolean {
  if (vic.globalSkull !== NONE) return true;              // vic is marked
  if (liveEdge(vic, att)) return true;                    // self-defence: vic hit att first (covers yellow)
  if (liveRevenge(vic /*killer*/, att /*victim*/)) return true; // orange: revenge
  if (atWar(att, vic)) return true;                       // guild war enemies
  if ([...att.joinedSides].some(x => liveEdge(vic, x) && !edge(vic, x).victimWasMarked))
    return true;                                          // vic attacked an unmarked player att joined (R-72)
  return false;
}
```

**R-30** An attack is justified only through the five cases above. Attacking someone who attacked your party member is justified only when that party member was unmarked at the time (then the attacker is white-skulled anyway). Defending a skulled friend against an unmarked player is unjustified. "The victim attacked the attacker" (self-defence) counts only when the victim's live edge to the attacker is older than the attacker's own live edge to the victim: the player who opened the pair stays unjustified against that victim while their edge lives, even after the victim hits back. Once the opener's edge has expired and the victim keeps attacking, the opener may defend justifiably. Self-defence in this sense also decides the PZ exception of R-12.

### Skull rules

| Rule | Skull | Visible to | Given when | Ends |
| --- | --- | --- | --- | --- |
| R-31 | White | Everyone | Attacker makes an unjustified attack | When logout block ends (refreshed by any action given or received). After an unjustified kill: 15 min (R-15). While white, the player is always PZ-blocked until the logout block ends, overriding the exceptions of R-12, R-13 and R-14 |
| R-32 | Yellow | Only the marked player M | Unmarked T attacks M while M is marked (white, red, black) or while T holds revenge on M | When the edge `T -> M` dies (60 s). Never outlives the cause |
| R-33 | Orange (revenge) | Victim V, and the killer K about themself | K killed V unjustified | 7 days per kill, or when V kills K (consumes the oldest record). Several kills stack |
| R-34 | Red | Everyone | Unjustified points fill the red bar (R-84) | 30 days; reset to 30 days by each new unjustified point |
| R-35 | Black | Everyone | A red-skulled player fills the black bar | 45 days; reset to 45 days by each new unjustified point |
| R-36 | Green | Party members (and own guild during war) | Same party, or same guild in an active war | While membership lasts |

**R-37 Revenge attack.** When V attacks K under an orange skull, V gets a yellow skull visible to K and a PZ block, but no white skull. Killing K is not unjustified.

**R-38 Yellow as viewer-only permission.** Seeing T with yellow lets M fight T back without penalty. Nobody else sees T as skulled, and a third player attacking T is unjustified.

**R-39 Display priority** for viewer V looking at T, highest first: Black, Red, White, Orange (if T killed V unjustified and the revenge record is live, or T == V with any live record, R-33), Yellow (if T attacked V while V is marked or T holds revenge on V, R-32), Green, none.

**R-40 Skull downgrade.** Red or black ends only on its timer. White never overrides red or black. When a red skull ends while a white skull is still active, show white.

### Black skull restrictions

**R-45** A black-skulled player cannot attack, block or area-hit unmarked players; such actions are refused, and their victims get no yellow skull.

**R-46** A black-skulled player cannot select red fist (R-54) and takes 100% damage from players instead of 50%.

**R-47** On death, a black-skulled player drops all items (blessings and amulet of loss ignored) and respawns in the temple with 40 HP and 0 mana. Red skull keeps the full drop but not the 40/0 respawn.

## Secure mode and expert modes

Secure mode decides whether a direct attack can open an unjustified fight; the expert mode decides whom you block, whom you may attack directly while secure is on, and whether area harm can open a fight. Secure mode can be switched off in any mode, and red fist always forces it off. Only red fist lets area attacks, fields and summons reach players you are not already fighting (R-17).

### Who each mode may harm

Read a row as: attacker A in this mode, victim V in this category. Categories are checked top to bottom; V falls in the first that matches.

| V's category relative to A | Dove | White hand | Yellow hand | Red fist |
| --- | --- | --- | --- | --- |
| Same party or guild (outside friendly fire, R-75) | No | No | No | No |
| V has a live edge `V -> A` (attacked A; includes V with yellow skull for A) | Yes | Yes | Yes | Yes |
| V has a live edge to A's party or guild member | No | Yes | Yes | Yes |
| V is marked (white, red, black), or holds revenge on A (orange) | No | No | Yes | Yes |
| Anyone else (unmarked, not aggressive) | No | No | No | Yes, gives white skull |

The table is the function `modeAllows(att, vic)`. It decides blocking (R-60) and, while secure mode is on, direct single-target attacks. With secure mode off, a direct attack may target anyone outside party and guild, whatever the mode. Area damage, fields and summons follow R-17: in red fist they reach everyone outside party and guild; in other modes only players already in aggression with the attacker.

**R-50 Dove.** With secure on, attacks directly only players who attacked you. Never blocks anyone it is not already fighting (R-60b). Never gives a PZ block for fighting back.

**R-51 Red fist forces secure mode off.** Selecting red fist sets `secureMode = false`, shows the closed-hand secure indicator, and disables the secure toggle while red fist stays selected. Leaving red fist keeps secure mode off and re-enables the toggle; only the player turns it back on.

**R-52 White hand.** Dove plus anyone attacking your party or guild. No PZ block when you only defend.

**R-53 Yellow hand.** White hand plus every skulled player. A PZ block follows when you attack someone who did not attack you, your party or guild (R-13).

**R-54 Red fist.** Blocks everyone except party and guild members and forces secure off (R-51), so any player outside party and guild can be attacked directly. Its area attacks, and fields and summons created in it, hit everyone outside party and guild and open aggression with each (R-17). An unmarked victim of a block, direct attack or area hit makes it unjustified: white skull, PZ block, unjustified points on a kill. Black-skulled players cannot select it; if a player turns black while in red fist, the server forces yellow hand with secure on.

**R-55 Area and field filtering.** Each player in the area is checked on their own. Party and guild members are always skipped (except friendly fire, R-75). In red fist everyone else is hit. In any other mode, a player with no live edge to or from the caster is skipped (R-17). Only red fist area damage adds a new player to a fight.

**R-56 Secure mode.** On: a direct attack is allowed only when it is justified and passes `modeAllows`, or when the attacker already has a live edge to the victim; otherwise it is refused with "Turn secure mode off if you really want to attack unmarked players." A fight opened with secure off therefore continues after secure is turned back on, or after a switch to a stricter mode (dove included), until the attacker's edge expires. Off: a direct single-target attack on anyone outside party and guild is allowed and opens aggression (R-16); if unjustified, the attacker gets a white skull and PZ block (R-31, R-12). Turning secure off never lets area attacks, fields or summons open a fight; only red fist does (R-17).

**R-57 Mode changes** take effect on the next action. Edges, skulls and blocks already earned are kept. Fields and summons keep the mode they were created with (R-65, R-68).

**R-58 Classic client (expert off).** Without expert mode there is only the secure switch: secure on behaves as yellow hand, secure off as red fist.

**Retail note.** As in retail Tibia, area runes, fields and summons cast in red fist open PvP on any player they reach. Separating secure mode from red fist, so that secure off alone allows direct but not area opening, is a project rule.

## Blocking, area damage, fields and summons

A block is an offensive action with zero damage, so a red-fist player who is walked into opens PvP exactly as if they had hit the walker. Fields and summons are offensive actions by their owner, judged with the mode the owner had when creating them.

### Blocking

**R-60 Who blocks.** When mover M tries to step onto a tile occupied by player P, only P's mode decides, unless P and M already fight each other (R-60b). P blocks M when `modeAllows(P, M, BLOCK)` is true and P is not black-skulled against an unmarked M (R-45). Party and guild members never block each other.

| P's mode | P blocks M when M is | Result for M | Result for P |
| --- | --- | --- | --- |
| Dove | Never | Walks through P | Nothing |
| White hand | Aggressive to P or P's party/guild | Step refused | Edge `P -> M`, justified |
| Yellow hand | Above, or skulled | Step refused | Edge `P -> M`, justified; PZ block unless M attacked P or P's party/guild |
| Red fist | Anyone not in P's party/guild | Step refused | Edge `P -> M`; if M is unmarked: white skull, PZ block |

**R-61** A refused step calls `tryHarm(P, M, BLOCK)` once per step attempt. Holding the walk key repeats it each step attempt and keeps the edge, and a white skull, alive.

**R-62** When P does not block, M passes through P's tile. Nothing is recorded. M's own mode does not matter for the step.

**R-59 Only opponents block each other.** M and P block each other, in both directions and in any mode, only when they fight each other: a live edge `M -> P` or `P -> M` (R-60b). Being in aggression is not enough. Fighters on the same side of a fight (both attacking the same player, or both attacked by the same player) pass each other, and so do players of separate fights. On top of that, P's mode may block a player P does not fight yet and open the fight (R-60). The same pair rule holds for walls (R-60a, R-60b), and for fields, bombs and summons (R-17, R-60b). Where players normally walk through each other (protection zones, no-PvP zones, players under the protection level) that still applies.

Examples (A attacked B; A is white-skulled and PZ-blocked; nobody's mode blocks a stranger):

| Situation | Blocked both ways | Pass each other |
| --- | --- | --- |
| A attacked B | A–B | C and D with A and B |
| A attacked B, C attacked A | A–B, A–C | B–C |
| A attacked B and C | A–B, A–C | B–C |
| A attacked B, C and D attacked A | A–B, A–C, A–D | B–C, B–D, C–D |
| A attacked B, C attacked D | A–B, C–D | A or B with C or D |

**R-60a Walls block like their owner.** A player's magic wall or wild growth blocks exactly whom its owner would block in person (R-60), using the owner's mode stored when the wall was cast (R-65). The owner is always blocked by their own wall. A refused step onto the wall is `tryHarm(owner, M, BLOCK)`: it opens or refreshes the edge `owner -> M` and gives the same white skull and PZ block as a body block. Outside a fight, a dove wall blocks nobody but its owner. The field rules R-14, R-17 and R-66 do not apply to walls.

**R-60b Modes only open a fight.** Dove, white hand, yellow hand and red fist decide only whether an action may *open* a fight with a new player. Once a pair is open (a live edge in either direction, however it was opened: hit, target, block, join, heal-join), the stored or current mode no longer matters between them:

- P's body blocks M, and every wall P owns blocks M, whatever mode P is in or the wall was cast in, dove included. Each refused step refreshes `P -> M` as in R-61.
- Every field, bomb and summon of P hurts M, whatever mode it was created in (R-17, R-66, R-68).
- Direct attacks continue even with secure on (R-56).

Players outside that pair are still judged by the mode: a wall that blocks A because A fights its owner still lets B through if the owner and B have no fight and the stored mode would not block B. Party and guild members, PZ, level protection and the black-skull limit (R-45) still apply.

**R-88 Magic walls on the map.** These rules are about the tile, so they hold for players and monsters alike:

- A creature standing on a magic wall's tile (one the wall lets through) can be attacked by melee, distance, runes and area spells, as long as the usual rules (R-50, secure mode, modes) allow it. A magic wall does not block a hit aimed at its own tile; it still blocks a missile passing over it to another tile.
- A magic wall can be cast on a tile that already holds magic walls, as long as none of them is the caster's own and nothing else on the tile blocks. The new wall goes on top; the old ones stay and each decays on its own time. A tile with the caster's own wall refuses another one from them ("There is not enough room"). Wild growth does not stack.
- Items that do not block (anything that is not a field or a solid item) can be thrown onto a magic wall's tile. They lie under the walls, so they cannot be picked up from the map while a wall stands.
- An item under a magic wall can be taken only through Browse Field, and only by a player who is first on their own tile's stack (no other creature, except a GM in ghost mode, stands under them).

**R-89 Cutting wild growth.** Any wild growth can be cut with a machete (or a tool that works as one), including the wild growth rune's wall on Open PvP and no-PvP worlds. Who may cut it:

- Its owner, staff, and anyone for a map or monster wild growth: always, and nothing is recorded.
- Another player's wild growth: cutting it counts as a direct attack on its owner, without damage (secure mode and R-56 rules). It is allowed when the cutter and the owner already fight each other (a live edge either way, any mode, secure on included), or when the cutter's mode and secure switch let them open a fight with the owner. Then it opens or refreshes the edge `cutter -> owner`, with the usual white skull, logout and PZ block rules. Otherwise the cut is refused with the secure-mode or "You may not attack this player" message, and nothing is recorded. The owner's party and guild members cannot cut it, and players under the protection level cannot cut another player's wild growth.
- The owner does not need to be online. In a PvP arena anyone may cut it, and nothing is recorded.
- Like choosing a target (R-81), a cut alone is no part in a kill.

**R-63** Unjustified points from blocking: blocking a player who then dies at others' hands within 5 min adds assisted-kill points to P (R-83).

### Area damage

**R-64** Area spells, area runes and waves call `tryHarm` once per player in the area with `src = AREA`. In red fist every player outside party and guild is hit and the pair is opened (R-17). In other modes, secure off included, only players already in aggression with the caster are hit; to bring in a new player, the caster must first open the pair with a direct attack. The caster gets the logout block only if at least one player was hit.

### Fields

**R-65 Snapshot.** A field stores `owner`, `ownerMode` and `ownerSecure` at creation. When a player steps on it or stands in it on a tick, the server calls `tryHarm(owner, victim, FIELD)` with the snapshot values, not the owner's current mode.

**R-66** A field cast in red fist damages every player who steps on it outside the owner's party and guild, opens aggression with them, and can cause an unjustified kill even after the owner logs out. A field cast in any other mode damages only players already in aggression with its owner (R-17). The snapshot also applies the black-skull limit (R-45).

**R-67** The caster takes damage from their own field on every world type, like any other player standing in it. It is not a PvP action: no edge, block or skull results. Config `fieldHurtsCaster` (default true) can turn this off, except on Hardcore worlds.

### Summons

**R-68** A summon created in red fist attacks any player outside its owner's party and guild and opens aggression for the owner. A summon created in another mode attacks only players already in aggression with its owner (R-17). Its hits are `tryHarm(owner, victim, SUMMON)` and refresh the owner's edges, blocks and skulls.

**R-69** Attacking a player's summon is an offensive action against its owner: edge `X -> owner`. This holds for familiars too: a summon or familiar may be attacked exactly when its owner may be (modes, secure, an open fight), and once the pair with the owner is open, its summons and familiar may be attacked as well. Summons of your party or guild cannot be attacked. A player may always attack their own summons (utevo res), in any mode and with secure on, by any means (direct, area, field); this records nothing. A player's own familiar can never be hurt by them.

## Helping others in aggression

A player in a fight can be helped by someone already on their side of that fight. An outsider's hand mode decides whether they may help anyway; in yellow hand and red fist, healing a party or guild member under attack also joins the fight.

```ts
function trySupport(s: Player, t: Player, act: SupportAction): Result {
  if (s === t || !inAggression(t)) return OK;               // R-70: free when t is not fighting
  if (liveEdgeEither(s, t)) return OK;                      // s fights t: may heal t, nothing recorded
  const opp = opponentsOf(t);
  const onSide = s.joinedSides.has(t.id) || opp.some(o => liveEdge(s, o));
  const defendsAlly = isAlly(s, t) && !isMarked(t);         // R-70a
  let join = false;
  if (!onSide) switch (s.mode) {
    case DOVE:   return REFUSE_NOT_IN_COMBAT;               // "You are not part of this fight."
    case WHITE:  if (!(defendsAlly && opp.some(o => liveEdge(o, t) && harmed(o, t)))) return REFUSE_NOT_IN_COMBAT; break;
    case YELLOW: if (isMarked(t)) break;
                 if (!(defendsAlly && opp.some(o => liveEdge(o, t)))) return REFUSE_NOT_IN_COMBAT;
                 join = true; break;
    case RED:    join = defendsAlly && opp.some(o => liveEdge(o, t)); break;
  }
  applySupport(s, t, act);
  if (join) joinAttackers(s, t);                            // R-70a
  s.logoutBlockUntil = now + LOGOUT_BLOCK_MS;               // R-71
  if (pzBlocked(t)) s.pzBlockUntil = now + LOGOUT_BLOCK_MS; // R-71
  addAssistCredit(s, t, now);                               // R-73
  return OK;
}
```

**R-70 Support gate.** Support actions on a player in aggression are always allowed when the helper is on that player's side: the helper has a live edge to one of the player's opponents, or has joined the player (R-72). A helper who has an edge with the player, in either direction, may also heal them, in any mode; that records nothing (no block, frame or assist credit). Otherwise the helper's mode decides (R-70a). Area heals check every player on their own and skip those the caster may not help.

**R-70a Helping by mode.** For a helper outside the fight:

| Helper's mode | May help | Effect |
| --- | --- | --- |
| Dove | Nobody | — |
| White hand | An unmarked party or guild member, once an attacker has damaged or blocked them | Support only; joins no fight |
| Yellow hand | Any skulled player; an unmarked party or guild member under attack, even before any damage | A skulled player: support only. A party or guild member: the helper also joins the fight against each of their attackers they may justly attack (edge `helper -> attacker`, `viaJoin`), so those attackers see the helper with a yellow skull |
| Red fist | Anyone | As yellow hand for an unmarked party or guild member under attack; support only for everyone else |

An attacker *harmed* the player when it dealt them damage or blocked them; opening a fight without either (the "non-damaging aggression" trick) lets only yellow hand and red fist help. Joining by healing never gives the helper a skull or, by itself, a PZ block.

**R-71 Cost of helping.** A successful support action on a fighter gives the helper a 60 s logout block and keeps a yellow frame on the helper for everyone in the situation. Helping a player who is PZ-blocked also PZ-blocks the helper for 60 s; defending an unmarked player who is not PZ-blocked never does. Except for R-70a joins, it creates no edge.

**R-72 Join aggression.** Context menu on a player T who is in aggression and is a member of S's party or guild; nobody else's fight can be joined. The joiner S enters T's fight: S gets an edge `S -> O` (`viaJoin = true`) for every current opponent O of T, as if S had attacked each directly. All-or-nothing: the join is refused if T is not in S's party or guild, if S stands in a PZ, or if S already has an edge with T. With secure on, every resulting attack must be allowed and justified, so dove joins only against players who attacked S, white hand against players who attacked S's party or guild (no PZ block), and yellow hand also against skulled players (PZ block unless they attacked S's party or guild first); formally, it is refused if any O fails `modeAllows(S, O)` or `isJustified(S, O)`. With secure off, every O outside S's party and guild is accepted. Logout block, PZ block (R-12) and white skull (R-31) follow as for a direct attack. T stays in `S.joinedSides` until every join edge dies.

**R-73 Assist credit.** Healing, buffing or blocking for a player who lands an unjustified kill within the next 5 min adds an assist share of unjustified points to the helper (R-83). Healing the victim never does.

**R-74 Debuffs are offensive.** Paralyse, slow, mana drain, and similar effects on another player go through `tryHarm`, not `trySupport`. A single-target debuff is judged as `DEBUFF`, the same way as a direct attack; an area debuff is judged as `AREA`.

### Party, guild and war

**R-75 Friendly fire.** Party or guild members who share a live opponent can hit and block each other with area effects. Damage applies; no edge, skull, unjustified points or PZ block results from hitting only an ally.

**R-76** Party members cannot target, block or area-hit each other outside R-75. Summons of party and guild members cannot be attacked. Healing a party member counts as activity for shared experience.

**R-77 Guild war.** Members of two guilds at war may harm each other in any mode except dove; every such attack is justified and no war kill gives unjustified points. Assisted kills on your own guild during a war never count.

**Retail note.** Retail Tibia lets anyone heal anyone. Healing an attacker only adds unjustified points. The support gate (R-70) is a project rule and is switched by config `supportRule`: `SAME_SIDE` (default, this spec), `ANY_AGGRESSION` (helper only has to be in some fight), `RETAIL` (no gate).

## Kills, unjustified points and death

A death is judged once, at the moment of death, from the edges into the victim over the last 5 minutes. Each participant whose edge was unjustified receives a share of one unjustified kill; shares feed the red and black bars.

**R-80 Damage.** Player-on-player damage is 50% of the PvE value. Against a black-skulled victim it is 100%. Wheel of Destiny bonuses apply only to the player's own hits, and the flat damage bonus is scaled the same way. Fields and bombs (every damage-over-time tick: field, burn, poison, energy), including those that hurt their own caster, and summons never get Wheel bonuses. A player's own field hurts them at 100%.

**R-81 Participants.** Everyone with an edge into the victim in the last 5 min who also harmed the victim: damage dealers, blockers, debuffers; and helpers of an attacker (R-73). An edge alone, from targeting at a distance or joining, is no part in the kill. Monsters and environment are ignored.

**R-82 Justified or not.** A participant's share is unjustified when the edge was created unjustified (`edge.justified == false`). Becoming justified later, for example because the victim fought back, does not clear it.

**R-83 Shares.** Damage dealers split by damage done; assists (block, paralyse, trap, healing the attacker) count at `assistWeight` (default 0.5). At most 5 participants get a full share; the total for one death is capped at 5 unjustified kills spread by contribution. Exactly: with up to `maxFullParticipants` damage dealers, they split one kill by damage (T-45). With more, they split `maxFullParticipants` kills by damage, nobody above one full share; the excess of a capped dealer goes to the others by damage (T-46). Each assistant without damage adds `assistWeight`. If the total then exceeds `maxFullParticipants`, every share is scaled down to that total. Only participants whose edge was unjustified receive their share (R-82); guild war kills give none (R-77).

**R-84 Thresholds.** Shares older than 30 days expire.

| Window | Red skull at | Black skull at (only while red) |
| --- | --- | --- |
| 24 hours | 3 | 6 |
| 7 days | 5 | 10 |
| 30 days | 10 | 20 |

**R-85 Revenge.** Every participant with an unjustified share gets a revenge record (orange skull) toward the victim for 7 days.

**R-86 Death penalty.** Unmarked and white-skulled players lose experience and items by the normal blessing rules. Red and black drop everything (R-47).

**R-87 Death clears.** All edges to and from the dead player are removed at once. Their frames, yellow skulls and the yellow skulls others had for them disappear. White skull on the dead player ends; red and black stay.

**R-87a Death ends the player's part in the fight.** Nothing the player did before dying can be charged to them afterwards:

- Their part in any other player's death is dropped. If their team kills someone they attacked, blocked or debuffed before dying, they get no share, no unjustified points, no white skull and no block from it (R-81 sees only living participants).
- Every wall, field and bomb they or their summons put on the map disappears, and so do their summons. None of them can open a fight, give a skull or a block, or hurt anyone in their name.

Damage-over-time conditions they put on other players keep ticking, but count for nobody. Unjustified kills charged before the death, orange skulls and red and black skulls stay.

### Edge cases

- **Logout attempt** while logout-blocked is refused; disconnect keeps the character in the world until the block ends.
- **PZ entry** while PZ-blocked is refused at the tile border; teleports, boats and doors into a PZ are refused the same way.
- **Stacks.** A skulled player standing on a stack with unmarked players can still be targeted from a battle list or by direct click.
- **Victim changes skull mid-fight.** Justification is evaluated per action; an edge opened unjustified stays unjustified (R-82) even if the victim gains a skull later.
- **Situation split.** When a middle player's edges die, the situation splits into two; side membership is recomputed (R-04).
- **Owner offline.** Fields and summons still act for their owner with the snapshot mode; an unjustified kill is still charged. A dead owner has none left (R-87a).
- **Invisible victim.** Area damage hits an invisible player when the caster is in red fist or the pair is already in aggression; direct targeting cannot pick them.
- **Mode switch to dove mid-fight** stops new harm to non-aggressors but does not clear blocks or skulls already earned.
- **Damage over time.** Burning, poison and similar ticks are not judged again and do not refresh edges or blocks; the hit that applied the condition was judged. Their damage still counts toward kill shares (R-83).

### Config

Spec names on the left; the `config.lua` key that sets each value in brackets.

| Key | Default | Meaning |
| --- | --- | --- |
| `worldType` (`worldType`) | `OPEN` (`"expert-pvp"` in `config.lua.dist`) | `OPTIONAL` (`no-pvp`), `OPEN` (`expert-pvp`), `HARDCORE` (`pvp-enforced`), `RETRO_OPEN` (`retro-pvp` or `pvp`), `RETRO_HARDCORE` (`retro-pvp-enforced`) |
| `LOGOUT_BLOCK_MS` (`pzLocked`, ms) | 60000 | Edge life and logout block |
| `KILLER_BLOCK_MS` (`whiteSkullTime`, ms) | 900000 | Block after an unjustified kill |
| `LOGIN_PROTECTION_MS` (`loginProtectionTime`, ms) | 10000 | No attacking after login |
| `REVENGE_MS` (`orangeSkullDuration`, days) | 7 days | Orange skull life |
| `RED_MS` / `BLACK_MS` (`redSkullDuration` / `blackSkullDuration`, days) | 30 / 45 days | Skull life, reset by new points |
| Red thresholds (`dayKillsToRedSkull`, `weekKillsToRedSkull`, `monthKillsToRedSkull`) | 3 / 5 / 10 | R-84; black is twice each |
| `pvpDamagePercent` (`pvpDamagePercent`) | 50 | 100 vs black skull |
| `assistWeight` (`pvpAssistWeight`) | 0.5 | Share for assists |
| `maxFullParticipants` (`pvpMaxFullParticipants`) | 5 | R-83 |
| `supportRule` (`pvpSupportRule`) | `SAME_SIDE` (`"same-side"`) | R-70; also `"any-aggression"`, `"retail"` |
| `expertModeEnabled` (from `worldType`) | true | True only on `OPEN`; false = classic secure switch only (R-58) |
| `framesEnabled` (`pvpFramesEnabled`) | true | Always false on Retro worlds |
| `fieldHurtsCaster` (`pvpFieldHurtsCaster`) | true | R-67; always true on Hardcore |

Hardcore preset: no skulls, no unjustified points, expert mode fixed to red fist, secure off. Optional preset: only war enemies can be harmed. Retro Open: expert mode and frames off, everyone in a fight gets a PZ block.

## Test scenarios

Sixty-nine scenarios cover the rules above; each lists the rules it proves. R-24 and R-59 have no scenario row; unit tests in `pvp_service_test.cpp`, `expert_pvp_test.cpp` and `pvp_engine_test.cpp` (`R59_*`) cover them. Baseline unless a row says otherwise: Open PvP, all six players unmarked, level-equal, outside any PZ, past login protection, in white hand mode with secure on, in different parties and guilds, `supportRule = SAME_SIDE`. Rows within a group run in order on shared state.

### 1. Red fist block and helping (base case)

| ID | Setup | Action | Expected | Rules |
| --- | --- | --- | --- | --- |
| T-01 | A in red fist | B walks into A | B's step refused. Edge `A -> B`, unjustified. A: white skull, PZ block 60 s. A and B: logout block 60 s. A and B see yellow frames on self and each other. C, D, E, F see brown frames on A and B | R-60, R-31, R-12, R-11, frames |
| T-02 | After T-01; C not in aggression | C casts heal on A | Refused "not part of this fight". A's HP unchanged. C gets no logout block, no frame | R-70 |
| T-03 | After T-01; D in red fist attacked B (edge `D -> B`, D white-skulled) | D heals A | Allowed. A healed. D's logout block refreshed. No new edge | R-70, R-71 |
| T-04 | After T-01; E and F fight each other (edge `E -> F`); E then in white hand | E heals A | Refused under `SAME_SIDE`. Allowed under `ANY_AGGRESSION` and `RETAIL` | R-70 config |
| T-05 | After T-01; C in white hand, in A's party | C joins A's aggression | Refused: B is unmarked and not aggressive to C. Nothing recorded | R-72 |
| T-06 | After T-05; C turns secure mode off and stays in white hand | C joins A's aggression, then heals A | Join succeeds: edge `C -> B` (viaJoin), C white skull, PZ block. Heal succeeds | R-72, R-56, R-70 |
| T-07 | After T-01 | B hits A back | Edge `B -> A`. B gets yellow skull visible only to A. B stays unmarked to C, D, E, F. B gets logout block, no PZ block | R-32, R-13 |
| T-08 | After T-07; E in white hand | E targets B | Refused: B unmarked to E and not aggressive to E or E's party | R-38, mode table |
| T-09 | After T-07 | A hits B again | Allowed, still unjustified: A opened the fight, so B hitting back does not justify A. A's white skull and PZ block refreshed | R-30, R-31 |
| T-10 | After T-09 | Nobody acts for 60 s | All edges die. Frames gone. B's yellow skull gone. A's white skull and both blocks end. A can enter a PZ | R-02, R-20, R-31 |

### 2. Mode eligibility

| ID | Setup | Action | Expected | Rules |
| --- | --- | --- | --- | --- |
| T-11 | A in dove, secure on | A attacks unmarked B directly | Refused with the secure-mode message | R-50, R-56 |
| T-12 | F white-skulled (attacked C); A secure on, in dove, then yellow hand | A attacks F directly in each mode | Dove: refused. Yellow hand: allowed, justified, A gets PZ block, no skull | R-50, R-53, R-13 |
| T-13 | B attacks A (B white skull) | A in dove hits B back | Allowed, justified. A logout block, no PZ block, no skull | R-50, R-13 |
| T-14 | A and C in one party; B attacks C; A secure on | A hits B in white hand, then in dove | White hand: allowed, justified, no PZ block. Dove: still allowed while A's edge to B lives; a new unmarked target is refused | R-52, R-56 |
| T-15 | F red-skulled; A in yellow hand, secure on | A hits F | Allowed, justified, A PZ block | R-53 |
| T-16 | A in yellow hand; area covers B (unmarked), F (white skull), C (A's party); A in aggression with none of them | A casts area rune | Nobody damaged. Nothing recorded | R-17, R-55 |
| T-17 | Same as T-16, A in red fist | A casts area rune | B and F damaged, C skipped. Aggression opened with B and F. A gets white skull and PZ block because of B | R-17, R-54 |
| T-18 | A in yellow hand, secure on | A selects red fist, then yellow hand | Red fist: secure off, toggle disabled, closed-hand icon. Back in yellow hand: secure stays off, toggle enabled | R-51 |
| T-19 | E black-skulled, in yellow hand | E selects red fist; E attacks unmarked B | Both refused. B gets no yellow skull | R-45, R-54 |
| T-20 | A in red fist | A turns black (sixth kill in 24 h) | Server forces yellow hand, secure on | R-54 |

### 3. Blocking

| ID | Setup | Action | Expected | Rules |
| --- | --- | --- | --- | --- |
| T-21 | A in dove | B walks into A | B passes through. Nothing recorded | R-62 |
| T-22 | A, C in one party; B attacked C; A in white hand | B walks into A | Step refused. Edge `A -> B`, justified. No PZ block for A | R-60, R-13 |
| T-23 | F white-skulled; A in yellow hand | F walks into A | Step refused. Edge `A -> F`, justified. A PZ block | R-60, R-12 |
| T-24 | A in red fist; C is A's party member | C walks into A | C passes through | R-60 |
| T-25 | A in red fist | B holds walk key into A for 5 s | One `tryHarm` per step attempt; edge and A's white skull stay alive while B keeps trying | R-61 |
| T-26 | E black-skulled, in yellow hand | Unmarked B walks into E | B passes through | R-45, R-60 |

### 4. Fields and summons

| ID | Setup | Action | Expected | Rules |
| --- | --- | --- | --- | --- |
| T-27 | A in red fist casts fire field, then switches to dove; A and B not in aggression | B steps on field | B damaged (field keeps red fist). Aggression opened, unjustified: A white skull, PZ block | R-17, R-65 |
| T-28 | A and B already fighting (edge `B -> A`); A in dove casts fire field | B steps on field | B damaged. Edge `A -> B` added, justified | R-17, R-66 |
| T-29 | A (secure off) hits unmarked B directly, then casts a field; A disconnects while logout-blocked | B dies on the field within 60 s of A's last hit | Unjustified kill charged to A. B sees orange on A | R-66, R-85 |
| T-30 | A casts a field rune, no one in range | — | In red fist: A PZ block 60 s. In any other mode: no PZ block | R-14 |
| T-31 | A in white hand, secure off, summons a creature; A and B not in aggression | Summon stands next to B | Summon ignores B. After A hits B directly, the summon attacks B and its hits refresh `A -> B` | R-17, R-68 |
| T-32 | A has a summon; B secure off | B attacks A's summon directly | Edge `B -> A`. B white skull | R-69 |

### 5. Yellow, orange, red and black skulls

| ID | Setup | Action | Expected | Rules |
| --- | --- | --- | --- | --- |
| T-33 | A in red fist | A kills unmarked B | A: one unjustified share, white skull and logout/PZ block 15 min. B sees orange on A for 7 days | R-15, R-31, R-85 |
| T-34 | After T-33, A's white skull has ended | B, in yellow hand, attacks A | Allowed. B: yellow skull visible to A, PZ block, no white skull | R-37 |
| T-35 | After T-34 | A hits B back | Justified. No skull change for A | R-30 |
| T-36 | After T-34 | B kills A | Justified. A's orange (to B) removed. B gets no share | R-33, R-37 |
| T-37 | A killed B twice (two orange records) | B kills A once | Orange stays: one record left | R-33 |
| T-38 | One orange record | 7 days pass | Orange gone | R-33 |
| T-39 | A has 2 unjustified kills in 24 h | A kills a third unmarked player | Red skull, 30 days | R-84 |
| T-40 | A red, 5 kills in 24 h | A kills a sixth | Black skull, 45 days | R-84 |
| T-41 | A red, all blessings | A dies | All items dropped. Normal respawn HP | R-47, R-86 |
| T-42 | E black | E dies | All items dropped. Temple, 40 HP, 0 mana | R-47 |
| T-43 | E black, F in yellow hand | F hits E for a 100 PvE-equivalent hit | E takes 100 (not 50) | R-46, R-80 |
| T-44 | A red; red timer ends while A also has an active white skull | — | Skull shows white | R-40 |

### 6. Kill shares, assists, friendly fire, war

| ID | Setup | Action | Expected | Rules |
| --- | --- | --- | --- | --- |
| T-45 | A and D in red fist attack unmarked B; A deals 70%, D 30% | B dies | A share 0.7, D 0.3. B sees orange on both | R-83, R-85 |
| T-46 | Seven red-fist attackers kill unmarked B | B dies | Total shares across all seven = 5; top five by damage hold most of it | R-83 |
| T-47 | D, in A's party, joins A's fight and heals A; A kills unmarked B within 5 min | B dies | D gets an assist share at 0.5 weight | R-73, R-83 |
| T-48 | F, in B's party, joins B's fight and heals B (the victim) during T-45 | B dies | F gets no share | R-73 |
| T-49 | A, C in one party, both fighting B; A in red fist | A's area rune hits C and B | C damaged. No edge, skull or PZ block from C | R-75 |
| T-50 | A's guild at war with F's guild; A in white hand, then dove | A attacks F; F dies | White hand: justified, no skull, no share on kill. Dove: refused | R-77 |

### 7. Timers and state

| ID | Setup | Action | Expected | Rules |
| --- | --- | --- | --- | --- |
| T-51 | A logged in 5 s ago | A attacks B; separately B attacks A | A's attack refused. A can hit B back at once after B's attack | R-10 |
| T-52 | A logout-blocked | A logs out; A walks onto a PZ tile | Both refused | R-11, R-12 |
| T-53 | A–B fight; E, in A's party, stands near | E pushes B | Refused until E joins | R-21 |
| T-54 | Chain: A hits B, B hits C, C stops | 60 s after C's last edge | A–B situation stays; C leaves; C's frames gone | R-04, R-20 |
| T-55 | B in aggression with A | B dies | All edges of B removed. A's frame on B and any yellow for B gone. A's white skull continues on its own timer | R-87 |

### 8. Secure mode, opening aggression and frames

| ID | Setup | Action | Expected | Rules |
| --- | --- | --- | --- | --- |
| T-56 | A in white hand, secure off; B unmarked | A attacks B directly | Allowed. Edge `A -> B`, unjustified. A white skull, PZ block. A and B yellow-framed | R-16, R-56 |
| T-57 | A in white hand, secure on | A attacks B directly | Refused with the secure-mode message. Nothing recorded | R-56 |
| T-58 | A secure off; A and B not in aggression | A casts area rune over B | B not damaged. No edge, frame or skull | R-17 |
| T-59 | After T-56 | A casts the same area rune | B damaged. Edge `A -> B` refreshed | R-17 |
| T-60 | A secure off; B and E in the area; only A–B in aggression | A casts area rune | B damaged, E skipped | R-17, R-55 |
| T-61 | B hit A (edge `B -> A` only); A in dove, secure on | A casts area rune over B | B damaged: the pair is open. Justified | R-17 |
| T-62 | B hits A once (edge `B -> A` only); C in A's party, D in B's party, E unrelated | — | A and B see yellow on self and each other. C sees orange on B. D sees orange on A. E sees brown on both | R-23 |
| T-63 | A hits B; 40 s later B hits A; then no one acts | 60 s after A's last hit | Frames stay on both (edge `B -> A` still live). They go 60 s after B's hit | R-20, R-23 |
| T-64 | A in red fist | A tries to turn secure on | Refused, toggle disabled | R-51 |
| T-65 | A leaves red fist for white hand | A attacks unmarked B directly | Allowed: secure stayed off. A white skull | R-51, R-56 |
| T-66 | E black-skulled, secure off | E attacks unmarked B directly | Refused | R-45 |
| T-67 | A in red fist; B and E unmarked in the area, not in aggression with A | A casts area rune | B and E damaged. Edges A -> B and A -> E, unjustified. A white skull, PZ block. A, B, E yellow-framed | R-17, R-54 |
| T-68 | Same as T-67, but A in white hand with secure off | A casts area rune | Nobody damaged. Nothing recorded. A keeps no skull | R-17, R-56 |
| T-69 | A summons a creature in red fist, then switches to dove; B unmarked, not in aggression | Summon stands next to B | Summon attacks B (keeps red fist). Edge A -> B opened, unjustified. A white skull | R-17, R-68 |

## Sources

- [Tibia manual, Combat section](https://www.tibia.com/gameguides/?subtopic=manual&section=combat): skulls, durations, thresholds, blocks, frames, join aggression, world types
- [TibiaWiki, Combat Controls](https://tibia.fandom.com/wiki/Combat_Controls): secure mode and expert mode targets
- [TibiaQA, expert PvP settings](https://www.tibiaqa.com/25141/how-does-the-expert-pvp-settings-work): PZ block per mode, field and summon mode persistence
- [TibiaQA, frame colours](https://www.tibiaqa.com/19987/what-does-each-colour-frame-around-my-character-stand-for): yellow, orange, brown frames
