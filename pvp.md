# PvP rules: current behaviour

How PvP works on the current build: Open PvP world (`worldType = "expert-pvp"`), `pvpSupportRule = "same-side"`. Checked against the code, not only SPEC.md. The last section lists the places where the build may not match what you expect.

---

## 1. Basic terms

| Term | Meaning |
|---|---|
| **Edge (A → B)** | A record that A did something harmful to B: hit, block, debuff, join, or choosing B as target. It lasts **60 s after A's last harmful action on B**. Each direction has its own timer. |
| **In aggression** | The player has at least one live edge, given or received. |
| **Fight (situation)** | All players connected by live edges. A–B plus B–C is one fight with A, B and C. |
| **Pair opened** | A and B have a live edge in either direction. |
| **Marked** | Has a skull everyone sees: white, red or black. |
| **Justified attack** | Gives no white skull and no unjustified points (see section 2). |
| **Logout block** | Can't log out. 60 s after the last harmful action given or received. |
| **PZ block** | Can't enter a protection zone, including by teleport, boat or door. 60 s, but only some players get it (see section 4). |

**Who PvP never touches:**

- **Staff**: no edges, never blocked, never blocking.
- **Players under level 7**: can't be attacked; fields don't hurt them; walls and bodies don't block them.
- **Players in a PZ**: nothing harmful works from a PZ or into a PZ.
- **Players in their first 10 s after login**: they can't attack, except to hit back at someone who attacked them.
- **PvP arenas**: everything hits, everything blocks, and nothing is recorded.

---

## 2. Justified or unjustified

An attack by A on B is **justified** only if at least one of these is true:

1. B is marked (white, red or black skull).
2. B attacked A in the last 60 s (B has a live edge to A), **and A didn't start it**. If A attacked B first and B hit back, A's further attacks on B stay unjustified as long as A keeps attacking B. Only if A stops for 60 s while B keeps attacking can A then defend justifiably.
3. B killed A unjustified in the last 7 days (A holds revenge; B shows orange to A).
4. A's and B's guilds are at war.
5. B attacked A's **party or guild member**, or a player A joined, **while that player was unmarked**. Defending a skulled friend from an unmarked player is unjustified.

Anything else is **unjustified**: A gets a **white skull** and a PZ block, and a kill counts as unjustified.

---

## 3. Fight modes: whom each mode may attack or block

Go through the rows top to bottom; the first row that matches decides.

| Who B is, from A's view | Dove | White hand | Yellow hand | Red fist |
|---|---|---|---|---|
| A's party or guild member | No | No | No | No |
| B attacked A (live edge B → A) | Yes | Yes | Yes | Yes |
| B attacked A's party or guild member | No | Yes | Yes | Yes |
| B is marked, or B killed A (orange) | No | No | Yes | Yes |
| Guild war enemy | No | Yes | Yes | Yes |
| Anyone else (unmarked, peaceful) | No | No | No | **Yes, gives a white skull** |

This table decides **body blocking, wall blocking and, while secure is on, direct attacks.**

### Modes only open a fight (R-60b)

The mode decides only whether something may **start** a fight with a new player. **Once a player is in an open fight with someone** (a live edge either way, however it started: hit, target, block, wall, join, heal-join), the mode stops mattering between those two:

- Their **body blocks** that opponent, dove included.
- **All their walls block** that opponent, whatever mode each wall was cast in.
- **All their fields, bombs and summons hurt** that opponent, whatever mode they were created in.
- Their **direct attacks continue** even with secure on.

Players outside that fight are still judged by the mode.

### Secure mode

- **Secure on**: a direct attack (melee, distance, single-target spell or rune, single-target debuff) needs **both**:
  - it is justified, and
  - the table above says Yes.

  Otherwise the server answers "Turn secure mode off if you really want to attack unmarked players."

  **Exception:** if A already has an open edge to B, A may keep attacking B. A fight started with secure off continues after secure is turned back on or after a switch to a stricter mode, dove included, until A's edge expires.
