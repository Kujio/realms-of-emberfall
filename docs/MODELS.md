# How to add a character or mob model

Every character, creature and held item is drawn from data. Adding or swapping a model is a
content edit plus dropping files into the client. You never change code. This page covers the
file format, where files go, the JSON entries, the animation map, attachment points, parts and
tints, and how to check your work.

## The pieces

| File | What it holds |
|---|---|
| `client/assets/models/<pack>/*.glb` | The model files (glTF 2.0 binary, or `.gltf` with its files beside it) |
| `content/models.json` → `models` | One entry per model id: scene path, scale, nameplate height, collision radius, facing, placeholder, parts, attachment points, default tints |
| `content/models.json` → `animation_maps` | Per rig or pack: standard state → clip name, plus ground speeds |
| `content/models.json` → `item_visuals` | Meshes that attach to a slot (weapons, shields, a bow on the back) |
| `content/appearance.json` | Which model each race and gender uses, with tints and parts; what each class wears and holds by default |
| `content/items.json` → `visual` | The item visual an item shows when held |
| `content/mobs.json`, `content/npcs.json` → `model` | The model id of each mob type and NPC |
| `client/data/visuals.json` | Generated client copy of the above. Never edit it by hand |

After any edit:

```sh
python tools/sync_client_content.py   # regenerate client/data/visuals.json (CI fails if stale)
python tools/validate_content.py      # opens every GLB and checks clips, bones, parts and materials
```

The server loads `models.json` and `appearance.json` too. It fails fast on unknown model ids, and it
uses `collision_radius` for mob melee reach.

## 1. The model file

- **Format:** glTF 2.0, preferably `.glb`. Godot imports it at export time; commit the `.glb` and the
  `.glb.import` file Godot creates beside it (not the `*_albedo.png` textures Godot extracts on
  import; they are git-ignored and regenerated).
- **FBX or OBJ only?** Convert with Godot itself, so the validator can check the result:
  `tools/convert_to_glb.sh <godot> <out_dir> <files...>` (textures next to the sources are bound to
  materials the importer left untextured, then embedded). Godot's FBX importer renames bones with
  dots (`Foot.L` becomes `Foot_L`), so read bone names from the converted file.
- **Orientation and units:** Y up, 1 unit = 1 m, feet at y = 0. Most packs face +Z; set
  `"yaw_offset_deg": 180` for those (the client's forward is -Z). A model that already faces -Z uses 0.
- **Skeleton:** one skinned skeleton. Bone names can be anything, because the JSON maps them.
- **Animations:** the clips go in the same file (Godot imports them into an `AnimationPlayer`).
  Clip names can be anything; the animation map translates them. Loop flags in the file are
  ignored: the client loops idle, walk, run, cast, sit, swim and fall, and plays everything else
  once, unless the map overrides it with `"loop"`. Godot drops a `_Loop`/`-Loop`/`_Cycle` suffix
  from clip names on import (`Walk_Loop` becomes `Walk`). A map may use either spelling, and the
  validator and the client both accept it.
- **Parts:** optional meshes the JSON can show or hide (hair styles, helmets, a robe). Each one must be its
  own mesh node with a unique name.
- **Materials:** name them. Tints refer to material names (`Skin`, `Cloth`, `Hair`...), and a
  white or neutral base colour tints best.

Put a pack under `client/assets/models/<pack_name>/` (lower case, no spaces), keeping its license
file beside it, and add the pack to `ASSETS.md`.

To list a file's clips, bones, mesh nodes and materials:

```sh
python tools/inspect_model.py client/assets/models/emberfall_basic/humanoid_male.glb
```

## 2. The model entry (`content/models.json` → `models`)

```json
{
  "id": "humanoid_male",
  "scene": "res://assets/models/emberfall_basic/humanoid_male.glb",
  "scale": 1.0,
  "nameplate_height": 2.15,
  "collision_radius": 0.5,
  "yaw_offset_deg": 180,
  "animations": "emberfall_humanoid",
  "placeholder": {"shape": "upright", "color": "#c9a27e"},
  "parts": {
    "hair": ["HairShort", "HairLong", "HairTopknot"], "beard": ["Beard"], "ears": ["EarsPointed"],
    "head": ["Helm", "Hood", "WizardHat", "Circlet"], "legs": ["Robe"], "back": ["Cape"],
    "shoulders": ["Pauldrons"], "chest": ["Tabard"]
  },
  "default_parts": {"hair": "HairShort"},
  "tints": {"Cloth": "#5b4a3a"},
  "attachments": {
    "main_hand": {"bone": "hand_R", "position": [0.0, -0.06, 0.0]},
    "off_hand": {"bone": "forearm_L", "position": [0.05, -0.1, 0.0], "rotation_deg": [0, 0, 0]},
    "back": "chest"
  }
}
```

| Field | Meaning |
|---|---|
| `id` | `[a-z0-9_]`, referenced by mobs, NPCs and `appearance.json` |
| `scene` | `res://` path to the `.glb`/`.gltf`. `""` = no model yet: the placeholder shape is drawn |
| `scale` | Multiplies the entity's own scale (a mob's `scale` in `mobs.json`) |
| `nameplate_height` | Name tag height in metres at entity scale 1 |
| `collision_radius` | Body radius in metres at entity scale 1. Clicking uses it, and so does the server: a mob's melee reach is `melee_range + collision_radius × scale` |
| `yaw_offset_deg` | Turns the model to the client's forward (-Z): 180 for +Z-facing packs |
| `animations` | Animation map id (required when `scene` is set) |
| `placeholder` | `shape` (`upright` or `low`) and `color`, used when the scene is empty or fails to load |
| `static` | `true` for a still object drawn by a prop scene (`res://zones/props/*.tscn`): the crafting stations (Phase 13). No animation map, parts or attachments |
| `parts` | Groups of alternative mesh nodes. In each group at most one is visible; nodes in no group (nor in `in_hands`) are always visible. What one model of a scene chooses between has to be in a group in every model of it (`""` hides it) or in its `in_hands`, never both, or the validator refuses it |
| `default_parts` | The default choice per group (`""` = none) |
| `in_hands` | Phase 47: mesh nodes the model itself holds (a hoe, tongs), hidden while it carries something in both arms |
| `wields` | Phase 70: mesh nodes of the model's own weapon, hidden while it carries, works, sits or stretches |
| `tints` | Material name (or `"*"` for every material not named) → `#rrggbb` |
| `attachments` | Attachment point → `{bone, position, rotation_deg}` (or just the bone name). Standard points: `main_hand`, `off_hand`, `back`, `head`; you may add others (the starter models add `off_hand_held` for an off-hand weapon held in the hand rather than strapped to the forearm) |

