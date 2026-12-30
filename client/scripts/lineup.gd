## Characters face -Z (the game's forward), so the camera looks at them from -Z.
## Art check without a server: `EmberfallClient.exe -- --lineup DIR` lines up every race and gender in
## each armour type (cloth, leather, chain, plate, by a class that wears it), the plate tiers with and
## without a helm, and close-ups of held weapons and shields, saves a screenshot of each into DIR and
## quits. Used to review character models and tune attachment points (docs/MODELS.md).
## With --zones (and optionally --zone ID) it instead builds every zone offline and photographs it;
## with --effects it photographs the spell effects (effects.json) on a row of casters and targets;
## with --worldmap it draws the world map window (Phase 12); with --screens the login, character select
## and loading screens and the settings window, over the drawn backdrop (Phase 26); with --carry camp folk
## carrying their finds home (Phase 43) and townsfolk their loads (Phase 47); with --stock what each people's camp leaves by its fire (Phase 44)
## and how they use it, and the loads the towns' folk set down (Phase 48), and supper over the fire (Phase 55); with --rail each city's mounts for sale at
## their rail, and a campfire through the day (Phase 50); with --bought townsfolk holding what they bought at a
## hawker's tray (Phase 51); with --crowd a hundred players timed with and without worn armour; with --armor every tier of each kind of armour on one body, and the finest and the plainest of
## each kind on every body, from ahead and behind (Phase 72; --armor plate: only that kind); with --talking townsfolk saying a line (Phase 52).
## --view X,Z,TX,TZ (with --zone) puts the zone camera 12 m above X,Z (--eye M: M metres), looking at TX,TZ;
## --arch-views (Phase 29, dungeons) adds eye-level shots of a doorway's arch and along a corridor (Phase 32: and
## with --fps times the follow views with and without the ceiling; Phase 71: and of a door's leaf and the stair out); --fps prints
## each zone's frame rate over three seconds with vsync off, and how long the zone took to build;
## --stations draws each city's crafting stations on its yard ring, as the server places them (Phase 13).
## --delves [PLACE] (Phase 76) photographs an elder's floor of each kind of delve: its two doors shut and open, and the hoard.
## --halls [KIND] (Phase 77) photographs the guild halls with their trophies and a crest, crests on cloaks, and the steward's window.
## --sky H1,H2,... (with --zones) photographs each zone at those hours of the day instead, and --weather
## K1,K2,... in each of those weathers at strength 85 (Phase 24): zone_<id>_<hour>_<weather>.png.
extends Node3D

const RailManners := preload("res://scripts/world/rail_manners.gd")
const CharacterVisual := preload("res://scripts/world/character_visual.gd")
const ArmorMesh := preload("res://scripts/world/armor_mesh.gd")
const HeadMesh := preload("res://scripts/world/head_mesh.gd")
const ZoneData := preload("res://scripts/world/zone_data.gd")
const Surfaces := preload("res://scripts/world/surfaces.gd")
const WorldUi := preload("res://scripts/ui/world_ui.gd")
const ZoneBuilder := preload("res://scripts/world/zone_builder.gd")
const VisualLibrary := preload("res://scripts/world/visual_library.gd")
const SkyCycle := preload("res://scripts/world/sky_cycle.gd")
const DungeonGen := preload("res://scripts/world/dungeon_gen.gd")
const DungeonArch := preload("res://scripts/world/dungeon_architecture.gd")
const CameraRig := preload("res://scripts/world/camera_rig.gd")
const CampStock := preload("res://scripts/world/camp_stock.gd")
const Crest := preload("res://scripts/ui/crest.gd")
const HallUi := preload("res://scripts/ui/hall_ui.gd")
const TIMEOUT_S: float = 120.0
const ZONES_TIMEOUT_S: float = 900.0
const OUTFITS: Array = [["cloth", "wizard"], ["leather", "druid"], ["chain", "ranger"], ["plate", "warrior"]]
const TIERS: Array = ["plate_t1_chest", "plate_t3_chest", "plate_t5_chest", "plate_t7_chest", "plate_t8_chest"]
## The crafting yards (centre, ring radius) and their stations in ring order: tools/gen_crafts.py YARDS and TRADESKILLS.
const YARDS: Dictionary = {"emberhold": Vector2(-2.0, 6.0), "thornwood": Vector2(-2.0, 2.0), "cragmouth": Vector2(6.0, 4.0)}
const YARD_RADIUS: float = 7.0
const STATIONS: Array[String] = ["station_forge", "station_loom", "station_oven", "station_brewing", "station_fletching", "station_jeweler"]

var _dir: String = ""
var _camera: Camera3D
var _row: Node3D
var _failed: int = 0
## Phase 32: --fps also times the follow view (with --arch-views), with and without the ceiling.
var _fps: bool = false


func _ready() -> void:
	var args: PackedStringArray = OS.get_cmdline_user_args()
	var i: int = args.find("--lineup")
	_dir = args[i + 1] if i >= 0 and i + 1 < args.size() else "user://lineup"
	get_node(^"/root/Settings").set("run_only", true)
	DirAccess.make_dir_recursive_absolute(_dir)
	if not DirAccess.dir_exists_absolute(_dir):
		printerr("lineup: cannot create %s" % _dir)
		get_tree().quit(1)
		return
	# Never hang: quit even if something below stalls.
	get_tree().create_timer(ZONES_TIMEOUT_S if ["--zones", "--delves", "--halls"].any(func(a: String) -> bool: return OS.get_cmdline_user_args().has(a)) else TIMEOUT_S).timeout.connect(func() -> void:
		push_error("lineup: timed out")
		get_tree().quit(1))
	get_window().size = Vector2i(1920, 1080)
	_camera = Camera3D.new()
	_camera.fov = 40.0
	add_child(_camera)
	if ["--zones", "--stock", "--rail", "--manners", "--delves", "--halls"].any(func(a: String) -> bool: return OS.get_cmdline_user_args().has(a)):
		_run.call_deferred()  # each zone brings its own sky, light and ground (--stock and --rail build some too)
		return
	var env: WorldEnvironment = WorldEnvironment.new()
	env.environment = Environment.new()
	env.environment.background_mode = Environment.BG_COLOR
	env.environment.background_color = Color(0.32, 0.36, 0.42)
	env.environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.environment.ambient_light_color = Color(0.75, 0.75, 0.8)
	env.environment.ambient_light_energy = 0.6
	add_child(env)
	var sun: DirectionalLight3D = DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(-50.0, 30.0, 0.0)
	sun.shadow_enabled = true
	add_child(sun)
	var ground: MeshInstance3D = MeshInstance3D.new()
	var plane: PlaneMesh = PlaneMesh.new()
	plane.size = Vector2(80.0, 40.0)
	ground.mesh = plane
	var gm: StandardMaterial3D = StandardMaterial3D.new()
	gm.albedo_color = Color(0.36, 0.42, 0.3)
	ground.material_override = gm
	add_child(ground)
	_run.call_deferred()


func _run() -> void:
	if OS.get_cmdline_user_args().has("--zones"):
		await _zones()
		return
	var delves: int = OS.get_cmdline_user_args().find("--delves")
	if delves >= 0:  # Phase 76
		var place: String = OS.get_cmdline_user_args()[delves + 1] if delves + 1 < OS.get_cmdline_user_args().size() else ""
		await _delve_views("" if place.begins_with("--") else place)
		get_tree().quit(1 if _failed > 0 else 0)
		return
	var halls: int = OS.get_cmdline_user_args().find("--halls")
	if halls >= 0:  # Phase 77
		var kind: String = OS.get_cmdline_user_args()[halls + 1] if halls + 1 < OS.get_cmdline_user_args().size() else ""
		await _hall_views("" if kind.begins_with("--") else kind)
		get_tree().quit(1 if _failed > 0 else 0)
		return
	if OS.get_cmdline_user_args().has("--effects"):
		await _effects()
		return
	if OS.get_cmdline_user_args().has("--worldmap"):
		await _worldmap()
		return
	if OS.get_cmdline_user_args().has("--tray"):
		await _trays()
		return
	if OS.get_cmdline_user_args().has("--bought"):
		await _bought()
		return
	if OS.get_cmdline_user_args().has("--talking"):
		await _talking()
		return
	if OS.get_cmdline_user_args().has("--crowd"):
		await _crowd()
		return
	if OS.get_cmdline_user_args().has("--cloaks"):
		await _cloaks()
		return
	if OS.get_cmdline_user_args().has("--looks"):
		await _looks()
		return
	if OS.get_cmdline_user_args().has("--folk"):
		await _folk()
		return
	if OS.get_cmdline_user_args().has("--armor"):
		await _armors()
		return
	if OS.get_cmdline_user_args().has("--beasts"):
		await _beasts()
		return
	if OS.get_cmdline_user_args().has("--mounts"):
		await _mounts()
		return
	if OS.get_cmdline_user_args().has("--carry"):
		await _carries()
		return
	if OS.get_cmdline_user_args().has("--stock"):
		await _stocks()
		return
	if OS.get_cmdline_user_args().has("--rail") or OS.get_cmdline_user_args().has("--manners"):
		await _rails()
		return
	if OS.get_cmdline_user_args().has("--screens"):
		await _screens()
		return
	var races: Array = (VisualLibrary.data().get("races", {}) as Dictionary).keys()
	races.sort()
	for o: Array in OUTFITS:
		for g: int in [0, 1]:
			var looks: Array = []
			for race: Variant in races:
				looks.append(["%s %s" % [str(race), "F" if g == 0 else "M"], VisualLibrary.player_look(str(race), g, str(o[1]))])
			await _shot(looks, "lineup_%s_%s.png" % [str(o[0]), "female" if g == 0 else "male"], 1.3, Vector3(0.0, 1.0, -10.5))
	var tiers: Array = []
	# The same model (the female Highlander knight has a helmet) twice per tier: bare-headed, then helmed.
	for helm: bool in [false, true]:
		for chest: String in TIERS:
			var eq: Dictionary = {"main_hand": "longsword_t3", "off_hand": "buckler_t1", "ranged": "", "chest": chest, "head": "plate_t1_head" if helm else ""}
			tiers.append([chest + ("+helm" if helm else ""), VisualLibrary.player_look("highlander", 0, "warrior", eq)])
	await _shot(tiers, "tiers.png", 1.3, Vector3(0.0, 1.1, -10.5))
	# Held items, close: sword and shield, a two-hander, a bow on the back, a staff, on a tall and a small race.
	var held: Array = []
	for race: String in ["highlander", "deepkin", "tinkerling", "morrok"]:
		held.append([race + " sword+shield", VisualLibrary.player_look(race, 1, "warrior", {"main_hand": "longsword_t3", "off_hand": "buckler_t1", "ranged": "", "chest": "", "head": ""})])
		held.append([race + " greatsword+bow", VisualLibrary.player_look(race, 1, "warrior", {"main_hand": "greatsword_t3", "off_hand": "", "ranged": "shortbow_t1", "chest": "", "head": ""})])
		held.append([race + " staff", VisualLibrary.player_look(race, 1, "wizard", {"main_hand": "staff_t3", "off_hand": "", "ranged": "", "chest": "", "head": ""})])
	# Mob, pet and NPC models (content/models.json ids starting "pf_" or "eb_"), eight to a picture.
	var ids: Array = (VisualLibrary.data().get("models", {}) as Dictionary).keys().filter(func(m: Variant) -> bool: return str(m).begins_with("pf_") or str(m).begins_with("eb_") or str(m) == "riftling")
	ids.sort()
	for start: int in range(0, ids.size(), 8):
		var row: Array = []
		for m: Variant in ids.slice(start, start + 8):
			row.append([str(m).trim_prefix("pf_"), VisualLibrary.mob_look(str(m))])
		await _shot(row, "mobs_%d.png" % (start / 8 + 1), 1.6, Vector3(0.0, 1.2, -12.0))
	# Twelve characters 1.2 m apart span 13.2 m: back far enough that the outer ones and their labels fit.
	await _shot(held, "held_front.png", 1.2, Vector3(0.0, 1.0, -14.0))
	await _shot(held, "held_side.png", 1.2, Vector3(15.0, 1.0, 0.0), true)
	if _failed > 0:
		printerr("lineup: %d picture(s) could not be saved; the set in %s is incomplete" % [_failed, ProjectSettings.globalize_path(_dir)])
		get_tree().quit(1)
		return
	print("lineup: wrote %s" % ProjectSettings.globalize_path(_dir))
	get_tree().quit()