- **Secure off**: A may attack **directly** anyone outside A's party and guild, in any mode. If the attack is unjustified, A gets a white skull and a PZ block.
- **Secure off never lets area attacks, fields or summons hit new players.** Only red fist does that.
- **Red fist forces secure off**, and the switch is locked. Leaving red fist keeps secure off until the player turns it on.
- **Black skull**: can't pick red fist; can't attack, block or area-hit unmarked players. A player who turns black while in red fist is moved to yellow hand with secure on.

---

## 4. PZ block: who gets it

An attacker gets a 60 s PZ block for any harmful action **except** in these cases:

- **Self-defence**: the victim already attacked them.
- **Defending a party or guild member**: the victim attacked their party or guild member. This counts in white hand, yellow hand and red fist, but **not in dove**.
- **A field or bomb cast outside red fist**: never gives a PZ block, whoever it hits.
- **Joining by healing** gives no PZ block by itself (see section 9).

What this means per mode:

- **Dove and white hand**: fighting back or defending gives only a logout block.
- **Yellow hand**: attacking a skulled player who didn't attack you or your party or guild gives a PZ block, even though it is justified.
- **Red fist**: same as yellow hand. In addition, a field cast in red fist gives a PZ block **as soon as it is cast**, even if it hits nobody.
- **Victim**: only a logout block, never a PZ block from being attacked.
- **Unjustified killer**: 15 min logout block, PZ block and white skull.

**A white skull always comes with a PZ block** (R-31). While a player has a white skull they can't enter a PZ, whatever the exceptions above say. The skull and the PZ block end together, when the logout block ends: 60 s after the player's last action in the fight, given or received. Example: A attacks unmarked B and gets a white skull. B hits back, and A keeps hitting B (now self-defence). A stays white-skulled **and** PZ-blocked until 60 s after the fight stops.

---

## 5. Attacks one by one

| Action | Can it start a fight? | Who it hits |
|---|---|---|
| **Choosing a target** (battle list or click) | **Yes**, at once, from any distance, with no damage. The edge stays fresh while the target stays chosen. | Follows secure mode and the table |
| **Melee / distance hit** | Yes (direct) | Same |
| **Single-target spell or rune** | Yes (direct) | Same |
| **Single-target debuff** (paralyse, slow, mana drain…) | Yes, judged like a direct attack | Same; also counts as **harm** for kill shares |
| **Chain spell** | First target: direct, if it is your chosen target. Every jump after that: area rules | |
| **Area spell, area rune, wave, area debuff** | **Only in red fist** | **Red fist**: everyone outside party and guild, opening a fight with each (unjustified on unmarked players → white skull and PZ block). **Every other mode, secure off included**: only players you **already** have an open pair with. Everyone else is skipped: no damage and nothing recorded. |
| **Area hitting your own party or guild member** | — | Only if you and that member share a live opponent (friendly fire): damage applies, nothing is recorded. Otherwise skipped. |

**Damage:**

- A player hitting a player does **50%** of normal damage, and **100%** against a black skull.
- Wheel of Destiny bonuses apply only to the player's own direct hits. **Fields, bombs, damage over time (burning, poison, energy) and summons never get Wheel bonuses.**
- A player's own field hurts them at 100%.

**Area delay** (players **and** monsters):

- After leaving a PZ, changing floor (stairs, ladder, hole, rope) or being teleported, **area spells, area runes and chain spells are blocked for 1 s.**
- Melee and single-target spells and runes work at once.

---

## 6. Fields and bombs (fire, poison, energy)

A field remembers the **owner's mode at the moment it was cast**. Changing mode afterwards doesn't affect it.

