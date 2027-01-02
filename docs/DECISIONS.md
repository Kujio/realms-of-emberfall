# Decisions Log

Record significant decisions here, newest first.

Format: `## YYYY-MM-DD — Title` followed by **Decision**, **Rationale**, **Alternatives considered**.

## 2026-11-26 — Arrows used up, recipe books, crafting quests, timed combines, the target reticle (Phase 16, protocol v20, schema v12)

**Decision:**
1. **Every archery shot uses an arrow.** An archery ability needs a bow in the ranged slot and arrows
   that fit it (an ammo item whose `weapon` is the bow's type) in the ammo slot; it uses one when it
   fires (`check_ammo` / `spend_ammo` in `game/items.cpp`, pure). The pack warns at ten left and at the
   last. Rangers start with 40 rough arrows, fletchers make them in bundles of 20, and vendors sell them.
2. **Recipe books by band.** Recipes trivial at 50 or less are known from the start; above that, a book
   per tradeskill and band of 50 teaches them (volumes II-VI, 30 books). Reading a book spends it and
   keeps the knowledge: the books read are saved per character (schema v12, `characters.books`) and sent
   in `CraftSkills.books`. A recipe names its book; the server refuses a combine of an unlearned recipe
   and says which book teaches it. Volume II is sold by every city supplier; volume III is the reward
   of each tradeskill's quest chain and a rare drop at levels 15-29; IV-VI drop from monsters of matching
   level, more often from named ones and bosses (their own loot pool, so the essences keep their odds).
3. **Crafting quests count combines.** A new quest step type, `craft`, counts successful combines of a
   recipe, so the item cannot simply be bought. Each tradeskill has a two-quest chain at a city's
   crafting yard: make something from the first band (reward: volume II), then something from the
   second (reward: volume III). Three master artisans stand in the middle of the yards: Corwin Hale in
   Emberhold (smithing, cooking), Ysolde Fernbrook in Thornwood (tailoring, fletching) and Dunmar
   Flintgrip in Cragmouth (brewing, jewelcraft).
4. **A combine takes time.** `rules.combine_seconds` (now 2.5) is how long one combine works; the server
   sends `CraftStarted` and lands the combine after it, unless the crafter moves more than half a metre,
   enters a fight, casts, sits, is stunned, mesmerized or feared, dies or steps away from the station
   (`CraftResult` refused, nothing used). Any ability, spell, item effect or song that fires stops it
   too. Nobody starts a combine in a fight or while singing (a song's pulses would land mid-work). The pack is checked again
   when the work ends. The old pause between combines is gone: the work itself is the pace.
5. **The target reticle.** A ring on the ground under the current target, with four marks turning around
   it, coloured by what it is: a monster's con colour, green for players, gold for NPCs, grey for corpses.
   One reticle follows the target every frame.
6. **Name tags scale with distance:** natural size at 14 m, down to 40 % up close and up to 150 % far off.
7. **Protocol v20:** `CraftStarted` (recipe, request, work_ms) and `CraftSkills.books`.

**Rationale:** Arrows that run out make fletching and the arrow vendors matter, as the classic game
did. Books give the later recipes a goal (a quest, a vendor, a lucky drop) without a hard gate on the
basics, and a band of 50 keeps the number of books small enough to remember. Counting combines rather
than items is the only way a crafting quest can tell making from buying. A combine with a duration that
movement and fights interrupt makes crafting a thing you stop to do, and stands in for the old pause.
The reticle answers the commonest question in a crowd (which one is my target) at a glance.

**Alternatives considered:** a recipe per book (657 books, too many); learning recipes by skill alone
(no goal); a "deliver the item" quest (buyable); a progress bar only on the client (the server would not
know); a highlight shader on the target (heavier, and harder to read against every biome).

## 2026-11-25 — Raid lockouts and raid-only dungeons, the main assist and marks, mob support, running in fear (Phase 15, protocol v19, schema v11)

**Decision:**
1. **Lockouts are on a raid boss's treasure.** Sharing the kill of a boss in a raid dungeon (a zone with
   `"raid": true`) locks a raider out of that boss's treasure for `social.raid.lockout_hours` (20, at
   most 336) of real time (unix seconds, so it lapses offline). At a later kill a locked raider still
   fights and earns experience, quest and faction credit, but the coin and items go only to those at
   the kill who were not locked out; with nobody left, the boss drops nothing. A running lockout is
   never extended. A raid boss that dies with nobody at its kill drops nothing. Lockouts are per boss
   (its mob id), saved with the character as JSON (schema v11, `characters.lockouts`). Named rares and
   trash never lock anyone out.
2. **Only a raid enters a raid dungeon,** checked at its zone lines (said again every three seconds
   while someone stands on the line). Logging in inside, a raid disbanding inside, and a game master's
   teleport are not checked: nobody is thrown out of a dungeon they are already in. No binder may
   stand in a raid dungeon (validated), so a bind is never a way back in.
3. **The main assist** is named by the raid leader from the raid (`/raidassist`), saved with it
   (`raids.main_assist`) and dropped when they leave the raid. `/assist` with no name and no player
   targeted follows the main assist (in the same zone).
4. **Three target marks**, set by the raid leader or the main assist on a living monster (not a pet) in
   their zone; a monster carries one mark at a time. They are not saved (they name entities) and reach
   only the raiders in that zone (`RaidState.marks`). The client draws the mark's sign and number above
   the name, in the mark's colour. A zone that unloads drops its marks, because a reloaded zone numbers
   its entities from 1 again and an old mark would land on a stranger. The raid window's Assist button
   sends `/assist <main assist>`, because a bare `/assist` follows a targeted player first.
5. **Feared players run, steered by the server.** The heading points away from the fear's caster (mob
   fears now record their caster), is aimed again every two seconds, and turns aside when blocked: up
   to eight headings round, each probed with ten real movement steps so a thin wall is never jumped.
   The run takes one step every tick, whether or not an input arrived (so withholding input cannot
   stop it) and however many arrived (a burst moves them no faster); inputs are only acknowledged.
   The client steers the same way from `PlayerStats.flee_yaw`, so prediction agrees except for a
   moment at each turn. A feared player never takes a zone line. Root, stun and mesmerize still hold
   them in place. A hidden player who is not sneaking stops hiding as soon as the run moves them.
6. **Mob support specials** (`"type": "support"`, with `every`, `range`, `below` and `message`) cast a
   friendly mob spell (`"target": "friendly"`: heal, heal over time or buff) on the caster or a mob of
   its faction fighting within range and sight, never a pet or charmed mob. A heal goes to the most hurt
   ally under `below` of its health; a buff to the first who lacks it, the caster first. An ally already
   carrying the spell is skipped, and with nobody in need the special looks again a second later.
   Mob healing never changes the players' threat. Generated in `tools/gen_mobs.py`: cultists mend,
   mirefolk tidecallers renew, skulk warlords chant, High Priest Vaurn mends.
7. **Protocol v19:** `RaidState.main_assist`, `RaidState.marks` (`RaidMark`: slot, entity), and
   `PlayerStats.flee_yaw`.
8. **Gentler starts.** Each starter zone (levels from 1) places its first five camps 60-150 m from its
   first entry at levels 1, 1, 2, 2 and 3 (`STARTER_CAMP_LEVELS` in `gen_world.py`), and has 18 camps
   instead of 14 so the rest of its band keeps its density. Five low tiers join existing families
   (field rat, spiderling, hill rook, burrow beetle, wild piglet), one or two per starter biome; the
   spiderling's venom waits for level 5. For a camp of level 3 or less the mob picked is within one
   level (two above that).

**Rationale:** Zones are single shared instances, so a lockout cannot keep a raid out of a dungeon; it
can spread a boss's treasure (bosses return every two hours) across more raids, and twenty hours is a
little under a day of play. Keeping experience and credit for the locked lets them help friends. A raid
is the unit the raid dungeons are built for, and the zone line is the one door every raid passes. A
server-steered fear keeps fear authoritative (a client cannot simply stand still), and sending the
heading lets the client predict it rather than be corrected every tick. Support specials reuse the mob
spell engine, so healers and chanters are content, not code.