## `--effects`: casters fire at a row of targets; pictures mid-flight, on impact, and of the lasting
## states and ground effects. effects_<n>.png.
func _effects() -> void:
	const Effects := preload("res://scripts/world/effects.gd")
	var fx: Effects = Effects.new()
	add_child(fx)
	var casters: Array[CharacterVisual] = []
	var targets: Array[CharacterVisual] = []
	for k: int in range(6):
		var c: CharacterVisual = CharacterVisual.new()
		c.build(VisualLibrary.player_look("highlander", k % 2, "wizard"), 1.0)
		c.position = Vector3(7.5 - 3.0 * float(k), 0.0, 6.0)
		c.rotation.y = PI
		add_child(c)
		casters.append(c)
		var t: CharacterVisual = CharacterVisual.new()
		t.build(VisualLibrary.mob_look(["pf_skeleton_warrior", "pf_wolf", "pf_orc_brute", "pf_ghoul", "pf_tarantula", "pf_dark_knight"][k]), 1.0)
		t.position = Vector3(7.5 - 3.0 * float(k), 0.0, -2.0)
		add_child(t)
		targets.append(t)
	_camera.position = Vector3(0.0, 6.5, -14.0)
	_camera.look_at(Vector3(0.0, 1.0, 2.0))
	_camera.fov = 55.0
	for f: int in range(10):
		for v: CharacterVisual in casters + targets:
			v.step(0.05, 0.0, false, 0.0)
		await get_tree().process_frame
	# 1: casting motes, then bolts in flight.
	var schools: Array[int] = [0, 1, 2, 3, 4, 5]
	for k: int in range(6):
		fx.cast(casters[k], schools[k], "", true)
	await get_tree().create_timer(0.6).timeout
	await _save("effects_1_casting.png")
	for k: int in range(6):
		fx.cast(casters[k], 0, "", false)
		fx.play_event("spell_hit", casters[k], targets[k], schools[k], "Ember Dart" if k == 2 else "Frost Needle")
	await get_tree().create_timer(0.2).timeout
	await _save("effects_2_bolts.png")
	await get_tree().create_timer(0.35).timeout
	await _save("effects_3_impacts.png")
	# 4: heals, buffs, a life drain, a song, a dispel, a summon.
	fx.play_event("heal", casters[0], casters[0], 0, "")
	fx.play_event("buff", casters[1], casters[1], 0, "")
	fx.play_event("lifetap", casters[2], targets[2], 1, "")
	fx.play_event("song_pulse", casters[3], casters[3], 0, "")
	fx.play_event("dispel", casters[4], targets[4], 0, "")
	fx.play_event("summon", casters[5], casters[5], 0, "")
	await get_tree().create_timer(0.3).timeout
	await _save("effects_4_support.png")
	# 5: lasting states and the light columns.
	var states: Array[String] = ["stunned", "mezzed", "rooted", "fleeing", "charmed", ""]
	for k: int in range(5):
		fx.set_states(targets[k], {states[k]: true})
	fx.spawn("level_up", casters[0], 0)
	fx.spawn("resurrect", casters[2], 0)
	fx.spawn("teleport", casters[4], 0)
	await get_tree().create_timer(0.8).timeout
	await _save("effects_5_states_columns.png")
	for k: int in range(5):
		fx.set_states(targets[k], {})
	await get_tree().create_timer(1.5).timeout
	# 6 (Phase 22): signature looks by spell line, mid-flight and landing.
	var lines: Array[String] = ["Ember Dart", "Frost Needle", "Mind Spike", "Holy Rebuke", "Sunspark", "Call Lightning"]
	var line_schools: Array[int] = [2, 3, 1, 1, 2, 3]
	for k: int in range(6):
		fx.play_event("spell_hit", casters[k], targets[k], line_schools[k], lines[k])
	await get_tree().create_timer(0.12).timeout
	await _save("effects_6_signature.png")
	await get_tree().create_timer(1.5).timeout
	# 7: area spells: a point-blank ring on its caster, hail and meteors falling on a target's ring.
	fx.play_event("spell_hit", casters[1], targets[1], 2, "Cinder Ring")
	fx.play_event("spell_hit", casters[3], targets[3], 3, "Hailstorm")
	fx.play_event("spell_hit", casters[5], targets[5], 2, "Rain of Cinders")
	await get_tree().create_timer(0.3).timeout
	await _save("effects_7_areas.png")
	await get_tree().create_timer(1.5).timeout
	# 8: what lands: poison clouds, rot, a swarm, prismatic light.
	fx.play_event("spell_hit", casters[0], targets[0], 4, "Serpent Venom")
	fx.play_event("spell_hit", casters[2], targets[2], 5, "Creeping Blight")
	fx.play_event("spell_hit", casters[3], targets[3], 4, "Stinging Swarm")
	fx.play_event("mez", casters[5], targets[5], 1, "Prismatic Flash")
	await get_tree().create_timer(0.9).timeout
	await _save("effects_8_clouds.png")
	# 9: weapon trails through a swing, a crit in gold.
	var fighters: Array[CharacterVisual] = []
	for k: int in range(3):
		var f: CharacterVisual = CharacterVisual.new()
		var weapon: String = ["greatsword_t3", "longsword_t3", "warhammer_t3"][k]
		f.build(VisualLibrary.player_look("highlander", k % 2, "warrior", {"main_hand": weapon, "off_hand": "", "ranged": "", "chest": "", "head": ""}), 1.0)
		f.position = Vector3(4.5 - 4.5 * float(k), 0.0, 2.0)
		f.rotation.y = PI * 1.25
		add_child(f)
		fighters.append(f)
	for v: CharacterVisual in casters + targets:
		v.visible = false
	_camera.position = Vector3(0.0, 3.5, -6.0)
	_camera.look_at(Vector3(0.0, 1.2, 2.0))
	for f: int in range(10):
		for v: CharacterVisual in fighters:
			v.step(0.05, 0.0, false, 0.0)
		await get_tree().process_frame
	for k: int in range(3):
		fighters[k].anim.in_combat = true
		fighters[k].anim.trigger_attack(0)
		fx.weapon_trail(fighters[k], k == 1)
	for f: int in range(9):
		for v: CharacterVisual in fighters:
			v.step(1.0 / 30.0, 0.0, false, 0.0)
		await get_tree().process_frame
	await _save("effects_9_trails.png")
	if _failed > 0:
		get_tree().quit(1)
		return
	print("lineup: wrote %s" % ProjectSettings.globalize_path(_dir))
	get_tree().quit()


## `--worldmap` (Phase 12): the map window's World tab as a level 10 character in the Emberglade sees
## it, with the Gloomfen Bog picked (its details and the way there). worldmap.png.
func _worldmap() -> void:
	var layer: CanvasLayer = CanvasLayer.new()
	add_child(layer)
	var ui: Control = WorldUi.new()
	layer.add_child(ui)
	await get_tree().process_frame
	ui.set("level_source", func() -> int: return 10)
	ui.call("set_map_source", func() -> Dictionary: return {}, "emberglade")
	ui.call("toggle_map")
	var tabs: TabContainer = ui.find_child("World", true, false).get_parent() as TabContainer
	tabs.current_tab = tabs.get_node("World").get_index()
	var wm: Control = ui.get("world_map")
	wm.call("select", "gloomfen_bog")
	for f: int in range(10):
		await get_tree().process_frame
	await _save("worldmap.png")
	if _failed > 0:
		get_tree().quit(1)
		return
	print("lineup: wrote %s" % ProjectSettings.globalize_path(_dir))
	get_tree().quit()


## `--screens`: the login screen, character select (with three made-up characters, the first in full armour), the loading screen
## for a dungeon and the settings window over the login, each with the backdrop given a few seconds to
## move: screen_login.png, screen_select.png, screen_loading.png, screen_settings.png, screen_settings_help.png.
func _screens() -> void:
	const LoginScreen := preload("res://scripts/ui/login_screen.gd")
	const CharSelect := preload("res://scripts/ui/char_select_screen.gd")
	const LoadingScreen := preload("res://scripts/ui/loading_screen.gd")
	const SettingsWindow := preload("res://scripts/ui/settings_window.gd")
	var session: Node = get_node_or_null("/root/Session")
	if session != null:
		session.set("username", "lineup")
		var chars: Array[Dictionary] = [
			{"id": 1, "name": "Aldric", "level": 34, "race": "highlander", "class_id": "paladin", "city": "emberhold", "gender": 1,
				"main_hand": "longsword_t5", "chest": "plate_t5_chest", "head": "plate_t5_head", "shoulders": "plate_t5_shoulders", "hands": "plate_t5_hands", "waist": "plate_t5_waist",
				"feet": "plate_t5_feet", "legs": "plate_t5_legs", "arms": "plate_t5_arms", "wrist1": "plate_t5_wrist", "wrist2": "plate_t5_wrist", "back": "martial_back_t5"},
			{"id": 2, "name": "Sefa", "level": 12, "race": "vaelith", "class_id": "druid", "city": "thornwood", "gender": 0},
			{"id": 3, "name": "Brokk", "level": 51, "race": "deepkin", "class_id": "warrior", "city": "cragmouth", "gender": 1}]
		session.set("characters", chars)
	var layer: CanvasLayer = CanvasLayer.new()
	add_child(layer)
	var login: Control = LoginScreen.new()
	login.set_anchors_preset(Control.PRESET_FULL_RECT)
	layer.add_child(login)
	await _settle(90)
	await _save("screen_login.png")
	var settings: Control = SettingsWindow.new()
	layer.add_child(settings)
	await _settle(20)
	await _save("screen_settings.png")
	for t: Node in settings.find_children("*", "TabContainer", true, false):
		for i: int in (t as TabContainer).get_tab_count():
			if (t as TabContainer).get_tab_title(i) == "Help":  # Phase 78
				(t as TabContainer).current_tab = i
	await _settle(10)
	await _save("screen_settings_help.png")
	settings.queue_free()
	login.queue_free()
	var select: Control = CharSelect.new()
	select.set_anchors_preset(Control.PRESET_FULL_RECT)
	layer.add_child(select)
	await _settle(90)
	await _save("screen_select.png")
	select.queue_free()
	var loading: CanvasLayer = LoadingScreen.new()
	add_child(loading)
	await get_tree().process_frame
	loading.call("show_loading", "The Sunken Archive")
	loading.call("set_zone", "The Sunken Archive", {"zone_kind": "dungeon", "level_min": 18, "level_max": 28})
	await _settle(90)
	await _save("screen_loading.png")
	if _failed > 0:
		get_tree().quit(1)
		return
	print("lineup: wrote %s" % ProjectSettings.globalize_path(_dir))
	get_tree().quit()


func _settle(frames: int) -> void:
	for f: int in range(frames):
		await get_tree().process_frame


## `--zones`: every zone built as the client builds it (no server), seen from its safe spawn looking
## into the zone, and for dungeons from above the first rooms. One picture per zone: zone_<id>.png.
## With --view X,Z,TX,TZ the camera stands over X,Z looking at TX,TZ instead (zone_<id>_view.png).
func _zones() -> void:
	var ids: Array[String] = []
	for f: String in DirAccess.get_files_at("res://data/zones"):
		if f.ends_with(".json"):
			ids.append(f.get_basename())
	ids.sort()
	var only: String = ""
	var args: PackedStringArray = OS.get_cmdline_user_args()
	var fps: bool = args.has("--fps")
	_fps = fps
	if fps:
		DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_DISABLED)
	var view: PackedFloat64Array = PackedFloat64Array()
	var vi: int = args.find("--view")
	if vi >= 0:
		var parts: PackedStringArray = args[vi + 1].split(",") if vi + 1 < args.size() else PackedStringArray()
		for part: String in parts:
			if part.strip_edges().is_valid_float():
				view.append(part.strip_edges().to_float())
		if parts.size() != 4 or view.size() != 4:
			printerr("lineup: --view needs four numbers X,Z,TX,TZ")
			get_tree().quit(1)
			return
	var eye: float = 12.0
	var ei: int = args.find("--eye")
	if ei >= 0 and ei + 1 < args.size() and args[ei + 1].is_valid_float():
		eye = clampf(args[ei + 1].to_float(), 0.5, 200.0)
	var arch_views: bool = args.has("--arch-views")
	var hours: Array[float] = []
	var weathers: Array[String] = ["clear"]
	var si: int = args.find("--sky")
	if si >= 0:
		for part: String in (args[si + 1] if si + 1 < args.size() else "").split(","):
			if part.strip_edges().is_valid_float():
				hours.append(part.strip_edges().to_float())
		if hours.is_empty():
			printerr("lineup: --sky needs hours, like 6,12,20.5,23")
			get_tree().quit(1)
			return
	var wi: int = args.find("--weather")
	if wi >= 0 and wi + 1 < args.size():
		weathers.clear()
		for part: String in args[wi + 1].split(","):
			if part.strip_edges() != "":
				weathers.append(part.strip_edges())
		if weathers.is_empty():
			printerr("lineup: --weather needs kinds, like clear,rain,snow")
			get_tree().quit(1)
			return
	var i: int = args.find("--zone")
	if i >= 0 and i + 1 < args.size():
		only = args[i + 1]
		if not ids.has(only):
			printerr("lineup: no zone '%s' in res://data/zones" % only)
			get_tree().quit(1)
			return
	for zid: String in ids:
		if only != "" and zid != only:
			continue
		var z: ZoneData = ZoneData.new()
		if not z.load_file(zid):
			printerr("lineup: cannot load zone %s" % zid)
			_failed += 1
			continue
		var root: Node3D = Node3D.new()
		add_child(root)
		var t0: int = Time.get_ticks_msec()
		ZoneBuilder.build(root, z)
		var build_ms: int = Time.get_ticks_msec() - t0
		if args.has("--stations") and YARDS.has(zid):
			var c: Vector2 = YARDS[zid]
			for k: int in range(STATIONS.size()):
				var a: float = TAU * float(k) / 7.0
				var p: Vector2 = c + Vector2(cos(a), sin(a)) * YARD_RADIUS
				var v: CharacterVisual = CharacterVisual.new()
				v.build(VisualLibrary.mob_look(STATIONS[k]))
				v.position = Vector3(p.x, z.geom.height(p.x, p.y), p.y)
				v.rotation.y = atan2(c.x - p.x, c.y - p.y)
				root.add_child(v)
		var sp: Dictionary = z.doc.get("safe_spawn", {}) as Dictionary
		var at: Vector3 = Vector3(float(sp.get("x", 0.0)), 0.0, float(sp.get("z", 0.0)))
		if view.size() == 4:
			# On the drawn ground, which past the bounds is the skirt, not the zone's own terrain.
			at = Vector3(view[0], 0.0, view[1])
			at.y = Surfaces.ground_height(z, at.x, at.z)
			var target: Vector3 = Vector3(view[2], 0.0, view[3])
			target.y = Surfaces.ground_height(z, target.x, target.z)
			_camera.position = at + Vector3(0.0, eye, 0.0)
			# Straight down, the default up vector is parallel to the view: use north instead.
			var flat: Vector2 = Vector2(target.x - at.x, target.z - at.z)
			_camera.look_at(target, Vector3.UP if flat.length() > 0.01 else Vector3.FORWARD)
		elif z.kind == "dungeon" and z.dungeon != null and not z.dungeon.rooms.is_empty():
			# Over the boss room (the entrance room holds the zone line's gateway).
			var rc: Vector2 = z.dungeon.room_center(z.dungeon.boss)
			at = Vector3(rc.x, 0.0, rc.y)
			_camera.position = at + Vector3(0.0, 14.0, 14.0)
			_camera.look_at(at)
		else:
			# Up above the spawn, looking toward the middle of the zone.
			at.y = z.geom.height(at.x, at.z)
			var mid: Vector2 = z.bounds.get_center()
			var fwd: Vector3 = Vector3(mid.x - at.x, 0.0, mid.y - at.z)
			fwd = fwd.normalized() if fwd.length() > 1.0 else Vector3(0.0, 0.0, -1.0)
			_camera.position = at + Vector3(0.0, 25.0 if z.kind != "hub" else 8.0, 0.0) - fwd * 10.0
			_camera.look_at(at + fwd * 120.0)
		_camera.fov = 70.0
		_camera.far = 900.0
		for f: int in range(20):
			await get_tree().process_frame
		if fps and DisplayServer.get_name() == "headless":
			print("lineup: %s fps unavailable without a renderer, build_ms %d" % [zid, build_ms])
		elif fps:
			# Frames drawn in three seconds of this view, vsync off: a terrain and sky cost check.
			var rate: float = await _time_frames()
			print("lineup: %s fps %.1f build_ms %d" % [zid, rate, build_ms])
		var cycle: SkyCycle = root.get_node_or_null("SkyCycle") as SkyCycle
		if not hours.is_empty() and cycle != null:
			# From a player's height, so what falls is seen as in the game.
			if z.kind != "dungeon" and view.size() != 4:
				var look_at_pt: Vector3 = _camera.global_position + (-_camera.global_transform.basis.z) * 60.0
				_camera.position.y = z.geom.height(_camera.position.x, _camera.position.z) + 5.0
				look_at_pt.y = _camera.position.y - 3.0
				_camera.look_at(look_at_pt)
			for h: float in hours:
				for w: String in weathers:
					cycle.set_clock(h * 60.0, 0.0)
					cycle.set_weather(w, 85, false)
					cycle.apply()
					for f: int in range(12):
						await get_tree().process_frame
					await _save("zone_%s_%s_%s.png" % [zid, String.num(h).replace(".", "_"), w])
		else:
			await _save(("zone_%s_view.png" if view.size() == 4 else "zone_%s.png") % zid)
		if arch_views and z.kind == "dungeon" and z.dungeon != null:
			await _arch_views(z)
			await _room_views(z)
		root.queue_free()
		await get_tree().process_frame
	if _failed > 0:
		get_tree().quit(1)
		return
	print("lineup: wrote %s" % ProjectSettings.globalize_path(_dir))
	get_tree().quit()


