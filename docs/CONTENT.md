# How to add content

All game data lives in JSON under `content/`. The server loads and validates it at startup (and fails
fast, naming the file and the entry), so adding spells, items, mobs, zones or quests never needs code
changes. A few rules:

- **Names are ours.** Every zone, NPC, item, spell and lore name is original; never reuse names from
  other games.
- **Some files are generated.** The big tables (spells, abilities, items, loot, mobs, zones, quests)
  are written by deterministic Python generators in `tools/`. CI runs each generator with `--check`
  and fails if the committed file differs from what the generator would write. So either change the
  generator's spec and re-run it (preferred: the numbers stay on the curves), or add hand-made entries
  where the generator keeps them (noted below).
- **Check before you commit:**

```bash
python3 tools/validate_content.py              # schemas, ID references, level bands, quests, loot, vendors
python3 tools/sync_client_content.py           # refresh the client's display copy (client/data/)
ctest --preset release                         # the server's content tests load everything for real
build/release/tools/balance_sim/emberfall-balance-sim --progression --step 3   # for anything that changes power
```

## Where things live

| file | what | written by |
|---|---|---|
| `rules.json` | every formula's constants: XP curve, combat, regen, mob scaling, economy, spells; `world`: the clock, dawn and dusk, weather kinds, climates and which biome has which (Phase 24) | hand |
| `races.json`, `classes.json`, `cities.json` | races, the 14 classes (combat curves, skills, kits), starting cities | hand |
| `spells.json`, `abilities.json`, `pets.json` | spells and songs; abilities, disciplines and passives; pet templates | `gen_spells.py` (Cleric, Wizard), `gen_classes.py` (the rest) |
| `items.json`, `item_effects.json`, `loot.json` | items, their procs and clicks, loot tables | `gen_items.py` (scrolls and summoned items: `gen_classes.py`) |
| `mobs.json`, `mob_spells.json` | mob types and the spells their specials cast | `gen_mobs.py` (the 25 test-zone mobs are kept as they are) |
| `zones/*.json`, `travel.json` | zones (format in [ZONES.md](ZONES.md)), ferries, portals and teleport stones | `gen_world.py` (hubs: Godot scenes, see ZONES.md) |
| `npcs.json` | vendors, trainers, bankers, barbers (Phase 75), quest givers, guards | several generators, each owning its own NPCs |
| `quests.json` | quests, the class epic chains, titles (Phase 61) and deeds (Phase 63) | `gen_quests.py` |
| `crafts.json` | tradeskills, their rules and every recipe (Phase 13) | `gen_crafts.py` (its materials, drops and supplier stock go into items.json, loot.json and npcs.json through `gen_items.py`; its stations through `gen_world.py`) |
| `events.json` | world events: raids, rifts, giants and attacks on the cities, where they are, who comes and what is said (Phases 65 and 69) | `gen_events.py` from `tools/world_events.py` |
| `tips.json` | the tips shown once each to new players (Phase 78); only the client reads it | by hand |
| `halls.json` | guild halls: the three halls and who works in them, the trophies, and what crests are made of (Phase 77) | `gen_halls.py` from `tools/halls.py` |
| `delves.json` | delves: the kinds of place, who lives there and their keepers, the twists, and what a floor pays (Phase 66) | `gen_delves.py` from `tools/delves.py` |
| `companions.json` | who can be hired in each city and at five camps, how each kind fights, what they ask and say (Phase 62) | hand (the recruiters: `gen_world.py`) |
| `looks.json` | what a player may choose of a character's looks, and what a barber asks (Phase 75; see [MODELS.md](MODELS.md)) | hand |
| `factions.json`, `social.json`, `skills.json`, `models.json`, `appearance.json` | factions; chat, groups, raids and guilds; skills; models (see [MODELS.md](MODELS.md)) | hand |

The sky through the day and each weather's look are client-only and live in `environments.json`:
`daylight` (sunrise and sunset, which must match rules.json `world`, and keys by hour tinting the sky, fog,
clouds and sunlight and scaling the sun, ambient light, stars and lamps; `fires`, 0 to 1, is how high campfires burn) and `weather` (one look per kind:
cloud cover, fog, light, tints, what falls, its sound, lightning). A zone's weather follows its biome's
climate, or its own `"climate"` (see [ZONES.md](ZONES.md)). audio.json `ambience_night` swaps a biome's
ambience after dark. The `_comment` keys describe each field.