Several model ids can share one scene with different tints, parts and scale. The starter set does
this: `skeleton`, `giant`, `golem`, `imp`, `treant` and `wraith` all reuse the humanoid rig, and
`rat`, `wolf`, `boar` and `drake` the quadruped rig.

## 3. The animation map (`content/models.json` → `animation_maps`)

The client's animation state machine (`client/scripts/world/anim_state.gd`) asks for **standard
states**. The map translates them to clip names in your file:

```json
{
  "id": "my_pack_humanoid",
  "clips": {
    "idle": {"clip": "Idle_Loop"},
    "combat_idle": {"clip": "Sword_Idle"},
    "walk": {"clip": "Walk_Loop", "ground_speed": 1.6},
    "run": {"clip": "Jog_Fwd_Loop", "ground_speed": 4.8},
    "attack1": {"clip": "Sword_Attack"},
    "attack2": {"clip": "Punch_Cross"},
    "cast": {"clip": "Spell_Simple_Idle_Loop"},
    "hit": {"clip": "Hit_Chest"},
    "death": {"clip": "Death01"},
    "sit": {"clip": "Sitting_Idle_Loop", "loop": true}
  },
  "walk_run_threshold": 3.0,
  "blend": 0.15
}
```

The clip names above are examples. Use the names your file actually contains; the validator rejects
any that do not exist.

**Standard states and what drives them** (all from server state; the client never invents gameplay):

| State | When |
|---|---|
| `idle` / `combat_idle` | Standing; `combat_idle` while the server's in-combat flag is set |
| `walk`, `run` | Ground speed from snapshots (players: from prediction). `walk_run_threshold` (m/s) splits them, with hysteresis |
| `walk_back` | Moving against your facing |
| `attack1`, `attack2` | A melee swing (`CombatEvent` hit/miss/dodge/parry by this entity). Swings alternate; abilities use `attack2` |
| `cast` | Between `CastStart` and `CastEnd`, and briefly for instant spells |
| `release` | As a cast or a marked blow goes off (optional; see below) |
| `hit` | Taking damage while standing (never interrupts a swing, a cast or movement) |
| `death` | The dead flag, or a corpse. Arriving after the death shows the final pose |
| `sit` | The sitting flag |
| `swim`, `fall` | Reserved (no swimming or falling yet) |

**When a spell or a marked blow goes off**, the client plays `release` once, or `cast` if the map has none. A beast's `cast` is
a wind-up that would look as if it started over, so theirs strikes: `"release": {"clip": "Attack2", "from": 0.25}`. `from`
(seconds) skips the clip's own wind-up, so that the strike falls with the blow.

**Missing clips degrade gracefully.** When a state has no clip, the client tries these in order:

| State | Falls back to |
|---|---|
| `combat_idle` | `idle` |
| `walk` | `run`, `idle` |
| `walk_back` | `walk` (played in reverse), `run`, `idle` |
| `run` | `walk`, `idle` |
| `attack1` ↔ `attack2` | each other |
| `cast`, `fall` | `idle` |
| `swim` | `run`, `walk`, `idle` |
| `hit` | skipped (keep doing whatever you were doing) |
| `death`, `sit` | a procedural pose: the body lies down or squats |