func _save(file: String) -> void:
	if DisplayServer.get_name() == "headless":
		print("lineup: %s skipped: dry run without a renderer, no picture saved" % file)
		return
	await RenderingServer.frame_post_draw
	var img: Image = get_viewport().get_texture().get_image()
	var path: String = _dir.path_join(file)
	var err: Error = img.save_png(path)
	print("lineup: %s (%s)" % [path, error_string(err)])
	if err != OK:
		_failed += 1


## Builds the row of looks (label, look), lets them settle into their idle pose, and saves a screenshot.
## Phase 33 `--mounts`: a rider on each mount sold (and one on foot to measure them by), from the front
## standing (mounts_front.png) and from the side at a run (mounts_side.png). Phase 35: the mounts found (boss
## drops, a quest's reward) in found_front.png and found_side.png, and one rider close up from the front and the
## side (rider_front.png, rider_side.png) to see the legs astride.
func _mounts() -> void:
	var looks: Array = []
	for m: String in ["pf_thorn_boar", "pf_wolf", "pf_frost_wolf", "pf_stag_beetle"]:
		looks.append([m.trim_prefix("pf_"), VisualLibrary.with_mount(VisualLibrary.player_look("highlander", 1, "warrior"), m)])
	looks.append(["on foot", VisualLibrary.player_look("highlander", 1, "warrior")])
	await _shot(looks, "mounts_front.png", 2.4, Vector3(0.0, 1.5, -13.0))
	await _shot(looks, "mounts_side.png", 3.2, Vector3(15.0, 1.6, 0.0), true, 9.0)
	var found: Array = []
	for m: String in ["pf_ember_hound", "pf_dragonling", "pf_tarantula", "pf_obsidian_beetle"]:
		found.append([m.trim_prefix("pf_"), VisualLibrary.with_mount(VisualLibrary.player_look("highlander", 1, "warrior"), m)])
	await _shot(found, "found_front.png", 2.8, Vector3(0.0, 1.5, -13.0))
	await _shot(found, "found_side.png", 3.6, Vector3(16.0, 1.6, 0.0), true, 9.0)
	# Every race on a mount (a mix of classes and both builds): races_front.png, races_side.png.
	var riders: Array = []
	for r: Array in [["highlander", 1, "paladin", "pf_frost_wolf"], ["vaelith", 0, "ranger", "pf_wolf"],
			["deepkin", 1, "warrior", "pf_obsidian_beetle"], ["duskborn", 0, "necromancer", "pf_tarantula"],
			["hollowfolk", 1, "shaman", "pf_thorn_boar"], ["frostmane", 0, "cleric", "pf_ember_hound"],
			["morrok", 1, "shadow_knight", "pf_stag_beetle"], ["tinkerling", 0, "wizard", "pf_dragonling"]]:
		riders.append(["%s on %s" % [r[0], str(r[3]).trim_prefix("pf_")],
			VisualLibrary.with_mount(VisualLibrary.player_look(str(r[0]), int(r[1]), str(r[2])), str(r[3]))])
	await _shot(riders, "races_front.png", 2.6, Vector3(0.0, 1.6, -17.0))
	await _shot(riders, "races_side.png", 3.4, Vector3(20.0, 1.8, 0.0), true, 9.0)
	var one: Array = [["wolf", VisualLibrary.with_mount(VisualLibrary.player_look("vaelith", 0, "druid"), "pf_wolf")]]
	await _shot(one, "rider_front.png", 2.4, Vector3(0.0, 1.8, -4.2))
	await _shot(one, "rider_side.png", 2.4, Vector3(4.6, 1.8, 0.0), true, 0.0)
	# Phase 45: each mount's tack close up, standing from the front and at a run from the side.
	for m: String in ["pf_thorn_boar", "pf_wolf", "pf_frost_wolf", "pf_stag_beetle", "pf_ember_hound", "pf_dragonling", "pf_tarantula", "pf_obsidian_beetle"]:
		var tag: String = m.trim_prefix("pf_")
		var tacked: Array = [[tag, VisualLibrary.with_mount(VisualLibrary.player_look("highlander", 1, "warrior"), m)]]
		await _shot(tacked, "tack_%s_front.png" % tag, 2.4, Vector3(2.6, 1.3, -3.6))
		await _shot(tacked, "tack_%s_side.png" % tag, 2.4, Vector3(4.6, 1.7, 0.0), true, 9.0)
	print("lineup: wrote %s" % ProjectSettings.globalize_path(_dir))
	get_tree().quit(1 if _failed > 0 else 0)


## Every camp model and its camp's two finds (content/mobs.json `barks` -> content/social.json bark sets' `finds`);
## update it with them.
const CARRIERS: Array = [
	["pf_forest_bandit", ["carry_firewood", "carry_game"]], ["pf_crossbowman", ["carry_firewood", "carry_game"]],
	["pf_rat_kobold", ["carry_sack", "carry_firewood"]], ["pf_bog_fiend", ["carry_fish", "carry_reeds"]],
	["pf_undersea_priest", ["carry_fish", "carry_reeds"]], ["pf_fire_cultist", ["carry_firewood", "carry_sack"]],
	["pf_hooded_cultist", ["carry_firewood", "carry_sack"]], ["eb_ogre", ["carry_rock", "carry_game"]],
	["pf_ashen_troll", ["carry_rock", "carry_game"]], ["eb_frost_giant", ["carry_rock", "carry_game"]],
	["eb_storm_giant", ["carry_rock", "carry_game"]],
]

## Phase 47: each kind of townsfolk and what it carries about the city (tools/town_roster.py LOADS; update it with them).
const TOWN_CARRIERS: Array = [
	["pf_street_vendor", ["carry_tray"]], ["pf_tradesman", ["carry_crate", "carry_keg", "carry_sack", "carry_parcels"]],
	["pf_merchant", ["carry_parcels", "carry_crate"]], ["pf_farmer", ["carry_basket", "carry_sack"]],
	["pf_village_gardener", ["carry_pot", "carry_reeds"]], ["pf_townswoman", ["carry_basket", "carry_parcels"]],
	["pf_villager", ["carry_firewood", "carry_keg"]],
]

## Phase 43: --carry photographs every camp model (CARRIERS) carrying each of its finds home, standing and walking:
## carry_1_front.png, carry_1_side.png and carry_1_walk.png with its first find, carry_2_*.png with its second.
func _carries() -> void:
	for n: int in range(2):  # each camp model with its first find, then its second
		var looks: Array = []
		for c: Array in CARRIERS:
			var model: String = str(c[0])
			var find: String = str((c[1] as Array)[n])
			looks.append(["%s: %s" % [model.trim_prefix("pf_"), find.trim_prefix("carry_")], VisualLibrary.with_carry(VisualLibrary.mob_look(model), find)])
		var tag: String = "carry_%d" % (n + 1)
		await _shot(looks, tag + "_front.png", 1.8, Vector3(0.0, 1.3, -19.0))
		await _shot(looks, tag + "_side.png", 2.4, Vector3(19.0, 1.4, 0.0), true)
		await _shot(looks, tag + "_walk.png", 2.4, Vector3(19.0, 1.4, 0.0), true, 1.6)
	# Phase 47: each townsperson with each load, close up: carry_town_<model>_front.png and _side.png (walking).
	for c: Array in TOWN_CARRIERS:
		var model: String = str(c[0])
		var looks: Array = []
		for load_id: String in c[1] as Array:
			looks.append([load_id.trim_prefix("carry_"), VisualLibrary.with_carry(VisualLibrary.mob_look(model), load_id)])
		var tag: String = "carry_town_%s" % model.trim_prefix("pf_")
		await _shot(looks, tag + "_front.png", 1.5, Vector3(1.2, 1.5, -2.2 - 1.3 * looks.size()))
		await _shot(looks, tag + "_side.png", 2.2, Vector3(2.8 + 1.3 * looks.size(), 1.5, -1.2), true, 1.6)
	print("lineup: wrote %s" % ProjectSettings.globalize_path(_dir))
	get_tree().quit(1 if _failed > 0 else 0)


## Phase 49 `--tray`: every ware a hawker may sell (models.json item visuals whose slot is ware), four to a tray as they
## are carried: tray_<n>_close.png, three hawkers at a time from the front and above, and tray_street.png, the first
## three from across a street. The last tray has bare places (sold out).
func _trays() -> void:
	var ids: Array = []
	var visuals: Dictionary = VisualLibrary.data().get("item_visuals", {}) as Dictionary
	for id: String in visuals.keys():
		if str((visuals[id] as Dictionary).get("slot", "")) == "ware":
			ids.append(id)
	ids.sort()
	var looks: Array = []
	for i: int in range(0, ids.size(), 4):
		var on_it: Array = ids.slice(i, i + 4)
		var names: PackedStringArray = []
		for w: String in on_it:
			names.append(w.trim_prefix("ware_"))
		while on_it.size() < 4:
			on_it.append("")
		looks.append(["\n".join(names), VisualLibrary.with_carry(VisualLibrary.mob_look("pf_street_vendor"), "carry_tray", on_it)])
	for i: int in range(0, looks.size(), 3):
		await _shot(looks.slice(i, i + 3), "tray_%d_close.png" % (i / 3), 1.1, Vector3(0.0, 2.1, -2.6), false, 0.0, 1.0)
	await _shot(looks.slice(0, 3), "tray_street.png", 1.6, Vector3(0.0, 1.8, -7.0), false, 0.0, 1.1)
	print("lineup: wrote %s" % ProjectSettings.globalize_path(_dir))
	get_tree().quit(1 if _failed > 0 else 0)


## Phase 51 `--bought`: each kind of townsfolk who buys at a hawker's tray, holding one of its goods (a different one
## each): bought_front.png and bought_side.png standing, bought_walking.png on the move.
func _bought() -> void:
	var folk: Array = [["merchant", "pf_merchant", "ware_book_red"], ["farmer", "pf_farmer", "ware_loaf"],
		["townswoman", "pf_townswoman", "ware_pack"], ["villager", "pf_villager", "ware_draughts"],
		["gardener", "pf_village_gardener", "ware_cloak"], ["tradesman", "pf_tradesman", "ware_garnets"]]
	var looks: Array = []
	for f: Array in folk:
		looks.append(["%s\n%s" % [f[0], str(f[2]).trim_prefix("ware_")], VisualLibrary.with_carry(VisualLibrary.mob_look(str(f[1])), str(f[2]))])
	await _shot(looks, "bought_front.png", 1.2, Vector3(0.0, 1.9, -5.2), false, 0.0, 1.1)
	await _shot(looks, "bought_side.png", 1.2, Vector3(15.0, 1.2, 0.0), true)
	await _shot(looks, "bought_walking.png", 1.2, Vector3(0.0, 1.9, -5.2), false, 1.6, 1.1)
	print("lineup: wrote %s" % ProjectSettings.globalize_path(_dir))
	get_tree().quit(1 if _failed > 0 else 0)


## Phase 52 `--talking`: each kind of townsfolk in the middle of saying a line (its free hand out in front, its head
## nodding), and one carrying a basket, who only nods: talking_front.png and talking_side.png.
func _talking() -> void:
	var looks: Array = []
	for f: Array in [["merchant", "pf_merchant"], ["farmer", "pf_farmer"], ["townswoman", "pf_townswoman"], ["villager", "pf_villager"],
			["gardener", "pf_village_gardener"], ["tradesman", "pf_tradesman"]]:
		looks.append([str(f[0]), VisualLibrary.mob_look(str(f[1]))])
	looks.append(["carrying", VisualLibrary.with_carry(VisualLibrary.mob_look("pf_townswoman"), "carry_basket")])
	await _shot(looks, "talking_front.png", 1.2, Vector3(0.0, 1.9, -5.8), false, 0.0, 1.1, true)
	await _shot(looks, "talking_side.png", 1.2, Vector3(15.0, 1.2, 0.0), true, 0.0, NAN, true)
	print("lineup: wrote %s" % ProjectSettings.globalize_path(_dir))
	get_tree().quit(1 if _failed > 0 else 0)


## Phase 44: each people's finds as its camp leaves them by the fire (social.json town.barks finds' left visuals),
## the first kind three to a pile and the second two, and then all three of the ring's places taken.
const STOCK_SETS: Array = [
	["brigand", ["stock_woodpile", "stock_game"]],
	["skulk", ["stock_sack", "stock_woodpile"]],
	["mirefolk", ["stock_fish", "stock_reeds"]],
	["cult", ["stock_woodpile", "stock_sack"]],
	["giant", ["stock_rock", "stock_game_large"]],
	["full", ["stock_woodpile", "stock_fish", "stock_reeds"]],
]
const STOCK_RADIUS: float = 4.5  # social.json camp.stock_radius
const STOCK_PLACES: int = 3  # social.json camp.stock_piles