Spell and ability looks are client-only and live in `effects.json` (its `_comment` describes every key).
`lines` gives every rank of a spell line (its `stack_group`) a look, and `spells` gives one spell or ability
its own by name. Each may set `cast`, `projectile` (a projectile, beam or strike effect, or `""` for
nothing) and `impact`. Area spells draw the `area` ring their radius wide, and swings draw `trails`. New
content needs no entry: a spell's type and school pick a look. An effect may name a `sprite` drawn by
`tools/gen_fx.py` (or `school`, for its school's from `school_sprites`) and a `ramp` of colours its particles
pass through (or `school`). `audio.json` `schools` gives each school a cast and an impact sound, and its
`effects` gives a look (an effect id) its own impact sound: a spell plays it when it travels as that effect
(its projectile, beam or strike) or lands as it (its `impact` override, else what its projectile lands as).

Regenerate in dependency order after changing a spec: `gen_classes.py` → `gen_mobs.py` →
`gen_world.py` → `gen_quests.py` → `gen_items.py` → `gen_crafts.py` → `gen_world.py` →
`gen_events.py` → `gen_delves.py` → `gen_halls.py` → `sync_client_content.py`.

## A spell

A spell entry (from `content/spells.json`):

```json
{"id": "ember_dart", "name": "Ember Dart", "class": "wizard", "level": 1, "type": "nuke",
 "resource": "mana", "cost": 7, "cast_time": 1.75, "cooldown": 0, "gcd": true, "range": 60,
 "target": "enemy", "resist": "fire", "stack_group": "wizard_fire", "rank": 1,
 "effects": [{"type": "damage", "base": 5.7, "per_level": 3.11, "max": 34}],
 "description": "Hurl searing fire at your target. Rank 1 of the fire line."}
```

- `type`: nuke, heal, dot, hot, buff, debuff, cc, pet, utility, passive or discipline.
- `target`: enemy, self, friendly, group, area, corpse or pet. `resist`: none, magic, fire, cold, poison, disease.
- `effects`: what it does. Amounts scale as `base + per_level x caster level`, capped at `max`; lasting
  effects take `duration` (and `tick` for DoTs/HoTs). Effect types include damage, heal, dot, hot, buff
  (with `stat`), slow, snare, root, mez, stun, fear, charm, lifetap, drain, dispel, summon_pet, teleport,
  resurrect and more; `validate_content.py` lists every one it accepts.
- `stack_group` + `rank`: the stacking rules. A higher rank in the same group replaces a lower one;
  different groups stack (15 buff slots).
- Bard songs set `"song": true`; they pulse every `rules.songs.pulse_seconds` while sung.
- `facing` (Phase 21): whether a player on the move must face the target (within
  `rules.combat.facing_arc_degrees`, 180) to use it; a player standing still turns to the target. It defaults
  to true for weapon attacks (non-spell, non-song, enemy-target nuke, cc, debuff and dot abilities: kicks,
  bashes, shots) and false for everything else. Set it only to override that default; `true` is refused on spells,
  songs, item effects, mob spells and anything not aimed at an enemy (only class abilities check it).

**To add one**, add a line to the class's template in `tools/gen_classes.py` (or `gen_spells.py` for
Cleric and Wizard lines): the generator sizes the numbers against an even-level mob at the learn level,
writes the spell, its scroll item, and puts the scroll on that class's trainer. Re-run it and the
item generator. A spell you hand-write into `spells.json` is fine for testing, but the next run of the
generator will flag it.

## An item

```json
{"id": "shortsword_t1", "name": "Rusty Shortsword", "kind": "weapon", "stack": 1, "value": 8,
 "rarity": "common", "slots": ["primary", "secondary"], "weapon": "1h_slash", "damage": 7, "delay": 2.6,
 "req_level": 1, "visual": "sword_basic", "description": "A one-handed blade (level 1)."}
```

Armor carries `ac`, `hp`, `mana`, stats (`str`, `sta`, ...), `resists`, `haste`; anything can carry a
`proc` or `click` (an `item_effects.json` id), `classes`/`races` restrictions, and the `no_trade`,
`lore` and `magic` flags. `visual` picks the model the client draws (see MODELS.md).

Worn items do not stack, except ammunition (`"kind": "ammo"`, the ammo slot, `weapon` naming the
ranged weapon it fits) and thrown weapons (`"weapon": "throwing"`, the ranged slot), which are used up
one per shot or throw (Phase 17). Bows and thrown weapons carry a `range` and a `delay`, which the
ranged auto-attack fires on.

**To add gear**, extend the tables in `tools/gen_items.py` (tiers, kinds, named dungeon items):
it derives stats from the tier formulas in DECISIONS.md and puts the item in level-appropriate loot
pools and vendors. Quest rewards and epic weapons are defined next to their quests in
`tools/gen_quests.py`'s epic table and created by `gen_items.py`.

## A mob

```json
{"id": "ember_rat", "name": "an ember rat", "level": 1, "model": "rat", "scale": 0.5,
 "hp_mult": 0.8, "damage_mult": 0.8, "attack_delay": 2.4, "run_speed": 5.0, "aggro_radius": 0,
 "assist": false, "faction": "vermin", "wander_radius": 8, "leash_radius": 60,
 "respawn_seconds": 45, "loot": "ember_rat_loot", "body": "animal"}
```

Health and damage come from `rules.mob_scaling` at the mob's level, times `hp_mult`/`damage_mult`.
Kill experience grows with `hp_mult` too (`rules.xp.toughness_*`), so a tough dungeon mob is worth more.
`specials` add procs, casts (from `mob_spells.json`), enrage, rampage and summons; `resists` override
the level defaults. A `support` special (`every`, `range`, optional `below` and `message`) casts a
friendly mob spell (`"target": "friendly"`, only heal, hot and buff effects) on the mob or an ally of
its faction in the fight: heals go to the most hurt ally under `below` of its health, buffs to the
first who lacks them. The other casting specials name enemy mob spells (harmful effects only).

An `aoe` special with `warn` (1..6 seconds) is a **strike** (Phase 60): the creature stands still while the
places it will hit show on the ground, and only players still inside when it lands are hit (once each; walls
shelter; pets are spared, hired companions are not). Dying, giving up the chase, or being stunned, mesmerized, frightened or charmed calls it off.