| Field cast in | Hits | Starts a fight? | PZ block |
|---|---|---|---|
| **Red fist** | Everyone outside party and guild who steps on it or stands in it | **Yes**: opens an edge, unjustified on unmarked players (white skull) | **Yes, when cast**, even if it hits nobody; normal PZ rules on hits |
| **Dove / white / yellow** | Only players already in an open pair with the owner | No | **Never**; its hits give only a logout block |

- **Your own field or bomb hurts you**, on every world type, at 100%. It records nothing: no edge, skull or block.
- **A new field hits players already standing on its tiles**, the caster included, as if they had just stepped on it.
- Damage-over-time ticks (burning and so on) are not judged again. The hit that applied them was judged. Their damage still counts toward kill shares.
- The field keeps working if the owner logs out, and can still cause an unjustified kill. **If the owner dies, all their fields, bombs and walls disappear** (R-87a).
- **How the field looks, per viewer:**
  - Monster or map fields, and your own fields: always active.
  - Another player's red-fist field: active only once you're already in a fight with the owner. Before that it **looks harmless but still hurts you**.
  - A field cast in another mode: active if it would hurt you.
  - An ally's field that would hurt you as friendly fire: active.
  - Staff and players under level 7: every player-made field looks harmless.

---

## 7. Walls (magic wall, wild growth)

**A wall blocks exactly whom its owner's body would block** (section 8), using the owner's mode **when the wall was cast**.

| Wall owner's mode when cast | Wall blocks |
|---|---|
| Dove | **Only the owner**, plus the owner's opponents in an open fight (see below) |
| White hand | Players who attacked the owner or the owner's party or guild |
| Yellow hand | Same as white hand, plus every skulled player |
| Red fist | Everyone except the owner's party and guild |

- **The table is only for players the owner isn't fighting yet.** Once the owner and a player have an open fight, **every wall of the owner blocks that player, whatever mode it was cast in** (R-60b).
- **The owner is always blocked by their own wall.**
- Party and guild members are never blocked by each other's walls.
- **Walking into a wall that blocks you is the same as the owner body-blocking you.** It opens or refreshes the edge owner → walker. It gives the **same** PZ block and white skull as a body block, not the softer field rules.
- In a PvP arena a wall blocks everyone. Staff and players under level 7 are never blocked.
- **Look:**
  - Your own walls and monster or map walls: always active.
  - Another player's wall: active only if it would block you **and** you're already in an open pair with the owner. Otherwise it looks open, but it still blocks you and opens the fight. After that it shows as active.
- Monster walls are not PvP and always block.

### Standing on, stacking and items under magic walls (R-88)

- **A player standing on a magic wall can be attacked** (melee, distance, runes, area spells) if the usual rules allow the attack. This also applies to monsters, both as attackers and as targets.
- **You can cast a magic wall on top of other players' magic walls**, as long as none of them is yours. The new wall goes on top, and each wall disappears on its own time. If one of the walls on the tile is yours, you get "There is not enough room". Wild growth doesn't stack.
- **You can throw items onto a magic wall.** They go under the wall, so nobody can pick them up from the map while the wall stands.
- **You can take an item from under a magic wall only through Browse Field**, and only when you are first on the stack of your own tile, with no one standing under you.
- When the owner dies, rune walls disappear too (this was missed before: R-87a now covers the magic wall and wild growth runes).

### Cutting wild growth (R-89)

Wild growth can be cut with a machete, including the rune's wild growth, which couldn't be cut before.

- **Your own wild growth**, and map or monster wild growth: you can always cut it. Nothing is recorded.
- **Another player's wild growth**: cutting it counts as **attacking its owner**, without damage.
  - Allowed if you and the owner **already fight each other**, in any mode and with secure on.
  - Otherwise allowed if your mode and secure switch let you attack the owner, the same as hitting them. This **opens the fight**: your edge to the owner, with a white skull and PZ block if the attack is unjustified.
  - Otherwise refused with "Turn secure mode off if you really want to attack unmarked players." or "You may not attack this player.", and nothing happens.