## Phase 44 `--stock`: the first camp of the Redrock Badlands (its fire, bedrolls and tents, as the zone is built)
## with each of STOCK_SETS by its fire where the server puts the piles, from above (stock_<set>_above.png) and from
## a player's height across the fire (stock_<set>_eye.png).
func _stocks() -> void:
	var z: ZoneData = ZoneData.new()
	if not z.load_file("redrock_badlands"):
		printerr("lineup: cannot load zone redrock_badlands")
		get_tree().quit(1)
		return
	var root: Node3D = Node3D.new()
	add_child(root)
	ZoneBuilder.build(root, z)
	var fire: Vector3 = Vector3.INF
	for pr: Variant in z.doc.get("props", []) as Array:
		if pr is Dictionary and str((pr as Dictionary).get("prop", "")) == "campfire":
			fire = Vector3(float(pr["x"]), 0.0, float(pr["z"]))
			break
	if fire == Vector3.INF:
		printerr("lineup: the Redrock Badlands have no campfire")
		get_tree().quit(1)
		return
	fire.y = Surfaces.ground_height(z, fire.x, fire.z)
	var cs: CampStock = CampStock.new()
	cs.zone = z
	root.add_child(cs)
	_camera.fov = 60.0
	_camera.far = 400.0
	for s: Array in STOCK_SETS:
		var kinds: Array = s[1]
		var piles: Array = []
		for k: int in range(kinds.size()):
			var a: float = TAU * (float(k) + 0.5) / float(STOCK_PLACES)  # as Zone::camp_stock_msg places them
			var x: float = fire.x + cos(a) * STOCK_RADIUS
			var zz: float = fire.z + sin(a) * STOCK_RADIUS
			piles.append({"visual": kinds[k], "x": x, "z": zz, "yaw": atan2(fire.x - x, fire.z - zz), "count": 3 - k})
		cs.apply({"camp": 0, "piles": piles})
		_camera.position = fire + Vector3(0.0, 12.0, 8.0)
		_camera.look_at(fire)
		await _settle(6)
		await _save("stock_%s_above.png" % str(s[0]))
		# From across the fire, at a player's eye, looking at the first two places (+z side of the ring).
		_camera.position = fire + Vector3(0.0, 1.7, -8.0)
		_camera.look_at(fire + Vector3(0.0, 0.4, 3.0))
		await _settle(6)
		await _save("stock_%s_eye.png" % str(s[0]))
	await _uses(root, cs, fire, z)
	root.queue_free()
	if _failed > 0:
		get_tree().quit(1)
		return
	print("lineup: wrote %s" % ProjectSettings.globalize_path(_dir))
	get_tree().quit()


## Phase 50 `--rail`: each city's mounts for sale in their pen, where the server stands them (tools/gen_world.py
## penned_mounts): from the road (rail_<city>.png) and along the rail (rail_<city>_side.png), each close to
## (rail_<model>.png); then a campfire at each of FIRE_HOURS (fire_<hour>.png).
const RAIL_MOUNTS: Array = [["pf_thorn_boar", -3.45], ["pf_wolf", -1.15], ["pf_frost_wolf", 1.15], ["pf_stag_beetle", 3.45]]
const FIRE_HOURS: Array = [12.0, 19.2, 20.0, 23.0]


func _rails() -> void:
	_camera.fov = 50.0
	_camera.far = 400.0
	var only: bool = OS.get_cmdline_user_args().has("--manners")  # Phase 56: just what one city's mounts do there
	for city: String in ["emberhold"] if only else ["emberhold", "thornwood", "cragmouth"]:
		var z: ZoneData = ZoneData.new()
		var root: Node3D = Node3D.new()
		add_child(root)
		if not z.load_file(city):
			printerr("lineup: cannot load zone %s" % city)
			get_tree().quit(1)
			return
		ZoneBuilder.build(root, z)
		var pen: Node3D = root.get_node_or_null("Scene/Props/mount_pen") as Node3D
		if pen == null:
			printerr("lineup: %s has no mount_pen" % city)
			get_tree().quit(1)
			return
		var stands: Array[CharacterVisual] = []
		for m: Array in RAIL_MOUNTS:
			var cv: CharacterVisual = CharacterVisual.new()
			cv.build(VisualLibrary.rail_look(str(m[0])))
			pen.add_child(cv)
			cv.position = Vector3(float(m[1]), 0.0, CharacterVisual.RAIL_AHEAD)
			stands.append(cv)
		for i: int in range(40):
			for cv: CharacterVisual in stands:
				cv.step(1.0 / 30.0, 0.0, false, pen.rotation.y)
			await get_tree().process_frame
		var shots: Array = [["rail_%s" % city, Vector3(-3.0, 2.4, -8.5), Vector3(0.0, 0.9, 1.0)], ["rail_%s_side" % city, Vector3(-8.5, 1.8, -2.5), Vector3(0.0, 0.9, 1.6)]]
		if city == "emberhold":
			for m: Array in RAIL_MOUNTS:
				shots.append(["rail_%s" % str(m[0]).trim_prefix("pf_"), Vector3(float(m[1]) - 1.9, 1.7, -2.4), Vector3(float(m[1]), 0.95, 0.9)])
		for s: Array in [] if only else shots:
			_camera.global_position = pen.to_global(s[1])
			_camera.look_at(pen.to_global(s[2]))
			await _settle(6)
			await _save(str(s[0]) + ".png")
		if city == "emberhold":
			await _rail_manners(pen, stands)
		root.queue_free()
		await get_tree().process_frame
	if not only:
		await _fire_hours()
	if _failed > 0:
		get_tree().quit(1)
		return
	print("lineup: wrote %s" % ProjectSettings.globalize_path(_dir))
	get_tree().quit()


## Phase 56: the same mounts once the groom has filled the troughs (drink_<model>.png, from the side; drink_all.png),
## while he brushes each (brushed_<model>.png), and looking at someone who has come up on their left (looking.png).
const TROUGHS: Array = [-2.3, 2.3]  # tools/gen_world.py


func _rail_manners(pen: Node3D, stands: Array[CharacterVisual]) -> void:
	var live: Callable = func(seconds: float) -> void:
		for i: int in range(int(seconds * 30.0)):
			for cv: CharacterVisual in stands:
				cv.step(1.0 / 30.0, 0.0, false, pen.rotation.y)
			if i % 4 == 0:
				await get_tree().process_frame
	var shoot: Callable = func(label: String, from: Vector3, to: Vector3) -> void:
		_camera.global_position = pen.to_global(from)
		_camera.look_at(pen.to_global(to))
		await _settle(6)
		await _save(label + ".png")
	var see: Callable = func(at: Vector3, task: RailManners.Task, near: Vector3) -> void:  # (in the pen's space)
		for cv: CharacterVisual in stands:
			var tied: Vector3 = Vector3(float(RAIL_MOUNTS[stands.find(cv)][1]), 0.0, CharacterVisual.RAIL_AHEAD)
			cv.manners.see(at - tied if at.is_finite() else at, task, near - tied if near.is_finite() else near)
	await see.call(RailManners.NOBODY, RailManners.Task.NONE, Vector3(-3.0, 0.0, -1.6))
	await live.call(2.0)
	await shoot.call("looking", Vector3(-5.2, 1.9, -5.0), Vector3(-1.5, 0.9, 1.0))
	for i: int in range(stands.size()):
		var x: float = float(RAIL_MOUNTS[i][1])
		await see.call(Vector3(x, 0.0, -1.35), RailManners.Task.BRUSH, RailManners.NOBODY)
		await live.call(2.6)
		await shoot.call(str(RAIL_MOUNTS[i][0]).replace("pf_", "brushed_"), Vector3(x - 2.2, 1.5, -1.8), Vector3(x, 0.95, 0.9))
	for t: float in TROUGHS:
		see.call(Vector3(t, 0.0, -1.35), RailManners.Task.POUR, RailManners.NOBODY)
		await live.call(0.5)
	see.call(RailManners.NOBODY, RailManners.Task.NONE, RailManners.NOBODY)
	await live.call(7.0)
	await shoot.call("drink_all", Vector3(-3.0, 2.4, -6.5), Vector3(0.0, 0.7, 0.5))
	for i: int in range(stands.size()):
		var x: float = float(RAIL_MOUNTS[i][1])
		print("lineup: %s drinks: dip %.2f, %.2f m up, its mouth %s, the water %s" % [RAIL_MOUNTS[i][0], stands[i].manners.dip(),
			stands[i].manners.moved().origin.length(), stands[i].call("rail_mouth"), stands[i].manners.water_at()])
		await shoot.call(str(RAIL_MOUNTS[i][0]).replace("pf_", "drink_"), Vector3(x * 0.9 - 0.9 * signf(x) * (1.0 if absf(x) > 2.0 else -1.0), 0.85, -2.2), Vector3(x, 0.65, 0.3))


func _fire_hours() -> void:
	var z: ZoneData = ZoneData.new()
	z.load_file("redrock_badlands")
	var root: Node3D = Node3D.new()
	add_child(root)
	ZoneBuilder.build(root, z)
	var cycle: SkyCycle = root.get_node_or_null("SkyCycle") as SkyCycle
	if cycle == null or cycle.fires().is_empty():
		printerr("lineup: no campfires in the Redrock Badlands")
		_failed += 1
		return
	var at: Vector3 = cycle.fires()[0].global_position
	for h: float in FIRE_HOURS:
		cycle.set_clock(h * 60.0, 0.0)
		cycle.apply()
		for far: bool in [false, true]:
			_camera.position = at + (Vector3(24.0, 6.0, 8.0) if far else Vector3(5.5, 2.2, 1.0))
			_camera.look_at(at + Vector3(0.0, 1.5 if far else 0.9, 0.0))
			await _settle(90)
			await _save("fire_%04.1f%s.png" % [h, "_far" if far else ""])
	root.queue_free()


## Phase 48: what lies by the fire put to use: each giant on its rock (use_sit_<model>.png, from in front and from the
## side), each of the other peoples busy at what they work on and with a log for the fire (use_work_<model>.png), the
## fire low and high by day and by night (use_fire_*.png), and the towns' loads set down (use_loads.png). Phase 55:
## each meal cooking over the night fire, banked under it, an eater seated by it (supper_<model>.png). Phase 57:
## what it leaves for breakfast (breakfast_kept.png).
const USE_WORKERS: Array = [["pf_forest_bandit", "stock_game"], ["pf_rat_kobold", "stock_sack"], ["pf_bog_fiend", "stock_fish"],
	["pf_undersea_priest", "stock_reeds"], ["pf_hooded_cultist", "stock_woodpile"], ["eb_ogre", "stock_game_large"]]
## Phase 55: [eater, what cooks, its portion] for the supper shots.
const SUPPERS: Array = [["pf_forest_bandit", "cook_spit", "portion_meat"], ["pf_rat_kobold", "cook_pot", "portion_bowl"],
	["pf_bog_fiend", "cook_fish", "portion_fish"], ["eb_frost_giant", "cook_spit", "portion_meat"]]
const USE_SITTERS: Array = ["eb_ogre", "pf_ashen_troll", "eb_frost_giant", "eb_storm_giant"]
const USE_SCALES: Dictionary = {"pf_rat_kobold": 0.7, "pf_bog_fiend": 1.05, "pf_undersea_priest": 1.05, "eb_ogre": 1.3, "pf_ashen_troll": 1.3,
	"eb_frost_giant": 1.3, "eb_storm_giant": 1.3}


func _uses(root: Node3D, cs: CampStock, fire: Vector3, z: ZoneData) -> void:
	var at: Vector3 = fire + Vector3(0.0, 0.0, STOCK_RADIUS)
	var pile: Callable = func(visual: String, count: int, high: bool) -> void:
		cs.apply({"camp": 0, "piles": [{"visual": visual, "x": at.x, "z": at.z, "yaw": PI, "count": count}], "fire_x": fire.x, "fire_z": fire.z,
			"fire_high": high})
	for model: String in USE_SITTERS:
		pile.call("stock_rock", 1, false)
		var cv: CharacterVisual = CharacterVisual.new()
		cv.build(VisualLibrary.mob_look(model), float(USE_SCALES.get(model, 1.0)))
		root.add_child(cv)
		cv.position = Vector3(at.x, Surfaces.ground_height(z, at.x, at.z), at.z)
		cv.anim.sitting = true
		cv.perch = cs.seat_at(cv.position)
		await _pose(cv)
		for side: String in ["front", "side"]:
			_camera.position = at + (Vector3(1.6, 1.9, -5.5) if side == "front" else Vector3(5.5, 1.6, -0.4))
			_camera.look_at(at + Vector3(0.0, 1.2, 0.0))
			await _settle(4)
			await _save("use_sit_%s_%s.png" % [model.trim_prefix("pf_"), side])
		cv.queue_free()
	for w: Array in USE_WORKERS:
		pile.call(w[1], 2, false)
		for what: String in ["work", "feed"]:
			var cv: CharacterVisual = CharacterVisual.new()
			var base: Dictionary = VisualLibrary.mob_look(str(w[0]))
			cv.build(VisualLibrary.with_carry(base, "carry_firewood") if what == "feed" else base, float(USE_SCALES.get(w[0], 1.0)))
			var who: Node3D = Node3D.new()  # (as in the game: the visual turns itself against what it hangs from)
			root.add_child(who)
			who.add_child(cv)
			var stands: Vector3 = at + Vector3(0.0, 0.0, -0.95) if what == "work" else fire + Vector3(0.0, 0.0, 1.75)
			who.position = Vector3(stands.x, Surfaces.ground_height(z, stands.x, stands.z), stands.z)
			who.rotation.y = PI if what == "work" else 0.0  # facing the pile, or the fire
			cv.busy = what == "work" and cv.can_be_busy()
			cv.anim.casting = what == "work" and not cv.busy
			await _pose(cv, who.rotation.y)
			_camera.position = stands + Vector3(4.2, 1.7, 0.3)
			_camera.look_at(stands + Vector3(0.0, 0.9, 0.2))
			await _settle(4)
			await _save("use_%s_%s.png" % [what, str(w[0]).trim_prefix("pf_")])
			who.queue_free()
	var cycle: SkyCycle = root.get_node_or_null("SkyCycle") as SkyCycle
	for hour: String in ["day", "night"]:
		if cycle != null:
			cycle.set_clock(720.0 if hour == "day" else 1380.0, 0.0)
		for high: bool in [false, true]:
			pile.call("stock_woodpile", 2, high)
			await _settle(80)
			_camera.position = fire + Vector3(5.5, 2.2, 1.0)
			_camera.look_at(fire + Vector3(0.0, 0.9, 0.0))
			await _settle(4)
			await _save("use_fire_%s_%s.png" % [hour, "high" if high else "low"])
	# Phase 55: supper by night: each meal over the fire (banked under it), one of its eaters seated by it, portion in hand.
	if cycle != null:
		cycle.set_clock(1290.0, 0.0)
	for s: Array in SUPPERS:
		cs.apply({"camp": 0, "piles": [{"visual": s[1], "x": fire.x, "z": fire.z, "yaw": 0.0, "count": 1}], "fire_x": fire.x, "fire_z": fire.z,
			"fire_high": true})
		var cv: CharacterVisual = CharacterVisual.new()
		cv.build(VisualLibrary.with_carry(VisualLibrary.mob_look(str(s[0])), str(s[2])), float(USE_SCALES.get(s[0], 1.0)))
		var who: Node3D = Node3D.new()
		root.add_child(who)
		who.add_child(cv)
		var seat: Vector3 = fire + Vector3(2.2, 0.0, 0.0)
		who.position = Vector3(seat.x, Surfaces.ground_height(z, seat.x, seat.z), seat.z)
		who.rotation.y = PI / 2.0  # facing the fire (at -X from the seat)
		cv.anim.sitting = true
		cv.busy = cv.can_be_busy()
		await _pose(cv, who.rotation.y)
		await _settle(80)
		_camera.position = fire + Vector3(1.1, 1.9, 3.6)
		_camera.look_at(fire + Vector3(0.9, 0.7, 0.0))
		await _settle(4)
		await _save("supper_%s.png" % str(s[0]).trim_prefix("pf_"))
		who.queue_free()
	# Phase 57: what supper leaves, kept by the fire till morning, beside a bedroll's place.
	cs.apply({"camp": 0, "piles": [{"visual": "stock_bundle", "x": fire.x + 2.6, "z": fire.z + 0.8, "yaw": -PI / 2.0, "count": 1},
		{"visual": "stock_potted", "x": fire.x + 2.6, "z": fire.z - 0.8, "yaw": -PI / 2.0, "count": 1},
		{"visual": "stock_bundle_large", "x": fire.x + 2.6, "z": fire.z + 1.8, "yaw": -PI / 2.0, "count": 1}], "fire_x": fire.x, "fire_z": fire.z})
	if cycle != null:
		cycle.set_clock(400.0, 0.0)
	await _settle(80)
	_camera.position = fire + Vector3(0.6, 1.5, 0.5)
	_camera.look_at(fire + Vector3(2.9, 0.1, 0.5))
	await _settle(4)
	await _save("breakfast_kept.png")
	cs.apply({"camp": 0, "piles": [], "fire_x": fire.x, "fire_z": fire.z})
	if cycle != null:
		cycle.set_clock(720.0, 0.0)
	var loads: Array = []
	var kinds: Array = ["carry_crate", "carry_keg", "carry_sack", "carry_parcels", "carry_basket", "carry_pot", "carry_reeds", "carry_firewood"]
	for k: int in range(kinds.size()):
		loads.append({"visual": kinds[k], "x": at.x + 3.6 + (float(k % 4) - 1.5) * 0.9, "z": at.z + 1.0 + float(k / 4) * 1.0, "yaw": PI, "count": 1})
	cs.apply({"camp": 0, "piles": []})
	cs.apply({"camp": 1, "piles": loads})
	_camera.position = at + Vector3(3.6, 1.8, -2.2)
	_camera.look_at(at + Vector3(3.6, 0.1, 1.4))
	await _settle(6)
	await _save("use_loads.png")