| `shape` | where | `range` | `width` | also |
|---|---|---|---|---|
| `circle` (default) | the target, or the mob with `"center": "self"` | radius | none | `spots`: up to 8 foes marked, the target first (never two marks that overlap) |
| `ring` | the mob (`"center": "self"` is required) | outer radius | radius of the safe middle | |
| `cone` | from the mob at its target | length | full angle in degrees | `arms`: so many, evenly round it (270 degrees at most together) |
| `line` | from the mob at its target | length | metres across | `arms`; or `"charge": true`: the mob ends up at the far end |

The content check works out how far anyone could have to walk to be clear and refuses a strike whose `warn`
is shorter than that walk at `rules.movement.run_speed` plus one second to notice it.

**What a raid does together** (Phase 85). A strike may have a `kind`. Its marks are blue, and the client counts heads over them:

| `kind` | what it asks | what it takes |
|---|---|---|
| `leave` (default) | get out of it | |
| `share` | stand in it together: the harm is divided among all who do. Nobody there: everybody within 60 m takes all of it | one circle at the target |
| `hold` | `need` people in each mark; every mark not held hits everybody once | `spots` circles, `apart` metres from the creature (`"center": "self"`) |

Hired companions count, pets do not. Both kinds need more `warn`, as people have to get there.

- **`stacks`** on a `proc` or `cast` (2 to 20): its effect lies on the same player up to that many times, and each time weighs more. It cannot
  be dispelled. Another has to take the creature over until it has worn off.
- **`{"type": "bond", "mob": "mason_ildra", "seconds": 12, "value": 0.35}`**: at no health it lies down while its partner (who needs the
  same bond back) still fights, and after `seconds` gets up with `value` of its health. If the partner falls
  meanwhile, both are dead.
- **`spell_mult`** of a creature: what the harm of its spells and strikes is multiplied by (`damage_mult` is for its blows).
- **The size of a raid**: `social.json` `raid.health_per_extra` and `damage_per_extra` say what each player beyond twelve adds to all
  creatures of a raid dungeon, and `damage_most` how far their harm may grow. In a fight it only ever grows.

What the two raid dungeons ask for is all in `tools/raids.py`: the creatures on the way with their rooms, abilities and gear, and how strong
each is (`MIGHT`). After a change there, let the raid of robots try it (see [BUILD.md](BUILD.md)).

**Fights in stages** (Phase 61): `{"type": "stage", "below": 0.5, "name": "The Shroud Falls", "message": "..."}` begins the
fight's next stage when the mob's health first falls to half. What comes with it are other specials with `"from": 0.5` (used
only from then on) and what goes are those with `"until": 0.5` (used only up to then); both go by the lowest its health has
been in this fight. List stages from the highest `below` down, at most 6, among at most 12 specials. A mob some boss calls with
`adds` may have no strike of its own: creatures wait for each other's.

**To add a family** (a new kind of creature with tiers across levels), add it to `FAMILIES` in
`tools/gen_mobs.py` with its biomes; `gen_world.py` then places its camps in zones of matching biome
and level band, and `gen_items.py` gives it a loot table. Dungeon trash, named rares and bosses are in
the generator's dungeon table.

## A zone

Zones are one file each; the format, collision, dungeons and travel are documented in
[ZONES.md](ZONES.md). Outdoor zones and dungeons are specs in `tools/gen_world.py` (bounds, level band,
biome, neighbours, features); hubs are hand-made Godot scenes whose markers (spawns, NPCs, zone lines)
are exported to server collision by `client/tools/export_zones.gd`. After adding a zone, connect it:
a zone line in each neighbour (generated from the neighbour list), and optionally a travel point in
`travel.json`. `validate_content.py` checks every zone line leads somewhere and every zone is reachable.

## A recipe

```json
{"id": "chain_t1_head", "tradeskill": "smithing", "trivial": 15, "result": {"item": "chain_t1_head", "count": 1},
 "ingredients": [{"item": "copper_bar", "count": 2}], "tools": ["smithing_hammer"]}
```