- The owner's party and guild members can't cut it. The owner doesn't need to be online.
- Cutting alone gives no part in a kill, like choosing a target.

---

## 8. Body blocking (walking into a player)

Two rules, and either one is enough to stop the step. Walls follow the same two rules for their owner (section 7).

**Rule 1 (R-59): opponents block each other.** If M and P fight **each other** (either one attacked, blocked, targeted or joined against the other in the last 60 s), neither can walk through the other, in any mode. Nothing new is recorded beyond refreshing the existing edge.

Being in a fight is **not** enough. Players on the same side of a fight, and players from separate fights, walk through each other.

| Situation (A attacked B; A is white-skulled and PZ-blocked) | Can't walk through each other | Walk through each other |
|---|---|---|
| A attacked B | A and B | C and D, with A and with B |
| A attacked B, C attacked A | A and B, A and C | B and C |
| A attacked B and C | A and B, A and C | B and C |
| A attacked B, C and D attacked A | A and B, A and C, A and D | B, C and D among themselves |
| A attacked B, C attacked D (two separate fights) | A and B, C and D | A or B with C or D |

The table assumes nobody's mode blocks strangers. Rule 2 can add more blocking on top.

**Rule 2 (R-60): the blocker's mode may block a stranger and open a fight.** P stands still and M walks into P, and they don't fight each other yet.

| P's mode | P blocks M when M… | What M gets | What P gets |
|---|---|---|---|
| Dove | never (only Rule 1) | walks through | nothing |
| White hand | attacked P or P's party or guild | step refused | edge P → M, justified, **no PZ** |
| Yellow hand | the above, **or is skulled** | step refused | edge P → M, justified; **PZ block unless M attacked P or P's party or guild** |
| Red fist | is anyone outside P's party and guild | step refused | edge P → M; if M is unmarked: **white skull and PZ block for P** |

- Each refused step attempt counts again. Holding the walk key keeps P's edge, and P's white skull, alive.
- A black-skulled P can't block an unmarked M; M walks through.
- M's own mode doesn't matter.

**Where neither rule applies:** in PZs, no-PvP zones and below level 7, players walk through each other as in normal Tibia. Staff always walk through. Party and guild members never block each other.

**Example** (A is white-skulled and attacking B; C is in yellow hand):

- A walks into C or C's wall: refused (Rule 2, C's mode blocks skulled players). C's edge to A opens; C joins the fight against A; C gets a PZ block, because A didn't attack C or C's party or guild. From now on C also blocks A by Rule 1.
- B walks into C, or C walks into B: they pass. They aren't fighting each other, and B isn't skulled.
- B walks into C's wall: passes, for the same reason.

---

## 9. Healing and support

This covers healing, buffs, haste, condition removal and mana transfer. Area heals check each player separately and skip those the caster may not help.

**Always allowed, records nothing:**

- Healing yourself.
- Healing a player who is **not in aggression**.
- Healing a player **you are fighting**: you have an edge with them in either direction.

**Allowed in every mode, dove included, if you're already on their side:**

- You attack one of their opponents, or you joined their fight.

**Otherwise your mode decides:**

| Healer's mode | May heal | Result |
|---|---|---|
| **Dove** | Nobody in someone else's fight | "You are not part of this fight." |
| **White hand** | An **unmarked party or guild member who is in a fight** (has a frame), even before any damage | Support only; joins no fight |
| **Yellow hand** | (a) **Any skulled player**: support only. (b) An **unmarked party or guild member who is being attacked**, even before any damage: the healer **joins the fight** | Join: edge healer → each attacker that the healer may attack **justifiably**. Those attackers see the healer with a yellow skull. No white skull for the healer. |
| **Red fist** | **Anyone** | Like yellow hand (b) for an unmarked party or guild member under attack; support only for everyone else |

**Costs of a successful heal on someone in a fight** (support or join):