func _pose(cv: CharacterVisual, yaw: float = 0.0) -> void:
	for f: int in range(30):
		cv.step(1.0 / 30.0, 0.0, false, yaw)
		await get_tree().process_frame


## `--armor`: worn armour. armor_<kind>_tiers.png: its eight tiers on one body, below them the same from behind;
## armor_<kind>_<grade>_<n>.png: one grade on all the bodies, seven to a picture.
func _armors() -> void:
	var args: PackedStringArray = OS.get_cmdline_user_args()
	var after: int = args.find("--armor") + 1
	var kinds: Array = ["cloth", "leather", "chain", "plate"]
	if after < args.size() and kinds.has(args[after]):
		kinds = [args[after]]
	var lamp: DirectionalLight3D = DirectionalLight3D.new()
	lamp.rotation_degrees = Vector3(-28.0, 155.0, 0.0)
	lamp.light_energy = 0.9
	add_child(lamp)
	var models: Array = (VisualLibrary.data().get("models", {}) as Dictionary).keys().filter(func(m: Variant) -> bool: return ArmorMesh.fits(str(m)))
	models.sort()
	for kind: String in kinds:
		var on: Dictionary = {"cloth": "polyfork_human_priest", "leather": "polyfork_human_mage", "chain": "polyfork_human_warrior", "plate": "polyfork_human_warrior"}
		var steps: Array = []
		for t: int in range(1, 9):
			steps.append(["%s %d" % [kind, t], _in_armor(str(on[kind]), kind, t)])
		await _grid([steps, steps], "armor_%s_tiers.png" % kind)
		for t: int in [2, 4, 6, 8]:
			for from: int in range(0, models.size(), 7):
				var some: Array = []
				for m: Variant in models.slice(from, from + 7):
					some.append([str(m).trim_prefix("polyfork_"), _in_armor(str(m), kind, t)])
				await _grid([some, some], "armor_%s_%d_%d.png" % [kind, t / 2, from / 7 + 1])
	print("lineup: wrote %s" % ProjectSettings.globalize_path(_dir))
	get_tree().quit(1 if _failed > 0 else 0)


## `--crowd`: what worn armour costs (Phase 72): a hundred players walking, of every race and class and in gear of every
## tier, timed with and without the pieces over their outfits; crowd.png shows them.
func _crowd() -> void:
	const COUNT: int = 100
	DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_DISABLED)
	var races: Array = (VisualLibrary.data().get("races", {}) as Dictionary).keys()
	var classes: Array = (VisualLibrary.data().get("class_armor", {}) as Dictionary).keys()
	var found: Dictionary = {false: [], true: []}
	var rng: RandomNumberGenerator = RandomNumberGenerator.new()
	for turn: int in range(6):  # by turns, so that a machine that warms up slows both alike
		var dressed: bool = turn % 2 == 1
		rng.seed = 75  # (Phase 75: each with a head of their own, the same every turn)
		if _row != null:
			_row.queue_free()
		_row = Node3D.new()
		add_child(_row)
		var visuals: Array[CharacterVisual] = []
		var slowest: int = 0
		var began: int = Time.get_ticks_usec()
		for k: int in range(COUNT):
			var cls: String = str(classes[k % classes.size()])
			var kind: String = str((VisualLibrary.data()["class_armor"] as Dictionary)[cls])
			var tier: int = 1 + (k * 5) % 8
			var gear: Dictionary = VisualLibrary.gear_shown({"chest": "%s_t%d_chest" % [kind, tier]})
			if dressed:
				for slot: String in ArmorMesh.SLOTS:
					gear[slot] = "%s_t%d_%s" % [kind, tier, slot.trim_suffix("1").trim_suffix("2")] if slot != "back" else "martial_back_t%d" % tier
				gear["face"] = "%s_face_t%d" % ["mystic" if k % 2 == 0 else "martial", tier] if k % 3 == 0 else ""
			var one: int = Time.get_ticks_usec()
			var cv: CharacterVisual = CharacterVisual.new()
			var race: String = str(races[k % races.size()])
			var look: Dictionary = VisualLibrary.player_look(race, (k / 3) % 2, cls, gear, HeadMesh.random_look(HeadMesh.people_of(race, (k / 3) % 2), rng))
			if not dressed:  # (its chest gives the outfit its colour, but is no piece here)
				look["worn"] = {}
			cv.build(look, 1.0)
			slowest = maxi(slowest, Time.get_ticks_usec() - one)
			cv.position = Vector3(1.4 * (float(k % 10) - 4.5), 0.0, 1.6 * float(k / 10))
			_row.add_child(cv)
			visuals.append(cv)
		var built: float = float(Time.get_ticks_usec() - began) / 1000.0
		_camera.position = Vector3(0.0, 5.0, -9.0)
		_camera.look_at(Vector3(0.0, 0.0, 6.0))
		_camera.fov = 60.0
		for cv: CharacterVisual in visuals:
			cv.set_distance(cv.global_position.distance_to(_camera.position))
		var frames: int = 0
		var start: int = 0
		for f: int in range(100000):
			for cv: CharacterVisual in (visuals if f <= 100 else []):  # (their far meshes come one a frame)
				cv.set_distance(cv.global_position.distance_to(_camera.position))
			for cv: CharacterVisual in visuals:
				cv.step(0.016, 2.0, false, 0.0)
			await get_tree().process_frame
			if f == 110:
				start = Time.get_ticks_usec()
			elif f > 110:
				frames += 1
				if Time.get_ticks_usec() - start > 5000000:
					break
		var ms: float = float(Time.get_ticks_usec() - start) / 1000.0 / float(maxi(1, frames))
		(found[dressed] as Array).append(ms)
		print("lineup: crowd %s: %.2f ms a frame (%.0f fps), %d draws, %d triangles, built in %.0f ms (the slowest %.1f ms), %.0f MiB of buffers" % [
			"in armour" if dressed else "without", ms, 1000.0 / ms, RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_DRAW_CALLS_IN_FRAME),
			RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_PRIMITIVES_IN_FRAME), built, float(slowest) / 1000.0,
			float(RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_BUFFER_MEM_USED)) / 1048576.0])
	await _save("crowd.png")
	get_tree().quit(1 if _failed > 0 else 0)


## Phase 73 `--cloaks`: every cloak and shawl from both sides (cloaks_tiers.png, shawls_tiers.png), a cloak on every
## body (cloaks_bodies_<n>.png), and what one does while its wearer moves, from the side and behind (cloaks_side_<n>.png).
func _cloaks() -> void:
	var on: String = "polyfork_human_warrior"
	for cut: String in ["cloak", "shawl"]:
		var row: Array = []
		for t: int in range(1, 9):
			row.append(["%s %d" % [cut, t], _cloaked(on, "chain" if cut == "cloak" else "cloth", cut, t)])
		await _grid([row, row], "%ss_tiers.png" % cut)
	var models: Array = _fitted_models()
	for from: int in range(0, models.size(), 7):
		var some: Array = []
		for m: Variant in models.slice(from, from + 7):
			some.append([str(m).trim_prefix("polyfork_"), _cloaked(str(m), "leather", "cloak", 6)])
		await _grid([some, some], "cloaks_bodies_%d.png" % (from / 7 + 1))
	for who: String in [on, "polyfork_orc_hunter", "polyfork_halfling_monk", "polyfork_human_priest"]:
		if _row != null:
			_row.queue_free()
		_row = Node3D.new()
		add_child(_row)
		var visuals: Array[CharacterVisual] = []
		var speeds: Array[float] = [0.0, 1.8, 6.0, 6.0, 6.0, 0.0, 0.0, 0.0]
		var names: Array[String] = ["stands", "walks", "runs", "runs", "runs", "sits", "dead", "rides"]
		for y: int in range(2):
			for k: int in range(speeds.size()):
				var look: Dictionary = _cloaked(who, "leather", "cloak", 4)
				look["held"] = VisualLibrary.equipment_held({"ranged": "shortbow_t1"}) if k == 0 else {}
				if names[k] == "rides":
					look = VisualLibrary.with_mount(look, "pf_wolf")
				var cv: CharacterVisual = CharacterVisual.new()
				cv.build(look, 1.0)
				cv.position = Vector3(1.9 * (3.5 - k), 2.7 * (1 - y), 0.0)
				cv.set_meta("turn", PI / 2.0 if y == 0 else PI * 0.85)
				_row.add_child(cv)
				visuals.append(cv)
				var tag: Label3D = Label3D.new()
				tag.text = names[k]
				tag.font_size = 24
				tag.pixel_size = 0.004
				tag.position = cv.position + Vector3(0.0, -0.08, -0.6)
				tag.no_depth_test = true
				tag.billboard = BaseMaterial3D.BILLBOARD_ENABLED
				_row.add_child(tag)
		_camera.position = Vector3(0.0, 2.5, -11.0)
		_camera.look_at(Vector3(0.0, 2.35, 0.0))
		_camera.fov = 41.0
		for f: int in range(130):
			for i: int in range(visuals.size()):
				var cv: CharacterVisual = visuals[i]
				var k: int = i % speeds.size()
				if f == 5:
					cv.anim.sitting = names[k] == "sits"
					if names[k] == "dead":
						cv.anim.set_dead(true, false)
				if f >= (k - 2) * 4 if names[k] == "runs" else true:  # (the runners out of step)
					cv.step(1.0 / 30.0, speeds[k], false, float(cv.get_meta("turn")))
				cv.rotation.y = float(cv.get_meta("turn"))
			await get_tree().process_frame
		await _save("cloaks_moving_%s.png" % who.trim_prefix("polyfork_"))
	get_tree().quit(1 if _failed > 0 else 0)


## Phase 74 `--folk RACE`: the women and men of a race, in the outfits of the four kinds of armour (folk_RACE_outfits.png,
## from behind below), side by side at their true size (_beside), their faces (_faces), in worn armour of a low and a high
## tier (_armor) and moving (_moves_GENDER_KIND).
func _folk() -> void:
	var args: PackedStringArray = OS.get_cmdline_user_args()
	var at: int = args.find("--folk") + 1
	var race: String = args[at] if at < args.size() else ""
	if not (VisualLibrary.data()["races"] as Dictionary).has(race):
		push_error("lineup: --folk needs one of %s" % [(VisualLibrary.data()["races"] as Dictionary).keys()])
		get_tree().quit(1)
		return
	var by_kind: Dictionary = {}
	for cls: String in (VisualLibrary.data()["class_armor"] as Dictionary):
		by_kind[str((VisualLibrary.data()["class_armor"] as Dictionary)[cls])] = cls
	var lamp: DirectionalLight3D = DirectionalLight3D.new()
	lamp.rotation_degrees = Vector3(-28.0, 155.0, 0.0)
	lamp.light_energy = 0.9
	add_child(lamp)
	var outfits: Array = []
	var armed: Array = []
	var armor: Array = [[], []]
	for g: int in range(2):
		for kind: String in ["cloth", "leather", "chain", "plate"]:
			var look: Dictionary = VisualLibrary.player_look(race, g, str(by_kind[kind]), {})
			look["held"] = VisualLibrary.equipment_held({"cloth": {"main_hand": "staff_t5"}, "leather": {"main_hand": "shortsword_t5", "off_hand": "dagger_t5", "ranged": "shortbow_t5"},
				"chain": {"main_hand": "longsword_t5", "off_hand": "round_shield_t5"}, "plate": {"main_hand": "longsword_t5", "off_hand": "kite_shield_t5"}}[kind] as Dictionary)
			armed.append(look.duplicate(true))
			look["held"] = {}
			outfits.append(["%s %s" % [VisualLibrary.gender_name(g), kind], look])
			for t: int in range(2):
				var dressed: Dictionary = VisualLibrary.player_look(race, g, str(by_kind[kind]), {"chest": "%s_t%d_chest" % [kind, [2, 8][t]]})  # (its tier tints the outfit)
				dressed["held"] = {}
				dressed["worn"] = _in_armor("polyfork_human_warrior", kind, [2, 8][t])["worn"]
				(armor[t] as Array).append([kind, dressed])
	await _grid([outfits, outfits], "folk_%s_outfits.png" % race)
	await _grid(armor, "folk_%s_armor.png" % race)
	await _shot(outfits, "folk_%s_beside.png" % race, 1.25, Vector3(0.0, 1.3, -8.2), false, 0.0, 0.95)
	for g: int in range(2):
		for k: int in range(4):
			await _moves(armed[g * 4 + k] as Dictionary, "folk_%s_moves_%s_%s.png" % [race, VisualLibrary.gender_name(g), ["cloth", "leather", "chain", "plate"][k]])
	await _faces([outfits[1][1], outfits[3][1], outfits[7][1]], "folk_%s_faces.png" % race)
	get_tree().quit(1 if _failed > 0 else 0)