A recipe is combined at a station of its tradeskill (an NPC of role `station` whose `station` is the
tradeskill's). Ingredients are used up, and a failure loses some of them; tools must be in the pack and
are never used up. `trivial` is the skill past which the recipe teaches nothing and nearly always
succeeds. **To add one**, add it to `recipes()` in `tools/gen_crafts.py` (a new material goes in the
tables at the top, with its drops in `DROPS` or a line in `SUPPLIES`). The validator checks that it can
be made from what vendors sell, monsters drop and other recipes make. The combine rules live in
`crafts.json`'s `rules` (`combine_seconds` is how long one combine takes).

Phase 16: a recipe trivial above 50 names the `book` that teaches it (`"book": "smithing_book_2"`); one
without a book is known from the start. A book is an item of kind `book` that names its `tradeskill`;
reading it (using it from the pack) spends it and teaches every recipe that names it. `gen_crafts.py`
assigns books by band of 50 (volumes II-VI per tradeskill), sells volume II at the suppliers and drops
volumes III-VI (`BOOK_DROPS`, `BOOK_NAMED`). The validators check that every book teaches a recipe of
its own tradeskill.

## A quest

```json
{"id": "emberglade_vermin", "name": "Vermin in the Glade", "giver": "captain_brack", "level": 2,
 "zone": "emberglade", "offer": "Rats and beetles are eating the farmers out...",
 "accepted": "Off with you, then.", "progress": "Not yet finished?", "complete": "Good work.",
 "steps": [{"type": "kill", "mobs": ["plague_rat", "sewer_rat", "stonehide_beetle"], "count": 8,
            "text": "Slay 8 in The Emberglade"}],
 "rewards": {"xp": 0.35, "coin": 8, "faction": {"emberhold_watch": 20}}}
```

Step types: `kill` (any of `mobs`, `count` times; a named boss is a kill step of one), `collect`
(items, from trade loot or a quest drop that only falls while the quest needs it), `talk` /
`deliver` (to an NPC, optionally handing items over; a quest giver or, since Phase 46, a vendor, banker or
soulbinder, whose window opens as usual), and (Phase 16) `craft` (`recipe`, `count`
successful combines of it: made, not bought). `rewards.xp` is a fraction of a level at the
quest's level (0.35 = a third of a level); rewards can also give `items`, `coin` and `faction`. Chains
list the quests that must be done first in `prereqs`.

Phase 59: `rewards.choices` lists 2 to 8 items of which the player picks one when turning the quest in. They are shown
those their race and class can use (all of them if none is), and one that is the only usable one is simply given; the content
check wants at least one usable for every class. `"daily": true` makes a quest a bounty: it can be done once a day, a day
starting at `quests.daily_reset_hour` (UTC, `rules.json`), and its giver shows `quests.daily_offers` of their dailies a day,
taking the next ones in file order each day. A daily never counts as a prerequisite. `"repeatable": true` alone can be done
over and over. `"weekly": true` (Phase 61) makes a contract: once a week, the weeks starting on Mondays at the same hour.
`"group": 2` lets kills count only with that many of one group or raid sharing them. A quest item needs a `drops_from`, or a quest that rewards it (the bounty seals).

**To add one**, write a short spec in `tools/gen_quests.py`'s list (giver, level, zone, step): kill
steps resolve to the mobs of that family that actually spawn in the zone, so quests always point at
real camps. The generator also writes the giver into `npcs.json`. Class epics are a separate table in
the same file, and so are the crafting chains (`CRAFT_CHAINS`).

**First steps** (Phase 78) are in `tools/first_steps.py`: each city's guide, its practice yard and its quests. A city's `first_quest`
(`cities.json`) is begun for every new character who starts there. A quest with `"first_steps": true` is shown on the guide card, and every
step of it needs a `how` that says how it is done; `{name}` in it stands for the key the player has for that action
(`client/scripts/keybinds.gd`). Such quests use steps of type `act`, which any other quest may too: `act` is one of `ability`, `sit`, `wear`
(`what`: a slot), `consider`, `loot`, `visit` (`what`: a zone), `hire` (a companion) and `delve` (a floor finished). `min_level` and
`max_level` bound who is offered a quest. `rewards.kit` lists pieces by tier and slot (`t1_feet`): each class gets the kind it wears.
A mob with `"practice": true` is a dummy: it needs no loot table, never fights back and is worth nothing.

**Class lessons** (Phase 79) are in `tools/class_lessons.py`: for each class its lessons, step by step, with what the teacher says; the
teachers of the classes that have no trainer; and the words for each feat. A quest with `teachers` (NPCs with the role `trainer` or
`questgiver`; the first of them is its `giver`) is a lesson: for one class, done once, given and heard by any of them. Two more kinds of
`act` are for them: `learn` (`what`: a spell; done at once if it is known) and `feat` (`what`: one of `FEATS` in
`tools/first_hour_check.py`; `server/src/game/quests.hpp` says what each is). `ability` may name the one it means in `what`. The check refuses
a lesson that asks for something its class cannot have at its `min_level`. A new feat needs code in the server.

**Levels 10 to 20** (Phase 80) are in `tools/middle_quests.py`: the three cities' stories, the errands from one land to the next, and
the lessons in fighting side by side (feats that need company: another player of the group, or a hired companion). Its people, quest
items and the cloaks at the end of each story are there too; the looks of the cloaks go into `worn_as` in `content/appearance.json`.
Camps it needs that the seed does not scatter are `SET_CAMPS` in `tools/gen_world.py`. The validator wants something to do alone at
every level to 60 for each city; how far off its giver may be is `WIDER` in `tools/first_hour_check.py`.

**Levels 20 to 35** (Phase 81) are in `tools/far_quests.py`, in the same form: the story of the crown, two quests for each of three
dungeons, and errands. The second lessons of each class are `HIGHER` in `tools/class_lessons.py`.

**Levels 35 to 50** (Phase 83) are in `tools/late_quests.py`: the story of the Last Post, two quests for each of three dungeons, and
errands. The third lessons are `HIGHEST` in `tools/class_lessons.py`. Lessons that want three creatures close together need a camp where
they stand so: `TIGHT_CAMPS` in `tools/gen_world.py` (past level 30 the seed scatters pairs).

**Levels 50 to 60** (Phase 84) are in `tools/last_quests.py`: the story of the seventh egg, errands, and four quests for raids. Only a raid
gets into the Obsidian Citadel and the Emberwyrm's Lair, so nothing of the story happens in there. The last lessons are `FINAL` in
`tools/class_lessons.py`, and the creatures that live in these camps alone are `HIGH_WILDS` in `tools/gen_mobs.py`.

**How fast levels go** is `xp` in `rules.json`. The curve (`base`, `growth`, ...) says what a level costs; changing it changes the level of
characters who already exist. `pace` says how much of the experience of kills and quests is paid: all of it to `from_level`, then less and less
until `to_level`, and from there on the fractions `kills` and `quests`. Change the pace, not the curve. Afterwards run the robot player and the
simulator's `--progression` (see [BUILD.md](BUILD.md)).

A **tip** in `tips.json` has a `when` (one of `TIP_TIMES` in `tools/first_hour_check.py`; `client/scripts/world/tip_watch.gd` and `world.gd` say
when each comes up), a `title` and a `text`, with `{name}` for keys as above. A new `when` needs code in the client.

`python3 tools/first_hour_check.py` lists what each city has for levels 1 to 10, and `validate_content.py` fails if a level has nothing.

**Contracts and titles** (Phase 61) are in `tools/deeds.py`. A title in `quests.json`'s `titles` has an `id`, the `text` that
follows the name, `how` it is earned in words, and what it asks for, all of it together: `quests` (every one done),
`any_quest` (one of them), `slain` (bosses), `contracts` (so many fulfilled), `level`.

**The frontier** (levels 20-60, Phase 59) is `tools/frontier_quests.py`: quests of several steps (`FRONTIER`), the letters
between outposts, each board's bounties (`BOUNTIES`), and the gear its clerk takes seals for (`BOUNTY_GEAR`, made by
`gen_items.py` at `SEAL_LEVEL`, for `SEAL_PRICE` seals). Neighbours in a board's list are up on the same day, so vary them.