- 60 s logout block.
- Yellow frame on the healer for everyone in that fight.
- **PZ block for the healer only if the healed player is PZ-blocked**, which means healing an aggressor. Healing a defender who has no PZ block never gives one.
- **Assist share**: if the healed player gets an unjustified kill within 5 min, the healer gets 0.5 of a share. Healing the victim never counts.

---

## 10. Joining a fight

There are four ways to enter a fight with a new player:

1. **Direct attack or choosing a target**: any mode with secure off; with secure on, per the table.
2. **Blocking**: body or wall, per the table.
3. **Red fist area, field or summon harm.**
4. **Joining a party or guild member's fight**, either from the menu or by healing.

### Join Aggression (menu, packet 0x8E)

- **Only on a member of your party or guild who is in a fight.** Nobody else's fight can be joined.
- You get an edge to **every** opponent of that player, as if you had attacked each one.
- **All or nothing**: refused if even one of them isn't allowed.
- Also refused if you stand in a PZ, already have an edge with that player, or any of their opponents is protected (PZ, level).

| Your setting | You can join against |
|---|---|
| **Secure on**: every resulting attack must be justified and allowed | **Dove**: only players who attacked you. **White hand**: players who attacked your party or guild (no PZ). **Yellow hand**: also skulled players (PZ unless they attacked your party or guild first). **Red fist**: secure is always off, see below. |
| **Secure off** | Everyone outside your party and guild. Unjustified edges give a white skull and PZ block. |

- A join gives a logout block, plus the normal PZ and white skull rules for each edge.
- ⚠️ **The client has never shown the "Join Aggression" option.** The server handles the packet, but the client's own condition for showing the option is unknown. Joining by healing works without it.

### Joining by healing

See section 9: yellow hand and red fist, unmarked party or guild member under attack. It joins only against the attackers you may justly attack. No white skull, and no PZ unless the healed player is PZ-blocked.

---

## 11. Summons

- A summon remembers the owner's **mode when it was summoned**.
- **Red fist summon**: attacks anyone outside the owner's party and guild, and opens fights for the owner.
- **Other modes**: attacks only players the owner already has an open pair with.
- A summon's hits count as the owner's harm: they refresh the owner's edges and blocks, but they are not direct attacks.
- Summon damage gets **no Wheel bonus**, and is 50% against players.
- **Attacking a player's summon or familiar is attacking its owner**: you get an edge to the owner, with the same secure and table rules. You can attack them exactly when you could attack the owner, and once you fight the owner, you can attack their summons and familiar too, even with secure on.
- Summons and familiars of your party or guild members can't be attacked.
- **You can always attack your own summon** (utevo res), in any mode and with secure on: directly, with area spells or with fields. Nothing is recorded.
- **You can never hurt your own familiar**, by any means.

---

## 12. Pushing

- You **can't push a player who is in a fight unless you're part of that same fight** (connected by edges).
- Players who aren't fighting can be pushed normally.
- Staff can always push.
- If frames are off for the world, the restriction is off too.

---

## 13. Frames (what each viewer sees)

| Frame | You see it on T when |
|---|---|
| **Yellow** | T is you and you're in a fight; or you and T have an edge, either direction; or T is helping in your fight (60 s after their last heal) |
| **Orange** | T fights a member of your party or guild, and has no edge with you |
| **Brown** | T is in a fight you're not part of |
| none | T is not in a fight, or is in your fight with no edge to you |

Frames show **both** sides of a fight from the first action, whoever started it. They disappear when the last edge expires. They are visual only; no rule reads them.

---

## 14. Skulls