## Phase 75 `--looks RACE_GENDER`: that people's faces and markings (looks_PEOPLE_faces.png), hair (_hair) and beards
## (_beards), each in other colours, and three looks in the outfits and headgear of the four kinds of armour (_worn).
func _looks() -> void:
	var args: PackedStringArray = OS.get_cmdline_user_args()
	var at: int = args.find("--looks") + 1
	var people: String = args[at] if at < args.size() else ""
	if not HeadMesh.has_heads(people):
		push_error("lineup: --looks needs a people such as highlander_female")
		get_tree().quit(1)
		return
	var race: String = people.get_slice("_", 0)
	var g: int = 1 if people.ends_with("_male") else 0
	var lamp: DirectionalLight3D = DirectionalLight3D.new()
	lamp.rotation_degrees = Vector3(-28.0, 155.0, 0.0)
	lamp.light_energy = 0.7
	add_child(lamp)
	var pick: Callable = func(parts: Dictionary) -> int:
		var c: Array[int] = [0, 0, 0, 0, 0, 0, 0]
		for part: int in parts:
			c[part] = posmod(int(parts[part]), maxi(1, HeadMesh.many(people, part)))
		return HeadMesh.pack(c)
	var bare: Callable = func(look: int) -> Dictionary:
		var l: Dictionary = VisualLibrary.player_look(race, g, "rogue", {}, look)
		l["held"] = {}
		return l
	var rows: Array = [[], [], [], [], []]
	for i: int in range(maxi(HeadMesh.many(people, HeadMesh.FACE), HeadMesh.many(people, HeadMesh.MARK))):
		(rows[0] as Array).append(bare.call(pick.call({HeadMesh.FACE: i})))
		(rows[1] as Array).append(bare.call(pick.call({HeadMesh.FACE: i, HeadMesh.MARK: i, HeadMesh.SKIN: i + 1, HeadMesh.HAIR_COLOUR: i * 2 + 1, HeadMesh.EYES: i + 1, HeadMesh.HAIR: i + 1})))
	await _busts([rows[0], rows[1]], "looks_%s_faces.png" % people)
	for i: int in range(HeadMesh.many(people, HeadMesh.HAIR)):
		(rows[2] as Array).append(bare.call(pick.call({HeadMesh.HAIR: i, HeadMesh.HAIR_COLOUR: i, HeadMesh.FACE: i})))
	await _busts([rows[2], rows[2]], "looks_%s_hair.png" % people)
	if g == 1:
		for i: int in range(HeadMesh.many(people, HeadMesh.BEARD)):
			(rows[3] as Array).append(bare.call(pick.call({HeadMesh.BEARD: i, HeadMesh.HAIR_COLOUR: i + 2, HeadMesh.FACE: i})))
		await _busts([rows[3], rows[3]], "looks_%s_beards.png" % people)
	var masked: Array = []
	for i: int in range(8):
		var l: Dictionary = VisualLibrary.player_look(race, g, "rogue", {"face": "%s_face_t%d" % ["mystic" if i % 2 == 0 else "martial", (i / 2) * 2 + 1]},
			pick.call({HeadMesh.FACE: i / 2 + 1, HeadMesh.HAIR: i + 1, HeadMesh.SKIN: i, HeadMesh.HAIR_COLOUR: i + 1, HeadMesh.EYES: i, HeadMesh.BEARD: 4 if i % 2 else 0}))
		l["held"] = {}
		masked.append(l)
	await _busts([masked, masked], "looks_%s_masks.png" % people)
	var worn: Array = [[], []]
	var by_kind: Dictionary = {}
	for cls: String in (VisualLibrary.data()["class_armor"] as Dictionary):
		by_kind[str((VisualLibrary.data()["class_armor"] as Dictionary)[cls])] = cls
	for i: int in range(3):
		var look: int = pick.call({HeadMesh.FACE: i * 2, HeadMesh.HAIR: i * 3 + 1, HeadMesh.BEARD: i * 3 + 1, HeadMesh.SKIN: i * 2, HeadMesh.HAIR_COLOUR: i * 3 + 1, HeadMesh.EYES: i * 2, HeadMesh.MARK: i})
		for kind: String in ["cloth", "leather", "chain", "plate"]:
			var one: Dictionary = VisualLibrary.player_look(race, g, str(by_kind[kind]), {}, look)
			one["held"] = {}
			(worn[0] as Array).append(one)
			var mask: String = "%s_face_t%d" % ["mystic" if kind == "cloth" else "martial", i * 3 + 1]
			one = VisualLibrary.player_look(race, g, str(by_kind[kind]), {"chest": "%s_t%d_chest" % [kind, i * 3 + 1], "head": "%s_t%d_head" % [kind, i * 3 + 1] if i != 1 else "", "face": mask}, look)
			one["held"] = {}
			(worn[1] as Array).append(one)
	await _busts(worn, "looks_%s_worn.png" % people)
	get_tree().quit(1 if _failed > 0 else 0)


## Heads and shoulders in rows, the upper from ahead and the lower half turned away.
func _busts(rows: Array, file: String) -> void:
	if _row != null:
		_row.queue_free()
	_row = Node3D.new()
	add_child(_row)
	var visuals: Array[CharacterVisual] = []
	for y: int in range(rows.size()):
		var looks: Array = rows[y] as Array
		for k: int in range(looks.size()):
			var cv: CharacterVisual = CharacterVisual.new()
			cv.build(looks[k] as Dictionary, 1.0)
			var sk: Skeleton3D = cv.skeleton()
			var bone: int = sk.find_bone("Head") if sk != null else -1
			if bone < 0:
				print("lineup: %s has no head to show" % str(cv.model_def.get("id", "?")))
				_failed += 1
				cv.free()
				continue
			var head: Vector3 = sk.get_bone_global_rest(bone).origin
			var frame: SubViewport = SubViewport.new()  # (a window of its own: heads are of every height)
			frame.size = Vector2i(320, 400)
			frame.own_world_3d = true
			frame.msaa_3d = Viewport.MSAA_4X
			frame.render_target_update_mode = SubViewport.UPDATE_ALWAYS
			_row.add_child(frame)
			var env: WorldEnvironment = WorldEnvironment.new()
			env.environment = Environment.new()
			env.environment.background_mode = Environment.BG_COLOR
			env.environment.background_color = Color(0.36, 0.38, 0.42)
			env.environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
			env.environment.ambient_light_color = Color(0.75, 0.75, 0.8)
			env.environment.ambient_light_energy = 0.55
			frame.add_child(env)
			var sun: DirectionalLight3D = DirectionalLight3D.new()
			sun.rotation_degrees = Vector3(-35.0, 25.0, 0.0)
			frame.add_child(sun)
			frame.add_child(cv)
			var cam: Camera3D = Camera3D.new()
			cam.fov = 24.0
			frame.add_child(cam)
			cam.look_at_from_position(head + Vector3(0.0, 0.12, 1.45), head + Vector3(0.0, 0.04, 0.0))
			cam.current = true
			cv.set_meta("turn", PI + (0.35 if y == 0 else -0.95 if rows[0] == rows[1] else -0.35))
			visuals.append(cv)
			var sheet: Sprite2D = Sprite2D.new()
			sheet.texture = frame.get_texture()
			sheet.centered = false
			var across: int = looks.size()
			var wide: float = minf(1280.0 / across, 288.0)
			sheet.scale = Vector2.ONE * wide / 320.0
			sheet.position = Vector2(k * wide, y * wide * 1.25)
			_row.add_child(sheet)
	for f: int in range(20):
		for cv: CharacterVisual in visuals:
			cv.step(1.0 / 30.0, 0.0, false, float(cv.get_meta("turn")))
			cv.rotation.y = float(cv.get_meta("turn"))
		await get_tree().process_frame
	await _save(file)


## One look in every way a player moves, from the side and, below, from ahead.
func _moves(look: Dictionary, file: String) -> void:
	if _row != null:
		_row.queue_free()
	_row = Node3D.new()
	add_child(_row)
	var names: Array[String] = ["stands", "walks", "runs", "runs", "swings", "casts", "sits", "rides", "dead"]
	var visuals: Array[CharacterVisual] = []
	for y: int in range(2):
		for k: int in range(names.size()):
			var cv: CharacterVisual = CharacterVisual.new()
			cv.build(VisualLibrary.with_mount(look.duplicate(true), "pf_wolf") if names[k] == "rides" else look, 1.0)
			cv.position = Vector3(1.75 * (4.0 - k), 2.7 * (1 - y), 0.0)
			cv.set_meta("turn", PI / 2.0 if y == 0 else 0.4)
			_row.add_child(cv)
			visuals.append(cv)
	_camera.position = Vector3(0.0, 2.5, -11.0)
	_camera.look_at(Vector3(0.0, 2.35, 0.0))
	_camera.fov = 45.0
	for f: int in range(100):
		for i: int in range(visuals.size()):
			var cv: CharacterVisual = visuals[i]
			var k: int = i % names.size()
			if f == 5:
				cv.anim.sitting = names[k] == "sits"
				cv.anim.casting = names[k] == "casts"
				cv.anim.in_combat = names[k] == "swings"
				if names[k] == "dead":
					cv.anim.set_dead(true, false)
			if f == 88 and names[k] == "swings":
				cv.anim.trigger_attack()
			if f >= (k - 2) * 5:  # (the runners out of step)
				cv.step(1.0 / 30.0, {"walks": 1.8, "runs": 6.0}.get(names[k], 0.0), false, float(cv.get_meta("turn")))
			cv.rotation.y = float(cv.get_meta("turn"))
		await get_tree().process_frame
	await _save(file)


## Faces, each from ahead and from the side.
func _faces(looks: Array, file: String) -> void:
	if _row != null:
		_row.queue_free()
	_row = Node3D.new()
	add_child(_row)
	var visuals: Array[CharacterVisual] = []
	var tall: float = 0.0
	for k: int in range(looks.size() * 2):
		var cv: CharacterVisual = CharacterVisual.new()
		cv.build(looks[k / 2] as Dictionary, 1.0)
		tall = maxf(tall, float(cv.model_def.get("nameplate_height", 1.95)))
		cv.position = Vector3(0.85 * (float(looks.size()) - 0.5 - k), 0.0, 0.0)
		cv.set_meta("turn", 0.3 if k % 2 == 0 else PI / 2.0)
		_row.add_child(cv)
		visuals.append(cv)
	_camera.position = Vector3(0.0, tall - 0.6, -7.2)
	_camera.look_at(Vector3(0.0, tall - 0.62, 0.0))
	_camera.fov = 23.0
	for f: int in range(20):
		for cv: CharacterVisual in visuals:
			cv.step(1.0 / 30.0, 0.0, false, float(cv.get_meta("turn")))
			cv.rotation.y = float(cv.get_meta("turn"))
		await get_tree().process_frame
	await _save(file)


func _fitted_models() -> Array:
	return (VisualLibrary.data().get("models", {}) as Dictionary).keys().filter(func(m: Variant) -> bool: return ArmorMesh.fits(str(m)))


func _cloaked(model_id: String, kind: String, cut: String, tier: int) -> Dictionary:
	var look: Dictionary = _in_armor(model_id, kind, tier)
	(look["worn"] as Dictionary)["back"] = VisualLibrary.worn_armor({"back": "%s_back_t%d" % ["martial" if cut == "cloak" else "mystic", tier]})["back"]
	return look


func _in_armor(model_id: String, kind: String, tier: int) -> Dictionary:
	var look: Dictionary = VisualLibrary.mob_look(model_id)
	var worn: Dictionary = {}
	var grade: int = int((VisualLibrary.armor_looks().get("%s_%d" % [kind, tier], {}) as Dictionary).get("grade", 1))
	for slot: String in ArmorMesh.SLOTS:
		if slot != "back":
			worn[slot] = {"piece": "%s_%s_%d" % [kind, slot.trim_suffix("1").trim_suffix("2"), grade], "look": "%s_%d" % [kind, tier]}
	look["worn"] = worn
	return look


## Two rows of the same looks, the lower from behind, each drawn at the same height whatever the body's own.
func _grid(rows: Array, file: String) -> void:
	if _row != null:
		_row.queue_free()
	_row = Node3D.new()
	add_child(_row)
	var visuals: Array[CharacterVisual] = []
	for y: int in range(rows.size()):
		var looks: Array = rows[y] as Array
		for k: int in range(looks.size()):
			var cv: CharacterVisual = CharacterVisual.new()
			cv.build(looks[k][1] as Dictionary, 1.0)
			var size: float = 1.75 / maxf(0.5, float(cv.model_def.get("nameplate_height", 1.95)))
			var stand: Node3D = Node3D.new()
			stand.scale = Vector3.ONE * size
			stand.position = Vector3(1.18 * (float(looks.size() - 1) / 2.0 - k), 2.3 * (1 - y), 0.0)
			stand.rotation.y = 0.35 if y == 0 else PI + 0.35
			_row.add_child(stand)
			stand.add_child(cv)
			visuals.append(cv)
			var tag: Label3D = Label3D.new()
			tag.text = str(looks[k][0])
			tag.font_size = 24
			tag.pixel_size = 0.004
			tag.position = stand.position + Vector3(0.0, -0.08, -0.6)
			tag.no_depth_test = true
			tag.billboard = BaseMaterial3D.BILLBOARD_ENABLED
			_row.add_child(tag)
	_camera.position = Vector3(0.0, 2.15, -8.0)
	_camera.look_at(Vector3(0.0, 2.2, 0.0))
	_camera.fov = 36.0
	for f: int in range(20):
		for cv: CharacterVisual in visuals:
			cv.step(1.0 / 30.0, 0.0, false, 0.0)
		await get_tree().process_frame
	await _save(file)