**Deeds** (Phase 63) are in `tools/deeds.py` too, and in `quests.json`'s `deeds`: an `id`, the `group` it is listed under, a `name`, the
`text` that says what it takes, its `points`, and exactly one of: a `tally` with a `count` (`kill`, `kill:BODY`, `named`, `craft`, `bounty`,
`hire`, `errand`, `event`, `event:siege`), `places` (zones), `slain` (bosses), `quests`, `quests_done`, `contracts` or `level`.
`deed_marks` (`MARKS`, Phase 69) are the marks shown over a player's name: up to five, each with a `name` and the `points` it takes, in rising order and
within what all the deeds come to. The client draws them (`client/scripts/world/deed_mark.gd`), so a sixth needs a picture there.

## A hired companion (Phase 62)

`companions.json` has the `rules` (fee, time, share of the experience, how fast they see a strike), the `lines` they say, the `kinds`
and the `people`:

```json
{"id": "rhona_vale", "name": "Rhona Vale", "kind": "bowhand", "race": "highlander", "gender": "female", "zone": "emberhold",
 "text": "What the recruiter says of them.", "greeting": "You find it, I will hit it."}
```

A person's `zone` is the city, or (Phase 82) the land with a camp, whose recruiter offers them (an NPC of role `recruiter`; 1 to 16 people each), and their race must be able to
be the kind's class. A kind's `role` is `tank`, `healer`, `caster` or `archer`; its stats, common gear and spells are those of `class` at the
hirer's level, times `hp_mult`, `damage_mult`, `heal_mult` and `threat_mult`; `range` is how far off it fights; `seen_in` is the chest piece it
is drawn in. `uses` lists what it may use, weakest first, all from its class: `taunt`, `roar`, `strike`, `heal` and `nuke`. They can only hurt,
heal and draw threat: a spell with other effects is refused. After a change run the simulator's `--bosses` (see [BUILD.md](BUILD.md)).

**Talk on the road** (Phase 64): `talk` lists what two companions of one player say to each other when no fight is on, every
`rules.talk_min`..`talk_max` seconds, a line each `talk_line_seconds`. `who` is the first and the second speaker (a kind, one of the people,
or `""` for anyone), `where` is `any`, `wild`, `dungeon`, `town` or `night`, and `lines` are 2 to 4, turn about. Any two people of one city
must have at least five to choose from wherever they are (`test_companions.cpp`).

**Errands and keepsakes** (Phase 63): a person may have an `errand`: the `text` (their words), the `mobs` that count, how many, and their
`thanks`. The creatures must live in a zone companions go to. `rules.friend_fee` is the share of the fee they ask afterwards. A keepsake is an
item of kind `keepsake` whose `keepsake` object adds shares (at most 0.5) to `hp`, `damage` or `heal`; they are in `tools/frontier_quests.py`
(`KEEPSAKES`), with the clerks who trade them for seals.

## The group board and its heralds (Phase 64)

`social.json` `board`: how long a notice stays up (`notice_seconds`), how long an ask waits for its answer (`ask_seconds`), how many
UTF-8 bytes a notice's own words may have (`text_max`), how often one player's new notice is told to others (`tell_seconds`), and which
classes can take each part in a group (`roles`: `tank`, `healer`, `damage`, `support`; every class needs at least one). A zone's NPC of role
`herald` cries the notices in turn, one every `cry_seconds` [min, max], in the words of `cries` (each with `{name}` and `{what}` once). The
three cities' heralds are `HERALDS` in `tools/gen_world.py`. A herald's `greeting` is what they say when talked to; the board opens with it.

## The guild bank (Phase 70)