| Skull | Seen by | When | Ends |
|---|---|---|---|
| **White** | everyone | an unjustified harmful action | When the logout block ends (60 s after the last fight action, given or received). 15 min after an unjustified kill. **Always comes with a PZ block for the same time.** |
| **Yellow** | only the marked player M | an unmarked T attacks M while M is marked, or while T has revenge on M; also when a healer joins against M | when T's edge to M expires (60 s) |
| **Orange** | the victim, and the killer about themself | unjustified kill | 7 days per kill, or when the victim kills the killer (removes the oldest) |
| **Red** | everyone | 3 per day / 5 per week / 10 per month unjustified kills | 30 days, restarted by each new point |
| **Black** | everyone | while red: 6 / 10 / 20 | 45 days; full drop; respawn with 40 HP and 0 mana; takes 100% PvP damage |
| **Green** | party members, and guild members during a war | membership | — |

---

## 15. When a fight ends

- **Each edge expires 60 s after the last harmful action in that direction.** This includes a target that stays chosen, a refused step into a blocker or wall, field and summon hits, and a join.
- When the last edge of a player expires:
  - frames go;
  - yellow skulls go;
  - the white skull ends with the logout block;
  - the PZ block ends on its own timer.
- If a middle player drops out, the fight splits into two.
- **Death** removes all of the dead player's edges at once. A white skull, logout block and PZ block on the dead player end; red, black and orange skulls stay.
- **Death also ends everything the player left behind** (R-87a):
  - all their walls, fields and bombs on the map, and those of their summons, disappear;
  - all their summons disappear;
  - their part in other players' deaths is dropped: if their team kills someone they hit or blocked before dying, they get no share, no skull and no block.

  So a respawned player can only get a skull or PZ block again by something new they do after respawning, for example blocking in red fist or healing a PZ-blocked teammate.
- Damage over time they put on enemies keeps ticking, but counts for nobody.
- Changing mode or secure doesn't end a fight. Skulls and blocks already earned stay.

---

## 16. Unjustified kills

At death, the server looks back over **the last 5 minutes**. A player is charged if **all** of these are true:

1. They had an edge into the victim in that window.
2. They **actually took part**:
   - dealt damage; or
   - blocked the victim (body or wall); or
   - debuffed the victim (paralyse or another harmful condition); or
   - healed or helped one of the killers.
3. **At least one** of their actions on the victim in that window was unjustified. An edge that was unjustified stays unjustified even if the victim fights back later.
4. They are not at guild war with the victim.
5. They didn't die themselves after taking part (R-87a).

**Not a part in the kill:**

- Only choosing the victim as target from a distance.
- Only joining.
- Healing the victim.

**Shares:**

- Up to 5 damage dealers split **one kill** by damage.
- With more than 5, they split **5 kills**, nobody above one full share.
- Each assistant without damage adds 0.5.
- The total for one death is capped at 5.

Each charged player gets an orange skull toward the victim for 7 days. Damage dealers also get the 15 min white skull, logout block and PZ block.

---

## 17. Monsters

Monsters are **not** part of PvP: no edges, skulls or frames.

- **The 1 s area delay applies to monsters too.**
- Monster fields and walls always look active, and hurt or block everyone.
- Monster attacks on players are not limited by any of these rules.
- A summon owned by a player is treated as its owner (section 11).

---

## Things that may not match what you expect

1. ~~Dove walls block nobody except their owner.~~ Fixed: inside an open fight, every wall blocks the owner's opponent, whatever mode it was cast in (R-60b).
2. **A party or guild member can't push their own fighting teammate** until they join the fight. The rule is "only from the same fight", so it applies to allies too.
3. ~~R-59: any two fighters block each other.~~ Fixed: only opponents block each other; same-side fighters and separate fights pass (section 8).
4. **Healing your own opponent** is allowed in both directions: the attacker may heal the victim, and the victim may heal the attacker.
5. ~~White hand can't heal a teammate if the attacker has only targeted them.~~ Changed: being in a fight (having a frame) is enough; no damage, debuff or block is needed (R-70a). A teammate with a skull still needs yellow hand or red fist.
6. **Joining by healing never gives the healer a white skull.** It skips attackers it couldn't justly attack, and doesn't refuse the heal.
7. **The Join Aggression menu option never shows** in the client. The server side works.