func _shot(looks: Array, file: String, spacing: float, cam: Vector3, side: bool = false, speed: float = 0.0, look_y: float = NAN, talking: bool = false) -> void:
	if _row != null:
		_row.queue_free()
	_row = Node3D.new()
	add_child(_row)
	var visuals: Array[CharacterVisual] = []
	var width: float = spacing * float(looks.size() - 1)
	for k: int in range(looks.size()):
		var cv: CharacterVisual = CharacterVisual.new()
		cv.build(looks[k][1] as Dictionary, 1.0)
		# Seen from -Z, +X is the screen's left: lay the row out from +X so it reads left to right.
		cv.position = Vector3(width / 2.0 - spacing * float(k), 0.0, 0.0)
		_row.add_child(cv)
		visuals.append(cv)
		if talking:
			cv.talk(5.0)  # Phase 52
		var tag: Label3D = Label3D.new()
		tag.text = str(looks[k][0])
		tag.font_size = 24
		tag.pixel_size = 0.004
		tag.position = cv.position + Vector3(0.0, 0.08 if not side else 2.3, -0.45)
		tag.no_depth_test = true  # readable even where the ground would hide it
		tag.billboard = BaseMaterial3D.BILLBOARD_ENABLED
		tag.visible = not side  # the side view re-lays the row out below; the front view names them
		_row.add_child(tag)
	if side:
		# Seen from the right: the row runs away from the camera, so stagger it sideways.
		for k: int in range(visuals.size()):
			visuals[k].position = Vector3(0.0, 0.0, -width / 2.0 + spacing * float(k))
		_camera.position = cam
		_camera.look_at(Vector3(0.0, 1.0, 0.0))
		_camera.fov = 60.0
	else:
		_camera.position = cam
		_camera.look_at(Vector3(0.0, cam.y - 0.1 if is_nan(look_y) else look_y, 0.0))
		_camera.fov = 40.0
	for f: int in range(30):
		for cv: CharacterVisual in visuals:
			cv.step(1.0 / 30.0, speed, false, 0.0)
		await get_tree().process_frame
	if DisplayServer.get_name() == "headless":
		# A dry run (scripts load, every look resolves); nothing is drawn, so nothing is saved.
		print("lineup: %s skipped: dry run without a renderer, no picture saved" % file)
		return
	await RenderingServer.frame_post_draw
	var img: Image = get_viewport().get_texture().get_image()
	var path: String = _dir.path_join(file)
	var err: Error = img.save_png(path)
	print("lineup: %s (%s)" % [path, error_string(err)])
	if err != OK:
		_failed += 1


## Phase 76: an elder's floor of each kind of delve (or of one): the keeper's door from the corridor, shut and open, the hoard's
## from the keeper's room, the hoard, and a wardstone and a lamp before orcs.
func _hall_views(only: String) -> void:
	var crest: int = Crest.pack({"pattern": 4, "symbol": 7, "field": 9, "second": 1, "mark": 2})
	var all: Array = Crest.doc()["trophies"] as Array
	if only != "" and not (Crest.doc()["halls"] as Array).any(func(h: Dictionary) -> bool: return str(h["id"]) == only):
		push_error("lineup: no such hall: " + only)
		_failed += 1
		return
	for h: Dictionary in Crest.doc()["halls"]:
		var kind: String = str(h["id"])
		if only != "" and kind != only:
			continue
		var z: ZoneData = ZoneData.new()
		z.load_hall(kind, "hall:1:1", str(h["name"]))
		var root: Node3D = Node3D.new()
		add_child(root)
		ZoneBuilder.build(root, z)
		var stand: Array = []
		var plinths: Array = h["plinths"] as Array
		for i: int in range(mini(plinths.size() - 1, all.size())):  # (one is left empty)
			stand.append({"id": str((all[i] as Dictionary)["id"]), "who": "Aldric", "at": 1790000000, "place": i + 1})
		var view: Node3D = root.get_node("HallView") as Node3D
		view.call("show_state", {"guild": "The Ashen Company", "crest": crest, "trophies": stand})
		var spawn: Dictionary = (h["zone"] as Dictionary)["safe_spawn"] as Dictionary
		var at: Vector2 = Vector2(float(spawn["x"]), float(spawn["z"]))
		var shown: int = 0
		for who: Array in [["highlander", 1, "paladin", "martial_back_t5", Vector2(0.0, -2.2)], ["vaelith", 0, "wizard", "mystic_back_t4", Vector2(1.6, -2.6)]]:
			var v: CharacterVisual = CharacterVisual.new()
			v.build(VisualLibrary.player_look(str(who[0]), int(who[1]), str(who[2]), {"main_hand": "", "off_hand": "", "ranged": "", "chest": "plate_t5_chest" if shown == 0 else "cloth_t4_chest", "head": "", "back": str(who[3])}))
			v.set_crest(crest)
			var stands: Node3D = Node3D.new()
			stands.add_child(v)
			var p: Vector2 = at + (who[4] as Vector2)
			stands.position = Vector3(p.x, z.geom.height(p.x, p.y), p.y)
			root.add_child(stands)
			shown += 1
		var box: Rect2 = z.bounds
		var high: float = float(h["height"])
		if h == (Crest.doc()["halls"] as Array)[0]:
			await _crests(crest)
		_camera.fov = 65.0
		_camera.far = 300.0
		var first: Dictionary = plinths[0] as Dictionary
		var front: Vector2 = Vector2(float(first["x"]), float(first["z"]))
		var away: Vector2 = -Vector2(sin(float(first["yaw"])), cos(float(first["yaw"])))
		var views: Array = [
			["in", Vector3(at.x, 2.6, minf(at.y + 4.5, box.end.y - 0.5)), Vector3(0.0, 1.6, box.position.y)],
			["back", Vector3(box.position.x * 0.55, high * 0.55, box.position.y + 1.5), Vector3(0.0, 1.2, box.end.y)],
			["trophy", Vector3(front.x - away.x * -3.2, 1.9, front.y + away.y * 3.2 + 0.8), Vector3(front.x, 1.5, front.y)],
			["cloak", Vector3(at.x + 0.7, 1.7, at.y + 0.4), Vector3(at.x + 0.7, 1.1, at.y - 2.4)]]
		for w: Array in views:
			_camera.position = w[1] as Vector3
			_camera.look_at(w[2] as Vector3)
			await _settle(45)
			await _save("hall_%s_%s.png" % [kind, str(w[0])])
		if OS.get_cmdline_user_args().has("--fps"):
			DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_DISABLED)
			_camera.position = (views[0] as Array)[1]
			_camera.look_at((views[0] as Array)[2])
			await _settle(30)
			var began: int = Time.get_ticks_msec()
			await _settle(200)
			print("lineup: hall %s fps %.1f" % [kind, 200000.0 / maxi(1, Time.get_ticks_msec() - began)])
		root.queue_free()
		await get_tree().process_frame
	var layer: CanvasLayer = CanvasLayer.new()
	add_child(layer)
	var ui: Control = HallUi.new()
	layer.add_child(ui)
	var won: Array = []
	for i: int in range(6):
		won.append({"id": str((all[i * 3] as Dictionary)["id"]), "who": "Aldric", "at": 1790000000 + i * 90000, "place": i})
	ui.call("show_window", {"npc_id": 1, "name": "Hall-steward Orwen", "text": "Four walls, a roof, and your own sign over the door. Shall I show you what there is?", "guild": "The Ashen Company",
		"hall": "lodge", "next": "great_hall", "coin": 912500, "leads": true, "keeps": true, "open": true, "inside": true, "crest": crest, "trophies": won,
		"guests": [{"guild": "Lanternbearers", "hall": "keep", "inside": 4}, {"guild": "Saltmarsh Irregulars", "hall": "lodge", "inside": 0}]})
	var tabs: TabContainer = ui.get("_tabs") as TabContainer
	for t: int in range(3):
		tabs.current_tab = t
		await _settle(15)
		await _save("hall_window_%d.png" % (t + 1))


## Every cloak and shawl with a crest on it, on a tall body and a short one.
func _crests(crest: int) -> void:
	var row: Array = []
	for cut: String in ["cloak", "shawl"]:
		for t: int in range(1, 5):
			row.append([cut, t * 2])
	var bodies: Array = _fitted_models()
	var rows: Array[Node3D] = []
	for y: int in range(2):
		for k: int in range(row.size()):
			var v: CharacterVisual = CharacterVisual.new()
			v.build(_cloaked(str(bodies[(k * 5 + y * 3) % bodies.size()]), "leather", str((row[k] as Array)[0]), int((row[k] as Array)[1])))
			v.set_crest(crest)
			var stands: Node3D = Node3D.new()
			stands.add_child(v)
			stands.position = Vector3(1.5 * (k - 3.5), 500.0 - 2.4 * y, 0.0)
			add_child(stands)
			rows.append(stands)
	_camera.fov = 40.0
	_camera.position = Vector3(0.0, 500.0, 10.0)
	_camera.look_at(Vector3(0.0, 499.6, 0.0))
	await _settle(20)
	await _save("hall_crests.png")
	for n: Node3D in rows:
		n.queue_free()


func _delve_views(only: String) -> void:
	var places: Dictionary = (JSON.parse_string(FileAccess.get_file_as_string("res://data/delves.json")) as Dictionary)["places"]
	if only != "" and not places.has(only):
		printerr("lineup: no kind of delve is called '%s'" % only)
		_failed += 1
	for place: String in places:
		if only != "" and place != only:
			continue
		var z: ZoneData = ZoneData.new()
		z.load_delve(place, "delve:1:5", place, 8, 4242, false, true)
		var root: Node3D = Node3D.new()
		add_child(root)
		ZoneBuilder.build(root, z)
		var d: DungeonGen = z.dungeon
		if d.vault_room < 0:
			printerr("lineup: this seed has no vault in %s" % place)
			_failed += 1
			root.queue_free()
			continue
		var stood: Array[CharacterVisual] = []
		var stand: Callable = func(model: String, at: Vector2, face: Vector2) -> void:
			var v: CharacterVisual = CharacterVisual.new()
			v.build(VisualLibrary.mob_look(model))
			stood.append(v)
			var place_of: Node3D = Node3D.new()  # (a visual turns itself against its parent's heading)
			place_of.add_child(v)
			place_of.position = Vector3(at.x, z.geom.height(at.x, at.y), at.y)
			place_of.rotation.y = atan2(at.x - face.x, at.y - face.y)
			root.add_child(place_of)
		var hoard: Vector2 = d.room_center(d.vault_room)
		var mid: Vector2 = d.room_center(d.boss)
		stand.call("delve_hoard", hoard, hoard + (mid - hoard).normalized())
		_camera.fov = 65.0
		_camera.far = 300.0
		var doors: Node3D = root.get_node("DelveDoors") as Node3D
		var look: Callable = func(door: Dictionary, inside: float, side: float) -> void:
			var xf: Transform3D = DungeonArch.across(d, door)
			_camera.position = xf * Vector3(side, 2.4, inside)
			_camera.look_at(xf * Vector3(0.0, 2.4, 0.0))
		var both: Array[Dictionary] = d.doors()
		for shut: int in [3, 0]:
			doors.call("set_shut", shut, true)
			for i: int in both.size():
				look.call(both[i], 9.0 if i == 1 else -9.0, 1.5)
				for f: int in range(16):
					await get_tree().process_frame
				await _save("delve_%s_%s_%s.png" % [place, "hoard" if i == 1 else "keeper", "shut" if shut != 0 else "open"])
		var back: Vector2 = (mid - hoard).normalized()
		_camera.position = Vector3(hoard.x + back.x * 4.4 + back.y * 1.6, 2.4, hoard.y + back.y * 4.4 - back.x * 1.6)
		_camera.look_at(Vector3(hoard.x, 0.7, hoard.y))
		for f: int in range(12):
			await get_tree().process_frame
		await _save("delve_%s_chest.png" % place)
		var hall: Vector2 = d.room_center(0)
		var row: Array = ["delve_ward", "eb_orc_raider", "eb_orc_warlord", "eb_orc_hexer", "delve_lamp"]
		for k: int in row.size():
			var at: Vector2 = hall + Vector2((float(k) - 2.0) * 1.9, 0.0)
			stand.call(row[k], at, at + Vector2(0.0, 5.0))
		_camera.position = Vector3(hall.x, 2.0, hall.y + 7.2)
		_camera.look_at(Vector3(hall.x, 1.3, hall.y))
		for f: int in range(16):
			for v: CharacterVisual in stood:
				v.step(0.05, 0.0, false, (v.get_parent() as Node3D).rotation.y)
			await get_tree().process_frame
		await _save("delve_%s_folk.png" % place)
		root.queue_free()
		await get_tree().process_frame