`social.json` `guild`: `bank_slots` is how many stacks it holds, `bank_log` how many lines its list keeps (up to 100, all of which are shown). The same
person moving the same thing the same way again within a minute adds to one line. Who may put in and take out is each
rank's `permissions` (`bank_deposit`, `bank_withdraw`); every member may look. It opens at any NPC who is a banker. No-trade and summoned items stay out by their flags.

`bank_more` (Phase 71) lists the larger sizes a guild's leader may buy one after another: `slots` is how many places there are in all, `cost` the
copper it takes out of the bank's own coin. Each needs more slots than the one before it, 128 at most. What a rank may take out in a day is
not content: each guild's leader sets it in the game, for the ranks that hold `bank_withdraw`.

## A world event (Phase 65)

`events.json` is generated by `tools/gen_events.py` from the tables in `tools/world_events.py`: a row in `MARCHES`, `RIFTS`, `GIANTS` or `SIEGES`
per event, with its zone, its leader and what the heralds, the leader and the end of it say. The generator finds the place: a stretch of road for a
march or a giant's walk, open ground for a rift's shards, and a spot to gather clear of the camps. `gen_mobs.py` makes the leaders, the
riftlings and the shards; creatures of an event have no `biomes`, so that `gen_world.py` never puts them in the wilds.

The file's `rules` say how often events come, how long people have to gather, how it grows with them and what it pays. `tools/event_check.py` (part
of `validate_content.py`) and the server at startup check every event: that its creatures exist and suit its levels, that its places are on
open ground in its zone, and that the tokens it pays are items.

**To add one**, add a row, then run `gen_mobs.py`, `gen_items.py`, `gen_world.py`, `gen_events.py` and `sync_client_content.py`. An admin can
start it with `/gm event start ID now` (`/gm event list` names them). The gear the mustermasters give for tokens is `MUSTER_GEAR` there.

**An attack on a city** (`SIEGES`, Phase 69) is a march whose way ends inside one of the gates in `GATES`. It has a `watch` (the city's own guard) and the
`posts` where extra ones stand for as long as it lasts; the generator sets them across the road outside the gate. Only a city may have one. What
the watch and the raiders do to each other is in parts of a creature's health, not in its damage (`watch_blow`, `raider_blow` and
`watch_blow_leader` in `rules`), so that a level 60 guard and a level 8 raider are a fight.

**What comes of losing one**: `IF_LOST` names the event that follows, `follow_seconds` later, if somebody it suits is on. It may be in another zone, but it may not
lead round in a circle. An event in `ONLY_AFTER` never comes by itself, so something must lead to it.

## Delves (Phase 66)

A delve is a dungeon made for one party, floor by floor. `delves.json` is generated by `tools/gen_delves.py` from the tables in
`tools/delves.py`; no floor is in any file: the server makes each from a kind of place, a seed and the party's level.

- `PLACES`: a kind of place: its look (`theme`, as a zone's), how it is furnished (`columns`, `alcoves`, `dais`, as a dungeon's), the mob families
  whose creatures live there (and more of them by id), and its keeper. A floor picks three kinds of creature near its level, and moves
  them to it. `gen_mobs.py` makes each keeper at the levels of `KEEPER_LEVELS`; a floor takes the nearest.
- `ELDERS` (Phase 76): the elder keeper of each place, met on every `elder_every`th floor. Like the keepers, with `ELDER_SIZE` for their health and
  damage (how large one looks is the scale in its own row), and a fight in three parts: the beginning and two stages, each with a marked attack more.
- `GOALS`: what a floor may ask for before the keeper's door opens. The four ids are the server's; the words are free. From floor `goals_from` on, `goal_share` of the ways ask for something other than the hunt,
  and the elders' floors always for the hunt. `WARD`, `CAPTIVES`, `LAMP` and `HOARD` are what stands about for them.
- `HOARD_GEAR`: what lies behind an elder, by the tier of the floor: found nowhere else. Each who was there is shown two pieces they have not got yet, of their class's kind
  first (`mystic` or `martial`), and `hoard_tallies` tallies, and takes one of the three.
- `TWISTS`: what is odd about a floor. The numbers multiply (`crowd` adds); `pay` is what the trouble is worth.
- `RULES`: how fast it gets harder with depth and company, when the keeper wakes, what a floor pays. `server/src/game/delves.hpp` says what each
  one means. `xp` counts creatures: 8 is what eight of the floor's level give someone alone.
- `TALLIES` and `DELVE_GEAR`: what floors pay in, by level, and what the wardens give for it (twelve quests by `gen_quests.py`).

`tools/delve_check.py` (part of `validate_content.py`) and the server at startup check every place, twist and rule. The client bundles only how each
place looks (`client/data/delves.json`). Try numbers with `emberfall-balance-sim --bosses --mobs the_taproot_20 --delve 10` (a keeper, or
any creature as a pack, as it is on floor 10; `--twists stonehide,crowded` adds
twists, as far as they change its creatures: not poor rest, the clock, the dark or the bursts). An admin can go straight to one with `/gm delve open DEPTH PLACE TWIST...`
(`/gm delve list` names them) and have it over with `/gm delve win`.

Phase 76: `--delve` with a floor of an elder's lists the elders by itself. `/gm delve open DEPTH PLACE wards` (or `captive`, `hold`, `hunt`) asks for that goal.

**To add a place**, add a row to `PLACES` and one to `ELDERS`, then run `gen_mobs.py`, `gen_items.py`, `gen_delves.py` and `sync_client_content.py`.

