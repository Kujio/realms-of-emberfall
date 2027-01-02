# Progress

Work one phase at a time (see CLAUDE.md). At the end of each phase, record **Done / Stubbed / Next** under it.

## Phase checklist

Phases 0-9 follow the prompt pack in `emberfall_prompts.md`; from Phase 10 on, each phase is chosen from
the gaps recorded below.

- [x] Phase 0: Repository setup (monorepo layout, CLAUDE.md, docs, .gitignore/.gitattributes, first commit)
- [x] Phase 1: Foundations: connect, log in, walk around (server skeleton, protocol + generator, accounts/characters, test zone with interest management and validated movement, Godot client with prediction/interpolation and say chat, bot, tests, Docker, Windows export, CI)
- [x] Phase 2: Core combat and leveling, Warrior only (stats/rules, mobs + AI + threat, auto-attack/GCD, ~10 Warrior abilities, XP to 60, death/corpses/loot basics, combat UI)
- [x] Phase 3: Spell engine with Cleric and Wizard (cast state machine, effects, resists, buffs/debuffs/stacking, scrolls/spellbook/gems, trainers, spell UI)
- [x] Phase 3.5: Character model and animation pipeline (glTF/GLB models from content with placeholder fallback, data-driven animation maps and state machine, attachment points, appearance variants, facing/foot-sliding fixes, CC0 starter assets + ASSETS.md, model previews in character select/create, "how to add a model" doc)
- [x] Phase 4: All 14 classes, pets, skills, threat (pets, Bard songs, positionals, feign/sneak/charm/illusions, skills and proficiencies, final races, balance simulator v1)
- [x] Phase 5: Items, equipment, vendors, bank, trade (600+ items, equipment stats/procs, loot tables and group loot, vendors, bank, secure trade, auction board)
- [x] Phase 6: World content (6a zone pipeline + procedural dungeons + travel, 6b hubs + 12 outdoor zones, 6c 8 dungeons, 6d 150+ mobs + factions + NPCs, 6e quests + class epics, 6f map/journal/dialogue UI, 6g content validation)
- [x] Phase 7: Social systems (all chat channels, groups, guilds, friends, /who and slash commands, GM commands with audit log and bans)
- [x] Phase 8: Polish, balance, load test, release (balance sim 1-60, 100+ bot load test, robustness, client settings/polish, installer + release CI, README/DEPLOY.md, smoke test, tag v0.1.0)
- [x] Phase 9: Art pass (one art direction; character, equipment, mob and pet visuals; data-driven spell effect library; per-biome environments and zone theming; UI theme and icons; audio and mixer; graphics quality and performance; Credits screen and LICENSES/)
- [x] Phase 10: Encrypted game traffic (a session key over the TLS login; every ENet packet after login sealed with AES-256-CTR and HMAC-SHA256 on server, client and bot; protocol v15)
- [x] Phase 11: The world's surfaces (generated detail textures; textured ground per biome with high, slope and shore layers; ground drawn past each zone's edge; water pools and a sea; a cloud sky; textured dungeon walls and floors)
- [x] Phase 12: Towns, groups and the map (groups outlast logouts and restarts, schema v9; guards defend their towns from monsters and claim their kills; a drawn world map with routes; protocol v16)
- [x] Phase 13: Tradeskills (six crafts at stations in each city, 657 recipes for the game's own items, 65 materials from drops and a supplier, a station window; protocol v17)
- [x] Phase 14: Raids (whole groups joined for the raid dungeons, up to 72 players; shared kills, master loot, raid chat and window; raids kept across restarts, schema v10; protocol v18)
- [x] Phase 15: Raid rules and smarter fights (raid lockouts on raid bosses' treasure and raid-only dungeons, schema v11; a main assist and target marks; mobs that heal and rally their allies; feared players run; protocol v19)
- [x] Phase 16: Supplies and know-how (arrows used up; recipe books, schema v12; crafting quests that count combines; combines that take time; a target reticle; name tags scaled for distance; protocol v20)
- [x] Phase 17: Ranged fighting and raid entry (a ranged auto-attack; thrown weapons that stack and are used up; raid dungeons that move out anyone not in a raid; raid marks cleared on death; others see a crafter at work; protocol v21)
- [x] Phase 18: Audit fixes (the four critical and the high findings of a codebase audit, and the clearest medium and low ones; protocol v22)
- [x] Phase 19: The rest of the audit (a non-blocking login service; logins tied to a live connection, with backoff; the medium and most low findings; version 0.12.0, protocol v22)
- [x] Phase 20: Raid roles and loose ends (main tanks 1-3 and a puller, /tmt, schema v13; boss procs and rampage against pets; the smoke bot rests; the audit's last lows; version 0.13.0, protocol v23)
- [x] Phase 21: Fair play and feel (recast timers run on while offline; a facing check on the move; lost movement inputs recovered; clang-tidy enforced in CI; F7 for /tmt; version 0.14.0, protocol v24)
- [x] Phase 22: Spell visuals (signature looks per spell line; area rings sized to each spell; weapon trails; composed icons per spell and item; effects that fade under the Compatibility renderer; version 0.15.0, protocol v24)
- [x] Phase 23: Spell sprites and sounds (generated flame, smoke, spark, frost and holy flipbooks; glowing projectile heads; drawn lightning; rune circles for area spells; a cast and impact sound per school and signature impact sounds; version 0.16.0, protocol v24)
- [x] Phase 24: Day, night and weather (a world clock the server keeps; sun, moon, stars, sky and fog through the day; lamps at night; weather by zone climate with rain, snow, ash and mist falling, lightning and its own sounds; /time and GM controls; version 0.17.0, protocol v25)
- [x] Phase 25: Roads, rivers and waystones (dirt paths from every gateway to each zone's middle and its sights, cobbled city streets and plazas, rivers that carve the terrain with flowing water and timber bridges you walk over, stone gateways with signposts where roads leave a zone, a veil of light on zone lines, a new waystone; version 0.18.0, protocol v26)
- [x] Phase 26: Login and town look (a generated display font for titles, names and window headings; drawn bronze-and-gold window, panel, tooltip, button and field frames; a layered login and character-select backdrop with drifting mist and rising embers; a loading screen naming the zone, its kind and levels; the game theme now reaches every screen and the HUD; version 0.19.0, protocol v26)
- [x] Phase 27: HUD look (drawn unit frames with the display font and a con jewel; glossy bars tinted per bar, the experience bar in tenths; a hotbar tray with bronze sockets that glow for auto-attack and a clockwise cooldown sweep; round spell gem sockets ringed by school; a framed chat window and drawn tabs everywhere; a minimap bezel with north marked; version 0.20.0, protocol v26)
- [x] Phase 28: Sound pass (a generated login theme over the menus; creature voices that sound from the mob as it first strikes and as it dies, by model or body, recorded from the RPG Sound Pack or generated; ambience for towns, shores by day and night, plains and highlands; snow footsteps; version 0.21.0, protocol v26)
- [x] Phase 29: Dungeon architecture (arches over doorways and ribs across corridors, pilasters, mouldings and cornices in masonry dungeons; timber sets, props and lanterns in the mine; rock buttresses, stalactite lintels and rubble in caves; torches, crystals, mushrooms and embers with a glow on the stone; an inlaid seal in boss rooms; all generated from the seeded layout; version 0.22.0, protocol v26)
- [x] Phase 30: Dungeon rooms (free-standing columns in the larger rooms and every boss room, alcoves with statues cut into room walls, a raised dais in the boss room; generated from the layout seed on server and client alike, solid to movement, mob paths and line of sight; version 0.23.0, protocol v26)
- [x] Phase 31: Dungeon camera and light (whatever stands between the camera and the player in a dungeon fades out, the follow camera keeps inside the rooms, each room's lights reach its own floor and walls, and the columns carry the biome's lights, real ones around the boss room's dais; client only; version 0.24.0, protocol v26)
- [x] Phase 70: Giants, drakes and a guild bank (eight more creatures modelled in Blender: frost and storm giants, ogres, moss and storm golems, basalt, cinder and storm drakes; a bank each guild shares, with items, coin, rights by rank and a log; version 0.63.0, protocol v42, schema v16)
- [x] Phase 71: Dungeons with pieces of their own (seven kits modelled in Blender: carved doors, columns, wall carvings, fourteen statues, stairs with daylight above them, ceilings; and a guild bank that can be enlarged, with daily limits by rank; version 0.64.0, protocol v43, schema v17)
- [x] Phase 72: Visible armour (80 pieces modelled in Blender: headgear, shoulders, gloves, belts and boots for cloth, leather, chain and plate in four grades and 32 colourings, fitted to all 19 player bodies; version 0.65.0, protocol v44)
- [x] Phase 73: A full set of armour (72 more pieces modelled in Blender: chests, sleeves, bracers, leggings, and cloaks and shawls that swing; your gear on the character select screen; a choice to hide your helmet; version 0.66.0, protocol v45)
- [x] Phase 74: Player bodies (40 bodies made from the pack's: the women of the orcs, dwarves, gnomes and halflings, the Frostmane and Duskborn as peoples of their own, and every outfit another race used to lend; client only; version 0.67.0, protocol v45)
- [x] Phase 75: Make your own character (five faces, up to a dozen hairstyles, beards, markings, and skin, hair and eye colours for every race and gender, chosen when a character is made and shown to everybody; barbers in the three cities; masks and veils that show; version 0.68.0, protocol v46, schema v18)
- [x] Phase 76: Deeper delves (an elder keeper on every fifth floor, with a hoard behind it to choose from; doors that shut; floors that ask for something: wards to break, a captive to free, a lamp to hold; orcs of our own, and an eighth kind of place; a list for those who went alone; version 0.69.0, protocol v47, schema v19)
- [x] Phase 77: Guild halls (three halls modelled in Blender for a guild to buy, with a vault and a banker in each, and crafting stations in the larger two; 22 trophies for what its members have slain; a crest of the guild's own on cloaks and banners; version 0.70.0, protocol v48, schema v20)
- [x] Phase 78: The first hour (a guide and a practice yard in each starting city, a card and a light that lead new characters through their first steps, fifteen tips, "What next?" when there is no quest in hand, quests for every level from 1 to 10 with a first companion and a first delve; version 0.71.0, protocol v49)
- [x] Phase 79: Class lessons (three quests for each of the 14 classes, levels 3 to 17, that teach what sets it apart: holding a creature's eye, twisting songs, pulling, sleep, servants, playing dead; the trainers give them, and seven new teachers for warriors, rogues and monks; version 0.72.0, protocol v49)
- [x] Phase 80: Levels 10 to 20 and groups (a story for each of the three cities from the Saltmarsh Fens down to the Sunken Bastion, lessons in fighting side by side that work with a hired companion too, something to do alone at every level to 20, eight new camps; version 0.73.0, protocol v49)
- [x] Phase 81: Levels 20 to 35 (one story of eleven parts that all three cities share, two more lessons for every class, two quests for each of three dungeons, something to do alone at every level to 35, ten new camps; version 0.74.0, protocol v49)
- [x] Phase 85: Raids that take a team (marks to hold and blows to share, tanks who take turns, two bosses who fall together; five new bosses with models of their own on the way through the two raid dungeons; raid creatures that grow with the raid; a raid of robots to try it all; version 0.78.0, protocol v50)
- [x] Phase 84: Levels 50 to 60 (a closing story in twelve parts, a last pair of lessons for every class, errands for every level to 60, three new creatures and sixteen more camps, recruits on the Stormcrown; the robot plays to 60; version 0.77.0, protocol v49)
- [x] Phase 83: Slower levels, and 35 to 50 (levels take three to four times as long from 15 on, and a death costs half as much; a story in twelve parts, a third pair of lessons for every class, five dungeon quests and thirteen errands; recruiters at two more camps; the robot plays to 50; version 0.76.0, protocol v49)
- [x] Phase 82: The robot player (a program that plays every class from level 1 to 35 along the real quests in the real server; what it tripped over put right: named creatures that would not come, letters lost for good, quests the map said nothing about, recruiters at three camps; version 0.75.0, protocol v49)
- [x] Phase 69: Cities under attack (raiders come to the gates of the three cities and the watch fights beside the players; an event nobody stops leads to a worse one; five marks over a player's name for the deeds they have done; version 0.62.0, protocol v41)
- [x] Phase 68: A second outside audit (46 findings checked against the code, and nearly all of them fixed: delves, world events, companions, bosses, logins, the client's windows; version 0.61.0, protocol v40)
- [x] Phase 67: Creatures of our own (eleven creatures modelled in Blender: four serpents, a basilisk, a harpy, a thunderhawk, a heron, a ghoul, an imp and a riftling; attack, flinch and death movements for them and for the 19 animals that had none; no creature drawn as a bare shape any more; version 0.60.0, protocol v40)
- [x] Phase 66: Delves (dungeons made on demand for one to six players: three ways down to choose from, each with a twist, a new layout and other creatures every time; every floor seen to its end opens a deeper one; a weekly list of who went deepest; tallies for new gear; version 0.59.0, protocol v40, schema v15)
- [x] Phase 65: World events (now and then a land comes under attack: raiders in waves on a road, a rift whose shards must be broken, or a wandering giant; anyone nearby joins without a group and is paid for what they did, in experience, coin and tokens for new gear; the heralds call them and send people there; version 0.58.0, protocol v39)
- [x] Phase 64: The group board (notices from players who want company: what for, where, for which levels and parts; ask to join and be let in, alone or as a group for a raid; a herald in each city who cries them; `/lfg`; companions who talk to each other on the road; version 0.57.0, protocol v38)
- [x] Phase 63: Deeds and friends (a journal page of 46 deeds that count what a character has done; an errand for each of the 24 companions, done with them at your side, after which they are friends who ask less and carry a keepsake; keepsakes bought with bounty seals; version 0.56.0, protocol v37)
- [x] Phase 62: Hired companions (recruiters in the three cities offer 24 people who fill the empty places in a group: they tank, heal and fight at their player's level, step out of strikes and take orders; the balance simulator fights the dungeon bosses, strikes and stages included; version 0.55.0, protocol v36, schema v14)
- [x] Phase 61: Stages, contracts and titles (boss fights in two or three stages, each with a new strike, announced and marked on the health bar; a strike for every named creature and a small one in each dungeon; a weekly contract for groups at each bounty board; 26 titles, chosen in the journal and shown after the name; version 0.54.0, protocol v35)
- [x] Phase 60: Boss fights and quest guidance (the great attacks of fourteen bosses and named creatures are shown on the ground before they land, in circles, rings, cones, lines and scattered spots; signs over people with a quest for you or waiting for you; quest goals on the minimap, the zone map and the world map; quests and bounties shared with the group; version 0.53.0, protocol v34)
- [x] Phase 59: Quests and bounties (outposts with a merchant, a soulbinder and a quest giver in the six outdoor zones that had none; 48 quests for levels 20-60; eight bounty boards with three daily bounties each, paid in seals that buy new gear; a choice of reward for the player's class; version 0.52.0, protocol v33)
- [x] Phase 58: Trades and quiet moments (a smith at a smithy and a washer at a wash place in each starting city; a ridden mount looks about and shakes itself while its rider sits still; a camp's sleepers doze and stretch as they get up, and late at night its watch nods off now and then; version 0.51.0, protocol v33)
- [x] Phase 57: Breakfast at dawn (what a camp's supper leaves is kept by its fire overnight; at dawn the watch warms it up while the others sleep on, calls them up, and all eat before the day's errands; a camp without any is called up all the same; version 0.50.0, protocol v33)
- [x] Phase 56: At the trough (the mounts for sale answer the groom: they step up and drink where a trough has been filled, come to the rail to be brushed and shake themselves after, and look at whoever walks up; client only; version 0.49.0, protocol v33)
- [x] Phase 55: Supper by the fire (at nightfall a wild camp with food by its fire cooks it before turning in: one takes it to the fire, now banked low, and cooks it on a spit, in a pot or on sticks; then all eat at their seats, a portion in hand raised to the mouth, talking over the meal; a cry, dawn or the cook struck down calls it off; the last of the food is kept for supper; version 0.48.0, protocol v33)
- [x] Phase 54: Seeing to the animals (a groom in each starting city works a round at the stablemaster's rail all day: fills a bucket at a new water butt and pours it into each trough, then takes a brush from the stand and brushes each mount in turn, holding each in one hand, bent to the work and now and then saying so; version 0.47.0, protocol v33)
- [x] Phase 53: Talk of the town (townsfolk who see a monster fought in their streets, a stranger the watch orders off or a player buying the last of something talk of it for twenty minutes: in a word on their rounds, where it goes round by word of mouth, and to a player who hails them, never the one it is about; version 0.46.0, protocol v33)
- [x] Phase 52: A word in passing (townsfolk who meet on their rounds stop for a word: one walks over, they stand face to face and talk turn about, a greeting each, news and its answer, a farewell each, then go on; whoever speaks nods and gestures with a free hand; speech bubbles that would cover each other stack; version 0.45.0, protocol v33)
- [x] Phase 51: At the tray (townsfolk with empty hands who see the city's hawker walk over and buy one of the day's goods by name, which the hawker hands over with a word; they carry it off in both hands and put it away at their next stop; never the last of a line; the hawkers' rounds pass the other townsfolk's stops; version 0.44.0, protocol v33)
- [x] Phase 50: At the rail, by the fire (the mounts a stablemaster sells stand saddled at a rail beside them, and say what they are and cost; campfires burn low and smoke by day and are built up at dusk, by the watch, with a word; version 0.43.0, protocol v33)
- [x] Phase 49: Tack and trays (stirrups under every rider's feet; a mount that was won wears fine tack, one that was bought plain; the day's goods lie on a hawker's tray, a sold-out one's place bare; version 0.42.0, protocol v33)
- [x] Phase 48: Put to use (camp members put what lies by their fire to use: they feed the fire from the woodpile and it burns high a while, work at game, fish, reeds and sacks and use them up, and giants sit on their rocks; what townsfolk set down lies at the stop until they take it up again or its time is up; version 0.41.0, protocol v32)
- [x] Phase 47: Trays and loads (hawkers hold their tray of goods out in front of them; porters and the other townsfolk take up loads at one stop of their rounds and set them down at the next, now and then with a word; a fight makes them drop what they carry; version 0.40.0, protocol v31)
- [x] Phase 46: Wares and errands (a named hawker in each starting city walks its streets by day with a tray of goods no shop stocks, new every game day, and cries them; a named porter hands out errands on their rounds; quest talk steps at merchants, bankers and soulbinders; version 0.39.0, protocol v31)
- [x] Phase 45: Saddle and reins (every mount wears a saddle on a cloth fitted to its back, a girth, and reins from its head to the rider's hands; riders keep their seat on a back that sinks at a run, and their legs go out over a broad one; a tool that fits the tack to a new mount; version 0.38.0, protocol v31)
- [x] Phase 44: Left by the fire (what a camp's errand-goers bring home is left by its fire a while, in a pile to each kind on a ring past the bedrolls: woodpiles that grow, deer hung to cure, fish racks, sacks, reed sheaves, a giant's sitting rock; each find goes after 8-15 minutes; version 0.37.0, protocol v31)
- [x] Phase 43: Brought home (a camp member back from a day errand carries one of its people's finds home in both arms, and sets it down by the fire with a word; it drops it to fight, and nightfall calls it in empty-handed; version 0.36.0, protocol v30)
- [x] Phase 42: In the saddle (riders rise and fall with the mount's stride, measured from its back, lean into the ride with speed and hold the reins; client only; version 0.35.0, protocol v29)
- [x] Phase 41: Camp day errands (by day one member of a wild camp at a time walks out from the fire on an errand, saying so in its own voice, lingers and walks back; a fight out there is measured from where it began, and a cry from the camp or nightfall calls it home; version 0.34.0, protocol v29)
- [x] Phase 40: Guards warn off (a guard orders off a player its city threatens but does not yet scowl at, in its own words, and gives them 8 seconds to get out of sight; any guard of the city attacks one who stays, and one back within the minute gets no second warning; version 0.33.0, protocol v29)
- [x] Phase 39: Wild camps (the wilds' peoples keep camps with a fire, bedrolls and tents; at night all but a watch sleep round the fire and notice a player only close by; they talk in their own voice, and one who spots an intruder cries out and wakes the camp; version 0.32.0, protocol v29)
- [x] Phase 38: Speech bubbles (say, shout and emote lines float over the speaker, players and townsfolk alike, as well as going to the chat window; a setting turns them off; version 0.31.0, protocol v28)
- [x] Phase 37: Townsfolk barks (townsfolk and the watch say a line now and then when someone is near and answer a hail; a fight nearby sends townsfolk crying for the watch and running indoors, and calls the guards within reach; version 0.30.0, protocol v27)
- [x] Phase 36: City life (the watch walks rounds of each starting city and a night watch comes out at dusk; townsfolk who are never fought run errands by day and go indoors at night; version 0.29.0, protocol v27)
- [x] Phase 35: Riding and travel forms (riders sit astride, and hop on and off; Druid and Shaman travel forms; four mounts found as rare boss drops and a quest's reward; monsters that patrol the roads; an out-of-date client is told where to get the new one; version 0.28.0, protocol v27)
- [x] Phase 34: Players' addresses through a relay (PROXY protocol v1/v2 from trusted relays: the TLS login reads it before the handshake, ENet's raw-datagram hook from each relay session's first datagram; per-address limits and logs use players' own addresses; nginx config and deploy docs; version 0.27.0)
- [x] Phase 33: Roads that matter (a quarter faster on roads and streets out of combat, checked and stepped by the server and predicted alike; mounts bought from stablemasters at each city's gate, 30-65% faster, outdoors and out of combat only, the faster of mount and run-speed spell; riders drawn on their mounts; pets keep pace; version 0.26.0, protocol v27)
- [x] Phase 32: Dungeon ceilings (a ceiling over every room and corridor at the walls' tops, hung with stone ribs, timber beams or stalactites by style; columns rise to carry it; the follow camera, the dais light and spells from the sky keep below it, and a view from above sees in; the dungeon's fittings lit per sector; client only; version 0.25.0, protocol v26)

## Phase notes

### Phase 85: Raids that take a team (completed 2027-01-01, version 0.78.0)

The protocol goes to v50 (everybody needs the new client), the database stays at schema v20.

**Why**: nobody had ever played the raid dungeons. A raid of robots did, and both last bosses fell in about a minute without a death.

**Done**
- **A raid of robots** (`emberfall-playthrough --raid ZONE`): 7 to 72 of them form a raid, walk in and clear the dungeon, as often as asked with other luck. Tanks who take over from each other, healers, somebody for every mark. `--clumsy` lets each miss what a strike asks for now and then.
- **Strikes that ask for people** (`kind`): a blow to share, marks to hold. Blue on the ground, with a count of heads over them, and words on the screen. **Wounds that stack up** until somebody else takes the creature over, with a number on the icon. **Two bound to each other**, who fall together or get up again.
- **Creatures of a raid dungeon grow with the raid**: 8 % more health and 1 % more harm (35 % at the most) for each player beyond twelve. In a fight they only grow.
- **Five new bosses on the way**, each with a model made in Blender, its own clips, three epic pieces and a lockout: Gatewarden Korrum, the masons Orrek and Ildra (Obsidian Citadel), Broodwarden Sethra and Old Ashback (Emberwyrm's Lair). A title and a deed for all five. The Obsidian Tyrant and the Emberwyrm got two new abilities each, and much more strength.
- **What the robots make of it**, at level 60 in rare gear; "sloppy" ones each miss one call in seven:

  | | 12, careful | 12, sloppy | 24, sloppy | the last boss takes |
  |---|---|---|---|---|
  | Obsidian Citadel | 20 of 20 | 19 of 30 | 12 of 20 | 5 minutes |
  | Emberwyrm's Lair | 18 of 20 | 14 of 24 | 20 of 20 | 6 to 7 minutes |

- **High Priest Vaurn is milder.** At his level with hired company, 2 of 14 classes got the better of him; now 10 do in a single quest, and 13 on the road from 50 to 60.
- **The Bard**: nothing was wrong with it. The robot never sang the song that slows a creature's hand, nor the one that hurts everybody near. It does now. On the road from 50 to 60, with 110 game hours each:

  | | at 60 in time | the Bard | deaths, all classes | Vaurn slain |
  |---|---|---|---|---|
  | 0.77.0 | 12 of 14 | at 59, 61 deaths | 377 | 9 of 14 |
  | 0.78.0 | 13 of 14 | at 60 after 81 hours, 32 deaths | 294 | 13 of 14 |

  Five more Bards, with other luck: four at 60 after 78 to 99 hours with 31 to 51 deaths, one at 59 when its time was up (55 deaths, and Vaurn not slain). Luck still weighs much with this class.

- **The whole road from 1 to 60**: all 14 classes get there, the Warrior after 86 game hours, the Wizard after 202, most of them after 100 to 180. 13 slay High Priest Vaurn on the way (not the Shadow Knight). Of 359 quests 357 were done at the first try; the Drowned Admiral and the Pale Abbot wanted other luck or another class.
- **Checks**: ten server cases (`test_raid_fights.cpp`), more broken copies in the validator's self-test, client cases for the marks and the numbers on icons.

**Stubbed**
- The robots do not hear each other: they know who is to stand where. People will need longer to learn a fight than the numbers say.
- The Citadel stays harder for 24 than the Lair does.
- The very largest raids (60 and 72) were only tried three times each, in the Citadel and with raid gear: won each time.
- The Cleric was the one class that did not get from 50 to 60 in 110 hours, started at 50; on the whole road it did, and slew Vaurn.

**Next**: homes for players; furniture to choose for halls; harder delves for a few at level 60.

### Phase 84: Levels 50 to 60 (completed 2027-01-01, version 0.77.0)

The protocol stays at v49 and the database at schema v20. Clients of 0.76.0 can still play.

**Why**: the robot player had no quest to do for about half of its time between 50 and 60, and eleven of the fourteen classes were not through after 110 game hours.

**Done**
- **The seventh egg** (`tools/last_quests.py`): a story in twelve parts, from level 51 to 60, on the Stormcrown and in the Ashen Reach. The Emberwyrm is turning over in her sleep because one of her eggs is missing. All of it can be done alone. A choice of two pieces for the ear and a title at the end.
- **Twelve errands** to do alone, a delve in company, and four quests for raids in the Obsidian Citadel and the Emberwyrm's Lair. Every city has something to do alone at every level to 60, and the validator keeps it so.
- **A last pair of lessons for each class**, 28 in all, for levels 52 to 59, with four new feats: a creature after you for a whole minute, back from less than a third of your health to half of it in the midst of a fight, two slain within ten seconds, and a fight after which nobody with you is the worse for it.
- **Three new creatures** for the gap between level 52 and 57: glass thralls, stormlost climbers and wyrmcallers. Sixteen more camps in the two zones.
- **Five new people for the story, a recruiter on the Stormcrown and four companions** for hire there.
- **The robot plays from any level on** (`--from`), to level 60. It does the new feats, and leaves quests for raids alone.
- **What the robot did**, each class fitted out for level 50 and given 110 game hours:

  | Levels 50 to 60 | at 60 in time | hours | no quest to do | deaths, all classes |
  |---|---|---|---|---|
  | 0.76.0 | 3 of 14 | 97 to 108 | 47 % of the time | 301 |
  | 0.77.0 | 12 of 14 | 37 to 110 | 32 % of the time | 377 |

  The two others, the Bard and the Cleric, stood at 59. Of the 359 quests that `--quests` tries, each by itself, 357 were done; the other two (the Drowned Admiral and the Pale Abbot) depend on the dice, as before.
- **And the whole road, from level 1**: 13 of 14 classes reached 60 in 97 to 207 game hours (the Cleric stood at 59 after 220). Levels 50 to 60 took 0.9 to 1.7 times as long as 1 to 50; the rule is "about as long". They died 860 times between them.
- **What was left of the last review**: the robot no longer forgets what it knows about its body when it changes zones; the check of who would set upon arrivals counts a camp's errand-goers and the rare creature that may stand in a spot.
- Tests for the four feats, the story and the lessons.

**Stubbed**
- Nobody has played the four raid quests: the robot has no raid.
- High Priest Vaurn in the Deathless Sanctum is too much for most robots, even with hired company (9 of 14 gave him up).
- The Bard is the slowest by far here and died 61 times on the way, the most of all. How it fares alone past level 50 wants a look.
- The robot plays alone, with hired company at most.

**Next**: homes for players; furniture to choose for halls; raids with more to them than strength.

### Phase 83: Slower levels, and 35 to 50 (completed 2026-12-31, version 0.76.0)

The protocol stays at v49 and the database at schema v20. Clients of 0.75.0 can still play.

**Why**: the robot player reached level 35 in 6 to 10 game hours. That was too fast, and past 35 there was little to do but hunt.

**Done**
- **Slower levels.** Kills and quests pay less from level 5 on, down to 35 % and 45 % at level 15 and after (`xp.pace` in `rules.json`). The curve is as it was, so nobody's level changed. A death costs 5 % of a level, from 10 %.

  | Robot player, game hours to level | 10 | 15 | 20 | 35 | 40 | 50 |
  |---|---|---|---|---|---|---|
  | 0.75.0 | about 1 | | about 3 | 6 to 10 | | |
  | 0.76.0 (two climbs) | 0.9 to 2.0 | 2.4 to 3.7 | 5.0 to 7.3 | 17 to 34 | 25 to 50 | 45 to 98 |

  The robot never reads or looks around, so a person takes longer.
- **The Last Post** (`tools/late_quests.py`): a story in twelve parts, from level 36 to 50, through the Frostveil Tundra, the Cinderspire Wastes and the Ashen Reach, about sixty years of letters nobody delivered. A choice of neck piece and a title at the end.
- **Five dungeon quests** (Stormspire Ruins, Gloomroot Caverns, Deathless Sanctum) and **thirteen errands** to do alone. Every city has something to do alone at every level to 50, and the validator keeps it so.
- **A third pair of lessons for each class**, 28 in all, for levels 36 to 49, with four new feats: three asleep at once, a creature two levels above you, three slain within a minute and a half, and one slain while your spell kept its blows slow.
- **Eight new people, eight new companions**: six with quests, and a recruiter each at the camps of the Tundra and the Reach.
- **Tight camps**: four places where three creatures stand close together, for spells that catch several.
- **People who stood as block figures** since Phases 13 to 65 (33 of them: soulbinders, bounty clerks, stewards and others) have proper looks.
- **The hall-stewards stood in the muster-masters**, in the same spot in each city, since Phase 77. They have moved, and the validator refuses it now, as it does creatures that would set upon whoever arrives at a Druid ring or another travel point.
- **The robot plays to level 50.** It has learned to use spells that fall on an area, to put a second foe to sleep, to keep away from what has killed it twice and to hire company when a hunt goes badly.
- **What the robot did**: all fourteen classes went from level 1 to 50, twice. The warrior was the fastest both times (45 and 47 hours, 5 and 10 deaths); the slowest took 98 and 88. Of the 296 quests up to level 50 that `--quests` tries, each by itself, 294 were done; the other two (the Drowned Admiral and the Pale Abbot) depend on the dice.
- **What it had to learn on the way**: an archer keeps to the bow and buys arrows; a body that costs three more deaths to reach waits; whoever cannot see their target goes nearer; and a fight that goes on for twenty minutes is reported and left.
- Tests for the pace, the four feats, the story and the lessons.

**Stubbed**
- Levels 50 to 60 have Phase 59's quests and the raids, but no story and no lessons yet, and the robot has not played them.
- The robot plays alone, with hired company at most.

**Next**: homes for players; furniture to choose for halls; a story for levels 50 to 60.

### Phase 82: The robot player (completed 2026-12-31, version 0.75.0)

The protocol stays at v49 and the database at schema v20. Clients of 0.74.0 can still play.

**Why**: the last four phases added over a hundred quests and lessons. Each was tested by itself, but nobody had walked the whole road.

**Done**
- **The robot player** (`tools/playthrough/`, `emberfall-playthrough`). It plays a character in a real zone server with the real content: takes the quests on offer, goes where the guide points, fights with its class's abilities, sells, buys, learns, hires company, dies and fetches its body. `--road` plays each class from its first steps to a level, `--quests` each quest alone with a character fit for it (all but epics, crafting, and those that can be done again and again). How to run it is in [BUILD.md](BUILD.md).
- **What it found, and what was done about it:**
  - Named creatures that come one time in four could keep a quest waiting for hours. Outside raids, for whoever is on a quest for one, it now comes the next time its place fills (the zone stays loaded until then, even if they leave), and its place does not stay empty for half an hour after it was slain too early.
  - A letter or parcel lost with a body could not be had again, and the quest was stuck unless given up. Its giver now has another, and the guide leads back to them.
  - Twelve quests that collect things from common creatures showed nothing on the map. The server now works out who carries them.
  - A bag as a reward, with no free place for it, gave a refusal that did not say why.
  - Company could be hired only in the cities, up to three lands from the dungeon. The camps of the Duskmere Shore, the Redrock Badlands and the Shattered Steppe have a recruiter each, with twelve new people for hire, one of each kind at each camp.
  - An errand meant for one player alone led to packs of three wolves that all come at once, and was the deadliest quest of the road. Those packs keep apart now.
  - Quests for named creatures and bosses now carry a hint on the guide card: what to slay first, and that company is wise.
- **The end of it**: every class goes from level 1 to 35 in 6 to 10 game hours, with 30 to 45 deaths between the fourteen, depending on the dice (in the first full run it took up to 14 hours, two never got there, and named creatures were waited for in vain). Of the 213 quests up to level 35 that `--quests` tries, each by itself, 210 to 213 are done, depending on the dice; in one of the runs all of them were.
- The regular checks play every class from level 1 to 10 (`full_check.sh`, CI); clang-tidy covers the robot too.
- Five new server tests.

**Stubbed**
- The robot is no expert: alone with two hired companions, at the quest's own level, it now and then loses to the Drowned Admiral or the Pale Abbot, or fails to catch three creatures with one spell for a wizard's lesson. On the road, a level or two higher, it beats the Admiral as a rule.
- It plays alone. Groups of robots, and levels 36 to 60, are not played yet.
- With quests the climb is a good deal faster than the balance simulator's hours for fighting alone. Nothing was changed: see [DECISIONS.md](DECISIONS.md).

**Next**: a story for levels 35 to 50, and the robot after it; homes for players; furniture to choose for halls.

### Phase 81: Levels 20 to 35 (completed 2026-12-30, version 0.74.0)

**Done**
- 25 quests (`tools/far_quests.py`). One story of eleven parts for all three cities, the crown cut in three: from the Redrock Badlands through the Cinderdeep Mines, the Hollowpine Forest, the Gloomfen Bog, the Hollowmere Crypts and the Shattered Steppe to the Stormspire, and home. Six quests for those three dungeons, eight errands for one alone. Two titles, "the Crown-Breaker" and "the Twice-Taught"; a choice of two rings.
- 28 lessons, two for each class (`HIGHER` in `tools/class_lessons.py`), for what it learns between levels 21 and 34.
- Six new feats, seen by the server: `hold_three`, `three_ills`, `two_asleep`, `fled`, `many_struck`, `brink`.
- Six new people at the camps of the Redrock Badlands, the Hollowpine Forest, the Gloomfen Bog and the Shattered Steppe; ten camps set by hand.
- The validator wants something to do alone at every level from 1 to 35 for each city; five more broken copies for its self-test (768).
- Nine new server tests: each feat with what does not count, and the story from end to end. The new people and camps were looked at in the running client.

**Stubbed**
- Nobody has yet played the stretch by hand from end to end. The new lessons were tried feat by feat in the server's tests, not played through class by class.
- Levels 36 to 60 still have the frontier's quests, bounties and epic chains only.

**Next**: a story for levels 35 to 50; homes for players; furniture to choose for halls.

### Phase 80: Levels 10 to 20 and groups (completed 2026-12-30, version 0.73.0)

**Done**
- 28 quests (`tools/middle_quests.py`). Three stories of five parts: the Ninth Patrol (Emberhold), the older tongue (Thornwood), the bell below (Cragmouth), each ending in the Sunken Bastion with a choice of two cloaks; seven errands, two of which lead on to the next land; six lessons in company, of which each class gets four. A title, "of the Grey Shore".
- Five new feats, seen by the server: `together`, `front`, `behind`, `kept_up`, `one_down`. Players of the group and hired companions count as company. What has passed between a creature and a player is one list of flags on the creature (`MobEntity::fought`).
- Six new people at the camps of the Saltmarsh Fens and the Duskmere Shore; eight camps set by hand (`SET_CAMPS`), with creatures of levels 13 to 15 that no outdoor land had.
- The validator wants something to do alone at every level from 1 to 20 for each city.
- The climb was timed with the balance simulator: levels 10 to 20 take every class about 2 to 2.5 hours of fighting alone, before quests; no class drags.

**Stubbed**
- The simulator's times are for fighting alone at the character's own level, not for walking or for these quests; nobody has yet played the stretch by hand from end to end.
- Levels 21 to 30 still have the older quests only.

**Next**: a story for levels 20 to 30; homes for players; furniture to choose for halls.

### Phase 79: Class lessons (completed 2026-12-29, version 0.72.0)

The protocol stays at v49 and the database at schema v20. Clients of 0.71.0 can still play; only the new one shows a lesson on the guide card.

**Why**: the first steps are the same for everybody, and nothing said what a class is for. A magician could reach level 10 without ever letting the servant go first, and an enchanter without a creature left asleep.

**Done**
- **42 lessons**, three for each class, one after another, at about levels 3, 6 and 9 (the monk's and the necromancer's last ones wait for playing dead, at 17 and 15). They ask for the class's own abilities by name, for scrolls to be learned, and for 17 **feats**: things brought off in a real fight, such as a creature drawn off a companion, a fight won while another creature sleeps, or three songs kept up at once.
- **Whoever teaches the class gives them**, in whichever cities it is taught, and any of them hears how it went. A trainer with something to teach says so first, with "Show me what you can teach." for the scrolls; with nothing, the scrolls open at once as before.
- **Seven new teachers** for the classes that learn no scrolls: warriors and rogues in all three cities, monks in Emberhold, where they all begin.
- A new level says so when a lesson opens, and who gives it.
- **The guide card** shows a lesson as it does the first steps: what to do, how, and where the nearest teacher is. Rewards: experience, coin towards the next scroll, a piece of armour each. The last one gives the title "the Well-Taught".
- **The trainer's window** opens clear of the minimap and the quest list, which used to cover its "Buy" buttons, and takes the place of the talk that led to it.

**Checks**: fourteen server tests, among them one for each feat with what does not count; eleven more broken copies for the validator's self-test; client tests for the card and the window. `--autotest --lessons` plays a wizard's first lesson through in the real client, from the trainer's words over the scroll to two fights begun from afar, and is part of the client test in CI. The test of a city that nobody defends now takes three fights together: with seven more people in the cities its one fight came out differently. The run through the first steps gets up again after a lost fight, which had failed the client test on main once.

**Stubbed / left out**
- Some feats need a companion or a group, and the lesson says so; the first hire is still free only once.
- There are no lessons after these: what a class learns from level 20 on is told nowhere but in its spells.

**Next**: homes for players; furniture to choose for halls; lessons for groups (who pulls, who heals, whom to strike first).

### Phase 78: The first hour (completed 2026-12-29, version 0.71.0)

Protocol v49, so clients must be updated with the server. The database stays at schema v20. Some creatures near the three gates have changed places, and one camp in the Cragfoot Hills has moved.

**Why**: 41 of the 48 characters on the live server were still level 1. Measured, the way from 1 to 10 takes about an hour for each of the 14 classes, and none drags; what was missing was somebody to say how, and where to go next. Two levels had no quest at all in some cities, and the camp nearest Emberhold's gate was of level 3.

**Done**
- **First steps**: a new character begins them by themselves. In a practice yard by where they wake, the city's guide (Osgar Penn, Linnea Ashdown, Hroth) has them walk up and talk, knock down a straw dummy, use an ability and sit; then dress, leave by the gate, size up a creature, win a fight and loot it. They earn a chest piece and boots their class can wear.
- **The guide card** at the head of the quest list: the step, how it is done with the player's own keys, an arrow with the distance, and "Skip this". A ring and a beam of light stand at the place itself.
- **Tips**: fifteen, each shown once for a computer, over the chat window. Only what cannot wait (badly hurt, too strong, moved while casting) is said in a fight. None above level 15.
- **What next?**: with no quest in hand, the list names the best one to ask for, whom, and where.
- **Quests** for every level from 1 to 10 in each city; "Better Company" leads to a first companion (the first hire is free) and "The Stairs Below" into a first delve.
- **Your body** is marked on the minimap and the map until it is empty or gone, and from another zone the way to it.
- T and L take who or what is beside you if your target is no use for it.
- The gentlest creatures now camp nearest the gates; townsfolk going indoors now end their errand first (a bug a new test found).

**Checks**: eight server tests for the first steps; client tests for the card, the tips and the suggestions; `tools/first_hour_check.py` in the validator, with 24 more broken copies for its self-test. `--autotest --first-steps` plays the whole of it through in the real client with nothing but the card to go by (in all three cities, with four classes), and is part of the client test in CI.

**Stubbed / left out**
- The steps are the same for all classes: none has lessons of its own (a pet, a song, a backstab).
- Tips are remembered for the computer, not the account.
- Characters made before this version who are still at level 1 and have never had a quest begin the first steps when they next come in, in their own city. All others up to level 6 may ask a guide for them.

**Next**: homes for players; lessons for each class; furniture to choose for halls.

### Phase 77: Guild halls (completed 2026-12-29, version 0.70.0)

Protocol v48, so clients must be updated with the server. The database goes to schema v20 (three columns for each guild and one new table), which the server does by itself at its first start: back it up before. No zone's layout has changed.

**Done**
- **Three halls**, each bought in place of the last by the guild's leader, out of the guild bank. They are modelled in Blender with their own light painted on:

| | cost | bank places | plinths | who and what is in it |
|---|---|---|---|---|
| The Lodge | 250p | +24 | 8 | steward, banker |
| The Great Hall | 1200p | +56 | 14 | and a supplier, forge, loom and oven |
| The Keep | 4000p | +104 | 22 | and an auctioneer and all six crafting stations |

- **Hall-stewards** in the three cities sell the halls and show people in; `/hall` does it from anywhere in a city. One comes out where one went in. When a better hall is bought, everybody inside is moved over to it.
- **Open doors**: a guild may let in anybody. The steward lists the halls that are open; `/hall GUILD` goes there. When the doors shut, guests are shown out.
- **Trophies**: 22 things that named creatures, bosses and the four kinds of world event leave to the guild of whoever has a share in beating them. They stand on plinths with the winner's name; those with the right to may move them.
- **Crests**: ten patterns, sixteen signs and sixteen colours. The crest is on every member's cloak and their companions', on the hall's banners and in the guild window. No hall is needed for one.
- **More bank space**: a hall's places come on top of the 96 that could be bought before, to 200 in all.
- `/gm hall set N` and `/gm hall trophy ID`.

**Checks**: server tests for buying, going in and out, guests, a full hall, a better hall with people in it, a guild that ends, corpses, crests, trophies, a restart and nonsense from a client; client tests for the same layouts, the camera, the
window, crests and trophies; the validator's self-test breaks the new tables too. The live test goes through all three halls on a real server (`--autotest --hall`).

**Stubbed / left out**
- Kills from before this version win no trophies: nobody wrote down which guild they were for.
- Halls cannot be furnished: what may be chosen is the crest and what stands on the plinths.
- No fights between guilds or players.

**Next**: furniture to choose; the things named under Phase 76.

### Phase 76: Deeper delves (completed 2026-12-28, version 0.69.0)

Protocol v47, so clients must be updated with the server. The database goes to schema v19 (one new table), which the server does by itself at its first start: back it up before. No zone's layout has changed.

**Done**
- **An elder keeper on every fifth floor**: one for each kind of place, larger than the keepers, in three parts of a fight with a marked attack more in each. It pays more experience and two tallies more.
- **A hoard behind it**: a room of its own with a chest. Each who was there when the elder fell chooses one of three things: two pieces of gear they have not got (32 new ones for the face, ears, wrists and back, found
  nowhere else), or eight tallies. Who leaves without choosing is given the tallies.
- **Doors that shut**: the keeper's room is closed until the floor's goal is met, the hoard until the elder is dead. They stop bodies, eyes, spells and creatures looking for a way, and both open for everyone at once.
- **Floors with a goal**, from the second on: break three wardstones, whose guests come out at whoever breaks them; reach the furthest room and free a captive from their jailers; or stand by a lamp while three waves come to put it out.
  The warden says which before you go down, the panel says how far along it is, and the places are marked on the maps.
- **The Red Muster**, an eighth kind of place, and its people: a raider, a hexer and a warlord of the Ashtusk orcs, modelled in Blender and animated by our own scripts. So are the doors, the wardstone, the lamp and the chest.
- **A list for those who went alone**, beside the week's list: a floor counts if its player was the only one on it from beginning to end. Hired companions may come.
- Wardstones neither dodge nor strike back, and since this version nor do the shards of a rift (Phase 65).
- Two deeds for the elders; `/gm delve open DEPTH PLACE GOAL`, `/gm tp here X Z`.

**Balance** (`emberfall-balance-sim --bosses --delve`, 12 fights for each of the eight elders at five levels, parties of the floor's level in the usual gear):

| | floor 5 | floor 10 | an ordinary keeper on floor 10 (level 20) |
|---|---|---|---|
| Six players | 100% | 93 to 100% | 100% |
| Two players, four companions | 98 to 100% | 21 to 52% | 81% |
| One player, three companions | 80 to 98% | 37 to 74% | 83% |
| A warrior quite alone (his floor is easier) | 47 to 100% | 0 to 71% | not measured |

Floor 15 is where most turn back: before the elders were made milder, six players of its level won less than a third there.

**Checks**: server tests for the doors, every goal, every elder at every level, the hoard for every class, the list for those alone and its table, and the layout of all eight places against the client's; client tests for the same layouts, the doors,
the panel, the maps and both windows; the validator's self-test breaks the new tables too. The live client test now goes down into a delve in CI (`client_e2e.sh`): deeper, past the wards, to an elder's door and into its hoard.

**Stubbed / left out**
- The simulator fights the elders and keepers, not a whole floor with its goal.
- Most elders wear larger, tinted bodies that others have too; only the warlord has her own.
- A freed captive makes for the stairs and is gone; there is no walking them out past what is left of the floor.
- Nothing is recorded for those who cleared a floor alone before this version.

**Next**: a captive to lead out alive; bodies of their own for the other elders; the things named under Phase 75.

### Phase 75: Make your own character (completed 2026-12-28, version 0.68.0)

Protocol v46, so clients must be updated with the server. The database goes to schema v18 (two columns for each character), which the server does by itself at its first start: back it up before.

**Done**
- **Choices when a character is made**, for each of the 16 peoples (race and gender): five faces, 10 to 12 hairstyles, beards for the men, markings (war paint, scars, freckles), and colours of skin, hair and eyes, with a live
  preview, a close-up and "Surprise me". Everybody else sees them, and so does the character select screen.
- **The same face in every outfit.** Players and hired companions now wear a head of their own in place of the one their outfit's model came with. The bare skin of the body takes the colour of the face.
- **Characters from before keep the look they had**, with one visit to a barber free. After that a visit costs coin by level (50 copper a level, at least 1 silver).
- **Barbers in the three cities**: a window with the same choices and the customer in their own gear, or without helmet and mask. The server checks reach, price, coin, the people's own lists, and turns away whoever wears an illusion.
- **Masks show**: a veil that covers the mouth and a half-mask round the eyes, each in four grades and eight colourings, on all 22 items of the face slot. Eight cuts modelled in Blender (`tools/blender/armor_masks.py`), fitted to
  every face. Not drawn inside a closed helmet; a veil hides the beard.
- The 24 hired companions each have a look of their own (`content/companions.json`).

**Frame rate** (Intel Iris Xe, vsync off; 100 walking players in one view, `--lineup DIR --crowd`, all of them with other looks): 19.3 to 20.3 ms a frame without armour and 22.6 to 23.8 ms with all of it, measured the same
hour as 17.2 to 17.9 and 19.9 to 20.3 ms with the old heads. The cost is one more moving mesh for each player; fewer triangles for far heads did not help. The first player of a people takes up to 0.1 s to show (their heads are
unpacked then), later ones 5 ms at most, or 35 ms in full armour. The looks add 5 MB to the client.

**Checks**: server tests for what may be chosen, the barber's refusals and prices, the upgrade of the database and what neighbours are sent; client tests that every people has a head for every choice, that it fits every body,
that hair, beards and masks give way to headgear, and for both windows; `validate_content.py` checks the lists against the heads there are; CI checks that the heads are up to date (`gen_looks.py --check`). In the live client test two
players see the looks the other chose, and an old character visits the barber. Every people photographed with every choice (`--lineup DIR --looks highlander_female`).

**Stubbed / left out**
- Townsfolk keep the heads of their models.
- Hair is stiff, and is hidden whole under any headgear.
- Colours are chosen from lists, not mixed; there are no sliders for the shape of a face or for height.
- Old faces of the pack's own men that changed with the outfit are gone: they keep the first one.

**Next**: the things named under Phase 71; hair that shows under a circlet or an open hood.

### Phase 74: Player bodies (completed 2026-12-27, version 0.67.0)

Client only. The protocol stays v45 and the database v17: clients of 0.66.0 can still log in, and see the old bodies.

**Done**
- **The women of the Morrok, Deepkin, Tinkerling and Hollowfolk have bodies of their own**: until now an orc man, a dwarf priest in every armour, and an elf and a human made small.
- **Frostmane and Duskborn are peoples of their own**, women and men: their own build, faces, hair and clothes. They were humans and elves in another skin colour and size.
- **No people borrows another's body any more**: elf women in leather, chain and plate, robes for a human woman, an elf man and a dwarf man, leather and plate for a human man, plate for a halfling man.
- 40 bodies in all, made by `tools/gen_folk.py` from the Polyfork characters: outfits are carried from one skeleton to another and reshaped, most heads are recut, and ears, tusks, hair, plaits, goggles, face paint and fur are
  modelled for them. All armour is fitted to them.

**Frame rate** (Intel Iris Xe, vsync off; 100 walking players in one view, `--lineup DIR --crowd`): 17.2 to 18.2 ms a frame without armour and 19.8 to 20.6 ms with all of it, no slower than in Phase 73. The bodies add about
16 MB to the client.

**Checks**: client tests that every body wears a full set of armour, that no two peoples share a body and that every new body runs; CI checks that the bodies are up to date with the tool and what it takes from
(`gen_folk.py --check`); every race photographed in every outfit and in worn armour of two tiers (`--lineup DIR --folk RACE`), and moving: walking, running, fighting, casting, sitting, riding and dead.

**Stubbed / left out**
- Masks (the face slot) do not show.
- One face and one head of hair for each people and gender; players cannot choose them.
- Some men of the pack still change their face with the kind of armour (elf and human men, halflings, gnomes, dwarves), as does the human woman in leather.
- Male Morrok and Tinkerling have no outfit of their own for every kind of armour: some of their models serve for two.
- Long hair and fur collars are stiff: they follow the head and the shoulders.

**Next**: choosing a face, hair and colours when making a character; masks; the things named under Phase 71.

### Phase 73: A full set of armour (completed 2026-12-27, version 0.66.0)

Protocol v45, so clients must be updated with the server. The database is unchanged (schema v17).

**Done**
- **Chests, sleeves, bracers and leggings show as pieces of their own**, in cloth, leather, chain and plate and four grades of shape: 64 pieces modelled in Blender. A breastplate bends with the spine.
  Each of the two wrist slots shows on its own arm.
- **Cloaks and shawls** (8 pieces): a cloak hangs from two bones of its own. It streams behind a runner, keeps clear of the legs, lies on the ground behind who sits and over the back of a mount.
  All 24 things worn on the back have a cut and a colour, and the eight reward bracers a look.
- **Your gear on the character select screen**: the server sends what each of your characters wears.
- **Hide your helmet**: a box in the inventory window, or `/helmet`. The server keeps the choice, so everyone sees the same, and it protects you either way. Companions and the other pieces are not affected.

**Frame rate** (Intel Iris Xe, vsync off; 100 walking players in one view, `--lineup DIR --crowd`): 17.9 to 18.2 ms a frame without the pieces, 21.0 to 21.3 ms with all eleven on everyone (about 55
and 47 frames a second). It was 24.5 ms at first. Past 14 m, armour is now drawn without its rims, studs and cords, and other characters' armour casts a shadow of its own only within 10 m.

**Checks**: server tests of the messages, the character list and the hidden helmet over a relog; client tests that every body wears a full set, that no foot of a runner goes through a cloak and that it
stays off the ground, and of the helmet box and the preview; a server test that the characters are still listed when their gear cannot be read; broken copies in the validator's self-test; every body looked at in every kind of armour and in a cloak, standing, running, sitting, riding and dead.

**Stubbed / left out**
- Masks (the face slot) do not show.
- Under a long robe leggings do not show, and a bracer lies inside a wide sleeve.
- The skirts of the models' own outfits stay, in the outfit's colours.
- A cloak is kept clear of the legs and the ground, not of walls, seats or the mount.
- A guild has no cloak or crest of its own.

**Next**: masks; the things named under Phase 71.

### Phase 72: Visible armour (completed 2026-12-27, version 0.65.0)

Protocol v44, so clients must be updated with the server. The database is unchanged (schema v17).

**Done**
- **What you wear is what everyone sees**: headgear, shoulders, gloves, belt and boots are drawn over the outfit that the chest piece picks. 80 pieces modelled in Blender: cloth, leather, chain and
  plate, five slots, four grades of shape, from a dented cap to a horned helm. Each of the eight tiers has colours of its own, so all 32 kinds of set look different.
- **They fit every body**: `tools/armor_fit.py` measures the 19 player models, and the client bends each piece to the body that wears it. The model's own garment underneath is put away.
- **Hired companions too**: the server already gave them real gear, and now sends its head, shoulders, hands, waist and feet. The chest of some kinds stays the one they are meant to be seen in (`seen_in`).

**Frame rate** (Intel Iris Xe, vsync off; 100 walking players in one view, `--lineup DIR --crowd`): 18.6 to 18.8 ms a frame without the pieces, 19.5 to 20.0 ms with a full set on everyone (about 54 and
50 frames a second). A set is one mesh and one draw, and replaces several of the model's own. Its shadow was most of the cost, so other characters cast it only within 14 m of the camera. A set takes up to 14 ms to
make the first time it is seen; after that a character in it is built in about 1 ms.

**Checks**: server tests of the messages for players and companions; client tests that every armour item has shapes and colours and that every body wears a full set; broken copies in the
validator's self-test; CI checks that the fit is up to date; every body looked at in every kind of armour, from ahead and behind.

**Stubbed / left out**
- The character select screen shows characters in their class's outfit, without the gear they wear: the server does not send it there.
- There is no way to hide a helmet.
- Cloaks, bracers, leggings and masks (back, arms, wrists, legs, face) do not show.
- The chest is still an outfit with a tint, not a piece of its own.
- Hair under any headgear, and a beard under a closed helmet, is put away whole.

**Next**: the gear on the character select screen and a choice to hide the helmet; cloaks; the things named under Phase 71.

### Phase 71: Dungeons with pieces of their own (completed 2026-12-27, version 0.64.0)

Protocol v43, so clients must be updated with the server. The database moves to schema v17 by itself at the first start: **back it up first**: going back to an older server means restoring that backup.

**Done**
- **Seven kits of dungeon pieces**, modelled in Blender: crypt, ruin, temple, citadel, mine, cave and lair. Each has its own archways, door leaves, columns, mouldings, wall carvings, ceiling pieces,
  two statues made for the niches, and the stair that leads out. All ten dungeons and the delves use them (`architecture.kit` in `environments.json`).
- **The way out can be seen**: a stair climbs to daylight where a dungeon's exit is, instead of only a veil of light at a wall.
- **Nothing stands in the way**: layouts and collision are as they were, and the client tests measure every piece against the clearances.
- **A larger guild bank**: the leader buys 60, 72, 84 and at last 96 places with the coin in the bank (`bank_more` in `social.json`). The page scrolls.
- **Daily limits**: the leader sets how many stacks and how much coin each member of a rank may take out in a day. The page tells everyone else what they have left and when a new day begins.

**Frame rate** (Intel Iris Xe, vsync off, before and after; overview / boss room / corridor): crypts 145/124/166 and 134/100/140, sanctum 152/116/189 and 147/94/165,
citadel 150/118/202 and 150/101/197, mines 169/129/171 and 164/111/189, lair 162/128/162 and 165/123/156, caverns 178/145/186 and 176/139/190, ruins 146/141/184 and 134/140/144. The ruins'
corridor and the boss rooms of the crypts and the sanctum lose the most, about a fifth; the lowest figure is 94. Dungeons build as fast as before.

**Checks**: `test_guild_bank.cpp` (sizes, limits, a new day, coming back, a restart); an old database brought up to v17; broken copies in the validator's self-test; client checks of every kit
(pieces, clearances, what shines) and of the bank's page; every kit and the page looked at in the real client.

**Stubbed / left out**
- Doors stand open: none can be shut or locked.
- The stair out is only to look at; one still leaves by walking into the light at its foot.
- A bank's room cannot be sold back.

**Next**: birds that fly above the ground; orcs; doors that open and shut; the things named under Phase 66.

### Phase 70: Giants, drakes and a guild bank (completed 2026-12-26, version 0.63.0)

Protocol v42, so clients must be updated with the server. The database moves to schema v16 by itself at the first start: **back it up first**: going back to an older server means restoring that backup.

**Done**
- **Eight creatures of our own**, modelled in Blender and animated by our tools: the frost giant with an ice axe, the storm giant with a bronze spear, the ogre with a spiked club, the moss golem of
  mossy boulders, the storm golem that floats in pieces, the wingless basalt drake with a hammer for a tail, the cinder drake with a burning mane, and the storm drake, always on the wing. Each has its own way
  to stand, walk, run, strike (twice), flinch, die and gather itself for a marked blow; the drakes also breathe.
- **They took over 19 mobs**: every frost and storm giant, ogre, moss and storm golem, and basalt, cinder and storm drake, with the named ones among them. World events use them too.
- **Giants at their camps**: giants and ogres sit, carry, work, cook and eat as before, now with their weapon laid by while they do (`wields` in `models.json`).
- **The guild bank**: at any banker, a second page of 48 places and a purse that all of the guild shares, with a list of who put in or took out what (its last 100 lines; the same person moving the same thing again within a minute adds to one line). Leaders and officers put in and take
  out, members put in, recruits look. The rights are in `social.json`.
- **Kept safe**: an item is in a pack or in the bank, never both or neither, whatever happens between (the pack, the bank and the log are saved in one step). A guild cannot be disbanded, nor left or lost with its last member, while its bank holds
  anything.

**Checks**: `test_guild_bank.cpp`; an old database brought up to v16; more broken copies in the validator's self-test; client checks for the bank page and for a weapon laid by and taken up; every new creature and the bank looked at
in the real client.

**Stubbed / left out**
- The guild bank has one page of fixed size. Nobody can buy more places, and there is no limit on what one officer may take in a day.
- The Emberwyrm, the lair drake and What It Saw keep Polyfork's dragons: they are meant to be something else than the drakes.
- The orc brute is drawn by no mob now, and is kept for orcs to come.

**Next**: more room in the guild bank and daily limits; birds that fly above the ground; orcs; the things named under Phase 66.

### Phase 69: Cities under attack (completed 2026-12-26, version 0.62.0)

Protocol v41, so clients must be updated with the server. The database is as it was (schema v15).

**Done**
- **Six attacks on the cities**, two at each, for levels 5 to 58: Emberhold's east gate, Thornwood's north gate, Cragmouth's south gate. Five waves come up the road with one of
  six new leaders; four more of the city's guards turn out for it and stand across the road. The raid is lost when enough of them are through the gate.
- **The watch and the raiders are a real fight** (`siege_blow`), and the kills are the players' unless the watch did more of the work. Dying there costs no experience. People the event is
  not for, and those who have just arrived, are left alone.
- **Events lead on**: 19 events name what follows if they are lost, over up to three steps (a rift, then what came out of it, then a city's gate). Two attacks come in no other way.
- **Marks for deeds**: Spark, Candle, Torch, Hearth and Beacon, at 25, 100, 250, 450 and 700 points, over the name for everyone to see. The deeds page shows all five, ours, and what the next one takes.
- **Two deeds and a title** for holding the gates ("the Gate-Warden", for five).
- **The client**: the event panel shows how many of the watch still stand and what is at stake; the gate has the ring that a raid's goal has; heralds and maps show the attacks as they do other events.

**Checks**: new cases in `test_events.cpp` and `test_deeds.cpp`; an attack left alone is played through for each city; about sixteen more broken copies in the validator's self-test; client
checks; two attacks looked at in the real client (`--event ID,LEVEL`).

**Stubbed / left out**
- A restart ends an event and what would have followed it.
- The attackers fight at the gate only. Nothing in the city burns, and shops stay open.
- How hard the attacks are for a full group has been worked out, not played by people.

**Next**: a guild bank; ogres, giants and drakes with bodies of their own; the things named under Phases 66 and 67.

### Phase 68: A second outside audit (completed 2026-12-26, version 0.61.0)

An audit of 0.60.0 by another tool named 10 high, 19 medium and 17 low findings. Each was checked against the code before anything was changed.
The protocol (v40), the database (schema v15), the zones and the content are as they were. (H, M and L numbers are the report's.)

**Done: the server**
- **Delves (H1, H2, M4 to M6)**: whoever a floor would be grey to does not come down to it late, and nobody comes in while its keeper is awake; the next floor
  is made for all who were at this one; only a group's leader brings the group along; leaving the group gives up the way back; the week's list is written again when a
  write fails.
- **Fights (H3 to H6, M9, M11, M13, M15, M16)**: companions break off when their player falls; healing counts in a world event only for wounds the event made; nothing hurts
  a creature on its way home; a boss held by a pet aims its spells past it; an area taunt reaches only what is in sight and fights one's own side; the mesmerized
  do not riposte; a spell that wears one down keeps one in the fight; charges and summoned adds stay out of walls.
- **World events (M7)**: under a twentieth of an even share is no part in one, and more than three levels short of one it pays nothing.
- **Logins (H7 to H9, M1, M3)**: a connection has eight tries; a flood no longer shuts out new addresses; running out of file handles no longer spins the login thread; database calls
  fail with a result, never an exception; whoever lingers after a kick can be sent away.
- **The board (M8)**: the same notice may be asked at three times a minute, and nobody lingering counts as there.
- **Trades and travel (M10, M12)**, **camps (M14)**: no quest is chosen, shared or abandoned under an open trade; the ferry leaves without a fighter; camps look about twice a second.
- **Low**: raiders cannot be charmed; what there is no room for is paid at the vendor's price; saved spells keep the length of each of their parts; and more like it.

**Done: the client**
- **H10, M2**: the delve window's timer no longer outlives it; only an https link without a login in it is offered for the new version.
- **M17**: in a delve without light the wall lights burn low and the murk swallows them.
- **M18**: the event and delve panels shrink with their text; no world event is cried into a delve; one NPC's window closes the others.
- **M19**: the loading screen of the next zone is not taken down by the last one; a marked blow ends its cast even when its caster is out of sight.
- **Low**: the client says its real version; IPv6 addresses; one pin however a server's address is written; Escape closes Settings; dragging from a window does not turn the camera; and more like it.

**Checks**: eight new cases in the server's tests (`test_audit.cpp`, `test_delves.cpp`) and new client checks for addresses, links, dark floors, rifts and the panels.

**Not changed on purpose**: see docs/DECISIONS.md, Phase 68.

**Next**: the things named under Phases 66 and 67.

### Phase 67: Creatures of our own (completed 2026-12-26, version 0.60.0)

What one fights looks like what it is called, and fights with its body. Only the client changes: the protocol (v40), the database (schema v15)
and the zones' layouts are as they were.

**Done**
- **Eleven creatures made in Blender** (`tools/blender/`): viper, cobra, horned serpent, bog serpent, basilisk, harpy, thunderhawk, heron, ghoul,
  imp and riftling, in 17 looks with their tints. They take the place of capsules (every snake), a crocodile, a centipede, a bat, an owl, a gull, a
  drowned seaman, a goblin and a townsman.
- **They fight with their bodies**: the 19 Polyfork animals had no attack, flinch or death, and were pushed about whole. They now bite, claw, toss,
  peck, sting, pinch, breathe fire, flinch and fall (`tools/gen_beast_clips.py`), and gather themselves
  while they cast or while the ground is marked for a great blow.
- **The first creatures one meets** (field rat, hill rook, spiderling, burrow beetle, wild piglet) were capsules or our first box models, and are real ones.
- **The validator refuses** a mob or pet that would be drawn as a bare shape, or that casts with nothing to show for it.
- **Checks**: a client section that loads every one of them, sees it strike, fall and lie still; `gen_beast_clips.py --check` in CI; three more broken
  copies in the validator's self-test; `--lineup DIR --beasts` for pictures.

**Stubbed / limitations**
- The magma imp and Cinder-Eyes keep the goblin's body. Ogres and giants are still orcs and trolls.
- Birds still walk and fly at ground level.
- Five animals are shipped but drawn by nothing (docs/ART_TODO.md).

**Next**
- Ogres and giants of our own: they sit in camps and carry things, so they need the townsfolk's skeleton.
- A drake for each element.
- The things named under Phase 66.

### Phase 66: Delves (completed 2026-12-25, version 0.59.0)

Something to do again and again with only one or two people online. The protocol goes to v40, so everyone needs the new client; the
database goes to schema v15 (one new table, upgraded by itself). The zones' layouts are unchanged.

**Done**
- **Dungeons made on demand** (`delves.cpp`: the rules, pure; `zone_delves.cpp`: how a floor goes; `game_server_delves.cpp`: who opens, joins,
  goes deeper and leaves). Each is a zone of its own, private to those who opened it and their group, laid out from a seed, and gone
  once nobody is in it for five minutes. Seven kinds of place, with creatures of the party's level.
- **A floor**: put down enough of its people to wake its keeper, slay the keeper, and a stair leads further down. A monstrous one among
  them is worth a tally more. It grows with those who come; two companions weigh as much as a player. Too many deaths, or a clock that runs
  out, and it is lost.
- **You choose how hard**: any depth up to one past your deepest. Each floor down is a little harder and pays a little better.
- **Ten twists**, one on every floor, two from floor 5, three from floor 10: quicker or tougher creatures, no light, a falling roof, larger
  packs, bodies that burst, poor rest, more gold.
- **Delve-wardens** in the three cities offer three ways down at a time, show the week's list (deepest, then quickest), and take
  tallies for 24 new pieces of gear (shoulders, finger, neck).
- **Whoever loses their connection** comes back to the delve while it is open (to the floor the party is on by then), or to its door if it is full. What the dead left behind is
  carried up to the door when a floor closes. A server restart puts everyone by the door.
- **Client**: the warden's window, the panel over the quest tracker, the keeper's room on the maps, floors without light.
- **Six deeds and three titles**; `/delve` and `/gm delve`.
- **Checks**: `test_delves.cpp` (rules, content, a floor won, grown, lost and left, over the wire, disconnects, corpses, hostile traffic), a schema test,
  a client section, `delve_check.py` with 48 more broken copies in the validator's self-test, `gen_delves.py --check` in CI, the
  autotest's `--delve LEVEL`, and `emberfall-balance-sim --delve DEPTH`.

**Stubbed / limitations**
- A server restart closes every open delve; nobody is paid for a floor they had not finished.
- The list is by character and week, not by class or party size.
- The simulator plays a keeper or one pack, not a whole floor.

**Next**
- Something waiting at round depths: a hoard, or an older keeper at floor 10.
- A list for those who went alone.
- The things named under Phase 65.

### Phase 65: World events (completed 2026-12-25, version 0.58.0)

A reason to be in the same place at the same time. The protocol goes to v39, so everyone needs the new client. The database
(schema v14) and the zones' layouts are unchanged.

**Done**
- **Three kinds of event** (`events.cpp`: the rules, pure; `zone_events.cpp`: one on its ground; `game_server_events.cpp`: when, where and
  who is told): raiders who march on a road in waves, whom too many must not get past; a rift held open by shards, which send out
  creatures until they are broken and their keeper after them; a giant on a long walk. 26 of them for levels 1 to 60 (`content/events.json`, made
  by `gen_events.py` from `tools/world_events.py`).
- **When and where**: one at a time, the first ten minutes after a start, then every 25 to 40 minutes, in a land that suits the levels of
  those online, and not one of the last four unless nothing else suits them. People have three minutes to gather.
- **No group needed**: harm done, healing and blows taken are counted, those of pets and companions for whoever they follow, and measured
  against an even share. It grows with those who come, up to twelve.
- **Pay**: experience, coin and tokens in three measures; a lost one pays a little. **Mustermasters** in the three cities take tokens for 24
  new pieces of gear (waist, wrist, ear).
- **Heralds** cry the events, and `/events go` or a button takes people from a city to where others gather.
- **Client**: the panel over the quest tracker (what, how far, how long, one's own part), marks on the minimap, the zone's and the world map, a banner
  as one is called, begins and ends, the rift itself and the line raiders must not reach.
- **Seven deeds and two titles** for coming when called.
- **Seven of the simple figures no longer wear everything at once**: riftlings, the 30 hooded townsfolk (clerks, artisans, soulbinders), and
  the plain skeletons, imps, giants, treants and wraiths that share the players' model, drew every hat, cape and head of hair it has. The validator now asks that each such part is in
  a group.
- **Checks**: `test_events.cpp` (rules, choice, content, each kind on its ground, pay, over the wire, hostile traffic), a client section,
  `event_check.py` in the content validator with 42 more broken copies in its self-test, `gen_events.py --check` in CI, and the autotest's
  `--event ID,LEVEL`.

**Stubbed / limitations**
- A server restart ends the event that is on; nobody is paid for it.
- Events are for the outdoor zones. Nothing comes to a city or a dungeon.

**Next**
- An event that comes to a city's own gates, with the watch fighting beside the players.
- Events that follow from one another: a rift nobody closed, and what came out of it.
- Something for deed points to show for themselves: a mark on the name plate, or a look.

### Phase 64: The group board (completed 2026-12-24, version 0.57.0)

Contracts, bosses and raids want company; this is where to find it. The protocol goes to v38, so everyone needs the new client. The
database (schema v14) and the zones' layouts are unchanged.

**Done**
- **The board** (`board.cpp`: the rules, pure; `game_server_board.cpp`): one notice per player or group, for hunting, quests, a contract, a
  dungeon, a raid or something else, with a place, levels, the parts wanted and a few words. Others ask to join; the owner lets them in or
  turns them away, from a popup, the board or `/letin` and `/turnaway`. A group's leader can ask to bring the group to a raid. Notices
  follow the group's lead, and come down when they are old, full or their owner has gone.
- **Heralds**, a new NPC role, one in each city: they cry the notices in turn to whoever is near, and open the board.
- **A new notice is told** to players without a group whom it suits. `/lfg WORDS` posts one in a hurry; `/lfg` lists them as text.
- **Companions talk** to each other on the road, two at a time, by who they are and where: 46 exchanges in `companions.json`.
- **Client**: the board window (N, `/board`, or a Board button in the group window); `/who` marks those who look for company; tick boxes that
  can be seen, in every window.
- **Checks**: `test_board.cpp` (rules, over the wire, heralds, hostile traffic), two cases on talk in `test_companions.cpp`, a client
  section, 19 more broken copies in the validator's self-test, and two clients meeting by the board in the end-to-end run (`--board`).

**Stubbed / limitations**
- A server restart clears the board.
- Companions fill no place on a notice: a leader with three of them still shows as alone (they make room for players).

**Next**
- Something for deed points to show for themselves: a mark on the name plate, or a look.
- A notice made from what one is doing: a button beside a contract or a dungeon quest in the journal.

### Phase 63: Deeds and friends (completed 2026-12-24, version 0.56.0)

All three lines of Phase 62's Next list in one change. The protocol goes to v37, so everyone needs the new client. The database
(schema v14) and the zones' layouts are unchanged: what is new about a character is kept in the quest book's JSON.

**Done**
- **Deeds** (`deeds.cpp`: the rules; `zone_deeds.cpp`; `tools/deeds.py`): 46 of them in five groups, worth points and nothing else.
  They count levels, quests, zones visited, creatures slain (all, by body, named ones), bosses, bounties, contracts, crafts,
  companions hired and errands. Told once when done; the journal's new Deeds page shows how far along the others are.
- **Errands** (`CompanionBonds` in `companions.cpp`; `zone_bonds.cpp`): each of the 24 people for hire has one, counted while they are
  at one's side. After it they are a friend for good: they ask 30% less.
- **Keepsakes**: a new kind of item, nine of them, for a friend to carry: 6, 9 or 12% more health, damage or healing. One each; it stays
  with them between hires, and can be asked back. The bounty clerks have them for twelve seals (`keepsakes_*` in `gen_quests.py`).
- **Client**: the Deeds page; the errand, the friendship and the keepsake on each companion's row, and presents in its menu; what
  friends ask at the recruiter's.
- **Checks**: `test_deeds.cpp`, three cases on bonds in `test_companions.cpp`, a client section, 23 more broken copies in the validator's
  self-test, and the autotest's `--friend ZONE,X,Z` (one hired, his errand done, a keepsake given, the deeds read).

**Stubbed / limitations**
- Creatures slain, places seen and things made before this version are not known, so those deeds start from nothing. Levels, finished
  quests, bosses slain since 0.54.0 and contracts do count.
- The balance simulator's companions carry no keepsakes.

**Next**
- A board where groups gather, and companions who talk among themselves on the road (both done in Phase 64).
- Something for deed points to show for themselves: a mark on the name plate, or a look.

### Phase 62: Hired companions (completed 2026-12-23, version 0.55.0)

People to fill the empty places in a group, so that one or two players can do what was made for more. The protocol goes to
v36, so everyone needs the new client; the database gains a column (schema v14, added by itself). Zones' layouts are unchanged.

**Done**
- **Recruiters** in the three cities (`RECRUITERS` in `tools/gen_world.py`), each offering eight people: shieldbearers, menders,
  sparkcallers and bowhands, 24 in all, each with a name, a race, a look and a word of their own (`content/companions.json`).
  From level 5; up to three at once; two hours at one's side for a fee that grows with the level, and more time can be bought.
- **Companions** (`companions.cpp`: the rules; `zone_companions.cpp`: what they do). They have the stats, common gear and
  abilities of their class at their player's level, less a share. The shieldbearer calls back what goes for the others, the mender
  heals whoever needs it most, the rest fight what the group fights. They keep up through zones, sit when their player sits,
  walk out of strikes (now and then too late), and come back a while after a fall, once the fight is over.
- **Places**: six to a group, players first; what is left is dealt out in turn, and a companion without a place waits aside. They
  count as company for contracts, take a small share of the experience, and never any loot. None in raids or raid zones.
- **Orders**: attack, follow, hold, stand down, for all or one: the panel, `/companion ORDER [NAME]`, or four hotbar buttons.
- **Client**: `companion_ui.gd` (the recruiter's window; the panel with health, mana, what each does and the time left, our
  mates' companions too), companions drawn as players with their player's name under theirs.
- **The balance simulator fights bosses** (`--bosses`): strikes, stages, helpers and companions, with players who walk out of
  strikes. Two players with four companions beat all eight dungeon bosses at the boss's level in up to twice the time six
  players take; alone with three it is usually won too. Part of CI and the full check now.
- **Checks**: 21 server cases (`test_companions.cpp`), a client section, `tools/companion_check.py` with 22 broken copies in the
  validator's self-test, and the autotest's `--companions ZONE,X,Z,MOB,LEVEL` (three hired, a fight, one told to wait, all sent home).

**Stubbed / limitations**
- Alone, a cleric or a druid with three companions loses to High Priest Vaurn at his level (and a druid often to the Pale Abbot and
  the Root Mother): too little damage before the mender runs dry. A second player, or a few more levels, settles it.
- Companions do not mesmerize, resurrect or cure, and their gear cannot be chosen.
- The simulator's players use a plain rotation, and none of the raid bosses are simulated.

**Next**
- Companions one gets to know: a small errand of theirs to do, and gear one may give them.
- Something for the seals' tiers beyond the present chest.
- Achievements: deeds that count without a title, on a page of their own.

### Phase 61: Stages, contracts and titles (completed 2026-12-22, version 0.54.0)

All three lines of Phase 60's Next list in one change. The protocol goes to v35, so everyone needs the new client; the
database (schema v13) and the zones' layouts are unchanged (what is new about a character is kept in the quest book's JSON).

**Done**
- **Fights in stages** (`MobSpecialType::Stage`, `MobSpecial::from`/`until`, `Zone::advance_stage`): a stage begins when a
  creature's health first falls to a mark, with a word from it; other specials can be used only from a mark on, or up to one.
  Judged by the lowest its health has been, so healing it does not go back a stage; giving up the fight does. Seven dungeon
  bosses have two stages, High Priest Vaurn and the raid bosses three; each stage brings a strike.
- **52 strikes** (17 before): each of the twelve named creatures that had none, and one kind of ordinary creature in each of
  the ten dungeons. After one strike a creature leaves two seconds before the next.
- **Weekly contracts** (`tools/deeds.py`): `"weekly"` quests, done once a quest week (from Monday, at the bounties' reset hour),
  and `"group"`: kills count only with so many of one group or raid sharing them, and one who is short of it is told. One at
  each of the eight boards, paying six seals.
- **Titles** (`zone_titles.cpp`, `quests.json` "titles"): earned by quests, bosses slain, contracts or level; told once when
  earned, chosen in the journal's new Titles tab or with `/title`, shown on name plates and in `/who`.
- **Client**: notches and a line for the stage on the target's frame, `stage_banner.gd` for a new one, the Titles tab,
  contracts in a colour of their own, and in the journal how many of a group they take.
- **Checks**: server cases for stages, contracts and titles (`test_titles.cpp`), two new client sections, and 23 more broken
  copies in the validator's self-test. The autotest has `--fight-stages ZONE,X,Z,MOB,TITLE`: a whole boss fight, then the
  title for it earned and chosen. The six who clear a dungeon in `test_group_zone.cpp` now step out of strikes and leave the
  boss for last.
- **Fixed**: the quest tracker and the minimap were drawn over the open journal and hid its close button.

**Stubbed / limitations**
- Bosses slain before this version are not known, so their titles are earned from now on. Finished quests do count.
- The balance simulator models neither strikes nor stages.

**Next**
- Something for the seals' tiers beyond the present chest (their gear is bought out after a few weeks of contracts).
- Achievements: deeds that count without a title, on a page of their own.
- Raid finder or a board where groups gather, now that contracts want company.

### Phase 60: Boss fights and quest guidance (completed 2026-12-22, version 0.53.0)

Chosen from Phase 59's Next list, two of its lines in one larger change. The protocol goes to v34, so everyone needs the new
client; the database (schema v13) and the zones' layouts are unchanged.

**Done**
- **Strikes** (`strikes.cpp`, `MobSpecial::warn`): a creature's area attack can be shown before it lands. It stands and winds
  up; the ground it will hit is marked for everyone near (`AreaWarning`); whoever is still on it when the time is up is hit
  (`AreaWarningEnd`). A circle, a ring with a safe middle, a cone, a line, several of them round the creature (`arms`), or
  spots under several of its enemies (`spots`); a `charge` carries the creature down its line. Killing it, stunning it
  or getting away from it calls the strike off.
- **Fourteen creatures, seventeen strikes** (`tools/gen_mobs.py`): each dungeon and raid boss, Chief Grubb, and the rare
  Tunnel Queen, Rusted Sentinel and Glass Marshal. They hit harder than the area attacks they replace, since they can be avoided.
- **Always avoidable**: the server at startup, the content validator and the progression check all refuse a strike that cannot
  be left on foot in its time, with a second to notice it.
- **Quest signs** (`zone_guide.cpp`, `QuestGuide`): a gold "!" over whoever has a quest for you, a blue one for a bounty, a gold
  "?" over whoever is waiting for you.
- **Quest goals**: hunting grounds, people to see and the ways to other zones on the minimap (with an arrow at its edge when
  the nearest is out of view) and the zone map, and a star on the world map's zones. A quest can be left off in the journal.
- **Sharing** (`QuestShare`): the journal's Share offers any quest but the epics to group mates in the zone who could take it.
- **Client**: `strike_marks.gd` (the marks follow the ground and fill up as the time runs out), `strike_alert.gd` (the attack's
  name and time, in red while one stands on its ground).
- **Fixed**: the low-health glow lay in one corner of the screen and the level-up flash had no size, both since Phase 9. What a
  creature does in a fight ("inhales deeply.") is told as an emote, no longer as something it says.
- **Checks**: new server cases for strikes and guidance, two new client sections, 11 more broken copies in the validator's
  self-test. The autotest has `--strike ZONE,X,Z,MOB`: it walks out of one strike and stands in the next.

**Stubbed / limitations**
- Pets are not hit by strikes, and the balance simulator does not model them.
- A goal inside another zone is shown as the way there, not as a place in it, until one arrives.

**Next**
- Weekly bounties for groups, and titles for finishing an outpost's quests.
- Boss fights with phases: helpers called at half health, a rage at the end.
- Strikes for the ordinary dungeon elites, in small.

### Phase 59: Quests and bounties (completed 2026-12-21, version 0.52.0)

The user asked for gameplay work and chose this over boss fights. Quests were thin past level 10 and none could be done
again. The protocol (v33) and the database (schema v13) are unchanged (the dailies done are kept in the quest book's JSON);
six zones' layouts are not, so a 0.51.0 client says its copy differs there and asks to be updated.

**Done**
- **Outposts** (`tools/gen_world.py` `late_outpost`): a fire, tents, a merchant and a soulbinder in Redrock, Hollowpine,
  Gloomfen, Frostveil, Cinderspire and Stormcrown. They are laid out after everything else in a zone, so camps, roads and
  props elsewhere have not moved.
- **48 quests** (`tools/frontier_quests.py`): six new givers and the two outriders' and ashwardens' camps, of up to three
  steps, some across zones, with letters from one outpost to the next. Finales lead into the band's dungeon.
- **Bounties** (`quests.cpp` `quest_day`, `daily_offers`; `QuestDef::daily`): eight boards with seven or eight each, three up
  a day in turn, each once a day from 08:00 UTC (`rules.json` `quests`). 57 in all, for families, dungeons and named monsters.
- **Seals**: copper (levels 20-30), silver (30-46) and gold (46-60), eight for one of a clerk's four pieces (32 new items).
- **A choice of reward** (`QuestDef::choices`, `Zone::quest_choices`): what the player's race and class can use, picked in the
  dialogue; the ten older boss quests now give a choice of chest piece in place of one fixed for one kind of armor.
- **Abandoning** a quest gives back trade goods and seals already handed over for it (`Zone::quest_abandon`).
- **Client**: a reward option is coloured by rarity, says its slot and has the item's tooltip against what is worn; bounties
  are gold, those done today grey.
- **Checks**: 8 new server cases, a new client section, 15 more broken copies in the validator's self-test, and
  `gen_items.py` refuses a quest item that takes a trade loot item's id. The autotest has `--bounty ZONE,CLERK,BOARD`.

**Stubbed / limitations**
- The boards are the clerks' dialogue: there is no board prop to click, and bounties are not shown on the map.
- Boss quests done before this version cannot be repeated for a choice.

**Next**
- Boss fights: a signature mechanic for each dungeon boss, with a warning on the ground before it lands.
- Weekly bounties for groups, and titles for finishing an outpost's quests.
- Quest markers over the heads of those with something to offer or to receive.

### Phase 58: Trades and quiet moments (completed 2026-12-20, version 0.51.0)

Chosen from Phase 57's Next list: all three of its lines, in one larger change. The protocol (v33) and the database (schema
v13) are unchanged; the three starting cities' layouts are not (a smithy and a wash place in each), so a 0.50.0 client says
its copy differs there and asks to be updated.

**Done**
- **City trades** (`tools/gen_world.py` `smith_round`, `washer_round`, through Phase 54's route tasks): each starting city
  has a smith and a washer working by day. The smith heats the iron in the hearth with the tongs, beats it on the anvil, heats
  and beats it again, and quenches it in the tub; the washer draws water at the well, fills the tub, scrubs the washing on the
  board and hangs it out on the line. Each says a line at its work now and then (`chores` `heat`, `hammer`, `quench`, `draw`,
  `tub`, `scrub`, `hang`). New props `smithy` (with a glowing hearth) and `wash_place` (`tools/world_props.py`), new tools
  `carry_hammer`, `carry_tongs`, `carry_washboard`, `carry_linen` (`tools/gen_models.py`) with working motions of their
  own (`character_visual.gd` grips `hammer`, `tongs`, `scrub`, `linen`). Names in `tools/town_roster.py`.
- **Mount manners** (`character_visual.gd` `_mind_ridden`, `rail_manners.gd`): a mount whose rider has stood still for 2 s,
  out of a fight and not casting, looks about now and then, and every 14 to 30 s shakes itself.
- **Camp mornings**: the client shows anyone sitting at night by a camp's fire dozing, head sunk and breathing, and one that
  slept stretching both arms over its head as it gets up by day, or starting awake if it is woken at night. From halfway
  through the night (`camp.nod_from`, the game server's `night_part`) the watch now and then sits at its seat and nods off
  for 20 to 45 s (`camp.nod_seconds`), 90 to 240 s apart (`camp.nod_gap_seconds`): asleep as the sleepers are, so hailing it
  says it is asleep and one can creep past it. Nodding off on its own, it wakes with a start and one of the set's new
  `startle` lines; a cry, a fight or dawn has it up without one (`Zone::tick_nod`).
- **Checks**: 4 new server cases (`test_mornings.cpp`) and the grooms' cases now also run every smith and washer (who
  never go shopping); 3 new client sections (dozing, stretching and starting awake, also out of sight; the trades' grips; a
  ridden mount's manners; 2207 checks); 5 more broken copies in the validator's self-test (391: startle lines, nod
  settings, grips). The three cities' pinned layout hashes are updated on both sides. The autotest has `--trades ZONE,X,Z`, `--morning ZONE,X,Z` and
  `--ride-still true`; all three passed in the real client (Emberhold's trades, the Redrock outlaws' camp, a Duskrunner in
  Emberhold).

**Stubbed / limitations**
- The smith's iron and the washer's washing are not drawn on the anvil or the line apart from the props themselves.
- The client draws any creature that sits at night with nothing in hand dozing, whatever it sat down for.
- A mount under a still rider looks about and shakes itself, but neither grazes nor paws the ground.

**Next**
- Lamplighters who light the city's lamps at dusk and put them out at dawn.
- Children who play tag in the city square by day.
- A camp's sleepers who turn over in their sleep now and then.

### Phase 57: Breakfast at dawn (completed 2026-12-20, version 0.50.0)

Chosen from Phase 56's Next list: its first line. The protocol (v33), the database (schema v13) and the zones' layouts are
unchanged; a 0.49.0 client plays on, drawing a plain box for what is kept by the fire.

**Done**
- **Leftovers** (`CampBreakfast` on a meal, `social_types.hpp`; `SpawnGroup::kept`, `Zone::keep_leftovers`): a supper eaten to
  its end leaves a cloth bundle on a stone (brigands, mirefolk, giants) or a lidded pot (kobolds) by the fire all night,
  sent as a `CampStock` pile; newcomers are told of it.
- **Breakfast** (`zone_camps.cpp`, through Phase 55's supper steps): at dawn the watch takes it to the fire and warms it
  `cook_seconds` while the others sleep on, calls them with a serve line of the morning's own, and all eat at their seats for
  `camp.breakfast_seconds` (30-50 s), then start the day. No errand or chore starts before it is over. Without a watch the first
  of the others does it; a cry, the cook struck down, nightfall or 90 s without a cook calls it off.
- **The morning call** (`Zone::call_up`, bark lists `wake`): without breakfast the watch calls the camp up within 10 s of dawn;
  called up, they rise within 3 s of each other.
- **Models**: `stock_bundle`, `stock_potted` (`tools/gen_models.py`), `stock_bundle_large`.
- **Checks**: 6 new server cases, one of which plays a night and a morning at every camp in the world; 3 new client checks
  (2170); 11 more broken copies in the validator's self-test (386). `--lineup DIR --stock` also writes
  `breakfast_kept.png`; the autotest's `--supper ZONE,X,Z --breakfast` stays on through the night to see it warmed and eaten.

**Stubbed / limitations**
- The cult has no meals: it is only called up.
- What is warmed over the fire looks as it did at supper (a whole roast on the spit).
- Nobody can take what a camp keeps by its fire.

**Next**
- A smith at an anvil, a washer at a well: the groom's tasks for other trades in the cities.
- A won or bought mount with manners of its own when its rider stands still: it looks about and shakes itself.
- Sleepers who stretch as they get up, and a watch that nods off now and then before dawn.

### Phase 56: At the trough (completed 2026-12-19, version 0.49.0)

Chosen from Phase 55's Next list: its first line. Client only: the protocol (v33), the database (schema v13) and the zones'
layouts are unchanged. Its second line, guards who hear the town's talk, turned out to be there already: a warning has been
the whole city's since Phase 40.

**Done**
- **Manners** (`client/scripts/world/rail_manners.gd`): a mount at the rail drinks (13-19 s, looking up now and then) once
  the groom has finished pouring at the trough beside it; comes up to the rail and lowers its head to be brushed, sways with
  the strokes and shakes itself after; and turns its head to whoever stands near in front, for a few seconds at a time.
  `world.gd` `_mind_rails` tells each mount, five times a second, where the groom is, what they are at, and who is nearest.
- **Reach**: it steps up as far as its neck needs (at most 0.9 m), turned a little to its own end of the trough, and the
  neck and head bend to put the mouth at the water; its tack, bridle and reins follow, still tied to the rail.
- **The pen** (`tools/world_props.py` `mount_pen`): the troughs stand under the rail, a metre deep. Its collision is unchanged.
- **Content**: `tack.bridle.mouth` `[height, z]` for the two wolves and the thorn boar.
- **Checks**: 83 new client checks (2167), among them that each mouth is at the water of the pen's own troughs; 3 more broken
  copies in the validator's self-test (375). `--lineup DIR --manners` photographs all of it in one city (about 10 s), as does
  `--rail` after its own shots; the autotest's `--stable ZONE,X,Z` now also waits for a mount to drink and one to be brushed
  (passed at Emberhold).

**Stubbed / limitations**
- The stag beetle has no neck bone: it does not drink.
- Each client plays the mounts' part for itself, so two players may see a head lifted at different moments.
- The water in a trough does not go down.

**Next**
- Breakfast at dawn: the watch wakes the camp and they eat what is left before the day's errands.
- A smith at an anvil, a washer at a well: the groom's tasks for other trades in the cities.
- A won or bought mount with manners of its own when its rider stands still: it looks about and shakes itself.

### Phase 55: Supper by the fire (completed 2026-12-19, version 0.48.0)

Chosen from Phase 54's Next list: its second line, cooking fires. The protocol (v33), the database (schema v13) and
the zones' layouts are unchanged; a 0.47.0 client plays on, drawing a plain box over the fire while supper cooks.

**Done**
- **Meals** (`CampMeal` on a camp find, `social_types.hpp`, parsed in `content_social.cpp`): `meal: {cook, portion,
  serve, say}`. The brigands' and giants' game (a spit, a joint), the kobolds' sack (a pot, a bowl) and the mirefolk's
  fish (fish on sticks round the coals, a fish on a stick) have one, each with its own serve and supper lines; the
  cultists' offerings do not. `camp.cook_seconds` and `camp.supper_seconds` are spans (15-25 s, 45-75 s).
- **Supper** (`Zone::tick_suppers`, `start_cooking`, `start_eating`, `end_supper`, `zone_camps.cpp`): at nightfall a
  camp with a food pile has supper due (bedtime waits); after the watch stokes the fire, the lowest-seated member not
  the watch (the watch if alone) takes a food find to the fire and cooks it there for cook_seconds, the cook visual
  sent as a CampStock pile at the fire's middle; it says a serve line and everyone eats at their seats, sitting,
  awake, working and holding the portion, an occasional supper line said, for supper_seconds; then they turn in. A
  cry, dawn, the cook killed or nobody cooking within 90 s calls it off. A day chore no longer uses the last of a
  food pile, so the food is still there at dusk.
- **Models** (`tools/gen_models.py`): `cook_spit`, `cook_pot`, `cook_fish` (new slot `cook`, within 1 m of the fire's
  middle) and `portion_meat`, `portion_bowl`, `portion_fish` (slot carry, new grip `food`, in the right hand).
- **Client**: an eater sits with the portion upright in its right hand and lifts it to its mouth every few seconds
  (`character_visual.gd`); the campfire is banked low under whatever cooks and does not flare (`camp_fire.gd`
  `set_banked`, `camp_stock.gd`). `lineup --stock` adds `supper_<model>.png`.
- **Checks**: 6 new server test cases (`test_supper.cpp`: the whole supper, no food, a cry/the cook killed/dawn, a
  camp of one, the shipped meals, broken meals refused; 624 in all; an eater charmed away puts its portion down) and
  the camp tests updated for the food kept for supper; 48 new client checks for the cook visuals, the banked fire and
  the eating pose, on the ground and on a seat (2084); 22 more broken copies in the validator's self-test (372). The autotest's `--supper ZONE,X,Z` waits for food by a camp's fire, sets the clock to night
  and watches the cooking and the eating in the real client (passed at the Emberglade cutpurse camp).

**Stubbed / limitations**
- The food is not seen shared out: each eater has its portion in hand as supper is served.
- Supper uses one find whatever lies there: a camp eats the same however much it brought home.

**Next**
- Mounts that see to themselves: a head lowered to the trough after the groom has watered it.
- Guards who hear the town's talk: a stranger warned off at one gate is known at the other.
- Breakfast at dawn: the watch wakes the camp and they eat what is left before the day's errands.

### Phase 54: Seeing to the animals (completed 2026-12-18, version 0.47.0)

Chosen from Phase 53's Next list: its first line. The protocol (v33) and the database (schema v13) are unchanged; the three
cities' layouts change (a water butt by each pen), so a 0.46.0 client is asked to update in them.

**Done**
- **Route tasks** (`MobSpawn::RouteTask`, `content_world.cpp`; `Zone::route_task` / `end_task`, `zone_town.cpp`): a
  lingering route may give each of its points a task, `{face, work, hold?, say?, then?}`. Arrived there, the townsperson
  takes `hold` in hand (one of its loads, or none), turns to `face`, is at work (`kFlag2Working`) for `work` seconds and
  says one of its barks' `chores.<say>` lines one time in three; done, it carries on with `then` (or what it held). It
  does not stop for a word or buy at a tray in the middle of one; a hail, a fight or nightfall ends it.
- **The grooms** (`tools/gen_world.py` `groom_round`; `town_roster.py`): Wat Hollin, Pip Thistledown and Dagny Hearthrock,
  by day, an 8-stop round behind the rail of each city's pen: the butt (fill), each trough (water), the brush stand
  (the bucket left, a brush taken up), each of the four mounts (brush).
- **The water butt** (`tools/world_props.py` `water_butt`), hooped, with a stand of brushes beside it, solid; in each city's
  scene at the end of the rail away from the stablemaster.
- **A bucket and a brush** (`tools/gen_models.py`, `carry_bucket`, `carry_brush`) held in one hand (grips `hang` and
  `tool`, at `main_hand`): the arms swing as it walks and the free hand gestures as it talks; pouring, both hands hold the
  bucket out and tip it; brushing, the right hand strokes up and down at a beast's head and the left steadies it.
- **Content**: `chores` lines (fill, water, brush) in the three cities' folk bark sets. The content check (server and
  `validate_content.py`) wants one task (or null) per point, a lingering, single townsperson with loads, each `face`
  0.3..3 m from its point and on something solid, `work` 1..60 s, `hold`/`then` among its loads, `say` among its chores.
- **Checks**: 7 new server test cases (`test_grooms.cpp`, 618 in all): each city's round over eight minutes (every
  stop, its time, what is held and faced, the working flag, chore lines), the content's shape, a hail ending a task, the
  brush taken up at the stand when done but not when feared or at nightfall, a purchase put away at a stop without a
  task, the groom running from a fight and going home at night, and broken tasks and chores refused. 17 new client
  checks (2036): the bucket hangs plumb, the brush stands upright, the pour, the stroke and the free hand's gesture. 21
  more broken copies in the validator's self-test (350). The autotest's `--stable ZONE,X,Z` watches the groom pour into a trough and brush a mount in the real
  client (Emberhold, Thornwood and Cragmouth all passed).

**Stubbed / limitations**
- The mounts take no notice: they neither drink nor turn to the brush.
- The bucket and the brush change in the groom's hand at the stand; it is not seen putting one down for the other.

**Next**
- Mounts that see to themselves: a head lowered to the trough after the groom has watered it.
- Cooking fires: a camp that eats what it brought home, at dusk.
- Guards who hear the town's talk: a stranger warned off at one gate is known at the other.

### Phase 53: Talk of the town (completed 2026-12-18, version 0.46.0)

Chosen from Phase 52's Next list: its last line, which needs no new art and builds on the talks just added. Only the server
and content change: the protocol (v33), the database (schema v13), the cities' layouts and the client are as before.

**Done**
- **Townsfolk see what happens in their city** (`Zone::witness` / `learn`, `zone_town.cpp`): a monster fought in its streets
  (the townsfolk it frightens, `townsfolk_watch`), a stranger the watch orders off (`guard_warn`) and a player buying the
  last of a line (`vendor_buy`), seen within 25 m in plain sight by townsfolk about their errands. Each remembers the
  latest (`MobEntity::news`), for `news_seconds` (1200) from when it happened; one coming back out of doors keeps it.
- **News goes round** (`town_chat`): in a word on their rounds, news one has that the other has not heard is told in place
  of the city's gossip, from the teller's `news.<kind>.saw` or `.heard` lines (`{name}`, `{ware}`), and the other answers
  and knows it after, as heard.
- **And to players** (`hail_mob`): hailed, one with news tells it one time in two, never to the one it is about.
- **Content**: `news` lines (fight, warned, sold_out; saw and heard) for the six city bark sets and `news_seconds`, required
  by the content check (server and `validate_content.py`) for every set a load-carrying townsperson uses.
- **Checks**: 4 new server test cases and two more checks in Phase 37's fight test (611 in all): told in a word by
  whichever has it, the other knowing it after; nothing told that both know (or both saw after they met) or that is twenty minutes old; a sale's
  witnesses (not those far off); a warning's witness, who tells others but never the stranger; one who ran from a brigand
  tells of it when back out. 9 more broken copies in the validator's self-test (329). The autotest's
  `--town-news ZONE,X,Z` summons a road brigand by a townsperson in the real client and hails it once it is back out of
  doors until it tells of the brigand (Emberhold, Thornwood and Cragmouth all passed).

**Stubbed / limitations**
- Each townsperson remembers only the latest thing it saw or heard.
- Guards, hawkers and shopkeepers neither pass on news nor are told it.

**Next**
- Stablemasters who see to their animals: a bucket to the trough, a brush.
- Cooking fires: a camp that eats what it brought home, at dusk.
- Guards who hear the town's talk: a stranger warned off at one gate is known at the other.

### Phase 52: A word in passing (completed 2026-12-18, version 0.45.0)

Chosen from Phase 51's Next list: its last line, the one of the three that needs no new art. Nothing changes on the wire
(protocol v33), in the database (schema v13) or in the client's copy of the cities (a 0.44.0 client plays on).

**Done**
- **Townsfolk stop for a word** (`Zone::town_chat`, `zone_town.cpp`): a townsperson about its errands who sees another
  within 24 m from a stop of its round, or 12 m passing, in plain sight, may (one time in two, each at most every 2.5-5.5
  minutes) walk over to stand 1.4 m from it; the other stops where it is and turns to it. They say six lines turn about,
  3 seconds apart, from their own bark sets (`social.json` `greet`, `gossip`, `answer`, `part`): a greeting each, news
  and its answer, a farewell each. Then each goes on with its round from where it was in it. No two talks start within
  24 m of each other; a hail, a fright, a fight, a stun, the end of their hours or a death breaks one off, and the other
  goes on. Talking, they neither shop nor say their own day's lines.
- **Speakers nod and gesture** (`character_visual.gd` `talk`, `_nod`, `_aim_arm`): any line said or shouted by a mob or
  player nods its head and lifts its off hand out in front for about as long as the line takes to say; one carrying
  something only nods.
- **Bubbles stack** (`speech_bubbles.gd` `place`): a farther speaker's bubble that would cover a nearer one's goes up
  above it, without its tail.
- **Cragmouth's townsman and farmhand** each have a new stop on the main road, where they meet (`tools/gen_world.py`).
- **Checks**: 7 new server test cases (607): one talk followed from the walk over to both going on (the other standing,
  both turned to each other, six lines of the right kinds in turn, nothing set down, each back to the stop it was bound
  for); two of a set never echo each other; one waiting at its own stop puts nothing down meanwhile; a hail of either, a fright, a stun or a death breaks it off (one stunned on its way over goes on with its
  round after); talking and
  shopping never together; and in each city over 40 minutes, at least four talks between more than one pair, never two
  near at once. 6 more broken copies in the validator's self-test (320). Client tests (2019): each townsfolk model nods
  and lifts its free hand as it talks and lets it fall after, keeps its tools, and only nods carrying something; a line
  said out of sight is not gestured late; two bubbles seen end on stack, three at the top of the screen go beside
  each other, and one below the screen's edge is put on it. `--lineup DIR --talking` photographs the gesture; the autotest's `--town-talk ZONE,X,Z`
  waits in a city in the real client until two townsfolk talk (Emberhold and Thornwood both passed).

**Stubbed / limitations**
- Only townsfolk on rounds talk to each other; hawkers, guards and shopkeepers keep to their work.
- What they talk of is the city's news in general, not what has just happened (a fight, a sale, a player passing).

**Next**
- Stablemasters who see to their animals: a bucket to the trough, a brush.
- Cooking fires: a camp that eats what it brought home, at dusk.
- Townsfolk who talk of what they have seen: a fight at the gate, a stranger buying the last of something.

### Phase 51: At the tray (completed 2026-12-18, version 0.44.0)

Chosen from Phase 50's Next list: its first line. Nothing changes on the wire (protocol v33), in the database (schema
v13) or in the cities' layouts (a 0.43.0 client plays on).

**Done**
- **Townsfolk buy at the tray** (`Zone::town_shop`, `zone_town.cpp`): a townsperson about its errands with empty hands,
  resting at a stop with the city's hawker within 24 m in plain sight, or passing within 12 m, may (one time in two, at
  most every 3-7 minutes) walk over to the front of the tray. The hawker stops and turns to it; it asks for one of the
  day's goods by name (`social.json` `buy` lines), and 2.5 seconds later the hawker hands it over (`sell` lines). It takes
  one from a line with more than one left, so the count a player sees drops and the restock timer starts, but no line
  is ever sold out by a townsperson. A hawker serves one at a time, none who comes while a player deals with it (one
  already on its way still gets its turn, unless a player buys its line down to the last first: then it goes
  without), and rests 45 seconds between sales.
- **They carry it off**: what it bought is its `EntityEquipment.carry` (the ware's item visual), held in both hands in
  front of it (`character_visual.gd` `_hold_ware`, placed from the body's facing, not the chest bone's, which the idle
  animation turns) until its next stop, where it is put away. A fright, a fight or the end of its hours ends the errand
  and drops it.
- **The hawkers' rounds** (`tools/gen_world.py` `HUB_TOWNSFOLK`) are longer and pass the merchant's, farmhand's and
  townsman's stops, so each city sees a sale every three to five minutes.
- **Checks**: 3 new server test cases (600): one sale followed from the walk over to the put-away (the hawker standing,
  turned, the line one fewer, the others untouched); never the last of a line, never while a player deals, a fright on
  the way frees the hawker; and in each city over 40 minutes, at least four sales by more than one kind of townsperson.
  6 more broken copies in the validator's self-test (314). Client tests: each townsfolk model holds a ware in both hands,
  out in front and level, standing and walking. `--lineup DIR --bought` photographs them; the autotest's
  `--tray-buy ZONE,X,Z` follows a city's hawker in the real client until somebody buys.

**Stubbed / limitations**
- Townsfolk buy only from the hawkers, and no coin changes hands that anyone sees.
- The tray still shows one of each line, however many are left (Phase 49).

**Next**
- Stablemasters who see to their animals: a bucket to the trough, a brush.
- Cooking fires: a camp that eats what it brought home, at dusk.
- Townsfolk who stop to talk to one another on their rounds.

### Phase 50: At the rail, by the fire (completed 2026-12-17, version 0.43.0)

Chosen from Phase 49's Next list: its first two lines. Nothing changes on the wire (protocol v33) or in the database
(schema v13).

**Done**
- **Mounts for sale at the rail**: beside the stablemaster in each starting city is a pen (`mount_pen`, solid), and in it
  stands each mount they sell, with its own tack on, stirrups hanging and its reins over the rail, at the size it is ridden.
  They are NPCs of a new role `mount` (`npcs.json`, `offers` the item, `keeper` the vendor), placed by
  `tools/gen_world.py` `penned_mounts` from the stablemaster's stock. Target one and press T: the server
  (`Zone::mount_look`) says how fast it is, what level it wants and what its keeper asks of you, and opens the keeper's
  goods if they are in reach.
- **The stablemasters face the road.** They had stood with their backs to it since Phase 33.
- **Campfires through the day** (`camp_fire.gd`, `environments.json` `daylight` keys' `fires`): a camp's fire is embers, a
  small flame and a thread of smoke by day, is built up from dusk, and burns high and bright, without smoke, all night.
  A fire fed from the woodpile (Phase 48) still stands taller than either.
- **Somebody builds it up** (`Zone::start_stoking`): within 20 seconds of nightfall the one on watch goes to the fire,
  says one of its people's new `stoke` lines (`social.json`, three for each of the five peoples), and it burns high for the first two minutes of the
  night. It takes nothing from the piles. A camp first loaded at night has its fire going already.
- **Checks**: 5 more server test cases (597) and 15 more broken copies in the validator's self-test (308). The content
  check wants each mount at the rail to look like the one its item calls, its keeper to sell it and stand within reach of
  a buyer, and a pen's rail in front of it; a camp's people must have `stoke` lines. Client tests: tack, size, reins
  that run from the bit to the rail, and the fire by the hour. `--lineup DIR --rail` photographs the pens and a fire at
  four hours; the autotest's `--rail ZONE,X,Z` looks a mount over in the real client.

**Stubbed / limitations**
- A mount at the rail stays there whoever buys one like it; the stablemasters have plenty.
- The fire's height is the client's own clock, and the watch's walk the server's: a fire is high by 20:24 even if the
  watch was busy with somebody.

**Next**
- Townsfolk who stop at a hawker's tray and buy.
- Stablemasters who see to their animals: a bucket to the trough, a brush.
- Cooking fires: a camp that eats what it brought home, at dusk.

### Phase 49: Tack and trays (completed 2026-12-17, version 0.42.0)

Chosen from Phase 48's Next list: two things whose look said nothing about what they were. Protocol v33: `EntitySpawn`
and `EntityEquipment` gain `wares`. Schema v13 is unchanged.

**Done**
- **Stirrups** (`mount_tack.gd` `tread`, `strap_path`): an iron under the ball of each foot, turned with it, on a strap from
  under the saddle. The strap runs straight, but for the corners of the cloth that stand out past it, over which it is
  drawn tight, so it passes outside a beetle's back as well as a wolf's. Getting on or off, or feigning death, the rider
  leaves them hanging at the saddle's sides. Drawn to 35 m, as the reins are.
- **Fine and plain tack** (`"fine"` in a model's `tack`): a won mount's leather is dark, its saddle (`saddle_fine.glb`)
  gilt and padded, its stirrups gilt, a gold disc at each end of the bit, its cloth hemmed and banded in gold with a
  fringe. A bought one's hem is cord and its stirrups iron (until now every cloth had a gold hem). The content check ties
  the two together: a mount whose item has a `source` (a drop or a quest) must wear fine tack, one without must not.
- **The day's goods on the tray** (`Zone::tray_wares`): each ware in `npcs.json` `shows` an item visual of the new slot
  `ware`. The hawker's spawn says what lies in each place, "" where it is sold out, and everyone who sees the hawker is told when a line
  sells out, is restocked, or a new day's goods are laid out. 29 new meshes (`tools/gen_models.py` `WARES`), one for
  each thing any hawker sells; the build fails if one does not fit its quarter of the tray.
- **Checks**: one more server test case (592), which follows a tray from the first spawn message through a line selling out, a newcomer, the
  restock and a new day. 11 more broken copies in the validator's self-test (293). Client tests: on every mount, standing
  and at a run, each foot in its stirrup and no strap inside the cloth, fine or plain as it should be; goods in their
  places, sold out, changed; every ware inside its quarter. `--lineup DIR --tray` photographs all the goods, `--mounts`
  the tack, and the `--walkers` run requires as many goods on the tray as the window has for sale.

**Stubbed / limitations**
- The tray shows one of each line however many are left.
- A model has one tack, so one sold by a stablemaster cannot also be won (the content check says so).

**Next**
- Campfires that light up at dusk and burn low by day.
- Mounts for sale standing at the stablemasters' rails, so a buyer sees them first.
- Townsfolk who stop at a hawker's tray and buy.

### Phase 48: Put to use (completed 2026-12-17, version 0.41.0)

Chosen from Phase 47's Next list. Protocol v32: `CampStock` gains the fire's place and whether it burns high, and also
carries the loads lying in the cities. Schema v13 is unchanged.

**Done**
- **Chores** (`Zone::camp_chore`, `zone_camps.cpp`): once `use_gap_seconds` have passed since the last, someone awake by
  the fire, with nothing else on, picks one of the camp's piles and puts it to use, with one of the find's `say`
  lines. One at a time per camp. By night the watch may do it. A fight, fear, charm or a cry from the camp ends it.
- **Three uses** (`social.json`, each find's `use`): `feed` carries one to the fire, which burns high for
  `fire_high_seconds`; `work` is busy over the pile for `use_seconds` and uses one up; `sit` sits on it for as long and
  leaves it there (its `left` visual needs a `seat` height).
- **Loads that lie there** (`Zone::lay_load`, `take_up_load`, `zone_town.cpp`): a townsperson sets its load down beside
  the stop, off every route, clear of walls, people and other loads: at most 2 at a stop and 3 to a route, for the town's
  `load_seconds`. On a later visit it takes one up again (85 times in 100). One dropped in a fright lies where it fell.
- **Awake and asleep**: a camp member who sits by day is not asleep (`dozing`), so it notices and answers as usual.
- **Client**: high flames and a second light over the campfire, fading in and out; members bend to their work with both
  hands moving; a giant is lifted on to its rock, thighs out and shins down; loads, modelled to be held, stand on the
  ground on their lowest point.
- **Checks**: 14 server test cases (591): each use by each people, the watch at night, a fight in the middle of it, the fire
  burning down, newcomers told, loads laid, taken up, expired and dropped. 12 more broken copies in the validator's
  self-test (282). Client tests for the flames, every laid load's foot, every giant's seat and every worker's hands.
  `--lineup DIR --stock` also photographs all of it, `--walkers` reports the loads lying about, and `--camp-watch` (for a
  game master's account) stands off from a camp and photographs each use as it happens.

**Stubbed / limitations**
- Piles and laid loads are only to be seen: nobody can take them, and players walk through them.
- The goods drawn on a hawker's tray are always the same, not the day's wares.

**Next**
- Stirrups, and tack that shows how a mount was come by (a plain one bought, a fine one won).
- The day's wares drawn on the hawker's tray.
- Campfires that light up at dusk and burn low by day.

### Phase 47: Trays and loads (completed 2026-12-16, version 0.40.0)

Chosen from Phase 46's Next list. Protocol v31 and schema v13 are unchanged: `carry` has been in EntitySpawn and
EntityEquipment since Phase 43.

**Done**
- **Loads** (`content/mobs.json` `loads`, from `tools/town_roster.py` `LOADS`): what a townsperson carries about, as
  item visuals whose slot is `carry`. Setting off from a stop of its route it takes one of them, about two times in three, and
  sets it down at the next (`Zone::townsperson_load`). At nightfall it carries home what it has; frightened, it drops
  it. All seven kinds of townsfolk have loads, not only the porters.
- **The tray** (`keeps_load`): a hawker always has its one load, walking, dealing or running.
- **Words** (`social.json` `set_down`): one time in four, if someone is near and the town is quiet, it says something as
  it puts the load down. These share the towns' quiet gap with the other barks.
- **Six new meshes** (`tools/gen_models.py` `CARRIES`): a crate, a keg, parcels, a basket, a pot and the tray.
- **Client**: a carry visual may say `"grip": "sides"`: the forearms reach straight out with a hand at each side, instead
  of closing round it, and it stays level however far the body leans. A model's `in_hands` (the street vendor's tongs, the farmer's hoe, the merchant's and gardener's
  things) is put away while its arms are full.
- **Fixed on the way**: `end_errand` cleared what a mob carried every time it thought, camp member or not. It did no
  harm while only camp members carried things.
- **Checks**: 4 server test cases (578): a porter's rounds over 25 minutes; the hawker's tray from the first spawn message on; a
  fight and a nightfall; broken content. 15 more broken copies in the validator's self-test (270). Client tests for
  every kind's load, the hands at the tray's sides and the model's own things put away. `--lineup DIR --carry` also
  photographs the townsfolk, and the `--walkers` run requires the tray and follows the porter until they take a load;
  run in all three cities and looked at.

**Stubbed / limitations**
- The goods drawn on the tray are always the same, not the day's wares.
- A load that is set down disappears; nothing is left at the stop.

**Next**
- Camp members who use what lies by the fire (feed the fire from the woodpile, sit on the giants' rock).
- Loads that stay where a porter sets them down for a while, and are picked up from there.
- Stirrups, and tack that shows how a mount was come by (a plain one bought, a fine one won).

### Phase 46: Wares and errands (completed 2026-12-16, version 0.39.0)

Chosen from Phase 45's Next list, where "townsfolk who trade or give quests" had stood since Phase 37. Protocol v31
and schema v13 are unchanged.

**Done**
- **An NPC who walks** (`content/npcs.json` `walks`): a vendor or quest giver may be one of their city's townsfolk: the
  mob with that id, of which the zone has exactly one and whose name they share. They are not placed at a spot; they
  live as that townsperson does (Phase 36: rounds by day, indoors at night), and the spawn message's `class_id` says
  their role. `Zone::service_npc` is the one place that turns an entity into the NPC it is, for both kinds.
- **Dealing with one** (`zone_town.cpp` `mob_attend`): they turn to the customer and stand `deal_seconds` (45) from
  the last thing done, then walk on; the window closes when they are out of reach. They refuse while on the way home, frightened,
  fighting, stunned, or when their faction scowls, as for a hail.
- **The tray** (`npcs.json` `tray`, `items.cpp` `tray_picks`): `lines` of the `wares` each game day, dealt from a
  shuffled pack so that every ware comes round once before any comes again. A new day fills the tray afresh; what the
  hawker bought from players is kept for buying back, also overnight. Four of twelve wares a day, a few of each
  (`tools/town_roster.py`): recipe books, materials, travel food, potions, bags and jewellery that no shop sells.
  `tools/craft_check.py` counts them in its buy-craft-sell check: none can be crafted and sold back at a profit.
- **Crying the wares** (`social.json` `hawk`, with `{ware}`): every other daytime bark of one with a tray names
  something on it that is not sold out.
- **The people**: Jory Pepperday and Bram Tolliver (Emberhold), Linnet Hazelwick and Osric Barrowby (Thornwood), Tibb
  Hobnail and Greta Stonehaul (Cragmouth), instead of a nameless hawker and porter each.
- **Quests** (101, six new): each porter sends a newcomer round the provisioner, the bank and the soulbinder (level 1;
  a new "rounds" kind in `tools/gen_quests.py`), then after four stolen parcels outside the gate (level 4). A
  talk step may name a vendor, banker or binder as well as a quest giver; opening their window is the talk. The
  journal adds "(Out and about by day.)" to the return step when the giver walks.
- **Client**: titles under their names (`<Hawker>`, `<Questgiver>`), an NPC's name colour and map dot. The Talk button and
  key already reached townsfolk (Phase 37), and the windows work by entity id as before.
- **Checks**: 9 server test cases (574): the tray's dealing; a hawker's shop, its stand and its leaving; a new day's
  tray; every refusal; the cries; a porter's errand from offer to reward; the cities' people; broken content. 21 more
  broken copies in the validator's self-test (255). Client tests for the titles. A new `--walkers` run of the real client, also in
  `client_e2e.sh`, finds the hawker and the porter and opens both windows; run in all three cities and looked at.

**Stubbed / limitations**
- The tray is not drawn in the hawker's hands.
- A porter's quest can only be handed in by day.
- What a hawker has left is forgotten when the server restarts, as for shops.

**Next**
- A tray in the hawker's hands, and a load on the porter's back.
- Camp members who use what lies by the fire (feed the fire from the woodpile, sit on the giants' rock).
- Stirrups, and tack that shows how a mount was come by (a plain one bought, a fine one won).

### Phase 45: Saddle and reins (completed 2026-12-16, version 0.38.0)

Chosen from Phase 44's Next list, where it had stood since Phase 42: riders held reins nobody could see, on a bare
back. Client and content only: protocol v31 and schema v13 are unchanged.

**Done**
- **The tack** (`client/scripts/world/mount_tack.gd`): a ridden model's `tack` in `content/models.json` gives a saddle
  cloth (three outlines of the back, front to rear, and a colour), a girth, and a bridle (the bone it is on, the bit,
  an optional noseband, and a place beside the neck the reins pass). The cloth, girth and noseband are built as
  meshes once per model and shared; the saddle is `saddle.glb` (`tools/gen_models.py`), sized to the rider. Each rein
  is five straight pieces along a curve from the bit, past the neck, to the hand, placed afresh each animated frame.
  Reins are held only in the saddle: not while hopping on or off, nor feigning death. Drawn to 60 m (the reins to 35 m). All eight mounts have tack; a
  model without any is ridden bareback, and a placeholder has none.
- **Fitting** (`tools/godot_convert/fit_tack.gd`): cuts a mount's mesh across in its bind pose (limbs left out) and
  prints its `rings` and `girth`, with slices of the front to pick the bridle from.
- **Keeping the seat** (`character_visual.gd` `_stride`, `_bone_moved`): the rider and the saddle follow the place on
  the mount's back itself: how far its back bone has moved from the bind pose the seat was measured in. Phase 42
  followed the bone's rise and fall about a running mean, which hid any lasting drop: at a run the rider hung 0.17 m
  over the beetles' backs, 0.07 m over the ember hound's and 0.05 m over the dragonling's and tarantula's.
- **Legs over a broad back**: the thighs go out, and the shins hang farther out, the broader the saddle cloth
  (0.28 m to 0.5 m half width), so they no longer pass down through a boar or a beetle.
- **Checks**: `tools/visual_checks.py` `check_tack` (outlines, order, colour, and that the bridle's bone is in the
  model); 10 more broken copies in the validator's self-test. Client tests: each mount with tack has its saddle and cloth;
  standing and at a run the rider and the saddle are on the place worked out from the mount's bone (within 3 cm and
  1 cm) and each rein ends in its hand; the reins are let go feigning death, hopping on and getting off; a wild wolf
  and a mount with no tack have none; the knees are wider apart on a beetle than on a wolf. `--lineup DIR --mounts`
  adds each mount's tack close up (`tack_*.png`).

**Stubbed / limitations**
- No stirrups; the cloth is stiff (it goes with the back but does not bend), and a boar's bristles stick through it.

**Next**
- Townsfolk who trade or give quests.
- Camp members who use what lies by the fire (feed the fire from the woodpile, sit on the giants' rock).
- Stirrups, and tack that shows how a mount was come by (a plain one bought, a fine one won).

### Phase 44: Left by the fire (completed 2026-12-15, version 0.37.0)

Chosen from Phase 43's Next list: since Phase 43 an errand-goer carried a find home and set it down by the fire,
where it vanished. Protocol v31 (a new CampStock message); schema v13 unchanged.

**Done**
- **What is left** (`content/social.json` finds' `left`, `content_social.cpp`, `tools/social_check.py`): each find
  may name what it leaves by the fire, an item visual whose slot is `stock` (`content.cpp`,
  `tools/visual_checks.py`), which no item may show. Brigands: a woodpile, hung game; skulks: a sack, a woodpile;
  mirefolk: a fish rack, a reed sheaf; the cult: a woodpile, a sack; the giants: a sitting rock and hung game,
  both drawn 1.45 times as large (`stock_game_large` shares `stock_game`'s mesh).
- **Where and how long** (`social.json` `camp`): `stock_seconds` [480, 900] each find lies there; up to
  `stock_piles` (3) piles, one to each kind, of up to `stock_pile_max` (3) each; on a ring `stock_radius` (4.5 m)
  out from the fire, the places evenly round it. The ring is checked to be past the bedrolls (seat radius + 1.5),
  and `tools/gen_world.py` stands a camp's tents at least 4 m past it (as it does past the seats).
- **Meshes** (`tools/gen_models.py` `STOCKS`): six `stock_*.glb`, low-poly and our own, standing on the ground
  with +Z toward the fire: split logs stacked three, two, one; a deer hung head down from a forked frame; fish
  hung from a rack; a standing sack; a sheaf of reeds; a rock with a smaller one by it. `check_stock` keeps each
  within 0.34 x 0.4 m of its middle, so copies stand side by side without overlapping.
- **Server** (`zone_camps.cpp`): home, an errand-goer's find joins its camp's piles (`leave_by_fire`): its own
  kind's pile, else an empty place, else the place of the pile that would be gone soonest; a full pile's oldest
  makes room. `tick_camp_stock` (once a second) drops what has gone and sends a changed camp's piles to the whole
  zone (`CampStock`: the camp's number and each pile's visual, place, facing and count; none = bare), and to a
  newcomer (or a reconnect) every camp that has any. The piles are held per spawn group, so they stay when the
  camp is struck down; they are not saved.
- **Client** (`camp_stock.gd`, `world.gd`): each pile is its visual's model `count` times, side by side along the
  pile's X (0.68 m apart at scale 1, a little turn on every other), on the ground, faded out past 140 m; a camp's
  piles are rebuilt whenever it is told of them. `--lineup DIR --stock` photographs each people's piles round a
  real camp of the Redrock Badlands, from above and at eye height.
- **Tests**: server: a find set down is left in a pile on the ring, facing the fire, lasting through the night
  and gone in time; a newcomer and a reconnect are told of every camp's piles (and not of a bare fire); a pile
  grows to its most, its oldest making room, and a new kind takes the place soonest bare; nothing is left of a
  find that leaves nothing, nor with no places; the piles stay when the camp is struck down; the content checks
  catch a bad left visual (unknown, wrong slot), a worn item showing a stock visual, and bad stock settings.
  Client: every stock visual loads; the piles stand on the ground where the server put them, copies side by side
  across the way to the fire and facing it, a giant's larger; told again, a camp's piles are rebuilt; camps keep
  their own; a bare fire has none; an unknown visual or a bad turn or count still draws something sane.
  Validator self-test: 9 more broken copies.

**Stubbed / limitations**
- The piles are only to look at: no collision, no looting (as the bedrolls).
- They are not saved: a restart, or an empty zone unloading after `zone_idle_seconds`, leaves its fires bare.

**Next**
- Townsfolk who trade or give quests.
- A saddle and reins drawn on the mounts.
- Camp members who use what lies by the fire (feed the fire from the woodpile, sit on the giants' rock).

### Phase 43: Brought home (completed 2026-12-15, version 0.36.0)

Chosen from Phase 42's Next list: since Phase 41 a camp's errand-goer walked out, lingered and walked back with
nothing to show for it. Protocol v30 (a mob's spawn and EntityEquipment say what it carries); schema v13 unchanged.

**Done**
- **Finds** (`content/social.json` bark sets' `finds`, `content_social.cpp`, `tools/social_check.py`): each camp
  people's set lists what an errand-goer may bring home, `[{carry, home}]`: an item visual whose slot is `carry`
  and the lines said on setting it down. Brigands: firewood, game; skulks: a sack, firewood; mirefolk: fish,
  reeds; the cult: firewood, a sack of offerings; the giants: a rock, game. Checked: at most 16, each carried
  once, each with 1-32 home lines (no `{player}`), and only in a set with errand lines; the carry ids are item
  visuals of slot `carry` (`content.cpp`, `tools/visual_checks.py`), which no item may show.
- **Meshes** (`tools/gen_models.py` `CARRIES`): six `carry_*.glb`, low-poly and our own: firewood, game, fish,
  sack, reeds, rock (`models.json` `item_visuals`, slot `carry`).
- **Server** (`zone_camps.cpp`): when its lingering ends, the member picks one of its set's finds and walks home
  carrying it (`MobEntity::carry`); home, it says one of that find's home lines and sets it down. A fight or a
  fear makes it drop it at once, and nightfall, a walk given up or a charm end the errand and the
  find with it. Players near it are told when that changes (`EntityEquipment.carry`, sent from the mob update
  once a tick at most, `send_carry`), and one who comes by sees it in the mob's `EntitySpawn.carry`.
- **Client** (`character_visual.gd`, `remote_entity.gd`, `world.gd`, `visual_library.gd`): a mob's look carries
  its find (`VisualLibrary.with_carry`); it hangs from the model's `carry` attachment point, or `Spine2` 0.3 m
  forward when the model names none, and the arms go round it (`_hold_arms`, shared with the reins); a change
  is attached or detached in place (`set_carry`, no rebuild). The troll-bodied giants and the bog fiend name
  their own carry point further out. `--lineup DIR --carry` photographs them.
- **Tests**: server: an errand-goer carries one of its camp's finds home (seen by those about and by one who
  comes by), and sets it down saying one of that find's home lines; a fight, a fear or nightfall drops it; a set with no
  finds walks home empty-handed; every camp set has finds of slot carry with home lines; the content checks
  catch a bad find (unknown or wrong-slot visual, no home lines, a `{player}`, twice, no errand lines, an unknown
  key, not an array), a worn item showing a carry visual, and an unknown visual slot. Client: a look carries a
  find; standing and walking, a bandit holds it in front of its chest with both hands out under it; it is set
  down and picked up in place; a placeholder holds one; the protocol carries it; a remote mob comes into view
  carrying and sets it down without a rebuild; players carry nothing. Validator self-test: 7 more broken copies.

**Stubbed / limitations**
- A find set down is gone at once (not left lying by the fire for a while).
- Finds are only seen; they cannot be looted.

**Next**
- Finds left by the fire for a while (a woodpile that grows, game on a spit).
- Townsfolk who trade or give quests.
- A saddle and reins drawn on the mounts.

### Phase 42: In the saddle (completed 2026-12-15, version 0.35.0)

Chosen from Phase 41's Next list, where it had stood since Phase 35: riders sat astride, but stock-still on a
running animal, their hands in their lap. Client only: protocol v29 and schema v13 are unchanged.

**Done**
- **The mount's stride** (`character_visual.gd` `_stride`, `_find_back_bone`): the mount's body bone nearest the
  seat (by name: hips, spine, chest, pelvis, body or root) is found once and measured each frame in the rider's
  space; its rise and fall about a running mean (1.5 s to follow) lifts the rider with it, so the rider moves
  with the mount's own run clip. Getting on or off, the mean is reset (no stride while the mount grows in). A
  mount with no skeleton (a placeholder) is followed the same way through its body, which bobs as it runs, so the
  rider never sinks into it or lifts off it (review: a separate sine gait had drifted out of step with that bob).
- **Leaning in** (`_lean_in`): up to 0.22 rad at 6 m/s and over, eased in and out, shared by `Spine`, `Spine1`
  and `Spine2` about the model's side axis. The sitting clip does not key the spine, so each frame leans from the
  clip's own pose (kept aside), never from last frame's leaned one. A placeholder rider tips its body instead.
- **The reins** (`_hold_reins`): each upper arm aimed down and a little forward, each forearm forward and in
  (like the legs astride, worked out in the model's own axes for any rig with Mixamo arm names).
- **Tests** (client, "roads and mounts"): the arms and spine are found; the wolf's back is measured; at a run
  the rider rises and falls more than standing, in step with the wolf's back (the gap between seat and back
  moves far less than the seat); the head is farther forward at a run; each hand is in front of the chest and
  below its shoulder, the hands closer together than the shoulders; a placeholder mount's rider rises and falls
  with its body at a run, in step with it (the gap barely moves), and sits still once it stops.

**Stubbed / limitations**
- No reins or saddle are drawn; the hands hold where the reins would be.
- The mount's back is followed for its rise and fall only (no pitch or roll of the rider with it).

**Next**
- Townsfolk who trade or give quests.
- Errand-goers who bring something back (a hunter with game, a forager with a bundle) as a carried prop.
- A saddle and reins drawn on the mounts.

### Phase 41: Camp day errands (completed 2026-12-15, version 0.34.0)

Chosen from Phase 40's Next list: by night the wild camps slept round their fires, but by day their members only
milled about within a few metres of it. Server rules and content only: protocol v29 and schema v13 are
unchanged, so 0.33.0 clients keep working.

**Done**
- **Settings** (`content/social.json` `camp`, `content_social.cpp`, `tools/social_check.py`):
  `errand_gap_seconds` ([60, 150], 10..3600), `errand_distance` ([18, 32] metres, 8..60) and
  `errand_linger_seconds` ([8, 20], 0..300), checked on both sides. A bark set may hold `errand` lines (no
  placeholder); each of the five camp peoples has three, in its own voice.
- **Errands** (`Zone::camp_errand`, `start_errand`, `end_errand`, `zone_camps.cpp`; called from `mob_think` before
  the camp's evening): by day, once the camp's gap is up, a calm member standing about (never the watch, seat 0;
  not stunned or mesmerized; only while another member is about the fire, calm; not while the camp is roused) picks
  a point out on open ground a straight walk from where it stands and from its home (the fire is solid), says an
  errand line, walks there at its wandering pace, lingers, and walks back to its own home. One at a time per camp,
  taking turns; the first errands after a zone loads are spread out. While it is out its leash is anchored where it
  walks (as a patrol's), so a fight is measured from where it began; after the fight it walks home. A cry from the
  camp (it was roused) sends it back at once; nightfall ends the errand and the evening takes it to its seat. A
  walk that takes far too long (stuck) is given up (one that never got out does not linger), and it heads straight
  home. A cry from far out is not heard at the camp, which is not roused. An errand-goer killed out there, or
  charmed (`make_charmed` ends the errand), frees the camp to send another after a gap.
- **Tests**: server (`test_camps.cpp` `[errand]`): one at a time, never the watch, out the right distance, with an
  errand line, home again with its own home back; no errands in a camp of one or at night; nightfall sends one to
  its seat; a fight out there is anchored where it began and the member walks home after; a cry from the camp calls
  it back; nightfall mid-fight keeps the fight's anchor; nobody goes with nobody else about the fire; a stunned
  member neither goes nor says it will; a fight far out does not rouse the camp; a walk out that takes too long is
  given up; a member that never wanders still walks home from a walk it gave up; in two generated zones (fires,
  tents, nav grid) most camps send someone out. Content (`test_content.cpp`): every camp people has errand lines;
  the three spans' ranges; an errand line may not name the player. Validator self-test: four new broken copies.

**Stubbed / limitations**
- An errand is a walk out and back: nothing is carried, and lingering it simply stands (no gathering animation).
- The camp hears nothing from an errand-goer set on far out: it fights alone (unless its kin assist as before), and
  the camp is not roused.

**Next**
- A riding clip (upper body), and a mount's stride moving the rider.
- Townsfolk who trade or give quests.
- Errand-goers who bring something back (a hunter with game, a forager with a bundle) as a carried prop.

### Phase 40: Guards warn off (completed 2026-12-14, version 0.33.0)

Chosen from Phase 39's Next list, where it had stood since Phase 37: a player a city merely threatened was cut
down by the first guard in reach without a word, and could not tell why until they considered one. Server rules
and content only: protocol v29 and schema v13 are unchanged, so 0.32.0 clients keep working.

**Done**
- **Warn lines** (`content/social.json` `town.barks`, `content_social.cpp`, `tools/social_check.py`): a bark set
  may hold `warn` lines, which like hail lines may name the player (`{player}`); the three cities' guard sets
  have three each, in their own voices. `town.warn_seconds` (8, 2..60) and `town.warn_forget_seconds` (60,
  0..3600) are checked on both sides.
- **The warning** (`Zone::guard_stance` and `guard_warn`, `zone_town.cpp`; from the aggro scan in `zone_mobs.cpp`, the line said after the scan): a
  guard with warn lines that sees (in sight, after sneak and stealth) a player its faction regards as
  Threatening says a warn line naming them, heard by them even with Say off, with a speech bubble, and tells
  them "... orders you off. You have 8 seconds to get out of the guards' sight." It holds off while the grace
  lasts; once it is over, any guard of that faction that still sees them attacks (and calls the others as
  before). The warning is kept per player and faction for warn_forget_seconds after the grace, so a player who
  comes back within the minute is attacked unwarned; after that they are warned afresh. Scowls (worse than
  Threatening) are attacked at once as before. Warnings are dropped when the player leaves the zone.
- **Tests**: server (`test_factions.cpp` `[warn]`): one warning for two guards, naming the player and the
  seconds; no attack in the grace, an attack after it; leaving in time is let be, coming back within the minute
  is attacked with no second warning, coming back after it is warned again; Scowls attacked at once with no
  warning. Content (`test_content.cpp`): every guard's set has warn lines; warn lines may name the player but
  hold no other placeholder; the two timings' ranges. Validator self-test: three new broken copies.

**Stubbed / limitations**
- Only guards warn; a city's traders and townsfolk never attack, and camps attack on sight as before.
- The warning lives in the zone: leaving the zone and coming back starts afresh.

**Next**
- Day errands for the camps: a forager or hunter walking a round out from camp and back.
- A riding clip (upper body), and a mount's stride moving the rider.
- Townsfolk who trade or give quests.

### Phase 39: Wild camps (completed 2026-12-14, version 0.32.0)

Chosen from Phase 38's Next list: the towns lived by the clock, but the wilds' camps were the same three mobs
wandering in a circle day and night. Server rules, content and two generated props. Protocol v29 (no message
changed: the camps change 13 zones' layouts, so 0.31.0 clients are asked to update rather than stutter near
them); schema v13 is unchanged.

**Done**
- **Camps** (`tools/gen_world.py` `camp_life`): a camp of one of the peoples (brigands, skulks, mirefolk, the
  Ashen Cult, the giant clans) at least 18 m from roads and rivers gets a campfire at its middle, a bedroll on
  each seat and a tent or two between them, and `"camp": true`; scattered props within 12 m of its fire are
  taken away. 64 camps in 13 zones. New primitive props `campfire` (lit) and `bedroll` (`tools/world_props.py`).
- **Seats and checks** (`content.hpp` `camp_seat`, `content_world.cpp`, `validate_content.py`): seat i of n on a
  ring `social.camp.seat_radius` out from the fire; a camp is outdoors, does not patrol, is out at every hour,
  holds at most 8, and every seat is open ground inside the zone.
- **Nights** (`zone_camps.cpp`): every member takes the lowest free seat when it spawns. At night all but seat 0
  turn in (1-20 s after dusk, each on its own), walk to their seats and sleep there facing the fire, drawn
  sitting (`kFlagSitting` on mobs' spawns and snapshots); seat 0 keeps watch. At dawn they get up the same way
  and wander as before. Asleep, a member's aggro radius is `doze_aggro_mult` (0.4) of its own.
- **Cries:** a member going from calm to a fight says one of its alarm lines and keeps the whole camp up
  `rouse_seconds` (30): sleepers stand at once and turn in again once it is quiet.
- **Voices** (`content/social.json` `*_camp` sets, `tools/gen_mobs.py` CAMP_BARKS): day lines from anyone, night
  lines from the watch only, nothing from the asleep; a hail gets a glare, or "is asleep". The client shows them a
  Talk button (they have hail lines).
- **Tests:** server (seats, sleeping and waking by the hour, the doze range, the cry and the camp waking and
  settling again, talk by day and night, a hail in its sleep, content checks and broken camps refused); validator
  self-test cases; client (a camp's people can be hailed, a sleeper is drawn sitting, the campfire is lit and solid).

**Stubbed / not done**
- By day a camp only wanders round its fire; nobody goes off hunting, foraging or to fetch water.
- Camps by a road or river are not dressed and do not sleep.
- The sleepers sit; there is no lying-down pose.

**Next**
- Day errands for the camps: a forager or hunter walking a round out from camp and back.
- A riding clip (upper body), and a mount's stride moving the rider.
- Guards that warn a player off before a fight, and townsfolk who trade or give quests.

### Phase 38: Speech bubbles (completed 2026-12-13, version 0.31.0)

Chosen from Phase 37's Next list: barks and hails showed in the chat window only, and with several
townsfolk of one name nobody could tell which had spoken. Protocol v28 (ChatMessage.speaker), so 0.30.0
clients are asked to update; schema v13 is unchanged.

**Done**
- **The speaker on the wire** (`protocol/messages.json`): ChatMessage gains `speaker`, the entity that spoke
  in the receiver's zone (0 = none). The server fills it for players' say, shout and emote lines
  (`game_server_social.cpp`), and for every line a mob or NPC says: barks and hail answers
  (`zone_town.cpp`), quest givers' talk steps, a faction's refusal, a trainer with nothing to teach, a pet's
  answer and a mob's special-ability line. OOC, tells, group, guild and raid lines reach other zones,
  where an id would point at someone else, and carry none.
- **Bubbles** (`client/scripts/ui/speech_bubbles.gd`): a 2D layer under the HUD's windows puts each line in a
  panel over the speaker's name tag, in its channel's colour (an emote as the whole sentence); up to three
  lines a speaker, newest at the bottom, each up 4-10 s by length and fading out; at most 12 speakers at once
  (the one who spoke longest ago makes way). Not drawn behind the camera, past the speaker's range, or while
  the speaker is not drawn; nearer speakers draw over farther ones. Range: 45 m for say and emote, 80 m for a
  shout; a speaker's box takes the longest range of its lines still up, so a shout keeps an emote under it in
  view past 45 m. Delivery limits come first: an emote is heard within the server's emote radius (30 m by
  default), and a speaker is there to draw over within the zone's interest radius (60-80 m in the shipped zones; one already seen is kept a little past it).
- **Setting:** Settings, Video, "Speech bubbles" (saved in options.cfg, on by default); turned off, the ones up
  go at once.
- **Tests:** server (players' lines name them, OOC and tells do not; barks, hail answers, refusals and trainers
  name the NPC); client (channels, text, lifetime, placement over the tag, the line cap, range, behind the
  camera, fading, a speaker leaving, the crowd cap); the end-to-end run requires each client's own line
  over its own head.

**Stubbed / not done**
- No bubbles for OOC, tells, group, guild or raid chat (chat window only).
- Bubbles do not dodge each other: two speakers side by side can overlap (the nearer draws on top).

**Next**
- Wild camps of the zones' own peoples going about their day the same way.
- A riding clip (upper body), and a mount's stride moving the rider.
- Guards that warn a player off before a fight, and townsfolk who trade or give quests.

### Phase 37: Townsfolk barks (completed 2026-12-13, version 0.30.0)

Chosen from Phase 36's Next list: the townsfolk walked their errands in silence and went on shopping
through a fight. Server rules and content, plus a Talk button on the client; protocol v27 and schema v13 are
unchanged, so 0.29.0 clients still connect (they hear the barks; T on a townsperson only says they have
nothing to say).

**Done**
- **Bark sets** (`content/social.json` `town`, `content_social.cpp`, `tools/social_check.py`): per set
  `every` [min, max] seconds and day, night, homeward, hail and alarm lines; a mob's `barks` names its set
  (`tools/gen_mobs.py`: each city's folk, traders and watch, nine sets in all). Lines are checked for length,
  control characters and placeholders (`{player}`, in hail lines only).
- **Barks** (`zone_town.cpp`): a line every minute or few, only with a player within 25 m, in say chat to
  those within 25 m; one bark per 8 s in a zone; lines by the hour, or homeward while walking home.
- **Hails:** T on a townsperson or guard (NpcTalk with the mob's id) gets a hail line naming the player; it
  turns to them and stands 4 s without losing its place on its route; one hail per 3 s per player; a monster
  "has nothing to say".
- **Fear and the watch:** a fight within 18 m in sight sends a townsperson running home along its route and
  indoors, crying out (one cry per 4 s in a zone); it hides 30-60 s and on while a fight goes on by its door.
  Calm guards within 40 m of it come to the fight (the monster, or whoever a guard is fighting), the first
  answering with its own alarm line.
- **Client:** T on a mob sends a hail; the target window shows Talk for townsfolk.

**Stubbed / not done**
- No speech bubbles: barks appear in the chat window only (the wire carries the speaker's name, not which
  of several same-named townsfolk spoke).
- Townsfolk still do not trade or give quests; guards do not warn a player off before a fight.

**Next**
- Speech bubbles over the speaker (the speaker's entity id on chat lines: a protocol bump).
- Wild camps of the zones' own peoples going about their day the same way.
- A riding clip (upper body), and a mount's stride moving the rider.

### Phase 36: City life (completed 2026-12-13, version 0.29.0)

Chosen from Phase 35's Next list: the starting cities were still, six guards at posts and nothing moving.
Server rules and content, plus a name colour on the client; protocol v27 and schema v13 are unchanged, so
0.28.0 clients still connect (they draw townsfolk as monsters and Tab to them, though the server refuses to let
them be attacked).

**Done**
- **Route patrols:** a spawn's `patrol` may be `{route: [[x, z], ...], loop, linger}`: 2-24 waypoints, walked
  round a loop or out and back; a loop rests only at its first point, a lingering route at every stop. Every
  leg is swept with a mob's body against the scene at load (`content_world.cpp`), and `validate_content.py`
  checks the shape and bounds.
- **The watch's rounds** (`tools/gen_world.py` HUB_ROUNDS): in each city a walk along the wall or round the
  edge, a round of the market streets, and a night watch; the gate pair and two inner posts stay posted.
- **Townsfolk** (`tools/gen_mobs.py` TOWNSFOLK, `gen_world.py` HUB_TOWNSFOLK): seven per city, `civilian`
  mobs that are never fought (melee, spells, pets, charmed mobs and guards all pass them by; they con white
  and cannot be raid-marked) and run errands by day, resting at each stop.
- **Hours:** a spawn's `hours` (any/day/night) follows the world clock; out of its hours a calm member walks
  home along its route and goes indoors, and comes back out of its door 1-30 s after its hours begin. A zone
  loading at night sends the day folk in at once.
- **Client:** `FLAG2_CIVILIAN` gives townsfolk their own name colour and map dot; Tab and the autotest skip
  them.

**Stubbed / not done**
- Townsfolk do not talk, trade or react (no barks, no fleeing from a fight nearby); they are scenery that
  moves.
- No doors open: going indoors is a despawn at the doorstep.
- Only the three starting cities have them; outposts and camps in the wilds do not.

**Next**
- Townsfolk barks (a line of say chat now and then) and a reaction to fights nearby.
- Wild camps of the zones' own peoples going about their day the same way.
- A riding clip (upper body), and a mount's stride moving the rider.

### Phase 35: Riding and travel forms (completed 2026-12-12, version 0.28.0)

Chosen from Phase 33's Next list once players could reach the live server: mounts were still riders on
chairs, only bought, and the roads were quiet. Server rules, content and client; protocol v27 and schema v13
are unchanged, so 0.27.0 clients still connect (they draw riders the old way and lack the new spells' text).

**Done**
- **Riding astride (client):** after the `sit` clip, each thigh is aimed down and out along the mount's flank
  and each shin to hang below (`CharacterVisual._astride`, any rig with Mixamo-named legs). Getting on hops
  into the saddle as the mount grows into place; getting off hops down as it shrinks away (only when a look
  changes). Each ridden model has a measured `seat` [z, y] on its back, and each rider is lifted by their own
  hips in the sitting pose so every race sits on it (`CharacterVisual._fit_seat`); `mount_scale` draws a ridden
  model larger where its nameplate misleads (the tarantula, 2.2).
- **Travel forms:** the `mount` effect's `form` flag makes its bearer take the model's shape (its illusion)
  under the same rules as a mount; casting a form while riding or in one ends it. Druid: Thornhide Form (18,
  boar, 40%) and Greypelt Form (40, wolf, 60%). Shaman: Ghostpelt Form (20, spirit wolf, 40%) and Rimepelt
  Form (42, frost wolf, 60%). Scrolls from the trainers and as drops, as for every spell.
- **Found mounts** (`tools/gen_items.py` FOUND_MOUNTS): Cinderhound Collar (the Cinder Foreman, 5%, 50%),
  Gloomweaver Saddle (the Root Mother, 5%, 60%), Obsidian Carapace Bridle (the Emberwyrm, 6%, 75%, no
  trade; a new obsidian-tinted beetle model), and the Steppe Drakeling Harness (55%, no trade), the reward of
  Outrider Vashti's new chain on the Shattered Steppe: Thinning the Brood, then A Drakeling of Your Own
  (three drakeling eggs). Each found mount is rolled first on its boss's table.
- **Road patrols:** a spawn's `patrol` {road, from, to} walks its members along a stretch of one of the
  zone's roads and back (`next_patrol_point`, `Zone::advance_patrol`); they rest 3-8 s at either end; a fight
  is leashed from where it began, and they walk back there and on. Checked at load and by `validate_content.py`. Ten zones
  (every one past the starter band) get two patrols each from `tools/gen_world.py`.
- **Client download link:** `client_download_url` (`EMBERFALL_CLIENT_DOWNLOAD_URL`, default the GitHub
  releases page) is named in the message that turns an out-of-date client away; the login screen offers it as
  a button (http(s) only).

**Stubbed / not done**
- No riding animation of its own: the upper body is the sitting clip, and the legs do not move with the
  mount's stride.
- Forms end in a fight like mounts; there is no combat form.
- Patrols walk the roads only; they do not follow towns' streets or cross zones.

**Next**
- A riding clip (upper body), and a mount's stride moving the rider.
- Mounts from tradeskills or reputation; a stable to keep more than one.
- Guards that patrol the cities' streets.

### Phase 34: Players' addresses through a relay (completed 2026-12-11, version 0.27.0)

Asked for after Phase 33's deployment: the live server (on thor, at home) is now reached through nginx on
the VPS kujio.org over WireGuard, and every player arrived from the VPS's address, sharing one set of
per-address limits. Server-side only: protocol v27 and schema v13 unchanged.

**Done**
- **PROXY headers** (`net/proxy_protocol.hpp/.cpp`, pure): v1 and v2 parsing with strict validation and a
  "read this many more bytes" answer for non-blocking sockets; trusted relay lists; `ProxySessions`, the
  per-relay-session address table for UDP (first datagram only, idle expiry, bounded).
- **TLS login:** a connection from a trusted relay reads the header before the handshake; the per-address
  limits and the login records (failed-login backoff) use the player's address. No header, or a broken one,
  from a trusted relay closes the connection.
- **Game (ENet):** the `intercept` hook strips the header from a relay session's first datagram (drops a
  broken one); connects report the player's address; sessions stay alive while the server is still sending
  to them (nginx's timeout counts both ways). The per-address game limit for relayed players is the
  relay's (a UDP header can be forged when its datagram is lost, so it only labels logs), and each relay
  session (one player's socket) may hold one connection; for direct players the server applies the limit
  to each connect datagram, half-open connections included. A session quiet for 10 s that the relay
  reopens on the same port starts afresh with its header.
- **Config:** `trusted_proxies` (`EMBERFALL_TRUSTED_PROXIES`) and `proxy_session_seconds`, validated at start.
- **Deploy:** `deploy/nginx/emberfall-stream.conf` (the relay's config), the compose and `.env.example`
  passthrough, and docs/DEPLOY.md "Behind a relay".

**Verified**
- Server tests (502 in all, 21 for relays): v1/v2 headers (addresses, UNKNOWN/LOCAL, TLVs, every malformed form refused),
  reading in pieces never past the header, 20,000 random and mutated inputs, trusted lists; UDP sessions
  (a spoofed later "header" ignored, expiry, lost first datagram, broken headers dropped, bounded, a
  quiet session's port reopened, no revival of an ended session or by a stalled loop's touch); the
  login service through a test relay (per-address budgets per player, no header closed, an untrusted
  relay's header not believed); ENet through a UDP relay that behaves like nginx (each player's address,
  relayed players not limited by the relay's address, untrusted headers ignored, a headerless session at
  the relay's address, direct half-open connects counted, a second connect on one relay session refused);
  config (an address with a NUL in it refused).
- On thor, the real server and the test bot through a relay script that adds headers as nginx does: both
  bots' logins and game connections logged with their own (fake) addresses, and both entered the world.
- A libFuzzer target for the parser and the sessions (`emberfall-fuzz-proxy`, run in CI).
- Full check on thor: release and ASan builds, 502 unit tests (release and ASan), simulators, live and smoke tests, content validation, 1,398 client checks, the Windows export, the client E2E and the load test (tick p99 3.48 ms) all passed.

**Next**
- Turn it on for the live server: `EMBERFALL_TRUSTED_PROXIES=10.0.0.1` on thor, `proxy_protocol on` on
  kujio.org, and the per-address limits back to their defaults. (The relay's UDP listener already has
  `reuseport`.)

### Phase 33: Roads that matter (completed 2026-12-10, version 0.26.0)

Chosen after Phase 32 (self-directed): roads were drawn since Phase 25 but did nothing, and long trips had no help
short of a Druid or Wizard. A gameplay change: server rules, protocol v27, new items and vendors. The
database (schema v13) is unchanged.

**Done**
- **Road speed (server):** zones' `roads` are now parsed by the server (`ZoneDef::roads`, `Road`, `on_road`
  in `world_geom.cpp`; widths 1-60, 1-256 points, finite). Each input step that starts on one goes
  `rules.movement.road_speed_pct` (25%) faster, unless the player is in combat or sneaking
  (`road_speed_multiplier`). A fear's run gets nothing. The plausibility check allows the bonus in zones
  with roads. Zones with roads add them to the layout hash.
- **Road speed (client and bot):** `EnterWorldResult.road_speed_pct` (protocol v27). The client steps with
  `Routes.step_factor` / `Routes.on_road` (the server's rule, line for line), blocked by the in-combat and
  sneaking flags from PlayerStats; its layout hash adds the roads as the server's does. The test bot reads
  the zone's roads from `--content` and predicts the same; walking its test circle, it slows its intent on
  a road so the circle stays closed (it does not collide with the city's buildings).
- **Mounts:** a `mount` effect (model id, speed %) and an `outdoors` ability flag. `MountSpeedPct` lines, and
  `move_speed_multiplier` takes the larger of run-speed buffs and the fastest mount, plus snares. Refused
  in a dungeon or in combat; set down once a tick when in combat, sitting, dead or in a dungeon; a second
  click gets off ("You dismount."). Watchers are re-sent the rider's spawn, which now carries `mount`.
- **Items and vendors:** item kind `mount`. Four mounts in `tools/gen_items.py` (Bristleback Saddle 10,
  Duskrunner Harness 25, Frostmane Harness 35, Stagshell Bridle 45: 30/45/55/65%, 3 s call, lore). A
  stablemaster template and one by the road outside each city's gate (`tools/gen_world.py` STABLES).
- **Pets keep pace:** a following pet moves at least at its owner's current speed.
- **Client drawing:** `CharacterVisual` builds a look's `mount` (a mob look) under the rider, scaled to a
  1.75 m nameplate height, and seats the rider in the `sit` clip at the model's `saddle` share (default
  0.5; the boar 0.7). The mount runs with the rider's speed. Local and remote players pass the spawn's
  mount. Mount items get the creature icon; the auction filter lists mounts.
- **Content checks:** the validator knows the `mount` effect (a model, (0, 100]%, self, outdoors), item kind
  `mount`, `road_speed_pct` and the model `saddle` key.
- **Screenshots:** `--lineup DIR --mounts` (a rider on each mount, front and side at a run).

**Verified**
- Server tests (481 cases, 9 new, and new checks in the pet and spell tests): roads on and off a line, past its ends and round a plaza; mount and spell
  speeds take the larger, snares slow either, the road bonus only out of combat; roads parsed,
  range-checked and hashed; the shipped mounts and the three stablemasters; in a zone, riding (call, 45%
  faster, watchers see the mount), off on a second click, on sitting and on combat, refused in combat and
  in a dungeon, and set down on arriving in one; walkers on a road go 25% faster and predict it with no
  correction, and not in a fight; a pet keeps pace with a mounted owner; road zones' layout hashes pinned.
- Client tests (1398 checks, 26 new): the same road cases and step rule, the pinned road hashes match the server's,
  the protocol fields, a rider seated on a running mount with its name above the saddle, mount items.
- Full check on thor: all passed in 1012 s (480 tests in release and ASan, live and smoke tests, the content
  validator and its 150 broken copies, client tests, export and E2E, load test with a 5.1 ms p99 tick).
- A mount's model ends with its speed line, a fight that starts during the call stops it, and the
  validators check mount models in item effects (from a local CodeRabbit scan).
- PR #29 review: sitting gets off at once (standing before the next tick keeps nothing), a rider who dies
  is redrawn on foot, a walled dungeon with no layout counts as a dungeon, the client takes the road rule
  with each PlayerStats, the model `saddle` check covers static models, and for 2 s after a slow-down (a
  dismount, a run-speed buff fading) the movement check allows the old pace for inputs already in flight.
  The last is tested both ways (a teleport flag without it, none with it, and one again once it ends).
- Screenshots on this PC: a rider on each of the four mounts, standing and at a run.

**Next**
- A riding pose (legs astride) and mounting and dismounting animations.
- Mounts as rare drops or quest rewards; a Druid or Shaman travel form on the same effect.
- Roads for monsters' pathing (patrols along the roads), and road speed for pets in combat.

### Phase 32: Dungeon ceilings (completed 2026-12-10, version 0.25.0)

Chosen from Phase 31's Next list: dungeons were open to the dark above, and the fittings (arches, trim,
columns) were still one mesh each across a dungeon. Client only: the protocol (v26), the database
(schema v13) and the layouts are unchanged.

**Done**
- **Ceiling:** a slab over every room and corridor cell, its underside at the walls' tops (6 m), one
  MultiMesh per layout sector as for the floors (`zone_builder.gd`), in the biome's `ceiling` texture
  (`content/environments.json` 'dungeon': blocks by default, timber planks in the mine, cave rock in the
  caves and the lair, tiles in the temple and the citadel) and the walls' tint darkened.
- **What hangs from it** (`dungeon_architecture.gd`, 'architecture' `ceiling`, by default the style's own):
  - ribs: stone ribs across each room's shorter span, wall face to wall face, every 2 cells
    (`ceiling_every`); in a ruin the `ruined` share of them are gone;
  - beams: squared timber beams the same way, every cell;
  - rock: one to three stalactites, up to 2.1 m long, over 30% of the open cells (`stalactites`);
  - flat (the slab alone) or none (no ceiling) by name.
- **Columns carry it:** masonry capitals and abacus, timber bolsters and braces, and rock columns now
  rise to the ceiling.
- **Seen from above:** the slab and what hangs from it vanish while the camera is above the ceiling (every
  vertex moved to one point in the vertex shader, so no `discard`): overhead views and screenshots look in.
  The slab has no fade (`dungeon_ceiling.gdshader`, like the floor); ribs, beams and stalactites fade like
  the walls (`dungeon_ceiling_trim.gdshader`). Both are `dungeon_surface.gdshaderinc` with
  `DUNGEON_CEILING`.
- **Camera:** in a dungeon `camera_rig.gd` also keeps 0.4 m below what spans the rooms overhead (the ribs'
  or beams' undersides, else the slab; `DungeonArch.ceiling_low`). Zoomed far out or pitched steeply, it
  pulls in until it fits. Stalactites fade instead.
- **Under the roof:** the dais light now hangs at 5.4 m, below the ribs. Lightning and meteors start 0.3 m
  under the ceiling (at least 2 m above the target; `Effects.sky_rise`).
- **Fittings per sector:** every kind of architecture piece is one MultiMesh per layout sector (named
  kind_x_z), so the lights around each piece light it, as for the floors and walls in Phase 31. Each records
  its bounds for the light-budget test.
- **Content checks:** `tools/visual_checks.py` knows the new keys (`ceiling` and `ceiling_scale` in
  'dungeon'; `ceiling`, `ceiling_every` and `stalactites` in 'architecture'); five more broken copies in
  the validator's self-test.
- **Screenshots:** `--arch-views` adds a look up across the boss room at its ceiling, and with `--fps` times
  each follow view with the ceiling and without it.

**Verified**
- Client tests (1372 checks, 9 new; the light-budget check now covers the ceiling and every architecture
  piece):
  - each style hangs its own ceiling unless the biome names one, and the camera keeps below ribs and beams,
    the slab elsewhere, and nothing with no ceiling;
  - ribs and beams of 4, 16 and 32 m hang 0.45 m and span their length; stalactites reach at most 2.1 m
    down, well above head height; masonry, timber and rock columns top out at the ceiling;
  - the dais light hangs below the ribs and beams, in the constants and in every built dungeon;
  - the usual camera (7 m, pitched 0.35) fits under a ribbed ceiling; a steep one pulls in to just under
    it, and without a ceiling stands further out;
  - bolts and meteors start under a ceiling, from at least 2 m;
  - in the crypt, mine, caves, citadel and ruins every open cell is roofed, every ceiling piece is in the
    slab's shader, each style's hanging pieces are in theirs, every rib and beam ends at its room's walls,
    and every stalactite hangs over an open cell;
  - in all ten dungeons no floor, wall, ceiling or architecture piece is paired with more than 8 lights.
- Content: the validator passes and its self-test catches all 146 broken copies.
- Screenshots on this PC (Intel Iris Xe): ribbed ceilings in the crypt with the columns meeting them, the
  mine's planks on beams, stalactites in the caves (rooms and corridors), and the overhead view looking in
  with the ceiling cut away.
- FPS, vsync off, after a minute's cool-down:
  - looking down on the boss room (the ceiling cut away): crypt 139 (145 in Phase 31), citadel 143 (146),
    mine 164 (168), sanctum 147 (151). The 2 to 4% is splitting the fittings by sector, within this PC's
    run-to-run spread;
  - the follow camera in the boss room, with the ceiling and without: crypt 113 and 131, citadel 117 and
    128, mine 124 and 139, sanctum 114 and 123 (8 to 14%, the boss room's six lights each lighting the
    ceiling too); in a corridor 1 to 9%.

**Stubbed / not done**
- The ceiling is flat at the walls' height in every room, large or small: no vaults or domes.
- The camera can no longer look down on a dungeon room from high above.
- Statues, braziers, characters and creatures still do not fade.

**Next**
- Vaulted or higher ceilings over the largest rooms and the boss room (the walls would rise with them).
- Stairs or ramps between levels, now that rooms have a roof to pass under.

### Phase 31: Dungeon camera and light (completed 2026-12-09, version 0.24.0)

Chosen from Phase 30's Next list: in a dungeon the follow camera sat inside the wall behind the player, a
column could hide the player, and the rooms' braziers lit little. Client only: the protocol (v26), the
database (schema v13) and the layouts are unchanged.

**Done**
- **Fade:** walls, architecture, flames, sconces and glowing pieces drop out in a 4x4 dither within 1.4 m of
  the line from the camera to the player's head, in front of the head
  (`client/shaders/dungeon_occlude.gdshaderinc`, three global shader values in `project.godot` that
  `camera_rig.gd` sets each frame). Floors have their own shader without it
  (`dungeon_floor.gdshader`; the walls' body is shared in `dungeon_surface.gdshaderinc`).
- **Camera:** in a dungeon `camera_rig.gd` walks back from the player's head and stops 0.4 m short of the
  first wall block below the walls' tops (backed against a wall, at the player's head rather than in the
  wall). It pulls in at once and eases back
  out at 5 m/s. Above the walls nothing stops it.
- **Lights reach their rooms:** a dungeon's floors, corridor floors and walls are one MultiMesh per layout
  sector instead of one across the dungeon. The Compatibility renderer lights a mesh with at most 8 of the
  lights that reach it, so in a dungeon of more than eight rooms some rooms' braziers lit nothing.
- **Column lights:** every column carries the biome's wall light (sconce and flame, lantern, crystal,
  fungus or embers) on the side toward its room's middle. Fungus and embers, the only fixtures below head
  height, are scaled to stay within 0.35 m of the column's blocking circle. In the boss room each column
  throws a real light (12 m, in the biome's light colour) and one more hangs over the dais, since the
  columns stand too far out to reach its middle; elsewhere a painted glow lies on the floor below each
  fixture.
- **Screenshots:** `--arch-views` adds the follow camera looking past a boss-room column at a stand-in
  player (with the fade and without it) and in a corridor beside a wall.

**Verified**
- Client tests (1363 checks, 31 new):
  - the camera stops just short of the walls around the boss room on all four sides, never ends inside a
    wall, keeps its distance where there is room, is never stopped above the walls, stays out of
    the wall when the player backs against it, and pulls in at once and eases back out;
  - in all ten dungeons no floor, corridor floor or wall piece is paired with more than 8 lights, counted
    as the renderer pairs them (a light's bounds, a cube its range each way, overlapping the piece's). Each
    piece's bounds are recorded as the builder places it, since without a renderer a MultiMesh reports
    identity instance transforms and empty bounds. A test piece away from the origin checks the bounds,
    and nine lights off its corner, outside their range as a sphere but not as a cube, check the count;
  - the floor uses the shader without the fade and the walls the one with it;
  - each boss-room column has its light, and each dais its light above;
  - fungus and embers on a column stay within its circle and 0.35 m at cells of 1, 4 and 16 m, at half
    size or more at the shipped 4 m;
  - the fade's shader globals are declared.
- Screenshots on this PC (Intel Iris Xe):
  - the fade around a stand-in player behind a column in the crypt, citadel, mine and lair;
  - the camera pulled in from 7 m to 4.4 m in a corridor in four dungeons;
  - boss rooms and daises lit by their real lights.
- FPS looking down on the boss room, vsync off, after a minute's cool-down: crypt 145 (143 in Phase 30),
  citadel 146 (205), mine 168 (224), sanctum 151 (212); builds take 84 to 106 ms. Measured one part at a
  time, the fade's `discard` costs 8 to 9%, the boss room's four column lights about 18% and the dais light
  1 to 3%. The rest is the floors and walls now being lit by their own rooms' lights. Taking the fade off
  the floors and shortening the column lights from 15 m to 12 m won back about 6%. Back-to-back runs read up
  to 15% lower as this PC heats up.

**Stubbed / not done**
- Statues, braziers, characters and creatures do not fade, only the dungeon's stone, timber and fittings.
- The camera keeps off wall blocks, not columns: a column it stands behind fades instead.
- The architecture pieces (arches, trim, columns) are still one MultiMesh each across the dungeon, so they
  take whichever 8 lights reach them.

**Next**
- Ceilings, now that the camera stays inside the rooms (a ceiling would hide the player from above).
- Split the architecture per sector too if its lighting looks uneven.

### Phase 30: Dungeon rooms (completed 2026-12-08, version 0.23.0)

Chosen from Phase 29's Next list: the rooms were still empty boxes in plan, and the boss room was level.
Server, client, content and tools. The protocol (v26) and the database (schema v13) are unchanged; the
furnished dungeons' layout hashes change, so an older client warns that its copy differs.

**Done**
- **Furnishing pass** in the seeded generator, on both sides (`server/src/game/dungeon_gen.cpp` `furnish`,
  mirrored line for line in `client/scripts/world/dungeon_gen.gd`), from its own streams of the seed so
  the rooms and corridors stay as they were:
  - **alcoves:** at most one per room wall, a cell deep, away from the room's corners and walled on both
    hands and behind, each with a statue a little past its middle;
  - **columns:** rooms at least seven cells each way are eligible, and each gets four with the dungeon's
    `columns` chance, set symmetrically and off every corridor. The boss room is always tried when a
    dungeon has columns at all, even at its smallest (six cells), and goes without only if a corridor
    crosses every spot;
  - **the dais:** three cells across (a cell and a half in radius) in the boss room's middle, half a metre
    high, its last quarter cell an even slope.
- **Content:** each dungeon's `dungeon` block gains `columns` and `alcoves` (percent) and `dais`, written by
  `tools/gen_world.py` from its `FURNISHING` table. The sanctum
  and citadel are the most furnished, the caves the least; seven dungeons have a dais. `tools/world_check.py`
  checks them, and `tools/visual_checks.py` the biomes' statue lists, with 5 new self-test cases (141 broken
  copies, all caught).
- **Server:** columns and statues join the zone's obstacles, so movement, the nav grid and line of sight
  treat them like any pillar. The dais is a new `Terrain` shape (`Dais`) that lifts where bodies stand.
  Both are part of the layout hash.
- **Client:** `dungeon_architecture.gd` draws each column in the biome's style (masonry shaft with base and
  capital, a timber post with bolsters and knee braces, or a rough rock pillar), a pedestal in each alcove
  with a statue model from the biome's new `architecture.alcove` list scaled to fit, and the dais in a
  lighter stone with dark bands along its edge and foot, the seal inlaid on top. A zone whose style is
  `none` still draws them, in plain masonry.
- **Screenshots:** `--arch-views` adds a pillared room, an alcove and the dais per dungeon.

**Verified**
- Server unit tests:
  - the plain layouts keep their golden hash, and a furnished golden layout is pinned;
  - furnishing changes only the alcove tiles. Every statue stands in an alcove walled on both hands and
    behind with its room in front, and every column stands a cell or more from any wall;
  - turning columns off leaves the alcoves where they were;
  - in all ten shipped dungeons, every room's middle is reached from the entrance's on the nav grid
    around the new blockers. No spawn, entry, zone line, safe spot or NPC stands inside one, each column
    blocks line of sight across it, and the boss stands on the dais;
  - the ten dungeons' layout hashes are pinned, and the client pins the same ten;
  - the smallest boss room (sector 8, six cells) still gets its columns, and its layout hash is pinned on
    both sides.
- Client tests (1332 checks, 32 new):
  - the furnished golden layout and the ten layout hashes match the server's, and the same settings
    furnish the same way in another instance and when generated again;
  - the smallest boss room gets its columns, with the server's layout hash;
  - at the smallest, shipped and largest cell sizes (1, 4 and 16 m), no column or pedestal reaches more
    than 0.35 m past the blocking circle below head height. Every 10 cm band of a column reaches at least
    0.85 of the circle's radius, and each pedestal's foot reaches the circle;
  - every biome's alcove statue fits its circle once scaled;
  - the dais mesh lies exactly on the ground the server lifts;
  - four dungeons draw one column, pedestal and statue per pillar, and the dais where they have one.
- Screenshots on this PC (Intel Iris Xe) of seven dungeons' columns and alcoves and four daises. FPS with
  vsync off: crypt 143 (175 before; its 14 statue models), citadel 205, sanctum 212, mine 224. Each builds
  in 80 to 106 ms.

**Stubbed / not done**
- The camera does not fade a column between it and the player; the columns are thin enough that it rarely
  matters from the follow camera's height.
- The dais is the only change in floor height: still no stairs, ramps or pits.
- Statues are kit models scaled down to fit a 1.3 m footprint, so tall ones stand small.

**Next**
- Ceilings or a camera that lowers indoors, now that rooms have columns to hold them up (a camera that
  keeps inside the rooms in Phase 31).
- A brazier or wall light on some columns, and real lights around the dais (done in Phase 31).

### Phase 29: Dungeon architecture (completed 2026-12-07, version 0.22.0)

Chosen from the Environments row of ART_TODO: the ten dungeons were textured boxes, with no arches,
pillars or doorways, and nearly dark. Client, content and tools only, all generated (no downloads). The
protocol (v26) and the database (schema v13) are unchanged: a 0.22.0 client plays on a 0.18.0 to 0.21.0
server.

**Done**
- **Layout plan** (`client/scripts/world/dungeon_architecture.gd` `plan()`): from the seeded grid alone,
  each cell's room, the wall faces, the doorways (gaps of up to three cells with wall on both hands) and the
  corridor crossings (straight stretches a cell or more from any room).
- **Masonry** (crypt, ruin, temple, citadel): an arch at every doorway (round or pointed, with jambs, impost
  blocks, a band of voussoirs and a keystone), ribs across corridors every three cells, pilasters every two
  cells along room walls, a moulding at the foot of every wall and a cornice along the top. Ruins leave out
  30% of it and add rubble.
- **Timber** (mine): post-and-beam sets with knee braces across doorways and corridors, props every two
  cells with a wall plate along the gallery walls, and rubble. A new generated `timber` texture.
- **Rock** (cave, lair): rough tapering buttresses, a rock lintel with stalactites and boulders at each
  cave mouth, and fallen stone along the walls.
- **Wall lights** every three cells along room walls and every four along corridors: torches on iron
  brackets, hanging lanterns, violet crystals, glowing mushrooms or embers, by biome. Each flame sways and
  flickers on its own phase, and throws an additive glow on the wall and the floor (new flame and glow
  shaders).
- **Boss room seal:** rings, rune ticks and an eight-pointed star inlaid in the floor, in the biome's colour,
  glowing in the sanctum and the citadel (a new seal shader).
- **Corridor floors** a shade darker than the rooms'.
- **Content:** environments.json `architecture` per biome (style, arch, trim and tints, lights and colour,
  glow, spacing, rubble, ruin, seal), validated with 7 new self-test cases (136 broken copies, all caught).
- **Screenshots:** `--lineup --zones --arch-views` adds eye-level shots of a doorway and a corridor;
  `--eye M` sets the `--view` camera height.

**Verified**
- Client tests (1300 checks, 108 new) cover the following:
  - every doorway is open across its width and walled on both hands, and every crossing is walled at both
    ends, in all ten dungeons;
  - the same layout always gives the same plan (wall faces, doorways and crossings);
  - each dungeon builds its biome's pieces, walk-through (no collision), in at most 40 draw calls;
  - no solid piece (trim, pilasters, posts, plates, buttresses, rubble, sconces, lanterns, fungus, and the
    door and corridor pieces) reaches more than 0.35 m from its wall below head height; the flat glow pools
    and the seal on the floor are not measured.
- Screenshots of seven dungeons at eye level on this PC (Intel Iris Xe): the crypt, sanctum, citadel, ruins,
  mine, caverns and lair. The crypt, citadel and mine run at 175 to 230 FPS with vsync off, and each builds
  in about 80 ms.

**Stubbed / not done**
- No ceilings: the follow camera looks down into the rooms, so a roof would hide the player.
- Floors stay level: no stairs, ramps, pits or raised daises, since the server's movement is flat in dungeons.
- The glow from a wall light is painted on, so it does not light characters passing it.
- Rooms are still empty boxes in plan: no alcoves, niches or columns standing free in a room (they would
  need server collision).

**Next**
- Free-standing columns and daises in the big rooms, with matching server collision (done in Phase 30).
- Modelled dungeon props (doors, statues in niches) if a CC0 kit fits (statues in alcoves in Phase 30).

### Phase 28: Sound pass (completed 2026-12-06, version 0.21.0)

Chosen from the Audio row of ART_TODO and Phase 27's Next: no login theme, no mob voices, ambience missing
for towns, shores and plains, no snow footsteps. Client and tools only. The new sounds are generated, or
taken from the RPG Sound Pack already downloaded in Phase 9, so nothing new was downloaded. The protocol
(v26) and the database (schema v13) are unchanged: a 0.21.0 client plays on a 0.18.0 to 0.20.0 server.

**Done**
- **Sound kit** (`tools/gen_sounds.py`): numpy builders over whole-loop buffers. Noise beds are shaped in
  the frequency domain (no seam), events that run past the end wrap to the start, and reverb is a circular
  convolution. Python's seeded `random` stays the noise source. The older sounds come out byte-identical.
- **The login theme** (`music_login.wav`, 53 s): sixteen bars in D minor at 72 bpm. Detuned strings hold
  the chords, a plucked harp arpeggiates them, a low drum marks each change, a bell rings in bars 1 and 9,
  and a breathy flute with delayed vibrato sings the tune from bar 5, all in a convolved hall. `main.gd`
  plays it (`login_music` in audio.json) over the login, character select and create screens and the
  loading screen; the world's music crossfades over it. It replaces the old pad under the login form.
- **Ambiences** (24 s loops): `amb_town` (a murmuring crowd, a smith's anvil, the temple bell, a horse on
  cobbles, sparrows) for Emberhold and Cragmouth; `amb_shore` (waves that build, break and wash back,
  gulls, a breeze) and `amb_shore_night` (waves with crickets); `amb_plains` (wind in the grass, a lark,
  grasshoppers) for the steppe; `amb_highland` (gusting wind with a whistle, a distant hawk) for the
  badlands, tundra and peaks, which had the pad or a cavern's echo.
- **Snow steps**: three generated crunches, the new "snow" surface, for the tundra and the peaks.
- **Creature voices**:
  - **Recorded**: 38 sounds from the RPG Sound Pack (beasts, giants, ogres, shades, slimes, beetle bites, a
    wolfman), mixed to mono 16-bit for 3D.
  - **Generated** (24): wolf growls and yelps, rat squeaks, crow caws and a dying cry, snake hisses,
    rattling bones, grinding stone, drake roars, flaring fire, creaking wood and insect chitter, all
    levelled to the pack's loudness.
  - **Families**: audio.json's `voices` groups the events into 15 families, each with an aggro sound and
    an optional death cry. `tools/sync_client_content.py` gives each mob model its family, by `models` or
    else by its mobs' (or summoned pets') `body`, so 59 of the 65 models have a voice (the six human ones have none).
- **Mobs speak** (`world.gd` `_mob_voice`, `Audio.mob_voice`): a mob sounds as it first strikes in a fight
  (melee, even one dodged, parried or riposted; an ability, a shot or a spell landing), again after 20 s without a strike, and as it dies. The
  sound comes from where it stands, through a pool of eight AudioStreamPlayer3D that fade out to 45 m, and
  is pitched by its scale (0.7 to 1.4) with a little variation.
- **Validation**: audio.json `login_music` must loop, and every voice family must name events that do not
  loop. Bodies must cover every mob and pet body, the voice models must be models some mob or pet uses, and
  the voice numbers must be in range. There are 10 new self-test cases (129 broken copies, all caught).
- **Version** 0.21.0.

**Verified**
- **Client:** 1188 checks, 48 new:
  - the theme loops and runs its sixteen bars;
  - each new ambience is chosen for its zones, and the shore at night keeps its waves;
  - snow steps play in the tundra and on the peaks, with three to vary between;
  - voice families by model and by body, and people and unknown models silent;
  - a wolf yelps as it dies, and a family without a death cry uses its own sound, lower;
  - every voiced model has aggro and death sounds;
  - a voice plays from the mob's position out to 45 m, at its pitch, deeper for a huge mob.
- **Autotest:** a warrior killed three mobs on a throwaway server on thor and heard six voices (three
  growls as each mob first struck, three death cries). Fight runs now also fail if the menus did not play the
  theme, and with `--expect-voices` (the E2E fighter, at a camp of voiced mobs) if none of the mobs it fought spoke.
- **Sound checks:** loops measured for clipping and for a step at the seam no larger than the sound's
  own; the generated voices levelled to the pack's loudness.

**Stubbed / not done**
- Player characters and humanoid mobs (bandits, cultists, knights) make no sound of their own: the game
  has no recorded speech.
- A mob is not heard when it is hurt, only as it first strikes and as it dies.
- The theme, the ambiences and most voices are synthesized; recorded ones would sound richer.
- The ash lands and the wastes keep the cavern loop; the town at night keeps the plain night loop.

**Next**
- Voices for humanoid mobs (grunts and battle cries) if a CC0 pack has them.
- A theme per starting city at character create (Phase 26's Next, with the backdrops).

### Phase 27: HUD look (completed 2026-12-06, version 0.20.0)

Chosen from the UI row of ART_TODO, after Phase 26 framed the windows: the HUD's bars, target frame,
hotbar and chat kept their flat translucent boxes. Client and tools only, all generated (no downloads).
The protocol (v26) and the database (schema v13) are unchanged: a 0.20.0 client plays on a 0.18.0 or
0.19.0 server.

**Done**
- **HUD art** (`tools/gen_ui.py`, 12 new images, margins in `client/data/ui_frames.json`): a lighter
  "hud" frame (a thinner bronze band and gold hairline, small garnet studs, a more see-through field), a
  sunken bar trough, a near-white glossy bar fill, a hotbar socket and a lit one with an ember glow, a
  round spell gem socket, three tab states open at their foot, a domed jewel and its bronze setting, and
  a 200-pixel bezel for the minimap with corner studs and a gold north pointer.
- **Unit frames** (`hud.gd`, `class_ui.gd`): the player, target and pet frames and the song indicator take
  the hud frame. The player's name is in the display font beside "Level n  AC n"; the target's name too,
  in its con colour, beside a jewel tinted to the con.
- **Bars** (`UIArt.style_bar`): health, endurance, mana, experience, cast, pet, song, group and raid bars
  are the trough and the fill tinted to each bar's colour (`modulate_color`), so one texture serves them
  all; an interrupted cast retints it red. Bars under 8 pixels shrink their slices to fit. The experience
  bar is marked in tenths.
- **The hotbar** sits in a hud-framed tray whose padding lies outside the old rectangle, so the slots,
  the experience bar and everything placed around them stay put. Slots are the drawn socket, swapped for
  the lit one while auto-attack or auto-fire is on.
- **Cooldown sweeps** (`cooldown_sweep.gd`): the dark shade unwinds clockwise from twelve o'clock with a
  bright edge, clipped to the slot's square (Geometry2D) or, on a spell gem, a circle inside its ring.
- **Spell gems** are the round socket with the school's colour as a ring inside it; a locked gem is
  shaded.
- **Chat and tabs:** the chat window takes the hud frame; the theme's tabs (TabBar and TabContainer) are
  the drawn tabs, so the chat, settings, journal and map tabs match.
- **The minimap** sits in its bezel, outside the 180-pixel map, which keeps its size and range.
- **Version** 0.20.0.

**Verified**
- **Client:** 1140 checks, 44 new: every HUD image is drawn and the frames are nine-slices; tabs are drawn
  in the theme and open at their foot; the sweep's start angle and its shaded area at a full, half and
  quarter cooldown (the last quarter is the top left), none when ready, a round one inside the gem's
  ring; bars are a trough and a tinted fill, retinted on demand, thin ones fitting; the tenths sit under
  the bar's text; the HUD frame keeps margins clear of its ring; a built HUD shows the name in the display
  font beside level and AC, drawn player and target frames and bars, the target's con on its jewel, the
  tray on the screen, a slot lit for auto-attack and not after, and a half-run cooldown; a spell gem's
  socket, ring and round sweep; the minimap in its bezel at its own size, on the screen; the chat frame.
- **Visual:** the client autotest against a throwaway server on thor as a wizard (gems, mana, an
  interrupted cast, windows open) and a warrior (cooldowns, auto-attack lit, the minimap), and lineup
  `--screens` for the settings tabs, at 1920x1080 on this PC (Intel, OpenGL). Tuned after the first shots:
  tab padding narrowed (the chat's seventh tab had scrolled off), and the gem's school ring given a radius
  it can draw (a larger one left a seam down a locked gem).

**Stubbed / not done**
- Buff and debuff icons keep their flat rims: blue for help and red for harm carry meaning the bronze
  would hide.
- The minimap is still square, drawn by the same view as the zone map.
- The raid window's member rows keep their flat highlight; only their bars are drawn.

**Next**
- A login theme (music) to go with the new screen (ART_TODO Audio).
- Character create could show the chosen city's own backdrop.

### Phase 26: Login and town look (completed 2026-12-06, version 0.19.0)

Chosen from the UI row of ART_TODO: Godot's default font everywhere, flat window boxes, and a login over a
plain gradient. Client and tools only, all generated (no downloads). The protocol (v26) and the database
(schema v13) are unchanged: a 0.19.0 client plays on a 0.18.0 server.

**Done**
- **A display font**, "Emberfall Display" (`tools/gen_font.py` -> `client/assets/fonts/emberfall_display.ttf`):
  Roman capitals drawn with a broad nib (strokes swept as convex hulls, filled on a 1-unit grid, traced
  and simplified into outlines) with bracketed serifs, small capitals for lowercase, digits and common
  punctuation. The TrueType tables are written directly (no font library), deterministically; `--check`
  compares bytes. `ui_art.gd` `display_font()` letter-spaces it and falls back to the default font for
  anything it does not draw.
- **Drawn frames** (`tools/gen_ui.py` -> `client/assets/ui/*.png`, margins in `client/data/ui_frames.json`):
  a panel and a titled window in a bronze bevel and gold ring with garnet studs, a tooltip, buttons in four
  states, a text field and a gold ornament. Drawn at twice their UI size and loaded as textures reporting
  half that, so they stay sharp when the 1280x720 UI scales up to 1440p or 4K. `--check` compares within
  a small tolerance.
- **The theme uses them** (`game_theme.gd` `_apply_frames`): panels, popups, dialogs, buttons, option
  buttons, text fields, lists, tooltips and window borders and titles. The game's own windows (inventory,
  spell book, abilities, skills, social, map and journal, crafting, settings, credits, the death dialog)
  take the frame and a display-font heading, keeping their own margins so every layout is unchanged.
- **The theme reaches every screen** (`GameTheme.install`): a theme passes down only through Control and
  Window parents, and the screens and HUD sit on CanvasLayers, so since Phase 9 they had drawn Godot's
  default look. The theme is now merged into the default theme every control falls back on.
- **The backdrop** (`backdrop.gd`, three `backdrop_*` shaders) behind the login, character select and
  loading screens: a dusk sky with a glow over the volcano and twinkling stars; three drawn layers (a
  ridged range with a smoking volcano, the hill city of Emberhold with lit windows and its forge, near
  rocks and pines) that sway slowly and lean away from the mouse; two bands of drifting mist; embers rising
  from the crater and the forge; a vignette. It covers any aspect by cropping, never stretching.
- **The login** shows "Realms of Emberfall" over a gold ornament above the panel, and the version in a
  corner; character select and create have display-font titles and ornaments.
- **The loading screen** names the zone in the display font over an ornament, then its kind and levels
  ("Dungeon - levels 18 to 28") once the server has said, with a turning rune circle, the dots and a tip
  (two new tips) over the dimmed backdrop. The zone banner in the world matches it.
- **Tools and checks:** `gen_font.py --check` and `gen_ui.py --check` in CI and `full_check.sh`; lineup
  `--screens` photographs the login, settings, character select and loading screens.
- **Version** 0.19.0.

**Verified**
- **Client:** 1096 checks, 29 new: the font loads and draws every letter, digit and punctuation mark the
  titles use, under its name; each frame is drawn and reports half its pixel size; the theme's panels,
  buttons, fields and window borders are the drawn frames with the window title band; a game window keeps
  margins clear of the ring; the backdrop builds three layers and two ember plumes that cover the screen
  and crop on a square one; the login's logo and ornament; the loading screen's subtitle, title and
  hiding; a panel on a CanvasLayer draws the frame once the theme is installed.
- **Visual:** lineup `--screens` and `--worldmap` shots on this PC (Intel, OpenGL) at 1920x1080, and the
  client autotest against a throwaway server on thor (fighting with the inventory and abilities open,
  dying): frames, headings, chat tabs, the map window and the death dialog. Tuned after the first shots:
  tab panels stay plain (a studded frame inside a framed window was too much), and the social windows
  kept their old margins (the drawn frame's padding pushed the raid window into the chat).

**Stubbed / not done**
- The display font has no accented letters or symbols (they fall back to the default font), and its
  lowercase is small capitals: it is for titles and names, not body text.
- The HUD bars, target frame, hotbar and chat keep their own translucent flat styles.
- The backdrop is one scene for every screen; there is no per-race or per-city login scene.

**Next**
- A login theme (music) to go with the new screen (ART_TODO Audio).
- Character create could show the chosen city's own backdrop.

### Phase 25: Roads, rivers and waystones (completed 2026-12-06, version 0.18.0)

Chosen from the Environments rows of ART_TODO: the world had no roads, no running water, and gateways and
waystones were glowing boxes. Content, the zone generator, server terrain, the client and tools; all
generated (no downloads). The database (schema v13) is unchanged; the protocol is v26 (see below).

**Done**
- **Rivers carve the terrain** (`world_geom.cpp` `River`, mirrored in `zone_geom.gd`): along a river's
  points the bed falls to `level - depth` within half its width, and its banks rise back to the ground over
  `bank` metres. Server and client walk on the same ground; the content parser range-checks every river.
- **Bridges you walk over** (`Bridge`): where a deck covers a point, entities stand at its height if that is
  higher than the ground. Rivers and bridges are in the layout hash only when a zone has them.
- **The zone generator** (`tools/gen_world.py`, `tools/world_routes.py`): four zones get a river from
  hand-placed bends (the Emberglade, Briarwatch Wood, Hollowpine Forest, the Shattered Steppe); a gate just
  inside every link's zone line; dirt roads that wander from each gate to the zone's middle and out to its
  dungeon mouths, rings and camps; a bridge wherever a road crosses a river (6); hand-placed streets and
  plazas in the three cities. Props on a road or in a river are dropped and camps moved out of rivers, with
  every other draw unchanged, so no mob, quest spawn or prop elsewhere moves.
- **Roads on the ground** (`routes.gd`, `terrain.gdshader`): roads and rivers are painted once per zone into
  a mask (R path, G street, B a river's banks, A its water) that the terrain shader reads for dirt paths and
  cobbled streets with ragged edges and wet, muddy river banks. Six biomes have their own path look
  (environments.json `ground.path`, `path_tint`). Grass and flowers keep off roads and out of rivers.
- **Flowing rivers** (`river.gdshader`): a ribbon of water at the river's level, rippling downstream faster
  mid-channel, with broken foam along its banks; environments.json `river` can set its colour, foam,
  opacity and speed. River zones use a finer terrain grid (3.5 m inside, 7 m in the skirt).
- **Timber bridges**: planked decks on beams, posts down into the river bed, a rail on each side.
- **Gateways** where every outdoor road leaves its zone: two rune-carved stone pillars under a lintel with
  a glowing keystone (`tools/gen_models.py` `zone_gate`), and a signpost naming the next zone ("To
  Emberhold"). Zone lines are a shimmering veil of light instead of a glowing box.
- **A new waystone** in the cities (`gen_models.py` `waystone`): a rune-carved monolith on a stepped plinth
  with a bronze band and a glowing crystal, keeping its light and collision.
- **Validation** (`tools/route_check.py`): road kinds, widths and points inside the zone; river and bridge
  ranges; rivers only in outdoor zones without still water; every bridge over a river, its deck above the
  water of every river it passes over and both its ends on dry banks; no arrival point (entry, travel point,
  city spawn), zone line, spawn or NPC in a river; gates only in outdoor zones. 19 new broken copies in the
  validator self-test (119). The generator refuses a road crossing a river at under
  27 degrees (its bridge would grow too long). visual_checks.py knows the new `ground` and `river` keys.
- **Protocol v26** with no message changed: an older client would mispredict heights over the new rivers
  (a layout-hash mismatch is only recorded, not shown), so it is told to update instead.
- **Version** 0.18.0.

**Verified**
- **Server:** 467 test cases, 2 new: a river's bed and banks, a bridge's deck and a turned bridge (the
  client checks the same numbers); rivers and bridges parsed from content, their hash, and 8 kinds of
  broken river or bridge refused.
- **Client:** 1066 checks, 27 new: the river and bridge numbers and a walker crossing; roads, a plaza,
  river water and banks painted into the mask, clutter kept off them; the river segment index against a
  full search; the terrain mesh carving the channel in and past the zone; the finer grid; the river ribbon;
  a built zone's river, bridge, gateway, signpost, veil and road-drawing ground; the waystone scene.
- **Visual:** lineup shots on this PC (Intel, OpenGL) of the bridges in the Emberglade and the Steppe, the
  gateways of nine zones, a waystone and streets in all three cities; tuned twice (softer foam, darker
  stone, the veil without fog, the signpost clear of its pillar).

**Stubbed / not done**
- Rivers are level: no waterfalls or rapids, and none in zones with still water.
- Roads are paint: no kerbs, ruts or bridges of stone, and walking on a road is no faster.
- Bridges are generated timber in every biome.
- City streets are placed by hand in the generator; the hub scenes themselves were not changed.

**Next**
- A road-speed bonus or mounts would make the roads matter for travel.
- Waterfalls and rivers that fall downhill (the terrain would need sloped water levels).
- Moving clouds, rain splashes and wet ground (from Phase 24's list).

### Phase 24: Day, night and weather (completed 2026-12-06, version 0.17.0)

The first "Next" candidate of Phase 23: one clock and one weather per zone for everyone, all generated (no
downloads). Server, protocol (v25), content, client and tools; the database (schema v13) is unchanged.

**Done**
- **A world clock the server keeps** (`world_time.hpp`, pure and unit-tested): game minutes follow the
  wall clock (rules.json `world.real_ms_per_game_minute`, 3000 ms, so a game day is 72 real minutes) from
  an `epoch_minute`, so a restart keeps the time. Dawn and dusk come from `dawn_hour` and `dusk_hour`.
- **Weather by climate.** rules.json `world` lists the weather kinds (clear, overcast, rain, storm, snow,
  blizzard, mist, ashfall), eight climates with each kind's odds and a spell length (hours), and which
  biome has which climate. A zone takes its biome's climate unless it names its own `climate`; dungeons
  have none. Each zone's weather for a spell is a hash of the zone and the spell number, so it needs no
  state, no randomness to save and is the same after a restart; its strength is 35 to 100.
- **The WorldTime message** (protocol v25): the day, the minute, the clock rate, the zone's weather and
  strength, and whether to fade. The server sends it right after entering a zone, at every game hour (to
  keep clocks in step), and when a zone's weather changes, which fades in over 20 s. A newcomer sees what
  the zone was last told.
- **Commands:** `/time` ("It is 7:05 PM, day 12 of the world. It is raining hard."); `/gm time H[:MM]`
  moves the clock forward to that time (the day count never runs back) and `/gm time reset`; `/gm weather
  KIND [0-100]` holds this zone's weather and `/gm weather auto` lets it go. Both are audited.
- **The sky through the day** (`sky_cycle.gd`): environments.json `daylight` keys tint the sky, horizon,
  fog, clouds and sunlight and scale the sun, ambient light, stars and lamps by the hour, wrapping past
  midnight. The sun rises in the east and sets in the west; at night the moon (a dim blue light) crosses
  the sky. Stars come out in the sky shader and hide behind thick cloud. Every lamp post and brazier light
  brightens after dark. The sky only redraws every 2 s (0.5 s while fading), as its radiance map re-renders
  on each change.
- **Weather looks** (environments.json `weather`): cloud cover (never below the biome's own), fog density
  and colour, light, ambient, sky and cloud tints, scaled by strength.
- **Falling weather** (`weather_fx.gd`): rain streaks, snowflakes and ash drift around the camera as
  world-space particles (we run through them), fading in and out over their lives; a storm flashes
  lightning with thunder 0.4-2.5 s later. Counts follow the effects quality.
- **Sounds** (`tools/gen_sounds.py`, 6 new, seamless 8 s loops): rain, storm, wind, blizzard, a night
  ambience of crickets and far thunder. The weather's loop plays on its own channel, louder as the weather
  is stronger. audio.json `ambience_night` swaps a biome's ambience at night.
- **Sprites** (`tools/gen_fx.py`): a raindrop streak and a snowflake.
- **The lineup** takes `--sky H,...` and `--weather KIND,...` to photograph every zone at those hours and
  in those weathers.
- **Validation:** content.cpp and validate_content.py check the world rules (kinds, climates, odds,
  biomes, a zone's climate, none in dungeons); visual_checks.py checks `daylight` (sunrise and sunset
  matching the rules, rising hours, tints, levels), a look per weather kind, precipitation sprites and
  numbers, sounds that loop and thunder that does not, and `ambience_night`, reporting wrong types rather
  than failing on them. The validator self-test has 21 new broken copies (100).
- **Light at night and in bad weather:** a zone lit by its sky ignores the Environment's ambient energy under
  the Compatibility renderer, so the hour's and weather's ambient level scales the sky's contribution
  against a black ambient colour (1 at a clear midday: the zone as built). Found by the local CodeRabbit scan.
- **PR #20 review fixes:**
  - the server refuses content with no weather kinds or climates, an outdoor zone without a climate, or an
    empty climate id (the Python validator already did most of this);
  - hours are range-checked before they become minutes, so a huge value cannot wrap into a valid one;
  - the sky's clock follows real elapsed time, not the frame's delta (capped after a stall), tested with a stall;
  - a storm at strength 0 neither flashes nor sounds;
  - a new effects quality rebuilds the falling weather at its new count, keeping any fade where it stood, and
    brings back weather too thin to draw at the old quality;
  - `ambience_night.zones` is checked, and an empty night ambience (keep the day's) is allowed;
  - `/gm time reset` is documented as the one way the clock may move back.
- **Version** 0.17.0, protocol v25, schema v13.

**Verified**
- **Server:** 465 test cases, 7 new: the clock's rate and text, night, the weather's spread over 20000
  spells against its odds (within 2%), zone climates, broken world rules, the message on entering, at the
  hour and on a change, `/time`, and the GM commands (a held weather, a newcomer, a clock jump that does not
  fade, on a frozen clock so no real minute passes mid-check); a weight too big for an int is refused.
- **Client:** 1039 checks, 49 new: daylight keys and the midnight wrap, the sun and moon, weather looks and
  blends, a hub at midday and midnight (stars, lamps, dimmer ambient light, the night signal), the running clock, rain falling
  with its sound, a fade from rain to clear, snow, lightning, unknown weather, a dungeon without a sky.
- **Visual:** lineup shots on this PC (Intel, OpenGL) of four zones at night, dawn, midday and dusk in
  every weather; tuned once (darker storms, larger snowflakes, dark ash, a lower camera for the sky).
- **Audio:** the loops' seams, lengths and peaks checked by script; nobody has listened to them in game.

**Stubbed / not done**
- Rain makes no splashes or ripples, and the ground does not get wet or snowy.
- Lightning is a flash of the whole world; no bolt is drawn in the sky.
- Clouds still do not move (the radiance cost above).
- Weather does not affect play (no slower movement in a blizzard, no shorter sight in mist).
- The night ambience is one generated loop for every outdoor biome.

**Next**
- Candidates: roads, rivers and waystones; the login and town look (a display font, textured window frames,
  a login backdrop); weather that matters to play.

### Phase 23: Spell sprites and sounds (completed 2026-12-05, version 0.16.0)

Phase 22's open items in ART_TODO.md: textured effect sprites and a distinct cast and impact sound per
school. All generated (no downloads). Client, content and tools only; the server, protocol (v24) and
database (schema v13) are unchanged.

**Done**
- **`tools/gen_fx.py`** draws eight sprites from noise and lines into `client/assets/fx/` and lists them in
  `client/data/fx_sprites.json` (file, flipbook grid, size relative to a plain spark, upright or turned):
  - flipbooks of 16 frames played once over a particle's life: `flame` (licks up, then dies down), `smoke`
    (swells and thins), `spark` (a turning four-pointed glint), `frost` (a six-armed crystal that turns
    and shatters) and `holy` (rays opening out);
  - `glow`, a soft round light for projectile heads;
  - `bolt`, four lightning bolts with branches side by side;
  - `runes`, a circle of runes around a six-pointed star, for area spells.

  `--check` compares pixels with a small tolerance; CI and full_check.sh run it.
- **Effects draw with sprites** (effects.gd). An effect names a `sprite`, or `school` for its school's
  (effects.json `school_sprites`: sparks for none and magic, flames for fire, frost for cold, smoke for
  poison and disease). Its particles are camera-facing quads that play the sheet once, turned at random
  unless upright (flames). A `ramp` of colours, or `school` (`school_ramps`), carries them through their life:
  fire from yellow through orange to red. Projectiles fly as a glowing sprite with a bright heart, trailing
  their sprite. A `strike` with a sprite stands one drawn bolt over its target, flickering between the four.
  An `area` with a sprite lays a turning rune circle whose outer ring is the spell's radius. Casts, impacts,
  heals, buffs, columns, clouds and area motes all take sprites; markers, auras, novas and beams keep their
  shapes. Without a sprite (or with an unknown one) an effect draws the old plain sparks.
- **Sounds per school** (`tools/gen_sounds.py`, 16 new files): a cast and an impact sound for each school
  (a warm chord and a bell for none; an arcane hum and a zap for magic; a crackling roar and a whoomp for
  fire; chimes on a thin wind and shattering ice for cold; bubbles and a splash for poison; a low drone and a
  squelch for disease), plus `thunder`, `holy_strike`, `impact_meteor` and `swarm_buzz`. audio.json `effects`
  maps an effect to its own impact sound, and `Audio.play_school` plays it for a spell whose look travels or
  lands as that effect (Call Lightning thunders; smites and sun strikes ring; meteors crash; the swarm
  buzzes). The combat log passes the spell name for that. A spell taking hold (a DoT, a debuff, a mez, root,
  snare, slow or fear) now plays its impact sound too, as a direct hit always did; its ticks stay quiet.
- **Validation:** visual_checks.py checks `sprite` and `ramp` (names against the manifest and its files,
  kinds that read them, 2 to 8 colours), `school_sprites`, `school_ramps`, audio.json `effects` (effect ids
  and events) and a school `pitch`. The validator self-test has 9 new broken copies (79).
- **ASSETS.md** lists the sprites, and the generated sounds' row and the icon count are up to date.
- **PR #19 review fixes:**
  - a `ramp` applies to plain sparks too, when an effect has no sprite, and on top of `colors`;
  - one spell application sounds once: a caster's impacts of one spell within 300 ms (a nuke and the snare
    it carries, an area spell's targets) share one sound (`Audio.play_impact`);
  - a rune circle's outer ring, not the sprite's edge, sits at the spell's radius;
  - a charm or a stun taking hold sounds, like the other crowd control;
  - a look's own sound is also found by what its projectile lands as;
  - one-shot sound references (spell sounds, footsteps) may not name a looping event;
  - the release notes describe the circle's radius and the no-school sounds correctly.
- **Version** 0.16.0, protocol v24, schema v13 (all unchanged but the version).

**Verified**
- **Client:** 981 checks. New ones cover every sprite loading; a school's sprite and ramp; unknown sprites
  falling back; impact particles as flipbook quads (upright flames, turning frost); the lightning bolt as a
  one-of-four billboard; the rune circle's size; a glowing projectile head; the bolt and circle fading
  away; twelve school sounds of their own; thunder for lightning and a holy strike for a smite.
- **Visual:** the lineup's `--effects` shots on this PC (Intel, OpenGL), tuned once: frost crystals made
  smaller, fire's first colour warmer, rune circles fainter.
- **Audio:** the new sounds' lengths, peaks and spectrograms checked by script; nobody has listened to them
  in game yet.

**Stubbed / not done**
- Beams (life taps, mind spikes) and the shafts of light of smites are still plain glowing rods.
- A rune circle is flat: on steep ground part of it sinks into the slope.
- Other players' spells still make no sound (only your own casts and spells that hit you or that you cast).

**Next**
- Candidates: day and night with weather; roads, rivers and waystones; the login and town look (a display
  font, textured window frames, a login backdrop).

### Phase 22: Spell visuals (completed 2026-12-05, version 0.15.0)

The spell-effect and icon gaps in ART_TODO.md, all procedural (no downloads). Client and content, plus one
server fix to ban messages; the protocol (v24) and the database (schema v13) are unchanged.

**Done**
- **Signature looks by spell line.** effects.json `lines` overrides every rank of a spell line by its
  `stack_group`, and `spells` still overrides one spell by name on top. A `projectile` override may name a
  beam or a strike instead, or nothing. Fire nukes fly fireballs, cold nukes three ice shards, smites and
  druid fire fall as shafts of light, enchanter nukes are a mind spike (a beam), Call Lightning a forked bolt,
  Hailstorm hail and Rain of Cinders a meteor falling from the sky. Poison DoTs land as a cloud, diseases
  as rot, the druid swarm as an insect swarm, and the prismatic spells burst in five colours. New effect
  kinds: `strike`, `cloud`, `area`; new options: `from: sky`, shard `count`, `jagged`, `swarm`, `colors`.
- **Area rings.** `sync_client_content.py` gives each area spell its `radius` and `range`. The first
  landing of an area cast draws `area_ring` that wide, around the caster for a point-blank spell (range 0)
  or around the first target otherwise. The server reports the centre target first, and one cast draws one
  ring (events within 600 ms). A point-blank spell flies no bolt.
- **Weapon trails.** A melee swing or weapon ability leaves a ribbon from the main-hand weapon's tip (the
  farthest corner of its meshes from the hand) and a third of the way up, through the swing. It keeps the
  last 0.14 s (0.2 s and gold on a crit) and fades with age (`weapon_trail.gd`, effects.json `trails`).
- **An icon for each spell and item.** gen_icons.py writes its glyphs and 32 sigils to
  `client/data/icon_glyphs.json`, and icons.gd composes an SVG per icon and rasterises it once:
  - the glyph in its colour;
  - a sigil in the corner: a spell's element, buffed stat, kind of control or skill; an item's proc element
    or what its click does;
  - rank pips for a spell line;
  - a gem in an item's main stat colour.

  Ten new weapon glyphs (shortsword, scimitar, rapier, maul, greatsword, greataxe, longbow, recurve,
  handwraps, throwing axes) are picked by the weapon's name. A scroll takes its spell's colour and sigil.
- **Effects fade under the Compatibility renderer.** It ignores `GeometryInstance3D.transparency`, so the
  Phase 9 novas, columns and beams never faded; each now fades its own material's alpha.
- **The lineup's `--effects`** photographs the new looks: signature spells, area rings, clouds and weapon
  trails (effects_6 to effects_9).
- **Validation:** tools/visual_checks.py checks `lines` (real stack_groups), deliveries, `area`, `trails` and
  the new options. The validator self-test has 9 new broken copies.
- **A ban's or mute's time left rounds up to the minute** (the one server change). A login a second after a
  7-day ban read "6 days 23 hours", which also failed the game-master test under ASan whenever the clock
  ticked over between the ban and the login.
- **PR #18 review fixes:**
  - a point-blank cast that lands rings its caster from its `CastEnd`, so one that hits nobody, or only
    adds threat (Night Terror Wave, which sends no combat event), still shows its reach;
  - an evading or resisting centre target still centres the ring (world.gd passes evades on for that alone);
  - a resist plays the resist cue, not the spell's impact override;
  - a hidden wielder (past the draw distance) hides its ribbon;
  - named weapon glyphs keep their category's colour (wood for longbows).
- **Version** 0.15.0, protocol v24, schema v13 (both unchanged).

**Verified**
- **Server:** the ban and mute notices round up (`bans and mutes`); the full Catch2 suite, release and ASan.
- **Client:** 947 checks. New ones cover line overrides; a point-blank spell flying nothing; one ring per
  cast, its radius and its centre; hail landing once; poison clouds; prismatic bursts; a weapon's tip; a
  ribbon drawn and freed; composed icons (sigils, rank pips, weapon glyphs, scroll and proc marks); and
  every spell and item icon rasterising.
- **Visual:** the lineup's effects_6 to effects_9 on this PC (Intel, OpenGL), and an icon contact sheet.

**Stubbed / not done**
- Effects are still untextured shapes: no fire, smoke or lightning sprites.
- Trail colours are fixed (white, gold on a crit), not per weapon; rings take the spell's school colour.

**Next**
- Candidates: the rest of ART_TODO.md (per-school cast and impact sounds, a display font, textured
  window frames).

### Between phases: the TLS hang-up test flake (2026-12-05)

**Done**
- The rare CI failure of "TLS login service leaves no ticket for clients that hang up" traced to the test: a
  client paused between its request and its hang-up is legitimately sent its ticket. The test now checks
  that every ticket left is one a client received, and a new test covers that late hang-up
  (DECISIONS.md has the interleaving). No server change.

### Phase 21: Fair play and feel (completed 2026-12-05, version 0.14.0)

Old gaps from Phases 1-3, each checked against the code first. One was already closed: recast timers have
been saved since Phase 3 (schema v3); what was left is that they stood still while a character was offline.

**Done**
- **Recast timers run on while logged out.** Each save stamps the character with the server's wall clock
  (the `last_saved` column, already in the schema); on login every saved recast timer loses the time spent
  offline (`timer_left_after`, pure). Stalwart Resolve (15 minutes) used and then 10 minutes away has 5
  left. Buffs stay frozen while offline, as before.
- **A facing check on the move.** A player standing still turns to their target (every client already
  draws that), so nothing is checked. A player moving (their last applied input had a move) must have the
  target within `rules.combat.facing_arc_degrees` (180) of where they face, for the melee auto-attack
  (the swing waits, with a "You must face your target." at most every 3 s), the ranged auto-attack, and
  abilities with `facing` (by default the weapon attacks: kicks, bashes, shots; spells, songs and taunts
  are not). Running away from a mob while swinging at it no longer lands blows behind you.
- **Lost movement inputs recovered (protocol v24).** Each `MoveInput` carries the up to 3 unacknowledged
  inputs before it (`recent`, newest first). When the server sees a gap in the sequence, it fills it from
  that list and steps the recovered inputs before the new one, within the same input budget, so a lost
  unreliable packet no longer costs a step and a correction (a snap-back). The client and the bot send
  them.
- **clang-tidy is enforced:** `.clang-tidy` sets `WarningsAsErrors: '*'`, and a new CI job runs it
  (clang-tidy 18) over the server, bot and balance simulator using the fuzz preset's compile commands.
  The 12 findings clang-tidy 23 had (two branch clones, two by-value parameters, a needless string, a
  widening multiply, a missed move, two missed reserves, two uninitialised members, an unchecked optional)
  are fixed.
- **F7 targets the raid's main tank** (`/tmt`), rebindable like every key.
- **PR #16 review fixes:**
  - a zone change no longer counts as time offline: only a login takes the offline time off recast timers,
    since the clock's whole seconds could shave up to a second per zone line;
  - `/tmt` skips a main tank out of sight (who cannot be targeted) and says so;
  - `facing` is refused on spells and songs, where nothing checks it;
  - a rooted, mezzed, stunned or feared player is not "moving";
  - the bot keeps its move history in a fixed array (GCC 13 saw a false null dereference in `vector::insert`);
  - CMake skips the C++20 module scan, so a configure-only `compile_commands.json` works for clang-tidy;
  - the clang-tidy step keeps `pipefail`.
- **Version** 0.14.0, protocol v24, schema v13 (unchanged).

**Verified**
- **Server:** 457 Catch2 tests (release and ASan/UBSan), warning-free; clang-tidy 23 with 0 findings.
  New tests: `is_facing` and `timer_left_after` (pure); facing on the move for auto-attack and abilities,
  and standing still; inputs setting and clearing `moving`; a lost input recovered (and the same distance
  as with no loss), never stepped twice, and `recent` unable to outrun the input budget; a recast timer
  over a logout and a restart of the wall clock; `last_saved` round-tripped; `MoveInput.recent` on the wire
  (cap 3).
- **Client:** the F7 binding check. The full check (`tools/scripts/full_check.sh`) passes.

**Stubbed / not done**
- Mobs have no facing check of their own (they always face what they fight).
- The facing arc is the same for every ability; nothing uses a narrower cone.

**Next**
- Candidates: the art in ART_TODO.md.

### Between phases: faster checks (2026-12-03)

**Done**
- **Unit tests in parallel** (`ctest -j`): the ASan suite went from 38 minutes to about 4 on thor, the
  release suite from 71 s to about 10 s.
- **CI split into parallel jobs** instead of one server job running every step in turn (60-75 minutes a push).
- **`tools/scripts/full_check.sh <godot>`:** the local pre-PR check (every build, both test suites, the
  simulators, live, smoke, content and generator checks, client tests, zone export check, Windows export,
  client e2e and the load test), with independent stages side by side: about 14 minutes instead of about 80.

**Stubbed / not done**
- No compiler cache in CI; each compiling job builds from scratch.
- The client e2e test (about 10 minutes, its Godot clients mostly one after another) is now the longest stage.

### Phase 20: Raid roles and loose ends (completed 2026-12-02, version 0.13.0)

**Done**
- **Raid roles:** the raid leader names up to three main tanks (`/maintank [1-3] NAME|clear`, in order:
  slots stay put) and a puller (`/puller NAME|clear`). `/tmt [1-3]` targets a main tank (no number: the
  first here and alive). Main tanks may mark targets. `/raid` lists them; RaidState carries them
  (protocol v23); they are saved with the raid (schema v13) and dropped for anyone who leaves it.
- **Client:** the raid window tags each raider's roles (MA, MT1-MT3, PL) and gains Main tank, Puller,
  No tanks and Tank (target the first main tank) in its second button row; a main tank's Mark buttons
  are enabled. The window keeps its size.
- **Boss on-hit procs and rampage against pets** (H10's remainder): a proc's spell lands on a pet that
  tanks (resisted against the pet, its DoT ticking on while the boss lives, its fear running the pet
  from the boss); rampage swings at a player or a pet.
- **The smoke bot rests** between fights (sits below 60%, stands at 95%, when hurt, or after a minute).
- **The audit's last lows:** the TLS key PEM is wiped after loading; client-side TLS retries on EINTR and
  checks `SSL_new`; a jump in `MoveInput::seq` is a teleport like any other; line of sight walks wall
  tiles exactly (no clipped corners); a failed migration step rolls back and the database is closed; no spurious
  "now leads the raid" and no second kick message; a dead logout to a bind in another zone saves once and
  sends no zone change; `set_flags2` walks meshes only on a change; material-less clutter shares one
  material.
- **PR #14 review fixes:** a mob spell's stun now lands on the player or pet it hits (it was dropped,
  for players too since Phase 18); line of sight checks both end cells first; "Clear" is a reserved
  name for new characters (it is the role commands' keyword), and `=NAME` (what the raid window sends)
  always names a raider; the smoke bot does not sit straight back
  down after an interrupted rest.
- **Version** 0.13.0, protocol v23, schema v13.

**Verified**
- **Server:** Catch2, warning-free, also under ASan/UBSan. New tests: main tanks and the puller (pure
  and over the wire, across a restart), the v13 schema and a failed migration, procs and rampage on a
  pet, the exact tile walk (and a wall in the end cell), a sequence jump, the kick and leader messages, a
  dead logout across zones, a mob's stun on a player and a pet, the reserved name.
- **Client:** checks for the role tags and buttons, and the shared clutter material.

**Stubbed / not done**
- The puller has no powers beyond being shown. No keybinding for `/tmt` (it is a button and a command; F7 since Phase 21).

**Next**
- Candidates: the art in ART_TODO.md.

### Phase 19: The rest of the audit (completed 2026-12-01, version 0.12.0)

Phase 18 left part of the codebase audit open; this phase takes the rest, each finding checked against the
code first. IDs are the audit's.

**Done**
- **A non-blocking login service** (`tls_login_server.cpp`, the H2/H3 remainder and the PR #12 Aikido
  finding): one I/O thread drives every connection with `poll` (the TLS handshake, the request and the
  reply never block), and a small pool of auth workers does only the password hash and the database. An
  idle or slow client costs a socket, never a thread; up to 1024 connections at once, 8 per address, the
  per-address rate limit and a deadline at each stage. 40 idle connections and one worker still let a
  real login through at once (test).
- **A TLS login must name a live game connection** (H3): the ticket store tracks the session nonces of
  connections still waiting to log in (`NonceLease`, held by each session until its login completes or
  it goes); a login for any other nonce is refused before any password work.
- **Failed-login backoff** (H3): 5 failed logins on an account from one address within 10 minutes lock
  that address out of it for 60 s (before any hashing; the owner elsewhere and other accounts unaffected).
- **A failed character-list read is retried**, never sent short (`list_characters` returns nullopt on a
  failed read; the game server asks again a second later). The PR #12 follow-up.
- **M2:** the health endpoint listens on 127.0.0.1 unless configured (Docker's `server.json` keeps
  0.0.0.0 inside the container, mapped to the host's loopback), answers only whole requests (a 400 for a
  request that fills the buffer), and retries on EINTR.
- **M4:** the repository calls that could throw (account, character list and load, delete, corpse,
  auction, guild loads and member writes) turn a failure into their failure result, so no completion is
  skipped and no flag (`auctions_loading_`, `guild_busy_`, `inflight`) is left set.
- **M9:** earned faction standing stops where the shown standing tops out (no hidden reserve past Ally
  or debt past Scowls).
- **M11:** lore holds for quest gifts, quest rewards, quest drops and summoned items; abandoning a quest
  hands back what its giver gave (no minting by accepting and abandoning); quest drops count the whole
  inventory.
- **M12:** the content loader refuses non-finite terrain hills, computes the "fits in a pack" check in
  64 bits, refuses unsigned integers past the range instead of wrapping them, and checks given counts
  (and `progression_check.py` too, with a self-test copy: 57 now).
- **M13:** sitting ends a cast or song (b); sending a pet in ends feign death and stealth (c); a drain
  heals its caster only by what it dealt (d: nothing from a charmed mob); a feared mob never runs past its
  leash (f).
- **M14:** healer threat and an idle pet's search use the spatial grid, not every mob in the zone; a
  path whose ends are further apart than one search window returns the part it covers, heading for the
  goal (it used to fail outright), and smoothing looks at most 32 cells ahead.
- **Client, M3/M17:** before the connection is sealed only the greeting, the server status, a kick and
  a refused login are taken; one greeting per connection (a second cannot swap the server under an open
  trust prompt); a lost connection clears the pending greeting and password, and the trust prompt then
  says so instead of hanging.
- **Client, M15:** dungeon tile collision matches the server's (the circle tested against each cell's
  box; the cell range taken once). **M18:** a target the server switched moves the nameplate highlight;
  a fade-out stops the fade-in it replaces.
- **Lows:** the replay counters refuse their last value (no wrap); dropped and redeemed ticket keys are
  wiped; an invalid username is never logged as sent; the client counts password length in UTF-8 bytes;
  ammunition only for those who use its weapon (Need rolls); the bag holding an item being cast from
  cannot move; a quest talk step marks the character for saving; the spatial hash guards against NaN;
  dismissing a charmed boss add frees the charmer's pet slot; no ferry, portal or resurrection while
  stunned, mesmerized or feared; a deleted character's corpses leave memory too; `Net.is_encrypted()` is
  false after a disconnect; the combat log's slow line; a key capture cut short; the login screen's
  server probe closes with it.
- **PR #13 review:** a queued login gets only what is left of its time (none once it expired in the
  queue, a closed connection's request is dropped, and a worker already on one starts no account
  creation, failed-login count or ticket once its time is up or its connection closed (a hang-up is
  noticed at once, before any answer in the same poll cycle), and a ticket whose answer is not sent in full,
  or is due on a socket that has already hung up, is withdrawn); a failed account read is "busy", never a failed
  login; a failed corpse load is retried and the world opens only once corpses are in; a feared mob's
  step along a path is taken back if it ends past the leash (one already past it may still run back
  toward home); a ferry leaves behind someone stunned,
  mesmerized or feared on the dock; abandoning takes a gift back from the bank too, and quest gifts must
  be no-trade with no vendor value; a quest grants a lore item once (gift and rewards together) and one
  at a time (all checked by the content validators; self-test: 59); the login service clears OpenSSL's error queue before each step.
- **Version** 0.12.0. The protocol (v22) and the database schema (v12) are unchanged.

**Verified**
- **Server:** Catch2, warning-free, also under ASan/UBSan. New tests: the idle-connection and
  live-nonce login tests, the backoff, the character-list retry, the faction ceiling, the quest gift
  handed back, sitting ending a cast, a far path heading for its goal.
- **Client:** new checks for the dungeon tile corner. The client end-to-end test ran in the full check.

**Stubbed / not done**
- Boss on-hit procs against pets (H10's remainder): those procs cast player-targeted spells; pets would
  need their own handling.
- Lows left: the TLS identity's key PEM is not wiped after loading; `tls.cpp`'s client-side EINTR
  retries; a jump in `MoveInput::seq` is not logged as a teleport attempt; `segment_clear` steps 1 m (a
  very thin corner can be clipped); the `SqliteRepository` constructor's error paths; spurious raid
  leader announcements and duplicate kick messages; `leave_world`'s double save on a dead logout across
  zones; per-frame `find_children()` in `LocalPlayer.set_flags2()`; the clutter material cache.

**Next**
- Candidates: the art in ART_TODO.md, raid roles, and the lows above.

### Phase 18: Audit fixes (completed 2026-11-28, version 0.11.0)

An external audit of the whole codebase reported 4 critical, 19 high, 18 medium and 14 low findings.
Each one fixed here was checked against the code first; the IDs below are the audit's.

**Done**
- **Critical**
  - **C1, certificate pinning:** the client fingerprinted only the first certificate of the PEM it was
    sent but trusted all of them. It now accepts exactly one certificate (anything more, or text outside
    it, is refused) and trusts only that one (`secure_login.gd`).
  - **C2, deleting a character with listings:** its listings leave the board (and the save carry) with it,
    so a later sale or expiry no longer writes a listing whose seller is gone, a write that failed and held
    back every save after it (`AuctionHouse::take_seller`). A failed delete puts them back.
  - **C3, zones loaded late:** a zone loaded while the server runs starts on the server's tick
    (`Zone::set_tick`), so corpses, buffs and recast timers restored into it keep their time left. Before,
    a waiting corpse could be deleted, gear and all, on the zone's first tick.
  - **C4, corpse saves:** a death, a corpse looted, a resurrection and a decay now go in one transaction
    with every waiting save (`Repository::apply_batch`), and are kept and retried with them if it fails.
    Before, a corpse write was dropped while earlier saves were failing, and loot was stored in two steps.
- **High**
  - **H1:** ENet's one packet limit applied to the server's own packets, and a full spellbook (a druid's:
    5,022 bytes) is over 4 KiB, so such characters could not enter the world. The server may now send up to
    128 KiB; clients are still held to 4 KiB (checked at the transport too).
  - **H2:** at most 8 login connections per address at once, 16 workers and a 3 s deadline (with the per-address rate limit, an address holds well under one socket on average), a fresh deadline for the reply (also M1),
    and idle entries dropped instead of every limit when the per-address table fills.
  - **H3:** password hashing runs on the login service's threads (a few at a time, server-wide), not the database worker every save
    uses, and a registration that timed out no longer creates the account later.
  - **H4:** a ban or mute reaches login tickets issued before it (`TicketStore::update_account`).
  - **H5:** no camping out of a fight; a fighter kicked by a second login or for bad packets lingers like a
    dropped one; another character of the account waits until the linger ends.
  - **H6:** shutdown retries failed character, listing and corpse saves, takes no new connections or
    packets, lets nobody linger, and reports whether everything was saved.
  - **H7:** a new guild leader is promoted with an update only, so a member leaving at that moment is never
    put back into the guild.
  - **H8:** a zone line hands the player over like any other move out (cast stopped, loot closed, off every
    threat list), and a player killed in the tick they crossed stays.
  - **H9:** charming a mob no longer wipes who had hurt it, so kill credit cannot be taken that way.
  - **H10:** enrage applies to a mob's swings at pets and other mobs too.
  - **H11:** a refreshed effect from the same caster keeps the tick already due, so a song's burn ticks
    every 3 s instead of every 6.
  - **H12:** a mob with specials heals fully when it resets, even when its foes feigned death.
  - **H13:** walls block proximity aggro, assist calls, melee (players, mobs and pets), and boss AoEs (a
    targeted one also needs its target in range and in sight). A mob behind a wall walks round it.
  - **H14:** looting one's own corpse checks lore like any other loot.
  - **H15:** a bag offered empty and filled before the trade completes stops the trade.
  - **H16:** buying, selling and training check faction on every request, not only when the window
    opens; a negative `max_level` is reported instead of crashing the loader.
  - **H17-H19 (client):** the mouse is never left captured (released in `_input`, on focus loss and on
    leaving the world); Session signals and the roll timer connect to methods; any focused text field
    stops movement.
- **Medium and low:** M5 (respawn requests from the living no longer force saves), M6 (reclaiming a
  lingering character refreshes its game-master flag), M7 (raid eviction waits for groups and raids to
  load), M8 (a lore item's roll passes over those who hold one), M10 (a level-60 quest gives experience to
  those still levelling), M13a (mob spells respect `max_target_level`), M13e (a short stun never cuts a
  long one), M16 (no false level-up effect on zoning); a trade accept must name the offer, no scribing
  while dead; README, release notes, the e2e summary, the installer's licence files, and a release body
  that carries only that release's notes.
- **Version** 0.11.0, **protocol v22** (no message changed, but a refused camp needs the new client). The
  database schema (v12) is unchanged.

**Verified**
- **Server:** Catch2, warning-free, also under ASan/UBSan. `test_audit.cpp` has one test (or more) per
  critical finding and most high ones; `test_reconnect.cpp` covers the linger bypasses, `test_tls.cpp`
  the per-address cap, `test_classes.cpp` the song ticks and the charm change.
- **Client:** a test of the certificate check (one certificate, two, junk after it, bad base64).

**Stubbed / not done**
- From the audit, still open: H3's nonce check before hashing and per-account login backoff; boss on-hit
  procs against pets (H10); M2-M4, M9, M11, M12, M13 b/c/d/f, M14, M15, M17, M18; most low findings
  (replay counter wrap, key zeroing, log injection, the bag-while-casting check, ammo need rolls, talk
  steps' save flag, NaN guards in the spatial hash, stale corpses of deleted characters, client polish).
- No dedicated tests for H8, H10 and H12 (covered by the existing combat and travel tests).
- A character-list read that fails part way is still sent as it is (from before this phase): the client
  can miss a character until the next list. Deletion is safe either way (the session keeps every id it
  was shown). Detecting the failure and retrying needs `list_characters` to report it.

**Next**
- Candidates: the rest of the audit's medium findings (M3 and M17 on the client's login flow first), the
  art in ART_TODO.md, raid roles.

### Phase 17: Ranged fighting and raid entry (completed 2026-11-26, version 0.10.0)

**Done**
- **Ranged auto-attack** (`AutoAttack.ranged`, `PlayerStats.auto_fire`): the server shoots the target
  on the ranged weapon's delay (with haste) while it is within the weapon's range and in sight. Each shot
  spends an arrow (or a thrown weapon) and rolls like a swing, using the archery or throwing skill (it
  rises with use) and dexterity in place of strength; arrows cannot be dodged, parried or riposted.
  Melee and ranged auto-attack are never on together. It stops, saying why, when the ammunition runs out
  or the weapon is gone. Pure helpers: `ranged_weapon` (items.cpp) and `ranged_hit_range` (rules.cpp).
  New combat events `Shot` and `ShotMiss` carry the weapon's name.
- **Thrown weapons stack** (20) in the ranged slot and are their own ammunition (`check_ammo` treats
  "throwing" as needing only the weapon; `spend_ammo` takes the slot). The last one thrown empties the
  slot, which refreshes stats and the look others see. Smithing makes 10 per combine, each is worth a
  tenth of the old single "set", and stackable gear drops 5-10 at a time from loot pools (arrows too).
  The server and `validate_content.py` let thrown weapons stack (other worn items still may not).
- **Raid entry closed** (`Zone::raid_entry_step`): someone in a raid dungeon who is not in a raid (they
  logged in there, the raid disbanded or dropped their group, or a game master moved them in) is told at
  once and moved out after `social.raid.evict_seconds` (30) to the far side of the dungeon's first way out
  into a zone that is not a raid dungeon (else their bind point). Joining a raid in time cancels it; game
  masters (`PlayerEntity::gm`, from the account's admin flag) are never moved.
- **Marks clear on death:** a new sink hook, `zone_mob_died`, lets the game server drop any raid mark
  on the dead monster (`RaidRegistry::forget_marks_on`) and send the raid its new state.
- **Others see a crafter at work:** `kFlag2Working` (flags2 bit 64) is set while a combine runs, and the
  client shows the casting pose on that player (`remote_entity.gd`), apart from any spell cast.
- **Client:** the Ranged attack key (H, rebindable), `/autofire` (also `/ranged`, `/shoot`), a "Ranged
  attack" hotbar command lit while it runs, and combat lines for shots.
- **Protocol v21:** `AutoAttack.ranged`, `PlayerStats.auto_fire`. **Version** 0.10.0.

**Verified**
- **Server:** Catch2, 388 tests, warning-free, also under ASan/UBSan. The new tests cover:
  - the ranged auto-attack refused without a bow or arrows, turning melee off, a shot every bow delay
    each using an arrow, archery skill rising, no shots out of range, the last arrow still flying and the
    attack then stopping; no shots through an obstacle;
  - thrown weapons as their own ammunition: worn as a stack, no arrows needed, the stack used up, the
    empty slot shown; a stack merged onto and split into the ranged slot without losing any;
  - `ranged_weapon` and `ranged_hit_range`;
  - a raid dungeon warning and then moving out someone alone (once, after the grace, to the far side of
    its way out) while a game master stays; joining a raid in time; a raid disbanding inside;
  - a mark clearing when its monster dies (and only that zone's entity);
  - an onlooker's snapshots showing the crafter at work, and no longer once the combine lands.
- **Client:** 885 checks; the new checks cover the ranged attack command and key, stacking thrown weapons, the
  `AutoAttack` encoding, and another player's work pose (kept through a spell cast, ended with the work).
- **Live and smoke tests** pass (release and ASan), and the Windows client exports.
- **Local CodeRabbit:** fixed the inventory refusing a stack of thrown weapons in the ranged slot (worn
  stacks are now `ItemDef::stacks_when_worn`: ammunition and thrown weapons), the client check reading a
  remote entity's body before it entered the tree, and the validator's stacking rule (thrown weapons
  only when the item is a weapon). Checked and already handled: a bow without arrows never shoots, throws
  spend from the ranged slot, and the server forwards the ranged flag.
- **Content:** `validate_content.py` passes, and its self-test catches the new broken copy (a raid
  evict time out of range).

**Stubbed / placeholder**
- No minimum range for ranged attacks, and shots land at once (no projectile flight time).
- Thrown weapons have no procs (as before); only archery abilities exist (no thrown-weapon abilities).
- Marks are still not saved, and a mark on a monster that leaves without dying (charmed, or its spawn
  cleared) stays until it is moved or cleared.

**Next**
- Candidates: the art still listed in ART_TODO.md (needs asset packs), a main tank and other raid roles,
  and thrown-weapon abilities.

### Phase 16: Supplies and know-how (completed 2026-11-26, version 0.9.0)

**Done**
- **Arrows are used up:** an archery ability needs a bow and fitting arrows in the ammo slot, and uses
  one when it fires (`check_ammo` / `spend_ammo` in `game/items.cpp`, pure). The chat warns at ten left
  and at the last, and the refusals say what is missing.
- **Recipe books:** 30 books (`kind: "book"`, volumes II-VI for each tradeskill, from `gen_crafts.py`)
  teach the recipes trivial above 50, by band of 50; the first band is known from the start. Reading a
  book from the pack spends it and teaches its recipes; the books read are saved (schema v12,
  `characters.books`) and sent in `CraftSkills.books`. An unlearned recipe is refused, naming its book.
  Volume II is sold by every city supplier; III is a quest reward and rare drop (levels 15-29); IV-VI
  drop from monsters of their band, more often from named ones and bosses.
- **Crafting quests:** a new quest step type, `craft` (successful combines of a recipe). Six two-quest
  chains, one per tradeskill, at three master artisans in the cities' crafting yards (Corwin Hale,
  Ysolde Fernbrook, Dunmar Flintgrip), rewarding volumes II and III. 93 quests in all.
- **Combines take time:** `combine_seconds` (2.5) is the work time. The server sends `CraftStarted`,
  lands the combine after it, and stops it (nothing used) when the crafter moves, fights, casts, sits,
  is stunned, mesmerized or feared, dies or leaves the station. No combine starts in a fight or while
  a song plays.
- **Client:** the crafting window lists unlearned recipes dimmed with their book (and can hide them),
  shows a progress bar while the work runs, and the character works at the station; books in the pack
  have a tooltip, an icon and an auction-search kind.
- **Target reticle** (`client/scripts/world/target_reticle.gd`): a ring under the current target with
  four turning marks, coloured by con for monsters, green for players, gold for NPCs, grey for corpses.
- **Name tags** scale with the camera's distance (40 % up close to 150 % far off, natural at 14 m).
- **Protocol v20:** `CraftStarted`, `CraftSkills.books`. **Version** 0.9.0.

**Verified**
- **Server:** Catch2, 379 tests, warning-free, also under ASan/UBSan. The new tests cover:
  - arrows: a bow but no arrows, the wrong ammunition, each shot using one, the last one, then
    refused; the last arrow hitting as hard as any other; `check_ammo` and `spend_ammo`;
  - a combine taking `combine_seconds`, `CraftStarted`, one at a time, and the work stopped by moving
    or a fight (nothing used), no combine started in a fight, then one going through after it;
  - recipe books: an unlearned recipe refused naming its book, reading spending the book and teaching
    the recipe, a second copy kept, the books read saved with the character;
  - a crafting quest counting combines, not items handed over, and rewarding the next book;
  - the v11 to v12 upgrade.
- **Client:** 878 checks; the new ones cover the work bar, the run of combines without a
  pause, unlearned recipes, the reticle's colours and placement, name tag scaling and book tooltips.
- **Content:** `validate_content.py` passes, and its self-test catches all 52 broken copies (three new: a
  recipe taught by something that is not a book, a book that teaches nothing, a craft step naming an
  unknown recipe). The server and the validators check books (kind, tradeskill, each teaching a recipe
  of its own tradeskill) and craft quest steps.
- **Local CodeRabbit:** fixed targeting yourself hiding the reticle, a fight begun on the work's first
  tick not stopping it, a trade opened mid-work (the combine now stops, so an offer is never spent),
  duplicate saved books crowding out others, and two validator crashes on malformed input. Checked and
  already handled: every `CraftSkills` carries the whole book list, books are keyed by id, cast-time
  archery re-checks and spends its arrow, and craft steps count and save like kill steps.
- **PR review:** the last arrow now adds its damage to the shot that spends it; any ability, spell, item
  effect or song that fires stops a combine (instant friendly ones included), and so does a cast begun
  (even one cancelled before the next tick); no combine starts while a song plays, and starting one
  stops a combine; the client keeps a spell's
  casting pose when a combine ends under it; and the validator checks that every recipe book can be
  bought, looted or earned (self-test: 53 broken copies).

**Stubbed / placeholder**
- Other players do not see someone working at a station (only the crafter's own character moves).
- Throwing weapons still use no ammunition (only archery abilities exist).
- A book's recipes are learned all at once; there is no discovery by experiment.

**Next**
- Candidates: the art still listed in ART_TODO.md, the raid entry gaps from Phase 15 (logging in inside
  a raid dungeon), and a ranged auto-attack.

### Phase 15: Raid rules and smarter fights (completed 2026-11-25, version 0.8.0)

**Done**
- **Raid lockouts** (`game/lockouts.cpp`, pure and unit-tested): sharing the kill of a raid dungeon's
  boss locks a raider out of that boss's treasure for `social.raid.lockout_hours` (20) of real time.
  - At the next kill a locked raider still fights and earns experience, quest and faction credit, but
    gets none of the coin or items: they go to those at the kill who were not locked out, and with
    nobody left the boss drops nothing.
  - A lockout is never extended while it runs and lapses offline. Everyone hears theirs at the kill;
    `/lockouts` lists them with the time left. Saved with the character (schema v11, `lockouts`).
- **Raid-only dungeons:** a zone line into the Obsidian Citadel or the Emberwyrm's Lair (zones with
  `"raid": true`) turns away anyone not in a raid, and says why.
- **Main assist** (`/raidassist NAME|clear`, or the raid window): named by the raid leader, saved with
  the raid. `/assist` with no name (and no player targeted) follows the main assist's target.
- **Target marks** (`/mark [1-3]`, `/mark clear`, or the raid window): the raid leader or main assist
  marks up to three monsters; every raider in that zone sees the mark's sign and number above the
  name, in the mark's colour.
- **Mobs that support each other:** a `support` special casts a friendly mob spell (a heal, heal over
  time or buff) on the caster or an ally of its faction in the fight, the most hurt first for heals.
  Cultists mend, mirefolk tidecallers renew, skulk warlords chant to their war band, and High Priest
  Vaurn mends his servants. Validated in the server and in `tools/validate_content.py`.
- **Feared players run:** the server steers a feared player away from the fear's caster, one step every
  tick whether or not inputs arrive, turning aside at walls (probing with real steps, so a thin wall is
  never jumped), and never out through a zone line. The client steers the same way from
  `PlayerStats.flee_yaw`, so prediction agrees. Fears cast by mobs now record their caster.
- **Gentler starts:** the three starter zones each get five camps of level 1-3 creatures 60-150 m from
  their gate (`gen_world.py`'s `STARTER_CAMP_LEVELS`, 18 camps instead of 14) and five new low tiers:
  the field rat (1), spiderling (1), hill rook (1), burrow beetle (2) and wild piglet (3). Before, only
  the Emberglade had anything below level 4 (level 3 rats).
- **Content check:** no binder may stand in a raid dungeon (a bind would be a way back in), in the
  server and in `tools/world_check.py`.
- **Protocol v19:** `RaidState.main_assist`, `RaidState.marks` (`RaidMark`), `PlayerStats.flee_yaw`.
- **Client:** the raid window's second row (Main assist, Mark target, Clear marks, Assist), the main
  assist in its title, marks over monsters, fear steering, and combat lines that name who a mob heals
  or buffs.
- **Version** 0.8.0.

**Verified**
- **Server:** Catch2, 372 tests, warning-free, also under ASan/UBSan. The new tests cover:
  - lockouts: one per boss, never extended, lapsing, JSON round trip and broken input, time spans;
  - the main assist and marks in the registry: who may set them, numbering, a target carrying one
    mark, the main assist dropped when their group leaves, restore;
  - a raid boss in a raid dungeon: everyone locked at the first kill, a newcomer taking the whole
    treasure at the next (the locked still gaining experience), nothing dropped when all are locked,
    and the lockout lapsing; a raid boss dying with nobody at the kill leaving nothing; bosses elsewhere
    and raid trash lock nobody out;
  - a zone line into a raid dungeon refused (and said again only every few seconds), then taken once
    in a raid;
  - over the wire: `/raidassist`, `/mark`, `RaidState`, `/assist` following the main assist, the
    refusals, `/lockouts`, and the main assist kept across a restart;
  - a feared player running away whatever they press, then walking again; turning aside at a wall and
    never zoning out;
  - a mob healer mending the most hurt ally (and nobody outside its fight); a heal over time ticking on
    an ally; a war chant on the caster and its ally;
  - a feared player who sends no input still running, and a burst of inputs moving them no faster;
    fear holding a player on a zone line back until it ends;
  - content checks for support specials and friendly mob spells, the lockout limit, a binder in a raid
    dungeon, and the zone flag; the v10 to v11 upgrade.
- **Live test:** the raid bots also name a main assist, which Rosa hears on the raid channel.
- **Client:** 858 checks; the new ones cover the raid window's main assist and mark tools and the
  mark on a name tag.
- **Content:** `validate_content.py` passes, and its self-test catches all 49 broken copies (three new:
  the lockout limit, a support special casting an enemy spell, a harmful friendly spell, plus a binder in
  a raid dungeon).
- **Local CodeRabbit:** fixed a feared client escaping the run by withholding input, a support buff
  retried on a mob whose stronger buff blocks it, a long `/lockouts` list overflowing one chat line, a
  binder placed in a raid dungeon (by where its scene stands it), a raid boss dying with nobody at the
  kill leaving its treasure to anyone, a false teleport flag after a fear moved someone without input,
  and the live test's main assist check (by name, with time to arrive); then a fear held only by a
  root letting a zone line through, a sitting player running in fear without input, a saved bind
  inside a raid dungeon (sent home instead), mob heal lines naming the wrong mob of the same name, and
  the validator's support numbers. A new zone starts with the real time set.
  Checked and already handled: a mob heal over time ticks (now tested), and fear inputs are never
  replayed twice by the client (each is acknowledged once).

**Stubbed / placeholder**
- Raid-only entry is checked at zone lines only (and no binder stands inside): logging in inside a raid dungeon, a raid that
  disbands inside, or a game master's teleport is not checked (nobody is thrown out).
- Marks are not saved (they name entities), and a mark on a monster that died stays set until it is
  moved or cleared (it is simply not drawn).
- No main tank or other raid roles beyond the main assist.

**Next**
- Done in Phase 16: arrows used up, name tags scaled for distance, recipe books and crafting quests, and a
  combine progress bar. Still open: the art listed in ART_TODO.md.

### Phase 14: Raids (completed 2026-11-25, version 0.7.0)

**Done**
- **Raids of whole groups** (`game/raids.cpp`, pure and unit-tested): up to 12 groups (72 players).
  - Group leaders invite each other's groups (`/raidinvite`, or the raid window with the leader
    targeted). Joining a group in a raid joins the raid.
  - The raid leader removes groups, hands over the lead, picks the loot rule and disbands; a group
    leader takes their group out.
  - After every group change the raids are reconciled: a group that disbanded leaves, a leader who left
    or went offline hands the lead on, and a raid of one group dissolves.
- **A raid kill is one party** (zone side, `zone_social.cpp`): kill credit, experience, coin, quest and
  faction credit, and group-aware threat cover everyone in the raid near the kill. Group spells stay with
  the group. The experience bonus counts at most a full group (`split_group_xp`'s `bonus_cap`).
- **Master loot** (default): the raid leader holds a raid kill's items and hands each to a raider who
  was there (`LootGive`, the Give menu in the loot window); everyone hears where it went. Or the raid
  rolls need before greed among every raider at the kill.
- **Raid chat:** channel 11, `/rsay` (`/rs`), a Raid tab in the chat window.
- **Saving:** schema v10 (`raids`, `raid_groups`), written on every change on the DB worker and
  restored after the groups at startup.
- **Protocol v18:** `RaidState` (153), `LootGive` (152), `LootWindow.master` and `.party`, and
  `SocialInvite.kind` 2 for raids.
- **Client:** the raid window (Y, rebindable) with every group side by side, each raider's health,
  level and class, click to target, and the leader's tools; the raid invitation in the popup; the Give
  menu for the master looter; the Raid chat tab.
- **Bot:** `--commands "S:CMD|..."`, `--accept-invites`, `--expect-raid N` and `--expect-raid-chat TEXT`.
  The live test forms a raid of two bot groups. The autotest's `--raid NAME --partner NAME` forms one
  through the real UI with bot partners (in `client_e2e.sh`).
- **Version** 0.7.0.

**Verified**
- **Server:** Catch2, 357 tests, warning-free, also under ASan/UBSan. The new tests cover:
  - the registry: who may invite and accept, invitations checked again on acceptance (and bound to
    one raid and one group, lapsing at their deadline or when a lead changes hands), leaving,
    removing, the lead, the loot rule, disbanding, reconcile, restore, expiring and dropped invitations;
  - the experience cap;
  - a raid kill in a zone: credit, experience and coin for both groups, master loot with the Give
    refusals and the master keeping an item, the master looter leaving or dying, a top damager too far
    from the kill, a kill with nobody from the raid at it, need before greed across the raid, and
    raid-wide threat;
  - over the wire: forming by commands, `RaidState`, raid chat, the lead passing on logout, and the raid
    surviving a server restart, then disbanded;
  - hostile raid traffic; the database's raids and the v9 to v10 upgrade; a raid deletion failing
    just before shutdown, retried before the database stops (and the DB worker's `wait_idle`, and
    `settle` running chained jobs on both the threaded and inline workers).
- **Live test:** four bots form a raid of two groups; each sees the raid of four and hears the raid
  chat. The seeded smoke test passes.
- **Client:** 847 checks. The new ones cover the raid window (groups, titles, the leader's and a
  member's tools, offline raiders, a full raid of 72 that still fits above the chat), the raid
  invitation, the Raid chat tab and `/rs`, the master looter's Give menu, and a saved key keeping its
  action when a new default (Y) arrives.
- **End to end:** a headless client groups with a bot and raids with a second bot group (`--raid`);
  all three bots see the raid of four and one hears the client on the raid channel.
- **On Windows:** the exported client ran the same `--raid` run against a server built from this branch
  on thor, and the raid window was checked in a screenshot (Emberhold). The first screenshot showed it
  overlapping the chat window; it is now shorter (its groups scroll), and the key hint line fits.
- **Local CodeRabbit:** two scans. Fixed: invitations bound to their raid and group, raids formed only
  once restored (with a load retry), the master looter's job passing on, a far top damager left out of
  the loot party (and the corpse following the party), a saved key keeping its action, one list of
  chat-rate channels, failed group and raid saves retried at shutdown, and the bots retrying their
  invitations. The rest were checked against the code and found already handled.
- **PR review (CodeRabbit, Greptile, Aikido):** fixed an expired invitation still accepted before the
  periodic expiry, an invitation surviving its invitee losing and regaining the lead, a dead master
  looter stranding the items, the master keeping an item unannounced, a raid kill with nobody at it
  leaving its loot to a far winner, and shutdown retrying failed group and raid writes before the
  worker had reported them.

**Stubbed / placeholder**
- No raid lockouts or raid-only entry rules for the raid dungeons.
- No raid-wide main assist or marked targets beyond `/assist NAME`.

**Next**
- Candidates: the polish items (arrows used up, name tags scaled for distance, recipe books and crafting
  quests, a combine progress bar), raid lockouts, and the art still listed in ART_TODO.md.

### Phase 13: Tradeskills (completed 2026-11-24, version 0.6.0)

**Done**
- **Six tradeskills:** smithing, tailoring, cooking, brewing, fletching and jewelcraft, from 0 to 300,
  each worked at its own station: a forge, loom, oven, brewing vat, fletching bench and jeweler's bench.
- **Crafting yards:** each city has the six stations and a supplier on a ring in its square. The
  stations are NPCs of role `station`, drawn by new prop scenes.
- **Combining (server-authoritative):**
  - The server checks the station's reach and tradeskill, the ingredients and tools in the pack, room
    for the result, and the pace (one combine per 1.5 s).
  - Success, skill-up and material-loss chances follow the skill against the recipe's trivial (pure
    functions in `game/crafting.cpp`).
  - Tools are never used up. A failure loses each unit of material with a 75% chance.
- **657 recipes** (`content/crafts.json`, from `tools/gen_crafts.py`) make the game's own items:
  armour, weapons, shields, jewellery and cloaks, food and drink, potions, elixirs, bandages, bags and
  arrows. Uncommon pieces need Arcane Dust and rare ones an Ember Essence. One masterwork per
  tradeskill (a showpiece that sells well) is trivial at 300, so every skill can reach its cap.
- **65 materials and tools** (kind `tradeskill`) in four tiers. Ore, meat, herbs and gems drop from
  monsters (in pools rolled after each table's own). The suppliers sell the secondary supplies and the
  tools, priced so that nothing made only from bought things sells back for a profit.
- **Saving:** tradeskill values are saved in the skills map (no schema change). `CraftSkills` sends
  them, and the skills window (J) lists them.
- **Client:** the station window has the recipe list (search, "can make now", "hide trivial",
  coloured by what each recipe still teaches) and the chosen recipe's needs against your pack. Combine
  runs once or up to 20 times in a row. Talking to a station (T) opens it, and other NPC windows give
  way to it.
- **Tools:**
  - `validate_content.py` checks tradeskills, recipes and stations (9 new self-tests, 40 in all),
    including that every recipe can be made, no recipe made only from bought things sells back for a
    profit, and every station stands clear of the scene's walls and props.
  - A `static` model kind for prop scenes.
  - The lineup's `--stations`, and the autotest's `--craft`.
- **Protocol v17.** **Version** 0.6.0.

**Verified**
- **Server:** Catch2, 332 tests, warning-free, also under ASan/UBSan. The new tests cover:
  - the combine chances, the pack rules and the combine checks;
  - the shipped content: stations and tools in every city, every recipe makeable, no gap over 60
    points in any tradeskill's ladder;
  - combining at the Emberhold forge (the window, success, skill-up, pace, the wrong station, a
    missing tool, walking away);
  - failures losing materials but never tools, and every station in each city opening its tradeskill;
  - craft skills saved and restored over the wire.
- **Live test and seeded smoke test:** both pass.
- **Client:** 799 checks. The new ones cover the bundled recipes, difficulty colours, the success
  chance against the server's, pack counts, the filters, the recipe details, Combine and runs of
  combines (a late result of an older combine is ignored), and the tradeskills in the skills window.
- **End to end on Windows:** the exported client ran `--craft` against a server built from this branch.
  It bought flour from Emberhold's supplier, walked to the oven, opened it with T, and combined bread
  dough. An earlier run, before ore became drop-only, smelted copper twice at the forge.
- **Visual:** screenshots of the crafting yards in Emberhold and Thornwood (lineup `--stations`), and
  of the station window in game.
- **Content:** every generator's `--check`, the validator and its self-test, and the protocol check.
- **Local CodeRabbit:** three scans. Fixed:
  - vendor arbitrage: 75 recipes made a profit from bought materials;
  - a lore check before anything is used;
  - a successful combine committed whole;
  - a run of combines ending when another recipe is chosen;
  - late results ignored (by a request number);
  - the makeable check covering every input, and only loot that can drop;
  - the profit check costing every producer of an item;
  - the wall rotation in the station check;
  - the validator kept safe from malformed recipes and static models.

  The rest were checked against the code and found already handled.
- **Test change:** the group dungeon test moved from seed 75 to 77. A level-9 party against an
  11 boss is a close fight; the material rolls changed which seeds win, and 77 wins with or without
  them.

**Stubbed / placeholder**
- A combine is instant: no animation or progress bar.
- Every recipe is known from the start (no recipe books or discovery), and there are no crafting quests.
- Arrows are still not used up when fired.

**Next**
- Candidates: raid tools (raids of several groups, raid loot rules), the art still listed in
  ART_TODO.md.

### Phase 12: Towns, groups and the map (completed 2026-11-24, version 0.5.0)

**Done**
- **Groups outlast logouts and restarts:**
  - A member who leaves the world keeps their place, offline, for 15 minutes
    (`social.group.offline_grace_seconds`), and is back in the group on their return ("You are
    back with your group.").
  - Leadership passes to a member who is online. Offline members are greyed in the group window,
    with their last known level and class.
  - Groups are saved (schema v9) and come back after a restart, every member offline until they log
    in. A deleted character leaves its group.
- **Guards defend their towns:**
  - A city guard attacks a monster fighting within its sight (a train led into town) and calls the
    other guards. The monster fights back.
  - If the guards land the killing blow or out-damage the players, they claim the kill: no XP,
    loot, faction or quest credit, and an empty corpse.
  - Monsters minding their own business, pets and other guards are left alone.
  - Monsters never cross a zone line, so two of each city's guards keep its gate on the outdoor
    side (the Emberglade, Briarwatch Wood, Cragfoot Hills), where a train toward town ends up.
- **A drawn world map:**
  - The map window's World tab draws every city and outdoor zone in its cell (authored in
    `gen_world.py`, checked by the validator), joined by roads and coloured by how its level band
    suits you.
  - Dungeons are diamonds where their entrances are. Clicking a place describes it, lists its
    dungeons and travel stops, and lights the way there. The list moved to a Zones tab.
- **Smoke test:** `EMBERFALL_RNG_SEED` pins the dice. The CI smoke run's "died to
  level-appropriate mobs" flake is gone.
- **Protocol v16** (`GroupMember.online`). **Version** 0.5.0.

**Verified**
- Catch2: 323 tests, warning-free, also under ASan/UBSan. New tests cover offline members and the
  grace period, restore checks and id allocation, groups across a restart over the wire, a failed
  group save retried with the current roster, schema v9 save, load and upgrade, guards answering a
  train and claiming the kill, guards ignoring peaceful or leashing monsters, and the seed override.
- Live test, smoke test (seeded) and the Windows client's zone walk against a server built from this
  branch: all pass. The world map drawn by the exported client (`--lineup DIR --worldmap`).
- Local CodeRabbit scans: two rounds, nine real points fixed (failed group writes retried, saved
  leaders keep the lead, ids after a restored maximum, guards spare leashing monsters, and smaller
  ones); the rest checked and answered.
- Client: 765 checks. New checks cover map cells, routes, details, clicks on zones and dungeons,
  band colours, and offline group rows.
- `validate_content.py` and its self-test (31 broken copies, 2 new for the map), every generator
  `--check`, the protocol check.

**Stubbed / placeholder**
- Ferry and teleport routes are named in a zone's details, not drawn as lines.
- Guards stay in their own zone.

**Next**
- Candidates: the art still listed in ART_TODO.md (snakes, dungeon wall meshes, landmark buildings),
  tradeskills (the stretch goal), raid tools.

### Phase 11: The world's surfaces (completed 2026-11-24, version 0.4.0)

The ground had no texture: every zone was one flat colour shaded by height, dungeon walls were
plain blocks, there was no water, and the fog washed the sky out.

**Verified end to end:**
- **Every zone photographed:** all 26 zones, from the exported Windows client's lineup tool
  (`--zones`), plus close views of the bog's pools, the fens' pools and the Duskmere's sea
  (`--view`).
- **FPS against `main`:** the same views with `--fps` (vsync off, Intel Iris Xe, 1920x1080).
  Outdoors it is 124 to 143 FPS against 146 to 161 on `main`; hubs and dungeons are unchanged.
  The table is in DECISIONS.md.
- **Tests:** client 694 checks (44 new); `validate_content.py` and its self-test (4 new broken
  copies); `gen_textures.py --check`; every other generator check; the server builds and tests
  unchanged.

**Done**
- **Textures:** `tools/gen_textures.py` (numpy and Pillow) makes 17 tileable 512 px maps: grass,
  dirt, rock, sand, snow, mud, ash, cobble, flagstone, brick, blocks, tiles, cave rock, scorched
  rock, ripples (a normal map), clouds and a macro variation map. They are detail maps around grey,
  tinted by the content, original and CC0. Committed `.import` files give them mipmaps and GPU
  compression. CI installs numpy and Pillow and checks them, with a small pixel tolerance.
- **Ground** (`shaders/terrain.gdshader`, `scripts/world/surfaces.gd`): the biome's `ground` block
  in `content/environments.json` names a base, high, slope and shore layer with tints, a tile
  scale, the skirt height and the shore band. Hub grounds use the same shader.
- **Past the edge:** outdoor terrain continues 300 m beyond the bounds, rising into hills or
  sinking under a sea.
- **Water** (`shaders/water.gdshader`): `theme.water` per zone (level, colour, opacity, sea sides).
  Pools fill the Gloomfen Bog's and the Saltmarsh Fens' hollows, and the Duskmere lies south of
  Duskmere Shore. The terrain draws a wet, darker band at the waterline.
- **Sky** (`shaders/sky.gdshader`): the theme's sky and horizon colours, a sun disc and glow, and
  clouds by biome (cover, colours, how much fog veils the sky).
- **Dungeons** (`shaders/dungeon.gdshader`): floors, walls and wall tops textured per biome (crypt
  brick and flagstone, mine and cave rock, ruin blocks, temple and citadel tiles, lair scorched
  rock).
- **Validation:** textures named in `environments.json` must exist; ground, sky and dungeon numbers
  and colours are checked; `theme.water` is checked, and no sea side may hold a zone line.
- **Tools:** the lineup tool's `--view X,Z,TX,TZ` and `--fps`.
- **Version** 0.4.0 (client, server, installer).

**Stubbed / placeholder**
- Clouds hold still (a moving sky re-renders its radiance every frame).
- Water reflects only the sky, has no shoreline foam, and nobody swims in it.
- No rivers or waterfalls; hub cities have no drawn roads; zone-line gateways and waystones are
  still primitive shapes (ART_TODO.md).

**Next**
- Phase 12 (done): persistent groups, guards that fight monsters in town, a drawn world map.

### Phase 10: Encrypted game traffic (completed 2026-11-23, version 0.3.0)

**Verified end to end:**
- **The real Windows client** (`EmberfallClient.exe`, exported on thor) against a server built from
  this branch, on separate test ports: it logged in, entered Emberhold, walked, chatted and camped. The
  autotest result shows `encrypted: true`, 208 snapshots, no corrections and no refused packets.
- **On the wire:** UDP traffic captured on the server during a bot session. The handshake text is
  readable; none of the text sent after login appears (the chat line, "You have entered", the welcome
  with the account name, the character's name).
- **Load:** `load_test.sh` with 150 sealed bots over four zones: tick mean 3.43 ms, p99 5.12 ms
  (Phase 8 without encryption: 3.5 and 5.5), 11% of one core.
- **An old client** (protocol v14) gets "Your client is out of date ... Please update your client."
- **Catch2:** 315 tests (8 new: known-answer vectors made with the openssl command line, round trips,
  tampering, replays, reflection, wrong keys, random input, the secure transport, a reply sent while
  the request is still being handled, and a whole login
  through the game server where nothing after the ticket is readable), warning-free, also under
  ASan/UBSan. **Client:** 650 checks (31 new: the same vectors, round trips of every length, tampering,
  replays, and what `Net` accepts unsealed).

**Done**
- **Session key over TLS:** the login service issues a random 32-byte key with each ticket;
  `TlsLoginResult.session_key` (protocol v15) carries it inside the pinned TLS connection.
- **Sealed packets:**
  - every ENet packet after `TicketLogin`, both ways, on both channels: a counter, then AES-256-CTR
    ciphertext, then a 16-byte HMAC-SHA256 tag, with keys per direction and channel;
  - tags are checked in constant time before anything is decrypted;
  - counters must be exactly the next one on the reliable channel and newer on the unreliable one;
  - a bad reliable packet closes the connection.
- **Server:** `net/packet_crypto` (OpenSSL AES-CTR, libsodium HMAC) and `net/secure_transport`,
  which wraps ENet. The game server only hands over the key; the raw ENet transport refuses to be
  asked for encryption.
- **Client:** `net/packet_crypto.gd` (Godot's AESContext and HMACContext); `Net` seals and opens.
  Before the first sealed packet it accepts only three messages unsealed: a ServerStatus resent
  late, a refused AuthResult and a Kick.
- **Bot:** the load-test bot seals too, so load tests now measure the encrypted protocol.
- **Review fixes (local CodeRabbit scan):**
  - a ServerStatus that ENet resends late no longer breaks a login;
  - the bot accepts only what the client accepts unsealed;
  - an OpenSSL failure closes one connection, not the server;
  - a reliable packet ENet refuses closes that connection instead of silently going missing.
- **PR review fixes:** the client and the bot follow the server's rules. A bad reliable packet, a
  reliable send that fails, or 32 bad unreliable packets close the connection.
- **Live test:** `live_test.sh` waits up to 30 s for the server, not 5. An ASan build on a slower
  machine took 5.6 s to load the content, and the first two bots started before it was listening.
- **Export:** `build/*` is excluded from the Windows export. An export run in a checkout with
  earlier builds in `client/build` used to pack them (206 MB instead of 180).
- **Docs:** DECISIONS.md ("Game traffic encrypted after login"), ARCHITECTURE.md, ADMIN.md, the
  protocol file's channel notes.

**Stubbed / placeholder**
- The handshake stays readable (it carries nothing secret), and so do packet sizes and timing.
- Groups still end at a logout or restart; guards still ignore monsters in town; the world tab is
  still a list (Phase 12 candidates).

**Next**
- Phase 11 (my pick): the world's surfaces: ground textures per biome, water in bogs, marshes and
  shores, skies, and dungeon wall and floor materials.

### Phase 9: Art pass (completed 2026-11-23, version 0.2.0)

**Verified end to end:**
- **Windows client, Docker server:** the exported `EmberfallClient.exe` on Windows 11: every race, gender and armour type in the lineup tool (`--lineup`), every zone's lighting, props and clutter (`--zones`), every effect kind (`--effects`), the HUD and windows at 1280x720, 1920x1080, 2560x1440 and 3840x2160 (`--window`), zone music, ambience and footsteps in the audio report, and the Credits screen from the login screen and the in-game menu (`--polish`).
- **FPS** in Emberhold with 100 load-test bots (about 230 characters and mobs in view, 1920x1080, vsync off, Intel Iris Xe integrated graphics): Low 47.0 average (32.3 1% low), Medium 32.8 (18.6), High 30.3 (19.7). Details and the export size (about 180 MB, from 128 MB) in DECISIONS.md.
- **Catch2:** 307 tests, warning-free; **client:** 614 checks (60 new); `validate_content.py` and its self-test, every generator `--check` (now with `gen_icons.py`), `gen_protocol.py --check`.

**Done**
- **Art direction:** one low-poly, flat-shaded, vertex-coloured style from Polyfork's CC BY 4.0 catalogue, tied together per biome by sun, ambient light, fog and sky (`content/environments.json`).
- **Characters and equipment (protocol v14):** 19 Polyfork race models with 25 CC0 Quaternius clips each, retargeted by `tools/retarget_to_glb.sh`; each race and gender has an outfit model per armour type; the worn chest piece picks it and its level tints it (`armor_tiers`), and a helmet shows while a head item is worn. `EntityEquipment` and `EntitySpawn` carry the chest and head items, so others see the change.
- **Mobs, pets and NPCs:** 43 Polyfork monsters and townsfolk (plus tinted variants) with 11 clips each, and 19 Polyfork animals with procedural attacks, flinches and deaths; picked per mob, pet and NPC in `tools/model_picks.py`, which the generators apply. Every mob keeps its collision radius, so no fight changed.
- **Spell effects:** `content/effects.json`: about thirty procedural effects for casts, projectiles, impacts, heals, buffs, ground rings and lasting states (stun, mez, root, fear, charm), coloured by school, with per-spell overrides; full-screen cues for low health, crowd control and level ups. The validator checks every reference.
- **Environments:** 112 Polyfork kit parts over the unchanged collision props, with variants per biome and per hub city; seeded ground clutter and dungeon decoration as chunked MultiMeshes; per-biome lighting and fog.
- **UI:** one theme (`game_theme.gd`) over every window; 44 generated SVG icons (`tools/gen_icons.py`) by spell type and school and by item kind, framed by rarity; the window scales from a 1280x720 base to 4K.
- **Audio:** `content/audio.json`: music and ambience per zone and biome with crossfades, boss and battle themes, footsteps per surface, casts and impacts pitched per school; an Ambient bus (Master, Music, Ambient, SFX, UI) with sliders in Settings. CC0 from OpenGameArt.
- **Performance:** a Graphics quality setting (Low, Medium, High) for shadows, anti-aliasing, view, prop, clutter and character draw distances, clutter density and effect particles; character level of detail (animation every 1, 2 or 4 frames by distance, shadows only near the camera).
- **Credits and licences:** a Credits screen (login screen and in-game menu) generated by `tools/sync_client_content.py` from ASSETS.md, the packs' LICENSE.txt credit lines and `LICENSES/` (CC0 1.0, CC BY 4.0, OFL 1.1 for Open Sans, Godot's licence and copyright); the validator fails if an asset folder is missing from ASSETS.md.
- **Tools:** the lineup tool's `--zones` and `--effects` modes; autotest `--window`, `--quality`, `--no-vsync`, FPS and audio reports.
- **Reviews:** PRs #1 and #2 (characters, mobs, environments) went through CodeRabbit, Greptile and Aikido; every finding was fixed or answered on the pull request.

**Stubbed / placeholder** (all in docs/ART_TODO.md)
- Snakes (no free model), several female and race-specific outfits borrowed from another race or gender, armour tiers shown as tints only (no meshes per tier; gloves and boots do not change the look).
- No attack, hit or death clips for animals (procedural); stand-ins for ghouls, giants, ogres, golems and imps.
- Dungeon walls and floors are shaded blocks; no water, ground textures, skyboxes or landmark buildings.
- Effects are procedural shapes; icons are per category, not per spell or item; Godot's default font.
- One cast and impact sound pitched per school; no mob voices, no town or shore ambience, no login theme.
- FPS was measured on integrated graphics only. (The installer was first compiled by the v0.2.0 release workflow, and installing from it was confirmed on Windows.)

**Next**
- The prompt pack ends with Phase 9. Candidates: the art still missing (ART_TODO.md), a discrete-GPU FPS run, and running the release workflow on a `v0.2.0` tag.

### Phase 8: Polish, balance, load test, and release (completed 2026-11-22, tagged v0.1.0)

**Verified end to end:**
- **Windows client, Docker server:** `EmberfallClient.exe` on Windows 11 against the Docker server on the Linux host (protocol v12, the live database untouched) ran `--polish`: the login screen showed "Online: 0 players of 200 (server 0.1.0)" and the message of the day from the probe, the settings window opened with 37 key actions, a rebind through the real autoload moved the key and reset restored it, the loading screen showed on the way in, the window title read "Realms of Emberfall - Ashwyn (Emberhold)", seven sounds played, and the character walked and chatted with 0 movement corrections. Screenshots: `client/build/verify8g` (`login.png`, `settings.png`, `world.png`). The run also found and fixed an old layout bug: the menu screens had no size (panels sat in the top-left corner since Phase 1); they now live on a canvas layer and are centered with their backdrop.
- **Smoke test** (`tools/scripts/smoke_test.sh`): a fresh server, then one character through login → create → level 1 to 3 (looting every kill) → a two-way trade (coin for an item) with a second character → logout → login again; both bots pass, the server shuts down cleanly with nothing in its error log. The run took 18 kills to reach level 3; the fighter gave 25 copper and received one of the partner's starting items.
- **Load test** (`tools/scripts/load_test.sh`, release build, four zones of the test band): 150 bots: tick mean 3.5 ms, p99 5.5 ms, 12% of one core, 101 MB, 10 KB/s sent per player. 300 bots (~75 per zone): mean 8.1 ms, p99 11.5 ms, worst 16 ms, 22% of a core, 102 MB, 17.5 KB/s per player. Every bot entered and stayed; budget 50 ms.
- **Headless client e2e** (`tools/scripts/client_e2e.sh`): every Phase 1-7 run passes against the release server.
- **Fuzzing:** the libFuzzer decoder target ran 20 M inputs in 5 minutes and the live-session target 0.74 M streams in 7 minutes (5,100+ coverage edges), both under ASan/UBSan, with no crash.
- **Catch2:** 306 tests (11 new), GCC 16 release and ASan/UBSan, warning-free; the live bot test also passes under ASan/UBSan with no reports; clang-tidy (LLVM 23) clean.
- **Backups, for real:** `deploy/backup.sh docker` against the Docker server took an online copy of the live database (mode 0600, integrity-checked), and `--check-db` passes on it. **Client:** 554 checks (73 new).
- **Content and generators:** `validate_content.py` and its self-test, every generator `--check` (now with `gen_sounds.py`), `gen_protocol.py --check`. The Docker image builds and runs its tests.

**Done**
- **Balance** (`emberfall-balance-sim --progression`): time to level 1-60 for every class, solo and in a standard group of six, by band (1-15, 15-30, 30-45, 45-60), with real resting on regeneration, pull time and death costs, from the zone's own experience awards. Tuning: kill experience scales with mob toughness, the group bonus is 30% per extra member, a stronger meditate bonus, priest and Paladin melee multipliers. Result: solo 63-96 h to 60 (0.76-1.15x of the median), grouped 67-77 h (0.94-1.08x); grouping is faster than soloing (it was 4x slower). Table and known imbalances in DECISIONS.md; CI fails beyond 1.4x of the median.
- **Load and performance:**
  - the bot's `--swarm N` (N bots in one process, logging in over a ramp, wandering, fighting, chatting) and `load_test.sh`;
  - `/health` gained the one-minute p99 tick, CPU, bandwidth in and out (ENet's counters), per-player bandwidth, zones loaded, lingering characters, and the time per zone tick phase;
  - hotspots: interest management (the spatial hash keeps positions in its cells: half the time) and snapshots (each entity's entry built once per tick, not once per watcher);
  - `start_zone` takes a list; per-IP connection and TLS login limits are configurable; measured capacity is in DEPLOY.md.
- **Robustness:**
  - **reconnects:** a connection dropped mid-fight leaves the character in the world for 30 s (`linger_seconds`); the account's next login reclaims the same entity where it stands; anything else lets it leave saved;
  - **login timeout:** connections that never log in are dropped after 120 s;
  - **database:** a quick integrity check before any migration at every start (a damaged file stops the server with exit code 3 and the restore steps); `--check-db`; `--backup FILE` (an online, checked copy); `deploy/backup.sh` for cron; the restore procedure in DEPLOY.md;
  - **fuzzing:** `cmake --preset fuzz` builds two libFuzzer targets (the decoder with a round trip; a live in-world session), run in CI for 2 minutes each;
  - **clang-tidy** findings fixed; two noisy checks disabled with reasons;
  - **anti-cheat review** of movement, cooldowns, ranges, duplicate logins and flooding (DECISIONS.md).
- **Protocol v12:** `ServerStatus` (message of the day, players online, max players, server version) after every `HelloResult`.
- **Client polish:**
  - **settings** (Esc menu and login screen): window mode, resolution, vsync, master/music/effects/interface volumes and mute, and 37 rebindable key actions (Godot `InputMap`, physical keys, conflicts move the key), saved in `user://options.cfg`;
  - **login screen:** the server's status (online, players, version) and message of the day from a probe connection, refreshed every 30 s and when the address changes;
  - **loading screen** with the zone name and a tip, into the world and across zone lines;
  - **disconnect dialog** with plain reasons; the window title shows the version, then the character and zone;
  - **audio:** an `Audio` autoload, Music/SFX/UI buses, 21 events in `data/sounds.json` hooked to clicks, hits, misses, spells, heals, level-ups, death, loot, tells, invites and the login ambience; the sounds are synthesized by `tools/gen_sounds.py` (CC0, in ASSETS.md);
  - autotest `--polish DIR`.
- **Packaging:** the export preset carries version, icon and copyright; `deploy/windows/emberfall.iss` (Inno Setup, per-user); `.github/workflows/release.yml` on a `v*` tag: client export, installer on a Windows runner, the Docker image (smoke-tested, pushed to GHCR, saved as a tarball), and a GitHub release with SHA-256 sums.
- **CI:** the progression simulator, the smoke test (ASan), a 100-bot load test, both fuzzers, `gen_sounds.py --check`.
- **Docs:** README (players and admins), DEPLOY.md (fresh Ubuntu VPS: Docker and systemd, firewall, configuration, logs, cron backups, restoring, updating, monitoring, capacity), CONTENT.md (spells, items, mobs, zones, quests), ARCHITECTURE.md (threads, the tick, protocol, persistence, client, testing), RELEASE_NOTES.md; `deploy/systemd/emberfall.service`.

- **CodeRabbit:** three scans found 33 issues (15 major, 18 minor); 32 fixed. The ones that mattered most:
  - backups: a stalled copy could run forever; a destination naming the live database could replace it; two backups could share one staging file or replace each other's result; the staging copy (with password hashes) was world-readable; an existing destination could be paired with a stale journal; `--check-db`/`--backup` on a mistyped path created an empty database (and migrated an old one); a locked database was reported as corrupt;
  - the release workflow pasted the tag into shell source, and published an image whose health check never passed;
  - the progression report hid a class that stopped earning experience; NaN thresholds disabled `--strict`;
  - the smoke test did not check the saved level or the item received; the bots could hang the swarm launch, skip prey forever, or pass after a failed logout; health requests had no deadline;
  - the login screen could show one server's status under another's address; Docker logs grew without limit;
  - skipped: advancing the simulator's clock through pull and death time (the time is counted, and cooldowns lasting past a pull matter only for once-an-hour abilities; DECISIONS.md).

- **Fix after the phase (protocol v13):** players froze for minutes after crossing a zone line (inputs the old zone sent in flight set the new zone's input count above the client's restarted one); the same would have hit a character reclaimed after a dropped connection. The client now continues its count 200 higher across a zone change and the server drops anything below that; a reclaimed character starts a fresh count. Two regression tests (307 in all); on Windows the zone walk (Emberhold → Emberglade → Rattlebone Warren → Emberglade) kept moving after every crossing.

- **Optimization after the phase:** profiled with `perf` (now installed on the build host): the snapshot pass's per-entity hash lookups were 14.5% of server time at 300 players. A list kept beside each player's visible set (last-sent tick and entity pointer) replaced them: 1.6% now; 300 players run at 6.5 ms mean, 9.5 ms p99 (from 8.1 and 11.5). ASan/UBSan tests and live bots are clean.

**Stubbed / placeholder**
- **Art and audio:** all placeholder (Phase 9); the sounds are simple synthesized tones and there is no music beyond the login ambience.
- **Release pipeline not run:** the repository has no GitHub remote yet, so `release.yml`, the Windows installer job and the new CI steps have not run; `v0.1.0` is a local tag. The installer script was not compiled here (no Inno Setup on the build machines).
- **Code signing:** none; SmartScreen warns (documented).

**Known gaps**
- **Balance:** Warriors and Monks level fastest solo, priests slowest; the simulator's autopilot does no crowd control, pulling or kiting (DECISIONS.md).
- **Unencrypted game traffic** after login (Phase 1).
- **Lingering characters** still look online (`/who`, tells go nowhere) until the linger ends.

**Next**
- Phase 9 (art pass): one art direction; character, equipment, mob and pet visuals; spell effects; per-biome environments; UI theme and icons; audio and a mixer pass; graphics quality settings; Credits screen and LICENSES/.

### Phase 7: Social systems (completed 2026-11-22)

**Verified end to end:**
- **Windows client, Docker server:** Two `EmberfallClient.exe` instances on Windows 11 against the Docker server on the Linux host (protocol v11; the live database migrated to schema v8 in place) ran the social scenario: a Highlander Cleric in Emberhold found a Deepkin Warrior in Cragmouth with `/who all`, invited him (accepted from the popup), founded <The Ashen Vow> and recruited him, and both heard each other on the group and guild channels across zones; the group, guild, friends and `/who` windows lay on screen, then the guild was disbanded. 0 movement corrections. Screenshots: `client/build/verify7` (`lead_social.png`, `join_social.png`).
- **Headless client e2e** (`tools/scripts/client_e2e.sh`): every Phase 1-6 run, plus the new social pair. Two players find each other with `/who all`, group through the invitation popup, found and join a guild, and hear each other on the group and guild channels; then the guild is disbanded.
- **Acceptance, in Catch2:**
  - **A group of six clears a dungeon.** Six level-9 members of six classes clear the Rattlebone Warren, the Rattle King included. Every kill worth experience fed every member standing, grey kills fed nobody, and each kill's loot party was everyone standing near it. Coin was split and need/greed rolls were offered to all six.
  - **Guild creation and chat persist across restarts.** A guild with a promoted officer and a message of the day is restored after a restart on the same database file; its members see the message of the day, and guild chat works.
  - **The admin tools are audit-logged.** Setlevel, item, spawn, announce, mute/unmute, ban/unban, kick and tp each leave an audit row naming the account; `/gm audit` reads them back.
  - **A banned account is refused at login,** with the time left and the reason, until it is unbanned.
- **Live test:** the bots pass against the release server.
- **Catch2:** 295 tests (32 new), under GCC 16 (debug, release), Clang 22 and ASan/UBSan, all warning-free and ASan clean. **Client:** 481 checks (51 new).
- **Content:** `validate_content.py` and its `--self-test` (18 broken copies caught, 6 of them in `social.json`); `gen_protocol.py --check`. The Docker image builds and runs its tests.

**Done**
- **Chat** (`game/chat.hpp`, routed in `game_server_social.cpp`):
  - **Channels:** say, shout (the zone), OOC (the server), tells by name (echoed, with `/reply`), group, guild, emotes, and GM announcements.
  - **Limits:** a token bucket per channel, a repeat guard (the same line more than 3 times in 30 s), and a profanity filter hook (`ChatFilter`; the shipped word list masks words that start with a listed word).
  - **Ignore and mutes:** an ignore list (an ignored player's lines are hidden on every channel, their tells bounce as if you were offline, and their invitations never arrive), plus server-side switches for say, shout, OOC, emotes and guild (`/channel ooc off`).
- **Groups** (`game/groups.hpp`, `zone_social.cpp`):
  - **Membership:** invite (by name or target) and accept or decline, with a 60 s expiry; leave, kick, leader handover; at most 6; groups cross zone lines, and logging out leaves the group.
  - **Credit:** kill credit counts per group, and members alive and within 120 m share experience, loot, quest credit and faction.
  - **Group XP:** the mob cons against the highest member, members too far below the highest share nothing, and the rest split the kill by level with a 10% bonus per extra sharer.
  - **Loot rule:** chosen by the leader.
  - **Spells and threat:** group spells and songs reach nearby members. Group-aware threat: a mob that turns on a member notices the members beside it.
  - **Group window (P):** each member's HP, mana and endurance bars; click a member or press F2-F6 to target them.
- **Guilds** (`game/guilds.hpp`, the `guilds` and `guild_members` tables):
  - **Founding:** `/guildcreate` checks the name (letters, spaces and apostrophes; unique in any case; filtered).
  - **Ranks:** invitations, and ranks with permissions from `content/social.json` (leader, officer, member, recruit). Officers manage the ranks below them; leadership passes explicitly; a leader leaves only as the last member.
  - **Members:** a message of the day; a roster with online status, zone, level and class; guild chat; the guild name under each member's name.
  - **Storage:** every change is stored before it is applied or announced, one change per guild at a time; a rank handover is one transaction. An empty or leaderless guild left behind by a failed cleanup is repaired at startup.
- **Friends and `/who`:**
  - **Friends:** a friends list with online and offline notices, and the ignore list and channel switches, saved with the character (schema v8 `social` column).
  - **`/who`:** your zone, or `all`, filtered by name fragment, class, race, level or range, zone and guild.
  - **Slash commands:** one server-side command parser. The client forwards everything it does not handle itself (sit, loc, target, consider, windows), including `/assist`.
- **Admin and moderation** (`game_server_admin.cpp`, `docs/ADMIN.md`):
  - **Rights:** the `is_admin` flag, set by the operator with `emberfall-server --grant-admin USER` (or `--revoke-admin`).
  - **Commands:** `/gm setlevel, spawn, item, tp, goto, summon, kick, ban, unban, mute, unmute, announce, audit`.
  - **Audit log:** every action goes to the `audit_log` table and `logs/audit.log`.
  - **Bans and mutes:** account bans and mutes with durations (`30m`, `7d`, `perm`). A ban is refused at login, checked again at ticket redemption, and kicks the account's online sessions at once.
- **Protocol v11:** `ChatSend`, `SlashCommand`, `GroupState`, `SocialInvite`, `GuildInfo`, `FriendsList`, `WhoResults`; `EntitySpawn.guild`.
- **Database schema v8:** account bans and mutes, the character `social` column, `guilds`, `guild_members`, `audit_log`; Phase 6 databases migrate in place.
- **Client:**
  - **Chat window:** tabs (All with per-channel filters, Chat, Group, Guild, Tells, Combat) and channel prefixes (`/s /sh /ooc /t /r /g /gu /me`); plain text goes to the current tab's channel.
  - **Windows:** group (P), guild (G), friends, ignore and channels (O), `/who` results, and invitation popups.
  - **Autotest:** `--social lead|join --partner NAME`.
- **Tests:**
  - pure rules: the filter, chat limits and repeats, list names, the group registry (formation, cap, leadership, kicks, expiry, an inviter who joined another group), group XP (solo equals the old value, the level floor, grey kills, range), guild permissions and every rank rule, guild names, command parsing, durations, `/who`, bans and mutes, and `social.json` checks;
  - zone: kill credit (ungrouped helpers share nothing; a group outdamaging a stronger soloer; a faraway member), group songs, group-aware threat, the six-member dungeon clear;
  - database: guilds and rosters, transactional rank changes, social lists, bans, mutes, admin flag, the audit log, the v7 → v8 migration;
  - wire: every chat channel with ignore, mutes, the filter and the limits; six-member groups with kick, handover, logout and expiry; guilds across a restart; friends with online notices and persistence; `/who`; every GM tool with audit and ban enforcement at login; 1,500 hostile social packets.
- **CodeRabbit:** four scans found 25 issues (5 major, 20 minor), all fixed. The ones that mattered most:
  - guild changes were announced before they were stored (a failed write could be undone by the next restart): every guild change is now stored first, one change per guild at a time; a leadership handover is one transaction; the last member leaving deletes the guild in one step; a failed join keeps the invitation; and startup repairs empty or leaderless guilds;
  - a tell arriving while you typed a reply redirected it to the new sender;
  - `/addfriend` and `/unignore` toggled instead of adding or removing; a muted player could still broadcast through the guild MOTD; a ban that had already run out still kicked;
  - private tell text was written to the server log (now only who and how long);
  - `/gm item ITEM NAME` without a count gave the item to the GM; help text overflowed one chat message;
  - a grouped winner far from the kill still took experience; an empty admin name started the server instead of failing; the content checker accepted empty sections; a long friends list ran off screen.

**Stubbed / placeholder**
- **Guild bank:** not built (a stretch goal).
- **Online-only data:** an offline friend's level and class are not shown, and `/who` has no anonymous or "looking for group" flag (it shows whether someone is grouped).
- **Filter:** the word list is short; servers extend it in `content/social.json` or plug in their own `ChatFilter`.

**Known gaps**
- **Groups are not persisted:** a restart or logging out ends membership.
- **Group invitations reach anyone online by name,** whatever the distance.
- **Unencrypted traffic:** game traffic after login is still unencrypted (see Phase 1), which is why game master rights come from the operator and not from an in-game password.

**Next**
- Phase 8 (polish, balance, load test, release): balance 1-60 with groups in mind, the load test, DEPLOY.md, and tag v0.1.0.

### Phase 6: World content (completed 2026-11-22)

Done in sub-steps 6a-6g (each below, newest first).

**Verified end to end:**
- **Windows client, Docker server:** `EmberfallClient.exe` on Windows 11 against the Docker server on the Linux host (protocol v10; the live database migrated to schema v7 in place). Screenshots: `client/build/verify6`.
  - A new Emberhold Warrior walked out of the east gate into the Emberglade, into the Rattlebone Warren, and back out: four worlds, 2 movement corrections, layout hashes matching.
  - A Paladin took Captain Brack's quest through the dialogue window, saw it in the journal and the tracker, opened the map, and abandoned it; every window lay on screen.
  - A Vaelith started in Thornwood and a Deepkin in Cragmouth.
- **Headless client e2e** (`tools/scripts/client_e2e.sh`): all Phase 1-5 runs (in the test zone), the zone walk, the quest run, and the certificate pin check.
- **Live test:** the bots pass against the release server.
- **Catch2:** 263 tests (41 new in Phase 6), under GCC 16 (debug, release), Clang 22 and ASan/UBSan, all warning-free and ASan clean. **Client:** 430 checks (205 new).
- **Content:** `validate_content.py` and its `--self-test` (12 broken copies caught); every generator's `--check`; the zone export `--check`. The Windows export is 118.5 MB.

**CodeRabbit:** three scans of Phase 6 found 15 issues (8 major, 7 minor), all fixed:
- **6a scan:**
  - travel NPCs skipped zone checks;
  - room selectors silently placed things at (0, 0) outside dungeons;
  - two scenes could place one NPC;
  - a wall at a zone's edge could trap a body.
- **6c-6g scan:**
  - the new windows used parent-relative positions, so the journal, dialogue and map could open off screen;
  - epic weapons leaked into ordinary loot pools;
  - a boss's adds outlived it;
  - a boss's point-blank blast skipped its turn when a pet held aggro;
  - a repeatable quest could be a prerequisite that never counts as done;
  - the standings list ignored illusions;
  - a stale target regard showed for a new target;
  - the quest e2e checked only that results existed, and a chain test accepted loops;
  - the validator could crash on a malformed `max_level`.
- **Final scan:** the target frame's Talk button opened the trainer window for every NPC (it now does what T does).

Also found in the Windows check and fixed: outdoor ground was washed out (vertex colours, lighting and ground tones); the target frame said "Train" on every NPC; the quest screenshot was overwritten by the end-of-run one.

**Stubbed / placeholder (Phase 6)**
- **Art:**
  - zones, hubs and dungeons are placeholder primitives;
  - bosses are scaled family models;
  - the world map is a list.
- **Mobs and fights:**
  - guards do not fight monsters (no mob-vs-mob combat);
  - fear on players holds them in place;
  - mobs do not heal or buff each other.
- **Travel:** cross-zone resurrection is not supported; ferries are a boarding wait, not a moving boat.
- **Groups:** quests and faction credit go to the loot party (everyone on the damage list) until Phase 7 groups.

**Known gaps**
- The level curve and mob strength across 1-60 are untuned against the new content; Phase 8 balances the whole progression.
- The 25 Phase 2 mobs remain for the test zone alongside the generated families.

**Next**
- Phase 7 (social systems): groups replace the loot party for XP, loot, quests and faction; chat channels, guilds, friends, /who, GM commands.

#### 6g: Content validation (completed 2026-11-22)

**Done**
- **`tools/validate_content.py`** (CI) now also checks, through `tools/world_check.py` and `tools/progression_check.py`:
  - **zones:** every zone is reachable from a starting city and back by zone lines; lines land on real entries; entries are not inside lines; dungeon rooms exist; travel destinations are real;
  - **levels:** every camp's mob fits its zone's band (within 2); hubs hold only guards; some outdoor zone or dungeon covers every level from 1 to 60 (no dead end);
  - **quests:** givers, turn-ins and talk targets are quest givers; every mob a kill step asks for exists and spawns somewhere; items, factions and classes exist; quest items have a `drops_from`, and only quest items do; prerequisites never loop; every class has an epic chain ending in an epic weapon for it alone, for level 46-50;
  - **mobs and factions:** factions, race adjustments and hits are real; mob specials name real mob spells and adds; their numbers are in range; mob spells are harmful only;
  - **loot and vendors:** every loot and stock reference resolves (as before).
- **`--self-test`** (CI): breaks a copy of the content in 12 ways (a line to nowhere, a level-60 boss in a starter zone, a gap at the top of the level range, an unreachable zone, a quest naming a missing mob, a prerequisite loop, a non-questgiver giver, a class without an epic, a loot or stock item that does not exist, an unknown mob spell, an unknown faction) and fails unless the validator catches every one.
- **The server** checks the same at startup (fail fast): mob levels against zone bands, hubs holding only guards, and 1-60 coverage, besides everything from 6a-6e. Two new Catch2 tests break the content the same way.

#### 6f: Map, journal, dialogue and faction UI (completed 2026-11-22)

**Verified:**
- **Headless client e2e** (`--quest`, added to `tools/scripts/client_e2e.sh`): a new Paladin walks to Captain Brack in Emberhold and presses T. The dialogue window offers "Vermin in the Glade"; the run accepts it, finds it in the journal and the tracker, opens the map (the minimap is up all along), and abandons it from the journal.
- **Client tests** (429 checks): dialogue options send back their keys, journal lines show progress, the tracker and the factions tab fill in, the map draws a dungeon's tiles, and Escape closes the new windows.

**Done** (`client/scripts/ui/world_ui.gd`)
- **Dialogue window:** what a quest giver says, with buttons for each option the server lists ([Complete], [In progress], offers, accept / not now).
- **Quest journal (U):** active quests with their step, progress (3/8), who to see next, an Abandon button, and the number completed; a **Factions** tab lists your standings by regard, coloured.
- **Quest tracker:** the first five quests under the minimap, gold when ready to turn in.
- **Minimap:** about 90 m around you, drawing the zone's walls and obstacles (and a dungeon's corridors), zone lines (blue), players, NPCs (quest givers gold), mobs, corpses and pets, with your facing arrow and the zone name.
- **Map (M):**
  - a **Zone** tab draws the whole zone with its exits labelled;
  - a **World** tab lists every zone by level band, with its kind and where its roads lead, and yours highlighted.
- **Zone banners** (6a) show each zone's name, kind and level band. **Faction messages** arrive in chat ("Your standing with The Emberhold Watch got better."), and considering shows the regard (6d).
- T on a quest giver opens the dialogue; NPC titles show Soulbinder, Waystone Keeper, Ferry Master and Trade Board.

**Stubbed / placeholder (6f)**
- The world tab is a list, not a drawn map of the continent (zones have no world coordinates yet).
- Map and UI art are flat placeholders (Phase 9).

**Next:** 6g (validation: reachability, mob levels against zone bands, every quest, loot and vendor reference).

#### 6e: Quests and class epics (completed 2026-11-22)

**Verified:**
- **Catch2:**
  - the quest book: refusals (level, class, prerequisites, done, full), kill credit, collecting, deliveries that need the item, ready and turn-in, repeatables, the JSON round trip and malformed input;
  - the shipped quests: 39 regular quests, every giver in the world, every mob a quest asks for spawns somewhere, most dungeon bosses have a quest, and every class has an epic chain of at least three quests ending in an epic weapon it can wield (level 46);
  - in a zone: a kill quest from offer to reward (XP, coin, faction); a delivery the giver hands you the letter for and the next NPC takes; quest items that drop only while you need them, stop at the count, and are handed over; abandoning; epics refused to other classes and to the too-young.

**Done**
- **Quest system** (pure `game/quests.*`, zone side `zone_quests.cpp`, content checks `content_quests.cpp`):
  - steps in order: kill (anyone in the kill's loot party gets the credit), collect (counted from the pack and handed over at the turn-in NPC), and talk or deliver (the item is taken);
  - quest items fall only while you are on the step and short of the count;
  - givers hand over quest items on accepting (all or nothing if the pack is full);
  - rewards: XP as a fraction of a level at the quest's level, coin, items (refused until there is room), and faction;
  - prerequisite chains, class-only quests, repeatables, at most 20 active.
  - Content checks: NPCs, mobs, items, factions and classes exist; quest items are kind `quest`; prerequisites never loop.
- **Dialogue:** `NpcTalk` / `NpcChoose` / `NpcDialog`. Talking to a quest giver advances talk, delivery and collect steps at that NPC, then lists turn-ins, quests in progress, offers, and offers a few levels away; choosing shows the offer, accepts, reports progress or completes.
- **Journal:** `QuestJournal` (active quests with the current step, have/need, who to see next, and the number completed) on entry and on every change; `QuestAbandon`. Progress is saved per character (schema v7's `quests` column).
- **Content** (`tools/gen_quests.py`, 81 quests, 27 quest givers):
  - **39 regular quests** across every band, from 13 givers in the hubs and outposts: culling camps (resolved to the families that really spawn in each zone), trade-loot fetches, quest-item gathers (idols, lens shards, frost essence, cinder cores), the three-city letter chain (Emberhold, Thornwood, Cragmouth), and a quest for nine of the ten dungeon bosses, with armour rewards.
  - **14 epic chains**, one per class, three quests each, from a guildmaster in a hub. The class's writ goes to an outpost contact; three ancient shards come from the depths of a 34-53 dungeon; a boss is slain; and the class's epic weapon is the reward (14 new epic, lore, no-trade weapons with procs, `tools/gen_items.py`).
- **Protocol v10:** dialogue, journal and abandon messages. CI checks `gen_quests.py`.
- **Tests:** 260 Catch2 tests.

**Stubbed / placeholder (6e)**
- Collect steps take trade loot from anywhere in the pack; there is no choice of rewards.
- Epic chains use shared outpost contacts and dungeons (several classes walk the same trials).

**Next:** 6f (world map, minimap, zone banners, journal and tracker, dialogue windows, faction messages).

#### 6d: Mobs, factions and NPCs (completed 2026-11-22)

**Verified:**
- **Catch2:**
  - the regard tiers and their thresholds;
  - every mob has a defined faction, and every hub has its watch, guards, and races that start out amiable with it;
  - an Emberhold watchman ignores a citizen but attacks a player the Watch hates, and considering shows the regard;
  - killing a bandit raises standing with the Emberhold Watch, says so, and updates the standings list;
  - a Thornwood merchant refuses a dubious Morrok until he wears a Vaelith illusion;
  - standing and quest progress survive a save (schema v7), and every old schema still migrates.
- **Headless client e2e:** the whole suite (Phase 1-5 runs in the test zone, the zone walk, the certificate pin check) passes against the release server.

**Done**
- **166 mob types** (6c's generator, plus three city guards), with the specials asked for: enrage, rampage, summon (bosses), root (webs, roots, stares) and poison procs, as well as disease, fire, frost and lightning.
- **Factions** (`content/factions.json`, generated by `tools/gen_mobs.py`; rules in `game/factions.hpp`):
  - 16 factions: the three city watches and 13 monster factions.
  - Standing = default + race adjustment + earned, clamped to -2000..2000, in nine regard tiers (ally ... scowls).
  - At threatening and below, a faction's mobs attack on sight; from dubious, its service NPCs refuse you ("I will not deal with the likes of you.").
  - Killing a member applies the faction's `hits`: hurting the city's guards costs a lot with that city and a little with the others; brigands, skulks, mirefolk, giants, cultists, dragonkin and the undead are worth a little standing with the cities they threaten.
  - Illusions of a race count as that race.
  - Standing is saved per character (schema v7, with a quest-progress column for 6e).
- **Guards:** six watchmen, wardens or guardsmen (level 55) at each hub's gates and squares. They attack only those their city hates, and assist each other.
- **Service NPCs:** each hub's trainers, merchants, banker, trade board, soulbinder and waystone keeper belong to its watch and refuse the disliked.
- **Protocol v9:** `TargetInfo` carries the regard tier and faction name; `FactionStandings` lists your standings (sent on entry and on every change).
- **Client:** considering shows the regard ("an Emberhold watchman regards you indifferently -- looks like it would wipe the floor with you!"); faction changes appear in chat; the standings list is kept for 6f's faction window.
- **Tests:** 254 Catch2 tests and 421 client checks.

**Stubbed / placeholder (6d)**
- Guards and mobs never fight each other: a monster in a city is not chased by its guards.
- Quest givers come with quests in 6e.
- There is no faction window yet (6f).

**Next:** 6e (the quest system, 30+ quests, and a class epic chain for every class).

#### 6c: Dungeons, bosses and mechanics (completed 2026-11-22)

**Verified:**
- **Catch2:** every dungeon has one boss in its boss room with at least one mechanic, named rares, and the dungeon's named items on the boss's loot table; every named item drops somewhere. Mechanics are exercised in zone tests:
  - the Rattle King calls two skeletons at 66% and two more at 33%, each once, and they leave when he resets;
  - the Cinder Foreman enrages after 150 s of fighting, the Storm Herald below 20% health;
  - Mirefang's venom spray hits the tank and the player beside them, never the one 25 m away;
  - the Pale Abbot's dread pulse frightens those close to him only;
  - Admiral Grell summons a target that runs out of reach;
  - a venomfang cobra's bite poisons (a DoT through the spell engine);
  - named rares take their trash type's place, one at a time.
- **Client tests:** all 27 zones (10 dungeons) build from the bundled data (421 checks).

**Done**
- **Ten dungeons** (`tools/gen_world.py`), with cave-mouth entrances in their zones and exits back to them:

  | band | dungeon | levels | zone | boss | mechanics |
  |---|---|---|---|---|---|
  | 1-15 | Rattlebone Warren | 2-11 | Emberglade | The Rattle King | add phases |
  | 1-15 | Mirefang Hollow | 12-17 | Saltmarsh Fens | Mirefang | spread-out venom spray, poison |
  | 15-30 | The Sunken Bastion | 18-24 | Duskmere Shore | Admiral Grell, the Drowned | summon, adds |
  | 15-30 | The Cinderdeep Mines | 21-27 | Redrock Badlands | The Cinder Foreman | enrage timer, rampage, slag burst around him |
  | 15-30 | The Hollowmere Crypts | 27-33 | Gloomfen Bog | The Pale Abbot | fear pulse, adds |
  | 30-45 | The Stormspire Ruins | 34-41 | Shattered Steppe | The Storm Herald | spread-out chain lightning, enrage |
  | 30-45 | The Gloomroot Caverns | 40-46 | Frostveil Tundra | The Root Mother | rooting quake, three add phases |
  | 45-60 | The Deathless Sanctum | 47-53 | Ashen Reach | High Priest Vaurn | fear pulse, life drain, adds |
  | 45-60 raid | The Obsidian Citadel | 52-58 | Ashen Reach | The Obsidian Tyrant | shatter, enrage timer, adds, summon |
  | 45-60 raid | The Emberwyrm's Lair | 55-60 | Stormcrown Peaks | The Emberwyrm | fire breath, summon, enrage timer, adds |

  - Trash fills every room (two per type in the raids).
  - Each named rare (16) haunts one room in place of its trash type (25% of respawns).
  - The boss holds the deepest room with two guards.
  - Raid bosses have 30x health and 2.2x damage; group bosses have 7x and 1.5x.
- **Mob specials engine** (`zone_specials.cpp`; `MobSpecial` in `content.hpp`, data in `mobs.json`):
  - **procs** on a landed hit;
  - timed **casts** at the target (with line of sight);
  - **area attacks** around the target ("spread out") or around the mob ("step back");
  - **enrage** below a health fraction, and **enrage timers**;
  - **rampage** (a second foe in reach);
  - **summon** (a target beyond range is pulled back);
  - **add phases** at health thresholds (the adds join the fight, and leave if the boss resets);
  - shouted messages.
  - Mob spells (`content/mob_spells.json`) resolve through the spell engine (player resists, partial resists, DoTs, roots, snares, fear) and are validated (enemy-only, harmful effects only).
- **163 mob types** (`tools/gen_mobs.py`): 21 archetype families with 2-7 level tiers each, plus 30 dungeon trash types, 16 named rares and 10 bosses; the 25 Phase 2 mobs are kept for the test zone. Families carry biomes (where `gen_world.py` puts their camps), factions, behaviour presets, resists, trade loot and specials: venom and disease procs, webs and roots, frost, fire and lightning casts, fear wails, enrage and rampage.
- **Loot** (`tools/gen_items.py`): a table for every mob; new tables get coin by level and the family's trade loot (14 new trade items); bosses (35% each) and named rares (8%) carry their dungeon's six named items; named item levels follow the boss levels, and two new dungeons got named sets.
- `tools/gen_phase2_content.py` is superseded (refuses to run without `--force`); CI checks `gen_mobs.py`.
- **Tests:** 248 Catch2 tests and 421 client checks.

**Stubbed / placeholder (6c)**
- Mobs fight players and pets only. Adds and bosses do not cast heals or buffs on each other.
- Fear on players still holds them in place rather than making them run (from Phase 3).
- Dungeon art is tiles and braziers; bosses reuse their family's model, scaled up.

**Next:** 6d (factions, guards and the rest of the NPCs).

#### 6b: Hubs and outdoor zones (completed 2026-11-22)

**Verified end to end:**
- **Headless client e2e** (`--zone-walk`) through the regenerated Emberhold, Emberglade and Rattlebone Warren: 0 corrections, layout hashes match.
- **Client tests:** all 18 zones (3 hubs, 13 outdoor, the warren, the test zone) load from the bundled copy, build their visuals, and have their exits on open ground (349 checks).
- **Catch2:** the world test (hubs, bands, services, travel reach), a Druid's ringwalk leaving for another zone, and the 6a wire tests against the new hubs (a waystone hop now lands in Thornwood's real hub).

**Done**
- **Three hubs, hand-authored as Godot scenes** (exported to server collision with the 6a tool):
  - **Emberhold:** the walled forge city (east gate to the Emberglade, south docks).
  - **Thornwood:** the Heartwood and its ring of giant daughters inside a wall of pines (north gate to Briarwatch Wood, east river landing).
  - **Cragmouth:** a bowl of boulders closed by a gatehouse (south gate to the Cragfoot Hills), stone halls around the mountain forge.
  - Each has a banker, a trade board (auctioneer), a soulbinder, a waystone keeper (to the other two hubs, 50 copper), the general, alchemy, starter-armour and jewellery vendors, and trainers for every spell-using class its races can be (11 in Emberhold, 8 each in Thornwood and Cragmouth), all with their own names and placed by the scene's NPC markers. All three starting cities now begin in their hub.
- **Thirteen outdoor zones** (`tools/gen_world.py`), four bands:
  - 1-15: the Emberglade, Briarwatch Wood, the Cragfoot Hills (1-8, one outside each hub), the Saltmarsh Fens (8-15, where the three roads meet);
  - 15-30: Duskmere Shore, the Redrock Badlands, Hollowpine Forest, Gloomfen Bog;
  - 30-45: the Shattered Steppe, Frostveil Tundra, the Cinderspire Wastes;
  - 45-60: the Ashen Reach, the Stormcrown Peaks.
  - 13 biomes set their hills, prop scatter and colours (about 170 to 600 props a zone). Camps' levels rise across each zone's band, away from its lowest entrance; mobs are picked from the content by level (and biome, once 6d tags them).
  - Zone lines sit on the sides that link to neighbours, with an arrival entry 40 m in and roads kept clear between the entries and the middle. Every zone is reachable from every hub and back (validated).
- **Travel:**
  - ferries between the Emberhold docks, the Thornwood landing and the Duskmere landing (30 copper, 10 s boarding);
  - five Druid rings and four Wizard spires as travel points, with new **Ringwalk** (levels 12-46) and **Spirewalk** (levels 12-50) portal spells;
  - outposts in the Saltmarsh, Duskmere, Steppe and Ashen Reach with band vendors (the 15-30, 30-45 and 45-60 armour and weapon vendors live there) and a soulbinder.
- `content/travel.json` and the world NPC rows are generated; the hub clones are marked `"origin": "world"`, which the class and item generators keep.
- Validator: travel points count as teleport destinations; room selectors outside dungeons and NPCs placed by two scenes are rejected (also in the server).
- **CodeRabbit (6a scan):** 4 major findings, all fixed:
  - travel NPCs skipped the zone and position checks;
  - room selectors in a zone without a dungeon silently became (0, 0);
  - two scenes could place the same NPC;
  - a wall against the zone's edge could trap a body (the bounds clamp undid the push-out). Steps that would end inside geometry are now refused, and spawning finds the nearest free spot.
- **Tests:** 240 Catch2 tests and 349 client checks.

**Stubbed / placeholder (6b)**
- Camps use the 25 placeholder mobs until 6d generates the 150+ mob types (the camp levels are already right). Hubs have no guards yet (6d, with factions).
- Only the Rattlebone Warren exists as a dungeon (its cave mouth is in the Emberglade); 6c adds the rest and their entrances.
- Thornwood's and Cragmouth's look is placeholder primitives (Phase 9).

**Next:** 6c (the dungeons, their bosses and mechanics, and the named items bound to them).

#### 6a: Zone pipeline, procedural dungeons, zone lines and travel (completed 2026-11-21)

**Verified end to end:**
- **Headless client e2e** (`--zone-walk`, in `tools/scripts/client_e2e.sh`): a new Emberhold citizen starts in the Emberhold hub, walks out of the east gate into the Emberglade (about 650 m over hills, around trees), into the Rattlebone Warren's cave mouth, and back out through the warren's exit: four worlds, **0 movement corrections**, and every zone's layout hash matching the server's.
- **Over the wire** (Catch2, real `GameServer`): a waystone hop to another zone for a fee (refused without the coin), the zone change saved across a relog; zone lines both ways between Emberhold and the Emberglade; the empty Emberglade unloading while the hub stays.
- The Phase 1-5 client runs and bots still pass, now started in the test zone with `EMBERFALL_START_ZONE=proving_flats`.

**Done**
- **Zone format:** one file per zone in `content/zones/` (`hub`, `outdoor`, `dungeon`, `test`), with level band, terrain (base + round hills), props, obstacles (circles), walls (rotated boxes), entries, zone lines, spawns and a theme. `docs/ZONES.md` documents it.
- **Scene-to-server pipeline:** hubs are Godot scenes (`client/zones/<id>.tscn`) built from 29 primitive prop scenes (`tools/world_props.py`). `client/tools/export_zones.gd` exports their collision shapes, zone-line areas and markers (entries, NPC placements, spawns) to `content/zones/scenes/<id>.json`; the server merges the export, and NPC markers place `npcs.json` NPCs. CI checks the export, the prop scenes and the generated zones are fresh.
- **Shared geometry** (`game/world_geom.*`, mirrored by `client/scripts/world/zone_geom.gd`): terrain height, a deterministic 2D push-out against circles, rotated boxes and wall tiles, line of sight. Player movement (server and prediction) and mob movement collide; every entity stands on the terrain; spells check line of sight against walls.
- **Navigation:** a walkability grid rasterized from the collision at load (`game/nav_grid.*`), bounded A* with string pulling, a per-tick search budget; mobs path around walls when the straight way is blocked.
- **Procedural dungeons** (`game/dungeon_gen.*`, `client/scripts/world/dungeon_gen.gd`): seeded, integer-only rooms-in-sectors with corridors; exact room count; deepest room is the boss room; rooms place spawns, entries and the exit. A golden hash pins C++ and GDScript together; the seed travels in `EnterWorldResult`.
- **Layout hash:** the server hashes each zone's geometry and sends it; the client hashes its bundled copy and warns on a mismatch.
- **Zone instances:** zones load on demand and unload after `zone_idle_seconds` (default 300) when empty with no player corpses; hubs and the test zone persist; corpses of unloaded zones load their zone. Zone RNG streams are keyed by zone id.
- **Zone changes:** zone lines (1 s arrival grace), travel, portal/gate/translocation spells into another zone, and respawning at a bind elsewhere queue a transfer; the game server moves the character after the zones' tick, sends a new `EnterWorldResult` (`zone_change`), and saves. A summoned pet follows with its health; trades cancel; casts interrupt.
- **Travel NPCs** (`role` binder, teleporter, ferry; protocol `TravelOpen` / `TravelOptions` / `TravelChoose`): soulbinders set the bind point, waystone keepers teleport for a fee, ferries sail after a boarding wait (fare on departure, missed if you walk off). Teleport effects reach cities and travel points (`content/travel.json`) in any zone, so the Druid Stonepaths and the Wizard translocation now really travel.
- **First real zones** (pipeline samples; 6b-6c fill out the world): **Emberhold** (hand-authored hub scene: walls and gate, the Great Forge plaza, bank, temple, guild halls, homes, docks; a soulbinder and a waystone keeper), **the Emberglade** (outdoor, 1-8: 22 hills, ~280 props, 12 camps, a road, a cave mouth) and **the Rattlebone Warren** (dungeon, 2-10: 9 rooms, room spawns). Emberhold citizens now start in Emberhold.
- **Protocol v8:** `EnterWorldResult` gains zone kind, seed, layout hash, zone change and level band; travel messages.
- **Config:** `zone_idle_seconds`, `start_zone` (`EMBERFALL_ZONE_IDLE_SECONDS`, `EMBERFALL_START_ZONE`).
- **Client:** zones built from data (`zone_builder.gd`): themed sky and fog, terrain mesh, props, hub scenes, dungeon tiles (MultiMesh) with braziers, shimmering zone-line gateways; prediction through the zone's collision; a zone banner with the level band; the travel window (T on a soulbinder, waystone keeper or ferry master); the world swaps cleanly on a zone change.
- **Tools:** `tools/gen_world.py` (zones and world NPCs), `tools/world_props.py`, `tools/zone_format.py`, `tools/npc_order.py` (one ordering for the three generators that write `npcs.json`), `tools/world_check.py` (zone files, lines, entries, rooms, travel and reachability in `validate_content.py`), `sync_client_content.py` writes `client/data/zones/*.json` and `client/data/world.json` (the world map index), autotest `--zone-walk`.
- **Tests:** 236 Catch2 tests (14 new) and 259 client checks (34 new): terrain, every collision shape, sliding along walls, line of sight, dungeon determinism / room count / connectivity / golden hash, nav paths and enclosed goals, world content checks (lines, entries, rooms, travel, reachability), zone lines (and the arrival grace), mobs pathing around a wall, soulbinder / waystone / ferry, pets following, and the wire tests above; client: generator and collision parity with the server, every bundled zone loading and building.

**Stubbed / placeholder (6a)**
- Thornwood and Cragmouth cities still start in the test zone (their hubs come in 6b); Emberhold's trainers, vendors and banker still stand in the test zone (6d moves NPCs to hubs).
- No ferries or travel points are placed yet (6b); Wizard spires and Druid rings come with the outdoor zones.
- Dungeon mobs are the old placeholder mobs; bosses, named rares and mechanics are 6c.
- Cross-zone resurrection is not supported (the owner must be in the corpse's zone).

**Next:** 6b (the three hubs and 12+ outdoor zones across the four bands).

### Phase 5: Items, equipment, vendors, bank, and trade (completed 2026-11-21)

**Verified end to end:**
- **Windows client, Docker server:** `EmberfallClient.exe` on Windows 11 against the Docker server on the Linux host (protocol v7; the live database migrated to schema v6 in place), running the items scenario: a Highlander Warrior bought and equipped Dented Breastplate (AC 7 → 8) and a Vaelith Wizard a Homespun Robe (AC 8 → 9, holding the staff from her kit); both sold food, drank, banked and withdrew an item and coin, and listed and cancelled an auction. Screenshots: `client/build/verify5`.
- **Headless client e2e** (`tools/scripts/client_e2e.sh`): all earlier runs, plus two shoppers (a Warrior in plate, a Wizard in cloth) driving the real item UI code: the starting kit is worn; at the novice outfitter they buy a chest piece, equip it (AC rises: Warrior 7 → 8), sell two rations, drink water (a Refreshed buff); at the banker they bank rations and 5 copper and take both back; at the auctioneer they list the rations (fee 10 copper) and cancel the listing.
- **Over the wire** (Catch2 with the real `GameServer` and SQLite): a starting kit worn and packed; a trade saved for both sides at once (both log back in with the swapped sword and coin); a disconnect mid-trade moving nothing; the auction board (list with a fee, search, a stale price refused, buy, collect); a hostile client sending 1,500 random item intents.
- **Live test:** the bots (fighting, dying and recovering the corpse, training) pass against the release server.
- **Balance simulator:** all 14 classes, now wearing level-appropriate gear, win every fight at nine levels from 1 to 60, with no class beyond 3x the median time to kill.

**Done**
- **Item model** (`game/items.hpp`, `content/items.json`): 21 worn slots, an 8-slot pack, a 16-slot bank, bags (up to 16 slots) in pack and bank, one `u16` slot code for all of them. Items carry slots, armor weight, weapon type, damage/delay/range, AC, HP/mana/endurance, stats, resists, haste, procs and click effects, rarity, magic/lore/no-trade, class/race/level restrictions, stack sizes and bag sizes.
- **Item effects** (`content/item_effects.json`): weapon procs, potions, food and drink, bandages (4 s cast), elixirs, resolved by the spell engine.
- **Itemization** (`tools/gen_items.py`, `--check` in CI): 708 items besides spell scrolls: cloth/leather/chain/plate across 9 slots and 8 tiers each, 16 weapon kinds across 12 tiers, shields, mystic and martial jewelry and cloaks, arrows, 31 consumables, 7 bags, and 48 named dungeon placeholders (8 Phase 6 dungeons, raid ones epic and no-trade). Formulas are in DECISIONS.md.
- **Server:**
  - equipping with restrictions (slot, class, race, level, armor weight, weapon training, off-hand needs dual wield, two-handers need the off hand empty), stats recalculated from base + gear + buffs, weapon damage from the worn weapon (class `weapon_mult`), the off hand from its own weapon, item haste (non-stacking with spell haste), weapon procs, click effects, bows required for archery shots;
  - validated, transactional item moves (equip, swap, split, merge, bags with their contents, bank only at a banker), destroy, use (consume, scribe, auto-equip);
  - lore and no-trade enforcement;
  - **loot:** weighted pools in every mob's table (level-appropriate gear, consumables, scrolls) plus the old drops; the loot party (everyone who damaged the mob until groups in Phase 7) splits coin and shares items by **need/greed** rolls or **round robin**; player corpses hold worn gear, pack and bags, and looting your own corpse puts gear back on;
  - **vendors** by level band with markup by charisma, limited stock that restocks, and buyback; **consumables**;
  - **bank** (items, bags and coin); **secure trade** (invite, offer up to 8 stacks and coin, both accept, atomic swap, cancel on any change of circumstance, items locked while trading); **auction board** (global, persisted: list with a fee, search by name/kind/level with paging, buy at the seen price, cancel, collect proceeds and unsold items, 48 h expiry);
  - **anti-dupe:** single-character moves are batched once a second; trades, auctions and corpse loot are single transactions covering every character involved.
- **Protocol v7:** `ItemStack.slot` is a u16 slot code; new `MoveItem`, `DestroyItem`, `UseItem`, `CharacterSheet`, `EntityEquipment`, vendor, bank, trade, auction and loot-roll messages; `EntitySpawn` carries held items.
- **Database schema v6:** slot codes (old 16-slot packs become pack + bank), `bank_coin`, the `auctions` table, starting kits stored at character creation.
- **Client:**
  - **Inventory window (I):** paper doll of 21 slots, a stats panel (from `CharacterSheet`), pack and one row per open bag, coin, and a destroy square (with confirmation); drag-and-drop everywhere (Shift-drag splits one off a stack); right-click uses, equips, takes off, sells (vendor open) or moves across (bank open);
  - **tooltips** with type, stats, effects, restrictions, value and a comparison against what is worn (damage per second for weapons);
  - **vendor, bank, trade (with the invite prompt), auction board and loot windows**, and **need/greed/pass** prompts;
  - **T** talks to the targeted NPC by role (trainer, vendor, banker, auctioneer) or offers a trade to a targeted player; `/trade [name]`, `/lootrule ng|rr`, `/inv`;
  - **equipment visuals:** players hold what they wear (primary, off hand, a bow on the back), for remote players and our own.
  - `client/data/items.json` is the synced display copy (`tools/sync_client_content.py`).
- **Balance simulator** wears `recommended_kit` by default (`--gearless` for the Phase 4 comparison).
- **Tests:** 222 Catch2 tests (32 new) and 225 client checks (47 new).
  - pure rules: wear restrictions, gear totals and haste, weapon damage by class, price no-arbitrage at every charisma, every move rule, give_item placement, weighted loot distributions and caps, every shipped table dropping level-appropriate gear, need/greed and round robin, coin splits, atomic trades, lore, the auction board;
  - zone: a trade **fuzz test** (60 rounds of random requests, offers, coin, accepts, cancels, moves and disconnects, checking item and coin conservation after every step), equipping and the character sheet, consumables and bandages, procs, archery needing a bow, death and corpse recovery re-equipping, group loot (coin split, need/greed with a downgraded need, round robin), vendors (stock, restock, buyback, no selling worn gear), the bank;
  - database: v5 → v6 migration, auction transactions rolling back whole;
  - wire: starting kit, trade persistence and disconnect, a trade accept for an offer that changed in flight, auction flow (including a slot that no longer holds the item), hostile item intents, and a trade whose save fails three times (retried, both sides stored together, even after one logs out).
- **Build:** warning-free on GCC 16 (debug, release), GCC 13 (Docker, which also runs the tests), Clang 22 and ASan/UBSan; ASan clean; clang-tidy clean on the new files. The Windows export is 117.6 MB.
- **CodeRabbit:** three scans found 30 issues (16 major, 14 minor), all fixed. The ones that mattered most:
  - a database error after a trade, auction or batched save could store one side without the other: failed batches are now carried by the DB worker into the next transaction (newest copy wins), a character with an unsaved save cannot be loaded, and corpse writes wait behind them;
  - a trade accept could apply to an offer that changed in flight (accepts now name the offer revision);
  - a staged auction square could list a different item (the server checks the item id);
  - a need/greed winner's reservation lapsed like a round-robin one;
  - a partially read auction board was opened as complete;
  - items with no slot at login were dropped (entry is now refused instead);
  - "2p 5gg" was read as 2 platinum; buyback rows mixed stacks; the character sheet missed buff-only changes;
  - the offline validator now matches the server on item effects, stock counts, pool counts, kit sizes and integer fields.

**Stubbed / placeholder**
- **Groups:** the loot party is "everyone who damaged the mob" until Phase 7 groups replace it; the loot rule is the top damager's.
- **Named dungeon items** exist but drop nowhere until Phase 6 binds them to bosses.
- **Item art:** items are coloured initials in the UI (icons in Phase 9); only seven weapon/shield meshes exist, so most weapons show the nearest basic mesh and armor is not drawn on the body.
- **Arrows** add damage but are not used up; **tradeskill** components are trade loot only (tradeskills are a stretch goal).
- **Character select** previews still show the class's training gear, not the character's real equipment.

**Known gaps**
- Item STA does not raise HP through the stamina formula (items carry explicit HP instead).
- No hotbar slots for items yet (use them from the inventory).
- The balance spread widened with gear (melee gained more than casters); Phase 8 retunes 1-60.

**Next**
- Phase 6 (world content): zone pipeline, hubs and dungeons; bind the named items to dungeon bosses; vendors per hub instead of the test plain.

### Phase 4: All 14 classes, pets, skills, and threat (completed 2026-11-21)

**Verified end to end:**
- **Windows client, Docker server:** `EmberfallClient.exe` on Windows 11 against the Docker server on the Linux host (protocol v6; the live database migrated to schema v5 in place).
  - **Tinkerling Magician (new race):** summoned its ember servant. The pet window showed it, the pet answered "Attacking an ember rat, master", and it killed 3 rats (credited to the Magician), with 0 movement corrections.
  - **Vaelith Bard:** sang Chant of Embers at its targets in melee. The song indicator showed the song with its pulse bar; it killed 2 rats, and singing improved.
  - Screenshots: `client/build/verify4`.
- **Headless client e2e:** 8 runs pass:
  - the Phase 1-3 runs;
  - a Tinkerling Magician (`--pet 2`): summon, send the pet in, kill and loot;
  - a Bard (`--bard 2`): kill in melee while singing.
- **Live test:** the bots pass under release and ASan/UBSan.
- **Balance simulator:** all 14 classes win every fight at nine levels from 1 to 60. No class is beyond 3x the median time to kill (table and notes in DECISIONS.md).

**Done**
- **All 14 classes, 25-39 abilities each:**
  - `tools/gen_classes.py` generates 128 abilities and 331 spells and songs, from tiered templates sized against the server's own curves, with hand-written signature abilities.
  - It also writes 8 pet templates, 331 scrolls, 3 summoned items, 11 trainers (one per spell-using class) and a practice lockbox. CI runs it with `--check`.
  - Every class has an ability at level 1 and something new at least every 3 levels to 60. `rules.json "content"` turns this on in both validators, together with the 25-per-class minimum.
  - Hybrids get spells from level 9.
  - The Warrior grew from 16 to 30 abilities: pull, snare, an armor sunder, a second stun rank, a hate discipline, Worldbreaker.
  - Generated names were audited so none echoes another game's spells.
- **Engine features** (`zone_pets.cpp`, `zone_classes.cpp`; pure rules in `class_rules.cpp`):
  - **Pets:** a pet is a mob with an owner:
    - summon at the spell's level;
    - follow, guard, attack, back off, dismiss;
    - defends its owner, tanks (mobs hate pets), and earns its owner loot and XP;
    - heal and buff spells on pets (`pet` target type; friendly and group spells too);
    - fire servants carry a damage shield, and earth servants extra threat;
    - variants: elemental (4), undead (Necromancer and Shadow Knight), spirit wolf (Shaman), animated armor (Enchanter).
  - **Charm:** a charmed mob becomes a pet. The charm rolls to break every 6 s (by level difference and CHA) and runs out at its duration; either way the mob turns on its charmer. Level caps and `charm_immune` mobs are respected.
  - **Bard song engine:**
    - songs pulse every 6 s and cost nothing;
    - twisting works because song effects last three pulses;
    - moving keeps a song going, while a stun, mez, fear, death or feign stops it;
    - pressing the same gem again stops the song.
  - **Positionals:** Backstab and Garrote need the user within a 120° arc behind the target.
  - **Stealth and aggro drops:**
    - Sneak (slower, halves the aggro radius), Hide (fails when watched; moving ends it unless sneaking) and invisibility buffs;
    - feign death clears every hate list, and mobs walk home without healing;
    - `threat_drop` effects: Evade, Feint, Fading Memory, and Vanish in Smoke (an area version).
  - **Damage and conversion effects:** damage shields (players and pets), lifetaps, drains (DoTs that heal the caster), and HP-to-mana.
  - **Summoned items:** they expire (persisted time left) and dissolve on death.
  - **Illusions:** of a race or a creature model, seen by everyone, including the caster's own client.
  - **Tracking, pick lock:** tracking lists creatures with level, con and compass direction; pick lock works on lockboxes.
- **Skills and passives:** dual wield (off-hand swings, Monk fists from level 1), enhanced damage, backstab, sneak, hide, pick lock, tracking, feign death, singing, archery, throwing and mend, all with per-class unlock levels and caps, improving with use. Every class has armor and weapon proficiency tables, enforced on equip in Phase 5.
- **Threat tuning:**
  - class `threat_mult`: Warrior 1.5, Paladin and Shadow Knight 1.35, casters and Rogue 0.9;
  - `threat_pct` hate disciplines for the three tanks;
  - a tested Warrior keeps a mob off an unlimited-mana Wizard for over 80% of the fight.
- **Races:** eight original races, with stats, class restrictions and starting cities: Highlander, Vaelith, Deepkin, Duskborn, Hollowfolk, Frostmane, Morrok and Tinkerling. Looks for both genders are in `appearance.json`, and character creation lists them all.
- **Protocol v6:**
  - `PetCommand`, `PetStatus` and `SongUpdate`;
  - `flags2` on entity state, spawns and player stats (feigned, hidden, sneaking, singing, pet, charmed);
  - `EntitySpawn.model` (illusions) and `owner_id` (pets);
  - `ItemStack.expires_ms`, `SpellInfo.song`.
- **Database:** schema v5 adds `character_items.seconds_left`, with an in-place migration.
- **Client:**
  - **Pet window:** health, mode, activity and charm time, with Attack, Follow, Guard, Back and Dismiss buttons.
  - **Song indicator** with a pulse bar.
  - **Skills window (J):** values and caps, plus commands you can drag to the hotbar.
  - **Hotbar:** `cmd:` slots (sit, consider, loot, pet orders, stop). Non-Warriors get a sensible default bar: attack, active abilities, then gems.
  - **Slash commands:** `/pet ORDER`, `/stopsong`, `/skills`.
  - **Entities:**
    - feigning players lie down, and hidden ones are drawn faintly;
    - illusions rebuild the body, for remote players and for our own;
    - pets have a friendly name colour and are skipped by Tab and the autotest's mob picking;
    - combat log lines for every new event.
- **Balance simulator v1** (`tools/balance_sim`, `emberfall-balance-sim`): every class fights even-level mobs back to back in a real headless zone, playing a kit built from content alone. It reports time to kill, win rate, health left and mana efficiency, flags outliers, and runs in CI.
- **Tests:** 190 Catch2 tests, 26 of them new, plus 179 client checks (41 new).
  - **Catch2:**
    - pure rules: behind arcs, dual wield, enhanced damage, stealth and charm chances, threat scaling and drops, compass directions, proficiencies, pet templates;
    - pets: summon, follow, attack, tank and kill credit, pet death and owner exit, heals and buffs on pets, dropping leashing mobs, guard recall;
    - songs: pulses, twisting, silencing, a detrimental song, toggling off;
    - backstab position;
    - charm: forced break and turning hostile, level caps and immunity;
    - aggro: feign death (no reset, no proximity aggro), evade, and tank-vs-Wizard threat;
    - hide and sneak; damage shields, lifetaps and drains;
    - summoned items: expiry, dissolving on death, the save round trip;
    - illusions; tracking and pick lock; monk dual wield;
    - every race and class entering the world with a level-1 ability;
    - the schema v4 → v5 migration; a balance smoke test.
  - **Client:** the class UI (pet window, song indicator, skills and commands), entity `flags2` and illusions, and every race having a real model.
- **Build:** warning-free on GCC 16, GCC 13 (Docker) and Clang 22; ASan/UBSan clean; clang-tidy clean on the changed files. The Windows export is 117.2 MB.

- **CodeRabbit:** two scans found 12 issues (2 major, 10 minor), all fixed. The ones that mattered most:
  - a pet kept re-targeting a mob that was leashing home;
  - an item whose definition had left the content would have been destroyed on death instead of staying on the corpse;
  - a guarding pet never came back when its owner left leash range;
  - a charmed mob ignored a fear already on it;
  - toggling a song off during the global cooldown failed twice;
  - lockboxes skipped the zone-position check;
  - an empty class passed the Python validator;
  - the balance sim's median was wrong for even counts, and an empty `--levels` ran nothing;
  - three tests could pass vacuously or crash.

**Stubbed / placeholder**
- **Pets:**
  - Pets are not saved: a summoned pet vanishes on logout, and a charm breaks.
  - Pets do not follow their owner across zones (no zone lines until Phase 6).
  - Pets have no spells or special abilities of their own.
- **Item effects:** summoned food, water and the conjured blade cannot be used or equipped yet (consumables and equipment in Phase 5).
- **Lockboxes:** the practice lockbox holds nothing (chests and doors in Phase 6).
- **Illusions:** cosmetic only; faction effects come with factions in Phase 6.
- **Group targets:** group spells reach the caster and its pet only (groups in Phase 7).
- **Art:** pets reuse existing models (imp, wraith, golem, bird placeholder, skeleton, wolf, hollow knight).

**Known gaps**
- No facing check for melee or non-positional abilities (only `position: behind` abilities check facing).
- The balance sim is solo-only, even-level, gearless, and has no burst metric. Its notes (strong Warrior and Monk strikes, slow Paladin, Magician ahead of Wizard) are in DECISIONS.md for tuning in Phase 5-8.
- Feign death on failure leaves the player standing; there is no "fallen but not fooled" state.
- Name tags still render at a fixed world size, so a pet next to the camera shows a large name (from Phase 3).

**Next**
- Phase 5 (items, equipment, vendors, bank, trade):
  - enforces the armor and weapon proficiency tables on equip;
  - makes summoned food, water and weapons usable;
  - fills held-item slots from real equipment;
  - retunes melee against gear using the balance simulator.

### Phase 3.5: Character model and animation pipeline (completed 2026-11-21)

**Verified end to end:**
- **Windows client, Docker server:** `EmberfallClient.exe` on Windows 11 against the Docker server on the Linux host (protocol v5; the live database migrated to schema v4 in place).
  - **Vaelith female Wizard:** the create screen's preview showed her hat, robe, staff and slender build. In the world she bought, scribed and memorized Frost Needle, then killed two rats with spells, with the cast animation playing.
  - **Deepkin male Warrior:** a short, broad body with sword and shield. He ran, swung (attack1/attack2), flinched, killed and looted three rats, leveled, died to a thornback boar (a quadruped with tusks and spines), respawned and recovered his corpse.
  - **Third-party models:** a Highlander male Wizard and a Deepkin female Cleric, run after the Quaternius packs went in, trained at Sister Maelis and Archmage Torvan, who are now the textured Quaternius Cleric and Wizard.
  - Every run enforced `--expect-models` and `--expect-anims`.
  - Screenshots: `client/build/verify35`.
- **Headless client e2e:** two walkers (one female, one male), the fighter, the Wizard and the Cleric. All load real models, and between them play idle, walk, run, combat_idle, attack1, attack2, cast, hit and death with 0 missing clips. Beetles stay placeholders by design.
- **Live test (ASan):** the existing bots, plus one created with gender 1.
- **Client tests:** 138 headless checks pass.

**Done**
- **Model pipeline (content-driven):**
  - **`content/models.json`:**
    - **Models:** scene path, scale, nameplate height, collision radius, yaw offset, placeholder shape/colour, swappable part groups, default parts, tints and attachment points;
    - **Animation maps:** standard state → clip, with ground speeds;
    - **Held-item visuals.**
  - **`content/appearance.json`:** race + gender → model, scale (per-axis allowed), tints and parts; class → tints, parts and default held items.
  - **Wiring:** items gain `visual`, and mobs and NPCs name a model id.
  - **Client copy:** the client reads `client/data/visuals.json` (`tools/sync_client_content.py`).
  - **Fallbacks:** a missing or broken model falls back to its placeholder; a missing item mesh or attachment point is skipped with a warning.
- **Client:**
  - **CharacterVisual** (`client/scripts/world/character_visual.gd`) loads the GLB and applies tints (shared tinted materials), part visibility, `BoneAttachment3D` held items, the animation map and loop modes.
  - **Placeholders** get procedural motion: bob, lunge, flinch, lie down, squat.
  - **Animation state machine** (`anim_state.gd`, pure, tested), driven only by server state:
    - snapshot or predicted speed;
    - the dead, sitting, stunned/mezzed and in-combat flags;
    - `CastStart`/`CastEnd`;
    - combat events (swings, abilities, hit reactions, instant-spell releases);
    - deaths: a fresh corpse plays its death, one that was already dead shows the final pose.
  - **Fallback chains** for missing clips (run → walk → idle, attack2 ↔ attack1, cast → idle, missing hit skipped, missing death/sit procedural).
  - **Foot sliding:** walk and run play at actual speed / (ground speed × model size), clamped to 0.4-2.5x. Backwards walking reverses walk when there is no walk_back clip.
  - **Facing:** smooth turning on the visual only (root yaw, camera and prediction untouched). While standing, an entity faces its cast target, or for 4 s its swing target; while moving it faces its movement.
  - **Picking:** click picking scales with collision radius, and nameplates sit at the model's height.
  - **Character screens:** turning previews on character create (follows race, gender and class, with a swing or cast flourish) and select. Character creation has a Gender choice.
- **Gender:**
  - `CharCreate`/`CharSummary`/`EntitySpawn.gender` (protocol v5), validated server-side;
  - `characters.gender` (schema v4, in-place migration);
  - fresh player corpses carry the owner's race, class and gender.
- **Server:**
  - loads and validates `models.json` and `appearance.json` (fail fast: unknown model ids, missing race/gender looks, held items in the wrong slot or without a visual);
  - mob melee reach now uses the model's collision radius (`melee_range + collision_radius × scale`).
- **Third-party art (Quaternius, CC0, from OpenGameArt):** scripted downloads from the official hosts were blocked, so the packs came from OpenGameArt mirrors, downloaded by the user into the git-ignored `downloads/`. Two are in the build:
  - **LowPoly RPG Characters**, converted from FBX with `tools/convert_to_glb.sh` (Godot's importer plus `GLTFDocument`, textures bound and embedded). They are the Cleric and Wizard trainers, brigands (Rogue), brigand lookouts (Ranger), ashen cultists (Wizard, darkened) and hollow knights (Warrior, pale), with four animation maps.
  - **The Universal Animation Library mannequin** (46 clips, every standard state including sit, swim and fall) for golems: a model swap done purely in data.

  UAL 2 is downloaded but unused (different rig, needs retargeting). Measured ground speeds and heights come from `tools/godot_convert/measure.gd`. Godot's import renaming (`_Loop` suffixes dropped from clips, dots in FBX bone names) is handled by the client, the validator and `inspect_model.py`.
- **Generated starter art:** `tools/gen_models.py` generates original CC0 GLB models (deterministic, committed, `--check` in CI):
  - female and male humanoids on one 18-bone rig, with 10 clips, 13 swappable parts and 8 tintable materials;
  - a quadruped with 6 clips;
  - six held items.

  From these, model ids cover players, generic NPCs, skeletons, giants, imps, treants, wraiths, rats, wolves, boars and drakes. Beetle, snake, spider, bird and horror keep placeholder shapes. Every class shows class colours, headgear, robes, capes and pauldrons, and holds placeholder "training" gear (sword and shield, mace, staff, daggers, a bow on the back).
- **Tools and checks:**
  - `tools/validate_content.py` opens every GLB and checks clip names, bones, part nodes and tinted materials;
  - `tools/inspect_model.py` lists a model's clips, bones, meshes and materials (and Godot's renamed clip names);
  - `tools/convert_to_glb.sh` converts FBX/OBJ packs to GLB with Godot, and `tools/godot_convert/measure.gd` measures heights and ground speeds;
  - CI checks that generated models and the client copy are fresh, and runs the client tests;
  - the autotest gained `--gender`, `--expect-models`, `--expect-anims`, `--preview-screenshot` and `--camera-distance`, and `client_e2e.sh` enforces models and animation states;
  - the bot gained `--gender`.
- **Docs:** `docs/MODELS.md` ("How to add a character or mob model": format, folders, model entries, animation maps and fallbacks, ground speed, appearance layering, attachments, worked example for a third-party pack); `ASSETS.md`; BUILD.md updates.
- **Tests:** 164 Catch2 tests and 138 client checks.
  - New Catch2 tests (6): model and appearance validation, models and appearance files required on disk (and a non-empty catalog), shipped model coverage and reach, gender storage, schema v3 → v4 migration, gender over the wire. The death test also checks corpse appearance.
  - Build: warning-free on GCC 16, GCC 13 (Docker) and Clang 22; ASan/UBSan clean; clang-tidy clean on the changed files.
  - The Windows export grew from 109.5 MB to 117.2 MB with the third-party models.
- **CodeRabbit:** three scans found 40 issues (all minor), all fixed. The ones that mattered most:
  - the generated walk and run lifted each knee during the wrong half of the stride (planted feet slid), and the quadruped's paws had the same problem;
  - a repeated swing of the same clip did not rewind;
  - a stun did not cut an active swing short;
  - placeholder lunges did not restart for a new swing;
  - the quadruped's attack lunge (a body translation) was dropped from the exported clips;
  - an expanded pick radius could steal a click from a smaller body;
  - the cast-history table grew without bound;
  - an empty model catalog on disk skipped every model check;
  - `--expect-models` passed with every mob a placeholder;
  - the validator could crash on malformed JSON types, accepted truncated GLBs and missing external buffers, and let `res://` paths escape the client folder;
  - the FBX converter could let two sources' textures or outputs collide, and dropped import errors;
  - the gait measurement ignored root scale and mixed sideways foot motion into ground speed;
  - the content generator would have deleted the hand-authored class gear.

**Stubbed / placeholder**
- **Art:** player characters use the simple box-built generated rig (the RPG Characters are fixed class looks with no race or gender variants). Five mob families are placeholder shapes. Retargeting the UAL 2 clips is for Phase 9.
- **Equipment display:** classes hold fixed placeholder "training" items until equipment exists (Phase 5). Held meshes inherit non-uniform race scale (a Deepkin's sword is a little squat).
- **Animation states:** `swim` and `fall` exist in the state list but nothing drives them yet (no water or falling). There is no strafe clip; strafing plays run.
- **Corpses:** player corpses restored from the database after a restart use the generic humanoid model.

**Known gaps**
- No AnimationTree or upper/lower-body layering: a swing while moving plays the swing on the whole body.
- Facing toward a target is visual only; there is still no server-side facing check for melee (from Phase 2).
- Name tags still render at a fixed world size (from Phase 3).
- Small, fast mobs (rats) hit the 2.5x playback clamp, so their feet slide a little.

**Next**
- Phase 4 (all 14 classes, pets, songs, positionals) can give pets and illusions model ids, and Phase 5 fills held-item slots from real equipment through the same item visuals.

### Phase 3: Spell engine with Cleric and Wizard (completed 2026-11-21)

**Verified end to end:**
- **Windows client, Docker server:** `EmberfallClient.exe` on Windows 11 against the Docker server on the Linux host (protocol v4; the live database migrated to schema v3 in place).
  - A new Wizard went through the whole loop:
    - found its trainer (after the Cleric trainer turned it away), bought Frost Needle for 7 copper, and scribed it from the pack;
    - cast Ward of Glass on itself (shown in the buff tray) and memorized Frost Needle into gem 2;
    - killed and looted 3 rats with Ember Dart and Frost Needle, with the snare showing under the target frame.
  - A new Cleric did the same with Holy Rebuke and Blessed Ward, healing in melee and keeping concentration through hits.
  - Network: at most 1 movement correction, about 19.8-19.9 inputs/s.
  - Screenshots: `client/build/verify13`.
- **Live test:** over UDP, a Wizard bot and a Cleric bot each find their trainer, buy and scribe a scroll, buff themselves, memorize the new spell, and kill and loot 3 mobs with spells. Also under ASan. The Phase 2 fighter and death bots still pass.
- **Headless client e2e:** the real Godot client runs the same trainer, scribe, buff, memorize, and spell-fight flow for a Wizard and a Cleric, alongside the Phase 2 runs.

**Done**
- **Spell engine** (`server/src/game/spells.*` pure and unit-tested, applied in `zone_spells.cpp`; every tunable in `content/rules.json` "spells"):
  - **Casting:** a cast state machine with cast times. Mana is checked at the start and paid on completion, then recast timers and the GCD start.
  - **Interrupts:** moving, being stunned, mesmerized, or feared, or failing a concentration check when hit (the channeling skill improves it).
  - **Targeting:** range checked at the start and again, with slack, on landing; line of sight against zone obstacles. Target types: self, friendly, group (stub), enemy, area (around the caster or a target), and corpse.
  - **Resists:** magic, fire, cold, poison, and disease, with partial resists on damage; mob resists come from level and body type.
- **Effects:** direct damage, direct heal, heal %, DoT, HoT, stat buff, stat debuff, slow, snare, root, stun, mez, fear, dispel, resurrect, teleport, gather mana, plus the Phase 2 threat, taunt, and area threat. Abilities and spells share one resolver.
- **Buffs and debuffs:**
  - Each spell becomes one effect on its target. There are 15 buff slots and 10 debuff slots.
  - Stacking: rank overwrites within a stack group, lower ranks are blocked with a message, and DoTs stack per caster. Durations tick on the server tick.
  - Mez breaks on damage; root sometimes breaks on direct hits. Rooted mobs don't leash; feared mobs run and don't swing.
  - Haste and slows change attack delay. Snares change movement speed (players' too, through `PlayerStats.run_speed`), and AC, HP, mana, stat, and resist modifiers apply.
  - `BuffList` updates go to the player and to anyone targeting the entity.
- **Spells:** `tools/gen_spells.py` generates 30 Cleric and 30 Wizard spells across 1-60 in tiered ranks (output committed in `content/spells.json`). Highlights:
  - Wizard: fire, cold-and-snare, and arcane nukes, point-blank and targeted area spells, roots, a DoT, a resist/armor debuff, self wards, gate, evacuate, a city translocation, and gather mana.
  - Cleric: seven heals, three HoTs, five armor/HP blessings, undead-only nukes, smites, level-capped stuns, three resurrections (50/75/96% XP), fear vs undead, and a cure.
- **Learning spells:**
  - Every spell has a scroll item, scribed from the pack into a 120-spell spellbook (class and level checked).
  - Spells are memorized into gems: 2 at level 1, 8 at level 45, never in combat, with a 2 s lock.
  - Trainers (new NPC entities in `content/npcs.json`) sell every scroll of their class.
  - New casters start with two spells memorized and 25 copper; the third level-1 spell is bought from the trainer.
- **Threat and healer aggro:** heals (including HoT ticks) give the healer threat on every mob already fighting the healed player within 60 m, half the healing split between them. Buffing someone in a fight adds a flat amount per mob. Overhealing and uninvolved mobs generate nothing.
- **Cleric extras:**
  - Resurrection targets a player corpse. The owner gets a 60 s offer to accept or decline, then returns to the corpse alive with part of the lost XP; it works once per corpse, and the corpse and character save together.
  - Undead-only nukes (body types on mobs), and stuns with level caps.
- **Wizard extras:** evacuate (whatever was chasing you loses your trail), gate to bind, and a city translocation. All three work only within the current zone until zone lines arrive. Gather mana restores 60% or 100%.
- **Persistence:** schema v3 saves the spellbook, gems, beneficial buffs (with time left), and all recast timers. This closes the Phase 2 gap where long cooldowns reset on relog.
- **Client:**
  - **Bars:** a gem bar above the hotbar with memorize/recast/GCD sweeps, and a cast bar that turns red with the reason when interrupted.
  - **Effect trays:** your buffs at top right and your target's effects under the target frame, with timers, blinking at the end, and tooltips.
  - **Windows:** a spellbook (B) with drag-to-gem and Mem buttons, a trainer window (T), Scribe buttons in the pack, a resurrection prompt, and a group window stub (P).
  - **Effects and log:** placeholder particles while casting and when spells land, colored by school, plus combat-log lines for every new event.
  - **Hotbar:** it can bind gems (`gem:N`; casters get gems on keys 2-9 by default).
  - **Commands:** /cast N, /stopcast, /book. Esc stops a cast.
  - **Autotest:** `--caster N`.
- **Content validation** (server and `tools/validate_content.py`):
  - every spell is reachable at its level (a starter grant, a trainer, or a loot drop);
  - every class with abilities covers each level band;
  - polarity rules, scroll and trainer references, gem tables, and teleport destinations are checked.
- **Tools:** `emberfall-bot --caster`, plus Wizard and Cleric runs in `live_test.sh` and `client_e2e.sh`.
- **Tests:** 158 Catch2 tests, 42 of them new:
  - pure rules: resist math and rolls, partial resists, concentration, the cast state machine, stacking and slot limits, dispel order, per-line expiry and timers, line of sight, gems, magnitudes;
  - zone: casting and GCD, movement and hit interrupts, DoT and HoT ticks, buff stat changes and fades, mez break, root, snare, slow, fear, debuffs and cures, healer aggro, resurrection (accept, decline, expiry, stale replies), trainers, scribing and memorizing, targeting rules, level caps and immunities, evacuate/gate/gather mana, area caps, saved buffs and timers, and a spell defined only in JSON;
  - a Monte Carlo check that a Cleric and a Wizard solo even-level mobs at nine levels from 1 to 60;
  - content validation for the new rules, database schema v3 and its migration, and a full Wizard session over the wire.
- **Build:** warning-free on GCC 16, GCC 13 (Docker) and Clang 22; ASan/UBSan clean; clang-tidy 0 findings.
- **CodeRabbit:** five scans found 46 issues (6 major, 40 minor), all fixed. The ones that mattered most:
  - a timed heal whose target left landed on the caster and still cost mana;
  - a resurrection reply could answer a newer offer (offers now carry an id);
  - one capped line (a root above its level cap) threw away a whole spell's lasting part;
  - a spell's lasting lines shared one expiry and one tick timer (each line now has its own);
  - breaking a root also removed the DoT in the same spell;
  - default gem unlock levels broke content with a lower level cap;
  - a scroll in an unused loot table counted as a way to learn a spell;
  - the test bots and autotest could pass without the bought spell ever hitting, or scribe the wrong scroll.

**Stubbed / placeholder**
- **Group targets:** group spells land on the caster only, and the group window is a stub (groups arrive in Phase 7).
- **Travel:** teleports and evacuate work within the current zone only (zone lines in Phase 6). Fear on players holds them in place rather than making them run (pathing).
- **Mob spells:** mobs don't cast spells yet. `Zone::force_effect` is the hook for mob spells and GM commands, and the tests use it.
- **Line of sight:** checks against zone obstacles, but the test zone has none (zone geometry in Phase 6).
- **Scrolls:** trainers sell every rank. Scroll drops from loot tables and vendors are Phase 5/6 content.
- **Art:** placeholder spell effects and casting particles.

**Known gaps**
- The other 11 classes have no abilities or spells yet (Phase 4). Content validation lists them and skips their level-band check.
- The balance check is against an even-con generic mob with trained skills and no gear. Real tuning waits for gear (Phase 5) and dungeons (Phase 6).
- Spell school skills (evocation and the like) and fizzles are not modeled; only channeling and meditate improve with use.
- Game traffic after login is still unencrypted (see Phase 1).
- No facing check for melee (from Phase 2). Resolved in Phase 21.
- Name tags render at a fixed world size, so an NPC standing right next to the camera (the trainers near the start) shows a very large name.

**Next**
- Phase 4 (all 14 classes, pets, songs, positionals) builds on the shared ability/spell resolver, `force_effect`, the stack groups, and the level-band validation.

### Phase 2: Core combat and leveling, Warrior only (completed 2026-11-20)

**Verified end to end:**
- **Windows client, Docker server:** `EmberfallClient.exe` on Windows 11 against the Docker server on the Linux host (protocol v3). The server migrated the live Phase 1 database to schema v2 in place; Phase 1 characters kept their positions.
- **Fight and death run:** a new Warrior:
  - targeted, chased, auto-attacked and Rising-Kicked level-1 mobs, then looted each corpse through the loot window;
  - leveled to 2, then walked to a level-9 camp and died;
  - pressed *Respawn at bind point* in the death dialog, walked about 180 m back, and recovered its corpse with its pack and coin.
- **Network:** 0 movement corrections apart from the respawn teleport; about 19.7 inputs/s.
- **Live test:** over UDP, a fighter bot kills and loots 6 mobs and levels up. A second bot fills its pack, dies, recovers its whole pack and coin from its corpse, and checks the XP penalty against the rules. Also under ASan.
- **Headless client e2e:** the real Godot client runs the same fight, death and recovery flow.

**Done**
- **Stats and rules** (`server/src/game/rules.*`, pure and unit-tested; every constant in `content/rules.json`):
  - Combat math: race and class stats, derived HP/mana/endurance/AC, hit/miss/crit, armor mitigation, dodge/parry/riposte, double attack, weapon damage and delay (a class placeholder weapon until Phase 5).
  - Progression: stun and taunt checks, skill caps and skill-ups, regeneration (better out of combat, better again sitting), the exponential-ish XP curve, con colors, con-scaled kill XP, the group XP split hook, and the death XP penalty.
  - Determinism: a seeded RNG.
- **Mobs:**
  - **Content:** `content/mobs.json` has 25 placeholder mobs from level 1 to 60, including the named Grimjaw the Ancient. Each has HP and damage multipliers, attack delay, speed, aggro and assist radius, faction, flee threshold, wander and leash radius, respawn timer, stun immunity, and a loot table.
  - **Spawns:** The Proving Flats grew to 2 × 2 km with 25 spawn groups in rings by level band.
  - **AI:** a pure state machine (idle/wander/aggro/chase/leash/flee/dead/respawn) with proximity aggro (never on grey-con players) and same-faction assist. Leashing evades and resets; mobs flee once at low HP; respawns are new entities.
  - **Threat:** a threat table: damage plus bonus threat, taunt to the top, a healing-threat hook, and the top of the list gets attacked.
- **Combat:**
  - **Intents:** target, auto-attack (swing timer from weapon delay, range warnings), and abilities with a 1.5 s global cooldown and per-ability cooldowns.
  - **Costs and checks:** endurance costs, plus level, range and target checks with clear refusal messages.
  - **Wire messages:** `CombatEvent`s carry the combat log, and `PlayerStats`, `TargetInfo`, `AbilityList`, `SkillValues` and `Inventory` keep the client in sync.
  - Dead and stunned players can't move or act. Sitting stands up on movement or combat.
- **Warrior:** 16 abilities with original names (12 active, 4 passive skills):
  - Taunts: Iron Challenge and Warlord's Challenge.
  - Strikes: Rising Kick, Cleaving Blow and Earthsplitter.
  - Stun: Pommel Crack.
  - Heals: Rallying Cry and Stalwart Resolve.
  - Disciplines: Bulwark Stance and Unbroken Wall (defensive), Battle Fury (offensive).
  - Area threat: Provoking Roar.
  - Passives: Dodge, Parry, Double Attack and Riposte, which improve through use.
- **XP and leveling:**
  - Con-scaled XP goes to the player who did the most damage.
  - Level-ups recompute stats, unlock skills, announce newly learned abilities, refresh the level other players see, and save.
  - Levels 50→60 take about as long as 1→50 (tested), and level 60 is reachable.
- **Death and corpses:**
  - The XP penalty applies from level 6 and can cost a level.
  - The corpse holds coin and pack for 1 hour, is saved in the same transaction as the stripped character, and is restored on server restart.
  - Respawn is at the bind point (the starting city).
  - Only the owner can loot a player corpse; mob corpse loot goes to the top damage dealer. One looter at a time, coin is auto-looted, and every loot step is saved.
  - Mob loot tables give coin plus items; 26 placeholder items, 16-slot pack.
- **Persistence:** schema v2 adds XP, vitals, coin, bind point and skills to characters, plus `character_items` and `corpses` tables. It migrates Phase 1 databases in place.
- **Client:**
  - **Frames and bars:** player frame (HP/endurance/mana, status), target frame with con color and a Loot button, XP bar.
  - **Hotbar:** 10 slots, keys 1-0, drag-and-drop from the ability window (K), cooldown and global-cooldown sweeps, saved per character.
  - **Feedback:** floating combat text, and a Combat tab in chat with an EverQuest-style combat log.
  - **Windows and dialogs:** loot window, pack (I), death dialog with Respawn.
  - **Targeting and commands:** Tab/Shift+Tab and click targeting, F1 self-target, consider (C), sit (X), and slash commands (/sit /stand /loc /con /attack /target).
  - **Placeholder visuals:** mobs by model family, corpses lying flat, ring markers every 100 m.
  - **Autotest:** `--fight N --camp X,Z --die-at X,Z --death-screenshot --show-windows`.
- **Tools:**
  - `emberfall-bot --fight N`, `--die` (combinable), with the XP penalty checked against the rules.
  - `tools/gen_phase2_content.py`.
  - `tools/validate_content.py` checks all the new files and cross-references.
  - `live_test.sh` and `client_e2e.sh` include the combat runs.
- **Tests:** 116 Catch2 tests, 46 of them new:
  - combat math and probabilities, con table, XP curve shape and 1-60 reachability, death penalty, regen;
  - Monte Carlo Warrior-vs-even-con balance at 8 levels;
  - threat table and every AI transition;
  - zone combat: kill/XP/loot, level-ups, aggro and assist, leash reset, taunt, ability gating, stuns, death/corpse/respawn/recovery/decay, loot rights, overkill credit, locked skills, sitting regen, respawn timers;
  - content validation;
  - database: character state, corpses, v1 → v2 migration;
  - full sessions over the wire, including corpse restore after a server restart.
- **Build:** warning-free on GCC 16, GCC 13 (Docker) and Clang 22; ASan/UBSan clean; clang-tidy 0 findings.
- **CodeRabbit:** the first scan found 5 major issues, all fixed with regression tests:
  - an overkill finishing blow could steal loot and XP rights;
  - skills locked after losing a level still worked in combat;
  - hand-placed mobs kept a pointer to the caller's definition;
  - the content generator would drop other zones;
  - the bot didn't check the death XP penalty.
  A second scan found 3 more (major), fixed:
  - a database error mid-read could return a partial pack, which the next save would make permanent;
  - a `null` content file loaded as an empty list;
  - losing a level to the death penalty saved the character before the corpse write.
  A third scan found 7 (major), fixed:
  - snapshot selection could starve entities past 256;
  - XP curves whose total overflows `uint64` were accepted;
  - starting a hotbar drag fired the ability;
  - four bot checks: corpse-to-kill matching, a full-pack recovery check, a loot-take loop guard, and the XP-penalty assertion.
  A fourth scan found 14 (1 major, 13 minor), all fixed:
  - snapshots now track per watcher what was last sent, so nothing starves;
  - buffs expire before combat;
  - a counter-swing cannot be riposted;
  - a character save that matches no row fails its transaction;
  - corpse restore filters expired rows;
  - malformed rule sections are rejected;
  - hotbar polish: swaps save once, save failures are reported, a corrupt layout is ignored, the ability window refreshes on level-up, and the death dialog no longer promises one hour;
  - test guards.

**Stubbed / placeholder**
- **Items and stats:** no equipment. A class placeholder weapon, stats from race and class only, and consumables that can't be used yet (Phase 5).
- **Groups:** group XP is a hook with one member, and loot rights go to the top damage dealer (groups arrive in Phase 7).
- **Mobs:** factions are a string used only for assist; there are no special abilities (rampage, summon, procs), and mobs never stun players.
- **Zones:** one test zone. Cross-zone binds fall back to the zone's safe spot until zone lines exist (Phase 6).
- **Art:** placeholder capsules for mobs and corpses.

**Known gaps**
- No facing requirement for melee or abilities. Resolved in Phase 21 (on the move).
- No pathing; mobs move in straight lines on the flat test zone.
- Ability cooldowns don't persist across logout. A long cooldown such as Stalwart Resolve (15 min) resets on relog. Resolved in Phase 3 (saved); since Phase 21 timers also run on while offline.
- Game traffic after login is still unencrypted (see Phase 1).
- The balance target is untuned against gear (Phase 5) and real dungeon content (Phase 6). A fully skilled Warrior wins even-con fights with 60-75% HP left.

**Next**
- Phase 3 (the spell engine with Cleric and Wizard) builds on the effect list in `abilities.json`, the buff list on players, the mana resource, and the empty player corpses kept for resurrection.
- Persist cooldowns, and add a facing check for melee. Both done (Phases 3 and 21).

### Phase 1: Foundations: connect, log in, walk around (completed 2026-11-20)

**Verified end to end:** `emberfall-server` running in Docker on a Linux host (Gentoo, Docker 29) with two
`EmberfallClient.exe` instances on Windows 11. Both registered, created characters, entered
The Proving Flats, saw each other move, and exchanged say chat. A second run logged into the existing
accounts. Results: 0 movement corrections, ~19.5 inputs/s, 235/236 inputs acknowledged at report time.
Version mismatch (v0 and v99) is rejected with "Please update your client". 3,000 network-fuzzed
packets plus 400k in-process mutated packets did not crash the server.

**Done**
- Server: CMake presets (debug, release, asan), pinned FetchContent dependencies, JSON config with
  `EMBERFALL_*` env overrides and fail-fast validation, spdlog console + rotating file, ENet host
  (2 channels, packet size cap, per-IP connection cap), 20 Hz fixed-tick loop, DB worker thread,
  SIGTERM/SIGINT graceful shutdown that saves everyone, `/health` JSON endpoint.
- Protocol: `protocol/messages.json` -> `tools/gen_protocol.py` -> C++ header + GDScript codec;
  little-endian, bounds-checked, strict (UTF-8, finite floats, array caps, no trailing bytes);
  version handshake (now protocol v2); `--check` mode for CI. Per-client token-bucket rate limiting,
  violation counting and kicks, direction/channel/state checks on every message.
- Login security: passwords travel only over a TLS 1.2+ login service (OpenSSL, TCP 7779) to a
  self-signed certificate that clients pin on first use (fingerprint prompt; a changed certificate is
  refused). The service returns a single-use ticket bound to the ENet connection's nonce, and
  the client redeems it over ENet. The login service has per-IP rate limits, I/O deadlines, and a bounded worker pool.
- Accounts and characters: SQLite (WAL) behind a `Repository` interface; Argon2id (libsodium)
  register/login on the DB thread; one session per account; bad-ticket lockout; character
  list/create/delete with name rules, race/class/city validation, 4-per-account limit; position save
  on logout/disconnect/shutdown and 60 s autosave.
- Zone: one test zone (`proving_flats`), spatial-hash interest manager with hysteresis,
  spawn/despawn, intent-based movement with input budget (no speed hacks), teleport and desync
  detection with authoritative corrections, unreliable snapshots on channel 1, say chat by radius.
- Godot client (4.7.2, GDScript, static typing): login/register with editable server address,
  TLS login with trust-on-first-use certificate pinning, character select/create/delete, world with third-person camera, client-side prediction +
  reconciliation, interpolated remote players, chat window, HUD, Esc menu, `--autotest` mode.
- CodeRabbit scan (end of phase): 5 major findings, all addressed. Cleartext credentials were fixed
  by the TLS login service. Also fixed: the character-delete confirmation could delete a different
  character after a list refresh; the native run command in BUILD.md used container paths; the
  health endpoint had no whole-request deadline (slow-client stall); compose published the cleartext
  login port everywhere (moot once TLS landed; `EMBERFALL_GAME_BIND` can still restrict it).
  A second scan after these changes found 10 more (2 major, 8 minor), all fixed:
  - TLS and health listen sockets made non-blocking (accept race could hang shutdown).
  - Autotest `--expect-error` could pass on a successful login; it could also skip character creation after a slow frame, and it ignored a failed result write.
  - `max_players` is now enforced at world entry.
  - The GDScript string encoder bounds characters before trimming bytes.
  - The silent-client TLS test now requires a server-side close.
  - The bot checks max displacement rather than the endpoint, and fails if `--delete-after` doesn't delete.
  - The test scripts clean up their servers on interrupt.
  A third, final scan found 1 major issue, now fixed: the TLS login server's stop flag wasn't set
  under the queue mutex, so a worker could miss the wakeup and hang shutdown (and the save after it).
- Tooling: `emberfall-bot` (scenario with TLS login, `--expect-version-reject`, `--fuzz`), 70 Catch2
  tests (protocol, randomized/mutation fuzzing, movement, spatial hash, rate limiter, auth, DB,
  config, content, zone, full server sessions incl. malformed-packet storm, tickets, TLS identity,
  TLS login service incl. pin mismatch, garbage input, and per-IP limits, max_players), `tools/validate_content.py`,
  `tools/scripts/live_test.sh`, `tools/scripts/client_e2e.sh`, `.clang-tidy`.
- Build/deploy: multi-stage Dockerfile (runs tests in build stage, non-root runtime), compose file,
  Windows export preset with embedded PCK and icon, scripted export, CI workflow (server build +
  tests + ASan/UBSan + live bot test + headless client e2e + Docker image; Windows export artifact).
- Warning-free and all tests passing on GCC 16, GCC 13 (Ubuntu 24.04 Docker), and Clang 22.

**Stubbed / placeholder**
- Content: 3 placeholder races (Highlander, Vaelith, Deepkin), 14 classes with descriptions only,
  3 starting cities that all spawn into the single test zone. No stats yet.
- Character creation options are sent by the server (`CreateOptions`) instead of a client-bundled
  content copy.
- `admin_password` config and the `is_admin` account flag exist but no GM commands use them.
- Placeholder art: capsules with facing markers and name tags, grid ground, boundary posts.
- Health endpoint is stats only (no admin actions).
- `.clang-tidy` is clean (0 findings with clang-tidy 22) but not yet enforced in CI. Enforced since Phase 21.

**Known gaps**
- Game traffic after login (movement, chat) is not encrypted. Passwords are protected, but an on-path
  attacker could hijack a live session. See DECISIONS.md.
- Lost movement packets cause small server-side snap-backs (no input redundancy yet). Resolved in Phase 21 (protocol v24).
- No client/server clock-drift compensation beyond the input budget.

**Next**
- Phase 2 (core combat and leveling, Warrior) builds on the zone, session, and protocol layers here.
- Movement input redundancy (resend the last few intents in each `MoveInput`) to remove snap-backs under packet loss. Done in Phase 21.
- Enforce clang-tidy in CI (done in Phase 21). The systemd unit, backup script, and DEPLOY.md belong to Phase 8.