**Alternatives considered:** Locking raiders out of the dungeon itself (no instances to lock), or out
of the experience too (punishes helping). Requiring a minimum raid size (a raid already needs two
groups). Throwing people out of a raid dungeon when their raid disbands. Letting the client run the
fear (it could ignore it). Correcting a feared player every tick without telling the client the way.
Mob heals that make players' threat rise, as healers' do (the mob is not on the players' threat lists).

## 2026-11-25 — Raids: whole groups joined together, shared kills, master loot (Phase 14, protocol v18, schema v10)

**Decision:**
1. **A raid is made of whole groups.** Up to `social.raid.max_groups` (12) groups, 72 players. A player
   is in a raid only through their group, so joining a group in a raid joins the raid and leaving it
   leaves the raid. Raid membership is never stored per player. The rules are the pure
   `game/raids.cpp` (`RaidRegistry`), beside the groups, and unit-tested the same way.
2. **Invitations go between group leaders.** The raid leader (or, before there is a raid, any group
   leader) invites the leader of another group that is not in a raid; on acceptance that whole group
   joins, and a raid founded that way has the inviter as its leader. Someone who does not lead their
   group cannot be invited (their leader is). A player on their own must join a group in the raid.
   Both sides are checked again on acceptance. An invitation is for one raid and one group: it lapses
   if that raid disbands (it never founds a new one), at its deadline (even before the periodic expiry
   removes it), or as soon as the invitee stops leading the group invited or the inviter stops leading
   the raid (taking the lead back later does not revive it).
   Nobody can form a raid until the saved raids are restored at startup (a failed load is retried), so
   a new raid never takes a saved raid's id.
3. **Leaving and leading.** A group leader takes their group out (`/raidleave`); the raid leader
   removes another group (`/raidkick NAME`, naming anyone in it), hands the lead to any raider who is
   online, picks the loot rule and disbands. A raid left with one group dissolves.
4. **Kept in step with the groups.** After every group change the server reconciles the raids: a group
   that disbanded leaves its raid, and a leader who left the raid or went offline hands the lead to the
   first member online (a group leader first). While nobody is online the leader stays, so a raid kept
   across a restart keeps its leader.
5. **One party for a kill.** Everyone in the raid near the kill (`group.xp_range`):
   - shares the kill credit (a raid is one unit when the server weighs who earned the kill, as a group
     is), the experience, the coin, quest and faction credit;
   - is noticed by the monster (the group-aware threat now covers the raid).

   Group spells and songs stay with the group. The experience bonus counts at most `group.max_members`
   members, so a raid of 36 shares what a full group would earn, split 36 ways
   (`split_group_xp`'s `bonus_cap`). Raid bosses' toughness already pays for the fight.
6. **Master loot by default.** Under master loot every item on a raid kill belongs to the raid leader
   if they were at the kill (else to whoever won it). They take items or hand each one to a raider who
   was there (`LootGive`), and everyone at the kill hears where it went, an item the master keeps
   included. That matters because the raid dungeons' named items are no-trade. A master looter who
   leaves the zone or dies hands the job, and the items they still hold, to the raid's leader if they
   were at the kill and alive, else to the first living raider still there. A raider who did the most
   damage but stood too far from the kill is not in its party, and the corpse then belongs to the party.
   A raid kill with nobody from the raid at it (a damage-over-time effect finishing it after everyone
   left) drops no loot, as it pays no experience or credit; a player or group winning from afar still
   loots as before. The raid can roll need before greed instead, among every raider
   at the kill. A raid's rule replaces its groups' rules.
7. **Raid chat:** channel 11, `/rsay` (`/rs`), with its own rate limit in `social.json`.
8. **Saving:** a `raids` table and a `raid_groups` table (group id, raid, slot): schema v10, written on
   every raid change and on the DB worker like the groups. On startup the raids are restored after the
   groups. Groups that are gone are dropped; a raid left with fewer than two is forgotten. At shutdown
   the server settles the DB worker (`DbWorker::settle`: it waits for the queued jobs and runs their
   completions, again while those post more, such as a group load starting the raid load) before it
   retries the group and raid writes that failed (up to three rounds; anything still failing is
   logged), so a write that fails during the final flush is not lost.
9. **Protocol v18:**
   - `RaidState` (153) carries every raider with their group number, flattened so the generator needs no
     nested arrays. It is sent on every change and, like `GroupState`, at most once per social tick
     when a bar moved.
   - `LootGive` (152) is the master looter's hand-out.
   - `LootWindow` gains `master` and the `party` at the kill.
   - `SocialInvite.kind` 2 is a raid invitation.
10. **Client:** the raid window (Y, rebindable), the raid invitation in the existing popup, a Raid chat
    tab, and a Give menu in the loot window for the master looter.

**Rationale:** The two raid dungeons (30x health bosses, epic no-trade items) existed but no force
larger than a group could share a kill in them. Building raids from groups reuses everything groups
already do (offline grace, restore, group chat, group spells) and keeps one place where a player's
membership lives. Master loot is the only fair way to share no-trade items among dozens of people, and
the classic default. Capping the bonus keeps raids from being an experience engine.

**Alternatives considered:** raids of individual players (a second membership to keep in step with
groups, and a player could be in a group outside their raid); need before greed as the default (dozens
of rolls per kill, and no-trade items going to whoever needs them first); raid lockouts and entry
requirements for the raid dungeons (left for later: nothing in the game resets on a timer yet).

## 2026-11-24 — Tradeskills: six crafts, stations in the cities, recipes for the game's own items (Phase 13, protocol v17)

**Decision:**
1. **Six tradeskills, one station each.** Smithing (forge), tailoring (loom), cooking (oven), brewing
   (brewing vat), fletching (fletching bench) and jewelcraft (jeweler's bench). The data is
   `content/crafts.json`, written by `tools/gen_crafts.py`. Each skill runs from 0 to
   `rules.max_skill` (300) with no level cap.
2. **Stations are NPCs.** A station is an NPC of role `station` naming its station kind. So the
   server's reach, interest and window-closing code covers it unchanged, and the client targets it and
   talks to it (T) like any NPC. Each city keeps a crafting yard: the six stations and a supplier on a
   7 m ring, at a spot clear of the hub scene's walls, props, NPCs and guard posts. The yards are in
   Emberhold by the great forge, in the middle of Thornwood, and in the middle of Cragmouth. Stations
   are drawn by prop scenes (`client/zones/props/station_*.tscn`, models marked `"static": true`) and
   have no collision, because the server never knew them as obstacles.
3. **Combining.** The client sends a station and a recipe id, and the server checks everything:
   - the station is in reach and works that recipe's tradeskill;
   - every ingredient and tool is in the pack (the pack slots and their bags, never the bank or worn
     gear);
   - the result fits once the ingredients are gone;
   - the last combine was at least `combine_seconds` (1.5 s) ago.

   Then it rolls (the pure functions in `game/crafting.cpp`):
   - **Success** is `success_max` (95%) at or past the recipe's trivial, minus 1.2% per point short of
     it, never below 5%.
   - **Failure** loses each unit of material with a 75% chance. Tools are never used up.
   - **Either outcome** may raise the skill by one, until the trivial: 20% one point short of it, plus
     1% per further point, up to 60%.
4. **Recipes make the game's own items.** They cover armour of every weight and tier, every weapon
   and shield, jewellery and cloaks, food and drink, healing and mana potions, elixirs, bandages, bags
   and arrows, and one masterwork per tradeskill: 657 recipes.
   - A recipe's trivial follows its product's level: 10 + 4.8 x level, capped at 290.
   - **Masterworks** teach every tradeskill to its cap. A skill rises only below a recipe's trivial,
     and the top products stop between 250 (cooking, brewing) and 276, so each tradeskill has one
     masterwork with its trivial at max_skill (300). They are showpieces of kind `loot` (rare, 6000
     copper), made from top-tier drops and Ember Essence, with no use but their price. Giving them a
     use is left for later. The validator and a server test check that every tradeskill reaches its cap.
   - Uncommon pieces also take an Arcane Dust and rare ones an Ember Essence. Both are rare drops
     (bosses and named monsters drop them more often).
   - Refining recipes (smelting ore into bars, weaving cloth, curing hides, cutting shafts and gems)
     sit just below their tier's first products, so each tier starts with what feeds it.
   - Cooking has steps (dough, stock, glaze, crust, smoked meat) so no stretch of skill goes 60
     points without a recipe. A server test checks every tradeskill's ladder.
5. **Materials** (65 new items of kind `tradeskill`) come in four tiers, one per level band.
   - **Drops:** hides and meat from animals; ore from constructs, giants and elementals; herbs from
     plants, insects and animals; gems from humanoids; wraithsilk from high undead; heartwood from
     high plants and giants. Existing trade loot is reused where it fits: spider silk and living wood.
   - **Loot rolls:** material drops are pools appended after a table's own rolls, so the earlier dice
     are as they were, and they drop only when the table still has room. The two essences share one
     pool, because a table holds at most 8.
   - **Supplier:** a new vendor in each city (and the test zone) sells the secondary supplies and the
     tools: coal, salts, thread, flax and wool, flour, spices, vegetables, honey, water, vials, ash and
     yew wood, feathers, and the hammer, needle, knife and loupe. Ore, meat, herbs and gems only drop.
     Beetles and skeletons drop low-tier ore, so a new smith has a source.
   - **No buy-craft-sell loop:** a recipe made only from bought things never sells back to a vendor
     for more than those things cost, at the best prices either way, even assuming every combine
     succeeds.
     - `gen_items.py` calls `gen_crafts.balance_values`, which raises the bought supplies' values until
       that holds. It raises what only vendors sell first, so drops keep their worth.
     - The validator checks the same rule.
     - The local CodeRabbit scan found 75 such recipes, among them bought herbs into potions and
       bought ore into tier-2 armour.
   - **Validation:** `validate_content.py` and a server test check that every recipe can be made from
     what vendors sell, monsters drop and other recipes make.
6. **Saving.** Tradeskill values are saved in the character's skills map, beside the combat skills,
   so the database needs no new schema. The validator refuses a tradeskill id that is also a combat
   skill id. `CraftSkills` sends every tradeskill on entering the world, and each skill-up as it
   happens. The skills window (J) lists them under the combat skills.
7. **Protocol v17:** `CraftOpen`, `CraftWindow` (npc 0 = closed), `CraftCombine`, `CraftResult` and
   `CraftSkills`. `CraftCombine` carries the client's request number and its `CraftResult` echoes it,
   so a late answer to an older combine never drives a newer run of combines. A successful combine is
   built on a copy of the inventory and committed whole, never in part.
   - **Every combine is answered.** A refusal (out of reach, casting, the 1.5 s pause, missing
     materials, the item rate limit, and so on) sends a `CraftResult` with `refused` set, besides the
     chat line that says why. The station window then knows at once that nothing was used and no
     pause began, instead of guessing with a timeout. While a combine waits for its answer, the window
     sends no other, however long that takes, even after a close or a change of station. There is no
     timeout: the request travels on the reliable channel, so it is answered or the connection ends, and
     a reconnect or a zone change builds a new world with a new window. A late answer shows in the
     status line only at the station that sent it.
     `refused` was added while v17 was still unreleased, so the version number stays 17.

**Rationale:** Tradeskills were the last item of the design brief not built. Making the existing items,
instead of a parallel crafted set, keeps the item budget and balance in one place (`gen_items.py`). It
gives crafting a clear use: making the slot you are missing, at the tier you need, from what you loot.
Rare pieces need rare drops, so crafting does not replace dungeon loot.

**Alternatives:**
- Crafted-only gear. It needs its own balance pass and doubles the item tables.
- A separate tradeskills table (schema v10). The skills map already saves per-character values, and a
  test guards the shared ids.
- Stations as scene props with an invisible NPC beside them. That means two things to keep in step,
  and the hub scenes would need re-exporting for every new station.
- Every material from vendors. Players would have no reason to hunt, and no market, and vendor
  gear values made 75 recipes a profit from bought materials alone.
- Lowering the products' vendor value instead. They are the same items players loot, so their prices
  belong to the loot economy.

**Still open:** a combine is instant (no animation or progress bar). There are no crafting quests, no
recipe discovery (every recipe is known), and arrows are still not used up when fired. Name tags on
stations are as large as any NPC's when the camera is beside them.

## 2026-11-24 — Groups outlast logouts and restarts; guards defend their towns; a drawn world map (Phase 12, schema v9, protocol v16)

**Decision:**
1. **Groups keep an offline member's place.** Leaving the world (a logout, or a dropped connection
   once its linger time runs out) no longer leaves the group.
   - The member stays in it, offline, for `social.group.offline_grace_seconds` (900 s).
   - They are back in it the moment they return. Leadership passes to the first member still online,
     and to whoever returns first if everyone was away.
   - After the grace period they leave, and a group of one disbands, as before.
   - Offline members share nothing: zones only ever count members who are in them, so XP, loot,
     quest credit and round robin skip them with no extra code.
2. **Groups are saved.** Every change is written through the DB worker (schema v9: `groups` and
   `group_members`, the latter with `ON DELETE CASCADE` from characters).
   - At startup the groups come back with every member offline, and the grace period runs from the
     restart.
   - A saved group that cannot stand (fewer than two members, a member already grouped) is forgotten.
   - Until the load completes, invitations are refused, so a new group cannot take a saved group's id.
   - `GroupMember.online` tells clients who is away (protocol v16).
3. **Guards fight monsters, not just players.** A guard (`"guard": true` in mobs.json, now read by the
   server) attacks a wild monster in its aggro radius that is fighting: chasing, hitting or fleeing.
   That is a train led into town. A monster minding its own business is left alone.
   - The guard calls the other guards in, through the same assist rule mobs use for each other.
   - The monster fights back. Pet code already let monsters hit monsters, so the swing generalises to
     guard against wild, and neither ever fights pets or other guards.
   - **Gate wardens.** Monsters never cross a zone line, and a city's own zone holds no wild
     monsters, so two of each city's guards also keep its gate on the outdoor side (the Emberglade,
     Briarwatch Wood and Cragfoot Hills, from `tools/gen_world.py`), where a train toward town ends.
     Guards are exempt from the zone level-band checks.
4. **Guards claim their kills.** If a guard lands the killing blow, or the guards together did more
   damage than every player, nobody gets XP, loot, faction or quest credit, and the corpse is empty.
   The players who fought it are told "The guards claim the kill." So leading a monster to the guards
   earns nothing.
5. **The world map is drawn.** Each city and outdoor zone has a cell (`map: {x, y}`, from
   `tools/gen_world.py` MAP_CELLS). The zone lines do not fold onto a flat grid (three pairs of
   neighbours meet at angles), so the cells are authored, with neighbours side by side wherever they
   can be. `tools/sync_client_content.py` places each dungeon inside its zone's cell at its entrance.
   - The client draws the cells as boxes joined by roads, coloured by how the zone's level band suits
     you (the con colours: white inside the band, yellow or red above, blue, green or grey below), with
     dungeons as diamonds.
   - Clicking a place describes it and lights the shortest way there along the roads.
   - The old list stays as a second tab.
6. **Smoke test seed.** `EMBERFALL_RNG_SEED` (environment only) pins the server's dice, and
   `smoke_test.sh` sets it. CI's smoke run no longer fails on an unlucky fight.

**Alternatives:**
- Keeping offline members in a group forever (as some games do). A group of absent members blocks
  invitations to the rest.
- Grid positions derived from the zone lines. They conflict in three places.
- Guards attacking every monster in sight. Town critters and passing wildlife would die nonstop.

**Still open:** a group's offline members cannot be invited back by name once they lapse; guards do
not chase into other zones; travel routes (ferries, teleport stones) are named on the map, not drawn.

## 2026-11-24 — World surfaces: generated detail textures, a terrain shader, water, a cloud sky (Phase 11)

**Decision:** The ground, water, sky and dungeon walls and floors are drawn by four small shaders
(`client/shaders/`) over textures that `tools/gen_textures.py` generates. No texture was downloaded.
1. **Detail maps, not coloured textures.** Each ground and dungeon texture is a tileable map
   around grey (value 0.5). The shaders divide it by its own average (its smallest mip) and
   multiply that factor onto a colour from the content: the zone theme's ground and high colours,
   or a biome layer's tint in `content/environments.json`. So one grass map serves the meadow, the
   steppe and the bog, each in its own colour, and the low-poly palette stays the content's.
2. **Layers per biome.** The terrain shader blends up to four layers: base, high (by height), slope
   (by steepness) and shore (just above the water). The biome's `ground` block names each layer's
   texture and tint. A layer is read only where its weight is above zero, since most ground shows
   only the base.
3. **No visible tiling.** The detail maps hold only fine features (16 or more noise cells per tile),
   since anything coarser drew a grid across a field. The base layer is read at two scales, a macro
   map adds light and dark patches at 41 m and 190 m, and detail fades toward flat with distance.
4. **The ground past the edge.** Outdoor terrain is drawn 300 m beyond the zone's bounds. On land
   sides it rises into hills (the biome's `skirt` height). On a sea side (`theme.water.sea`) it
   sinks under the water over 120 m. Nobody can reach it: the server clamps everyone to the bounds.
5. **Water is visual only.** A zone's `theme.water` gives a level, a colour, an opacity and its sea
   sides. One transparent sheet at that level covers the zone and its skirt. The terrain hides it
   except in hollows below the level (the bog's and the fens' pools) and past a sea side (the
   Duskmere). Nobody swims or slows in it, and the server never reads it. Levels keep the deepest
   pools about waist-deep, so a wading mob still shows.
6. **The sky has no TIME.** A sky shader that changes every frame re-renders the sky's radiance
   every frame. So the clouds hold still, and the fog covers only part of the sky (`sky.fog`). A
   64-pixel radiance map, tried for speed, leaked two textures per zone in the Compatibility
   renderer, so the default stays.
7. **Imports are committed.** Godot imports a PNG loaded from script without mipmaps or GPU
   compression unless told to, so the textures' `.import` files are committed, set to VRAM
   compression (S3TC/BPTC on desktop) with mipmaps. The export grew 3 MB (180 to 183 MB).

**Measured** on the Phase 9 machine (Intel Iris Xe, 1920x1080, vsync off), from the lineup tool's
`--fps` view of each zone, empty of characters, against a build of `main`:

| Zone | main | Phase 11 |
|---|---|---|
| The Emberglade | 146.5 | 132.9 |
| Gloomfen Bog | 160.0 | 135.1 |
| Duskmere Shore | 148.5 | 124.0 |
| The Stormcrown Peaks | 161.1 | 142.6 |
| Emberhold (hub) | 135.1 | 131.7 |
| Hollowmere Crypts (dungeon) | 203.0 | 208.9 |

That is 0.7 to 1.4 ms more per frame outdoors, which is small next to the 30 ms frames of the
Phase 9 crowd test (CPU-bound). Building an outdoor zone takes 0.2 to 0.3 s longer (the skirt), on
the loading screen.

**Alternatives:** CC0 photo textures from a texture library (they need a download and clash with
the flat-shaded, vertex-coloured models); noise computed in the shader (no assets, but several noise
evaluations per pixel on integrated graphics); a heightmap terrain plugin (a GDExtension, which the
client avoids); depth-based water edges and foam (the Compatibility renderer's water cannot read the
depth here, so the terrain shader draws the wet band instead).

**Still open:** clouds do not drift; the water does not reflect the world; no waterfalls or rivers
(a river needs a path in the zone data); hub grounds have no roads drawn on them.

## 2026-11-23 — Game traffic encrypted after login: a session key over TLS, sealed ENet packets (Phase 10, protocol v15)

**Decision:** Every ENet packet after the ticket login, both ways and on both channels, is encrypted
and authenticated.
1. The TLS login service issues a random 32-byte session key with each ticket (`TicketStore`), and
   `TlsLoginResult.session_key` carries it to the client inside the existing pinned TLS connection.
2. The client sends `TicketLogin` unsealed and switches on sealing at once. The server redeems the
   ticket, gets the same key back, and seals everything from its `AuthResult` on.
3. A packet is `counter (u64 LE) || AES-256-CTR ciphertext || tag`. The tag is the first 16 bytes of
   HMAC-SHA256 over the counter and the ciphertext (encrypt-then-MAC). The CTR IV is the counter
   followed by eight zero bytes. Each direction and channel has its own pair of keys, derived as
   `HMAC-SHA256(K, label + " enc" or " mac" + 0x01)` (HKDF-Expand) from labels like
   `emberfall/1 c2s 0`. That is 24 bytes per packet.
4. The receiver checks the tag (in constant time) before it decrypts anything. It also checks the
   counter. On the reliable channel the counter must be exactly the next one, because ENet
   delivers reliable packets once and in order. On the unreliable channel it must be higher than
   any seen so far, because ENet already drops older sequenced packets.
5. A failed reliable packet closes the connection, since it can only be tampering. Failed
   unreliable packets are dropped, and 32 of them close it. The client and the bot follow the same
   rules. They also close the connection when a sealed reliable packet cannot be sent: it has
   already used its counter, so the other end would refuse the next one.
6. Before the first sealed packet, the client accepts only three messages unsealed: a
   `ServerStatus` that ENet resent after the TLS login had already finished, a refused
   `AuthResult` (a login the server refused, so it had no key), and a `Kick`. Anything else, and
   anything unsealed after the first sealed packet, is refused.
7. If ENet refuses to queue a reliable packet, the connection is closed. A missing reliable packet
   would put the receiver off its counter.

Where the work happens:
- `net/packet_crypto.{hpp,cpp}` holds the server's crypto (OpenSSL's EVP for AES-CTR, libsodium for
  HMAC). `net/secure_transport.{hpp,cpp}` wraps the ENet transport. The game server only calls
  `Transport::enable_encryption`, and the raw `EnetTransport` refuses that call by disconnecting.
- The client builds the same thing in `client/scripts/net/packet_crypto.gd`, from Godot's `AESContext`
  (ECB over counter blocks makes the CTR keystream) and `HMACContext`. Both sides are tested against
  vectors made with the openssl command line alone.
- The load-test bot speaks the sealed protocol too.

**Rationale:**
- On an open network, game traffic after login could be read: chat, tells, positions and guild
  business. An on-path attacker could also inject commands into a logged-in session (Phase 1 left
  this open on purpose).
- The TLS login already gives both ends an authenticated, confidential channel. Handing a key over
  it needs no key exchange in GDScript, and the client pins the server's certificate, so the key
  reaches only the real server.
- The construction uses only standard parts that Godot already ships, mbedTLS's AES and HMAC, so
  no hand-written cipher is involved. The client stays pure GDScript, with no GDExtension.
- The cost is small. The 150-bot load test measured a tick mean of 3.43 ms and p99 of 5.12 ms,
  against 3.5 ms and 5.5 ms in Phase 8 without encryption.

**Alternatives considered:**
- **ENet over DTLS:** upstream ENet, which the server uses, has no DTLS. Godot's ENet does, but the
  two would not interoperate.
- **A libsodium GDExtension** for ChaCha20-Poly1305: a native Windows library to build and ship
  with every client.
- **AES-GCM:** Godot's `AESContext` offers only ECB and CBC.
- **AES-CBC with HMAC:** it pads to 16 bytes, adds a 16-byte IV, and has a padding-oracle history.
- **An X25519 exchange written in GDScript:** hand-rolled crypto, and unnecessary next to the TLS
  login.

**Remaining exposure:**
- The handshake (`Hello`, `HelloResult` with the certificate, `ServerStatus`) is still readable. It
  carries nothing secret, and the client pins the certificate in it.
- The ticket in `TicketLogin` is readable, but it is single-use and bound to that connection's
  nonce. Whoever presents it first only switches that connection to a key they do not have.
- Packet sizes and timing still show activity.
- An on-path attacker can still break a connection, as they always could.

## 2026-11-23 — Credits generated from ASSETS.md; licence texts in LICENSES/ (Phase 9)

**Decision:** The Credits screen (login screen and in-game menu) reads `client/data/credits.json`, which
`tools/sync_client_content.py` builds from ASSETS.md's "In the build" table, the one-line credit per
model in each Polyfork pack's LICENSE.txt (CC BY asks for it), and the licence texts in `LICENSES/`
(CC0 1.0, CC BY 4.0, OFL 1.1 for the Open Sans font, Godot's licence and copyright notice). CI's
`--check` fails when the file is stale, and the validator fails if an asset folder in the build has
no ASSETS.md row, so the screen always matches ASSETS.md.
**Rationale:** One source of truth; nobody edits credits twice.
**Alternatives considered:** A hand-written credits scene (drifts from ASSETS.md); showing ASSETS.md
as raw Markdown (the table reads badly in a game window).

## 2026-11-23 — Performance: a graphics quality setting, character level of detail, measured FPS (Phase 9)

**Decision:** Settings gains Graphics quality (Low, Medium, High; Medium by default). It scales the sun's
shadows (off, 70 m, 140 m), 3D anti-aliasing (off, 2x, 4x), the view distance (380, 600, 800 m), prop
and clutter draw distance, ground clutter density (none, half, full), spell effect particles, and how far
other characters are drawn (55, 90, 140 m). Characters now have a level of detail: their animation runs
every frame near the camera, every second and then every fourth frame farther away, and only those near
the camera cast shadows. Props and clutter fade out by distance (Godot visibility ranges); ground clutter
is drawn as chunked MultiMeshes. The Quaternius models no mob or NPC used any more were removed from the
build (Enchanter illusions now use the Polyfork wolf, skeleton and dragon).
**Measured:** Emberhold with 100 load-test bots (about 230 characters and mobs in view), a 1920x1080
window, vsync off, on the development laptop (Intel Iris Xe integrated graphics, the GL Compatibility
renderer), 25 s walking through the crowd, the autotest's `--quality` and `--no-vsync`:

| Quality | Average FPS | 1% low FPS |
|---|---|---|
| Low | 47.0 | 32.3 |
| Medium | 32.8 | 18.6 |
| High | 30.3 | 19.7 |

Before the character level of detail, with 170-200 in view, Low averaged 33 FPS and Medium 41. An
empty hub holds the 60 FPS vsync cap at Medium. The integrated GPU is below the "mid-range PC" the
phase targets; a discrete GPU should hold 60 at Medium in the same crowd, which is not measured here.
**Export size:** the Windows build is 179.8 MB (characters 95 MB, animals 37 MB, audio 41 MB,
environment parts 12 MB), up from 128 MB before Phase 9.
**Rationale:** In a crowd the cost is the characters (skinned, animated, with nameplates), not the
scenery the quality levels also scale, so the level of detail is what moves the numbers.
**Alternatives considered:** Mesh LODs per character (no lower-detail meshes exist); a dynamic
resolution scale (not supported by the Compatibility renderer).

## 2026-11-23 — Audio: zone music and ambience, footsteps, school sounds, an Ambient bus (Phase 9)

**Decision:** `content/audio.json` (synced to `client/data/sounds.json`, which now also lists the boss
names) maps every sound event to its files, bus and volume, and picks each zone's music and ambience
by zone id, then biome; a list of tracks is picked per zone, so neighbouring zones vary. Boss fights
play the boss theme (a raid boss's, in the raid dungeons), and a fight three or more levels above us
plays the battle theme; tracks crossfade over two seconds. Our footsteps follow the zone's surface
(stone, leaves, gravel, mud, wood), and spell casts and impacts are pitched per resist school. The
mixer gains an Ambient bus (Master, Music, Ambient, SFX, UI), each with a slider in Settings. All
music, ambience and effects are CC0 from OpenGameArt; the one WAV loop was converted to Ogg.
**Rationale:** No protocol change (bosses are known by name); one data file drives every sound, and
the validator checks each file and reference.
**Alternatives considered:** A boss flag in the protocol (a server change for a client cue); unique
sounds per spell (no free set covers 468 spells and abilities).

## 2026-11-22 — UI: one theme, generated icons, scaling with the window (Phase 9)

**Decision:** `client/scripts/ui/game_theme.gd` builds one Theme (plum-charcoal panels in bronze
frames, gold accents, ivory text; StyleBoxFlat frames rather than 9-slice textures) applied to the
whole window, so every panel, button, field, bar, tab, list, tooltip and scrollbar matches. The
window stretches canvas items from a 1280x720 base (`canvas_items`, `expand`), so the HUD keeps its
layout and sharpness at 1080p, 1440p and 4K (checked with the autotest's new `--window WxH`). Icons
are 44 SVGs generated from simple shapes by `tools/gen_icons.py` (CC0): spells and abilities by type
(songs get a note), tinted by resist school; items by kind, slot or weapon skill, tinted by category
or armour type, framed by rarity. Slots show the icon instead of initials, which remain the fallback.
**Rationale:** Drawn frames and vector icons stay crisp at any scale and need no texture art; one
template per category covers every current and future spell and item.
**Alternatives considered:** Textured 9-slice frames and a downloaded icon pack (larger, a second
art style, and no icons for content added later).

## 2026-11-22 — Spell effects: a data-driven library of procedural shapes (Phase 9)

**Decision:** `content/effects.json` holds about thirty effects built from simple meshes and particles
(casting motes, projectiles, bursts, rising motes, ground rings, light columns, beams, and lasting
markers and rings for stun, mez, root, fear and charm), coloured by the spell's resist school unless
an effect names a colour. Combat events and entity states map to effects; spells need no field of
their own (their event, type and school pick a look), and the file can override any spell by name
(the wizard and magician fire bolts fly bigger and hotter). Spells of the types nuke, dot, debuff and
cc fly a projectile to another target before their impact. Our own character gets full-screen cues:
a pulsing red vignette under 25% health, an edge tint while stunned, mezzed, rooted or fleeing, and a
gold flash on a level up. `tools/sync_client_content.py` adds each spell's and ability's type and
school by name (combat events carry the name), and the validator checks every reference.
**Rationale:** Every one of the 340 spells and 128 abilities gets a fitting effect with no new art and
no protocol change; shapes in flat colour match the flat-shaded art style.
**Alternatives considered:** An effect id on every spell in spells.json (hundreds of edits, generated
files); texture-based particle packs (a different look from the vertex-coloured models).

## 2026-11-22 — Art direction: one low-poly, flat-shaded, vertex-coloured style (Phase 9)

**Decision:** Characters, creatures and environments all come from Polyfork's catalogue (CC BY 4.0):
low-poly, flat-shaded, coloured per vertex, no textures, real-world scale. Older art that does not
match (the procedural humanoids and quadrupeds, the Quaternius RPG Characters) is no longer used by
any mob, NPC or prop. Each biome sets its own sun, ambient light, fog and sky in
`content/environments.json`, which is how mixed sources are tied together.
**Rationale:** One source with one palette and shape language gives a coherent world without a
texture budget, and keeps the export small (every model is a few hundred kB).
**Alternatives considered:** Quaternius and Kenney CC0 packs (a near style, but fewer races and no
matching environment kits in one place); textured stylized packs (heavier, mixed looks).

## 2026-11-22 — Environments: art props over unchanged collision, per biome (Phase 9)

**Decision:** Zone props keep their ids and collision; `tools/world_props.py` builds each prop's scene
from models listed in `tools/world_skins.py`, with a variant scene per biome or hub city
(`<prop>__<biome>.tscn`) that the client picks from the zone's biome. A prop holds several looks and
keeps one by its position, so forests vary and every client agrees. Ground clutter (grass, flowers,
ferns, reeds, stones) and dungeon decorations are client-side only, seeded from the zone, built as
chunked MultiMeshes that fade with distance; nothing about them reaches the server. The three hub
cities get their own building sets (timber and plaster in Emberhold, log cabins and palisades in
Thornwood, stone chalets under snowy spruce in Cragmouth).
**Rationale:** No zone data, server geometry or protocol changes; the server keeps colliding against
the same circles and boxes.
**Alternatives considered:** New prop ids per biome (regenerated zone files and server data for a
visual change); full hand-built scenes per zone (too much for this pass).

## 2026-11-22 — Creatures: Polyfork animals with procedural attacks and deaths (Phase 9)

**Decision:** Beasts, insects, birds and drakes use 19 Polyfork animals (CC BY 4.0) unchanged, each
with its own animation map (its authored Idle/Walk/Run, Fly for birds, Crawl, FireBreath as the
dragons' attack). They have no attack, hit or death clips, so the client lunges, flinches and rolls
the model over for those, as it already did for placeholders. Ground speeds are measured at each
animal's natural size, so the content check now accepts speeds down to 0.01 m/s (a tarantula is 10 cm
tall). Snakes stay placeholders: no free snake was found.
**Rationale:** Real, animated creatures in one style beat placeholder boxes; procedural one-shots read
clearly at MMO camera distances and need no extra art.
**Alternatives considered:** Keeping the procedural quadruped; animating attacks and deaths ourselves
(out of scope for this pass).

## 2026-11-22 — Mob, pet and NPC models: Polyfork monsters and townsfolk, picked in one table (Phase 9)

**Decision:** Humanoid mobs, pets and every NPC use Polyfork's CC BY 4.0 monsters and townsfolk (43
models, plus tinted variants such as frost giants and green ghouls), retargeted with only the 11 clips
the game plays. Each mob (by name), pet and NPC (by id) gets its model from `tools/model_picks.py`,
which `gen_mobs.py`, `gen_classes.py` and the shared NPC writer apply, so the generated files and CI's
staleness checks stay in step. Class trainers and epic quest givers wear the player outfit models of
their city's races. Model `scale` brings each new model to the height of the model it replaced, so the
per-mob scales in `mobs.json` keep their meaning. Each new model also keeps the collision radius of the model it
replaced (the server's melee reach and spacing use it), so the art pass changes no mob's combat. Five townsfolk in modern or Wild West dress were left
out. Creatures on four or more legs keep the old models until suitable art is found (docs/ART_TODO.md).
**Rationale:** One art source and one rig for players and humanoid mobs gives a consistent look; one
table keeps the choice in a single place while four generators write the files.
**Alternatives considered:** Editing the generated JSON by hand (CI would flag it and the next run would
undo it); a per-family model only (no variety among a family's tiers and bosses).

## 2026-11-22 — Player characters: Polyfork outfit models with retargeted clips (Phase 9)

**Decision:** Players are drawn with Polyfork's CC BY 4.0 race characters (19 models across humans,
elves, dwarves, halflings, orcs and gnomes) in place of the procedural Emberfall Basic humanoids. Each
model is one complete outfit, so `appearance.json` gives each race and gender a model per armour type
(`outfits`): the worn chest piece picks it, and with no chest piece the class's own armour type does.
The chest piece's level tints the outfit's garments (`armor_tiers`). The models' own animation clips
(of unclear origin) are replaced with the CC0 Quaternius Universal Animation Library 1 and 2 clips,
retargeted in world space by `tools/retarget_to_glb.sh`. Missing combinations borrow another race's or
gender's model, scaled; they are listed in `docs/ART_TODO.md`.
**Rationale:** The user asked for better character models. Of the free packs, Polyfork alone covers the
game's races (Quaternius's outfit packs are human only), shares one rig across all of them, and is
licensed for games. Picking a whole outfit model by armour type keeps equipment visible with the art
we have; the class-styled path (tints and swappable parts) stays for models built that way.
**Alternatives considered:** Quaternius's modular outfit pack (humans only); keeping the procedural
humanoids with better parts; paying for Polyfork variations (gender swaps), which can be added later
with no code change.

## 2026-11-22 — Protocol v14: chest and head items go to other players (Phase 9)

**Decision:** `EntityEquipment` and `EntitySpawn` carry the item ids worn in the chest and head slots,
next to the held weapons. The client picks the outfit from the chest piece and shows a helmet while a
head item is worn.
**Rationale:** The art pass needed this hook (the outfit others see depends on the armour worn); it is
display only, and the server still owns equipment. Two short strings per change are cheap.
**Alternatives considered:** Sending only an armour type and tier (less general: item-specific looks
would need another change), or not showing armour on others at all.

## 2026-11-22 — Snapshot bookkeeping without hash lookups (after Phase 8, profiled with perf)

**Decision:** Each player's interest set keeps, next to its sorted list of visible entity ids, a parallel
list with the tick each entity's state last went out and a pointer to the entity. The pointers are
filled when an entity comes into view and carried over while it stays in view; the snapshot pass reads
only that list. The per-player hash table of "last sent" ticks is gone.
**Rationale:** `perf` on a 300-player load test showed the snapshot loop at 14.5% of the server's time,
almost all of it three hash lookups per visible entity per watcher per tick. After: 1.6%; the snapshot
phase 2.89 → 1.14 ms per tick; the tick 8.3 → 6.5 ms mean and 12.5 → 9.5 ms p99; CPU 21% → 17%. The
pointers are safe because an interest set only ever holds entities still in the zone's grid: players
leave every set when removed, and mobs leave the grid when they die, long before they are erased.
Sending is now the largest cost (ENet plus the kernel's UDP path, about half the time); visibility
(`update_interest`, about 12%) is next.

## 2026-11-22 — Movement input numbering across zone changes (protocol v13)

**Decision:** After a zone change the client continues its movement-input counter 200 above the old
world's (`ZONE_CHANGE_SEQ_GAP` in `world.gd`), and the server's new zone only takes inputs above the old
zone's last one plus 200 (`Zone::kZoneChangeSeqGap`). A character reclaimed after a dropped connection
starts a fresh count.
**Rationale:** The client used to restart at 1 in the new world. An input or two the old world sent
before the client heard of the move reached the new zone first and set its count to the old (high)
value, so every new input was dropped as stale until the restarted counter caught up: players froze
for minutes after crossing a zone line (reported from Cragmouth and the Cragfoot Hills; it happened on
nearly every crossing). The gap is far more than the few inputs that can be in flight. Protocol v13, so
a client with the old numbering is told to update instead of freezing.
**Alternatives considered:** a zone "epoch" field in every `MoveInput` (more bytes on every packet);
letting the server accept a sudden drop in the count (would also accept stale or replayed inputs).

## 2026-11-22 — Balance, load, robustness, polish and release (Phase 8, protocol v12)

**Decision (balance):**
- **The progression simulator** (`emberfall-balance-sim --progression`) measures the time from level 1
  to 60 for every class, solo and in a standard group of six (the class plus a Warrior, Cleric, Shaman,
  Wizard and Rogue; a Ranger or Enchanter fills the measured class's seat). At each sampled level the
  party pulls sparring foes in a row, in a real headless zone: buffs, fights, then *rests on its own
  regeneration* (sitting) until health, mana and endurance are back, then spends 25 s finding the next
  pull. A death costs 240 s and its experience loss. Experience is what the zone actually awards
  (group split and bonus included), so hours per level = XP needed / measured XP per hour. Solo foes are
  even con; the group fights dungeon-strength foes two levels up (yellow, 3x health, 1.5x damage).
- **Kill experience scales with toughness:** x clamp(1 + 0.75 x (hp_mult - 1), 1, 6)
  (`rules.xp.toughness_*`). Before this, a group earned a sixth of a kill that took as long as a solo
  one, so grouping took four times longer than soloing (300 h vs 84 h to 60).
- **Group bonus 10% → 30% per extra member.** With toughness, grouping is now the faster way to level.
- **Meditate bonus 0.5 → 0.8** (sitting mana regeneration for every mana user at full skill), and the
  Cleric and Shaman `weapon_mult` 0.71 → 0.95 (they melee in plate and chain), Paladin 0.92 → 1.0. These
  pulled the priests and hybrids, who spent most of their time resting, toward the median.
- **Final numbers** (hours from 1 to 60, `--step 3 --fights 4`):

  | class | solo | vs median | grouped | vs median |
  |---|---|---|---|---|
  | Warrior | 63.2 | 0.76x | 71.5 | 0.99x |
  | Paladin | 88.4 | 1.06x | 71.1 | 0.99x |
  | Shadow Knight | 82.8 | 1.00x | 71.1 | 0.99x |
  | Ranger | 78.7 | 0.95x | 71.3 | 0.99x |
  | Bard | 74.2 | 0.89x | 67.5 | 0.94x |
  | Rogue | 81.0 | 0.98x | 72.3 | 1.01x |
  | Monk | 66.7 | 0.80x | 67.5 | 0.94x |
  | Cleric | 94.3 | 1.14x | 72.3 | 1.01x |
  | Druid | 83.9 | 1.01x | 73.9 | 1.03x |
  | Shaman | 95.7 | 1.15x | 71.5 | 0.99x |
  | Wizard | 83.4 | 1.01x | 72.6 | 1.01x |
  | Magician | 81.6 | 0.98x | 76.1 | 1.06x |
  | Necromancer | 83.2 | 1.00x | 75.2 | 1.05x |
  | Enchanter | 87.3 | 1.05x | 77.3 | 1.08x |
  | **median** | **83.0** | spread 1.51x | **71.9** | spread 1.15x |

  Levels 50-60 take 1.0-1.3x as long as 1-50 (the curve's goal is "about as long"). CI fails if any
  class drifts beyond 1.4x of the median.
- **Known imbalances:**
  - Warriors and Monks level fastest solo (0.76x, 0.80x): with no mana they hardly rest. Cutting their
    damage by 10-15% moved them by only 2% (pull time dominates their cycle) and broke the six-melee
    dungeon test, so it was reverted. Their downtime should come from health instead (Phase 9+:
    regeneration by class, or harder-hitting solo mobs).
  - Priests (Cleric, Shaman) are the slowest soloers (1.15x): their nukes are mana-inefficient by
    design; they shine in groups.
  - The simulator counts the 25 s between pulls and the 240 s death cost as time, but does not run the
    zone through them, so a long recast timer is not advanced by that time (it only matters for
    once-an-hour abilities, which the autopilot rarely has).
  - The simulator's autopilot is simple: no crowd control, pulling, kiting or pet tanking, and one mob
    at a time. Classes that win by those (Enchanter, Necromancer, Druid, Bard) are probably faster in
    real hands than shown. Absolute hours (~80 solo) assume 25 s between pulls, no travel, no deaths
    to adds; real players will take two to four times longer.
  - Weaker-than-standard mobs (hp_mult < 1) keep their old experience (`toughness_min` 1.0): an earlier
    0.5 floor halved the XP of level-1 critters and doubled the time to level 2, which the Phase 2 live
    test caught.

**Decision (load and capacity):** the bot gained `--swarm N` (N bots in one process, a thread and an
ENet host each) and `tools/scripts/load_test.sh` runs a release server over four zones, samples
`/health` every second and fails if the worst one-minute p99 tick passes 25 ms (half the budget). New
`/health` fields: p99 tick, CPU, bandwidth (ENet's own counters, headers and resends included), zones,
lingering characters, and the time per zone phase. Measured: 150 players 3.5 ms mean / 5.5 ms p99,
300 players 8.1 ms / 11.5 ms, ~100 MB resident. The two hotspots were the snapshot pass and interest
management; the spatial hash now stores positions in its cells (no lookup per candidate) and each
entity's snapshot entry is built once per tick instead of once per watcher: interest time halved, the
tick fell ~10%. Spell/buff ticks and pathfinding were under 0.2 ms each. `start_zone` takes a comma
list (load tests spread characters by name); per-IP connection and login limits are configurable.
**Alternatives considered:** one OS process per bot (heavy at 300); perf-based profiling (no `perf` on
the build host; the built-in phase timers also serve operators).

**Decision (robustness):**
- **Reconnects:** a connection that drops while its character is in combat leaves the character in the
  world for `linger_seconds` (30). The session stays (its peer id is never reused, so anything sent to
  it is dropped); the account's next login is not treated as a duplicate, and choosing that character
  again reclaims the same entity where it stands (interest reset, full state re-sent). Choosing another
  character, deleting it, a kick, shutdown, or the timer ending makes it leave, saved, as a logout does.
  Disconnects out of combat leave at once. **Alternative:** refusing logout in combat (does nothing
  against pulling the plug).
- **Login timeout:** a connection that has not logged in 120 s after connecting is dropped, so
  half-open sessions cannot hold the server's slots (found in the anti-cheat review).
- **Database:** `PRAGMA quick_check` before any migration at every start (`db_check`: quick, full, off);
  a damaged file or one that is not a database stops the server with exit code 3 and the restore
  instructions, and is never written to. `emberfall-server --backup FILE` copies the live database
  with SQLite's backup API in small steps, checks the copy, and renames it into place;
  `--check-db` runs the full check. `deploy/backup.sh` wraps both for cron.
- **Fuzzing:** two libFuzzer targets (`cmake --preset fuzz`, Clang): the decoder with an encode
  round-trip, and a live in-world session fed fuzzed packet streams. Each ran 5-7 minutes here
  (20 M and 0.74 M executions) with no crash; CI runs both for 2 minutes.
- **clang-tidy (LLVM 23):** 34 findings fixed (throwing static init, inconsistent parameter names,
  widening multiplications, unchecked optional, assignment in a condition, reserve/emplace).
  `bugprone-signed-bitwise` (new in LLVM 23; 406 hits, all shifts of promoted unsigned bytes in the
  codec and hashes) and `performance-inefficient-string-concatenation` (error messages built once at
  load) are disabled in `.clang-tidy`.
- **Anti-cheat review:** movement (speed and teleport plausibility, an input budget per tick,
  corrections), cooldowns and the global cooldown, ranges (melee, spells, loot, trade, every NPC
  service), duplicate logins (the newer replaces the older), and flooding (packet and byte buckets,
  per-intent buckets, kicks) were already server-side; the review added the linger and the login
  timeout. Game traffic after login is still unencrypted (Phase 1), which is why nothing secret rides on it.

**Decision (client polish):**
- **`ServerStatus` is its own message** (id 4, sent after `HelloResult`): message of the day, players
  online, max players, server version. Growing `HelloResult` instead would have made it unreadable to
  older clients (decoding is strict), which would hide the "please update" message from exactly the
  clients that need it. The login screen probes the server on its own short connection every 30 s.
- **Settings** (`user://options.cfg`, separate from the login file): window mode (windowed,
  borderless, exclusive), resolution, vsync, four volumes and mute, and every gameplay key as a Godot
  `InputMap` action on physical keys. Esc, Enter and `/` are reserved. Rebinding a taken key moves it;
  keys are never shared.
- **Audio:** an `Audio` autoload plays named events from `client/data/sounds.json` on Music, SFX and
  UI buses. The 21 placeholder sounds are synthesized by `tools/gen_sounds.py` (sine and noise
  envelopes), so they are original and CC0; the Phase 9 art pass replaces files, not code.
- **Loading screen** between character select and the world, and across zone lines; a
  **disconnect dialog** that explains a lost connection (and the linger); the window title shows the
  version, then the character and zone.

**Decision (packaging):** `.github/workflows/release.yml` runs on a `v*` tag: exports the client,
builds the Inno Setup installer on a Windows runner (per-user install, no admin prompt), builds and
smoke-tests the Docker image, pushes it to GHCR, and attaches the installer, the portable .exe, the
image tarball and SHA-256 sums to the GitHub release. The tag must match `config/version` in
`client/project.godot`. Builds are unsigned (SmartScreen warns; documented for players).

## 2026-11-22 — Social systems: chat, groups, guilds, friends, game masters (Phase 7, protocol v11, schema v8)

**Decision:**
- **Rules are pure and data-driven.** Chat limits and the filter (`chat.hpp`), groups (`groups.hpp`), guild ranks (`guilds.hpp`), the slash-command parser, durations and `/who` filters (`commands.hpp`), group XP (`rules.hpp`) and bans (`auth/bans.hpp`) are unit-tested functions. Their numbers, the filter word list and the guild ranks with their permissions live in `content/social.json`, checked by the server at startup and by `tools/social_check.py`.
- **One `SlashCommand` message carries every command** (`/invite`, `/guildpromote`, `/who`, `/gm ban`, ...). The server parses and checks it, so a new command needs no protocol change. The client keeps only what is purely local (`/sit`, `/loc`, `/target`, `/con`, opening windows) and forwards the rest. UI buttons send the same commands a player could type.
- **Chat channels:**
  - say (say radius) and emotes (`emote_radius`) reach whoever is near;
  - shout reaches the zone, OOC the server, tells one character by name (echoed to the sender, and `/reply` answers the last one);
  - group and guild chat reach the members wherever they are.
  - Each channel has its own token bucket. The same line said more than `repeat_limit` times within `repeat_window_seconds`, on any channel, is refused.
- **The filter is a hook** (`ChatFilter`). The shipped `WordFilter` masks any word that *starts with* a listed word ("darned" is masked, a place name with the word inside is not). Guild names are refused if a listed word appears anywhere in their letters.
- **Logs:** public channels are logged with their text; tells are logged as sender, recipient and length only.
- **Ignoring someone** hides everything they say to you on every channel. Their tells bounce as if you were offline, and their group, guild and trade invitations never reach you. You also show as offline on their friends list.
- **Turning a channel off** (`/channel ooc off`) is server-side for say, shout, OOC, emotes and guild, so muted traffic is never sent. The chat window's per-tab filters are client-side and saved in `user://chat.cfg`.
- **Groups:**
  - **Server-wide and cross-zone.** The game server owns one `GroupRegistry` and every zone reads it. A character invites anyone online by name (or their target).
  - **Lifecycle.** A group forms when the first invitation is accepted. Invitations expire after `invite_seconds`. A group of one disbands. Leaving hands leadership to the next member. Logging out leaves the group; groups do not survive a restart.
- **Kill credit counts per group.**
  - Damage is summed per group (a solo player is a group of one), and the side that did the most and still has someone alive in the zone earns the kill.
  - Its members who are alive, in the zone and within `xp_range` (120 m) of the kill share the experience, the loot, the quest credit and the faction hits. This replaces Phase 5's "everyone who damaged it" loot party, so ungrouped helpers no longer share a kill.
- **Group experience:**
  - The mob cons against the highest member in range, so a high-level member makes a trivial mob worth nothing to everyone.
  - Members below `highest - max(level_window, floor(highest x level_fraction))` share nothing: 5 levels at 20, 15 at 60.
  - The rest split the kill, plus 10% per extra sharer, in proportion to level. One member gets exactly the solo value.
- **Loot rule.** The group leader sets it (`/lootrule`, or `SetLootRule`, which the server now routes to the group).
- **Group spells and songs** also land on members within `max(30 m, range)` in line of sight. A druid's ring or a wizard's group teleport takes the group along.
- **Group-aware threat.** A mob that turns on a group member puts the members standing near it on its hate list with a token amount, so it goes for the next one instead of walking home when its target falls. The existing heal and buff threat rules are unchanged.
- **Guild storage.**
  - Guilds live in `guilds` and `guild_members` tables, are loaded at startup, and are kept in memory while the server runs.
  - Every change (found, join, leave, rank, MOTD, disband) is stored first and only then applied in memory and announced, one change per guild at a time ("the roster is being updated" otherwise). A leadership handover writes both ranks in one transaction, and the last member out deletes the guild in one step. A failed join keeps the invitation.
  - At startup an empty guild (left by a cleanup that did not finish) is deleted and a leaderless one gets the highest remaining rank as leader.
  - Guild names are 4-24 letters, spaces or apostrophes, and normalized to title case.
- **Guild ranks.**
  - Ranks come from content, each with permission bits (invite, remove, promote, demote, motd, speak, disband). Rank 0 is the leader and holds them all; only the leader may disband.
  - Nobody may promote anyone to their own rank. Leadership is handed over explicitly (`/guildleader`).
  - The leader may leave only as the last member. If a leader's character is deleted, the highest remaining rank takes over.
  - The guild name is shown under each member's name (`EntitySpawn.guild`).
- **Friends, the ignore list and channel switches are saved with the character** (a `social` JSON column), so they persist through the existing save path. Friends get "has entered / left the world" notices.
- **Game master rights:**
  - Rights are the account's `is_admin` flag, set by the operator with `emberfall-server --grant-admin USER` (or `--revoke-admin`), which is audited. There is no in-game password, because game traffic after login is not encrypted. `admin_password` stays reserved.
  - `/gm` covers setlevel, spawn, item, tp, goto, summon, kick, ban, unban, mute, unmute, announce and audit.
  - Every action is written to the `audit_log` table and to `logs/audit.log` (who, account, command, target, detail). `/gm audit N` reads the latest entries back.
- **Bans and mutes** are account fields with an expiry (or forever). A ban is refused at login, after the password check so the message tells a guesser nothing; it is checked again when a ticket is redeemed, and online sessions of a newly banned account are kicked at once. A mute refuses every chat channel until it lapses or is lifted.
- **`/who`** lists your zone, or everyone with `all`, filtered by name fragment, class, race, level or range, zone and guild, capped at 50.
- **Client:**
  - **Chat window tabs:** All (with per-channel filters), Chat, Group, Guild, Tells and Combat. Plain text goes to the current tab's channel, and channel prefixes work from any tab.
  - **New windows:** group (P, with HP, mana and endurance bars; a click or F2-F6 targets a member), guild (G), friends, ignore and channels (O), `/who` results, and the invitation popup.

**Rationale:** The server stays the only authority, with every rule in content or pure functions. Groups replace the Phase 5-6 stand-in (everyone on the damage list) for every kind of shared credit. Moderation rests on data the server already guards (accounts) instead of a password sent in clear.

**Alternatives considered:**
- Typed protocol messages for each social action (about 20 more). More wire surface, and the text parser is needed anyway for typed commands.
- Groups kept per zone. Zones are separate instances, and members must stay grouped across zone lines.
- Group invitations limited by range. Most classic clients invite by name, which makes forming groups from `/who` possible.
- A guild cache written back periodically, or changes applied in memory first. Storing first keeps the database and the roster together after a crash or a failed write, at the cost of a short wait.
- An in-game `/gm login PASSWORD`. Refused because the game channel is not encrypted (see Phase 1).

## 2026-11-22 — World UI and content validation (Phase 6f, 6g)

**Decision:**
- **Maps are drawn from the same data the client predicts with:**
  - the minimap and the zone map draw the zone's collision shapes, a dungeon's floor tiles, and zone lines (labelled with where they lead);
  - no separate map art is needed, and the map can never disagree with the walls;
  - the world tab is a list by level band with each zone's links, because zones have no world coordinates (drawn in Phase 12: authored map cells).
- **The journal holds the factions tab** rather than a separate window; both are views over server messages (`QuestJournal`, `FactionStandings`).
- **Validation lives in both places:** the server fails fast at startup, and `tools/validate_content.py` fails in CI before anything is built. The new world rules are kept in small modules (`world_check.py`, `progression_check.py`) that mirror the C++ checks.
  - A **self-test** breaks a copy of the shipped content in a dozen ways and requires every break to be reported, so a check that silently stops working fails CI.
- **"No dead ends" means, checkably:**
  - every zone is reachable from a starting city by zone lines, and leads back;
  - every level from 1 to 60 is covered by an outdoor zone or dungeon whose camps fit its band (within 2 levels);
  - every quest's targets exist and spawn somewhere;
  - prerequisites never loop;
  - every class has an epic chain ending in a weapon it can use.

**Alternatives considered:**
- A simulated playthrough (a bot levelling 1-60). Far slower, and tests the balance more than the content's wiring. The Phase 8 balance work can add one.
- One validator only (the server, run from CI). The Python one runs without a build and gives quicker feedback to content authors.

## 2026-11-22 — Quests: ordered steps, quest items that drop when needed, generated content (Phase 6e, protocol v10)

**Decision:**
- **A quest is an ordered list of steps** of three kinds (kill, collect, talk/deliver), with rewards on turning in. Parallel objectives are written as consecutive steps. The rules are a pure `QuestBook` (progress is a small JSON blob on the character).
- **Kill credit goes to the loot party** (everyone sharing the kill, as for XP and faction).
- **Collect steps count the pack** and complete at the turn-in NPC, which takes the items; worn and banked items never count.
- **Quest items** (kind `quest`, no trade) drop straight into the pack of those who need them (`drops_from`, `chance`), never onto corpses, so nobody farms them for others and a corpse's loot is unchanged.
- **Dialogue** is a server-built list of options (complete, status, offer, accept, back) keyed by strings. The client only renders it and sends back the key, so quests need no client changes.
- **Content is generated** (`tools/gen_quests.py`) from short specs. A kill step names mob families and resolves to whatever of those families camps in the zone, so regenerating zones or mobs keeps quests pointed at real camps. Epic weapons and quest items are defined next to the quests and created by `gen_items.py`.
- **XP rewards** are fractions of a level at the quest's level, so they keep their worth if the XP curve is retuned.

**Rationale:** Server-built dialogue and a tiny step vocabulary cover kill, fetch, deliver and multi-step chains, while keeping validation complete (every reference is checked at startup).

**Alternatives considered:**
- Keyword dialogue (type the bracketed word). More classic, but harder to discover and to test; the options can carry the same flavour text.
- Quest items on corpse loot tables. They would be visible to (and lootable by) everyone, and tables would have to know about quests.

## 2026-11-22 — Factions: standing, regard tiers, guards and services (Phase 6d, schema v7, protocol v9)

**Decision:**
- **Standing** = the faction's default + the character's race adjustment + what their deeds earned, clamped to -2000..2000. Only the earned part is stored (a JSON column on `characters`, schema v7), so retuning defaults or race adjustments applies to everyone at once. An illusion of a race counts as that race.
- **Nine regard tiers** (ally >= 1100, warmly >= 750, kindly >= 500, amiably >= 100, indifferent > -100, apprehensive > -500, dubious > -750, threatening > -1000, scowls) with the classic consider phrases. Threatening and scowls attack on sight; dubious and worse are refused service.
- **Monster factions** default to -1000 (scowls): they attack whoever they notice, exactly as before (their aggro radius still decides who they notice). City watches default to 0, +300 for their own races (amiable), -250 for a couple of races Thornwood distrusts (apprehensive: served, but close to the line).
- **Kill consequences** go to everyone who shares the kill (the loot party). Killing a watchman costs 100 with that city and 10 with the others; hunting the threats to a city earns 1-3 a kill.
- **Guards** are ordinary mobs of their city's faction, with a large aggro and assist radius, no wandering, and a short leash.
- Schema v7 also adds the `quests` column for 6e, so one migration covers the phase.

**Rationale:** Keeping the faction rule in one pure function (attack only foes) made guards and monsters the same code: a guard is just a mob whose faction does not hate you.

**Alternatives considered:**
- Mob-vs-mob combat, so guards defend the city from monsters. Deferred: it needs threat between mobs and a target-picking rule. Done in Phase 12.
- Storing absolute standing. Simpler to read, but freezes old defaults into every character.

## 2026-11-22 — Mobs from families; specials and boss mechanics as data (Phase 6c)

**Decision:**
- **One generator owns the mobs** (`tools/gen_mobs.py` writes `mobs.json` and `mob_spells.json`):
  - archetype families with level tiers, dungeon trash, named rares and bosses;
  - the 25 Phase 2 mobs are copied through unchanged, because the test zone, the tests and the bots rely on them;
  - `tools/gen_items.py` derives a loot table for every mob from its row (`trade`, `dungeon`, `boss`, `named`);
  - `tools/gen_world.py` places camps by `biomes` and level, and dungeon spawns by `dungeon`.
- **Specials are data:** eight types (proc, cast, aoe, enrage, enrage_timer, rampage, summon, adds) with a few common parameters, interpreted by `zone_specials.cpp`. Anything a mob casts is a `mob_spells.json` ability, resolved by the spell engine against the player's resists. Its numbers are baked at the caster's level from the server's mob damage curve (`max_hit`), so a level-30 venom is sized for level 30.
- **Boss mechanics** are the same specials at boss scale:
  - add phases fire once per threshold per fight;
  - enrage timers measure time since the fight began;
  - area attacks centre on the target (spread out) or the boss (step back);
  - a boss that leashes resets its mechanics and dismisses its adds.
- **Named rares** replace a trash spawn in one room 25% of the time, at most one at a time per spawn group.
- Two extra dungeons (the Sunken Bastion, the Deathless Sanctum) fill the crowded bands; both got named item sets.

**Rationale:** A handful of generic, data-driven special types covers everything the brief asks of bosses (add phases, enrage timers, fear, spread-out area attacks) and of mob archetypes (enrage, rampage, summon, root, poison procs), and new mobs or bosses need no code.

**Alternatives considered:**
- Scripted bosses (Lua or per-boss C++). More expressive, but against the "content needs no code" rule and harder to validate.
- Generating the Phase 2 mobs from families too. It would change stats the balance tests and bots depend on, for no gain.

## 2026-11-22 — The world map and how outdoor zones are generated (Phase 6b)

**Decision:**
- **Map:** three hubs, each with a starter zone outside its gate (1-8). The three starter zones meet in the **Saltmarsh Fens** (8-15), which leads north to **Duskmere Shore** (15-22). From there the world branches west (Hollowpine, Gloomfen) and east (Redrock), rejoining at the **Shattered Steppe** (30-38). The Steppe opens to Frostveil (35-45) and the Cinderspire Wastes (38-45), which lead to the Ashen Reach (45-52) and the Stormcrown Peaks (50-60). Ferries cross the Duskmere between the two river hubs and the Duskmere landing.
- **Links are data** (`LINKS` in `tools/gen_world.py`): a zone line on the named side 6 m from the edge, an arrival entry 40 m in, named `from_<zone>`. A hub end names its scene's gate entry; the scene's own line names the outdoor entry.
- **Camps** are placed at random (seeded) away from entries, lines, features and each other. Their level is interpolated across the zone's band by distance from the zone's first (lowest) entrance, and the mob is chosen from the content by level, preferring mobs tagged with the zone's biome. Content changes in 6d therefore re-populate the zones without editing them.
- **Hub services are clones** of the test zone's trainers and vendors (`HUB_ROSTER`): the same stock and spell lists, a new id (`<hub>_<template>`), a new name, `"origin": "world"`. They stand where the hub scene's NPC markers put them. Each hub teaches the spell-using classes its races can be. Higher-band vendors stand in outposts in their band's zones.
- **Druid rings and Wizard spires** are travel points in outdoor zones (one per band, roughly), reached by new portal spells, so the classic "port to the wilds" role exists without new mechanics.

**Rationale:** Generating outdoor zones from a few lines of spec (biome, band, links, features) keeps 13 zones maintainable and consistent, while hubs stay hand-authored scenes. Cloning services keeps one definition of what a trainer sells.

**Alternatives considered:**
- Hand-placing every camp. Too slow for 13 zones and brittle when 6d replaces the mobs.
- Moving the test zone's NPCs into the hubs. The test zone's scripted runs (bots, client e2e) depend on them where they are.

## 2026-11-21 — Zone pipeline: scenes are the source, the server collides with their export (Phase 6a)

**Decision:**
- **Zone files**, one per zone in `content/zones/<id>.json` (kinds hub, outdoor, dungeon, test). `zones.json` is gone.
- **Hand-authored hubs are Godot scenes** (`client/zones/<id>.tscn`) built from prop scenes. `client/tools/export_zones.gd` (headless Godot) exports their `StaticBody3D` shapes, zone-line `Area3D`s and `Marker3D`s (entries, NPC placements, spawns) to `content/zones/scenes/<id>.json`, which the server merges after the zone file's own lists. CI checks the export is fresh. The client draws the scene; collision always comes from the export.
- **Outdoor zones are generated** (`tools/gen_world.py`): hills, props scattered from the prop table (`tools/world_props.py`, which also writes the prop scenes, so a prop's collision is defined once), camps, entries and lines. The zone file lists `props` for the client and `obstacles`/`walls` for the server.
- **Collision is 2D** (circles, rotated boxes, wall tiles) with a deterministic push-out shared line for line by server and client; terrain is base + round hills. Prediction uses the same rule, so collisions cause no corrections.
- **Navigation** is a grid rasterized from the collision at load (the "navmesh"), with bounded A* and string pulling; mobs walk straight when they can.
- **A layout hash** of each zone's geometry travels in `EnterWorldResult`; the client warns on a mismatch (stale client data).
- **Dungeons** are seeded procedural layouts: integer-only xorshift32 generation in C++ and GDScript, pinned by a golden hash in both test suites. Rooms replace coordinates for spawns, entries and lines.

**Rationale:** The requirement is that server collision comes from the same source as the client scenes. Making the scene the source (and the server data an export of it) lets designers move a house in the Godot editor and re-export; mirroring a small 2D rule exactly is far simpler and more predictable than running physics on both sides. Generated outdoor zones and seeded dungeons share the same collision format, so one movement rule covers everything.

**Alternatives considered:**
- JSON as the only source with the client building scenes from it. Simpler, but hubs would not be editable as scenes.
- Godot physics on the client and a separate server collider. Two collision models drift apart; every difference is a correction.
- A real navmesh (Recast). Heavy for flat 2D content; a grid from the same shapes is enough for mobs.
- A Python copy of the dungeon generator for the validator. Not needed: the validator only needs a dungeon's size, which is a closed formula.

## 2026-11-21 — Zone instances, transfers and travel (Phase 6a)

**Decision:**
- **One process, many zones:** zones load on demand (hubs and the test zone at start; a zone holding a restored player corpse too) and unload after `zone_idle_seconds` empty (no players, no player corpses). Mob state is lost on unload; spawns refill on the next load.
- **Transfers** are queued by zones (zone lines, travel NPCs, teleport effects into another zone, a respawn at a bind point elsewhere) and carried out by the game server after every zone has ticked: snapshot the character (buffs, timers, items), remove it, add it at the destination, send a new `EnterWorldResult` with `zone_change`, then save (the "autosave on zone change" rule) together with all pending changes. Players are ignored by zone lines for 1 s after arriving. A summoned pet is summoned again beside its owner with the same health fraction; charmed pets do not follow. Debuffs on the player do not carry over (only beneficial buffs are saved).
- **Zone RNG seeds** come from the zone id (not its position in the content list), so adding a zone does not change another zone's pinned stream.
- **Travel:** soulbinders bind; waystone keepers teleport to a city or travel point for a fee; ferries are modelled as a boarding wait (pay and cross after `delay` seconds if still on the dock) rather than a moving boat. Portal spells reach cities and `content/travel.json` points in any zone.
- **Test zone:** The Proving Flats stays as `kind: test`, outside the reachability check. `EMBERFALL_START_ZONE` (config `start_zone`) starts new characters there (at an entry named after their city when one exists); the wire tests, bots and the Phase 1-5 client runs use it, so their camps, trainers and vendors stay where they were.
- **World NPC files:** three generators write parts of `content/npcs.json` (trainers, vendors, world NPCs); each keeps the others' rows, and all share one ordering and renderer (`tools/npc_order.py`) so their `--check`s agree.

**Rationale:** Moving a character between zones through the same snapshot path as saving keeps one definition of "the character", and doing it after the zones' tick avoids changing a zone's player list mid-iteration.

**Alternatives considered:**
- A process per zone. CLAUDE.md asks for a single process; cross-zone features (tells, groups, auctions) are simpler in one.
- Moving boats that players stand on. Deferred: it needs moving platforms in both the collision rule and prediction.
- Cross-zone resurrection (a rez reaching an owner standing in another zone). Deferred: the owner must still be in the corpse's zone (dead, or back at it).

## 2026-11-21 — Item model, slot codes and inventory layout (Phase 5, protocol v7, schema v6)

**Decision:**
- **One inventory per character** (`game/items.hpp: Inventory`): 21 worn slots, an 8-slot pack, a 16-slot bank (`rules.economy.bank_slots`), and the contents of every bag in a pack or bank slot (up to 16 each). Bag contents belong to the slot holding the bag and move with it. Bags never go inside bags.
- **Slot codes** are one `u16` on the wire and in the database: `(container << 8) | index`. Containers: `0` worn, `1` pack, `2` bank, `0x10 + g` the bag in pack slot `g`, `0x20 + b` the bag in bank slot `b`.
- **Item schema** (`content/items.json`): kind, slots (`wrist`/`finger`/`ear` fit either of a pair), armor weight, weapon type, damage/delay/range, AC, HP/mana/endurance, the seven stats, resists, haste, a `proc` (effect + rate), a `click` (effect + cast time + recast), rarity, `magic`/`lore`/`no_trade`, class/race lists, `req_level`, `bag_slots`, `stack`, `value`, and `source` for named placeholders.
- **Item effects** live in a separate `content/item_effects.json`. They are ordinary `AbilityDef`s (class `item`) resolved by the spell engine like spells (resists, no weapon roll). Procs fire on a landed melee hit with chance `rate x delay / 3 s`; clickies and consumables can have a cast time (bandages) and a recast.
- **Restrictions** (`can_wear`): slot, class list, race list, `req_level`, armor weight (a class wears its own and anything lighter), weapon proficiency (Phase 4 tables), and a weapon in the off hand needs dual wield. A two-hander needs the off hand empty. Lore items: one per character.
- **Stats:** base (race, class, level) + worn gear + buffs, recomputed on every change (`refresh_stats`). Item STA does not change the HP formula; items carry explicit HP. **Haste** from items and spells does not stack: the larger counts, slows apply on top.
- **Weapons:** an equipped weapon hits for `damage x class weapon_mult` (warrior 1.0 ... casters 0.5, from the old placeholder per-level ratios). Bare fists hit for the old placeholder formula `x unarmed_mult` (0.4; Monks 1.0, so Monk fists stay a real weapon). The off hand swings only with a weapon there (or two bare fists), for `offhand_damage_mult` of its own damage. Archery abilities need a bow in the ranged slot (`requires_weapon`) and add half its damage (`rules.combat.ranged_weapon_share`); arrows add a little and are not used up.
- **Migration v6:** old pack slots 0-7 become pack slots, 8-15 the first bank slots; `bank_coin`; the `auctions` table; old corpse items lose their (index) slot. Items whose saved slot no longer exists land in the pack, then the bank, never silently lost.

**Rationale:** One addressable layout lets every move, trade, sale and loot use the same validated code paths. Keeping weapon damage tied to the old placeholder curve (via `weapon_mult`) kept Phase 4's class balance intact when real weapons replaced it.

**Alternatives considered:**
- A cursor item (pick up, then place). Rejected: two-step moves are harder to make atomic; drag-and-drop sends one move.
- Per-instance item data (charges, durability). Deferred: no Phase 5 feature needs it.
- Consuming arrows per shot. Deferred: it adds bookkeeping with little play value before tradeskills.

## 2026-11-21 — Anti-dupe: every cross-character change is one transaction (Phase 5)

**Decision:**
- In-memory zone state is authoritative. A move inside one character only marks it dirty; the game server saves every dirty character once a second, in one transaction (any snapshot of one character is self-consistent).
- **Trades:** while a trade window is open, both players' items are locked (no moves, sales, uses, loot, scribing). Offers record what each trade slot held; completion re-checks every offer, room and lore on copies of both inventories, then swaps in one step (`execute_trade`). The game server saves both characters in one transaction. Cancel, distance, death, disconnect or zone exit close the window with nothing exchanged.
- **Corpse loot** saves the looter with the corpse (unchanged); a won need/greed item that goes straight into a pack saves that player at once.
- **Auctions:** listing (item out, fee paid), buying (coin out, item in, listing sold), collecting (proceeds or the unsold item) and cancelling are each one `apply_auction` transaction holding the listing change and the character. Deleting a listing that is not in the table fails the whole transaction.
- The DB worker is FIFO, so later snapshots always land after earlier ones.
- **One save path** for everything in the world: `flush_item_saves` writes every dirty character (all of them on autosave and shutdown), every listing changed since (as it is now, or a delete), in one transaction. Leaving the world, trades, auctions and other saves mark characters dirty and flush. Corpse writes (death, corpse loot) first flush anything pending.
- **Failures:** a batch is tried three times on the DB worker. If it still fails, it becomes the worker's *carry*, which is merged (newest copy per character and listing wins) into the next transaction, so a failed trade or listing is never stored apart from its counterpart, even if one side logs out meanwhile; the game server flushes again each second until it goes through. A character with an unsaved carry cannot be loaded ("still being saved"); a deleted character is dropped from the carry. A corpse write replaces its owner's carried copy (it is newer). An auction board that cannot be read completely is not opened; the read is retried every 10 s.
- A failure persisting across a crash still loses the unsaved changes, but on both sides of a transfer alike: no duplicates.

**Rationale:** Duplication bugs come from two records changing at different times. Making every multi-character change a single transaction, and freezing items during a trade, leaves no window in which an item exists twice. A fuzz test drives random offers, accepts, cancels, moves and disconnects and checks that items and coin are conserved after every step; a wire test checks what both players log back in with.

**Alternatives considered:**
- Saving after every move. Rejected: a drag spree would issue dozens of transactions; the dirty flush gives the same safety for single-character moves.
- An escrow table for trades. Rejected: unnecessary when both sides commit together.

## 2026-11-21 — Group loot before groups exist (Phase 5)

**Decision:** Groups arrive in Phase 7, so the **loot party** of a kill is every player who damaged the mob and is still in the zone (top damager first, at most `loot_party_max` = 6). With one member, loot works as before. With more:
- Coin is split at once (remainder one copper at a time to the first members).
- The top damager's rule (`/lootrule ng|rr`, default need before greed) decides items. **Need/greed:** wearable or uncommon+ items are rolled (30 s); need beats greed, ties go to the earlier entry, "need" on an item you cannot use counts as greed; the winner gets it straight into the pack when there is room, otherwise it is reserved for them on the corpse; all-pass frees it for the party. **Round robin:** each item is reserved for one member in turn; after `round_robin_free_seconds` (2 min) anyone in the party may take it.
- Phase 7 replaces "who damaged it" with the group roster; the rules and windows stay.

**Rationale:** The roll and round-robin machinery is testable and usable now (two players fighting the same mob share it), and Phase 7 only changes who is in the party.

## 2026-11-21 — Itemization formulas (Phase 5, tools/gen_items.py)

**Decision:** `tools/gen_items.py` generates 708 items besides spell scrolls (304 armor, 223 weapons, 25 shields, 88 jewelry, 6 ammo, 31 consumables, 7 bags, 24 trade loot), 63 item effects, loot pools for every mob, and 9 vendors/bankers/auctioneers.
- **Armor:** cloth/leather/chain/plate x 9 slots x 8 tiers (levels 1, 8, 15, 22, 30, 38, 46, 54). AC = weight (0.4/0.6/0.8/1.0) x slot share x (1.5 x level + 5). Tiers 1-3 common (no stats), 4-6 uncommon, 7-8 rare (stats from a budget `(2 + 0.35 x level) x rarity x share x 5`, split by weight: plate STA/STR/HP, cloth INT/WIS/mana, ...). Some rare hands/wrists carry haste.
- **Weapons:** 16 kinds x 12 tiers (every 5 levels). Damage = `(4 + 1.15 x (level + 2.5)) / 3 s x delay x kind multiplier x rarity`; two-handers x1.3-1.48, daggers and fists x0.95, bows x0.9. Rare weapons and every other uncommon one proc an elemental burst of their tier.
- **Jewelry and cloaks:** 5 slots x 2 flavors (mystic: INT/WIS/mana, martial: STR/STA/HP) x 8 tiers; resists from tier 4.
- **Named dungeon placeholders:** 6 lore items for each of 8 Phase 6 dungeons (rare; epic and no-trade for the two raid dungeons), `source: "dungeon:<id>"`, bound to bosses in Phase 6.
- **Value** grows with level squared; vendors charge `value x (1.3 - 0.002 x (CHA - 75))` (1.05..1.6) and pay `value x (0.25 + 0.001 x (CHA - 75))` (0.1..0.4). The validator requires `max_sell < min_buy`, so no buy-sell loop exists at any charisma.
- **Loot:** each mob's table keeps its trade drops and gains a gear pool (items of levels `mob - 8 .. mob`, weighted common 10 / uncommon 5 / rare 1.5, chance 18-35%), a consumables pool and a scroll pool (5%). The boss rolls its pool twice.
- **Vendors** by band: novice outfitter (levels 1-15), journeyman smith (15-30), veteran armorer (30-45, limited stock), master armsdealer (45-60, limited), provisioner, alchemist, jeweler. Limited lines restock one every 10 minutes; anything players sell is resold as buyback (no-trade items excepted).
- **Starting kits** (`classes.json starting_items`): class training weapons (now real items), a cloth pouch, 5 rations, 5 water; rangers also get a training bow and arrows.

**Rationale:** Formulas instead of hand entry keep 700 items consistent and retunable from one place; the weapon curve matches the old placeholder so balance carried over.

## 2026-11-21 — Balance with gear (Phase 5)

**Decision:** The balance simulator now equips every class with `recommended_kit` (the best common/uncommon armor, jewelry and weapons its class may use at that level; one-hander + shield, two-hander, or two one-handers for dual wielders; a bow for archers). `--gearless` runs the Phase 4 bare-handed comparison. With gear, all 14 classes win every fight at all nine levels and none is beyond 3x the median time to kill (no outliers). Melee classes got relatively stronger than casters (armor and stats help them most); the slowest kills are rogue (~19 s at 60), cleric (~19.5 s) and enchanter (~18.6 s), the fastest magician (~9.5 s). Tuning toward an even spread is left for Phase 8's full 1-60 pass.

## 2026-11-21 — Vendors, bank, auctions: rules (Phase 5)

**Decision:**
- NPC windows (vendor, bank, auctioneer) need the player within `npc_range` (12 m) and are closed when they walk away. Items cannot be sold from the body or the bank; summoned and worthless items cannot be sold.
- The bank holds items and coin (`BankCoin`); moves into or out of bank slots need an open bank.
- **Auctions** are global (owned by the game server, not a zone) and persist. Listing costs `max(5% of price, 10 copper)`, not refunded; listings last 48 h; at most 20 per character, counting sold and expired ones until collected. Proceeds and unsold items wait at the auctioneer: opening the board collects them (items only when there is room). A buyer must send the price they saw; a changed listing is refused. No-trade and summoned items cannot be listed.

**Alternatives considered:**
- Mailing proceeds to an offline seller's character directly. Rejected: writing to an online character from outside its zone would race its own saves; holding them on the listing keeps one writer per record.

## 2026-11-21 — Pets are mobs with an owner (Phase 4)

**Decision:** A pet is a `MobEntity` with `owner` set. A summoned pet is built from a `content/pets.json` template at the level its spell gives (`summon_pet`, level = `effect_amount`) and has no spawn group. A charmed pet is the wild mob itself, held by a `charm` control line.
- Pets run their own AI (`pet_think`): follow the owner or hold a guard spot; attack on command; otherwise defend, against whatever is hurting the pet first, then the nearest mob fighting its owner within `assist_radius`. "Back off" makes a pet passive for `back_off_seconds`.
- Wild mobs hate pets like players (threat lists hold entity ids), so pets tank.
- Damage a pet deals credits its owner for loot and XP; the threat goes to the pet, scaled by the template's `threat_mult` (earth servants hold aggro).
- Pets are never valid enemies for players, area spells, or other pets.
- A summoned pet that dies leaves no corpse. A charmed pet that dies is an ordinary corpse, and its charmer gets no XP for it.
- Owner death, logout, or zone exit releases the pet: a summoned pet vanishes, a charm breaks. Pets are not saved.
- One pet per player.

**Rationale:** Reusing mobs gives pets movement, melee, buffs, snapshots, and interest management for free. The only new code is the AI and owner bookkeeping. Charm needs a mob to become a pet in place anyway.

**Alternatives considered:**
- A separate `PetEntity` type. Rejected: it duplicates every mob code path.
- Persisting pets across logout. Deferred: EverQuest-style pet persistence (incl. zoning) arrives with zone travel in Phase 6.

## 2026-11-21 — Bard songs pulse; twisting falls out of durations (Phase 4)

**Decision:**
- A song is a spell with `song: true`: no cost, no cast time, resource none. It is learned from a scroll and memorized in a gem like any spell.
- Casting a song gem starts it. It applies its effects at once and then every `rules.songs.pulse_seconds` (6 s) until the Bard starts another song, presses the same gem again, stops (`/stopsong`, Esc), or is stunned, mesmerized, feared, killed, or feigns. Moving does not stop a song.
- Song effects last 18 s (three pulses), so alternating ("twisting") up to three songs keeps all of them up.
- `SongUpdate` drives the client's song indicator and its pulse bar. The `singing` skill improves on each pulse.

**Rationale:** This keeps the Bard identity (no mana, constant music, twisting) without a special effect engine: each pulse is the ordinary spell resolver.

**Alternatives considered:**
- Songs as channelled casts with a cast bar. Rejected: casts stop when the caster moves, and Bards must not.

## 2026-11-21 — Stealth, feign death and aggro drops (Phase 4)

**Decision:**
- **Hide:** a skill roll. It fails while any mob hates the player, and ends on any action. Movement ends it unless the player is sneaking.
- **Sneak:** a toggle. Movement drops to 50%, and proximity aggro needs half the usual radius. Attacking ends it.
- **Invisibility:** a buff stat. It hides the player from proximity aggro until they act against an enemy.
- **Feign death:** a skill roll (Monk), or a fixed chance in the spell (Necromancer 90%, Shadow Knight 75%). Success removes the player from every hate list, and mobs left with no foes walk home without resetting their health (`forgot`). The player lies still until they move or act. Failure tells them who was not fooled.
- **`threat_drop`:** removes a percentage of the user's threat on one target (Rogue Evade 60%, Feint 90%, Enchanter Fading Memory 100%), or on every mob within a radius (Vanish in Smoke).
- **Threat scaling:** every point of player threat is scaled by the class's `threat_mult` (Warrior 1.5, Paladin and Shadow Knight 1.35, pure casters 0.9, Rogue 0.9) and by `threat_pct` buffs (the hate disciplines).

A Catch2 test has a Warrior holding a mob against a Wizard that never runs out of mana; the Warrior stays on top for at least 80% of the fight.

**Rationale:** These are the classic interactions: split-pulling with feign death, rogues shedding aggro, tanks out-threatening nukers. Each is one small rule on the existing threat table.

## 2026-11-21 — Positionals, dual wield, skills and proficiencies (Phase 4)

**Decision:**
- **Positionals:** abilities with `"position": "behind"` (Backstab and its ranks, Garrote) require the user to stand within `behind_arc_degrees` (120°) of the target's back, judged by the mob's facing. Mobs face whoever they are fighting, so a solo rogue rarely gets behind; with a pet or a tank holding the mob, it does. There is no facing check for other melee yet.
- **Dual wield:** each round, a skill-based chance (skill / 250, at most 85%) of an off-hand swing for 60% of a main-hand hit. Monks dual wield their fists from level 1.
- **Enhanced damage:** up to +25% melee damage at skill 250.
- **New skills:** `pick_lock`, `tracking`, `sneak`, `hide`, `feign_death`, `backstab`, `singing`, `archery`, `throwing`, `mend`, `dual_wield`, `enhanced_damage`. All have per-class unlock levels and caps, and improve with use.
- **Pick lock:** works on a `lockbox` NPC (a practice strongbox in the Proving Flats) until doors and chests arrive in Phase 6.
- **Proficiencies:** each class lists its heaviest armor weight and its weapon categories (`classes.json`). They are validated now and enforced on equip in Phase 5 (`can_wear_armor`, `can_use_weapon`).

## 2026-11-21 — Summoned items expire; illusions are cosmetic buffs (Phase 4)

**Decision:**
- **Summoned items:** `summon_item` puts items flagged `summoned` into the pack with a lifetime. Schema v5 adds `character_items.seconds_left`, and time keeps running only while the character is online (like buffs). Summoned items cannot be loot, and they dissolve on death instead of going into the corpse.
- **Illusions:** an `illusion` effect names a race id (the player looks like that race, with their own gender and class) or a model id (a creature). `EntitySpawn` gains `model` (and `flags2`, `owner_id`), and the player's own client receives its own spawn so it can redraw itself.

**Rationale:** Expiring conjured food and blades are the classic Magician utility. Illusions need no gameplay effect for now: faction-based illusion benefits come with factions in Phase 6.

## 2026-11-21 — Class kits are generated; content shape is enforced (Phase 4)

**Decision:**
- `tools/gen_classes.py` generates every class's abilities and spells, plus the pets, scrolls, trainers and summoned items. It takes the Cleric and Wizard lines from `gen_spells.py`.
- Tiered lines are sized against the server's own curves (an even mob's health, the Warrior's health), as in Phase 3. Signature abilities (Hand of Mercy, Grave Touch, Backstab, Feign Death, charm, pets) are hand-written in the generator.
- CI runs `gen_classes.py --check`.
- `rules.json "content"` turns on two load-time checks, in both C++ and `validate_content.py`: at least 25 abilities and spells per class, and something new at level 1 and then at least every 3 levels to 60.
- Hybrid spells (Paladin, Shadow Knight, Ranger) start at level 9; every class has a level-1 ability.
- Counts: Warrior 30, Paladin 30, Shadow Knight 29, Ranger 31, Bard 32, Rogue 28, Monk 27, Cleric 33, Druid 38, Shaman 39, Wizard 33, Magician 36, Necromancer 35, Enchanter 38. That is 128 abilities and 331 spells and songs, with one trainer per spell-using class.

**Rationale:** "Adding content never requires code changes": the generator only writes JSON, and anyone can hand-edit the output. The shape checks turn the design rule "a new ability at least every 2-3 levels" into something CI enforces.

## 2026-11-21 — Final races (Phase 4)

**Decision:** There are eight races:
- Highlander (every class) → Emberhold;
- Vaelith → Thornwood;
- Deepkin → Cragmouth;
- Duskborn (grey cave-dwellers, dark arts) → Cragmouth;
- Hollowfolk (small burrow-dwellers) → Thornwood;
- Frostmane (northern clansfolk) → Emberhold;
- Morrok (hulking swamp brutes) → Emberhold;
- Tinkerling (tiny inventors) → Cragmouth.

All names are original. Stats lean on the classic archetypes (Morrok strong and sturdy, Tinkerling and Duskborn clever). Every class is open to at least two races, and Monk to Highlander and Frostmane. Looks are scale, tints and parts on the shared humanoid rigs (`appearance.json`). Existing characters keep their races.

## 2026-11-21 — Balance simulator v1 and the Phase 4 table

**Decision:** `tools/balance_sim` (`emberfall-balance-sim`) drives a real headless zone. For each class and level, one character fights 12 even-level mobs in a row, resting 60 s between them, so disciplines and once-an-hour abilities keep their real recast timers.
- **The autopilot's kit** comes from content alone: the best rank of each line the class knows at that level, memorized pet, heal, nuke, DoTs, slow and lifetap first, then pre-fight buffs; for Bards, a twist of their fire song and haste song.
- **How it plays:** it uses damage abilities and offensive disciplines whenever ready, heals below 45% health, and runs melee classes in at normal speed. Casters open from 25 m.
- **What it reports:** time to kill, win rate, health left, mana per kill, and mob health per mana point. It flags any class whose time to kill is beyond 3x the level's median, or whose win rate is below 50%.
- **Where it runs:** CI runs it and prints the table. A Catch2 smoke test fails only on extreme gaps: beyond 5x the median, or winning fewer than a quarter of fights.

Table (12 fights per cell, no gear, `--fights 12`):

```
Time to kill (s) / win rate    L1     L5    L10    L15    L20    L30    L40    L50    L60
warrior                       9.5   12.4   14.3   12.5    9.9    9.1    9.7   10.6   10.4
paladin                      10.7   17.1   19.2   20.7   17.2   22.2   20.2   27.7   23.5
shadow_knight                10.7   17.1   20.0   14.0   14.4   18.6   14.4   17.6   18.0
ranger                        8.2   11.9   14.9   14.0   12.6   12.3   12.2   12.7   14.8
bard                         12.1   11.6   15.5   16.0   15.1   18.5   16.9   16.4   17.9
rogue                        13.1   16.1   17.6   18.5   17.9   14.7   13.5   15.5   16.2
monk                         10.1   14.0   12.9   10.3   12.0   10.6   10.0   11.4   11.4
cleric                       11.6   13.5   13.5   15.1   15.5   16.8   16.8   20.0   21.8
druid                         8.5   10.9   10.3   12.4   11.7   11.6   12.1   12.8   12.4
shaman                        9.1   12.4   16.1   16.6   17.8   15.0   16.5   15.9   22.6
wizard                       10.0   10.6   10.0   13.5   11.2   15.0   12.2   13.0   17.3
magician                      7.3    8.0    9.6    9.5   10.7   11.1   10.5   11.0    9.2
necromancer                  17.6   15.7   13.8   15.1   15.1   15.9   13.8   15.6   13.2
enchanter                    10.6   12.4   17.0   18.4   14.0   16.4   16.3   17.2   18.8
(every cell: all 12 fights won)
```

No class is beyond 3x the median at any level: the widest gap is the Paladin at level 50, 27.7 s against a median of about 15 s (1.8x). These are flagged for later tuning rather than hidden:
- **Warrior and Monk kill fastest of the melee classes.** Their large strikes and disciplines make them stronger solo than a tank should be. Retune with gear in Phase 5.
- **Paladin is the slowest.** Its offensive spells are undead-only, and its heals are rarely needed against an even mob. It needs either a general smite or the group content where its identity (tank-healer) pays off.
- **Magician is the fastest caster at every level, and the Wizard is mid-pack.** That matches the classic solo picture, where pets carry, but it is off the "Wizard has the highest burst" identity. A burst-only metric (damage in the first 10 s) should be added to the sim before touching numbers. Pet damage per second was normalized (`damage_mult / attack_delay` near an even mob's) after the first run showed the fast air servant at twice a mob's damage.
- **The Rogue is middling solo.** Its backstab needs a tank or pet holding the mob, which the solo sim never has.
- **Mana:**
  - Cleric, Shaman and Druid spend 70-98% of their mana per kill above level 30. Their nukes are the inefficient part of their kits, as intended for healers.
  - The Necromancer has the best mana efficiency of the pure casters at low levels (DoTs and drains).

Every class wins every fight because these are even-level mobs, a character with skills at cap, and no gear. Real tuning needs gear (Phase 5), groups (Phase 7) and named dungeon mobs (Phase 6). A group simulator and a burst metric are next for v2.

**Alternatives considered:**
- A pure-math damage-per-second model. Rejected: it would miss resists, misses, travel time, pets tanking, threat and stuns. The zone-driven sim plays by the server's real rules, with no game logic duplicated in tooling.

## 2026-11-21 — Model pipeline: data-driven looks (Phase 3.5)

**Decision:** Everything about how an entity looks lives in content and is never in code:
- `content/models.json`:
  - `models`: scene path, scale, nameplate height, collision radius, yaw offset, placeholder shape and colour, swappable part groups, default parts, default tints, and attachment points (bone plus offset);
  - `animation_maps`: standard state → clip, with ground speeds;
  - `item_visuals`: held meshes by slot.
- `content/appearance.json`: race + gender → model, scale (uniform or per-axis), tints and parts; class → tints, parts and default held items.
- Items name an item visual (`"visual"`). Mobs and NPCs name a model id.

The client reads a generated copy, `client/data/visuals.json` (`tools/sync_client_content.py`; CI checks it is fresh), and resolves a look in layers: model defaults, then race and gender, then class. Several model ids can share one GLB with different tints, parts and scale:
- the generated humanoid rig (`emberfall_basic`) serves players, generic NPCs, skeletons, giants, imps, treants and wraiths;
- the generated quadruped rig serves rats, wolves, boars and drakes;
- the converted Quaternius RPG Character rigs serve the trainers, brigands, cultists and hollow knights;
- the Quaternius Universal Animation Library mannequin serves golems.

`tools/inspect_model.py` lists each file's clips and bones.

**Rationale:** "Swapping a model is a JSON edit only" (the phase's acceptance criterion), and 8 races × 14 classes must not need 112 models. Tints and part toggles on shared rigs give that variety for free. The same files will carry equipment visuals in Phase 5 and the art pass in Phase 9.

**Alternatives considered:**
- Per-race Godot scenes (`.tscn`) with variants baked in. Rejected: every new look would be editor work and harder to validate in CI.
- Appearance inside `races.json`/`classes.json`. Rejected: the client copy would then drag in gameplay data it does not need.

## 2026-11-21 — Gender on characters (protocol v5, schema v4)

**Decision:** Characters get a gender at creation (0 = female, 1 = male). `CharCreate`, `CharSummary` and `EntitySpawn` carry it (protocol v5). The `characters` table gains a `gender` column (schema v4, migrated in place, existing characters become female). The server rejects other values. Gender only picks the model: no stats, no class rules. Fresh player corpses now carry the owner's race, class and gender in their spawn, so they look like the character. Corpses restored from the database after a restart keep the generic `humanoid` model, because the corpses table does not store appearance.

**Rationale:** CLAUDE.md asks for models by race + gender. Appending the field to each message keeps the codecs simple, and the version bump makes old clients see "please update".

**Alternatives considered:** A free-form appearance blob (face, hair, colours) chosen at creation. Deferred: it needs a customization UI and validation rules, and Phase 9 owns appearance options.

## 2026-11-21 — Animation state machine and fallbacks

**Decision:** `client/scripts/world/anim_state.gd` is a pure state machine (no nodes, unit-tested headlessly). Every input is server state:
- **Speed:** ground speed from interpolated snapshot motion (remote entities) or from prediction (the local player).
- **Flags:** dead, sitting, stunned/mezzed, in combat.
- **Casting:** `CastStart`/`CastEnd`.
- **Combat events:** swings for the attacker; a hit reaction for whoever takes direct damage.

Priority is death > sit > one-shot (swing, hit, cast release) > cast loop > stunned idle > locomotion. Locomotion has hysteresis (start moving above 0.35 m/s, stop below 0.2, walk/run split at the map's `walk_run_threshold` ±10%).

Standard state names: idle, combat_idle, walk, walk_back, run, attack1, attack2, cast, hit, death, sit, swim, fall. A missing clip falls back along a fixed chain (for example run → walk → idle, attack2 ↔ attack1, cast → idle). A missing hit reaction is skipped. A missing death or sit becomes a procedural pose. Placeholders and models without clips get procedural motion for everything.

Swings alternate attack1/attack2, abilities use attack2, and a second swing in the same tick (double attack) does not restart the clip. Instant spells play a short cast release (they send no `CastStart`). A corpse that spawns within 2 s and 2 m of a death plays the death clip; one that already existed when we arrived shows the final pose.

**Rationale:** Driving animation only from what the server already sends keeps the client honest, and needs no protocol change beyond gender. Fallbacks let a pack with a dozen clips and a pack with three both work.

**Alternatives considered:**
- Godot `AnimationTree` state machines per model. Rejected for now: they live in scene resources, which defeats the "drop in a GLB and edit JSON" goal. AnimationPlayer with cross-fade blending is enough at this fidelity.
- A server-sent animation state field. Rejected: redundant with flags and events, and more bandwidth.

## 2026-11-21 — Foot sliding, facing and smoothing

**Decision:**
- **Foot sliding:** walk and run play at `actual speed / (ground_speed × model size)`, clamped to 0.4-2.5x. `ground_speed` is per clip in the animation map, and the model's size comes from all scales combined, so big models stride longer. Walking backwards without a `walk_back` clip plays walk in reverse.
- **Facing:** the visual turns smoothly toward its desired yaw (exponential, 12/s) instead of snapping, so the 20 Hz snapshot yaw and mouse-look never jerk the body. While standing, an entity faces the target of its current cast, or of its last swing or landed spell, for 4 s. While moving, it faces the way it moves. This is visual only: the entity's root yaw (camera, movement, server) is untouched.

**Rationale:** Matches the phase's interpolation and facing items without touching movement prediction or the server.

**Alternatives considered:**
- Root motion. Rejected: the server is authoritative for position, so animations must follow movement, not drive it.
- Turning the player's real yaw toward the target. Rejected: it would fight player input and the server's view of facing.

## 2026-11-21 — Attachment points and held items

**Decision:** Each model lists attachment points (`main_hand`, `off_hand`, `back`, `head`, plus custom ones such as `off_hand_held`), each a bone name and an optional offset. An item visual names a slot, and optionally a different attach point (an off-hand dagger goes in the hand, a shield on the forearm), plus its own offset. The client attaches it with a `BoneAttachment3D`.

Until equipment exists (Phase 5), each class holds placeholder "training" items (`kind: "gear"`) listed in `appearance.json`. Examples: sword and shield for Warriors, a staff for Wizards, a bow on the back for Rangers. Other players see them because the spawn carries the class.

A missing mesh or attachment point skips that item with a warning. Placeholders hold items at fixed points.

Held meshes inherit the body's non-uniform race scale (a Deepkin's sword is a little squat). Correcting for that needs bone-space compensation, which is left to the Phase 9 art pass.

**Rationale:** It proves the attachment path end to end now. Phase 5's equipment display then only changes *which* item fills a slot.

## 2026-11-21 — Collision radius and melee reach

**Decision:** A model's `collision_radius` (metres at entity scale 1) is used by the client for click picking, and by the server for mob melee reach: `melee_range + collision_radius × mob scale`. This replaces the old fixed `0.5 × scale`. The starter humanoids use 0.45-0.5 and the beasts 0.5-0.6, so reach changed by at most 0.1 m per unit of scale.

**Rationale:** Reach that follows body size is what the genre does, and it keeps the number in one place.

## 2026-11-21 — Starter art: generated models plus Quaternius CC0 packs

**Decision:** The phase asked for free CC0 packs (Quaternius, Kenney). Scripted downloads from the official hosts were blocked here: Quaternius' Google Drive folders returned "quota exceeded", and Kenney's download needs a signed link from a browser session, which the sandbox refused to script. Nothing was faked.

Two sources now make up the art:
- **Generated starter models.** `tools/gen_models.py` (standard-library Python) generates original low-poly GLB models, deterministic and committed (CI runs `--check`). They are ours and CC0:
  - a female and a male humanoid on one 18-bone rig, with 10 clips, 13 swappable part meshes and 8 named materials for tinting;
  - a quadruped with 6 clips and 3 optional parts;
  - six held items.

  Player characters (race × gender × class layering, attachments) and most mobs use them.
- **Quaternius packs from OpenGameArt.** The same packs are mirrored on OpenGameArt as plain file links. The user downloaded three into the git-ignored `downloads/`. Two are in the build, unchanged apart from format conversion:
  - **LowPoly RPG Characters** (FBX only, converted to GLB) for the trainers, brigands, cultists and hollow knights;
  - **Universal Animation Library** (a Godot GLB mannequin with 46 clips) for golems.

  The UAL 2 pack is not used yet: it is a different skeleton, its female mannequin has no clips, and both need retargeting (Phase 9). ASSETS.md lists everything with its source and license; the license files sit beside the models.

Beetle, snake, spider, bird and horror keep placeholder shapes (`"scene": ""`) on purpose: that path stays tested in real play.

**Rationale:** Real rigged data now, without license risk. The packs went in as content edits only, which proves the "swap by JSON" goal.

**Alternatives considered:**
- Staying with capsules only. Rejected: the pipeline would go untested on real skinned glTF.
- Scraping around download protections. Rejected.
- Using the RPG Characters for players. Rejected: each is a fixed class look with no gender or race variants, which the appearance layering needs.

## 2026-11-21 — Converting FBX with Godot, and Godot's import renaming

**Decision:**
- **FBX conversion:** packs without glTF are converted by Godot itself. `tools/convert_to_glb.sh` imports the files in a throwaway project, then exports each with `GLTFDocument`. That keeps one format in the repository, which the validator can read. The RPG Characters' FBX files reference textures by an absolute path from the author's machine, so the importer left their materials untextured. The converter binds `<material>.png`, `*<material>.png` or `<file>_Texture.png` from beside the source, and embeds it.
- **Renaming on import:**
  - Godot's FBX importer turns dots in bone names into underscores (`Foot.L` becomes `Foot_L`).
  - Godot's glTF importer drops a `_Loop`/`-Loop`/`_Cycle`/`-Cycle` suffix from clip names (`Walk_Loop` becomes `Walk`) and marks those clips looping.

  The client (`runtime_clip_name`), the validator and `inspect_model.py` apply the same clip rule, so a map can use the name as it appears in the file.
- **Extracted textures:** the `*_albedo.png` files that Godot extracts beside an imported GLB are git-ignored. They are importer output and `--import` regenerates them.

**Rationale:** Without these rules, a map written from the file's own clip list fails at runtime and passes validation. That was found by measuring the mannequin, not by guessing.

## 2026-11-21 — Measured ground speeds

**Decision:** `ground_speed` values come from `tools/godot_convert/measure.gd`. It plays each locomotion clip in Godot and tracks the feet, giving a planted-foot speed and a stride-range speed. The first hand-picked values were wrong:
- **Emberfall humanoid:** walk 1.5 and run 3.6 m/s (was 1.7/5.2).
- **Quadruped:** walk 0.35 and run 1.1 m/s at scale 1 (was 1.4/4.2).
- **RPG Characters:** walk 1.7 and run 4.3 m/s.
- **UAL mannequin:** walk 1.05 and jog 3.6 m/s.

Small, fast mobs (a 0.45-scale rat running at 5 m/s) still hit the 2.5× playback clamp, so their feet slide a little. That is accepted until the Phase 9 art pass gives beasts proper strides.

A CodeRabbit review also found that the generated walk and run lifted each knee during the wrong half of the stride, which made the planted foot slide forward. Fixed in `gen_models.py`.

## 2026-11-21 — Client tests and the client content copy

**Decision:**
- `client/tests/test_runner.gd` runs headless in CI (`godot --headless --path client --script res://tests/test_runner.gd`, after `--import`). It covers the state machine, fallbacks, speed matching, look layering, GLB loading, parts, tints, attachments, placeholders, swapping by data only, facing, and the preview. `tests/` is excluded from the export.
- The client's first bundled content copy, `client/data/visuals.json`, is generated and checked in CI. The export preset includes `data/*.json` explicitly.
- `tools/validate_content.py` now opens every referenced GLB and checks clip names, bone names, part nodes and tinted materials.
- The autotest gained `--gender`, `--expect-models` and `--expect-anims`, and `client_e2e.sh` uses them, so CI proves real models load and the main states play in live runs.

**Rationale:** Most failures in this pipeline are silent typos (a clip or bone name). Catching them in CI is the point.

## 2026-11-21 — Spell engine: casting model (protocol v4)

**Decision:** Abilities (`abilities.json`) and spells (`spells.json`) share one definition type and one effect resolver (`zone_spells.cpp`); spells are the ones learned from scrolls and cast from gems.
- **Cast state machine** (`spells.hpp`, pure): Idle → Casting (on `CastSpell`) → Idle. The cast completes when its time elapses, or is interrupted or cancelled (`StopCast`, Esc in the client).
- **Costs and timers:** mana is checked when the cast starts and paid when it lands, so an interrupted spell costs nothing. The recast timer and the 1.5 s global cooldown start when it lands.
- **Interrupts:**
  - moving more than 0.5 m;
  - being stunned, mesmerized, or feared;
  - a failed concentration check whenever damage lands (see "Resists and concentration").
- **No melee while casting:** auto-attack swings pause while a spell is being cast.
- **Range and line of sight:** checked when the cast starts, then again when it lands with 10% slack, so a target that drifts slightly out of range still gets hit. Line of sight is tested against zone `obstacles` (vertical cylinders). The test zone has none yet; zone geometry arrives with Phase 6.
- **Wire messages:**
  - client → server: `CastSpell`, `StopCast`, `MemorizeSpell`, `ScribeSpell`, `TrainerOpen`, `TrainerBuy`, `RezResponse`;
  - server → client: `SpellBook`, `GemBar`, `CastStart`/`CastEnd` (sent to everyone within the event radius), `BuffList`, `TrainerWindow`, `RezOffer`.
  - Existing messages gained fields: `CombatEvent.school` (the resist type, which colors log lines and particles), `PlayerStats.run_speed` (so prediction follows snares), and `ItemStack.kind` (the pack offers Scribe on scrolls).

**Rationale:** One resolver means a new spell is a JSON row, never code. Paying at completion and the interrupt rules follow the genre.
**Alternatives considered:**
- Paying mana up front. Rejected: an interruption would then cost as much as a completed cast.
- Separate code paths for abilities and spells. Rejected: Phase 4's hybrids need both.

## 2026-11-21 — Spell effects, buffs, and stacking

**Decision:**
- **Instant effects:** damage, heal, heal_pct, stun, threat, taunt, area_threat, dispel, resurrect, teleport, restore_mana_pct, restore_endurance_pct.
- **Lasting effects:** buff, debuff, slow, snare, root, mez, fear, dot, hot. All lasting lines of one spell from one caster become **one** effect on the target. It holds stat modifiers, control flags, and a periodic amount, and occupies one slot.
- **Slots:** 15 beneficial (buff) and 10 detrimental (debuff) per target, from `rules.spells`.
- **Stacking** (pure `decide_stacking`, tested):
  - Within a `stack_group` (default: the spell's id), an equal or higher `rank` replaces and refreshes the existing effect; a lower rank is blocked, and the caster is told so.
  - Detrimental effects that tick (DoTs) stack **per caster**, so two Wizards' burns both run. Everything else overwrites regardless of caster.
  - Beneficial and detrimental effects never collide.
- **Ticks:** DoTs and HoTs tick every `tick` seconds (default 3 s), the last tick landing on expiry. A DoT ends if its caster leaves the zone.
- **Crowd control:**
  - Mez stops a mob completely (no actions, no aggro scans) and breaks on any damage.
  - Root stops movement but not swings. Each direct hit has a 5% chance to break it. A rooted mob does not leash for being kited.
  - Snare and slow are percentage modifiers to movement speed and attack delay. Slow 50% doubles the delay.
  - Fear makes a mob run from its caster and stop attacking.
  - Mez, stun, root and fear honor a per-effect `max_target_level`; above it the target is immune.
- **Effects on players:** a snare changes the player's speed (sent in `PlayerStats`). Root, mez and fear hold the player in place; fear-running on players waits for pathing. Mez breaks on damage for players too.
- **Dispel:** on an enemy it strips beneficial effects; on a friend (a cure) it strips detrimental ones, newest first.
- **Death:** clears every effect.
- **Polarity rules:** content validation rejects beneficial spells with harmful effects and the reverse.
- **Test hook:** `Zone::force_effect` places a spell's lasting part on any player or mob as if cast by a nameless caster. Tests use it, and it is the path mob spells and GM commands will use.

**Rationale:** One effect per spell matches how players read the buff tray, and slot counts stay meaningful.
**Alternatives considered:** One effect per stat line (what Phase 2 did). Replaced: a two-line buff would cost two slots.

## 2026-11-21 — Resists and concentration

**Decision:**
- **Resist chance:** `clamp(R / (R + 100 + 5 × caster level) + 0.03 × (target level − caster level), 2%, 95%)`, where `R` is the target's resist for the spell's type plus its debuffs, plus the spell's `resist_adjust`. Type `none` is never resisted.
- **Partial resists:** a damage spell that lands is partially resisted with the same chance, keeping 25–100% of its damage.
- **Mob resists:** default to `5 + 0.5 × level`. Body types override some:
  - undead: high poison and disease, moderate cold;
  - constructs: high poison and disease;
  - fire elementals: fire 150, cold 0;
  - plants: fire 0;
  - dragons: fire 80.
- **Concentration** (keeping a cast through a hit): `clamp(0.5 + 0.45 × channeling / (channeling + 100) − 0.6 × damage / max HP, 5%, 97%)`. The `channeling` skill improves with each check.
- **Meditate:** a new skill that raises sitting mana regen by up to 50%.

**Rationale:** An even-level mob resists 5–8% of spells, rising about 3% per level above the caster. Low-level casters are interrupted often in melee, as in the genre, and channeling fixes that with practice.

## 2026-11-21 — Healer aggro

**Decision:** Healing a player gives the healer threat on every living mob that already has that player on its threat list **and** is within `heal_aggro_radius` (60 m) of the healer.
- The amount is half the healing actually done, split evenly between those mobs.
- Buffing someone who is in a fight adds `2 × spell level` threat per such mob.
- Overhealing (no HP restored) and mobs not yet in the fight generate nothing.
- HoT ticks count as heals.

**Rationale:** Healers draw aggro in a way the tank can manage, and healing never pulls a whole camp.

## 2026-11-21 — Learning spells: scrolls, spellbook, gems, trainers

**Decision:**
- **Scrolls:** each spell has a scroll item ("Spell: Name", kind `scroll`).
- **Scribing:** consumes the scroll. It needs the spell's class and level, not already knowing it, and room in the 120-spell book.
- **Gems:**
  - gems open at levels 1, 1, 4, 9, 16, 25, 35 and 45 (2 at start, 8 at 45);
  - a spell sits in one gem at a time;
  - memorizing is refused in combat or while casting, and the gem is not castable for 2 s;
  - losing a level can close gems; their spells stay in the book.
- **Trainers:** NPCs (`npcs.json`, entity kind 3) that sell every scroll of their class at `5 + 2 × level²` copper. You must be within 15 m, and you can buy a scroll above your level but not scribe it.
- **New casters:** start with two level-1 spells scribed and memorized (`classes.json starter_spells`) and 25 copper (`rules.starting_coin`). The third level-1 spell, Frost Needle for Wizards and Holy Rebuke for Clerics, is bought from the trainer, so the very first session goes through the whole path: buy, scribe, memorize.
- **Hotbar:** slots can hold `gem:N`. A class with no abilities of its own gets a default bar of auto-attack plus gems 1-8 on keys 1-9.

**Rationale:** The classic acquisition loop with the fewest moving parts. Trainers selling every rank keeps every spell reachable at its level until vendors and loot tables arrive in Phase 5. Content validation enforces reachability, as the Phase 3 scope requires.
**Alternatives considered:** Gating high ranks behind loot. Deferred to Phase 5/6 content.

## 2026-11-21 — Resurrection

**Decision:** A resurrection spell targets a player corpse whose owner is in the zone (not your own).
- **The offer:** when the spell lands, the owner gets a `RezOffer` that is valid for 60 s, which they accept or decline.
- **Accepting:**
  - restores `pct`% of the XP that death cost (50%, 75% or 96% by rank);
  - revives the owner at the corpse with 20% health, mana and endurance, or teleports them there if they had already respawned;
  - leaves the gear on the corpse to loot;
  - saves the corpse and the character in one transaction.
- **Once per corpse:** a corpse can be resurrected once (`rezzed`). After a restart its `xp_lost` is 0, so a second resurrection restores nothing.

**Rationale:** Classic behavior, with no way to farm XP from one corpse.

## 2026-11-21 — Wizard travel and gather mana

**Decision:**
- `teleport` effects go to `safe_spot` (an evacuate: everything chasing the caster forgets them), `bind`, or a city.
- A teleport is refused at the start of the cast unless its destination is in the caster's zone. Real zone-to-zone portals arrive with zone lines in Phase 6.
- Group-target spells (Wind Retreat) land on the caster only until groups exist (Phase 7).
- Gather Aether restores 60% of mana (20-minute recast); Deep Aether restores 100% (15 minutes).

## 2026-11-21 — Phase 3 spell content and balance

**Decision:** `tools/gen_spells.py` writes 30 Cleric and 30 Wizard spells, their scrolls, and the two trainers; the output is committed.
- **Sizing:** spell power is derived from the server's own curves. A rank learned at level L deals about 38% of an even-con mob's HP (Wizard fire) or heals about 45% of a Warrior's HP at L, then grows per level until it caps near the next rank. Mana cost comes from a damage-per-mana target of about 1.3 + 0.01 × level.
- **Wizard lines:** fire (7 ranks), cold + snare (4), arcane (3, slow but efficient), point-blank AE (3), targeted AE, root (2), a fire DoT, a resist/armor debuff, self wards (3), gate, evacuate, a city translocation, and gather mana (2).
- **Cleric lines:** heals (7), HoTs (3), armor/HP blessings (5), undead nukes (4, undead only), smites (3), stuns with level caps (3), resurrection (3), fear vs undead, and a cure.
- **Balance check** (`[spells][balance]`): a scripted, skill-trained, ungeared caster faces an even-con mob at levels 1, 5, 10, 15, 20, 30, 40, 50 and 60. Wizards win by nuking; Clerics by smiting, meleeing, and healing themselves. It must win at least 75% of fights; today both win every fight.

**Rationale:** Generated tiers keep 60 spells consistent and retunable from one place; hand edits stay possible in the JSON.

## 2026-11-21 — Content validation for spells

**Decision:** Both the server and `tools/validate_content.py` reject:
- a spell that no starter grant, trainer, or loot drop teaches;
- a scroll that teaches an unknown spell, or a trainer selling to a class it does not teach;
- polarity violations (see "Spell effects, buffs, and stacking");
- a corpse target without a resurrect effect;
- a teleport to an unknown destination;
- bad gem-unlock tables;
- **level bands:** any class with abilities that lacks one in each band (1-15, 15-30, 30-45, 45-60). The 11 classes with no abilities yet are skipped until Phase 4 (the Python validator lists them).

## 2026-11-21 — Character schema v3 and persisted timers

**Decision:** Characters gain `spellbook`, `gems`, `buffs` and `timers` (JSON columns, schema v3, migrated in place).
- **Buffs** are saved with their caster level and time left, and rebuilt from the definition on login.
- **Timers:** every ability and spell recast is saved with its time left. This closes the Phase 2 gap where long cooldowns reset on relog.

## 2026-11-21 — Tick rounding

**Decision:** Seconds-to-ticks conversion subtracts a tiny epsilon before rounding up, so 1.95 s at 20 Hz is 39 ticks, not 40, despite float error.

## 2026-11-21 — Client spell UI

**Decision:**
- **Layout:**
  - the gem bar (8 round gems) sits above the hotbar, with the cast bar above it;
  - your effects show as a tray at top right, and your target's under the target frame (blue rim = buff, red = debuff, blinking for the last 10 s, tooltips with caster and description);
  - the spellbook (B) lists spells with their numbers.
- **Memorizing:** drag a spell onto a gem, or press Mem for the first free gem. Right-click forgets a gem.
- **Keys:** T opens a targeted trainer; P shows the group stub; Esc stops a cast.
- **Spell effects:** simple particle placeholders: a ring of motes while casting, and a burst in the school's color when a spell lands.

**Rationale:** Placeholder visuals that read clearly, and every action works by mouse or key.

## 2026-11-20 — Snapshot entity selection

**Decision:** Each player keeps the tick at which each visible entity's state was last sent to it. An entity goes into the next snapshot when:
- it changed in the last tick (it is sent twice, because the channel is unreliable),
- it changed since its last send, or
- it has not been sent for a second (the heartbeat).

Corpses are static and only need their spawn message. If more than 256 entities are due, the longest-waiting go first.
**Rationale:** Idle mobs no longer cost bandwidth every tick, and no entity can be starved by busier neighbors (a CodeRabbit finding).

## 2026-11-20 — Phase 2 combat model (protocol v3)

**Decision:** Tab-target combat runs entirely on the server in the zone tick.
- Clients send intents: `SetTarget`, `AutoAttack`, `UseAbility`, `RespawnRequest`, `LootOpen/Take/Close`, `SetSitting`.
- Failures are answered, not punished. `AbilityResult` carries the reason and the time left on cooldowns.
- Only intents sent outside the world count as violations. A per-session action limiter (10/s, burst 20) silently drops spam.
- The server reports outcomes as `CombatEvent`s (source, target, kind, amount, ability name) to every player within `event_radius`.
- The client formats the combat log and floating text from those events. The server only sends combat-log text for things events don't cover: XP gains and range warnings.
- `PlayerStats` goes on the unreliable channel. It is sent on change at most every other tick, plus a 1 s heartbeat.
- `EntityState` gains `hp_pct` and `flags`. See "Snapshot entity selection" for which entities go out each tick.

**Rationale:** Keeps every rule server-side and the wire small, and the combat log becomes a pure presentation concern.
**Alternatives considered:** Server-formatted log lines. Rejected: more bandwidth, and no structured data for floating text.

## 2026-11-20 — Combat math, mob scaling, and the balance target

**Decision:** All formulas live in `server/src/game/rules.cpp` as pure functions, and every constant is in `content/rules.json`.
- **Hit and avoidance:**
  - Hit chance: base 72%, ±0.15% per skill point of offense versus defense, ±1.5% per level, clamped to 5–95%.
  - Riposte, parry and dodge are checked in that order after a hit roll. Each chance is `skill / (10 × (5 × attacker level + 50))`, capped at 25%; riposte is 0.6× that.
- **Damage:**
  - Armor mitigation is `AC / (AC + 50 + 25 × attacker level)`, capped at 75%.
  - Crits do double damage.
  - Double attack chance is `skill / 500`.
- **Mobs:** HP and max hit are `base + per_level × L + quad × L²`, scaled by per-mob multipliers.
- **Placeholder weapon:** players use a class weapon (base + per-level damage, fixed delay) until items arrive in Phase 5.
- **Balance target:** a Monte Carlo test (`[balance]`) checks a skill-capped, ungeared Warrior against a generic even-con mob. It must win at least 80% of fights, each lasting 5–90 s, at levels 1–60. The current tuning wins nearly every fight in 11–30 s with 60–75% HP left.

**Rationale:** Classic-feeling, tunable, deterministic under a seeded RNG (xoshiro256**). The first tuning failed the balance test from level 20 up: mob damage grew quadratically while player damage grew linearly. The fix was a flatter mob damage curve and about 2.3× weapon damage per level.
**Alternatives considered:** EverQuest's exact tables. Not reproducible from public knowledge, and not needed.

## 2026-11-20 — XP curve and consider colors

**Decision:**
- **XP curve:** `xp_to_next(L) = 10 × L² × 1.0718^(L-1)`. Kill XP is `1.5 × mob_level² × con multiplier`: grey 0, green 0.5, blue 0.85, white 1, yellow 1.15, red 1.3.
- **Pace:** because 1.0718¹⁰ ≈ 2, the kills (and so the time) needed for levels 50→60 roughly equal those for 1→50. A test checks the ratio is between 0.8 and 1.25, and that level 60 is reachable in a finite number of kills.
- **Con colors:**
  - Red at +3 levels or more, yellow at +1/+2, white at even.
  - Below the player's level: blue within `1 + L/7` levels, green within `1 + L/6` more, then grey.
- **Groups:** `split_group_xp` (shares by level, +10% per extra member) is the group hook. Every kill passes a single member until groups arrive in Phase 7.

**Rationale:** Matches the CLAUDE.md rule that levels 50→60 take about as long as 1→50, with a level 2 in about five even-con kills.

## 2026-11-20 — Mob AI and threat

**Decision:**
- **AI states:** a pure state machine (`mob_ai.hpp`): idle, wander, chase, aggro (melee), flee, leash, dead, respawn. The zone applies each state's movement and attacks.
- **Aggro and assist:**
  - Mobs aggro on living, non-grey players within `aggro_radius`, scanning every 4 ticks with a staggered start.
  - Same-faction mobs with `assist` join within their `assist_radius`.
- **Leashing:** mobs leash if they get more than `leash_radius` from home, lose every target, or go 30 s without reaching melee range.
  - A leashing mob is immune ("evades") and forgets its threat.
  - It heals to full when it gets home.
- **Fleeing:** happens once per fight, below `flee_hp_pct`, for 6 s.
- **Threat:**
  - Damage adds threat equal to the damage, and abilities can add bonus threat.
  - A taunt sets the taunter to the current top plus 1.
  - Healing adds half the healed amount, split across the mobs already fighting the healed player.
  - The mob attacks the top of the list.
- **Pathing:** none yet. Zones are flat and mobs move in straight lines.

**Rationale:** Deterministic and unit-tested. Evade-on-leash prevents kiting exploits. Real pathing arrives with zone geometry in Phase 6.
**Alternatives considered:** EverQuest's no-leash behavior. Rejected: it encourages training mobs onto other players.

## 2026-11-20 — Warrior abilities, skills, and passives

**Decision:**
- **Abilities:** 16 Warrior abilities in `content/abilities.json`: 12 active and 4 passive, levels 1–56, all with original names.
  - Taunts: Iron Challenge and Warlord's Challenge.
  - Strikes: Rising Kick, Cleaving Blow and Earthsplitter.
  - Pommel Crack stuns, and fails on mobs more than 2 levels above you or immune to stuns.
  - Rallying Cry and Stalwart Resolve heal.
  - Disciplines: Bulwark Stance and Unbroken Wall (defensive), Battle Fury (offensive).
  - Provoking Roar adds threat to every engaged mob nearby.
- **Effects:** abilities are built from a small effect vocabulary: damage, stun, threat, taunt, buff, heal_pct, restore_endurance_pct, area_threat. Phase 3's spell engine extends it.
- **Timers:** a 1.5 s global cooldown applies unless an ability sets `"gcd": false` (the disciplines). Facing is not checked yet.
- **Skills:**
  - Caps are `min(max, per_level × level + 5)` from the class's unlock level. `skills.json` holds defaults and `classes.json` holds per-class overrides.
  - Skills improve through use (offense per swing; defense and avoidance per incoming attack; ability skills per use) with a chance that falls as the skill nears its cap.
  - A newly unlocked skill starts at 1.
- **Passives:** Dodge, Parry, Double Attack and Riposte are skill-driven. Their ability entries exist for display and must match the skill's unlock level.

**Rationale:** Data-driven from the start, so adding classes in Phases 3 and 4 is mostly content.

## 2026-11-20 — Death, corpses, and loot

**Decision:**
- **On death:**
  - The player loses `10% × xp_to_next(level)` of XP (none below level 6). They can drop a level.
  - Their coin and whole pack move to a corpse that persists for 1 hour in the `corpses` table.
  - The corpse is written in the same transaction as the stripped character, so a crash cannot duplicate or lose items.
- **Respawn:**
  - `RespawnRequest` (the death dialog button) revives the player at full health at their bind point, with a hard movement correction.
  - Camping out while dead revives the character at the bind point before saving.
  - Characters are bound at their starting city.
  - Phase 1 characters have no bind yet and fall back to their city.
  - A bind in another zone uses this zone's safe spot until zone lines exist in Phase 6.
- **Corpse rules:**
  - Only the owner can loot a player corpse, and an emptied one stays until it decays (a resurrection target in Phase 3).
  - Mob corpses roll coin plus up to `max_drops` items from their loot table.
  - Mob corpse loot goes to the player who did the most damage and is still present.
  - An emptied mob corpse vanishes when the window closes. Unlooted mob corpses decay after 5 minutes, empty ones after 30 s.
- **Looting:**
  - Coin is taken automatically when a corpse is opened.
  - Each loot step is saved immediately; player-corpse loot uses one transaction for the corpse and the looter.
  - Only one player can have a corpse open at a time.
  - The window closes if you walk more than 1.5× the loot range away.
- **Corpse ids:** player corpse ids are random 63-bit values chosen on the game thread, so later updates need no database round trip.

**Rationale:** The CLAUDE.md death rules, plus crash-safe persistence.
**Alternatives considered:** Letting the database assign corpse ids. Rejected: loot could arrive before the insert completes.

## 2026-11-20 — Phase 2 inventory and items are placeholders

**Decision:** Characters get a flat 16-slot pack (stacking by item `stack`) and copper-denominated coin. 10 copper = 1 silver, 10 silver = 1 gold, 10 gold = 1 platinum.
`items.json` has 26 loot and consumable placeholders. There is no equipment, and consumables can't be used yet.
**Rationale:** Looting and corpse recovery need somewhere to put things. Phase 5 replaces this with equipment slots, 8 general slots holding bags, and the bank.

## 2026-11-20 — Test zone layout for Phase 2

**Decision:**
- The Proving Flats grows to 2 × 2 km.
- 25 placeholder mob types (levels 1–60) sit in rings by level band around the safe centre, spread on a golden-angle spiral. Level 1 is about 50 m out; Grimjaw the Ancient (60) is at about 940 m.
- The data comes from `tools/gen_phase2_content.py` and is committed as plain JSON.
- Rings of short posts every 100 m mark rising danger.

**Rationale:** One zone (zone lines are Phase 6) covering the whole level range, reachable on foot, and readable at a glance.

## 2026-11-20 — Client combat UI

**Decision:**
- **Code-built HUD** (`ui/hud.gd`, presentation only):
  - Player frame and target frame, with the border and name in the con color.
  - XP bar and a 10-slot hotbar showing cooldown and GCD sweeps.
  - Ability window (K), pack (I), loot window, and death dialog.
- **Hotbar:** drag-and-drop uses Godot's `_get_drag_data`/`_drop_data`. Slot 1 defaults to Attack; layouts persist per character in `user://hotbar_<name>.cfg`.
- **Targeting:** Tab and Shift+Tab cycle living mobs by distance. Clicking picks in screen space, with no physics shapes. F1 targets yourself.
- **Keys:** R attack, 1–0 hotbar, L loot, C consider, X sit.
- **Slash commands:** /sit, /stand, /loc, /con, /attack, /target.
- **Chat:** the window gains a Combat tab.
- **Visuals:** mobs and corpses are simple capsules by model family.
- **Autotest:** `--fight N` and `--die-at X,Z` drive the same UI paths for end-to-end checks.

**Rationale:** Keeps Phase 1's UI-in-code approach, and makes the full combat loop scriptable in CI.

## 2026-11-20 — Phase checklist follows the prompt pack

**Decision:** docs/PROGRESS.md lists Phases 0-8 exactly as defined in `emberfall_prompts.md`.
**Rationale:** The initial checklist was a guess written before the phase prompts were available.

## 2026-11-20 — Login over TLS with pinned certificates; OpenSSL added (protocol v2)

**Decision:** Passwords travel only over a TLS 1.2+ TCP login service (port 7779), never over ENet.
The server uses OpenSSL 3 from the system (`libssl-dev`), which adds to the dependency list in CLAUDE.md.
The flow:
1. `HelloResult` (ENet) carries the server certificate, the login port, and a random per-connection nonce.
2. The client checks the certificate against its pin for that server address (trust on first use
   with a fingerprint prompt, like SSH; a changed certificate is refused).
3. The client sends `TlsLogin` over TLS to exactly that certificate.
4. The server verifies the password with Argon2id on the DB worker and returns a single-use ticket
   (30 s TTL, bound to that connection's nonce).
5. The client presents the ticket with `TicketLogin` over ENet.

The server generates a self-signed P-256 certificate on first start, keeps it in `data/tls/` (key
mode 0600), and logs its SHA-256 fingerprint (also shown on `/health`). The login service caps
per-IP attempts (burst 10, then 12/min) and applies whole-request I/O deadlines. It runs on 4 worker
threads with a bounded queue. The TLS-only messages use channel id 2, so the ENet channel check rejects them there.
**Rationale:** The user chose a vetted TLS library over hand-rolled crypto. Godot ships an mbedTLS
client with certificate pinning (`TLSOptions.client(cert)`), and OpenSSL on the server is a standard
package. Pinning avoids needing a CA-issued certificate for LAN and self-hosted servers.
**Alternatives considered:** Hand-written X25519/ChaCha20 in GDScript (rolling our own crypto);
a libsodium GDExtension (a native Windows build per client); ENet DTLS (lsalzman ENet has none);
CA-only verification (unusable for self-hosted servers without a domain).
**Remaining exposure:** Game traffic after login (movement, chat) is unencrypted, as in most MMOs.
(Closed in Phase 10: see "Game traffic encrypted after login".)
An on-path attacker could still hijack an already-logged-in ENet session but cannot learn
passwords. Full session encryption would be a separate decision.
**History:** CodeRabbit's Phase 1 scan flagged cleartext credentials. A LAN-only client guard and a
loopback-only Docker bind were added as stopgaps, then removed once TLS login landed.

## 2026-11-20 — Godot 4.7.2 and the Compatibility renderer

**Decision:** Use Godot 4.7.2 (latest stable at the time) and `gl_compatibility`.
**Rationale:** CLAUDE.md requires 4.3+. 4.7 writes the Windows icon and version info into the
exported .exe itself (no rcedit/wine), which makes exporting from Linux and CI simpler. The
Compatibility (OpenGL 3) renderer runs on the widest range of Windows hardware, and low-poly art doesn't need Forward+.
**Alternatives considered:** Pinning 4.3; Forward+ renderer.

## 2026-11-20 — Dependencies: FetchContent (pinned + hashed), libsodium and OpenSSL from the system

**Decision:** ENet 1.3.18, nlohmann/json 3.12.0, spdlog 1.15.3, SQLite 3.50.4 (amalgamation), and
Catch2 3.8.1 come in through FetchContent with SHA-256 hashes. libsodium (pkg-config) and OpenSSL 3
(`find_package(OpenSSL 3.0)`) come from the system packages (`libsodium-dev libssl-dev` /
`dev-libs/libsodium dev-libs/openssl`).
**Rationale:** No extra tooling to bootstrap in Docker or CI; reproducible versions. libsodium has
no CMake build, OpenSSL is security-critical and should get distro security updates, and both are
packaged everywhere. ENet and SQLite are compiled as our own targets because
ENet's CMakeLists predates CMake 3.5 (CMake 4 rejects it).
**Alternatives considered:** vcpkg manifest mode (heavier bootstrap, slower cold builds).

## 2026-11-20 — Protocol definition format and codec rules

**Decision:** `protocol/messages.json` (JSON, not YAML) is the single source. The wire format is a u16
message id followed by fields in order, little-endian. Strings are a u16 byte length plus UTF-8 with
a per-field max. Arrays are a u16 count with a per-field max. Decoders reject: overruns, oversize
strings/arrays, invalid UTF-8 (incl. overlongs/surrogates), NaN/Inf floats, bools other than 0/1,
and trailing bytes. Encoders never fail: they truncate strings on a UTF-8 boundary and clamp arrays,
so the server can never emit undecodable data. Each message declares its direction and channel, and
the server enforces both.
**Rationale:** The generator needs only the Python standard library. Strict decoding is the main
defence against malformed input.
**Alternatives considered:** YAML (needs PyYAML), FlatBuffers/protobuf (less control over GDScript output).

## 2026-11-20 — Movement: intents + prediction + reconciliation

**Decision:** Every 50 ms (one server tick) the client sends a sequenced intent: a move direction of
length ≤ 1, a facing, and its predicted position. The server applies intents with the same pure
`step_position` the client uses for prediction. A per-player input budget (one token per tick, up to 4
banked) caps simulation at one step per tick, so flooding cannot speed a player up. Two checks
trigger a reliable `MoveCorrection`: client predictions that jump implausibly between inputs
(teleport, also counted as a violation), and predictions that drift more than 2 m from the server
(desync). Checks are suppressed for 10 ticks after a correction. Snapshots carry the last applied
sequence number, so the client rewinds to the server position and replays its unacknowledged
intents. Remote players render 100 ms in the past by interpolation.
**Rationale:** CLAUDE.md says clients send intents and the server simulates. This makes speed hacks
impossible by construction, while teleport/desync checks still catch broken or tampered clients.
**Alternatives considered:** Client-authoritative positions with speed checks (EverQuest-style, easier
to cheat).

## 2026-11-20 — Client timing uses the wall clock; delta smoothing off

**Decision:** The client paces prediction steps and its server-time estimate with
`Time.get_ticks_usec()`, and `application/run/delta_smoothing` is disabled.
**Rationale:** On a high-refresh monitor (200 Hz) with the window presenting at 60 fps, Godot's
delta smoothing reported deltas about 3.3x too small, so the client simulated at ~1/3 speed (found in
Windows testing).

## 2026-11-20 — Interest management

**Decision:** A uniform spatial hash on XZ with cell size = the zone's interest radius (80 m in the
test zone). Spawn at ≤ r, despawn beyond 1.15 r (hysteresis). Spawns and despawns go on the reliable
channel; positions go in per-recipient unreliable snapshots that list only known entities.

## 2026-11-20 — Sessions and accounts (see also: Login over TLS)

**Decision:** Usernames are 3-16 chars `[a-z0-9_]`, case-insensitive. Passwords are 8-64 chars.
Character names are 4-15 ASCII letters, capitalized, unique case-insensitively. One session per
account: a new login kicks the older session (saving its character first). Five invalid tickets on
an ENet connection disconnect it, and the TLS login service rate-limits password attempts per IP.
Unknown usernames still pay for one Argon2id verify (timing equalization). Argon2id uses libsodium
INTERACTIVE limits and runs on the DB worker thread, so the game tick never blocks.
"Logout" from the world camps to character select; "Logout" at character select ends the session.

## 2026-11-20 — Abuse limits

**Decision:** Per client: 60 packets/s (burst 120) and 32 KiB/s (burst 64 KiB). Packets over the
limit are dropped, and 200 drops cause a kick. Ten protocol violations (malformed, unknown id, wrong
channel, wrong state, teleport) cause a kick. Max packet 4 KiB, 8 connections per IP, chat limited
to 1 message/s (burst 5). All values are in the config struct.

## 2026-11-20 — Character-creation options come from the server (Phase 1)

**Decision:** After login the server sends `CreateOptions` (races with allowed classes/cities,
classes, cities) built from `/content`.
**Rationale:** It keeps one source of truth until the content-sync pipeline exists (Phase 2). The server
still validates every choice.
**Alternatives considered:** Bundling a synced content copy in the client now.

## 2026-11-20 — Client UI built in code; `preload` instead of `class_name`

**Decision:** Screens are scripts that build their controls in `_ready()`; only `main.tscn` is a
scene file. Scripts reference each other through `preload()` constants rather than global
`class_name`s.
**Rationale:** Hand-written `.tscn` files are fragile, and the global class cache can be missing on a
fresh headless export. Real scenes will come with real art.

## 2026-11-20 — Ports and container layout

**Decision:** Game UDP 7777, TLS login TCP 7779, health TCP 7778. Compose publishes 7777/7779 on all
interfaces (`EMBERFALL_GAME_BIND` restricts them) and 7778 on 127.0.0.1 only. The container runs
as uid 10001, with the database, logs, and TLS identity in the `emberfall-data` volume.

## 2026-11-20 — Placeholder race names

**Decision:** Phase 1 races are Highlander, Vaelith, and Deepkin. An early draft used "Sylvari", which
is another game's race name, and it was replaced.

## Phase 17: Ranged fighting and raid entry

- **Thrown weapons stack in the ranged slot, not the ammo slot.** The phase plan said they would stack
  in the ammo slot. They stay in the ranged slot instead and are their own ammunition: the throwing axes
  already lived there (with their range, delay and stats), characters already wear them there, and a bow
  plus a stack of axes in the ammo slot would make "which one fires" ambiguous. Each throw spends one;
  the last empties the slot (stats and look refresh).
- **Ranged shots use the swing roll** (`resolve_swing`) with the archery or throwing skill as offense,
  dexterity in place of strength (`ranged_hit_range`), and no dodge, parry or riposte. Damage is the
  weapon's (plus the arrow's) times the class's `weapon_mult`, like a melee weapon. Haste speeds it.
- **Melee and ranged auto-attack exclude each other** (turning one on turns the other off); one
  `AutoAttack` message carries both (`ranged` picks which), so old intents stay simple. They share one
  attack clock: switching modes waits out the delay of the last swing or shot (review of PR #11), so
  flipping between them never adds attacks. Accuracy is the archery or throwing skill alone, not melee
  offense.
- **Raid eviction rather than refusal at login.** Logging in inside a raid dungeon is allowed, with a
  `social.raid.evict_seconds` (30) grace to join a raid; the same check covers a raid that disbands
  inside and a game master's teleport. Game masters are exempt. The way out is the dungeon's first zone
  line into a non-raid zone (where the player would have come from), else the bind point. A zone with
  no raid registry (bare unit-test zones) skips the check. The game server remembers each character's
  deadline (`RaidEvictTable`, in memory, not saved, outliving a dungeon that unloads while it is empty),
  so logging out and back in resumes the countdown instead of restarting it. A server restart does give
  a fresh grace, and so does staying away for more than an hour past due (old entries are dropped);
  both are acceptable. Deadlines compare as tick differences, so they hold when the tick counter wraps.
- **Stackable gear drops as a handful** (5-10) from loot pools; one arrow or one throwing axe was a
  useless drop. Thrown weapons cost a tenth of the old set price each, and smiths make ten per combine.


## Phase 18: Audit fixes

- **Scope.** An external audit (kept outside the repository) listed 55 findings. This phase fixes the 4
  critical and the high ones, each checked against the code first, plus the medium and low ones that are
  clear and contained. The rest are listed in PROGRESS.md for a later phase.
- **Separate send and receive limits.** ENet has one packet limit for both directions. It is raised to
  128 KiB (`EnetConfig::max_send_size`, above the largest message the protocol can encode in practice), and
  the 4 KiB client limit is enforced by the transport itself (an oversized packet closes the connection)
  as well as by the game server. ENet still reassembles an incoming packet up to the 128 KiB host limit
  before the transport refuses it; what a peer may buffer is capped by maximumWaitingData (64 x the
  receive limit, about 260 KiB).
- **One transaction for corpses and saves.** Corpse writes join the save carry and go out through
  `apply_batch` with characters and listings, rather than in their own transactions behind them. A row
  whose character was deleted meanwhile is skipped there instead of failing the whole batch.
- **No escape from a fight.** Camping in combat is refused (the client stays in the world when the
  `LogoutResult` says no). A kick of a character in combat lingers like a dropped connection, except during
  a shutdown. Another character of the account may enter only once the linger ends.
- **A charm keeps the fight's credit.** Phase 12 cleared `damage_by` and the guards' share when a mob was
  charmed (a charmed mob "forgets its fight"). That let a charmer take any wounded mob's credit by
  charming and releasing it, so the record is kept now; only threat is cleared.
- **Bosses always reset whole.** A mob with specials heals fully when it leashes home, even when its foes
  vanished (feign death). Its enrage and adds reset as it leashes, and keeping its wounds would make a
  feign death a free way to strip those.
- **Sight for melee.** Melee, proximity aggro and assist calls need a clear line (`segment_clear`), checked
  only within 1.5x reach for chasing mobs to keep the tick light. A mob in reach but behind a wall walks
  round it, and the time it spends there counts toward giving up the chase.
- **Hashing off the database thread.** Argon2id runs on the login service's worker threads (bounded by the
  per-address cap of 8 and 16 workers) and holds one of a few server-wide hashing slots (half the cores,
  1 to 4), so 16 at once cannot exhaust memory; a worker waits at most a second for one, then answers
  "busy" and is free again. The database job only reads or stores the account. A
  registration whose wait timed out is cancelled if it has not started yet, so it does not create the
  account later. One that was already being stored when the wait ran out may still create it: the client
  was told "busy", and a retry then says the name is taken (signing in works). That is rare and harmless.
- **Version 0.11.0, protocol v22.** No message changed shape, but an 0.10 client does not understand a
  refused camp: it would return to character select while the character stays in the world. So the
  protocol version moves on and older clients are told to update.
- **Login connections per address: 8, with 16 workers and a 3 s deadline.** A cap of 2 refused players
  behind one address logging in together (the live test's bots on 127.0.0.1 showed it). Idle sockets are
  bounded by the per-address rate limit (0.2 a second after a burst of 10) times the deadline: well under
  one socket per address on average, so it takes many addresses, not two, to keep the workers filled.
  A burst is the exception: two addresses can each open 8 at once (their burst of 10 allows it) and hold
  all 16 workers for up to one deadline (3 s), after which the refill rate keeps them from doing it
  again for about 30 s (the six tokens a second burst needs). A non-blocking login server would remove the limit altogether (not done).
- **A login re-reads the account when its ticket is redeemed.** The TLS login reads the account, and a
  ban, mute or admin change can be stored between that read and the ticket's redemption. Rather than
  rely on updating waiting tickets alone (a bounded cache that could drop an entry), the game server
  reads the account again before completing the login and uses its current restrictions; a failed read
  refuses the login. The recent-restriction cache in the ticket store stays as a second line.

## Phase 19: The rest of the audit

- **A non-blocking login service.** Phase 18 could only bound the blocking design (a thread per
  connection). Now one I/O thread drives every TLS connection with `poll` (OpenSSL in non-blocking mode:
  `SSL_accept`/`SSL_read`/`SSL_write` return on want-read or want-write), and the auth workers (4) do only
  the slow part. A connection costs a socket; up to 1024 at once (`max_connections`), 8 per address, the
  rate limit and a deadline at every stage. The class keeps its interface.
- **Logins name a live connection.** The ticket store keeps the nonces of game connections waiting to
  log in (a move-only `NonceLease` in each session), and `AuthService` refuses any other before hashing.
  Tracking is on only when a game server runs (the TLS tests drive the login service alone).
- **Failed-login backoff per address and account: 5 failures in any 10 minutes lock that pair for 60 s.**
  Keyed by address too, so nobody can lock an owner out from elsewhere by guessing wrong on purpose; it
  still slows guessing from any one address. Checked before any hashing; a success clears it.
- **A failed character-list read is retried, never sent.** `list_characters` returns nullopt on a failed
  read (an interface change); the game server asks again a second later.
- **Failed reads are not "nothing there" (PR #13 review).** `read_account` returns a status (an error is
  "the server is busy" and no failed-login count; `find_account` stays as a wrapper), and `load_corpses`
  returns nullopt on a failure. A failed corpse load keeps the world closed ("still being set up") and is
  read again in 10 s: letting players in first would let a corpse made meanwhile be loaded twice.
- **A login's time runs from when it is queued.** The worker gets what is left of `auth_timeout` (nothing
  once it ran out in the queue: no hashing or account creation), a closed connection's queued request is
  dropped, and an answer after the connection's deadline is not sent. A worker already on a request
  starts nothing new once its time is up or its connection closed: no hashing, no account creation, no
  ticket. The account write and the timeout race for one claim, so a client told "busy" never gets an
  account made behind its back; a write that won the claim finishes, and an account made too late for a
  ticket is answered "Account created. Please log in." A connection waiting on its login is polled for a
  hang-up and closed at once, and its request is dropped from the queue if no worker has taken it yet. The close and each side effect (the account read or write, a failed-login
  count, the ticket) share one atomic (`LoginCancel`): a close first means the effect never starts; a close
  during it lets it finish. A connection can still close just after its ticket
  is issued, so the login service withdraws the ticket of any answer it does not send in full (a closed or
  timed-out connection, or shutdown) rather than leaving it to expire. Each poll cycle handles hang-ups
  before the workers' answers, and an answer is not written once a hang-up is pending on its socket, since
  a write that lands in the socket buffer proves nothing. A client that goes in the instant after that
  check is no different from one that leaves after reading its answer. Its ticket simply expires
  unredeemed. A right password wipes the failure count only together with the ticket, behind the same check,
  so a login refused as too late or cancelled leaves the backoff in place.
- **A half-close on the login stream is a hang-up.** TCP shows a client that closed and one that only shut
  its sending side the same way (a FIN) until a write fails, and a write that lands in the socket buffer
  proves nothing. So the rule is that a login client keeps both sides open until it has read its answer.
  The C++ client, the bot and the Godot client all do.
- **The auth deadline is a budget, not a guarantee.** The checks against it only avoid starting work that
  is no longer wanted, and the clock can always pass just after a check. The guarantees come from elsewhere:
  - the waiter and the database job's claim decide whether an account is made, so a client told "busy" never
    gets one;
  - the I/O thread delivers an answer or withdraws its ticket.
  Each side effect's deadline check sits inside its cancellation bracket (`Effect`), next to the hang-up
  check, so the database job, the wiping of the failure count and the ticket are all started before the
  deadline or not at all.
  A wrong password counts toward the backoff even when the deadline passed during the hash. Gating it on
  time would let a flood that slows logins buy uncounted guesses.
- **The health endpoint is local by default** (`health_bind` 127.0.0.1). Docker's `server.json` sets
  0.0.0.0 inside the container, and the compose file maps it to the host's loopback only.
- **Earned faction standing is capped by what shows** (true race's start plus earned stays within
  -2000..2000): no hidden reserve. An illusion changes what a faction sees, not the cap.
- **Abandoning a quest hands back its gifts** (what is still in the pack or the bank), so accepting and
  abandoning cannot mint them. Gifts must be no-trade (the content checks it), so those are the only
  places one can be; a destroyed or sold-off one is simply gone. Gifts must also have no vendor value, so
  selling one and accepting again mints no coin. A lore item may appear once across a quest's gift and
  its rewards together (a carried lore gift would block the same item as the reward).
- **A feared mob cowers at its leash edge** rather than being driven across the zone; the fear still
  holds it. One a chase already carried past the leash may run back toward home, never farther out.
- **A path too long for one search window** returns the part the window covers, heading for the goal;
  mobs re-plan as they move, so long trips work in steps.
- **Version 0.12.0, protocol v22 unchanged:** no message changed, and 0.11 clients still work with this
  server (they lack only the client-side fixes).

## Phase 20: Raid roles and loose ends

- **Main tanks are three ordered slots, plus one puller** (`Raid::tanks`, `Raid::puller`; schema v13 adds
  `raids.tank1..tank3` and `raids.puller`). Three is what a raid uses in practice: a main tank and the
  ones who take over in turn. Slots stay put when one is cleared, so "main tank 2" keeps meaning the same
  person. `/maintank NAME` with no slot takes the first free one; naming someone already in a slot moves
  them (never two slots). Only the raid leader names them, as with the main assist. Roles are dropped
  for anyone who leaves the raid, at the same points as the main assist (a group removed, reconcile,
  restore).
- **`/tmt [1-3]` targets a main tank** (with no number, the first one here and alive), for healers. It goes
  through the zone's ordinary `set_target`, so the target must be in view, as for `/target`.
- **Main tanks may mark targets**, beside the raid leader and main assist: the tanks are the ones who
  pick up what is marked. The puller has no other power; the role is there to be seen (raid window
  tags MA, MT1-MT3, PL).
- **RaidState carries the roles as four names** (`tank1..tank3`, `puller`; protocol v23), not a role field
  per member: the slots are positional and a name per slot says so directly.
- **A boss's on-hit effects land on a pet that tanks it** (audit H10's remainder). Its procs go through
  `mob_cast_pet`: resisted against the pet's resists and level, damage dealt with `damage_pet`, the
  lasting part placed with the boss as caster. A DoT cast by a mob keeps ticking while that mob lives
  (one cast by a player still ends when the player leaves), and a feared pet runs from the mob that
  feared it. Rampage swings at a player or a pet on the hate list. A rampage swing at a pet fires no
  on-hit effects of its own (as with players).
- **The smoke bot rests** below 60% health between fights and stands at 95%, when hurt while sitting, or
  after a minute. Deaths to level-appropriate mobs were the smoke test's only flake.
- **Wall tiles block line of sight exactly:** `tiles_clear` walks the grid cell by cell, and a segment
  through the point where two wall tiles meet corner to corner is blocked. The quarter-cell samples it
  replaces could step over a corner.
- **An input's sequence number covers no more steps than the ticks that passed** (plus 20, a second of
  jitter), so a jump in the number cannot widen the teleport check.
- **A dead logout to a bind in another zone** moves the character there with no EnterWorldResult and no
  save of its own (`Session::leaving`); `leave_world` saves once.
- **Raid announcements:** reconcile names a new leader only when the lead passed (`RaidChange::new_leader`);
  a group that broke up is announced as "A group has left the raid." A removed group hears it once.
- **Smaller fixes:** the TLS key's PEM is wiped once the login server's context holds the key; the
  client-side TLS calls retry on EINTR and check `SSL_new`; a failed migration rolls back its step and
  closes the database (a throwing constructor runs no destructor); the client walks its meshes for the
  hidden look only when that changes, and material-less clutter shares one material.
- **"Clear" is a reserved character name** (PR #14 review). `/raidassist`, `/maintank` and `/puller` take
  `clear` where a name goes, so a raider called Clear could never be given a role. New characters cannot
  take the name; the check is only at creation, so one who already has it can still be named in
  `/ignore` and `/gm ban`. For such a character, `=NAME` always means the raider NAME and never the
  keyword (names are letters only), and the raid window's role buttons always send that form.
- **A line of sight that grazes a wall-tile corner is blocked** when either side tile is solid. Crossings
  within 1e-6 of each other in segment time count as one corner: a millionth of the segment's length, far
  below the noise in positions, and any smaller and rounding could slip a ray between two tiles that touch
  corner to corner.
- **A mob spell's stun lands** on the player or pet it hits (PR #14 review). A stun is no lasting effect
  (no buff line holds it), so `force_effect` dropped it; mob spells on players had the same gap since
  Phase 18, unnoticed because no shipped mob spell stuns. It follows a player's stun on a mob: the
  target's level cap (failing with a StunFail event) and a pet's stun immunity hold, a short stun never
  cuts a long one, a stunned player's cast is interrupted, and the event reports the whole ticks of the
  stun that stands (a longer one already held included; a player's stun on a mob now reports the same).
- **Line of sight checks both end cells first**, so rounding that ends the grid walk a hair early cannot
  skip a wall in the last cell (PR #14 review).
- **Version 0.13.0, protocol v23, schema v13.** RaidState changed, so clients and servers must both update;
  the server upgrades the database in place.

## Between phases: faster checks (2026-12-03)

- **Unit tests run in parallel** (`ctest -j`). Each Catch2 test case is its own process with its own temp
  files and ports, so they were already independent; 448 tests pass at `-j16`. Under ASan a test that
  loads the content takes about 6 s, so the serial ASan suite took 38 minutes on a 30-thread machine and
  25 on a CI runner; in parallel it takes about 4 minutes on that machine.
- **CI is split into parallel jobs** (content checks, release build and tests with the simulators and the
  load test, ASan unit tests, ASan live and smoke tests, fuzzing, client e2e, Docker, Windows export). A push
  waits for the slowest job instead of the sum of every step (about 70 minutes before). Each compiling job
  builds only the targets it runs, so two jobs that both need the release server each compile it; that
  costs runner minutes, not wall time. No build cache yet: the builds are a few minutes each.
- **`tools/scripts/full_check.sh`** is the local pre-PR check, run side by side (about 14 minutes, against
  about 80 one stage at a time). The load test runs alone at the end because its p99 tick limit would be
  unfair on a busy machine. Each server-based stage gets its own ports.
- **The full check's unit tests run at low priority** (`nice -n 10`, a third of the threads). The live, smoke and
  client tests beside them judge their bots in real time (a one-second re-login must see snapshots), and on a
  machine already busy with other work the unit tests at full width starved them into false failures.
- **Server start-up waits are a 30-second deadline by the clock**, each health request capped at the time left,
  in both `live_test.sh` and `smoke_test.sh` (PR #15 review): a fixed count of attempts could stretch to
  minutes if the health port accepted connections but never answered.

## Phase 21: Fair play and feel

- **Recast timers run on while offline; buffs do not.** A recast timer is a wait on the player; letting it
  run while they are away is what players expect, and it cannot be abused (logging out never makes a
  timer shorter than staying in). Buffs stay frozen as before: a 30-minute buff paid for in mana is not
  lost to a short break. The offline time is the server's wall clock now minus the `last_saved` stamp (the
  column existed since Phase 1 but was only written, never read). The stamp is taken in `snapshot()` with
  the server's test wall-clock offset, so tests can move time; a clock that went backwards counts as no
  time away, and a record with no stamp (0) keeps its timers as saved.
- **The facing check applies only on the move.** Classic EverQuest required facing for melee, but here the
  server turns a standing player toward their target and every client draws that, so a standing check
  could only fail where the player cannot see why. What was really wrong is running away from a mob with
  auto-attack on and still hitting it behind you. So a player is "moving" while their last applied input
  had a move, and only then must the target lie within `facing_arc_degrees` (180, a half circle: anything
  ahead of the shoulders) of their yaw. The melee swing waits (it is not spent) and warns at most every
  3 s, like the range warning; ranged auto-fire warns once a shot; an ability fails with its own message.
- **Which abilities need facing:** by default the weapon attacks, meaning non-spell, non-song,
  enemy-target nuke, cc, debuff and dot abilities (kicks, bashes, strikes, shots, poisons). Spells, songs,
  taunts (utility) and everything friendly or self-target do not; a caster can cast while running past.
  An ability can override it with `"facing"` in its JSON, so no content had to change.
- **Input redundancy in each MoveInput, not a separate resend.** Each `MoveInput` carries the up to 3
  inputs before it that the server has not acknowledged (`recent`, newest first: seq-1, seq-2, seq-3).
  The server fills only a real gap (seqs between the last one queued and this one) and only from that
  list, each recovered input stepped plainly (no prediction, desync or plausibility check: there is no
  prediction to compare with) and always within the same queue cap and input budget, with room kept for
  the real input. So a client cannot use `recent` to move faster: a gap it fills is steps it would have
  taken anyway, and a longer gap is handled as before. 3 covers a burst
  of lost packets at 20 Hz (150 ms) for 3 x 12 bytes a packet.
- **clang-tidy in CI uses clang-tidy 18** (Ubuntu 24.04's), against the fuzz preset's compile commands
  (that preset already builds the server, bot and balance simulator with Clang; configuring is enough).
  Locally thor runs LLVM 23; both are clean. `WarningsAsErrors: '*'` in `.clang-tidy` makes any finding
  fail, locally and in CI; a noisy check is turned off in the file with a reason, never ignored.
- **F7 for `/tmt`:** F1 is self and F2-F6 the group; F7 is the next free key and sits beside them.
- **`/tmt` targets only a main tank in sight** (PR #16 review). Targeting anything needs it in the player's
  interest set (the client must be able to draw it), and a healer cannot reach a tank that far anyway; so a
  tank here but out of sight is skipped (the next one in sight is taken) and the player is told it is too far.
- **Only a login takes offline time off recast timers** (PR #16 review). A zone change goes through the same
  record path; its snapshot is current, but the wall clock's whole seconds could still shave up to a second
  each time.
- **`facing` is refused on spells and songs** (PR #16 review) rather than checked there: only the class-ability
  path checks it, and casters are meant to cast on the move.
- **Version 0.14.0, protocol v24, schema v13.** MoveInput changed, so clients and servers must both update.

## Between phases: the TLS hang-up test flake (2026-12-05)

- **The test was wrong, not the server.** "TLS login service leaves no ticket for clients that hang up" failed
  once in CI (one ticket left of 16). Its clients send a login and then `shutdown(SHUT_WR)`, and it expected the
  server to see every hang-up before writing the answer. That holds only if the client thread runs its
  `shutdown` before the login finishes. A thread paused in between (a busy CI runner under ASan, other tests
  beside it) lets the whole login run first: the worker issues the ticket with the connection still open, the
  I/O thread finds no hang-up pending in the Write state (`peer_hung_up`), writes the answer and clears the
  connection's ticket as delivered, and only then does the FIN arrive. Made certain on thor by pausing the
  first client 300 ms before its `shutdown`: the old check failed every run (`1 == 0`). Without the pause it
  happens on its own under load: with 60 runs at once on thor's 30 threads, a third of the runs had one to three
  answers delivered before their hang-ups, each a failure of the old check.
- **That ticket was delivered, so it stays.** The answer sits in the client's socket, and a half-closed client
  can still read it; TCP gives the server no way to tell this client from one that has hung up, short of an
  acknowledgement the protocol does not have. Revoking delivered tickets would break real logins, and a
  ticket that is never redeemed only lives its 30 s, single-use and bound to its connection's nonce. The
  server's rule stands as written in `drive`: a hang-up seen before the answer is written withdraws it.
- **What the test checks now:** once every connection has closed, each client reads whatever answer it got;
  every ticket a client received must still redeem (the server took back no delivered ticket), and after those
  are redeemed the store must empty (no ticket for an answer that was never delivered). A new test pins the
  late interleaving itself: a client that hangs up only after its answer was written keeps a good ticket.

## Phase 22: Spell visuals

- **Looks go by spell line, not by name.** effects.json `lines` keys on `stack_group`, so every rank of a line
  (and a new rank added later) shares its look without a new entry. A by-name `spells` entry still wins, for
  the few spells that are their own thing (Call Lightning, Hailstorm, Rain of Cinders).
- **"projectile" names how a spell travels**: a projectile, a beam, a strike from the sky, or an empty string
  for nothing. One key instead of three keeps an override to one line.
- **A point-blank area spell flies nothing.** A bolt from the caster to the first target of a spell that
  explodes out of the caster looked wrong. Range 0 with a radius is the server's own test for "centred on the
  caster".
- **One ring per cast, from messages the client already gets.** No new message: the first area event from a
  (source, spell) pair draws the ring, and more within 600 ms are the same cast. The server sorts an area's
  hits by distance from the centre, so the first event is the centre target, whether it takes the spell,
  resists or evades. A point-blank cast also rings its caster when its `CastEnd` reports it went off, so a
  spell that hits nobody, or sends no combat event, still shows its reach. An instant point-blank spell that
  hits nobody draws nothing: it has no cast to end.
- **Icons are composed at run time, not drawn as files.** Hundreds of spell and item icons as SVG files would
  be hard to keep in step with content. Instead gen_icons.py writes the glyph shapes once (icon_glyphs.json),
  and the client composes glyph, sigil, pips and gem into an SVG and rasterises it at twice its shown size,
  cached by what it shows. A new spell or item gets a fitting icon with no art.
- **Weapons are drawn by their name's last word** (Iron Greataxe, Bronze Rapier), falling back to the weapon
  skill for named weapons. The skill alone cannot tell a rapier from a dagger.
- **Fades go through the material's alpha.** The client runs the Compatibility renderer, which ignores
  `GeometryInstance3D.transparency`. Each fading effect takes its own copy of the glow material: a little
  more memory per effect, against shared materials whose fade would show on every effect at once.
- **Weapon trails find the tip from the meshes** (the bounding-box corner farthest from the hand). No
  per-weapon data is needed, so every weapon model, and any added later, trails from its tip.
- **A ban's or mute's time left rounds up to the minute.** Whole seconds made a week-long ban read "6 days 23
  hours" a second later; the notice is for people, and a minute is the finest unit they care about.
- **Version 0.15.0, protocol v24, schema v13.** A 0.14.0 server works with this client.

## Phase 23: Spell sprites and sounds

- **Sprites are white shapes in the alpha channel, tinted at run time.** One flame sheet serves every fire
  effect and one spark sheet every school's sparks, in the colour effects.json gives. A per-colour sheet
  would multiply the files for no gain. A fire's hot heart comes from a colour `ramp` its particles pass
  through as they live (pale yellow, orange, deep red), not from the sprite.
- **Flipbooks play once over a particle's life** (`anim_speed` 1, no loop), so each sheet is drawn as a life:
  a flame flares and sinks, a puff swells and thins, a frost crystal turns and shatters, a glint shrinks.
  Frames also carry the fade, so sprite particles need no fading colour ramp.
- **The generator owns the sprite manifest** (`client/data/fx_sprites.json`: file, grid, size relative to a
  plain spark, upright or turned), like `icon_glyphs.json`. Content names sprites; the validator checks the
  names against the manifest and the files on disk.
- **Plain sparks stay the fallback.** An effect without a sprite, or naming one that is missing, draws the
  Phase 9 spheres, so a new effect needs no sprite and a bad name never breaks a fight.
- **Lightning is one tall camera-facing quad** (billboard turning about the vertical) showing one of four
  drawn bolts, flickering between them; a jagged chain of cylinders could not show glow or branches. Its
  lower end passes through the target's body, as a real strike would.
- **An area spell lays a rune circle** whose outer ring is exactly the spell's radius, turning a little as it
  fades. It is flat: on steep ground part of a large circle sinks into a slope. A projected decal would hug
  the ground but costs a decal pass the Compatibility renderer does not have.
- **Sounds are synthesised, like the Phase 8 set** (sine, noise, filters, crackle and chimes in
  `tools/gen_sounds.py`), so they are original and CC0 and `--check` keeps them in step. Each school gets its
  own cast and impact instead of one pair pitched six ways.
- **A look may bring its own sound.** audio.json `effects` maps an effect id to an impact sound, and a spell
  whose line or own override travels or lands as that effect plays it (lightning thunders, a smite rings).
  The map follows looks rather than names, so every rank of a line, and new ones, sound alike.
- **One sound per spell application.** The server sends one event per target and per effect (a nuke's damage
  and its snare, each target of an area spell). The client plays a caster's impact for one spell once within
  300 ms; a recast is never that quick, so every cast still sounds.
- **Version 0.16.0, protocol v24, schema v13.** No server change; a 0.14.0 or 0.15.0 server works with this
  client.

## Phase 24: Day, night and weather

- **The clock is the wall clock, not a counter.** Game time = unix seconds x 1000 / `real_ms_per_game_minute`
  + `epoch_minute` + a GM offset. Restarts keep the time with nothing saved, and every zone agrees. A GM
  offset lives in memory only: a restart returns to the true time.
- **A GM's `/gm time` only moves forward** (to that time today or tomorrow), so the day count never runs
  back and no weather spell repeats. The one exception is `/gm time reset`, which returns to the true time
  and so may move back past days and spells already seen. It is the way out of a GM's changes, so it puts
  the world back as if they never happened rather than keep the forward-only rule.
- **Weather is a pure function** of the zone id and the spell number (FNV-1a and splitmix64), weighted by
  its climate's odds. Nothing to save, the same after a restart, testable, and neighbouring zones differ.
  A GM hold is in memory only.
- **Climates come from biomes,** with a zone's own `climate` to override; content checks a dungeon never has
  one. Every zone under a sky must end up with a climate, or the server refuses the content: a new biome is
  mapped in rules.json `world.biomes` (an unmapped one would silently mean clear skies forever).
- **The server tells, the client draws.** WorldTime carries the minute and the clock rate; the client runs
  the clock between messages and the server re-sends every game hour to keep it in step. Changes fade over
  20 s, except on entering a zone and after a GM clock jump.
- **A newcomer sees what the zone was last told,** not a fresh calculation, so everyone in a zone sees the
  same sky even in the second before the tick announces a change.
- **Lighting moves in steps.** The sky's radiance map re-renders whenever its parameters or the sun change,
  so the cycle updates every 2 s (every 0.5 s during a fade). At 3 s per game minute a step is invisible.
- **Darkness through the sky's contribution.** Outdoor zones take their ambient light from the sky, and the
  Compatibility renderer then ignores `ambient_light_energy` (it mixes a colour ambient with the sky's by
  `ambient_light_sky_contribution`). The cycle sets the ambient colour to black and the contribution to the
  hour's and weather's level, so 1 is the zone as built and night and storms are darker. Both are per-frame
  uniforms: no radiance re-render.
- **Lamps are found by name.** Every lamp post and brazier prop already has an OmniLight3D called "Light";
  the cycle scales each by the hour's `lamps` level from the energy it was built with.
- **Precipitation is world-space CPU particles around the camera,** re-centred ahead of it every frame;
  each particle is born anywhere in the column and fades in and out, so moving or turning shows no edge and
  nothing pops. CPU particles because the Compatibility renderer's GPU particles are limited on the Intel
  driver this is tested on. A new layer is placed at the camera and restarted so its head start (preprocess)
  falls around us, not at the zone's origin.
- **Weather sounds use a channel,** like music and ambience: one loop at a time, crossfaded, louder with
  strength. Thunder is a one-shot after each flash.
- **Version 0.17.0, protocol v25, schema v13.** The new message needs a 0.17.0 server and client together.

## Phase 25: Roads, rivers and waystones

- **Rivers are terrain, roads are paint.** A river changes where you stand, so it is server geometry
  (`Terrain::ground` carves it, the client mirrors it exactly, and it is in the layout hash). A road
  changes nothing you can feel, so it is client drawing only, like props' looks: no server code and no
  hash change for it.
- **Protocol v26, though no message changed.** A client with other geometry only records a layout-hash
  mismatch; it does not tell the player. A 0.17.0 client would predict flat ground over the new rivers
  and bridges and be corrected all the way across, so the version is bumped and an old client gets the
  handshake's clear "please update your client" instead. Zones without rivers or bridges hash exactly as
  before.
- **The river's profile** is a parabola from `level - depth` in the middle up to `level` at the water's
  edge, then a smoothstep from `level` up to the ground over the bank. It is continuous with the ground at
  both ends, never raises the ground (`min`), and needs only the distance to the river's line.
- **A segment index for river distances.** A river crosses its whole zone, so its bounding box rules out
  nothing; the client keeps, per river, a 16 m grid listing the segments within the carve's reach of each
  cell, so the terrain mesh and every height lookup check a few segments, not ~100. Distances within the
  reach are exact (tested against a full search); past it only "at least the reach" matters.
- **Bridges are rectangles with a deck height** rather than meshes the server knows: walking uses
  `max(ground, deck)` on the deck. The generator sets the deck just above the higher bank where the road
  meets the river, so stepping on is smooth and the river runs below.
- **A finer terrain grid only where there is a river.** A channel 10-14 m wide is lost between 5-7 m
  samples, so river zones sample about every 3.5 m inside the zone and twice that in the skirt (the skirt
  needs no channel detail). Building such a zone takes about 0.7 s longer on the Linux test host.
- **The river's water is a ribbon at its level that runs on under the banks** (60% of the bank's width):
  the terrain mesh is coarser than the carve, so a ribbon cut at the exact waterline would leave gaps;
  the ground hides the rest. Foam is drawn near the ribbon's waterline, streaming with the current, which
  runs faster mid-channel.
- **One mask for roads and rivers.** At most 1024 pixels a side (about a metre each), painted once when a
  zone loads (40-65 ms on the test host): R dirt path, G street, B near a river (its banks' shore band),
  A its water. The terrain shader reads it for the road layers and to keep the shore band to the river's
  banks (a zone-wide shore level would turn every low meadow to mud); clutter placement reads it to keep
  grass off roads and out of water.
- **The generator keeps the old random draws.** New roads and rivers use their own random stream, and
  props are dropped from roads and rivers after the old scatter rather than scattered anew, so every
  mob camp, quest spawn and prop away from the routes stays exactly where it was. Camps that a river
  would cross are moved straight out of it.
- **Rivers only where there is no still water.** The swamps and the shore keep their water sheet; a
  river's water level would fight it. Four zones got a river: the Emberglade, Briarwatch Wood, Hollowpine
  Forest and the Shattered Steppe.
- **City streets are hand-placed,** around each hand-built scene (gate to plaza, the waystone, the docks):
  a generator would have to know the houses.
- **Generated stone, bought wood.** The waystone and the gateway are box models from tools/gen_models.py
  (ours, CC0), with an emissive rune material; the signpost is the Polyfork kit's. The zone-line glow box
  became a veil of added light along the line, which hides nothing behind it.

## Phase 26: Login and town look

- **The font file is written by hand.** fontTools is not installed here, on the build host or in CI (CI
  installs only numpy and PIL), so `tools/gen_font.py` writes the TrueType tables itself: head, hhea, maxp,
  hmtx, loca, glyf, cmap (format 4), OS/2, name and post (format 3, no glyph names). The file is
  byte-for-byte reproducible (a fixed timestamp), so `--check` compares bytes.
- **Glyphs are drawn, then traced.** Each letter is a few broad-nib strokes, serifs and spurs, swept and
  filled on a 1-unit grid, then traced and simplified into outlines. Overlapping strokes merge for free and
  there is no curve maths to get wrong; the cost is straight-segment outlines, invisible at title sizes.
- **Small capitals for lowercase.** A display face for titles and names reads best in capitals, and a
  second alphabet of lowercase letters would double the drawing for little gain.
- **Frames are drawn at twice their size and imported as Images,** wrapped at run time in an ImageTexture
  that reports half its pixel size. The theme's margins stay in UI pixels while the art stays sharp at
  1440p and 4K (the UI scales from 1280x720).
- **The theme goes into the default theme.** Godot passes a theme down only through Control and Window
  parents; every screen and the HUD sit on CanvasLayers, so the Phase 9 theme set on the root window never
  reached them. `GameTheme.install` merges it into the default theme every control falls back on, so it
  applies wherever a control sits, with no change to the scene layout.
- **Game windows keep their own margins.** The drawn frame's padding (12) made the social windows taller
  than the room they were laid out for; a window takes the frame but keeps its old padding (at least 8,
  clear of the ring). Tab panels stay flat: a studded frame inside a framed window was too heavy.
- **Silhouettes are filled in numpy, not by Pillow.** Pillow's polygon filling differs by a pixel along
  some edges between versions (CI's Ubuntu 10.2 against 12.x and 13.x elsewhere), which `--check` caught.
  The backdrop's profiles are filled per column and its towers, houses and pines by a small scanline
  fill at pixel centres, so every machine draws the same pixels.
- **No protocol change.** The loading screen's subtitle uses the zone kind and levels the server already
  sends, so the version is 0.19.0 with protocol v26, and old and new clients and servers mix.

## Phase 27: HUD look

- **One fill texture for every bar.** The fill is drawn near-white with its sheen and shade, and each bar
  tints it with StyleBoxTexture's `modulate_color`: health red, mana blue, a cast purple that turns red
  when interrupted. A texture per colour would have meant a dozen images and a new one for every new bar.
- **The fill's inset is in the image.** A ProgressBar draws its fill over its whole height, on top of the
  trough's rim, so the fill image is transparent for 2 pixels round its edge and its slices cover that.
  Bars thinner than the slices (the group window's 7-pixel bars) shrink their top and bottom slices to
  half their height rather than growing every group row by a pixel.
- **The con colour is a jewel, not the frame.** Phase 2 coloured the target frame's border by con. The
  frame is now a texture: tinting it would tint the bronze. A jewel tinted to the con beside the name
  (and the name in the con colour) keeps the frame alike for every target.
- **The tray and the bezel lie outside what they frame.** The hotbar tray's padding and the minimap's
  bezel sit outside the rectangles the slots and map used before, so nothing around them moved and the
  map keeps its 180 pixels and range. The window-fit check now measures the minimap with its bezel.
- **A clockwise sweep.** A cooldown's shade unwinds clockwise from twelve o'clock, as in most games of the
  kind, instead of draining down: the polygon is a wedge clipped to the slot with Geometry2D (a circle on a
  spell gem), and its pure helpers are unit-tested.
- **Tabs change everywhere.** The drawn tabs are the theme's, so the settings, journal, map and chat tabs
  all take them; their padding was narrowed to 7 pixels so the chat's seven tabs still fit its width.
- **Buff icons stay flat.** Their blue and red rims say help or harm at a glance; a bronze socket would
  hide that, so they are left for later art.
- **No protocol change.** Version 0.20.0 with protocol v26; old and new clients and servers mix.

## Phase 28: Sound pass

- **Generated, like the rest of the generated audio.** The login theme, the four new ambiences, the snow
  steps and 24 creature voices come from `tools/gen_sounds.py`, so they are original, CC0 and checked in
  CI (`--check`) like the other sounds. Only the creature sounds the RPG Sound Pack already had, which was
  downloaded in Phase 9, are recorded; nothing new was downloaded.
- **numpy for the new sounds.** A 53-second theme and 24-second loops are too long for the per-sample
  Python of the older sounds, so the new ones use numpy (CI already installs it for the textures). Noise
  beds are shaped in the frequency domain, which makes them repeat with no seam; anything that runs past a
  loop's end wraps to its start; and the theme's reverb is a circular convolution, so its tail lands at the
  start too. Randomness still comes from Python's seeded `random`, which is the same on every platform, and
  `--check` still allows two steps of difference per sample.
- **The theme on the music channel.** It plays from the login screen through character select and create
  and the loading screen, and the zone's music crossfades over it. Moving between menus does not restart
  it, because the menus set the same event and the channel ignores a repeat. It replaces the old 8-second
  pad that played under the login form; that pad stays as the default ambience for a zone the table does
  not name.
- **Voices by model, falling back on the body.** The client knows a mob by its model, not its template, so
  `tools/sync_client_content.py` works out each model's voice family from audio.json's `models` table
  (wolves, rats, birds, skeletons, ogres...) or else its mobs' `body` (animal, insect, undead...), and
  writes it into the client's copy. A new mob drawn by an existing model needs nothing; a new model gets
  its body's voice. Humanoids have none, because a growl from a bandit would sound wrong and the game has
  no recorded speech. The `models` table wins over the body on purpose: a few mobs are humanoid by body
  (they carry weapons and act as humanoids) but are drawn as beasts: the skulks on the rat-kobold model and
  the mirefolk on the bog fiend. Those get the voice their look suggests. Summoned pets (pets.json) are
  worked out the same way, so the spirit wolf howls like the other wolves and a bone thrall rattles.
- **When a mob speaks.** As it first strikes in a fight (melee, an ability, a shot, or a spell, whether it
  lands or is resisted) and as it dies, a summoned pet included; a fight ends after 20 seconds without a strike. Speaking on every hit would bury the combat
  sounds. A family without its own death cry uses its aggro sound pitched down.
- **From where the mob stands.** Voices play from a pool of eight 3D players, which fade with distance (out
  to 45 metres) and pan with the camera. The older combat sounds stay flat, since they are about you. The
  pitch follows the mob's scale, so a hatchling is shriller than a drake, held between 0.7 and 1.4 so
  nothing becomes a chipmunk or a drone.
- **Ambience by biome.** Emberhold and Cragmouth (town and mountain) get the town loop. The shore gets
  waves and gulls, and at night waves with crickets rather than the plain night loop. The steppe gets the
  plains. The badlands, the tundra and the peaks get the highland wind, replacing the cavern echo that the
  tundra and the peaks had. The ash lands and the wastes keep their rumbling cavern loop.
- **No protocol change.** Version 0.21.0 with protocol v26; old and new clients and servers mix.

## Phase 31: Dungeon camera and light

- **Fade what is in the way, in the shader.** Whatever of the dungeon's stone, timber and fittings lies
  within 1.4 m of the line from the camera to the player's head, in front of the head, is dropped in a 4x4
  ordered dither (`dungeon_occlude.gdshaderinc`). A screen-door fade needs no transparency sorting, no
  per-piece bookkeeping (the walls and columns are MultiMeshes) and no ray casts. Godot's global shader
  values carry the camera and the head (`project.godot` `[shader_globals]`); outdoors `occlude_on` is 0.
  At most 85% of a piece goes, so its outline stays in view.
- **Not on the floor.** A `discard` anywhere in a shader stops the GPU skipping the pixels it will draw
  over, for everything drawn with it. The floors never stand in the way and cover most of the screen, so
  they use `dungeon_floor.gdshader`, the same surface without the fade; the two share
  `dungeon_surface.gdshaderinc`.
- **The camera keeps off wall blocks, from the layout alone.** `camera_rig.gd` steps back from the head
  0.2 m at a time and stops where a 0.4 m box around the camera would touch a solid cell below the walls'
  tops. It needs no physics bodies, since the dungeon has none. It pulls in at once (a frame inside a wall
  shows nothing) and eases out at 5 m/s, so walking past a doorway does not make it jump. Columns are left
  to the fade: pulling in for every column would make the camera pump in pillared halls.
- **Floors and walls per sector.** The Compatibility renderer lights each mesh with at most 8 of the
  lights that reach it (`rendering/limits/opengl/max_lights_per_object`). With one MultiMesh across a
  dungeon of up to sixteen rooms, every brazier past the eighth that reached it lit nothing there. Splitting the floors, corridor floors and
  walls by layout sector (about a room each) costs a few dozen draw calls and lets each room's lights
  reach it. A client test checks that no piece is paired with more than 8, counting them as the renderer
  does (by overlapping bounds) from bounds the builder records, since a MultiMesh reports none without a
  renderer.
- **Real lights only in the boss room.** Each column carries the biome's wall light, but only the boss
  room's four throw real light (12 m, short enough to stay in the boss room's sector). Elsewhere a
  painted glow on the floor stands in, as for the wall lights. Measured on Intel Iris Xe, the four cost
  about 18% while the boss room fills the screen; lights on every pillared room would cost that in more
  places for little gain. The boss columns stand about 14 m from the room's middle, so a fifth light
  hangs over the dais (6.5 m up, reaching just past its edge) rather than stretching the column lights
  into the neighbouring sectors.
- **Fixtures below head height fit the column.** Fungus and embers sit at a column's foot and are built for
  a wall, where they may spread sideways. Round a column that spread carries them past the blocking
  circle, so each is scaled (in steps of 0.05) until it stays within 0.35 m of it: about 0.7 to 0.8 at the
  shipped cell size.

## Phase 30: Dungeon rooms

- **Generated with the layout, on both sides.** Columns and alcoves change where you can walk, so unlike
  Phase 29's walk-through dressing they come from the seeded generator itself, which the server and the
  client each run (`dungeon_gen.cpp` `furnish` and `dungeon_gen.gd` `_furnish`). The layout hash covers the
  furnishing; both test suites pin a furnished golden layout and the ten shipped dungeons' hashes, so the
  two copies cannot drift apart without a failing test.
- **Separate streams, the old layouts unchanged.** Alcoves and columns each draw from their own xorshift
  stream (the seed XOR a constant), after the rooms and corridors are carved. A dungeon without furnishing
  has its old hash, and turning one setting up or down never moves the other's pieces.
- **Integer positions.** Pillars and the dais are placed in eighths of a cell from the grid's origin and only
  turned into metres at the end, so both sides hold the same numbers; their radius (5/32 of a cell, 0.625 m)
  and the dais's rise (an eighth of a cell) are exact in binary.
- **Columns off the corridors.** The corridors run between room centres, so each carved corridor leg is
  kept, and a room only gets columns where none of its four stands on one. They try the spot two cells in
  from the room's middle first and move outward, never against a wall, and keep the pattern symmetric. Only
  rooms seven cells or more each way have room for them, about one room in six plus the boss room, and
  each of those but the boss room gets them with the dungeon's `columns` chance. The boss room skips the
  roll: it is always tried when `columns` is above 0, even at its smallest (six cells, sector 8), from one
  cell in from its walls.
- **Alcoves that never open into anything.** An alcove's cell and the cells either side of it and behind
  must all be wall, and it stays clear of the room's corners. Phase 29's plan then sees it as a doorway one
  cell wide, so it gets an arch, a frame or a lintel with no extra work.
- **Solid, unlike Phase 29.** Columns and statues are round obstacles: movement, the nav grid (mobs path
  around them) and line of sight all use them, which brings back pulling around a pillar. The drawn column
  is the circle's size below head height, so a body stops at the stone, and nothing drawn reaches more than
  0.35 m past it. The statue models are scaled down to fit within that same 0.35 m past their circle.
- **The dais is a slope, not steps.** It lifts the ground evenly over its last metre (`Terrain::daises`,
  `Dais::lift`), and the client draws exactly that surface, so feet never float or sink. Steps would leave
  a mismatch at every riser, or need a jump in ground height. Under the dungeons' flat lighting the slope
  shows no differently from the floor, so the dais is in a lighter stone with dark bands inlaid along its
  edge and foot.
- **Settings per dungeon, in the zone file.** `columns` and `alcoves` (percent) and `dais` live in each
  zone's `dungeon` block (written by `tools/gen_world.py`'s `FURNISHING` table), which the server reads,
  not in environments.json, which it never reads. The
  biome's `architecture.alcove` names only the statue models.

## Phase 29: Dungeon architecture

- **Built from the layout in the client, not modelled.** The arches, pilasters, mouldings, timber sets,
  buttresses and lights are meshes made by `client/scripts/world/dungeon_architecture.gd` from the same
  seeded grid the server collides against. Every dungeon, including one added later, gets them with no art
  and no download. Modelled kit pieces (Polyfork's dungeon kit was still in production) would need a mesh
  per gap width and corner case; the grid gives those for free.
- **A pure plan, then meshes.** `plan()` reads the grid alone: the wall faces, each doorway (a gap of at most
  three cells in a room's wall with wall on both hands; a longer gap is a corridor hugging the wall and gets
  nothing), and the corridor crossings (a straight stretch at least a cell from any room). The client tests
  check every doorway and crossing against the grid and that the same layout always gives the same plan.
- **Walk-through, so the server is unchanged.** Below head height (2.6 m) no piece stands more than 0.35 m
  out from a wall; the player keeps 0.4 m from walls, so nothing blocks a path or needs collision, and the
  collision data still comes from one source. Corner columns were dropped for this reason: in a corner a
  column of any useful size reaches into the player. The tests measure each solid piece against the limit:
  trim, pilasters, posts, wall plates, buttresses, rubble and embers, sconces, lanterns and fungus, and every
  door and corridor piece at each width. The flames and crystals hang above head height and are not
  measured. The glow pools and the boss room's seal are not measured either: they are flat light, a quad on
  the wall or a few millimetres above the floor (a floor glow reaches 2.8 m into the room), with nothing to
  walk into.
- **Styles per biome, in content.** environments.json `architecture` picks masonry (crypt, ruin, temple,
  citadel), timber (mine) or rock (cave, lair), the arch shape, trim, lights, spacing, rubble and ruin, and
  the boss room's seal. The validator checks the keys, values and textures, and the self-test breaks each.
- **Light without lights.** A wall light is a flame (or crystal, mushroom or ember) plus additive glow
  pools on the wall and floor. The compatibility renderer lights each object by only a few lights, and the
  walls are one object for the whole dungeon, so real lights at every sconce would mostly not show. The
  braziers keep their lights.
- **One MultiMesh per kind of piece.** A dungeon adds about 20 draw calls and builds in under 0.1 s; the
  crypt, citadel and mine run at 175 to 230 FPS on Intel Iris Xe graphics. Pieces cast no shadows (the
  dungeon sun casts none either).
- **Timber texture.** A new generated texture (`timber`, `tools/gen_textures.py`) for the mine's posts and
  beams; masonry trim uses the existing `blocks`, in a tint a little lighter than the walls.
- **No protocol change.** Version 0.22.0 with protocol v26; old and new clients and servers mix.

## Phase 32: Dungeon ceilings

- **Flat, at the walls' tops.** The slab's underside is at 6 m, where the walls end, over every room and
  corridor cell. A vault over a 32 m room would need walls rising with it and a camera that knows the curve.
  Ribs, beams and stalactites give each style its own ceiling without that.
- **What hangs from it follows the style, unless the biome says.** Masonry gets ribs, timber beams, rock
  stalactites, and no style a plain slab. A biome can name another, or none. Ribs and beams run across a
  room's shorter span on the cell lines, so they always end on a wall face, and a test checks each end.
- **Cut away from above in the vertex shader.** While the camera is above the ceiling, the slab and its
  pieces move every vertex to one point, so nothing is drawn. A `discard` would have stopped the GPU
  skipping hidden pixels on a surface that covers much of the screen. The follow camera never goes up
  there; the cut keeps overhead views and screenshots working.
- **The slab never fades; what hangs does.** The camera keeps below the ceiling, so the slab cannot stand
  between it and the player. With the fade, the slab just over the camera would be dithered at the top of
  the screen. Ribs, beams and stalactites can come between, and fade like the walls.
- **The camera keeps below the lowest thing that spans the room.** That is the ribs' or beams' underside
  (5.55 m), or the slab, less the 0.4 m clearance it keeps from walls. At the usual 7 m and pitch it fits
  with room to spare; zoomed out or looking steeply down, it pulls in. Stalactites are scattered, so they
  fade instead, as the columns do.
- **The fittings split by sector too.** Phase 31 left the arches, trim and columns one MultiMesh each
  across a dungeon, lit by whichever 8 lights reached it anywhere. They now follow the floors and walls,
  one per sector each. That is more draw calls, but measured from above it costs 2 to 4%, within this PC's
  spread, and every piece is lit by its own room's lights.
- **The ceiling's cost is accepted.** From the follow camera in the boss room, the ceiling costs 8 to 14%,
  since each of the room's six lights lights it too. Frame rates stay above 110 on Intel Iris Xe. Keeping
  the boss room's lights off the ceiling would leave a dark lid over the brightest room.

## Phase 33: Roads that matter

- **A quarter faster on roads, out of combat.** `rules.movement.road_speed_pct` (25) is added to run speed on
  every step that starts on a zone's road, path or street (within half its width of its line, or of its one
  point for a plaza). A fight or sneaking takes it away, so it helps travel and not kiting. Roads were
  drawn by the client only; the server now reads them (`ZoneDef::roads`, `on_road`) and steps with them.
- **The client predicts the same rule.** `EnterWorldResult.road_speed_pct` gives the bonus; the client
  steps with `Routes.on_road`, written line for line after the server's. The in-combat and sneaking flags
  come from PlayerStats, so for a few frames after a fight starts the client may still step faster. The
  existing reconcile absorbs that, as it does any small error. Zones with roads now hash them in the layout
  hash, and both sides pin four of those hashes in their tests, so a mismatch fails CI, not only in game.
- **The plausibility check allows the road bonus everywhere in a zone with roads.** It works over spans of
  several inputs, which may cross a road's edge. A 25% allowance on top of the 1.5x tolerance is still far
  below a teleport.
- **Mounts are item click effects.** A mount item (kind `mount`) casts an item effect with a new `mount`
  effect: a lasting buff naming the model ridden and its speed (a `MountSpeedPct` line). This reuses the
  item clicks, buff slots, stacking (`stack_group` "mount": a new mount replaces the old), saving across
  logouts, and the BuffList the client already shows. Clicking any mount while riding gets off.
- **The faster of mount and spell, never both.** `move_speed_multiplier` takes the larger of the summed
  run-speed buffs and the fastest mount, then adds the snares. A mount that stacked with a Bard's or
  Druid's run speed would make both feel pointless; this way a mount frees the group's caster rather than
  doubling them. A snare still slows a rider.
- **Outdoors, out of combat.** An ability marked `outdoors` (every mount) is refused in a dungeon, and a
  mount is refused in combat. Once a tick, a rider who is in combat, sitting, dead or in a dungeon is set
  down. A rider saved mounted who logs back in, or zones, into a dungeon is set down on the first tick.
- **Four tiers, sold at the gates.** Levels 10, 25, 35 and 45, at 30/45/55/65%, priced at 2, 15, 60 and 200
  platinum: the first costs about ten chest pieces of its level, and the last is a late-game goal.
  The stablemaster stands outside each city's gate by the main road (placed by `tools/gen_world.py`, no
  scene marker), a copy of the `stablemaster_corran` template like the other city vendors.
- **One height for every mount.** The Polyfork animals range from a small boar to a car-sized beetle. The
  client scales each so its nameplate height is 1.75 m and sets the rider at half that (a model's `saddle`
  overrides it; the spined boar uses 0.7). Riders use the `sit` clip, which every player model has, rather
  than a new riding animation.
- **A slow-down is forgiven for 2 s.** A dismount, or a fast run-speed buff fading, drops the pace the
  movement check allows, while the client's inputs already in flight were predicted at the old one (a
  +65% mount was flagged as a teleport). The check now holds the higher pace for 40 ticks after any drop
  from above normal speed. This was already a gap for run-speed buffs; mounts made it large enough to hit.
- **Pets keep pace.** A following pet moves at least as fast as its owner currently can (mount and road
  included), and half again when more than 15 m behind, as before.

## Phase 34: Players' addresses through a relay

- **The PROXY protocol, not routing.** The public server is a VPS relaying to a home machine over
  WireGuard. Passing the real address at the network level (DNAT without SNAT, replies policy-routed back
  through the tunnel) needs no code but changes the home machine's routing, which also carries mail and
  NetBird. The PROXY protocol keeps the network as it is: nginx already speaks it (the mail relay uses it),
  and the server reads it in two well-tested places.
- **Trusted by address, required from the trusted.** `trusted_proxies` lists relays by exact IP (no
  ranges: a relay is one machine, and a list stays easy to read). Only their connections are read for a
  header; anyone else's bytes are never taken for one, so no player can claim an address. A trusted
  relay's login connection without a valid header is closed rather than counted as the relay: a
  half-configured relay shows up at once as failed logins, not as silently shared limits.
- **UDP: the first datagram of a session only.** nginx puts the header on the first datagram of each
  UDP session (one per player, on its own source port) and never again. `ProxySessions` remembers, per relay
  source port, the address that datagram named, and never reads a later datagram as a header: its bytes
  are the player's. A session idle longer than `proxy_session_seconds` (65 s, a little over nginx's 60 s
  `proxy_timeout`) has ended, and the relay's next one on that port starts with a header again. nginx's
  timeout counts traffic both ways, so while ENet holds a peer for a session (and so keeps sending to it)
  the session is refreshed once a second: the server's session never ends before nginx's. A refresh
  that comes 10 s or more after the session was last heard or refreshed (the game loop stalled) is not
  taken: nginx may have ended the session meanwhile, so it stays quiet and its next datagram starts afresh.
- **A quiet session's port, reopened.** nginx's session ends a few seconds before ours, and nginx may
  open its next session on the same upstream port in that gap: its first datagram's header would then be
  passed to ENet as the player's bytes (the connect lost, and its resend labelled with the previous
  player's address). So a session quiet for 10 s (`kReuseQuiet`: no datagram either way, and no peer held
  for it) starts afresh on its next datagram: a header there names the new player, and without one (lost or
  broken) the player is unknown, never the previous one's. A busy session never goes that quiet (ENet
  pings every half second). ENet's own datagrams
  never start like a header ("PR" would be a compressed one, which this server refuses; the v2 signature
  an impossible peer ID). A player who keeps a session silent for 10 s could then name another address,
  but UDP addresses only label logs (below). A lost first
  datagram leaves that session at the relay's address (the safe side), and a header with a broken or
  cut-short form is dropped without starting a session. When the table (65,536) is full of live sessions a
  new one is refused rather than a live one forgotten (one relay cannot hold that many source ports), and
  the full table is rescanned for idle sessions at most once a second. nginx's sessions also outlive a
  server restart, so for one session timeout after start-up a header on a session the server has not seen
  is not believed (those players show as the relay until their sessions end).
- **`reuseport` on the relay's UDP listener.** Without it nginx's workers share one socket, and a player's
  datagrams can land on different workers, each opening its own upstream session (and port).
- **ENet's own hook, no fork.** ENet's `intercept` callback sees each raw datagram before ENet parses it,
  and moving `receivedData` past the header is all it takes. The hook has no user pointer, so the
  transport being polled sets a thread-local while it polls.
- **A UDP header is a label, not a credential; the relay keeps the game's per-address limit.** A header
  on the first datagram only can be forged: if that datagram never arrives (and a player can see to that:
  one too large for nginx to forward with a header, or for ENet's 4 KB buffer), the player's next datagram
  is the first the server sees, and its "header" is believed. TCP has no such gap, so the login service's
  limits (the ones that guard passwords) count headers as they are. For the game's UDP traffic, the
  address names the player in the logs, but the per-address connection limit is not applied to it: the
  relay applies it (nginx's `limit_conn` on the game port, by each player's real address), so a forged
  header can mislabel a log line and nothing more. A design that binds the game connection to the
  login's address (through the ticket) would close even that; not needed yet.
- **ENet's per-address limit, kept for direct players.** ENet's `duplicatePeers` counts the relay as one
  address, so with relays configured it is lifted to the peer cap and the transport applies the limit to
  direct players itself in the raw-datagram hook: a connect datagram from an address that already holds the
  limit in peers of any state (half-open ones included, as ENet's own check counts them) is dropped before
  ENet gives it a slot. Otherwise one address could fill every slot with handshakes it never finishes.
- **One connection per relay session.** nginx's `limit_conn` counts UDP sessions, and one session is one
  player's socket, but ENet gives every connect with a new connect ID its own peer: one socket could fill
  every slot. So a connect on a relay session that already holds a peer (of any state) is dropped, unless
  it carries that peer's connect ID (ENet's own resend, which ENet ignores). The client opens a new ENet
  host (socket) for each connection, so a player never needs two on one. After a stall the relay may
  reopen a port whose old peer is still held: the new player's connect then waits (ENet resends it) until
  that peer, whose pings go unanswered, times out (within 15 s once connected), so two peers never share a
  session. Refusals are logged once per
  10 s per source and at most once a second overall, so a flood cannot turn into log writes on the game loop.
- **Both PROXY versions.** nginx sends v1 (text); HAProxy and cloud load balancers often send v2 (binary).
  Both are parsed by a pure, fuzzed function that is told how many more bytes to read, so the login service
  reads a header straight off a non-blocking socket without ever taking the TLS bytes behind it.


## Phase 35: Riding and travel forms

- **A travel form is a mount the rider becomes.** The `mount` effect gains `form: true`: the buff gets the
  same speed line and the same rules as a ridden mount (outdoors only, out of combat, ends on sitting, in a
  dungeon or in a fight; the faster of it and a run-speed spell counts), and the model becomes its bearer's
  illusion, so watchers draw the druid as the boar or wolf and nothing under them. One mechanism means one
  set of rules to test and nothing new on the wire (protocol v27 unchanged). Forms share the `mount` stack
  group with mount items, so a form and a ridden mount never stack, and casting any form while riding or in
  a form ends it, as clicking a mount does (no mana, no cast).
- **Forms keep the mount rules, fights included.** Classic travel forms often lasted through a fight; here a
  fight ends them like a mount, so a druid cannot outrun what is chasing them at mount speed. Two ranks per
  class at 40% and 60% (Druid 18 and 40, Shaman 20 and 42): a little under the stablemaster's mount of the
  same level, since a spell gem and mana are all they cost.
- **Found mounts are faster than bought ones of their level, and rare.** Three boss drops (the Cinder Foreman 5%, the Root
  Mother 5%, the Emberwyrm 6%, at 50%, 60% and 75%) and a quest's reward (a drakeling from the Shattered
  Steppe's outriders, 55%). A found mount is rolled first on its boss's table so the table's drop cap never
  cuts it. The raid's mount and the quest's are no trade (the raid's like the rest of its loot; the quest's so
  it is earned); the dungeon drops can be traded or sold on the auction board.
- **A drawn size for ridden models whose nameplate misleads.** A mount is drawn so its nameplate height is
  1.75 m (Phase 33). The tarantula's nameplate stands well above its body, so it came out pet-sized; models
  gain an optional `mount_scale` (0.5-4) used only when ridden.
- **A measured seat, and riders seated by their own hips.** Phase 33 lifted every rider by the same height
  (a share of the mount's), so a tall race's seat came out above the mount's back (the vaelith hovered over
  the wolf) and a small race's below it (a hollowfolk vanished into the boar's spines, a deepkin into the
  beetle's shell, whose top is at 1.8 m). Each ridden model now names its seat ([z, y], measured from its mesh
  as drawn), and each frame the rider's hips in the sitting pose are measured and the body lifted so the seat
  under them lands on it. The mount slides along under the rider rather than the rider moving, so the rider
  stays where the server says they are. `saddle` is retired; the validator says so.
- **The astride pose is turned from the sitting clip, not a new clip.** The polyfork rigs have no riding
  clip and adding one means retargeting animations; instead, after the `sit` clip each frame, the thighs are
  aimed down and out along the mount's flank and the shins to hang below (the least rotation that points
  each bone at its target, worked out in the model's own frame so any rig's axes work). Only rigs whose legs
  carry the Mixamo names get it; the others keep the sitting clip. Getting on and off is a short hop
  (0.45 s) with the mount growing in or shrinking away, only when a rider's look changes, never for someone
  who comes into view already riding.
- **Road patrols: a stretch of road, back and forth.** A spawn group may name a road and two of its points;
  its members walk between them without stopping at the points along the way and rest 3-8 s at either end.
  A patrol's leash is anchored where a fight finds it (the next point of its road may be farther off than its
  leash), so it walks back there, then on to the point it was walking toward. Every zone past the starter band
  gets two patrols on its two longest roads (about 180 m each, starting a quarter of the way in, away from
  the gateways): raiders of the zone's land and level where there are some, else the zone's own beasts.
  Starter zones get none, so new characters' roads stay safe. The generator places them from their own
  random numbers, after everything else, so no other camp moves.
- **The refusal names where to get the new client.** `client_download_url` (default: the project's GitHub
  releases page, "" for none, http(s) only, at most 120 characters) is added to the message that turns an
  out-of-date client away. Old clients show the message as it is (the link fits the 256-byte message every
  client reads); new ones also offer it as a button on the login screen, opening only http(s) links.

## Phase 36: City life

- **Scope: the watch on its rounds, and townsfolk about their day.** Chosen from Phase 35's Next list ("guards
  that patrol the cities' streets"). The three starting cities were still: six guards each stood at posts and
  nothing else moved. Server rules and content only, no new art (the townsfolk use Polyfork models the NPCs
  already use), protocol v27 and schema v13 unchanged.
- **Routes of waypoints, not streets.** The cities' streets are short and few (one street and a plaza in
  Cragmouth), so a round along them alone would be a few dozen metres. A spawn's `patrol` may instead be
  `{route: [[x, z], ...], loop, linger}`: 2-24 waypoints walked round a loop (3 or more) or out and back. Each
  leg (and a loop's closing one) is swept with a mob's 0.5 m body against the scene's walls and props at load,
  exactly as for road patrols, so a route never leads through a house. The routes were planned on maps of
  each scene with a 2 m clearance from every NPC and station as well (the server checks only walls and
  props: an NPC stands in the open and mobs walk past each other).
- **The watch: posts kept at the gate, rounds inside.** Each city keeps four posts (the gate's two and two
  inside) and gains three walkers: a walk along its wall (Emberhold) or round its edge (Thornwood's tree
  ring, Cragmouth's bowl), a round of the market streets, and a night watch out from dusk to dawn. A loop
  rests only at its first point (3-8 s), so the watch keeps moving.
- **Townsfolk are civilians: never fought, never fighting.** A mob flag `civilian` means: no swing, spell,
  pet or guard ever touches it (each entry point refuses: auto-attack, damage, engage, spells with an enemy
  or area target, a pet's or charmed mob's choice of foe, the guards' scan for monsters), it cons white, it
  cannot be raid-marked, and its spawn carries `kFlag2Civilian` (128) so clients draw its name in its own
  colour and Tab passes it by. Content may not give one aggro, assist, specials, loot, or a guard, named or
  boss flag, and a hub holds only guards and townsfolk. Seven per city (townsman, townswoman, farmhand,
  gardener, merchant, porter, hawker), level 5, of the city's own faction.
- **Out by day, indoors at night.** A spawn's `hours` (any, day, night) follows the world clock the server
  already keeps (Phase 24): each zone hears whether it is night every world-clock tick. Out of its hours a
  calm member walks home (the first point of its route, its door) and goes in: it despawns like a death
  without a corpse, full of health and with no threat, buffs or target held on it. A route walker goes home
  along its own route (back the way it came, or round its loop whichever way is shorter), never in a straight
  line across the houses. When its hours begin, each comes back out of its door 1-30 s apart, not all on the
  same tick. A zone that learns the hour as it loads sends those outside their hours in at once (nobody is
  there to see them walk home). A fight is finished first: only a calm mob goes in.
- **Townsfolk linger.** A lingering route rests 4-12 s at every stop (an errand), not just at its ends.

## Phase 37: Townsfolk barks

- **Scope: the cities you can hear.** Chosen from Phase 36's Next list ("townsfolk barks ... and a reaction to
  fights nearby"). Server rules and content plus a Talk button on the client; protocol v27 and schema v13
  unchanged, so 0.29.0 clients connect as they are (they hear the barks and see townsfolk run, but T on a
  townsperson still says they have nothing to say).
- **Lines are content, in social.json.** A new `town` section of social.json holds the tuning and the bark
  sets (no new content file to plumb through the loader and the client sync); a mob's `barks` names its set.
  Each set has five lists, all optional: `day` and `night` by the hour, `homeward` while it walks home at the
  end of its hours (the townsfolk at dusk, the night watch at dawn: hence not "dusk"), `hail` when a player
  talks to it, and `alarm` for a fight. Nine sets ship: per city its folk (townsman, townswoman, farmhand,
  gardener, porter gossip), its traders (merchant and hawker cry their wares) and its watch. Lines are 1-200
  bytes, printable, and `{player}` (the hailer's name) is the only placeholder, allowed only in hail lines.
- **Rare enough not to flood the chat.** A mob says a line every `every` [min, max] seconds (60-200 s
  shipped), and only when a player is within `bark_radius` (25 m) to hear it; it goes out on the say channel
  to players within that radius, not the zone's 60 m say radius. A zone says at most one bark per
  `bark_gap_seconds` (8 s), however many talkers stand in a market. A fresh spawn waits a full interval
  before its first line, so a city filling up at dawn is not a chorus.
- **No speech bubbles yet.** A chat line carries the speaker's name, not their entity, and townsfolk share
  names ("an Emberhold townsman"), so a client could only guess which one spoke. Bubbles need the speaker's
  id on the wire (a protocol bump that would turn every 0.29.0 client away): left for a later phase.
- **Hailing reuses NpcTalk.** T on a mob sends the existing NpcTalk message with the mob's id (entity ids are
  one space); the server answers a townsperson or guard with a hail line in say chat, heard by those nearby
  too, and tells anyone else privately that it has nothing to say. A player may hail once per `hail_seconds`
  (3 s): the reply is public, so hailing must not become a way to spam others. The hailed turns to face the
  player and stands for 4 s. That is a pause, not a rest: a rest ends by walking on to the next point, and a
  patrol stopped mid-leg would then cut the corner to the point after (possibly through a house).
- **What counts as a fight.** A monster, guard or pet in a fight (chasing, swinging or fleeing) within
  `fear_radius` (18 m) and in sight (a fight behind a wall goes unseen, as for aggro). Townsfolk check as
  often as mobs scan for aggro (staggered), and only while calm.
- **Fleeing reuses the walk home.** A frightened townsperson is simply off duty: it goes home along its route
  (never across the houses, as at dusk), but runs (full run speed, not the 40% walk), and goes indoors at its
  door. It cries out first (one alarm per `alarm_gap_seconds`, 4 s, in a zone, so a crowd fleeing is one
  voice, not seven). Indoors it stays `hide_seconds` (30-60 s), and on until no fight goes on within
  `fear_radius` of its door (checked every 10 s); it comes back out as a new entity, unafraid. Only a
  townsperson with a spawn group (a door) flees; a hand-placed one has nowhere to go and stays put.
- **The cry calls the watch.** Calm, on-duty guards within `call_radius` (40 m) of the frightened townsperson
  join the fight: against a monster, they attack it; when the fight is a guard's, they attack whoever that
  guard is fighting. Never a player's pet at work against a monster, never a townsperson or another guard.
  The first to come says one of its own alarm lines. This reaches farther than a guard's own sight (30 m):
  the townsfolk are the city's eyes.


## Phase 38: Speech bubbles

- **Scope: who said it.** Chosen from Phase 37's Next list. A protocol bump (v28) for one field; the rest is
  client work. Schema v13 is unchanged.
- **The speaker's entity id on ChatMessage, not a new message.** One u32 at the end of the existing message
  (0 = no one to point at) keeps one path for every line; the chat window ignores it. Entity ids are per
  zone, so only lines that stay in the speaker's zone carry one: say, shout and emote, and every line a mob
  or NPC says (always to players in its zone). OOC, tells, group, guild and raid lines can cross zones, where
  the same number could be someone else, and carry 0.
- **A 2D overlay, not Label3D.** A Label3D has no background panel, wraps poorly and scales with distance; the
  bubbles are Controls placed each frame from the camera's projection of a point just over the speaker's name
  tag (each tag line, at the tag's distance scale, so a title or raid mark lifts it). They sit first in the
  HUD's root, so every window draws over them. A speaker behind the camera, out of range, or not drawn (past
  the quality level's character distance) hides its bubbles; they keep ageing meanwhile.
- **Ranges by channel.** Say and emote bubbles show within 45 m (under the 60 m say radius, where a line is
  too small to read anyway); a shout within 80 m, the default interest radius. The cap is separate from who
  is sent to us: that follows each zone's interest radius (60 m in the dungeons, so a shout from 70 m there
  reaches the chat window with no one to draw it over), and interest hysteresis can keep a speaker already
  seen a little past it. A speaker's range is the longest of its lines still up, so a shout keeps an emote or
  say line under it in view past 45 m until the shout goes.
- **Limits.** Three lines a speaker (a fourth pushes out the oldest), up 3 s + 0.06 s a character, held to
  4-10 s, fading over the last 0.6 s; 12 speakers at once (the one who spoke longest ago makes way). Lines
  wrap at 260 px.
- **No bubble for whom the client is not shown.** A hidden or sneaking speaker the server does not send us, or
  one gone from the world, gets none: the client only draws over entities it has. The chat window still shows
  the line, as before.
- **A setting, on by default.** Settings, Video, "Speech bubbles", saved under `[interface]` in options.cfg.

## Phase 39: Wild camps

- **Scope: the wilds' own peoples, not every camp.** Chosen from Phase 38's Next list. Camp life goes to the
  camps of the families that are peoples (brigands and their archers, skulks, mirefolk, the Ashen Cult, the
  giant clans: `tools/gen_world.py` PEOPLES). Beasts, vermin, the dead and elementals have no fires to sit by
  and keep wandering as before.
- **A camp is marked in the zone, not on the mob.** A spawn's `"camp": true` makes it one, so the same brigands
  walking a road (Phase 35) never sit down by a fire that is not there. The server checks a camp at load: outdoors,
  no patrol, hours any, at most eight members, and every seat inside the zone on open ground for a body
  (`content_world.cpp`, mirrored in `validate_content.py`).
- **Seats from a formula both sides share.** Seat i of n is on a ring `social.camp.seat_radius` (2.8 m) out from
  the fire, evenly spaced, seat 0 due east (+x) and counting round toward +z (`content.hpp` `camp_seat`). The
  generator lays a bedroll on each seat with the same formula, so nothing is sent on the wire for it.
- **Who sleeps.** At night every member but seat 0 turns in: it walks to its seat, sits facing the fire and stays
  there; seat 0 keeps watch and wanders as by day. A member takes the lowest seat no living member of its group
  holds when it spawns, so a slain watch's replacement keeps watch. Each member turns in (or gets up at dawn)
  1-20 s after the hour turns, so a camp settles over a few seconds rather than all on one tick.
- **Sleeping is shown with the existing sitting flag.** A mob's snapshot and spawn now carry `kFlagSitting` while
  it sleeps, and the client already draws any entity with that flag in its sit pose. No wire change for it.
- **Dozing, not deaf.** Asleep, a member notices a player only within `doze_aggro_mult` (0.4) of its aggro
  radius; sneaking still shortens that further. A hit or a nearby fight wakes it as before (any change out of a
  calm state stands it up), and a mob that assists its allies still comes when one of them calls. The point is
  that a careful player can pass a sleeping camp at night, not that a camp can be farmed in its sleep.
- **A cry rouses the camp.** A camp member that goes from calm to fighting (it spotted someone, or was set on)
  says one of its bark set's alarm lines (at most one alarm in a zone per `alarm_gap_seconds`, shared with the
  towns) and keeps the whole camp up for `rouse_seconds` (30): sleepers stand at once, then turn in again once
  the camp quiets. Giants, who do not assist, are woken this way even when they do not join the fight.
- **Their talk reuses the towns' barks.** Five new bark sets in `social.json town.barks` (`*_camp`), named by
  each people's wild mob rows (`tools/gen_mobs.py` CAMP_BARKS; their dungeon kin stay silent). Day lines by day
  from any member, night lines from the watch only; the asleep say nothing. A hail is answered by "glares at
  you" (they hate everyone) or, asleep, "is asleep". Since they now have hail lines, the client's Talk button
  shows for them too.
- **Dressing only away from roads and rivers.** A tent across a road would block it, so a camp gets its fire,
  bedrolls and tents, and its camp flag, only when its middle is at least 18 m from every road's line and a
  river's banks. Scattered trees and rocks within 12 m of a dressed camp's fire are taken away; the tents stand
  8.5 m out, between the seats, facing the fire. The dressing draws its own random numbers, so the rest of each
  zone stays where it was. 64 of the outdoor zones' camps qualify.
- **Protocol v29 although no message changed.** The camps change 13 zones' layouts (new collision, trees taken
  away). A 0.31.0 client would load its own copy, warn that it differs and stutter near camps; bumping the version
  asks it to update cleanly instead. Schema v13 is unchanged.
- **Primitive props.** The campfire (hearth stones, crossed logs, a glowing flame and a short-range light) and
  the bedroll are built from primitives in `tools/world_props.py` like the other generated props; no new art
  was downloaded.

## Phase 40: Guards warn off

- **Threatening is warned, Scowls is not.** The two attack-on-sight tiers get different treatment: a guard warns
  a player its city regards as Threatening (-999..-750) and attacks one it Scowls at (-1000 and below) at once.
  That gives a player who has slipped just past the line a way back without a fight, and keeps the hated as
  hated. Only mobs flagged `guard` warn; a faction's other members (and every wild mob) are unchanged.
- **One warning a faction, shared by its guards.** The warning is recorded per player and faction, not per
  guard, so two guards in sight say one line between them, and a player cannot walk from one guard to the next
  collecting fresh grace periods. After the grace (`warn_seconds`, 8) any guard of that faction that sees them
  attacks.
- **Remembered for a minute.** The record stays `warn_forget_seconds` (60) after the grace: a player who leaves
  and comes straight back is attacked without another warning; one who comes back later is warned again. The
  record lives in the zone and is dropped when the player leaves it (a zone change is a fresh start; keeping it
  across zones would need it saved with the character, for little gain).
- **Said where it is seen.** The warning comes only once the guard would otherwise have attacked: in its aggro
  radius, in sight, after sneak and stealth. It goes out as the guard's say line (so the speech bubble shows
  it), always to the player warned even with Say turned off, plus a system line giving the seconds left, so
  nobody is cut down without knowing why.
- **No client or wire change.** The warning travels as ordinary chat; protocol v29 and schema v13 stay, and
  0.32.0 clients connect to a 0.33.0 server.

## Phase 41: Camp day errands

- **One at a time, never the watch.** A camp sends out at most one member at a time, never seat 0 (the one who
  keeps watch at night), and only while another member is calm and nearer the fire than any errand goes (18 m), not
  off chasing someone. So a camp always looks lived-in, and a player who finds one member out has a fair fight, not
  a wandering half-camp.
- **Out on open ground the straight way.** The errand point is 18-32 m out from the fire, within the zone, on
  walkable ground, with a walkable, unobstructed straight line to it from where the member stands and from its home
  (not from the fire, which is solid). The point is settled clear of obstacles first, and every check is of the
  settled point. That keeps the walk out and back free of wall-hugging paths; when eight tries find nothing, the
  camp tries again after a gap. Members take turns: the one who went last waits for another to go, when the camp
  has another besides the watch.
- **Leash anchored where it walks.** While out, the member's leash home is where it stands (as a road patrol's), so
  pulling it is measured from where the fight began; afterwards it walks back. Its own home is kept and restored
  when it is back (or the errand ends some other way), so its day wandering stays round the fire.
- **Called home by the camp and the night.** A roused camp (a cry) turns an errand into the walk home at once;
  nightfall ends it outright, and the evening's turn-in then walks it to its seat from wherever it is. A walk out
  or back that takes more than twice its straight time plus 30 s is given up (a stuck member is not left on an
  errand forever); one that never got out does not linger where it stands. Either way it heads straight home (a
  member that never wanders would otherwise stay put). A charm ends the errand at once (the camp may send another).
- **Not heard from far out.** An errand-goer set on beyond the nearest errand distance (18 m) from the fire cries
  out to whoever is near it, but its camp does not hear: the camp is not roused (it turns in at night as usual).
  Out there, a player can take one on without bringing the whole camp up.
- **No client or wire change.** Errand-goers are ordinary mob movement and say lines; protocol v29 and schema v13
  stay, and 0.33.0 clients connect to a 0.34.0 server.

## Phase 42: In the saddle

- **Measured, not made up.** The rider's rise and fall comes from the mount's own back as its run clip moves it
  (the body bone nearest the seat), so it is in step with the legs under it for every mount and gait, with no
  per-mount stride tables. Only the oscillation is kept (the bone height less its running mean): the seat height
  fitted in Phase 35 stays as it was, and a clip whose idle sits lower than its bind pose does not sink the rider.
  A mount with no skeleton is followed through its body, which bobs as it runs (a placeholder), not given a
  gait of its own: two separate rhythms drift apart, and the rider would sink in and lift off.
- **Absolute poses only.** The legs and arms are aimed at a direction each frame. The lean is a turn, and the
  sitting clip does not key the spine, so the lean is applied to the clip's own spine pose, kept aside, never to
  the pose left by last frame's lean (which would add up).
- **Client only.** Riding was already on the wire (the mount on the spawn); this is how it is drawn. Protocol v29
  and schema v13 stay.

## Phase 43: Brought home

- **What it carries is on the wire.** The client cannot guess what an errand-goer found, and the server picks it
  (so everyone sees the same thing), so a mob's `EntitySpawn` and `EntityEquipment` gained a `carry` field: an
  item visual id. That is protocol v30; older clients are asked to update. EntityEquipment already told players
  what others hold; for a mob it now tells what it carries (its other fields stay empty).
- **Item visuals, not items.** A find is drawn, not owned: it is an item visual with a new `carry` slot, which no
  item may show (a worn item in a carry slot would make no sense), so there is no loot or inventory to keep
  in step. The camps' finds live in their bark sets beside the lines they say about them.
- **Sent from the mob update.** The carry changes in several places (picked up, set down, dropped in a fight,
  called home at night, a charm), some with no sink to send through, so the mob update compares what it carries
  with what players were last told and sends EntityEquipment when they differ (at most once a tick).
- **A default carry point.** Every camp model is a Mixamo-named rig, so rather than adding a carry point to
  every model, the client hangs a find from Spine2 when a model names none (checked by the validator for every
  mob whose camp brings finds home); the bulky bodies name their own.

## Phase 44: Left by the fire

- **A message of its own, zone-wide.** The piles are not entities: they have no health, name or target, and a
  camp of three kinds would be nine. So a camp's piles travel in one small `CampStock` message (protocol v31),
  sent to everyone in the zone when they change (a few times a minute in a whole zone at most) and to a
  newcomer for every camp that has any, rather than through the per-player interest radius. The client draws
  them out to 140 m, so a far camp's piles cost nothing but a few bytes.
- **The server places them.** Where each pile stands (its place on the ring, its facing) is worked out by the
  server from the camp's fire and `social.json`, and sent: the client keeps no copy of the camp settings or of
  which fire is whose, and the piles stand in the same place for everyone.
- **A ring past the bedrolls.** The bedrolls lie radially from the seats, reaching about a metre past them, and
  the tents stand at least 8.5 m out; a ring at 4.5 m, with the copies of a pile standing side by side along it,
  clears both at any angle, so the places need not dodge the seats however many members a camp has. Content
  checks keep the ring past the bedrolls, and the world generator stands the tents at least 4 m past the ring
  (as it already did past the seats), so a wider ring moves the tents out rather than being refused.
- **Piles keyed by what they look like.** A camp's piles hold the find's `left` visual, not an index into a bark
  set: a camp's rare member may speak from another set, and a camp struck down has no member to ask. Two
  finds that leave the same thing share a pile.
- **Make room, never refuse.** A find always lands: a full pile drops its oldest, and a new kind with every
  place taken takes the place of the pile that would be gone soonest. A busy camp's fire shows what it brought
  home lately.
- **Not saved, no collision.** The piles are dressing, like the bedrolls: nothing walks round them, nothing can
  take them, and a server restart leaves every fire bare (the camps fill them again within the hour). Nor do they
  keep a zone loaded: an empty zone that unloads after `zone_idle_seconds` forgets its piles with its mobs and
  camps (whose errands, wanderings and rousing reset too), and its fires start bare when it loads again.

## Phase 45: Saddle and reins

- **Fitted by numbers, not by hand-made meshes.** The eight mounts differ too much for one saddle cloth (a hound's back
  is 0.2 m to a side, a beetle's 0.55 m), and a mesh for each would need a modelling step for every new mount. So the
  cloth and girth are outlines in `content/models.json`, measured off the mount's mesh by a tool, and the client
  builds them. A new mount needs only data; one with none is still ridden, bareback.
- **Measured in the bind pose, moved by a bone.** The tack is rigid: it goes with the one bone nearest the seat (and
  the bridle with the head), by how far that bone has moved from its rest pose. Skinning the cloth to the mount
  would bend it with the body, but needs weights for every mount; the backs barely bend at the seat.
- **The rider follows the same place as the saddle.** Phase 42's running mean was there to ignore where the bone stood
  and take only its stride. With the seat measured against the bind pose the bone's whole movement can be used, so
  rider, saddle and back stay together on any clip.
- **No girth on the tarantula.** Its legs spring from its sides right under the seat; a strap would pass through them.
- **Leg splay from the cloth's width.** The saddle cloth already says how broad a mount is where it is ridden, so the
  legs use that rather than one more setting per mount.

## Phase 46: Wares and errands

- **The townsperson is the NPC, not a second figure.** A walking vendor could have been an NPC that moves, but NPCs
  stand still everywhere (trainers, banks, the map), while townsfolk already have rounds, hours, fright and barks.
  So `npcs.json` names the townsperson its NPC is, and the zone asks one function who an entity is. Exactly one spawn of that mob
  per zone, or a window could belong to two people.
- **No protocol change.** `class_id` was empty for every mob, so it can carry the role as it does for NPCs. An old
  client's Talk key already sends NpcTalk to townsfolk; a hawker answers with the merchant window, which every client knows.
- **The tray is worked out from the day, not stored.** The same day always gives the same tray, so a zone that slept
  or a restarted server needs no memory of it. Dealing from a shuffled pack, rather than rolling each day, shows
  every ware once in each fixed round of three days (twelve wares, four a day). The pack is shuffled again for each
  round, so someone who starts looking partway through one may wait up to five days for a given ware.
- **Wares that no shop sells.** The hawkers are for the odd find: recipe books, materials that otherwise only drop,
  and a few uncommon pieces. Cheap raw materials (ores and herbs of the lowest tiers) are left out: bought here and
  crafted they would sell at a profit.
- **A customer holds them 45 seconds at a time.** Long enough to read a tray or a quest; each purchase starts it
  again. Someone who opens the window and walks away does not keep a hawker from everybody else.
- **They do not work at night.** Townsfolk go in at dusk (30 minutes of the 72-minute day). A porter at their door by
  night would need a second place to stand; the journal says when to come back instead.

## Phase 47: Trays and loads

- **The load is on the mob, not on the trade.** A camp's finds sit in its bark set because a whole people shares them and
  each comes with its lines. Emberhold's porter and gardener share a bark set but not a load, so the list is the mob's.
- **Everyone carries, not only porters.** The list is data and the pose is there already; a street where one person
  carries things looked odder than one where several do.
- **A load belongs to one leg of the route.** Taken up as it sets off, set down as it arrives. So a townsperson resting
  at a stop has free hands, as someone asleep by a camp's fire does, and a hail or a deal on the way changes nothing.
- **Two legs in three are loaded.** Always loaded would make it look like a costume; the empty-handed walk shows that
  the last thing was really put down.
- **The hawker never lets go of the tray**, also when running: it is hung from the neck, and it is how you know a hawker
  from afar. Its one look stands for all wares; drawing the day's goods would need a mesh for every ware.
- **A second grip rather than a second carry point.** Arms closed round a tray cross over the goods. The visual says how
  it is held, so any model can hold any load and the tray is level on all of them.
- **What the model holds is put away while it carries.** The street vendor's tongs stuck up out of the tray. These are
  separate mesh nodes; `in_hands` names them per model, and they come back when the load is set down.

## Phase 48: Put to use

- **One message for what lies on the ground.** A camp's piles, its fire and a porter's crate are all "this visual,
  here, so many", sent to the whole zone when it changes. `CampStock` already did that, so it carries the loads too,
  keyed by the spawn group; a second message would have been the same one again.
- **The use belongs to the find, not to the camp.** A people's woodpile is for the fire and its rock for sitting. The
  find already holds its lines and what it leaves, so `use` and `say` sit beside them.
- **One at a time, and not while anyone is out of sorts.** A chore uses the same calm a camp errand does, and the one out
  on an errand and the one at a chore are never the same. The gap is counted from when the last one ended.
- **Piles really go down.** Each use but sitting takes one off the pile, so a camp that brings home one thing every few
  minutes mostly has a pile or two, and not always the same ones.
- **A high fire is drawn over the campfire, not instead of it.** The campfire is part of the zone's own scene and shared by all
  of them; flames and a light added on top need no second prop, and go when they burn down.
- **Not the casting pose for work.** One arm thrown out in front looked like a spell being cast at a deer. Players at a
  crafting station keep it, as their stations are waist high and lit.
- **A load is laid beside the stop, never on the way.** Of eight places round the stop it takes the one farthest from
  every route in the zone. Loads block nobody, so a bad place would look wrong, not hurt; with no good place it is
  simply taken in.
- **What was just set down is not picked straight up again.** It waits until the owner's next visit; otherwise every stop would
  be putting a crate down and taking it up. With only that lying there they mostly go on empty-handed.
- **Players cannot take any of it.** Everything there is for show: an item to loot would need an owner, a value and a
  respawn rule, and would be a reason to stand in a city waiting for a porter.

## Phase 49: Tack and trays

- **Fine tack hangs on the model, not on the item.** The client is told only which model a player rides, and each of the
  eight is had in one way. A flag in the model's tack needs nothing on the wire; the content check keeps it true to the
  item's `source`, and says so if a model should ever be both sold and won.
- **The plain tack got plainer.** Every cloth had a gold hem and every saddle a gilt horn since Phase 45, which left
  nothing for the fine one to have. Bought tack is now leather, cord and iron throughout.
- **The strap is drawn tight over the cloth, not round the leg.** A straight line from the saddle to the foot runs through
  a beetle, and one hung from the knee looks like a puppet's. The cloth's outline is already there for each mount, so
  the strap takes the shortest way outside it.
- **Feet stay where Phase 45 put them; the stirrups come to the feet.** Moving the legs to a fixed stirrup would mean
  solving the knee for eight races on eight mounts, and for the stride.
- **The tray says what it shows, not what is sold.** The wire carries item visuals, as it does for loads and piles, so
  the client needs no table of which item looks like what, and new wares are content only.
- **A place for each line, empty when sold out.** Closing up the gap would make the goods jump about, and a bare place is
  the news: someone was here first.
- **One mesh for each ware.** Phase 47 put this off for the cost of a mesh each. With boxes it is a few lines a ware, and
  a sack for everything would have said no more than the old tray did.
- **The tray is told with what the hawker carries.** Its goods change seldom, and `EntityEquipment`
  already goes to everyone who sees the hawker when the hands change; a message of its own would need the same list.

## Phase 50: At the rail, by the fire

- **A mount for sale is an NPC, not a prop.** A buyer wants to point at it and ask. As an NPC it has a name over it, a
  target panel and T already, and needs nothing new on the wire: its `class_id` is `mount`, its `race` the model.
- **It is not a merchant.** Asked, it opens its keeper's window, so there is one stock, one set of prices and one face to
  dislike you. The price it quotes is the one that window has for you.
- **The client tacks it up itself.** Which tack a model wears is in the client's copy of `models.json` (Phase 45). Anything of role
  `mount` is drawn at its ridden size, saddled.
- **The whole pen is solid,** in one box. Posts and rails of their own would let a player squeeze in among the animals
  and stand inside one, and the server's movement check would have 20 more walls a city.
- **The rail's place is content, checked against the scene.** `gen_world.py` puts the mounts 1.75 m behind the rail and
  the content check looks for the pen's wall there in the exported scene, so moving one without the other fails.
- **No new protocol version.** The messages are the same; only the cities' layouts changed. The layout hash already tells an
  old client in a city that its copy differs and to update, as it did for the dungeons in 0.23.0, and it plays on elsewhere.
- **The fire follows the sky, the watch follows the fire.** The level comes from the same table as the lamps and the
  sun, so a newcomer sees the right fire at once and nothing is sent. The watch's walk to it uses Phase 48's "burns
  high", which is already told to everyone and to newcomers.
- **The watch takes no log from the pile at dusk.** A camp with a bare woodpile would otherwise let its fire go out, and
  the piles are the errand-goers' to spend by day.
- **Fires are no longer lamps.** A lamp's light is scaled from what the scene was built with. A campfire's flames, smoke
  and light change together, so one script owns all three.

## Phase 51: At the tray

- **A townsperson takes one, but never the last.** Buying from a line with plenty left makes the trade real (the count a
  player sees drops by one, and the restock timer starts) without a townsperson ever selling a line out from under a
  player. A line with one left is the players'.
- **Only townsfolk with empty hands, and only from the hawkers.** A load in both arms leaves no hand free, and walking
  vendors and quest givers have customers of their own. Shops stay out of it: their goods are behind a counter.
- **They go to the hawker, not the other way.** The hawker stops and turns to them where it stands; the buyer walks up to
  the tray from its own side. From a stop of its round it walks up to 24 m, in plain sight; passing on its way, 12 m.
- **The hawkers' rounds were lengthened** to pass the other townsfolk's stops. Before, the hawker came within reach of
  anybody's stop a few minutes in forty; now each city sees a sale every three to five minutes (a server test holds each city
  to at least four in forty minutes, by more than one kind of townsperson). The new legs are open ground the content check
  sweeps, as every route's are.
- **What it carries is told as a carry.** `EntityEquipment.carry` names an item visual already, so a ware's visual id there
  needs no new protocol. A 0.43.0 client draws it as it draws any carry (in both arms at the chest); 0.44.0 tells a ware
  by its slot and holds it in both hands, placed from the body's own facing, because the chest bone turns with the idle
  animation and would swing it off to one side.
- **One hawker, one customer.** While it serves a townsperson it serves no other, and a player dealing with it (or
  hailing it) keeps townsfolk from starting one; after a sale it waits 45 seconds before the next. A townsperson
  already on its way or at the tray when a player comes up still gets its turn, but the player is never held up for it:
  the player's purchases go through at once, and if one leaves the line it asked for with one left, the townsperson goes
  without. The player sees the count drop by one at most, and never to nothing.
- **What they say names the ware,** as the hawkers' cries do (`{ware}` in `buy` and `sell` lines). Every townsperson who
  carries loads needs `buy` lines and every hawker `sell` lines, or the content check fails.

## Phase 52: A word in passing

- **Six lines, turn about.** A greeting each, a piece of news from the one who came over and an answer from the other,
  a farewell each, three seconds apart: about 16 seconds standing still, short enough not to hold up a round, long enough
  to read every line. The news (`gossip`) is the city's, in general; the answer (`answer`) fits any of it, so a set's
  lines may be drawn in any order. Two of the same set never just say the line they heard back.
- **One goes over, the other waits.** The one who looks round walks to a place 1.4 m from the other, on its own side;
  the other stops where it is and turns to it. From a stop of its round it walks up to 24 m, in plain sight; passing on its
  way, 12 m. Neither changes what it is about: the one walking on to a stop goes on to that stop after, and one resting at
  a stop finishes its rest there. Nothing it carries is set down to talk.
- **Each on its own clock.** A townsperson looks round every three seconds on its own beat, and once it has talked it
  will not again for two and a half to five and a half minutes (a fresh one not for the first half minute to two and a
  half). With six of them to a city, each city hears a talk every three or four minutes (a server test holds each to at
  least four in forty minutes, between more than one pair).
- **No two talks near at once.** A talk does not start within 24 m of one going on, from either of the two, and the one
  who walked over looks again on arriving (another may have begun meanwhile: then it goes on without a word), so no two
  talks stand within 24 m of each other and their lines seldom run together. A player halfway between two talks 30 m apart may still hear both (lines carry 25 m).
- **Players come first.** A hail breaks off a talk at once: the one hailed turns to answer, and the other goes on. So do a
  fright, a fight, a stun or mesmerize, the end of their hours, and either of them dying. Townsfolk talking do not shop
  and those shopping do not stop to talk; while talking they do not say their own day's lines to the street either.
- **Cragmouth's townsman and farmhand walk out along the main road.** Its townsfolk's rounds passed each other in one
  place only (the gardener's and the townswoman's); each now has a stop on the open road the hawker walks, 14 m apart.
- **The gesture is the client's, from the speaker.** Any line said or shouted names its speaker (Phase 38), so the client
  needs nothing new to know who to animate: the speaker nods, and lifts its off hand out in front (the right hand holds a
  townsperson's tools) for about as long as the line takes to say. One carrying something keeps both hands on it and only
  nods. No clip has a talking gesture, so it is procedural, aimed from the arm hanging at the side to out in front.
- **Bubbles stack.** Two talking face to face, seen end on, put one bubble straight over the other. The nearer speaker's
  stays over its head; a farther one's that would cover it goes up above it, without its tail, which would point at the
  wrong head.

## Phase 53: Talk of the town

- **Three kinds of news, each something a player does or brings about.** A monster fought in the streets, a stranger the
  watch ordered off, and a player buying the last of something: all three already happen in the cities (Phases 37, 40
  and 46-51), each names someone, and each is something a player may hear about themselves. Lines are per city and per
  set, for one who saw it and one who heard of it ("I saw…", "They say…").
- **Who sees it.** Townsfolk about their errands (not on their way home) within 25 m (a bark's reach) in plain sight of
  the player, for a warning or a sale; for a fight, the townsfolk it frightened (those within 18 m who saw it), who run indoors and come back out still
  full of it. A townsperson coming back out of doors is a new entity to the server, so its news is carried across.
- **One story at a time, twenty minutes long.** Each remembers only the latest thing it saw or heard (a newer one replaces
  an older, never the other way round), and talks of it for `news_seconds` (1200) from when it happened, however late it
  heard of it. That keeps a story from going round for ever, and keeps it fresh in more than one mouth for a while.
- **It goes round by word of mouth.** In a word on their rounds, news one has that the other has not heard is told in place
  of the city's usual gossip (by the one who came over, if both have some); the other answers as it would any gossip
  (answer lines fit both) and knows it after, as one who heard of it, and may tell it on in the same way. Two who both know
  it talk of other things.
- **To players, now and then.** A hailed townsperson with news tells it one time in two, instead of its usual answer; never
  to the player it is about (a stranger turned away does not hear the town talk about them to their face), told by their
  character, so not after they leave and come back either.
- **Each time it happens is its own news.** A warning or a sale is numbered as it happens, and a fight is the monster's own;
  the same player warned off a second time is news to one who knows only of the first.
- **No placeholder but the name and the ware.** Every news line says `{name}`; it is filled with a player's name or a monster's ("a road brigand"),
  which takes a capital where it starts a sentence; `{ware}` is the item's name. Lines are written to read for a single
  item and for a stack ("The {ware}? All gone.").
- **Server only.** The lines go out as ordinary say lines, so the client needs nothing new, and a 0.45.0 client hears it
  all.


## Phase 54: Seeing to the animals

- **Tasks on a route, not a new kind of mob.** A groom is a townsperson with a lingering route like the rest; its
  `patrol.tasks` say what it does at each point. The grooms are the only ones with tasks for now, but a smith at an anvil
  or a washer at a well would be content alone.
- **What a task is.** Something to face, how long, what to hold (one of its own loads, or nothing), an optional chore line
  and what to carry on with after. Facing a point rather than an angle lets the check refuse one that looks at nothing
  (a wall or an obstacle must lie within 0.3 m of the point it faces), and keeps it right when a pen is turned.
- **The bucket stays by the butt.** At the brush stand the groom takes up a brush with empty hands (`then`): walking to the
  mounts with a bucket in one hand and a brush in the other would want two grips at once. The change happens at the stand,
  unseen; a set-down animation is left for later.
- **One hand, not two.** A bucket and a brush are held in the right hand (grips `hang` and `tool`), so the groom walks and
  talks as an empty-handed townsperson does; only the old two-handed carries (`sides`) fill both arms. A 0.46.0 client
  has neither the bucket nor the brush in its bundled visuals, and shows the groom working empty-handed (PR #50 review).
- **Busy means busy.** In the middle of a task the groom neither stops for a word nor goes to buy at a tray. A player
  comes first: a hail ends the task, as would a player opening the shop of a walking vendor given tasks (none is yet);
  a fight and nightfall call it off.
- **The layout changes.** The water butt is solid, so the three cities' layout hashes change, and a 0.46.0 client is asked
  to update there; the protocol and the database are as before. It stands at the far end of each rail from the
  stablemaster, so it does not crowd the trade.

## Phase 55: Supper by the fire

- **A meal belongs to a find.** What a camp cooks is said on the find it brings home (`social.json` bark set
  `finds[].meal`: the cook visual over the fire, the portion each eater holds, the serve and say lines), not on the
  camp or the people. Only a find that lies by the fire can be a meal, and never one sat on (the giants' rock). The
  cultists' sack has none: what they bring home is an offering for their flame, and they go to bed unfed.
- **What cooks is a pile.** The spit, pot or fish on sticks is sent as one more CampStock pile at the fire's middle,
  with a new visual slot `cook`; the protocol is unchanged. So a camp now keeps one of its eight pile places for it:
  `camp.stock_piles` must be 0..7. A 0.47.0 client draws an unknown pile as a plain box, which is how it shows the cooking.
- **Supper waits for the fire.** It is due at nightfall only if food lies by the fire, and the cook is chosen after the
  watch has built the fire up: the member with the lowest seat number that is not the watch, the watch only if it is
  alone. Supper holds bedtime back; it is called off by a cry, by dawn, by the cook being struck down,
  and if nobody has started cooking within 90 s (a camp of sleepers roused at the wrong moment never sits up all night).
- **Supper uses one find.** The cook takes one from the pile, as working at it would; however many lie there, supper
  is one meal (a scene, not an economy). From now on a day chore never uses the last of a food pile (checked again when
  the work is done, in case the rest went off meanwhile), so a camp that brought food home still has some at
  nightfall. Without this the camps worked through every find before dark and supper almost never happened in play.
- **Eating is sitting and working.** Eaters sit at their own seats, awake, with the `working` flag set and the portion
  as their carry visual (grip `food`, one hand). The client lifts the portion to the mouth every few seconds instead of
  the bent-over working motion; no new flag is needed.
- **The client banks the fire.** While a cook visual lies over a camp's fire, the client draws that campfire low and
  does not show the fed fire's flare, so the spit or pot can be seen; the server's fire state is untouched.
- **Times are content.** `camp.cook_seconds` (1..300) and `camp.supper_seconds` (1..600) are spans in `social.json`,
  15-25 s and 45-75 s as shipped.

## Phase 56: At the trough

- **The client sees for itself.** Nothing new is sent. A mount at the rail is an NPC that never moves on the server; what it
  answers (the groom at work with a bucket or a brush, someone in front of it) is already on every client's screen. So the
  scene needs no protocol change, and costs the server nothing. The price: two players may see a head lifted at different
  moments, and one who arrives after the pouring does not see the drinking.
- **The troughs go under the rail.** They stood on the groom's side, out of any mount's reach. Now each is a metre deep and
  stands under the rail, with the rail's posts at its ends. The pen's collision is one box round all of it, unchanged, so
  the cities' layouts are too.
- **They step up.** A wolf's neck is too short to reach the water from where it is tied, so a mount works out how far it
  must step and turn for its mouth to come down to the water (at most 0.9 m), walks there, and walks back. The neck and
  head are then posed as two bones reaching for a point, over the idle clip, so it goes on breathing and swaying.
- **`mouth` in the tack's bridle.** Where a mount drinks from is content, beside the bit (`models.json`). One without it, or
  with no neck bone, does not drink: the stag beetle only goes with the brush and looks about.
- **Guards already hear.** Phase 55's Next list had "a stranger warned off at one gate is known at the other". Warnings have
  been kept per city, not per guard, since Phase 40, so there was nothing left to build.

## Phase 57: Breakfast at dawn

- **Breakfast is what supper left.** A night lasts 30 real minutes and a find by the fire 8 to 15, so nothing brought home by
  day is still there at dawn. Instead a supper eaten to its end leaves something (`meal.breakfast.kept`), which keeps until
  morning however long that is. A supper called off leaves nothing, and a camp that had none has no breakfast.
- **Breakfast is a supper.** It runs through the same steps (due, cooking, eating) with the same cook visual and portions, and is
  called off the same ways (a cry, its cook struck down, the hour turning, nobody at it within 90 s). Only who cooks, the
  lines and the length differ. What was kept never outlasts the morning, eaten or not.
- **The watch makes it.** It is the one already up. The others sleep on at their seats, as easy to creep past as by night,
  until it is warm; then they rise one right after another (within 3 s) instead of in their own time (1 to 20 s). With the
  watch struck down in the night, the first of the others gets up to see to it.
- **The watch calls the camp up anyway.** With no breakfast it says one of the set's new `wake` lines within 10 s of dawn, so
  the cult, which has no meals, has a morning too. A watch that is dead, fighting, stunned or asleep by a spell calls nobody
  and the camp gets up as it did before. The validator requires `wake` lines of every camp's set, as it does `stoke`; the
  server does without.
- **No new messages.** What is kept is one more `CampStock` pile. It never lies there while something cooks, so a camp still
  sends at most eight. A 0.49.0 client draws a plain box for it.
- **Where the cook stands.** The kept food lies nearer the fire than the piles do, and the nav grid's 2 m cells may call the
  side toward the fire blocked, so the cook takes the first open side of it. A test plays a night and a morning at every camp
  in the world and checks that each one that had supper has breakfast.
- **A meal's time runs from when its cook sits down to it.** This holds at supper and at breakfast. The others eat from when it
  is served, so a slow cook, or one held up on the way back to its seat, never misses its own meal however short the content
  makes it. A cook struck down or off to a fight is not waited for, and the hour turning still ends any meal. Reckoning the
  walk when the meal was served was tried first, but no reckoning knows how long a stun or a snare will last.
- **Leftovers are of the meal that was cooked.** The camp remembers the very find its cook made supper of, so it makes no
  difference if another of the set's finds shares its `left` visual, or if the cook is a named rare with a set of its own; if that
  meal has no `breakfast`, nothing is kept.
- **No breakfast, no lying in.** Should nobody left in the camp have a breakfast of what was kept (its rare cooked it, and has
  gone or been charmed away), or nobody get to it in time, or the cook be lost at it, the food is thrown out and the watch calls
  the camp up as on any other morning, within 3 s.

## Phase 58: Trades and quiet moments

- **Three features in one change.** At the user's request a phase now bundles more, so each review round covers more: the
  city trades, a ridden mount's manners and a camp's mornings were the three lines of Phase 57's Next list.
- **A smith and a washer are grooms of other trades.** Their rounds are Phase 54's route tasks, generated in
  `tools/gen_world.py` like the groom's, so the server needed nothing new for them. Each works by day; the washer's round runs
  between the city's well and its wash place, so `WASH_WELL` says how far the well stands in front of the tub (Cragmouth's
  well stands in its main street, so its wash place keeps 7 m off rather than 5).
- **Where they work.** The smithies and wash places keep clear of the cities' walls, their streets (Emberhold's smithy first
  stood on its north street, beside where the dead rise), the other townsfolk and their rounds. A smith's line of work lies
  1.15 m in front of the smithy, only 0.05 m wider than a body; where that falls in a 2 m path cell the server calls blocked, a
  walk longer than a step (from the quench tub back to the hearth) looks for a path and can stall, so each smithy sits where
  its line of work is in open cells. The grooms' round test now runs every smith and washer too.
- **Those who work a round do not go shopping.** A washer between the line and the well bought a garnet off the hawker and
  carried it to the tub. Grooms, smiths and washers never go to a hawker's tray now; the other townsfolk still do, and the
  shopping tests keep everyone but the one they watch from buying meanwhile.
- **Dozing is drawn, not sent.** Any creature that sits at night with nothing in hand is drawn dozing, and one that dozed
  stretches as it gets up by day (or starts, if woken at night). The server already says who sits and whether it is night,
  so no message changed; a creature resting at night for some other reason dozes too.
- **The watch nods off late in the night.** The game server tells each zone how far through the night it is (`night_part`,
  0 at dusk, 1 at dawn), so a zone loaded at 3 AM knows it is late. From `camp.nod_from` the watch now and then sits at its
  own seat and nods off, as fast asleep as the sleepers are (hailed, it is asleep; one can creep past). Its nod's time runs
  from when it is seated, the walk there only an upper bound. Only a nod that runs out on its own ends with a start and a
  `startle` line; a cry, a fight, charm or dawn ends it plainly.
- **A still rider's mount.** The client alone decides it: still for 2 s, out of a fight and not casting, the mount looks
  about (the rail manners' look) and now and then shakes itself; it stops as soon as the rider moves.

## Phase 59: Quests and bounties

- **No protocol change.** Offers, choices and bounties are all dialogue options with a key ("choose:QUEST:ITEM"), which the
  protocol already carried; a key is at most 64 characters, so the content check adds up the quest's and the item's ids. A
  0.51 client can therefore take bounties and choose rewards, by name only.
- **Dailies are kept in the quest book**, as the day each was last done, and forgotten once a later day's is recorded: at
  most a day's worth is saved. A clock set back gives no second go: once a daily is done on a day, every earlier day is
  closed, to taking and to turning in, until the clock has caught up.
- **Three bounties in turn, the same for everyone.** The board shows the next three of its list each day rather than a
  random draw, so friends see the same ones, none is missing for weeks, and nothing has to be saved. A bounty taken one day
  can be turned in on another, and uses up the day it is turned in.
- **Seals in three tiers**, so that a level 60 cannot farm level 20 bounties for level 50 gear. The seals and what they buy
  cannot be traded or sold. Boards of one tier pay the same seal: a clerk takes copper earned in another zone.
- **The gear seals buy** is half as strong again as a rare piece of its level, and only jewelry, cloaks and masks, so that
  dungeon armor and weapons stay the reason to go into dungeons. One of each: choosing a duplicate is refused, and another
  can be chosen.
- **Abandoning gives back goods already handed over** (trade loot, seals), since the clerk takes the seals before showing the
  chest; not what the quest had creatures drop for it. Without room for them the quest is kept.
- **A choice shows only what one can use**; when nothing is usable, everything is shown (better a gift to a friend than nothing),
  and when one thing is, it is given without asking.
- **Ten older boss quests** gave one fixed chest piece, useless to most classes. They give a choice of the four kinds now.
- **Outposts are placed last**, clearing only trees and rocks within their own ring, so a zone's camps, roads and seeds stay
  as they were. Hollowpine's stands west of the crossing, because an ogre camp is 39 m from the middle.

## Phase 60: Boss fights and quest guidance

- **One colour for every strike's ground**, whatever its school. Red ground means "get off it"; the school shows in the burst
  when it lands. Colours per school would have to be learnt, and several lie close to grass, snow or lava.
- **The server judges by where one stands as it lands**, not when it began. The mark is drawn from the numbers the server uses,
  and the client's own test of a shape is checked against the same cases.
- **A strike must leave a second to notice it** and be escapable at a plain run, with nobody's speed buffs. This is a rule in the
  content, checked in three places, not advice: a boss that cannot be avoided would teach players to ignore the marks.
- **Marks under several foes never overlap.** Whoever stands too near another's mark gets none of their own: six run together
  could be wider than anyone can leave in time. For the same reason a creature waits to wind up while another's strike may touch
  the ground it would mark (judged by the round about each, so sometimes a little too careful).
- **Whoever comes into the zone while a strike winds up is spared by it**: they had less than the full warning, or none.
  So is one who cannot see the creature, however far its strike reaches: nobody is hit by what they were never shown.
- **A root calls off a charge**, before it starts or while it winds up. Other strikes need no legs and land all the same.
- **The creature stands still and does not swing while it winds up.** Its next swing comes later by as long, so a strike is a
  pause in the fight and not extra damage on the one holding it.
- **Pets are spared.** They cannot be told to step aside, and a pet class would lose its pet to every boss.
- **Harder hits than before**: the old area attacks could not be avoided and were weighed for that. The new ones hurt but do not
  kill a healthy player of the level outright.
- **Guidance is worked out on the server**, once a second at most and sent only when it changes: what a character may take on
  depends on faction, level, earlier quests and the day, and the client knows none of it for certain.
- **Hunting grounds are camps, not creatures.** Tracking stays the rangers' skill.
- **Any quest but an epic can be shared**, with those who could take it from the giver themselves. Bounties must be up that day.
  The epics stay a class's own walk. An offer not yet answered is not replaced by another (the answer names no quest), and one
  who ignores the sharer is not asked.
- **What is shown on the maps is chosen per session** (kept from zone to zone, until one leaves the world), not saved: it is a view, and a forgotten one would look like a fault.
- **Reconnecting in the middle of a strike spares nobody** (review of PR 56). Only one who comes into the zone from elsewhere is
  spared; a player who drops and returns stands where they stood, or pulling the plug would be a way to dodge.

## Phase 61: Stages, contracts and titles

- **A stage is latched to the lowest health reached**, not the health now. A healer among a boss's helpers would otherwise
  flicker it between two stages, and announce the second again each time.
- **What a stage brings waits three seconds**, so nobody is asked to read an announcement and leave a red circle at once. For
  the same reason a creature with several strikes leaves two seconds between them.
- **One blow through two marks ends in the last stage** and only that is announced.
- **New strikes, not more damage.** The stages add no rage beyond what a boss had: while it winds up it does not swing, so a
  fight with more strikes is no harder on the one holding it, only on those who stand still.
- **A boss's helpers have no strikes.** Creatures wait for each other's marks, so a helper's would hold up the boss's. The
  content check refuses it.
- **A contract's kills ask for two of a group**, not a full one: finding one other is possible on a quiet server, finding five is not.
  The raiders' contract asks for six, since both its zones are built for raids. It wants a captain and not a boss, because the
  daily raid bounty and the lockout already belong to those.
- **Contracts turn on Mondays at the bounties' hour (UTC)**, for everybody alike: a week counted from each one's own last turn-in
  would drift apart within a group.
- **The Cinderspire's contract is out of doors.** Its zone has no dungeon of its own, and two boards for one dungeon would be the
  same evening twice.
- **Titles are worked out from what is on record**, never stored as earned: a changed rule applies at once, and a level lost
  takes a level's title with it until it is regained. Only the choice, the bosses slain and the count of contracts are saved.
- **Titles follow the name and carry no bonus.** They are for others to see; a title worth points would be no choice at all.

## Phase 62: Hired companions

- **A companion is a pet with a mind of its own**, not a player without a client: it uses what creatures and pets already do (moving,
  threat, being hit), and nothing that is about players (inventory, quests, loot) has to know of it. It is kept apart from a class's own
  pet, so a magician may have both.
- **Its strength is a player's, times a share.** Stats, common gear and spells come from the same formulas at its player's level, so a
  change to a class reaches its companions by itself. The damage shares were measured with the simulator: about 60% of a real player's.
- **It asks for coin and time, not upkeep.** The two hours count only at one's side, and never run out in the middle of a fight. Sending
  one home gives nothing back, or hiring would be free for a short errand.
- **Players come first.** A player who joins takes a companion's place at once; the companion waits, its time standing still. The places left
  are dealt round, so nobody fills a group with their own three before the others have one.
- **They count for the experience, a little** (each 0.6 of a member when the kill's is split, and nothing for the group bonus). Free, they would
  make it wrong to play without them; at a full share, nobody would bring them.
- **They count as company for contracts.** A contract asks for a group because it is made for more than one, and that is what they are for.
- **No companions in raids.** Raids are for many people; a raid of six players and thirty hired hands is not one.
- **They see strikes a moment late**, and one time in ten too late. Never being hit would make them better than people at the one thing a
  boss fight asks. Class pets are still spared by strikes, as before.
- **"Stand down" lasts until the next order**, "hold" until one leaves the zone. A mender standing down heals nobody: a heal draws whoever
  hired it into the fight.
- **What was paid for is never dropped.** Someone taken off the list, or over a lowered limit, stays in the save untouched and comes back
  with the content that knows them.
- **What a companion is seen in is set by its kind** (`seen_in`): by its real gear, women in chain and plate share one model, and an archer
  looked like a knight.

## Phase 63: Deeds and friends

- **Deeds are worked out from the record, as titles are**, and never stored as done. New ones count what was done before them, and
  a changed one applies at once. What is stored is a tally by name, the zones visited, and nothing per deed.
- **Points buy nothing.** A deed that pays is a chore; the seals and the titles are there for those who want something for it.
- **One kind of thing per deed**, so that its bar always means something. A deed asking for a level and a boss would have none.
- **The list is sent when the page is opened** and when a deed is done, not with each kill.
- **An errand counts only with that companion there**: it is something done together. Any kill that is credited to their player counts,
  however easy, or the errands of the low lands would be closed to whoever meets those people late.
- **Everybody's errand is somewhere else in the world**, from the glade to the Stormcrown, whatever city they are hired in: there is
  somebody whose errand lies on most stretches of the road.
- **Friendship lasts.** It is kept with the player and not with the hire, and so is the keepsake: sending a friend home loses nothing.
- **Keepsakes add shares, not points**, so one that suits level 24 is still of use at 60, only a weaker one than the gold clerk's. At
  12% at most a companion stays well below a real player.
- **Keepsakes are not to be traded** and are worth nothing to a merchant, as everything the seals buy.
- **Two trades for the same seals wait to be told which** (review of PR 60). A giver takes what a quest asks for as one talks to them;
  when several quests want the same thing and there is not enough for all, nothing changes hands until the player picks one ("Hand over").

## Phase 64: The group board

- **One notice each, and a group's leader posts for the group.** It goes with the lead when that passes on, and comes down by itself:
  after an hour, when the group is full, when its owner joins someone else's group, or leaves the world. The words of the one who
  wrote it do not go with the lead: they would stand under another's name, and be read by people who ignore their writer.
- **Whoever asks is let in by the notice's owner**, never by the board. Nobody is put into a group with strangers without a yes.
- **Levels are a rule, parts are a wish.** One outside the levels cannot ask; a wizard may ask where a healer is wanted, and the owner
  decides. A new notice is told only to those it suits in both.
- **A raid's notice takes groups, from their leaders**, as raids are made of groups. Someone on their own may answer it too, for a place
  in the raid leader's own group.
- **Notices are kept in memory only.** One lives an hour at most and only while its owner is in the world, so after a restart there is
  nothing worth bringing back. No database change.
- **Its words count as chat.** They pass the word filter, a muted account cannot post, and people who ignore each other do not see each
  other's notices, on the board or from a herald. An ask that is waiting lapses when one of the two comes to ignore the other. The
  words go into no log either.
- **An answer is to the ask that was shown**, by its number, and not to whoever of that name is asking by then. `/letin` and `/turnaway`
  go by the name, as the one who types sees no number.
- **To ask to join a raid is to ask for that raid.** Should it disband, the ask lapses, and does not turn into one for the next raid.
  Where none had formed yet, it is for the one the notice's owner forms. One who asks alone asks for a place in a group in the same way:
  the ask lapses when that group breaks up, joins or leaves a raid, or when a raid's lead goes to another group's leader. A click on Join carries what the
  notice was when it was shown, and the group the player was in, and is refused, with the board as it is, if either has changed.
- **Who asks to join you waits for whatever else you were asked.** Anyone may answer a notice, so their popup does not take the place of
  an invitation or a shared quest, and they come one after the other.
- **The board opens anywhere** (N, `/board`). Having to walk to a city to find company would keep the hunters it is for from using it. The
  heralds are there so that a city lets newcomers know that there is such a thing.
- **`/who` says LFG only of those with a notice up.** It used to say so of everybody without a group, wanted or not.
- **A level is no reason for `/lfg` to be narrow**: a quick notice is for everyone who would share experience with its owner.
- **Companions talk about nothing that matters**: no hints, no quests, so that nobody has to read along. Every four to eight minutes, never
  in a fight, and not the same again while there is something else.
- **Tick boxes are drawn in our own colours** now, in every window: the engine's empty box could not be seen on our dark ones.

## Phase 65: World events

- **One at a time on the whole server.** They are there to bring people together; two at once would part them.
- **Picked by who is online**: a land in reach of the levels of those in the world comes up more often, so that a call is mostly for somebody.
  With nobody in the world none is called.
- **What one does is worth the same whoever one is**: harm dealt, healing at 0.8 and blows taken at 0.35 of it, so that a healer or a tank is
  not behind. Only healing that heals somebody counts, and only for someone who is in the fight.
- **Measured against an even share**, not against the best one there. Somebody far stronger does raise what an even share is, but a quarter of it is
  a good part already and three quarters a great one, so that nobody has to come first.
- **Paid are those who are there when it ends.** Whoever has gone (to another zone, or out of the world) is not, and no longer counts towards the even
  share either. What they did is kept until the end, should they come back in time.
- **It grows by those there, up to twelve**, and by less than each one adds: more people is always easier, never pointless.
  Two hired companions weigh as much as one player: without that, one player with three of them made short work of what was made for a crowd.
- **Whom it is beneath neither counts nor is paid** (grey levels), and does not make it harder for the others.
- **A lost event pays 30% and no tokens.** Coming for nothing would keep people away; being paid in full for standing about would be worse.
- **Tokens are handed in like quest goods**, by twelve quests that can be done again and again, so there is no new kind of shop. With no room in the pack
  their worth is paid in coin: nothing is lost, and nothing is dropped on the ground.
- **The gear fills waist, wrist and ear**, which the bounty clerks' does not, and sits a little below the bosses' of the same levels.
- **The heralds send people only from a city**, and only to an event that suits them: it is a way to join in, not a way to travel.
- **Of an event elsewhere, the panel shows only one that is for you.** One for other levels is on the world map and in `/events`, and is not put
  before you. In its own zone you see it whatever your level, and that it pays you nothing if it is beneath you.
- **A raider drawn off goes back to its road.** Pulling one across the zone does not stop it, or a lone runner could win a raid.

## Phase 66: Delves

- **A floor is an ordinary zone** with a made-up id (`delve:3:7`: the third opened, floor 7) whose definition is built in memory. Movement, combat, loot, companions and
  chat need to know nothing of it. The zones' list in the content is never touched while the server runs.
- **The client gets a kind of place, a seed, a number of rooms and whether it is dark**, and builds the same layout. The layout hash is compared as
  in every zone, so that a difference would show.
- **Nothing of an open delve is stored.** Characters and corpses in one are saved as being by its door, so that a restart or a crash loses
  a floor, never a character's things.
- **Creatures are moved to the floor's level** from kinds near it, at most a few levels off if the place has them. New ones for every level would
  have been 200 more creatures that look the same.
- **It is measured in the simulator** (`emberfall-balance-sim --delve`): floor 1 is easy, floor 10 is about as far as a simulated party gets, and at 15 it
  mostly loses, whether it is one player with three companions or six players. People play better than the simulator does.
- **Packs grow in number with those who come, and hardly in toughness.** With both, six players had a far harder time of it than one.
- **Harder with depth, without an end**: health by 10% and damage by 6% of floor 1's for each floor; the level rises by three at most, or creatures would
  resist everything.
- **Experience is worth so many kills of the floor's level**, not a share of a level: at level 59, a share that is modest at level 20 would have
  been four times faster than anything else.
- **The creatures one does not kill make off when the keeper falls.** Clearing every room would be the best way to earn, and the dullest.
- **Three ways on offer, the same until one is taken**: closing and opening the window again does not deal new ones.
- **The way deeper is not chosen**: it leads to another kind of place each time. Choosing is for the start.
- **Who opened a delve, or the leader of their group, says when to go deeper**; if neither is there, the leader of a group that is, or else anyone. Not while someone lies dead or a corpse with things in it
  lies there: it would be left behind.
- **Opening one takes along the group members within 40 metres of whoever opens it** (alive and out of a fight), without asking each. Being there with the group is
  taken as wanting to come, a delve costs nothing, and `/delve leave` leads straight back. Whoever stands elsewhere follows when they like.
- **Whoever comes back after losing their connection joins the floor the party is on by then.** The one they left is gone once the others went deeper. If it is full,
  they stand at the door, and `/delve join` takes them in once there is room.
- **It is open to those who have been in it and to the group of whoever opened it**, not to any other group one of them joins later.
- **Spells and strikes grow with depth as blows do**, the poisons they leave behind too. They are what one can step out of, and would otherwise be
  nothing to fear far down.
- **One may begin at one past one's own deepest floor**, whoever comes along. A friend can take somebody deeper, and floors done together count for both.
- **A floor beneath one's level pays nothing and goes on no list**, but nobody is kept out of it.
- **The list is by depth, then by time**, one row per character and week. The old week's first three are shown for a week more; older ones are deleted.
- **A body about to burst names nobody**: the one it belonged to is dead, and nobody's cast bar should show it. Companions and pets are spared, as
  nobody can tell them where not to stand.
- **24 delves at a time.** One costs about as much as a small dungeon; this keeps a full server within its tick.
- **A row of the list that the database refuses three times is lost at the next restart**, and logged. The list is for fun; nothing that is owned hangs on it.

## Phase 67: Creatures of our own

- **Blender makes the body, Python the movement.** A body needs a modelling tool; a movement is a page of numbers that is better read, compared
  and checked as text. CI can tell a stale clip without having Blender, and the files are the same on every machine.
- **Polyfork's animals keep everything they came with.** The clips are added behind the original data, and the file records where that ended, so a
  second run starts from the original. CC BY asks that changes are named: the pack's `LICENSE.txt` does.
- **Low, flat and vertex-coloured**, 2,000 to 6,000 triangles with one material, because that is what stands next to them.
- **Reach is unchanged.** Each new model has the collision radius of the one it replaces: the server measures a creature's melee by it, and a new
  look should not make a fight harder.
- **A creature may not be a bare shape.** The rat, crow, spider, beetle and boar of levels 1 to 3 had been drawn as capsules or as our first
  box models since the test zone, unnoticed because their data was valid. The validator now refuses it.
- **A snake is one long chain of bones moved by a wave**, not a clip per kind: the four serpents share their movements, and differ in body.
- **Models no longer used stay in the build** (about 12 MB): delves and events pick creatures freely, and they now have fight clips.
- **Whatever casts has a movement for it.** A marked blow is meant to be seen coming, and a beast that stands idle until it falls does not show
  it (PR #64 review: the ghoul had lost its own with its new body, and the animals never had one). As the blow falls it strikes: the clip for casting, played once more, looked like
  a second warning.
- **The dead lie on their trunk**, and a limb under them may go into the ground: resting on the lowest point held dragons up by a wing tip.

## Phase 68: A second outside audit

- **Checked first, then fixed.** The report was a list of claims: each was read against the code, and what follows was left as it is.
- **A login is not tied to the address of the game connection.** The two may rightly differ (a carrier's shared addresses, IPv6 beside IPv4). Eight tries per
  connection, and the limits per address and per account, bound what one can cost.
- **Who joins a delve late**: the creatures' health and blows grow with them, the number of creatures does not. Whoever was on a floor before may come back to it, keeper awake or
  not: they lost their connection, or stepped out for a moment.
- **Those carried along by a stronger party** still get the floor on the week's list: a floor is made for the strongest of those who go.
- **Whoever died in an event or a delve** but did their part is still paid.
- **A blow already marked when one arrives** may fall on the newcomer: they are sent the mark as they arrive.
- **Three levels short** (`kEventLevelsShort`) is as far below an event's lowest level as it pays: the con colours only say what is beneath one, not what is far above.
- **Companions leave when their player falls**, as pets do. They are back once their player is up, with the time they were hired for.
- **The download link must be https**, at the server too, which refuses to start with an http one: the refusal that carries it comes before there is any encryption.
- **Pins kept under an address as it was once typed** are still found, and move to the one way of writing it the next time the server is confirmed.
- **Leaving the group gives up the way back into its delve, not one's place in it.** Whoever leaves or is sent away while down there stays on the floor, and goes
  down with the others when they go on: from then on the delve is theirs again. (Logging out before that is leaving it for good.) To throw people out of a dungeon is worse than to let them finish it.
- **Full tables of failed logins and of addresses drop an old entry for a new one** (PR #65 review), rather than shut everybody new out: a wait may
  end early under a flood that fills thousands of entries, and the tries per connection still hold.
- **A client gone back to an older version** may ask for a server's fingerprint again: it does not know the new way of keeping it. It asks; it trusts nothing by itself.

## Phase 69: Cities under attack, and marks for deeds

- **Blows at the gate are parts of a health bar.** City guards are level 60 and made to be unbeatable; a raider of level 8 would die in one blow, and one of
  level 50 could not scratch them. Between the watch and the raiders each blow takes a set part of the other's health (2 in 100, and 0.4 of the leader's). Against players both fight as they always do.
- **The watch alone lose.** If nobody comes every city falls, in about four minutes, with five to eight raiders stopped (a test plays each one). They are there to give the players time.
- **Kills are the players' unless the watch did more of it.** Elsewhere guards claim what they kill, so that nobody has their levelling done for them. At
  the gate that would punish whoever fights beside them.
- **Bystanders are left alone.** A city is where people bank and trade, and where level 1 characters begin. Raiders set upon nobody the event does not suit, nor
  anyone who arrived less than ten seconds ago, and their marked strikes pass such people over. Whoever strikes first is fair game. No shopkeeper is ever attacked. A shopper of a fitting level who stands
  in the raiders' way may be; the plaza is off their road. Only those at the gate, where help
  gathers or within 40 m of a raider count towards how many come, so whoever shops at the plaza does not, unless a raider is drawn that way.
- **Dying at the gate costs no experience**, nor does dying of the poison of a raider who fell first. People should run towards it.
- **The attackers come up to a gate and through it, never to the plaza.** The road ends a little inside, and there they are counted as through.
- **Losing leads on; winning ends it.** One event at a time, as before: the next is called a minute later if anyone it suits is on, and is let go otherwise (it does not wait for whoever comes on hours later). The panel says
  what is at stake before the event is lost. Chains cannot be circles, so each comes to an end.
- **Two attacks only ever follow** (`only_after`), so that they stay the thing that happens when nobody went.
- **A restart ends an event and whatever it would have led to**, as it already ended events.
- **Marks are points, not a choice.** Titles are chosen; the mark simply shows what the deeds come to, so it cannot be hidden or borrowed. There are five, and the last takes
  most of the points there are.
- **Marks are drawn by the client at run time**: no image files and nothing to license, sharp at the size they are seen at.

## Phase 70: Giants, drakes and a guild bank

- **What may not go into the guild bank**: no-trade and summoned things, and bags with something in them. It would otherwise be a way round no-trade.
- **Only from the pack and back to it**, not between one's own bank and the guild's: one place that can be full or refuse at a time.
- **Nothing moves while a change to the guild is being stored.** Two officers taking the last of something at once get one of it and one refusal.
- **Every member may look.** Hiding the bank from recruits would only move the questions into guild chat; the log is there for trust.
- **A guild with something in its bank cannot be ended**, by disbanding, by its last member leaving or by that character's deletion. What would become of it has no
  good answer, and it takes the leader a minute to empty it. Things whose definition has gone from the content do not count, or no one could ever end that guild.
- **A guild ends only once every save that failed before has gone through.** The bank may be empty in the game while the stored one still holds what somebody
  just took out; ending the guild then, and losing the server before the retry, would lose it.
- **Deleting a character counts as a change to its guild**, one at a time like the others, and waits until guilds are loaded: two last members going at
  the same moment would each have seen the other still there, and the bank would have gone with them.
- **Rights are per rank and in the content**, not something each guild sets: the ranks themselves are fixed too.
- **Eight bodies, not one giant in three colours.** The point of the phase was that they no longer look alike, so each has its own proportions, weapon and way of moving. They share the code for
  moving, not the movements.
- **A weapon is a mesh of its own** in a creature's file, so that it can be put away. It vanishes from the hand rather than being laid on the ground.
- **The storm drake never lands** and the storm golem has no feet: neither can seem to slide, whatever their speed.
- **Colours were toned down after seeing them in the game**: its light makes blues far stronger than Blender shows them.
- **Scorchwing is a cinder drake**, as its kind is in the story, not the red dragon it borrowed.

## Phase 71: Dungeons with pieces of their own, and a larger guild bank

- **The layout stays what it was.** The kits only replace what is drawn; rooms, corridors and what stops a player are still made from the seed on both sides,
  so the server did not change for them.
- **Door leaves stand open, folded back against the wall.** A door that shuts would have to be known to the server, and to the mobs that come after somebody.
- **The kits cover the corridors' full look with cheaper mouldings.** The first version cost a third of the frame rate in the crypts; a plain
  moulding in the corridors and slimmer pieces brought most of that back.
- **A kit's colours are painted on its corners, with the place's own stone laid over them** by the shader. No new textures to ship, and the pieces look cut from the same rock as the walls.
- **The generated shapes stay**: they are what a biome without a kit gets, what stands in for a piece that a kit lacks, and what a layout with cells other than 4 m needs.
- **The daylight above the stair** is there to be found: it shows the way out from across the first room.
- **More room is bought, by the leader, with the bank's coin**: four sizes, 60, 72, 84 and 96 places for 50, 200, 600 and 1500 platinum. A guild pays
  for it together, and one officer cannot spend the purse on it. The coin is gone for good, which the economy can use.
- **Buying names the size that was seen.** An old page or a second click never buys the next size as well, and the button asks before it spends.
- **Limits are set by each guild, not by the content**, unlike the rights: how far a guild trusts its officers is its own affair. There are none until the leader sets some.
- **Stacks are counted by the time, not by the piece.** One arrow or twenty count as one: counting pieces would make a limit for potions useless for swords.
- **The leader has no limit.** They could lift it at once, so it would only be in the way.
- **What was taken is counted even where no limit is set**, by character and not by membership, and is stored with the bank. A limit set at noon knows of the morning, and
  leaving the guild and being asked back does not make the day new.
- **The day turns at midnight UTC**, for everyone at once. The page says how long that is, so nobody has to know.

## Phase 72: Visible armour

- **Each piece is modelled once and bent to the body at run time.** 80 pieces for 19 bodies would be 1520 meshes to build, ship and keep in step. The fit is measured from the models by a tool,
  so a new body needs no hand work, only a look at the pictures.
- **Four grades of shape, eight of colour.** Eight shapes for every slot and kind would double the modelling for differences few would notice; a colouring for each tier keeps every new tier visible.
- **One mesh for all that is worn**, made when first seen and kept. Five more skinned meshes for each player would have cost far more in a crowd than the triangles do.
- **Other characters' armour casts its own shadow only near the camera** (14 m); one's own always does, being one character that is always looked at. In a crowd of a hundred its shadows cost more than drawing it; the body still casts one.
- **The chest stays an outfit.** The models come dressed, each in clothes of its own cut, and a breastplate would have to go over all of them.
- **Ears may show beside a helmet.** Elves and orcs are known by them.
- **The slots are fields of the messages, not a list**, as the weapons, chest and head already were.
- **Pieces are data, not models in the project** (`client/data/armor_pieces.json`): they are never drawn as they are, so importing them would gain nothing.

## Phase 73: A full set of armour

- **A breastplate goes over the outfit after all.** Phase 72 left the chest an outfit because the models come dressed. Measured over their clothes, a piece covers them well enough; the skirts below it stay.
- **Sleeves and leggings are cut from the body itself**, as gloves and shoes were: only a skin that moves exactly as the limb does can cover an elbow or a knee. The plates on it are modelled.
- **A cloak hangs from two bones, posed by a few lines of script, not by a cloth simulation.** The client adds the bones to the skeleton. Two are enough to stream, to lie on the ground and to keep off
  the legs, and a hundred cloaks cost about 0.2 ms a frame.
- **The cut of what is worn on the back is part of its look** (`cloak:cloth_5`): those items have no armour type to tell a shawl from a cloak.
- **The server hides the helmet**, not each client: it leaves the head out of what it sends, so nobody can see what its owner chose to hide. The choice is kept with the friends list and the other social settings, which
  needs no change to the database.
- **From 14 m armour is drawn without its smallest parts.** The piece makers mark rims, studs and cords as they make them, so there is no second set of models to keep in step. One such mesh is built in a frame at most.
- **Other characters' armour casts its own shadow within 10 m** (it was 14 m): with eleven pieces the shadows cost more.

## Phase 74: Player bodies

- **New bodies are made out of the pack's own, not modelled from nothing.** They stand beside its characters, so they have to match them in style, and all of these share one skeleton of 22 bones and one set of
  movements. A garment can therefore be carried to another build by stretching it along the bones and widening it round them.
- **Made by a script, not by hand in Blender**, so that a face, a colour or a build can be changed in one line and all outfits made again.
- **A body for each kind of armour, with one head**, as the pack does it. Heads and outfits as separate parts would save about 10 MB, but the client, the armour's fit and the pack all take a body as one model.
- **The Duskborn are grey, tall-eared and white-haired, the Frostmane tall, fair and painted**, after how the game describes them ("grey-skinned exiles of the deep caverns", "tall clansfolk of the frozen north").
- **Halflings go barefoot**, as the pack's do. Boots show when they are worn.
- **The marks of the bodies are kept, not the bodies made again, in CI** (`tools/folk_made.json`), as for the armour's fit: two machines may differ in the last digit.
- **Everyone keeps their character**: only the look of a race changed, nothing in the database.

## Phase 75: Make your own character

- **A look is one number of 32 bits**, four for each of seven choices, kept as places in the lists of `content/looks.json`. It is small enough to go out with every player, and the server checks it against the lists. So a list may only grow at its end.
- **Nothing chosen (0) is the first of everything, and that is the look characters had**: the upgrade of the database has nothing to work out.
- **A head of its own on every body, put together by the client**, not a model for each combination (more than a million for each people). The outfit's own head is cut away as the model is loaded, by a list the tool makes.
- **Colours are a strip of 64 that the head points into**: the same mesh serves every colouring.
- **Heads are written by a script from the pack's heads** (`tools/folk_looks.py`), as the bodies were: a face taken from another people is resized and moved so that its mouth and eyes are where masks and helmets expect them.
- **Heads are data, not models in the project** (`client/data/looks/`), as the armour pieces are.
- **Colours in `looks.json` are written as the models' colours are**, which the renderer shows a good shade deeper. The windows show them as they will look.
- **Hair is hidden whole under any headgear**: parts of it would come through a helmet, and cutting each style for each helmet would multiply the work.
- **A barber changes the face and skin as well as the hair.** Players who made their characters before there was a choice would otherwise have to begin again.
- **The first visit is free only for characters from before.** Others have just chosen.
- **The price is agreed to by the client's message**: a customer who gained a level with the window open is asked again and never pays more than they saw.
- **No barber works on an illusion**: the customer could not see what they pay for.
- **One slot, two cuts of mask**: what the healers' and casters' items are called reads as a veil, what the fighters' are called as a mask (`appearance.json` → `worn_as`).
- **Fewer triangles for far heads were tried and dropped**: they saved nothing measurable and took 2 ms a head to make.

## Phase 76: Deeper delves

- **Doors are part of the layout, and only shut or not is sent.** Server and client work out where they hang from the seed, as they do the rooms. A bit for each of two kinds (the keeper's, the hoard's) is all the network carries.
- **A shut door is a wall on both sides**: bodies, sight and the creatures' way-finding all ask the same collision map. A keeper cannot be shot at from outside, nor drawn out before its time.
- **Doors never shut again.** Closing them behind a party would lock out whoever fell and came back.
- **The hoard's room is laid out last**, from the numbers left over, so floors without one are exactly as they were, and no other dungeon moved.
- **If there is no room for it, the next seed is tried**: an elder without a hoard would be a broken promise.
- **Elders ask for the hunt, never for a goal**: the elder is the floor's task, and two at once would only make it longer.
- **The first floor has no goal**, so that a newcomer meets one new thing at a time.
- **Wardstones, the captive, the lamp and the chest are creatures** that cannot be fought (the wards: only broken). They have a place, a name and a model already, and the client can point at them.
- **You choose what you take, and it is something you have not got.** A chance at the right piece would make people run the same floor for weeks; the tallies are there for whoever has it all.
- **The hoard is each player's own.** Nobody rolls for it or can take another's.
- **Leaving without choosing gives the tallies**, whatever the way: deeper, by the stair, by a spell, or out of the world. A lost connection costs nobody their reward.
- **"Alone" means the only player.** Hired companions count as part of the player who pays them: without them, half the classes could not enter the list at all. The floor must have had one player from first to last, so
  nobody is carried in.
- **The list for those alone is a table of its own**: one character may be on both lists with different floors.
- **Elders were made a little milder than first drawn** (4.2 times the health and 1.15 times the damage of their people, from 4.6 and 1.25): one or two players with companions won a third of their fights on floor 10, against four in five
  with ordinary keepers. Now it is about half.
- **The orcs are new models, not the pack's Orc Brute**: raider, hexer and warlord share a skeleton with the giants, so their movements are the ones already written.

## Phase 77: Guild halls

- **A hall is a private copy of a zone, one for each guild** (`hall:<guild id>:<which hall>`, so that a better one is another place and everybody inside moves over), as a delve's floor is one for each party. It is made when the first visitor comes and taken away when the last has gone.
- **Three halls, each bought in place of the last**: lodge, great hall, keep. They are drawn by hand in a table (`tools/halls.py`), which writes the content the server walks people through and gives Blender its measures, so the
  walls you see and the walls you bump into cannot differ.
- **Paid for out of the guild bank, by the leader**, as more bank room is. No new kind of money, and the bank's list shows where the coin went.
- **"More bank space" comes on top of what was bought in Phase 71.** The hall adds its vault's places to the bank; nothing already bought loses its worth.
- **A hall is never lost and costs no rent.** A guild that stops playing for a month should find it as it was.
- **You go in from a city and come out where you went in.** A hall has no place on the map, and must not be a way to travel or to get out of a fight.
- **Logging out in a hall puts you at its door in the city**, as in a delve: the hall may be gone, or your guild, when you come back.
- **Members only, unless the guild opens its doors.** Guests may look round and use what any city offers them too (their own bank, the supplier, the stations). Nothing of the host's is theirs: the guild page of
  the banker is always the visitor's own guild's, and doors, crest and trophies ask for membership and the right each time.
- **Trophies are for the look of it and give no power.** Otherwise a guild without raiders would be weaker everywhere, and a hall would be something one must have.
- **A trophy is won by a member's credit for the kill, once for each guild**, with who and when. Kills from before this phase do not count: there is no record of which guild they were won for.
- **Which trophy stands where is the officers' to say** (a right of its own, `hall`); all that were won are kept, placed or not.
- **A crest is one number of 32 bits**: a pattern, a symbol and three colours, kept as places in lists that may only grow at their end, as looks are. No pictures from players, so nothing to police.
- **Hall, crest and trophies are stored with the bank, in one transaction**: coin spent and hall gained are never one without the other.
- **No fights between players**, in halls or for them.
- **A hall's light is painted on, not lit.** Lamps enough for a keep would be too many lights for the Compatibility renderer; the painted ones cost nothing and look better.
- **The crest is a patch of its own on the cloak**, drawn from 22 metres and nearer. Painting it into the armour's mesh would make a mesh for every guild and every set of armour.
- **Whoever has the right `hall` can give the guild a crest before it has a hall.** A new guild should have something of its own on the first day.

## Phase 78: The first hour

- **The lesson is a quest.** The server keeps quests already: where one is, what comes next and what it pays. A tutorial of its own would have been a second one of those, and a place apart would have hidden the city from new players.
- **It is learned in the city itself, not in a closed-off place.** Others walk by, and the last step ends where the game begins.
- **A new kind of step, `act`**: something the player does themselves (use an ability, sit, wear, size up, loot, go somewhere, hire, finish a delve floor). What had been done already when the step comes up counts at once, where that can be seen (what one wears, where one is, who is with one).
- **Begun unasked, and left with two clicks.** Nobody is asked whether they want it before they know what it is. Whoever skips is told who still has it, and it is not begun for them again.
- **Straw dummies are creatures that do nothing**: no blows, no experience, no loot, no part in any count but the lesson's. So every class's abilities work on them with no rule of their own.
- **The words for keys are the client's.** Content says `{interact}`; the client puts in the key the player has set. The check refuses a name that is not one of its actions.
- **One suggestion, not a list.** The best fit for one's level, a giver close by before one far off. Whoever wants to choose has the signs over people's heads.
- **Tips belong to the client**, which sees all that they are about. The server is not asked, and nothing about them is sent to it.
- **At most one tip at a time, over the chat window.** In the middle they hid the character, and at the bottom the spell gems.
- **The pace was left alone.** It was measured first: about an hour to level 10 for every class, without a death. More experience for each kill would have made the quests worthless.
- **The first companion costs nothing**, once for each character. Whoever has just spent their purse at a merchant's could not have finished the quest, and it is there to show what companions are for.
- **T and L reach for whoever is beside you** when the target is none or of the wrong kind. A person clicked on is still the one spoken to.

## Phase 79: Class lessons

- **A lesson is brought off, not read.** "Use Soothing Trance" can be done on a wall. "Let it sleep until it wakes by itself" cannot be done without understanding it. So there is a second new kind of step beside `ability` and `learn`: a `feat`, which the server sees for itself.
- **The feats are in code, the lessons in content.** What a feat is takes looking at the fight; which class is asked for which, in what order and in whose words, is `tools/class_lessons.py`.
- **Feats are looked for only while asked for.** Each player carries one flag, set with their journal. Nobody else costs the tick anything.
- **Grey creatures, straw, pets and townsfolk do not count.** Otherwise every lesson would be done on a rat.
- **A lesson belongs to all who teach the class, not to one person.** A quest had one giver until now. Players start in three cities, and a lesson begun in one should not send anybody back there to finish it.
- **The trainers give them, not somebody new**, where there is a trainer. One goes to them for scrolls anyway. Only the three classes without scrolls have new people.
- **The talk comes before the scrolls only when there is a lesson to talk of.** Buying a scroll must not cost everybody another click for ever.
- **Level 25 is the last at which they are offered**, so that nobody at level 40 is sent for by a teacher.
- **They pay in coin for the next scroll** rather than giving it: where scrolls come from is one of the things to learn.
- **The trainer's window shares its place with the spellbook.** Between the quest list and the chat there is room for one of them; opening the one closes the other.

## Phase 80: Levels 10 to 20 and groups

- **The stories are open to everybody**, though each is one city's own. By level 11 players from all three meet in the same fens, and a story closed to two in three of them would keep friends apart. The city's standing with you is what they give.
- **They run through people who stand where the hunting is.** Whoever hears the end of one part gives the next, so nobody walks back three zones for a word. Only the last part goes home.
- **Only the dungeon parts of a story ask for company** (one or two in each). A hired companion counts, as for the bounty contracts. Nothing out of doors does, and there is always something else to do alone at the same level (`first_hour_check.py` sees to it, now to level 20).
- **The giver may be farther off the higher the level**: two zones from level 9, three from 14, four at 20. The road leads outward; a level 18 character does not live at home.
- **Group lessons are five feats, for three parts.** In front (it hurt you and nobody with you), behind (it hurt somebody with you and never you), and healing somebody it was hurting. Each class has exactly one of the three. "Together" comes before them and "one at a time" after.
- **They are judged by who was hurt, not by threat.** Threat is a number the player never sees. Who got bitten, everybody saw.
- **One down while another waits** allows for a quarter of its health: songs, damage shields and a companion's stray blow would spoil it otherwise.
- **For the one in front, somebody who only heals is company too.** The teacher tells tanks to bring a healer, so a healer who never strikes must count. For "together" both have to hit.
- **Players in the group and hired companions are company; servants are not.** A wolf spirit teaches nothing about groups.
- **What passed between a creature and each player is one list of flags** on the creature, in place of two lists of names, and is forgotten when it goes home.
- **Camps set by hand come after those the seed scatters**, so that nothing already in a zone moved.
- **The rewards are smaller than those of the first ten levels** (a fifth of a level for most). There are more quests here than anybody needs, and doing all of them should not skip the zones they are in.

## Phase 81: Levels 20 to 35

- **One story for all three cities, not three.** Phase 80's three stories end at one lamp on one shore, and from there the road is the same for everybody. One long story gives friends from different cities the same next thing to do.
- **It stands on its own.** Whoever never met the Ninth Patrol may begin it.
- **Eight of its eleven parts can be done alone.** The three in the dungeons ask for company, for which a hired companion counts. Each dungeon has two more quests, so that one trip down has more than one reason.
- **The second lessons need not follow the first.** They are for level 21 and up, and a character who skipped school should not be sent back to a level 3 quest to learn a level 24 spell. They close at level 40.
- **Two for each class, where the class gets something new to do,** not at the same levels for all. A lesson is about abilities learned within a level or two of it.
- **Three ills at once is for necromancers only.** They are the only class with three that do not replace each other. For the same reason two asleep at once is the enchanter's: the bard's two lullabies share a line, and the second ends the first.
- **A drain counts as an ill.** It works over time and shows on the creature like the others.
- **For one spell that catches three, a creature it lays something on counts as one it hurts.** Otherwise a burning song would never count, for it hurts nobody at the moment it is sung.
- **"The brink" is under three tenths of their health before the healing lands,** and somebody else's, a companion's included.
- **Sleepers are counted within 50 m, foes held only within the reach of a fight.** One puts creatures to sleep from afar on purpose; "holding" three means that they are at you.
- **The rewards are small again** (about a fifth of a level). Levels 21 to 27 were already rich in frontier quests: with these, all the quests done once are worth some 23 levels' experience between 20 and 35, more than enough without fighting for its own sake.
- **A giver may be five zones off from level 25.** At four, a character alone had nothing at levels 29 to 36: the Gloomfen Bog and the Shattered Steppe are five zones from any city.

## Phase 82: The robot player

- **It plays in the server's own code, not over the network.** A zone runs as fast as the machine allows, so all fourteen classes get to level 35 in minutes. The network, the login and the client have their own tests.
- **For its quests it goes by what a client is told**: the offers, the dialogs, the guide's goals. A quest it cannot follow by those is one a player cannot follow either. The way around walls, and what stands about, it takes from the zone itself: finding a path by eye is not what is tested here.
- **It is a mediocre player on purpose.** Its fighting is a short list of rules for each class. What it can do, a person can; what it cannot is looked at before the game is changed.
- **In CI it plays levels 1 to 10 only, and fails only if a class does not get there in four game hours** (they take 0.8 to 1.4). A single quest set aside does not fail it: any change to the content shifts the dice, and a check that fails by luck is soon ignored. The whole road is for before a release.
- **A named creature somebody seeks comes for sure, the next time its place fills.** This is settled when the one in its place falls, so whoever steps out to sell does not lose it. For everybody else it is one time in four as before, and so is what it drops worth. In raids it stays a matter of luck.
- **The giver of a lost letter has another, with no charge and no limit.** Quest goods cannot be sold or traded, and it is given only while the step needs it and none is carried. While a body still lies somewhere, the guide leads to the body first.
- **Who carries what a quest collects is worked out when the content loads**: common creatures of about the quest's level whose loot has it at least one time in five. Written by hand it would go out of date with the loot.
- **Recruiters at three camps, not at every one.** These are the ones by the dungeons of levels 15 to 45 whose quests ask for company. The fee is the same as in the cities. Each camp has four people to a city's eight, so a city still offers more choice.
- **The pace was left alone.** With all the quests, the robot reaches level 20 in about three game hours and 35 in six to ten, about a third of the simulator's time for fighting alone. It never reads, looks around or loses its way, so a person takes longer. The curve is meant to be steep from 50 on, and that is untouched.

## Phase 83: Slower levels, and 35 to 50

- **The curve is as it was; kills and quests pay less.** The database keeps a character's total experience, so a steeper curve would have taken levels away from everybody. Now nobody loses anything, and what lies ahead takes longer.
- **The first five levels are as before.** They teach the game, and Phase 78 tuned them. From level 5 the pay goes down evenly until level 15, and from there a kill pays 35 % and a quest 45 % of what it did. For a kill the level of the player counts, for a quest the level of the quest: one of level 6 pays a little less to whoever does it at level 4.
- **The curve is read as it always was** (by way of a float). Read more exactly, it moves by a few points, and a character who stands right at the start of a level would be a level lower. A test holds the totals.
- **In a group each is paid at their own pace.** Otherwise somebody of level 5 would get less for walking with somebody of level 10.
- **A death costs half as much** (5 % of the level, from 10 %). With slower levels, the same share would have cost three times the time.
- **Coin was left alone.** More creatures per level means more coin per level. Prices past level 35 are steep, and a level is worth more anyway.
- **World events, bounties and contracts follow the same pace.** Otherwise the quickest way up would be whichever one was forgotten.
- **Quests no longer cover the whole road.** The rest is hunting. Something to do alone is there at every level for every city, to level 50, and `first_hour_check.py` keeps it so.
- **The story has twelve parts, most to be done alone.** The ones in dungeons ask for company, hired company included. It stands on its own, like the one before it.
- **The third lessons are for level 36 and up and close at 58,** and need neither of the earlier ones.
- **Four new feats, each something the player sees happen**: three asleep at once; a creature two levels above you slain; three slain within a minute and a half; one slain while your spell kept its blows slow. Near the top nothing is two levels above anybody, so from level 58 on a creature of level 59 will do.
- **Three creatures close together are set by hand** (`TIGHT_CAMPS`). Some spells are learned in order to catch several at once, and past level 30 the seed scatters creatures in ones and twos.
- **Two more camps have a recruiter** (the Frostveil Tundra, the Ashen Reach), as the dungeons of these levels are by them.
- **The robot learns from its deaths**: what has killed it twice it leaves alone, or hires company for. A person would.
- **Nobody may stand in somebody else.** In each city the hall-steward had stood in the muster-master since Phase 77. The stewards moved, and the validator now looks for it.

## Phase 84: Levels 50 to 60

- **The story does not go indoors.** Both dungeons of these levels let in only raids, and a story that ends where most people never come is no end. So the Citadel is looked into through a window, and the last scene is at the old nest by the door of the Lair.
- **The Emberwyrm is not fought in the story, and the raid quests stay.** Nobody says that those who want her dead are wrong.
- **The Tyrant is given a reason.** That takes nothing away from the fight with him.
- **New creatures have no home in the seed** (`biomes` is empty) and stand only in camps set by hand. Otherwise every camp of these levels elsewhere would have moved.
- **The quests in the two raid dungeons ask for a raid in plain words** and count for whoever is there, so that a raid has something to do before its boss.
- **The last lessons are for level 52 to 59 and stay open at 60.** They need none of the earlier ones.
- **The four new feats, and who is asked for them.** To stand for a minute and to come back from all but beaten are for Warriors and Paladins only. The robot tried them with others, and for a Shadow Knight or a Monk they were mostly a way to die. Half of one's health is enough to have come back: a Monk's Mend would not reach more.
- **"Nobody is the worse for it" means 90 % of health**, for the player, the others of their group and all their companions, as far as they are within 50 metres, and no companion fell. Whole to the last point would depend on the last blow.
- **A minute without a break is looked at once a second.** Between one creature falling and the next being on them there is always a moment, and that is no break.
- **A quest for company asks for it in a delve too**: a floor counts for it only with enough players and companions there.
- **Two at once means within ten seconds.** At the same moment would need a spell for it, which not every class has.
- **Quests that give a piece of the eighth tier of gear are for level 54 and up**, as the gear itself is. So the story opens again at 54, after its first five parts.

## Phase 85: Raids that take a team

- **First the robots, then the changes.** A raid of robots cleared both raid dungeons before anything was altered: every boss fell in about a minute and nobody died. So strength was not the problem. Nothing asked for more than one person's work.
- **Three things to do together, and no more**: share a blow, hold marks, take a creature over from somebody. Each can be seen on the ground or on the frame, and is done by walking or by a taunt. A fourth, two that fall together, is about watching two bars.
- **What is to be stood in is blue, what is to be left is red**, and a count of heads stands over it. Everybody had learned for 25 phases to run from a mark.
- **Left undone, it hits everybody, but it does not kill a healthy raid at once.** One mark forgotten is a fright, three are the end.
- **Marks to hold never need more than twelve people**, the smallest raid there is. The validator keeps it so.
- **Who stands in a blue mark counts, pillar or not.** What people see on the ground is what the server counts. (From a red mark a wall still shelters.)
- **Companions count in the marks, pets do not.** A companion stands for a player everywhere else, too. Pets would make the Magicians do it all.
- **What weighs more each time cannot be dispelled.** Otherwise the healer would do the tank's part.
- **The two masons get up again with a third of their health**, not with all of it: to be a little out of step costs half a minute, not the fight.
- **Creatures grow with the raid** (8 % health and 1 % harm for each beyond twelve, the harm up to 35 %, as one tank takes the blows however many have come). Before, 24 had it twice as easy as 12. A bigger raid still has it easier, as it should: it is harder to bring together. In a fight it only grows, so nobody is sent out to make it lighter.
- **The bosses on the way have rooms of their own on the way to the last**, with two guards instead of the ordinary folk, and come back after two hours like the last. Each has its own lockout of 20 hours.
- **How good the robots are is turned down for the balance.** They never fail to see a mark. `--clumsy 0.15` lets each overlook one in seven, and for that the numbers are set: twelve in rare gear win about half of the time, and nearly always if nobody slips.
- **The Bard was left as it is.** The robot sang whatever came next in the book, and never the song that slows a creature's hand. Now it keeps up what matters first.
- **High Priest Vaurn was made milder** (health 6 times the usual instead of 7, blows 1.3 instead of 1.5, one servant instead of two, his drain every 15 seconds instead of 10). Five classes need his death for their epic, and with hired company only two of fourteen managed it at his level. Now ten can. Healers still want a friend along.