A model with no animations at all, and every placeholder, uses that procedural motion for
everything: a bob while moving, a lunge for swings, a flinch, lying down.

**Avoiding foot sliding:** set `ground_speed` on `walk` and `run` to the speed (m/s) at which the
clip's feet match the ground at 1x. The client plays locomotion at `actual speed / (ground_speed ×
model size)`, clamped to 0.4x-2.5x, so a giant's long strides and a rat's quick steps both stay planted.
Measure it rather than guessing. In a scratch Godot project containing the GLB, run:

```sh
godot --headless --path <scratch project> --script res://measure.gd -- res://model.glb <left foot bone> <right foot bone> Walk Run
```

(`measure.gd` is `tools/godot_convert/measure.gd`.) It prints the bone height span (for
`nameplate_height`) and two estimates per clip: the planted-foot speed and a stride-range speed.
For walks they agree. For runs with a flight phase, the truth lies between them, nearer the
stride-range figure scaled up by about 1.4.

## 4. Characters: races, genders and classes (`content/appearance.json`)

```json
"races": [
  {"race": "deepkin",
   "female": {"model": "humanoid_female", "scale": [1.12, 0.8, 1.12], "tints": {"Skin": "#c99a78"}, "parts": {"hair": "HairTopknot"}},
   "male":   {"model": "humanoid_male",   "scale": [1.15, 0.78, 1.15], "parts": {"beard": "Beard"}}}
],
"classes": [
  {"class": "wizard", "tints": {"Cloth": "#2d3f8f", "Trim": "#d9b44a"}, "parts": {"legs": "Robe", "head": "WizardHat"},
   "held": {"main_hand": "training_staff"}}
]
```

- Every race needs both genders (`female`, `male`), and the server checks this at startup.
- `scale` is a number or `[x, y, z]` (0.3-3), so one rig covers stocky and slender races.
- Layers apply in order: the model's defaults, then race and gender, then class. A later layer
  wins for the same material or part group. Races usually tint `Skin` and `Hair` and pick hair,
  beards and ears; classes tint `Cloth`, `Pants` and `Trim` and pick headgear, robes and capes.
  That is how 8 races × 14 classes share two body models.
- `held` lists the items a class carries until real equipment arrives (Phase 5), by slot. Each item
  needs a `visual` whose slot matches.

### Outfit models (Phase 9)

Models that come dressed (the Polyfork characters) set `"class_style": false` in their model entry,
so class tints and parts do not apply. A race and gender then lists an outfit per armour type:

```json
"male": {"model": "polyfork_human_warrior", "scale": 1.0, "outfits": {
    "cloth": {"model": "polyfork_human_priest"},
    "leather": {"model": "polyfork_human_mage"},
    "chain": {"model": "polyfork_human_warrior"},
    "plate": {"model": "polyfork_human_warrior"}
}}
```

- The worn chest piece's `armor` type picks the outfit; with no chest piece, the class's own armour
  type does (`classes.json`). An outfit's fields replace the gender's (`model`, `scale`, `tints`,
  `parts`); fields it leaves out come from the gender.
- `armor_tiers` (in `appearance.json`) tints the outfit by the chest piece's `req_level` (and `epic`
  rarity). The tint applies to mesh nodes starting with `prefix`, except those in `keep` (hair, beards).
- A model's `helm` part group shows only while a head item is worn, and only on a model without a fit for worn armour (below); its `held` group (the model's
  own weapons) stays hidden so equipment shows instead.
- `stride` scales the animation map's ground speeds for the model's leg length, and an attachment
  point's `scale` shrinks held items for a small model built at its true size.
- Polyfork models arrive with their own clips. `tools/retarget_to_glb.sh` replaces them with the
  Quaternius clips; see the header of `tools/godot_convert/retarget.gd`, then measure with
  `tools/godot_convert/measure.gd`.
- Check every race and armour type without a server: `EmberfallClient.exe -- --lineup DIR` saves
  lineups, armour tiers and close-ups of held items into DIR.
- Mounts (Phase 33): any model can be ridden (a `mount` item effect names it). The client draws it so its
  `nameplate_height` comes to 1.75 m, whatever its size as a creature, and seats the rider in the `sit`
  clip. `--lineup DIR --mounts` shows a rider on each mount sold.
- Phase 35: the seat. A ridden model sets `seat` [z, y]: where on the drawn mount's back the rider sits
  (metres; z along its body, + toward the tail, and y the height of its back there; default [0, 1.1]).
  Every frame the client measures the rider's `Hips` bone in the sitting pose and lifts the body (and
  slides the mount along) so the rider's seat, a twentieth of their height under the hips, lands there:
  every race and size sits on the back, none hovering or sunk in. To find a new mount's seat, measure the
  top of its mesh along its centre line as drawn (a ray down at x = 0 every 0.1 m of z) and pick the
  saddle's place, then check `races_*.png` from `--mounts` (every race on a mount).
- Phase 35: a model whose nameplate stands far above its body (the tarantula's long legs) sets
  `mount_scale` (0.5-4) to be drawn that much larger when ridden. The rider sits astride: after the
  `sit` clip, the client turns each thigh down and out along the mount's flank and each shin to hang below
  it, on any rig whose legs carry Mixamo names (`LeftUpLeg`, `LeftLeg`, `LeftFoot` and the right side,
  with `Hips`); other rigs keep the plain `sit` clip. Getting on and off hops into and out of the saddle.
  A travel form (Druid, Shaman) is drawn as the model itself, like an illusion. `--mounts` also saves the
  found mounts, every race on a mount and a close-up rider (`found_*.png`, `races_*.png`, `rider_*.png`).
- Phase 42: in the saddle. The mount's stride moves the rider: the mount's body bone nearest the seat (a
  bone whose name holds hips, spine, chest, pelvis, body or root) is measured each frame, and its rise and
  fall about its running mean lifts the rider. A mount with no such bone (or no skeleton) is followed the
  same way through its body, which bobs as it runs when it is a placeholder. The rider leans into the ride with speed through `Spine`, `Spine1` and `Spine2`, and holds the
  reins: `LeftArm`/`LeftForeArm`/`LeftHand` (and the right side) are aimed down and forward, the hands
  in front of the chest. Rigs without these bones keep the `sit` clip's upper body. Since Phase 45 the rider goes
  with the place on the back itself, by how far that bone has moved from the bind pose, not about a running mean.
- Phase 45: tack. A model with a `seat` may have `tack`, drawn only when it is ridden (`mount_tack.gd`), in metres
  as drawn under a rider, the mount facing -z, in the mesh's bind pose:

  ```json
  "tack": {
    "cloth": "#2f4a6b",
    "rings": [{"z": -0.09, "at": [[0.0, 1.16], [0.11, 1.16], [0.2, 1.1]]}, {"z": 0.39, "at": [[0.0, 1.15], [0.11, 1.13], [0.2, 1.08]]}],
    "girth": {"z": 0.15, "at": [[0.0, 1.16], [0.24, 0.86], [0.0, 0.64]]},
    "bridle": {"bone": "Head", "bit": [0.1, 1.17, -0.85], "noseband": [1.08, 1.3], "past": [0.26, 1.2, -0.5], "mouth": [1.11, -0.97]}
  }
  ```

  `rings` are the saddle cloth's outline, front to back, each `[half width, height]` from the top down one side (the
  content check wants as many points in each); `girth` (optional) goes on round to the belly. `bridle`: the reins run from `bit`
  (`[half width, height, z]`, on the named bone) past the neck at `past` to the hands; `noseband` (`[low, high]`,
  optional) rings the muzzle at the bit. Fit a new mount after an import with
  `godot --headless --path client --script ../tools/godot_convert/fit_tack.gd -- MODEL_ID [HALF_LENGTH [DROP_DEG [GIRTH_Z]]]`:
  it prints `rings` and `girth` to paste in, and slices of the front to pick the bridle from. Then check
  `tack_*.png` from `--lineup DIR --mounts`.
  Phase 56: `mouth` (`[height, z]`, optional) is where it drinks from when it stands for sale at a rail; the model needs
  bones `Neck` and `Head`. `--lineup DIR --manners` photographs each mount drinking (`drink_*.png`) and being brushed.
- Phase 49: `"fine": true` in a `tack` gives dark leather, `saddle_fine.glb`, gilt stirrups and bit, and a gold hem, band
  and fringe. A mount whose item has a `source` (won) must have it, and one sold by a stablemaster must not
  (`tools/validate_content.py` `check_mount_tack`). Stirrups need no data: their straps follow the ring nearest the
  seat. They hold the feet of rigs with `LeftFoot`/`LeftToeBase` (and right) bones, taking the rest pose's y = 0 as the sole, and
  hang loose for any other.

## 5. Held items and attachment points

```json
"item_visuals": [
  {"id": "sword_basic", "scene": "res://assets/models/emberfall_basic/sword.glb", "slot": "main_hand"},
  {"id": "dagger_offhand", "scene": "res://assets/models/emberfall_basic/dagger.glb", "slot": "off_hand", "attach_point": "off_hand_held"},
  {"id": "staff_basic", "scene": "res://assets/models/emberfall_basic/staff.glb", "slot": "main_hand", "position": [0, 0, 0.03]}
]
```

- `slot` is `main_hand`, `off_hand`, `back` or `head`. `attach_point` (default: the slot) names
  the model attachment point to use.
- Optional `position`, `rotation_deg` and `scale` adjust the mesh relative to the attachment point.
  The model's attachment entry adjusts the point relative to the bone.
- **Authoring convention:** put the grip at the origin, with blades pointing along +Z (forward from
  a hanging hand). Shields face +X (outward from the left forearm); staffs and bows run along Y.
- An item names its visual in `items.json` (`"visual": "sword_basic"`).
- If a model lacks the attachment point (or the bone), the item is skipped with a warning.
  Placeholders hold items at fixed points, so the pipeline is visible even without art.
- Phase 43: a `carry` visual (`"slot": "carry"`, the `carry_*.glb` meshes from `tools/gen_models.py`) is
  something a camp member carries home in both arms (`social.json` bark sets' `finds`); no item may show
  one. It hangs from the model's `carry` attachment point, or, when the model names none, from
  `Spine2` 0.3 m forward and a little down (`CharacterVisual.CARRY_DEFAULT`), and the arms go round it
  (upper arms down and forward, forearms forward and in). Carry meshes are authored with the origin where
  the arms close round them, +Z away from the chest, X across the body. Bulky models (the troll-bodied
  giants, the bog fiend) name their own `carry` point further out, at their `back` point's scale; on these
  rigs Spine2's forward axis tilts down about a quarter, so a point pushed forward is raised to match.
  `--lineup DIR --carry` photographs every camp model carrying each of its camp's finds, standing and
  walking (`carry_1_front.png`, `carry_1_side.png`, `carry_1_walk.png` with its first find, `carry_2_*.png`
  with its second; the models and finds are listed in `lineup.gd`'s `CARRIERS`: update it with the camps). Their colours are written as picked
  (sRGB) and stored linear, as glTF colours are.
- Phase 47: townsfolk carry `carry` visuals about too (`mobs.json` `loads`). One with `"grip": "sides"` (the hawker's
  tray) is held with a hand at each side, forearms straight out, instead of both arms closed round it, and is
  kept level whatever the body does. `--lineup DIR --carry` also writes `carry_town_<model>_front.png` and
  `_side.png` for each kind (`lineup.gd`'s `TOWN_CARRIERS`: update it with `town_roster.py`'s `LOADS`).
- Phase 49: a `ware` visual (`"slot": "ware"`, the `ware_*.glb` meshes from `tools/gen_models.py` `WARES`) is one of a
  hawker's goods (a ware's `shows` in `npcs.json`); no item may show one. It lies on the tray at one of the `carry`
  visual's `places` (`[x, y, z]` in the tray's own space), origin at the middle of its foot, +Z away from the chest,
  within 0.145 m across, 0.078 m along and 0.22 m tall (`check_ware` fails the build otherwise). A tray needs a place
  for every line it shows a day. `--lineup DIR --tray` writes `tray_<n>_close.png` (all of them, four to a tray) and
  `tray_street.png`.
- Phase 44: a `stock` visual (`"slot": "stock"`, the `stock_*.glb` meshes from `tools/gen_models.py`
  `STOCKS`) is what a camp leaves by its fire (a find's `left` in `social.json`); no item may show one. It
  stands on the ground with its origin at the middle of its foot and +Z toward the fire; the client stands
  `count` copies side by side along X, 0.68 m apart times the visual's `scale` (`camp_stock.gd` `SPACING`), so
  each mesh keeps within 0.34 m of its middle across and 0.4 m along (`check_stock` fails the build
  otherwise). A visual's `scale` draws one larger (the giants' `stock_game_large` shares `stock_game.glb`).
  `--lineup DIR --stock` photographs each people's piles (`lineup.gd` `STOCK_SETS`) round the Redrock
  Badlands' first camp: `stock_<people>_above.png` and `stock_<people>_eye.png`.
- Phase 48: a `stock` visual someone can sit on has a `seat`: how high its top is at scale 1 (`stock_rock`: 0.52; it
  is drawn at 1.45). The client lifts the body so its seat is there (`CharacterVisual.perch`), thighs out and shins
  down; this needs the rig's hips and leg bones (`LEG_BONES`), as riding does. Work over a pile bends the spine and
  moves both arms (`CharacterVisual.busy`), and a model without arm bones shows its casting pose instead. A `carry`
  visual set down in a city stands on its lowest point, whatever its origin. `--lineup DIR --stock` also writes
  `use_sit_*`, `use_work_*`, `use_feed_*`, `use_fire_*` and `use_loads.png` (`lineup.gd` `USE_SITTERS`, `USE_WORKERS`).
- Phase 55: a `cook` visual (`"slot": "cook"`, `cook_*.glb` from `tools/gen_models.py` `COOKS`) is what a camp cooks
  over its fire at supper (a find's `meal.cook`); no item may show one. Its origin is the middle of the fire on the
  ground, and nothing reaches more than 1 m from it or below the ground (`check_cook`); the food hangs from about 0.6 m
  up, over the flames the client banks low beneath it (`camp_fire.gd` `BANKED`). A meal's `portion` is a `carry`
  visual with `"grip": "food"` (`portion_*.glb`, `PORTIONS`), held upright in the right hand at `main_hand` and lifted
  to the mouth every few seconds while its holder sits and works. `--lineup DIR --stock` also writes
  `supper_<model>.png` (`lineup.gd` `SUPPERS`).
- Phase 57: what a supper leaves for breakfast (a meal's `breakfast.kept`) is a `stock` visual like any other:
  `stock_bundle` (and `stock_bundle_large`, the giants') and `stock_potted`. `--lineup DIR --stock` writes them as
  `breakfast_kept.png`.
- Phase 58: the smith's and washer's tools are `carry` visuals like the groom's bucket and brush (`tools/gen_models.py`
  `CARRIES`): `carry_hammer` (grip `hammer`), `carry_tongs` (`tongs`, a glowing bar in its jaws), `carry_washboard`
  (`scrub`) and `carry_linen` (`linen`), each held at `main_hand` with its handle at the origin. Their props, `smithy`
  and `wash_place`, come from `tools/world_props.py` like the stable's.

## 6. Mobs and NPCs

Which model each mob (by name), pet and NPC (by id) uses is set in `tools/model_picks.py`; rerun the
generators (`gen_mobs.py`, `gen_classes.py`, `gen_world.py`, `gen_quests.py`, `gen_items.py`) after
editing it (they write `mobs.json`, `pets.json` and `npcs.json`; do not edit those by hand). A
model's `scale` sets its height before the mob's own `scale` multiplies it. Since Phase 67 every mob and pet needs a model with a `scene`:
the validator refuses one that would be drawn as the bare placeholder shape (which is left for a file that fails to load).

### Creatures of our own, and fight clips (Phase 67)

The `eb_*` models and the riftling are made by us in two steps, so that a movement can be changed without Blender:

1. `tools/blender/build_beasts.py` builds the body, the skeleton and the colours, and writes
   `client/assets/models/emberfall_beasts/<name>.glb` with no movement in it. `tools/blender/workshop.py` has the
   building blocks (bones, tubes, balls, spikes, blades, sheets, eyes, rocks, rods). Every bone rests with no rotation of its own.
   The giants, ogres and golems are in `big_folk.py`, the drakes in `drakes.py` (Phase 70), the orcs in `orcs.py` (Phase 76), the five bosses on the way through the raid dungeons in `raid_folk.py` (Phase 85). What is made while `c.holding` is set becomes a mesh
   of its own, `Weapon`, that the model names in `wields`.

   ```sh
   blender --background --factory-startup --python-exit-code 1 --python tools/blender/build_beasts.py -- viper imp
   ```

2. `tools/gen_beast_clips.py` (plain Python, no Blender) writes the clips into those files, and Attack, Attack2, Hit,
   Death and Cast (what it does before a marked blow falls) into Polyfork's animals. `beast_rig.py` poses a skeleton (turn, reach with a limb, keep feet planted, rest on
   the ground), `beast_fight.py` holds the strikes, flinches and deaths, `beast_gaits.py` how ours stand, walk, slither
   and fly, `beast_big.py` all that the giants, golems and drakes do. It can be run again at any time: it takes its own clips out first. CI runs it with `--check`.
   `--speeds` prints the ground speeds for the animation maps.

**After building a body again, run step 2 for it again**: the new file has no clips.

**To add one**, write its body in `build_beasts.py` and name it in `CREATURES` there, add a row to `BEASTS` in `gen_beast_clips.py`, run both, then add its
model, animation map and voice (`models.json`, `audio.json`) and pick it in `model_picks.py`. **To see them all** in the
client: `--lineup DIR --beasts` saves pictures of each at rest, striking, casting and dead.

### Things of the delves (Phase 76)

`tools/blender/build_delve_props.py` models the wardstone, the lamp, the hoard's chest and the pair of doors (`delve_*.glb`, beside the beasts):

```sh
blender --background --factory-startup --python-exit-code 1 --python tools/blender/build_delve_props.py -- delve_door delve_hoard
```

- The first three are props that a creature stands as (`tools/world_props.py` puts them in `client/zones/props/`, `tools/world_skins.py` makes the models that name them).
- `client/scripts/world/delve_doors.gd` hangs the doors and swings their leaves. The opening is as wide as a dungeon's doorway, and a shut door stops what the server says it stops, whatever it looks like.
- **To see them**: `--lineup DIR --delves [PLACE]` saves the doors shut and open, the hoard, and the floor's people beside a wardstone and a lamp, in every kind of place.

### Guild halls (Phase 77)

`tools/blender/build_halls.py` builds the three halls (`client/assets/halls/lodge.glb`, `great_hall.glb`, `keep.glb`) from the measures in `tools/halls.py`, and the trophies with their plinths (`trophies.py`, into `trophies.glb`):

```sh
blender --background --factory-startup --python-exit-code 1 --python tools/blender/build_halls.py -- lodge trophies
```

- A hall is in its own world coordinates, painted by vertex colour. `hall_room.py` works out the light of its fires, candles and windows and the shade in its corners and paints them in too, so the client needs few lights (`client/shaders/hall.gdshader`).
- Empty nodes say what the game adds: `Flame*` (flames), `Light*` (a light), `Banner<n>_<width>_<length>` (the guild's banner, in centimetres).
- `client/scripts/world/hall_view.gd` puts it all together, with the trophies on their plinths.
- `client/scripts/world/crest_patch.gd` sews a guild's crest on the back of a cloak: it lies just off whatever of the cloak is furthest out, whichever body and cloak it is.
- **To see them**: `--lineup DIR --halls [KIND]` saves each hall, crests on every cut of cloak, and the steward's window. `--autotest --hall` (a game master's account) goes through all of it on a server.

### Player bodies (Phase 74)

`tools/gen_folk.py` makes the bodies the Polyfork pack has no model of, in `client/assets/models/folk/` (`<people>_<gender>_<kind of armour>.glb`), out of the pack's characters. It needs Python with numpy, not Blender.

```sh
python tools/gen_folk.py                 # all of them (or name some: python tools/gen_folk.py gnome_woman)
python tools/armor_fit.py                # the armour's fit follows the bodies
python tools/sync_client_content.py
```

- **`folk_mesh.py` has the tools**: `Source` reads a character, `Mesh.dye` changes its colours one for one, `carry` moves a garment from one skeleton to another, `Shape` builds new geometry (tubes, grids, faces) that follows bones.
- **`folk_people.py` has the peoples**, and `gen_folk.py` the orc woman, who came first. A `Folk` is a build (where the bones are) and a girth; `wear` puts garments of a source on it, `bare` its hands and feet;
  `woman_face` recuts a face by named amounts (`jaw`, `cheek`, `eye`, ...), and `ears`, `locks`, `braid` and `swept` do the rest. `GIRTH` says how thick each source is under its clothes.
- **To add one**, write its look and outfits, name them in the table at the end of `folk_people.py`, run the three commands, and add the models to `models.json` (copy one of about its height) and `appearance.json`.
- **To see them**: `--lineup DIR --folk duskborn` saves a race's outfits, its worn armour, its faces, and every body moving.
- CI runs `gen_folk.py --check`, which compares marks. Making only some leaves the marks out of date: make all before committing. New files need importing once (`godot --headless --path client --import`) and their `.import` files committed.

### Chosen heads (Phase 75)

What a player may choose is `content/looks.json`; the heads are `client/data/looks/<race>_<gender>.json`, made by `tools/gen_looks.py` (about three minutes for all) with `tools/folk_looks.py`. They need numpy, not Blender.

```sh
python tools/gen_looks.py                # all of them (or name some: python tools/gen_looks.py deepkin)
python tools/sync_client_content.py      # the lists, for the client
python tools/validate_content.py         # every name in the lists has a head
```

- **To add a colour**, add it to the end of a list in `looks.json` (never take out or reorder; 16 at most). Write it as the models' colours are written: it shows a good shade deeper. No heads need making.
- **To add a hairstyle, beard or marking**, make it in `folk_looks.py`, name it in that people's row at the end of the file and at the end of its list in `looks.json`, and make the heads again.
- **After changing a body** (`gen_folk.py`), make the heads again too: they hold where each body's own head is cut away and which of its corners are bare skin.
- **To see them**: `--lineup DIR --looks morrok_male` saves every face, hairstyle, beard and mask of a people, and them in armour.
- CI runs `gen_looks.py --check`, which compares marks (`tools/looks_made.json`).

### Worn armour (Phase 72, 73)

Headgear, shoulders, gloves, belts, boots, chests, sleeves, bracers, leggings, cloaks and shawls are drawn over the outfit. Three things make a piece:

- **Its shapes**: `tools/blender/build_armor.py` (with `armor_parts.py`, `armor_body.py` and `armor_masks.py`) models 160 pieces, `<kind>_<slot>_<grade>`, around unit-sized sockets, and writes `client/data/armor_pieces.json`.
  Rims, studs and cords are marked as they are made and left out of what is drawn past 14 m (`Part.fine`).
- **Its fit**: `python3 tools/armor_fit.py` measures each player model's head, shoulders, trunk, arms, hands, waist, legs and feet, says how the trunk bends and where a cloak hangs, cuts gloves, shoes, sleeves and leggings from the body, and lists the garments a piece replaces, in
  `client/data/armor_fit.json`. Run it after adding or changing a player model (`--show` prints the sizes; CI runs `--check`, which compares marks of the tool, the models and the file, since machines round what they measure differently).
- **Its colours**: `armor_looks` in `content/appearance.json`, for each kind of armour a list of tiers. An item wears the last whose `min_level` its `req_level` reaches; `grade` (1-4) picks the shapes,
  and the seven slots `main`, `second`, `trim`, `strap`, `gem`, `dark` and `soft` each have a colour and a finish (`cloth`, `leather`, `steel`, `polished`, `gem`, or `glow` for the gem alone).

What shows but is no armour of a type (the reward belts, shoulders and bracers that anyone may wear) has its look named in `worn_as`, as `plate_5`. What is worn on the back names its cut too: `cloak:cloth_5` or `shawl:cloth_5`, and what is worn on the face `veil:cloth_4` or `mask:plate_2` (Phase 75; the face itself is measured by `gen_looks.py`).
A cloak has two bones of its own (`cloak_1`, `cloak_2`), which the client adds to the skeleton and `CharacterVisual` swings.

```sh
blender --background --factory-startup --python-exit-code 1 --python tools/blender/build_armor.py -- plate cloth
```

`client/scripts/world/armor_mesh.gd` bends the pieces to the body, colours them and joins them into one mesh on the body's skeleton. `--lineup DIR --armor` photographs every tier and every body
(`--armor plate`: one kind), `--lineup DIR --cloaks` every cloak and shawl and what one does as its wearer moves, and `--lineup DIR --crowd` times a hundred players with and without.

### Dungeon pieces (Phase 71)

`tools/blender/build_dungeon.py` models the dungeons' pieces, a kit for each kind of place (`crypt`, `ruin`, `temple`, `citadel`,
`mine`, `cave`, `lair`), and writes `client/assets/dungeon/<kit>.glb` with one mesh a piece. `stonework.py` has the shapes, the paint
and the shading, `carvings.py` the statues.

```sh
blender --background --factory-startup --python-exit-code 1 --python tools/blender/build_dungeon.py -- crypt mine
```

- **A biome uses a kit** by naming it in `content/environments.json` (`architecture.kit`); `panels` is the share of the rooms' free wall
  faces that carry a carving. A piece the kit does not have is drawn by the generated shape of Phase 29, so a kit can be built up bit by bit; what has no generated
  shape (door leaves, which need both hands, carvings, corbels, bosses, the stair) is left out until the kit has it.
- **The names are the interface**: `client/scripts/world/dungeon_kit.gd` asks for a piece by its name (`arch2`, `leaf_l`, `statue_a`, ...).
- **Keep the clearances.** Below head height (2.6 m) nothing stands further than 0.35 m out of a wall or past a pillar's circle: the server
  knows only the layout, and nobody may be stopped by a carving. The client tests measure every piece of every kit.
- **Colour** is in the vertices, and the shader lays the place's own stone over it. A part painted with `GLOW` shines by itself.
- **To see them**: `--lineup DIR --zones --zone hollowmere_crypts --arch-views --fps`.

## 7. Checking your work

1. `python tools/sync_client_content.py && python tools/validate_content.py`
2. `godot --headless --path client --import`, then the client tests:
   `godot --headless --path client --script res://tests/test_runner.gd`
