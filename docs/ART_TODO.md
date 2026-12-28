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
The weather loops (rain, storm, wind, blizzard), thunder and the night ambience are generated (Phase 24).
Phase 28 added a generated login theme, generated ambience for towns, shores (day and night), plains and
highlands, generated snow footsteps, and creature voices (the RPG Sound Pack's beasts, giants, ogres,
shades, slimes and beetles, and generated wolves, rats, birds, snakes, bones, stone, drakes, fire, wood and
insects). Still missing: recorded spell sounds (the generated ones are synthesised), voices for people
(humanoid mobs and players), recorded versions of the generated ambiences and voices, ambience of their own
for the ash lands and the wastes (they keep the cavern loop), and a theme per starting city.

## Environments

Every zone prop, hub building, ground clutter and dungeon decoration now uses Polyfork kit parts.
Since Phase 11 the ground, water, sky and dungeon walls and floors are textured (generated detail
maps, DECISIONS.md). Since Phase 71
the dungeons' arches, doors, columns, wall carvings, statues and stairs are our own models (`tools/blender/build_dungeon.py`), on
textured blocks of the layout. Still placeholder or plain:

| Missing | Stand-in today |
|---|---|
| Riding pose and mount animations (a rider astride, mounting and dismounting, saddles and harness) | Riders use the sitting pose on the Polyfork animals, each scaled to the same height; the mount appears and vanishes at once (Phase 33) |
| Waterfalls, rivers that fall downhill, shoreline foam on still water, reflections of the world | Still water sheets that reflect only the sky; rivers (Phase 25) flow level, with foam along their banks |
| Moving clouds | Still clouds (a moving sky costs a radiance update every frame); since Phase 24 they thicken and darken with the weather |
| Rain splashes, wet and snowy ground, a drawn lightning bolt in the sky | Rain, snow and ash fall as generated sprites; lightning is a flash of light (Phase 24) |
| Road edges (kerbs, ruts, puddles), stone bridges | Roads and streets are painted on the ground; bridges are generated timber (Phase 25) |
| A carved waystone and gateway | Generated box models with glowing runes (Phase 25) |
| Distinct landmark buildings (the bank hall, the temple) | Stretched village houses and the stone chapel |

## Creatures

Beasts, insects, birds and drakes use Polyfork's animals (CC BY 4.0). Since Phase 67 these have attack, hit,
death and casting clips (`tools/gen_beast_clips.py`), and the snakes, the basilisk, the harpy, the hawks, the heron, the
ghouls, the imps and the riftlings are our own models, made in Blender (`tools/blender/`, docs/MODELS.md). Since Phase 70
so are the frost and storm giants, the ogres, the moss and storm golems and the basalt, cinder and storm drakes.
Still missing:

| Missing | Stand-in today |
|---|---|
| Birds that fly above the ground | Birds walk, and run with their flying clip at ground level |

Shipped but drawn by no mob since Phase 67, kept for new creatures (about 12 MB): the crypt bat, the herring
gull, the owl, the crocodile and the stone centipede. Since Phase 70 the same goes for the Orc Brute.

## Mobs and NPCs drawn by a stand-in

| Missing | Stand-in today |
|---|---|
| The magma imp and Cinder-Eyes | The Magma-Cracked Goblin (the other imps are our own since Phase 67) |
| Female soulbinders, healers and druids | Mirwen and the Forest Witch, shared by many NPCs |
| A few class trainers and epic quest givers | Player outfit models (the same as players of their city's races) |

The old procedural models (skeleton, giant, imp, treant, wraith, rat, wolf, boar, drake; about 0.5 MB)
are no longer used by any mob, NPC or illusion; only the generic humanoid stays in use, for restored
player corpses. The Quaternius RPG Characters and mannequin were removed from the build.

## Player characters (Phase 9, 74)

Since Phase 74 every race and gender has bodies of its own, for each kind of armour: Polyfork characters, and 40 made from them by
`tools/gen_folk.py`. `content/appearance.json` lists each race's `outfits`. What is still thin:

| Missing | Stand-in today |
|---|---|
| Male Morrok cloth; male Tinkerling leather and chain | The outfit of another kind of armour, on the same people |
| Male Vaelith plate, male Deepkin chain, female Highlander chain | The outfit of another kind of armour, on the same person |
| One face in every outfit for the pack's own men, and for the female Highlander in leather | Each Polyfork character has its own face |
| Faces, hair and beards to choose from | One for each people and gender |
| Gnome and Dwarf Knight heads | The Dwarf Knight has no scalp under its helmet, so its helmet always shows |

All worn armour shows as pieces of its own since Phase 73, except masks (the face slot). The skirts of the
models' own outfits stay under it, tinted by the chest's tier (`appearance.json` → `armor_tiers`).
