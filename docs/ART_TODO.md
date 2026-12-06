# Art still needed

What the game borrows or fakes today, most visible first. When a real asset arrives, list it in
[ASSETS.md](../ASSETS.md), map it in `content/appearance.json` or `content/models.json`, and strike it here.

## Performance

Characters have no lower-detail meshes, so distant ones only animate less often and stop casting
shadows. Medium holds about 33 FPS in a 230-character crowd on integrated graphics; a mid-range
discrete GPU was not available to measure.

## Audio

Music, ambience, footsteps and most effects are CC0 packs (ASSETS.md). Each spell school has its own
generated cast and impact sound, and lightning, smites, meteors and swarms their own impact (Phase 23).
Still missing: recorded spell sounds (the generated ones are synthesised), mob voices (the RPG Sound
Pack has some that are not wired up), ambience for towns, shores and plains (they keep a generated
pad), snow footsteps, and a login theme. The weather loops (rain, storm, wind, blizzard), thunder and the
night ambience are generated (Phase 24); one night loop serves every outdoor biome.

## UI

The theme and icons are generated (game_theme.gd, tools/gen_icons.py). Each spell and item icon is
composed from a glyph, a sigil, rank pips and a stat gem (Phase 22). The display font, the window and
button frames and the login backdrop are generated too (Phase 26: tools/gen_font.py, tools/gen_ui.py),
and so are the HUD's frames, bars, hotbar and gem sockets, tabs and minimap bezel (Phase 27).
Still missing: a body font with character (Godot's default font is used for text), accented letters in
the display font, drawn buff icon rims, and a login scene per race or city.

## Spell effects

Effects are procedural shapes in the spell's colour (content/effects.json). Signature looks per spell
line, area rings sized to each spell and weapon trails came in Phase 22; generated sprites (flame,
smoke, spark, frost and holy-light flipbooks, glowing projectile heads, lightning bolts and a rune
circle for area spells) in Phase 23. Still missing: hand-painted sprites, beams that are more than a
glowing rod (life taps, mind spikes), and the shafts of light of smites drawn as light rather than solid
cylinders.

## Environments

Every zone prop, hub building, ground clutter and dungeon decoration now uses Polyfork kit parts.
Since Phase 11 the ground, water, sky and dungeon walls and floors are textured (generated detail
maps, DECISIONS.md). Still placeholder or plain:

| Missing | Stand-in today |
|---|---|
| Dungeon wall and floor meshes (arches, pillars, doorways) | Textured blocks; a Dungeon & Crypt kit is in production at Polyfork |
| Waterfalls, rivers that fall downhill, shoreline foam on still water, reflections of the world | Still water sheets that reflect only the sky; rivers (Phase 25) flow level, with foam along their banks |
| Moving clouds | Still clouds (a moving sky costs a radiance update every frame); since Phase 24 they thicken and darken with the weather |
| Rain splashes, wet and snowy ground, a drawn lightning bolt in the sky | Rain, snow and ash fall as generated sprites; lightning is a flash of light (Phase 24) |
| Road edges (kerbs, ruts, puddles), stone bridges | Roads and streets are painted on the ground; bridges are generated timber (Phase 25) |
| A carved waystone and gateway | Generated box models with glowing runes (Phase 25) |
| Distinct landmark buildings (the bank hall, the temple) | Stretched village houses and the stone chapel |

## Creatures

Beasts, insects, birds and drakes use Polyfork's animals (CC BY 4.0), which come with idle, walk and
run clips only (plus fly, crawl and a fire breath on some). Attacks, hits and deaths are procedural
(a lunge, a flinch, rolling onto the side). Still missing:

| Missing | Stand-in today |
|---|---|
| Snakes (six vipers, adders, asps and cobras, among them Hissra the Coiled) | The low placeholder shape; Polyfork has no snake |
| The fen basilisk and the bog serpent | The crocodile and the stone centipede |
| Attack, hit and death clips for every animal | Procedural motion |
| A harpy (the cliff harpy) and a hawk (the thunderhawk) | The crypt bat and a tinted owl |
| A heron (the marsh heron) | The herring gull |
| Distinct drakes per element (basalt, storm, cinder) | Four Polyfork dragons, two of them shared |
| Birds that fly above the ground | Birds walk, and run with their flying clip at ground level |

## Mobs and NPCs drawn by a stand-in

| Missing | Stand-in today |
|---|---|
| Ghouls | The Bloated Drowned Seaman, tinted green |
| Frost and storm giants | The Ember-Cracked Troll, tinted |
| Ogres | The Orc Brute |
| Moss and storm golems | The Mud Colossus and Cathedral Statue, tinted |
| Imps and fire sprites | The Magma-Cracked Goblin |
| Female soulbinders, healers and druids | Mirwen and the Forest Witch, shared by many NPCs |
| A few class trainers and epic quest givers | Player outfit models (the same as players of their city's races) |

The old procedural models (skeleton, giant, imp, treant, wraith, rat, wolf, boar, drake; about 0.5 MB)
are no longer used by any mob, NPC or illusion; only the generic humanoid stays in use, for restored
player corpses. The Quaternius RPG Characters and mannequin were removed from the build.

## Player characters (Phase 9)

Every race, gender and armour type has a Polyfork model (CC BY 4.0), but several combinations borrow
another race's or gender's model. `content/appearance.json` lists each race's `outfits`.

| Missing | Stand-in today |
|---|---|
| Female Morrok (orc), all armour types | The male orc models (Warrior, Hunter, Berserker) |
| Female Tinkerling (gnome), all armour types | Elf Mage (cloth, leather) and Human Knight (chain, plate), scaled to gnome height |
| Female Hollowfolk (halfling), all armour types | Human Assassin (cloth, leather) and Human Knight (chain, plate), scaled to halfling height |
| Female Deepkin (dwarf) leather, chain and plate | The Dwarf Priest in every armour type |
| Female Highlander and Frostmane cloth | Elf Mage (Highlander) and Human Assassin (Frostmane) |
| Female Vaelith and Duskborn leather, chain and plate | Human Assassin and Human Knight, slightly slimmed |
| Male Vaelith and Duskborn cloth | Human Mage, slightly slimmed (the hood hides the ears) |
| Male Highlander leather | Human Mage (coat and hood) |
| Male Hollowfolk plate | Gnome Warrior scaled up |
| Male Deepkin cloth | Dwarf Berserker |
| Frostmane (both genders) | Human models scaled up 12% with pale skin; no race of its own |
| Duskborn (both genders) | Elf and human models with a grey skin tint |
| Male human plate | Human Warrior (chainmail); no plate-armoured man |
| Gnome and Dwarf Knight heads | The Dwarf Knight has no scalp under its helmet, so its helmet always shows |

Polyfork's creator can make these as variations (a gender swap, other outfits), but downloading
variations needs a paid Polyfork plan. Any CC0 or CC-BY rigged humanoid with a Mixamo-named skeleton
retargets the same way (`tools/retarget_to_glb.sh`).

Armour tiers are shown only as a tint over the outfit (`appearance.json` → `armor_tiers`); there are
no distinct meshes per tier, and gloves, boots, shoulders and the like do not change the look.