3. Look at it: the character create screen shows a turning preview for every race, gender and
   class, and in the world `--autotest ... --expect-models --expect-anims idle,run,attack1` reports
   which states played.

## Swapping in a third-party pack (worked example)

> The Quaternius models this example installs were replaced by Polyfork characters in Phase 9 and
> removed from the build; the steps still apply to any pack.

This is how the Quaternius packs listed in `ASSETS.md` went in:

1. The Universal Animation Library ships a Godot GLB (a mannequin with 46 clips). It was copied
   into `client/assets/models/quaternius_animation_library/` with its license. An animation map
   `quaternius_ual` names its clips (`Idle_Loop`, `Jog_Fwd_Loop`, `Sword_Attack`, `Death01`, ...),
   and the `golem` model entry now points at it with a stone tint. No code changed.
2. The RPG Characters ship FBX, so `tools/convert_to_glb.sh` converted them. Their clips are named
   `CharacterArmature|Idle` and so on, and four animation maps cover the warrior, rogue, ranger and
   caster clip sets. New model ids `brigand`, `brigand_archer`, `cultist`, `hollow_knight`,
   `trainer_cleric` and `trainer_wizard` point at them, and the mobs and NPCs name those ids.
3. Ground speeds and heights were measured with `measure.gd`. Facing was checked from the geometry:
   the converted RPG characters face -Z (`yaw_offset_deg: 0`), and the mannequin faces +Z (180).

In general, to use a CC0 humanoid pack in place of the starter body:

1. Download the pack yourself from its official page, check its license allows use in a
   distributed game, and unzip its glTF/GLB files into `client/assets/models/<pack>/` with the
   license text. Record the pack in `ASSETS.md`.
2. List the file's clips, bones, meshes and materials with `python tools/inspect_model.py <file>`.
3. Add an `animation_maps` entry that maps the standard states to the pack's clip names, with
   `ground_speed` for walk and run.
4. Add a `models` entry with the scene path, `yaw_offset_deg` (usually 180), the bone names for
   `main_hand`, `off_hand`, `back` and `head`, any part groups, and tints on the pack's material
   names.
5. Point a race and gender at it in `appearance.json` (or a mob in `mobs.json`).
6. Run step 7 above. Nothing else changes.