## Guild halls (Phase 77)

A hall is a room of its own for each guild that has bought one. `halls.json` is generated by `tools/gen_halls.py` from the tables in `tools/halls.py`:

- `HALLS`, from the plainest: what each costs (copper, out of the guild bank), how many `places` it adds to that bank, how large it is, and where its pillars, tables, plinths, fires and
  people stand. A guild buys them in this order, each in place of the last. The same table gives the Blender models their measures, so after moving anything run `tools/blender/build_halls.py` too.
- `STEWARDS`: the hall-steward of each city (`gen_world.py` puts them there).
- `TROPHIES`: what wins each: the ids of named creatures and bosses (`mobs`), or a kind of world event (`event`). A guild wins each once, when a member has a share in the kill. It is modelled in
  `tools/blender/trophies.py` under the same id.
- The crest's patterns, symbols and colours. A crest is stored as places in these lists, so **add at their ends only**: anything else changes the crests guilds already have. `gen_halls.py` draws them.

`tools/hall_check.py` (part of `validate_content.py`) checks all of it, also that one can walk from the door to everybody and every plinth. Who may set the crest, the doors and the trophies is
the right `hall` in `social.json`. The client bundles `client/data/halls.json`. If a hall's room changes, its layout hash does: `PINNED_HALLS` in `client/tests/test_runner.gd` and the list in
`server/tests/test_halls.cpp` must say the new one.

**To add a trophy**, add a row to `TROPHIES` and a function of the same name to `trophies.py`, under `@trophy` (which enters it in the list of models), then run `gen_halls.py`, `sync_client_content.py` and `build_halls.py -- trophies`.

## Mounts for sale (Phase 50)

An NPC of role `mount` is a mount standing at the rail: `offers` is the mount item, `keeper` the id of a vendor in the
same zone who stocks it, and `model` the model that the item's effect calls. The cities' are generated: `tools/gen_world.py`
`penned_mounts` stands one for each mount in the stablemaster's stock behind the rail of the `mount_pen` prop, which is in
the city's scene (`client/zones/<city>.tscn`; re-export its collision after moving it, docs/ZONES.md). The content
check wants the keeper within trading reach of someone beside the mount, and the pen's rail 1.75 m in front of it. Phase 56: a mount whose tack has a `mouth` (docs/MODELS.md) drinks
when the groom has poured at the trough beside it; the client plays it (`rail_manners.gd`), whose numbers for the trough
must match `mount_pen`'s.

## Hawkers and porters (Phase 46)

A vendor or quest giver in `npcs.json` with `"walks": "<mob id>"` is that townsperson: the one civilian mob of that
id in the zone, with the same name, met on their rounds by day instead of at a fixed place (`x`/`z` are only their
door). A vendor may also carry a `tray`: `lines` of its `wares` (`item`, `count`, `restock` seconds, like a `stock`
line) are for sale each game day, and every ware comes round in turn. The cities' hawkers and porters, with their
names and wares, are listed in `tools/town_roster.py`; since Phase 49 each ware also `shows` an item visual (slot `ware`,
`town_roster.py` `SHOWS`), which lies on the tray while it is for sale; a trade's `hawk` lines in `social.json` cry a ware (`{ware}`).