## Phase 29: eye-level shots of a dungeon's architecture: the largest room's doorway from inside the room
## (zone_<id>_door.png), and a corridor looked along from one of its crossings (zone_<id>_hall.png).
func _arch_views(z: ZoneData) -> void:
	var d: DungeonGen = z.dungeon
	var p: Dictionary = DungeonArch.plan(d)
	var doors: Array = p["doors"] as Array
	if not doors.is_empty():
		var door: Dictionary = doors[0] as Dictionary
		var best: int = -1
		for dd: Variant in doors:
			var r0: Dictionary = d.rooms[int((dd as Dictionary)["room"])]
			if int(r0["w"]) * int(r0["h"]) > best:
				best = int(r0["w"]) * int(r0["h"])
				door = dd as Dictionary
		var r: Dictionary = d.rooms[int(door["room"])]
		var s: int = int(door["side"])
		var mid: float = float(door["start"]) + float(door["cells"]) * 0.5
		var gap: Vector2 = [Vector2(mid, float(r["z"])), Vector2(float(r["x"]) + float(r["w"]), mid),
			Vector2(mid, float(r["z"]) + float(r["h"])), Vector2(float(r["x"]), mid)][s]
		var inward: Vector2 = Vector2(-DungeonArch.DX[s], -DungeonArch.DZ[s])
		var depth: float = float(r["h"] if s % 2 == 0 else r["w"]) * d.cell
		var target: Vector2 = d.origin + gap * d.cell
		var from: Vector2 = target + inward * minf(14.0, depth - 2.0) + Vector2(inward.y, -inward.x) * 3.0
		_camera.position = Vector3(from.x, 2.8, from.y)
		_camera.look_at(Vector3(target.x, 2.6, target.y))
		for f: int in range(12):
			await get_tree().process_frame
		await _save("zone_%s_door.png" % z.id)
	# Phase 71: the way out from the entrance's middle (zone_<id>_exit.png), and an open door leaf from inside its corridor
	# (zone_<id>_leaf.png).
	var hall: Vector2 = d.room_center(0)
	for l: Variant in z.zone_lines():
		var way: Vector3 = Vector3(float((l as Dictionary)["x"]), 2.2, float((l as Dictionary)["z"]))
		var back: Vector3 = (Vector3(hall.x, 2.2, hall.y) - way).normalized()
		_camera.position = way + back * 8.0 + Vector3(back.z, 0.0, -back.x) * 3.5
		_camera.look_at(way + Vector3(0.0, 0.6, 0.0))
		for f: int in range(12):
			await get_tree().process_frame
		await _save("zone_%s_exit.png" % z.id)
		break
	var leaves: Dictionary = DungeonArch.leaf_faces(d, p, DungeonArch.settings(z))
	if not leaves.is_empty():
		var lf: Vector3i = leaves.keys()[0]
		var side: int = int(leaves[lf])
		var out_of: Vector3 = Vector3(DungeonArch.DX[side], 0.0, DungeonArch.DZ[side])
		var from_wall: Vector3 = Vector3(-DungeonArch.DX[lf.z], 0.0, -DungeonArch.DZ[lf.z])
		var cell_at: Vector3 = Vector3(d.origin.x + (float(lf.x) + 0.5) * d.cell, 2.2, d.origin.y + (float(lf.y) + 0.5) * d.cell)
		_camera.position = cell_at + from_wall * 3.4 + out_of * 3.6
		_camera.look_at(cell_at - from_wall * 1.6)
		for f: int in range(12):
			await get_tree().process_frame
		await _save("zone_%s_leaf.png" % z.id)
	var crossings: Array = p["crossings"] as Array
	if not crossings.is_empty():
		var c: Dictionary = crossings[crossings.size() / 2] as Dictionary
		var ax: int = int(c["axis"])
		var centre: Vector2 = d.origin + Vector2(float(c["x"]) + (float(c["cells"]) * 0.5 if ax == 0 else 0.5),
			float(c["z"]) + (0.5 if ax == 0 else float(c["cells"]) * 0.5)) * d.cell
		var along: Vector2 = Vector2(0, 1) if ax == 0 else Vector2(1, 0)
		_camera.position = Vector3(centre.x, 2.4, centre.y) - Vector3(along.x, 0, along.y) * 2.0
		_camera.look_at(Vector3(centre.x + along.x * 20.0, 2.2, centre.y + along.y * 20.0))
		for f: int in range(12):
			await get_tree().process_frame
		await _save("zone_%s_hall.png" % z.id)


## Phase 30 (with --arch-views): a pillared room from its corner (zone_<id>_columns.png), an alcove from the
## room (zone_<id>_alcove.png) and the boss room's dais (zone_<id>_dais.png), each at eye height.
func _room_views(z: ZoneData) -> void:
	var d: DungeonGen = z.dungeon
	var col_room: int = -1
	var alcove: Dictionary = {}
	for pl: Dictionary in d.pillars:
		if int(pl["kind"]) == DungeonGen.PILLAR_COLUMN and (col_room < 0 or int(pl["room"]) != d.boss):
			col_room = int(pl["room"])
		elif int(pl["kind"]) == DungeonGen.PILLAR_STATUE and alcove.is_empty():
			alcove = pl
	if col_room >= 0:
		var r: Dictionary = d.rooms[col_room]
		var corner: Vector2 = d.origin + Vector2(float(r["x"]) + 0.6, float(r["z"]) + 0.6) * d.cell
		var c: Vector2 = d.room_center(col_room)
		_camera.position = Vector3(corner.x, 2.2, corner.y)
		_camera.look_at(Vector3(c.x, 2.0, c.y))
		for f: int in range(12):
			await get_tree().process_frame
		await _save("zone_%s_columns.png" % z.id)
	if not alcove.is_empty():
		var s: int = int(alcove["side"])
		var at: Vector2 = Vector2(d.eighth_x(int(alcove["u"])), d.eighth_z(int(alcove["v"])))
		var inward: Vector2 = Vector2(-DungeonArch.DX[s], -DungeonArch.DZ[s])
		var from: Vector2 = at + inward * 9.0 + Vector2(inward.y, -inward.x) * 2.0
		_camera.position = Vector3(from.x, 2.0, from.y)
		_camera.look_at(Vector3(at.x, 1.4, at.y))
		for f: int in range(12):
			await get_tree().process_frame
		await _save("zone_%s_alcove.png" % z.id)
	if d.has_dais:
		var b: Dictionary = d.rooms[d.boss]
		var c2: Vector2 = d.room_center(d.boss)
		# Down the room's middle (the columns stand off it), from just inside its far wall.
		var from2: Vector2 = Vector2(c2.x + d.cell * 0.5, d.origin.y + (float(b["z"]) + float(b["h"]) - 1.2) * d.cell)
		_camera.position = Vector3(from2.x, 3.2, from2.y)
		_camera.look_at(Vector3(c2.x, 0.6, c2.y))
		for f: int in range(12):
			await get_tree().process_frame
		await _save("zone_%s_dais.png" % z.id)
	await _follow_views(z)


## Phase 31: the follow camera as the game places it, looking past one of the boss room's columns at a
## stand-in player beyond it: once as drawn (the column fades) and once with the fade off.
func _follow_views(z: ZoneData) -> void:
	var d: DungeonGen = z.dungeon
	var stand_in: MeshInstance3D = MeshInstance3D.new()
	var cap: CapsuleMesh = CapsuleMesh.new()
	cap.radius = 0.4
	cap.height = 1.8
	stand_in.mesh = cap
	var mat: StandardMaterial3D = StandardMaterial3D.new()
	mat.albedo_color = Color(0.2, 0.55, 0.95)
	stand_in.material_override = mat
	add_child(stand_in)
	var col: Dictionary = {}
	for pl: Dictionary in d.pillars:
		if int(pl["kind"]) == DungeonGen.PILLAR_COLUMN and int(pl["room"]) == d.boss:
			col = pl
			break
	if not col.is_empty():
		var c: Vector2 = Vector2(d.eighth_x(int(col["u"])), d.eighth_z(int(col["v"])))
		var inward: Vector2 = (d.room_center(d.boss) - c).normalized()
		var at: Vector2 = c + inward * 3.0  # the player, three metres past the column toward the room's middle
		var lift: float = z.geom.height(at.x, at.y) - z.geom.base
		stand_in.position = Vector3(at.x, 0.9 + lift, at.y)
		var head: Vector3 = Vector3(at.x, CameraRig.HEAD + lift, at.y)
		var back: Vector3 = Vector3(-inward.x * cos(0.35), sin(0.35), -inward.y * cos(0.35))
		await _follow_shot(z, d, head, back, ["zone_%s_follow.png" % z.id, "zone_%s_follow_nofade.png" % z.id])
	# In a corridor, looking along it from behind and to one side: the camera pulls in short of the wall.
	var crossings: Array = DungeonArch.plan(d)["crossings"] as Array
	if not crossings.is_empty():
		var cr: Dictionary = crossings[crossings.size() / 2] as Dictionary
		var ax: int = int(cr["axis"])
		var centre: Vector2 = d.origin + Vector2(float(cr["x"]) + (float(cr["cells"]) * 0.5 if ax == 0 else 0.5),
			float(cr["z"]) + (0.5 if ax == 0 else float(cr["cells"]) * 0.5)) * d.cell
		var along: Vector2 = Vector2(0, 1) if ax == 0 else Vector2(1, 0)
		var flat: Vector2 = (-along * 0.6 + Vector2(along.y, -along.x)).normalized()
		stand_in.position = Vector3(centre.x, 0.9, centre.y)
		await _follow_shot(z, d, Vector3(centre.x, CameraRig.HEAD, centre.y), Vector3(flat.x * cos(0.35), sin(0.35), flat.y * cos(0.35)),
			["zone_%s_follow_hall.png" % z.id])
	RenderingServer.global_shader_parameter_set("occlude_on", 0.0)
	# Phase 32: looking up across the boss room from one end at head height, at its ceiling.
	var rc: Vector2 = d.room_center(d.boss)
	var r: Dictionary = d.rooms[d.boss]
	var long_x: bool = int(r["w"]) >= int(r["h"])
	var from: Vector2 = rc - (Vector2(float(int(r["w"])), 0.0) if long_x else Vector2(0.0, float(int(r["h"])))) * d.cell * 0.42
	stand_in.visible = false
	_camera.position = Vector3(from.x, CameraRig.HEAD, from.y)
	_camera.look_at(Vector3(rc.x, DungeonArch.CEILING * 0.62, rc.y))
	for f: int in range(12):
		await get_tree().process_frame
	await _save("zone_%s_ceiling.png" % z.id)
	stand_in.queue_free()


## The follow camera as the game places it (CameraRig.clear_distance from 7 m, under the ceiling), looking at
## `head`: one shot per name, the first with the fade on and any second with it off.
func _follow_shot(z: ZoneData, d: DungeonGen, head: Vector3, back: Vector3, names: Array[String]) -> void:
	var reach: float = CameraRig.clear_distance(d, head, back, 7.0, DungeonArch.ceiling_low(DungeonArch.settings(z)))
	print("lineup: %s %s camera at %.1f m of 7" % [z.id, names[0].get_basename(), reach])
	_camera.position = head + back * reach
	_camera.look_at(head)
	for k: int in range(names.size()):
		RenderingServer.global_shader_parameter_set("occlude_on", 1.0 if k == 0 else 0.0)
		RenderingServer.global_shader_parameter_set("occlude_eye", _camera.position)
		RenderingServer.global_shader_parameter_set("occlude_at", head)
		for f: int in range(12):
			await get_tree().process_frame
		await _save(names[k])
		if _fps and k == 0 and DisplayServer.get_name() != "headless":
			# Phase 32: what the ceiling costs from where a player sees it, by hiding it and timing again.
			var roof: Array[Node] = get_tree().root.find_children("Ceiling*", "Node3D", true, false)
			for hung: String in ["Stalactites*", "Bosses*", "Corbels*"]:
				roof.append_array(get_tree().root.find_children(hung, "Node3D", true, false))
			var with_roof: float = await _time_frames()
			for n: Node in roof:
				(n as Node3D).visible = false
			var without: float = await _time_frames()
			for n: Node in roof:
				(n as Node3D).visible = true
			print("lineup: %s %s fps %.1f, without the ceiling %.1f" % [z.id, names[0].get_basename(), with_roof, without])


## Frames drawn a second over three seconds of the current view (vsync is off with --fps).
func _time_frames() -> float:
	var drawn: int = Engine.get_frames_drawn()
	var start: int = Time.get_ticks_usec()
	while Time.get_ticks_usec() - start < 3000000:
		await get_tree().process_frame
	return float(Engine.get_frames_drawn() - drawn) * 1000000.0 / float(Time.get_ticks_usec() - start)


## Phase 67: `--beasts`: the animals and our own creatures from the front and one side, at the size of the mob each
## draws at scale 1: at rest, mid-strike, casting and dead. beasts_<state>_<n>.png.
func _beasts() -> void:
	var models: Dictionary = VisualLibrary.data().get("models", {}) as Dictionary
	var ids: Array = models.keys().filter(func(m: Variant) -> bool:
		var file: String = str((models[m] as Dictionary).get("scene", ""))
		return file.contains("/polyfork_animals/") or file.contains("/emberfall_beasts/"))
	ids.sort()
	_camera.fov = 40.0
	for state: String in ["idle", "attack", "cast", "death"]:
		for start: int in range(0, ids.size(), 8):
			if _row != null:
				_row.queue_free()
			_row = Node3D.new()
			add_child(_row)
			var row: Array[CharacterVisual] = []
			for k: int in range(mini(8, ids.size() - start)):
				var cv: CharacterVisual = CharacterVisual.new()
				cv.build(VisualLibrary.mob_look(str(ids[start + k])), 1.0)
				# (its own yaw is step()'s to set, so what it stands on is turned)
				var stand: Node3D = Node3D.new()
				stand.position = Vector3(4.5 - 3.0 * float(k % 4), 0.0, 3.5 * float(k / 4))
				stand.rotation.y = 0.7
				stand.add_child(cv)
				_row.add_child(stand)
				var tag: Label3D = Label3D.new()
				tag.text = str(ids[start + k])
				tag.pixel_size = 0.005
				tag.position = stand.position + Vector3(0.0, 0.05, -1.2)
				tag.no_depth_test = true
				tag.billboard = BaseMaterial3D.BILLBOARD_ENABLED
				_row.add_child(tag)
				row.append(cv)
			_camera.position = Vector3(0.0, 5.5, -11.0)
			_camera.look_at(Vector3(0.0, 0.7, 1.2))
			for cv: CharacterVisual in row:
				await _strike_pose(cv, state)
			if DisplayServer.get_name() == "headless":
				continue
			await RenderingServer.frame_post_draw
			var path: String = _dir.path_join("beasts_%s_%d.png" % [state, start / 8 + 1])
			if get_viewport().get_texture().get_image().save_png(path) != OK:
				_failed += 1
	print("lineup: beasts done, %d picture(s) failed" % _failed)
	get_tree().quit(1 if _failed > 0 else 0)


func _strike_pose(cv: CharacterVisual, state: String) -> void:
	for f: int in range(10):
		cv.step(1.0 / 30.0, 0.0, false, 0.0)
	if state == "attack":
		cv.anim.trigger_attack(1)
	elif state == "cast":
		cv.anim.casting = true
	elif state == "death":
		cv.anim.set_dead(true, false)
	for f: int in range(100 if state == "death" else 11):
		cv.step(1.0 / 30.0, 0.0, false, 0.0)
	await get_tree().process_frame