Phase 47: a civilian mob's `loads` (at most 8 item visuals whose slot is `carry`) are what it carries about: on a
lingering route it takes one up at a stop, about two times in three, and sets it down at the next. With
`"keeps_load": true` and exactly one load it always has it (a hawker's tray). The bark set's `set_down` lines are said now and then
as a load is put down. `tools/town_roster.py` `LOADS` lists each kind's.

Phase 48: a load set down lies by the stop for the town's `load_seconds` [min, max] (`social.json`), or until its
owner takes it up on a later visit.

Phase 51: townsfolk with `loads` (not a hawker, nor a townsperson who is an NPC) also buy at the hawker's tray now and
then, empty-handed, and take one of a ware with more than one left. Their bark set's `buy` lines ask for it and the
hawker's `sell` lines hand it over, both naming it (`{ware}`); each set used by such a townsperson needs `buy` lines, and
a hawker's `sell` lines. A hawker's round (`tools/gen_world.py` `HUB_TOWNSFOLK`) should pass the others' stops: they
walk over from up to 24 m, or 12 m in passing.

Phase 52: the same townsfolk stop for a word with one another on their rounds. One walks over (from up to 24 m away at a
stop of its round, 12 m in passing), they stand face to face, and say six lines turn about: a `greet` line each, a
`gossip` line from the one who came over and an `answer` line from the other, and a `part` line each. Each set used by a
townsperson with `loads` (not a hawker) needs all four lists; they name nobody (no placeholders). Two who are often near
each other talk most: a route's stops within 24 m of another townsperson's make them meet.

Phase 53: they also talk of what they saw happen in their city. Each such set needs `news` lines for every kind, `saw` (for
one who saw it) and `heard` (for one told of it): `fight` (a monster in the streets), `warned` (a stranger the watch
ordered off) and `sold_out` (a player who bought the last of something). `{name}` is who it was about (a monster's name
starts with "a" or "an", and is given a capital where it starts a sentence); `sold_out` lines may also say `{ware}`.
The town's `news_seconds` is how long a story is talked of. Any `answer` line follows a piece of news, so answers should
fit both the city's gossip and its news.

Phase 54: a lingering route may also give each of its points a task (`patrol.tasks`, one entry per point of `route`, `null`
for an ordinary stop), as the cities' grooms do (`tools/gen_world.py` `groom_round`): `{"face": [x, z], "work": seconds,
"hold": load, "say": chore, "then": load}`. Arrived at the point, the townsperson takes `hold` in hand (one of its
`loads`; left out, empty-handed), turns to `face` (0.3..3 m away, on a wall or something solid), and works there `work`
seconds (1..60), saying one of its bark set's `chores.<say>` lines one time in three; it then carries `then` on (one of
its loads, or `""` for nothing; left out, what it held). Only a single townsperson (`count` 1) with `loads`, not
`keeps_load`, may have tasks. `chores` is an object of lists in the bark set, at most 16, each of 1..32 lines that name
nobody. A load whose item visual has grip `hang` (a bucket) or `tool` (a brush) is held in one hand at `main_hand`
(Phase 55: as is grip `food`, a meal's portion).

Phase 58: so are a smith's and a washer's tools, each with a working motion of its own: grip `hammer` (raised and brought
down on the anvil), `tongs` (held out over the hearth or the tub), `scrub` (pushed up and down the board) and `linen` (held
up to the line). The cities' smiths and washers are generated like the grooms (`tools/gen_world.py` `smith_round`,
`washer_round`): a smith works at the `smithy` prop (hearth, anvil, quench tub; `SMITHIES`), a washer between the city's
well and the `wash_place` prop (tub and washboard, a line between two posts; `WASH_PLACES`, `WASH_WELL`). Both props are in
the city's scene; re-export its collision after moving one (docs/ZONES.md), and keep a smith's line of work, 1.15 m in front
of the smithy, in the server's open 2 m path cells, or its walk back from the tub to the hearth may stall.

## What camps do with their finds (Phase 48)

A camp bark set's find (`social.json`) that leaves something by the fire (`left`) may say how it is put to `use`, with
`say` lines for the one who does it:

| use | what happens |
|-----|--------------|
| `feed` | one is carried to the fire, which burns high for `camp.fire_high_seconds` |
| `work` | someone is busy over it for `camp.use_seconds` [min, max], and one is used up |
| `sit` | someone sits on it for `camp.use_seconds`; it stays. Its `left` visual needs a `seat` (`models.json`) |

Phase 50: the one on watch builds the fire up soon after nightfall, with one of the set's `stoke` lines. Every set with
`errand` lines (a camp's people) must have some. Phase 57: and some `wake` lines, with which the watch calls the others up
within ten seconds of dawn, when there is no breakfast to call them to. Phase 58: and some `startle` lines, said by a watch
that has nodded off at its seat and comes to with a start. From `camp.nod_from` (0..1, how far through the night; 0.5) it
sits down to nod off now and then for `camp.nod_seconds` ([min, max], 1..120 real seconds; [20, 45]), every
`camp.nod_gap_seconds` ([min, max], 5..3600; [90, 240]) between. A cry, a fight or dawn ends a nod without a start. The
server falls back to these defaults when the settings are left out, but `tools/validate_content.py` wants all three in the
shipped `social.json`, so keep them there. The client shows anyone sitting at night dozing, and one who slept stretching as it gets up
by day.

The next one starts `camp.use_gap_seconds` [min, max] after the last. Without a `use`, a pile only lies there.

Phase 55: a find that leaves something by the fire may also be a `meal`, cooked at nightfall before the camp turns in:

```json
"meal": {"cook": "cook_spit", "portion": "portion_meat",
         "serve": ["Grub's up..."], "say": ["Pass the salt..."]}
```

`cook` is an item visual with slot `cook` (drawn over the fire's middle while it cooks, within 1 m of it); `portion`
one with slot `carry` and grip `food` (held in the right hand at `main_hand`, so every mob of a camp that eats needs
that point). `serve` (said by the cook) and `say` (said now and then over the meal) each have 1..32 lines that name
nobody. A find one sits on cannot be a meal. Cooking takes `camp.cook_seconds` and the meal `camp.supper_seconds`
([min, max] each, 1..300 and 1..600; a meal's time runs from when its cook sits down to it). A day chore never uses up the last of a food pile. Since a camp's cooking is
sent as one of its piles, `camp.stock_piles` is at most 7.

Phase 57: a meal may leave a `breakfast` (optional):

```json
"breakfast": {"kept": "stock_bundle", "serve": ["Up, you lot..."], "say": ["Better cold..."]}
```

Once a supper has been eaten to its end, the `kept` visual (slot `stock`) lies by the fire all night, between the watch's
seat and the last one. At dawn the watch warms it over the fire (the meal's `cook` visual, for `camp.cook_seconds`) while
the others sleep on, calls them up with a `serve` line, and all eat the meal's `portion` at their seats for
`camp.breakfast_seconds` ([min, max], 1..600), now and then with a `say` line (1..32 each, naming nobody).

## Tuning

Power changes (a class's combat curve, spell numbers, `rules.json`) move the balance. Run the
progression simulator before and after, and record the new numbers in DECISIONS.md:

```bash
build/release/tools/balance_sim/emberfall-balance-sim --progression --step 3 --fights 4 --detail
```

CI fails when a class's time from 1 to 60 drifts beyond 1.4x of the median (solo or grouped).
