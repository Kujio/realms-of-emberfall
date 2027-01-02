## Headless client tests for the model and animation pipeline and the class HUD. Run:
##   godot --headless --path client --script res://tests/test_runner.gd
## (after `godot --headless --path client --import` so the GLB files are imported). Exit code 0 = pass.
extends SceneTree

const AnimState := preload("res://scripts/world/anim_state.gd")
const HeadMesh := preload("res://scripts/world/head_mesh.gd")
const LookChooser := preload("res://scripts/ui/look_chooser.gd")
const BarberUi := preload("res://scripts/ui/barber_ui.gd")
const HallUi := preload("res://scripts/ui/hall_ui.gd")
const LoadingScreen := preload("res://scripts/ui/loading_screen.gd")
const HallView := preload("res://scripts/world/hall_view.gd")
const Crest := preload("res://scripts/ui/crest.gd")
const HomeUi := preload("res://scripts/ui/home_ui.gd")
const RoomView := preload("res://scripts/world/room_view.gd")
const RoomRules := preload("res://scripts/world/room_rules.gd")
const ItemSlot := preload("res://scripts/ui/item_slot.gd")
const ArmorMesh := preload("res://scripts/world/armor_mesh.gd")
const VisualLibrary := preload("res://scripts/world/visual_library.gd")
const CharacterVisual := preload("res://scripts/world/character_visual.gd")
const ModelPreview := preload("res://scripts/ui/model_preview.gd")
const ClassUi := preload("res://scripts/ui/class_ui.gd")
const RemoteEntity := preload("res://scripts/world/remote_entity.gd")
const CompanionUi := preload("res://scripts/ui/companion_ui.gd")
const BoardUi := preload("res://scripts/ui/board_ui.gd")
const ItemDb := preload("res://scripts/ui/item_db.gd")
const ItemUi := preload("res://scripts/ui/item_ui.gd")
const UI := preload("res://scripts/ui/ui.gd")
const ZoneGeom := preload("res://scripts/world/zone_geom.gd")
const DungeonGen := preload("res://scripts/world/dungeon_gen.gd")
const DungeonArch := preload("res://scripts/world/dungeon_architecture.gd")
const ZoneData := preload("res://scripts/world/zone_data.gd")
const MountTackLib := preload("res://scripts/world/mount_tack.gd")
const CampStock := preload("res://scripts/world/camp_stock.gd")
const RailManners := preload("res://scripts/world/rail_manners.gd")
const Surfaces := preload("res://scripts/world/surfaces.gd")
const ZoneBuilder := preload("res://scripts/world/zone_builder.gd")
const CameraRig := preload("res://scripts/world/camera_rig.gd")
const KeybindsLib := preload("res://scripts/keybinds.gd")
const Probe := preload("res://scripts/net/server_probe.gd")
const AudioLib := preload("res://scripts/audio.gd")
const WeatherFxLib := preload("res://scripts/world/weather_fx.gd")
const SkyCycleLib := preload("res://scripts/world/sky_cycle.gd")
const EnvironmentArtLib := preload("res://scripts/world/environment_art.gd")
const UiLib := preload("res://scripts/ui/ui.gd")
const PacketCrypto := preload("res://scripts/net/packet_crypto.gd")
const NetClient := preload("res://scripts/net/net_client.gd")
const SecureLoginLib := preload("res://scripts/net/secure_login.gd")
const ProtoLib := preload("res://scripts/net/protocol.gd")
const CraftUi := preload("res://scripts/ui/craft_ui.gd")
const TargetReticle := preload("res://scripts/world/target_reticle.gd")
const IconsLib := preload("res://scripts/ui/icons.gd")
const SpeechBubbles := preload("res://scripts/ui/speech_bubbles.gd")

var _checks: int = 0
var _failures: Array[String] = []
var _section: String = ""


func _initialize() -> void:
	_run.call_deferred()


func _run() -> void:
	root.get_node("Settings").set("run_only", true)
	_test_anim_state_locomotion()
	_test_anim_state_priorities()
	_test_anim_state_fallbacks()
	_test_speed_matching()
	_test_player_look()
	await _test_model_loads_and_animates()
	await _test_quadruped_fallbacks()
	await _test_missing_model_uses_placeholder()
	await _test_model_swap_is_data_only()
	await _test_third_party_models()
	await _test_animal_models()
	await _test_bestiary()
	await _test_effects()
	await _test_spell_visuals()
	await _test_fx_sprites()
	_test_icons_and_theme()
	_test_composed_icons()
	await _test_credits()
	await _test_facing()
	await _test_preview()
	_test_looks()
	await _test_chosen_heads()
	await _test_look_windows()
	_test_every_race_has_a_look()
	await _test_class_ui()
	await _test_companion_ui()
	await _test_entity_flags2()
	_test_item_db()
	await _test_item_ui()
	await _test_guild_bank()
	_test_equipment_visuals()
	_test_world_geometry()
	_test_zone_data()
	_test_surfaces()
	_test_dungeon_architecture()
	_test_dungeon_kits()
	_test_dungeon_rooms()
	_test_dungeon_camera_and_light()
	_test_dungeon_ceilings()
	_test_routes()
	_test_roads_speed()
	_test_rail_manners()
	_test_wielded()
	await _test_carried_finds()
	await _test_one_handed()
	await _test_trade_poses()
	await _test_mornings()
	await _test_ridden_manners()
	_test_camp_stock()
	await _test_supper()
	await _test_sky_and_weather()
	await _test_world_ui()
	await _test_world_map()
	await _test_quest_guide()
	await _test_first_hour()
	await _test_strike_marks()
	await _test_fight_stages()
	await _test_titles()
	await _test_deeds()
	await _test_craft_ui()
	await _test_reticle_and_tags()
	_test_ranged_and_work()
	_test_certificate_pinning()
	await _test_chat_window()
	await _test_speech_bubbles()
	await _test_social_ui()
	await _test_board_ui()
	await _test_events()
	await _test_delves()
	await _test_halls()
	_test_homes()
	_test_keybinds()
	_test_server_probe()
	_test_sound_events()
	_test_disconnect_text()
	_test_server_address()
	_test_packet_crypto()
	_test_net_client_sealing()
	await _test_hud_art()
	await _test_ui_art()
	VisualLibrary.override_data(null)
	print("client tests: %d checks, %d failed" % [_checks, _failures.size()])
	for f: String in _failures:
		printerr("  FAIL " + f)
	quit(0 if _failures.is_empty() else 1)


func section(name: String) -> void:
	_section = name


func check(cond: bool, what: String) -> void:
	_checks += 1
	if not cond:
		_failures.append("%s: %s" % [_section, what])


func near(a: float, b: float, eps: float = 0.01) -> bool:
	return absf(a - b) <= eps


func _full_machine() -> AnimState:
	var a: AnimState = AnimState.new()
	for s: String in ["idle", "combat_idle", "walk", "run", "attack1", "attack2", "cast", "hit", "death", "sit"]:
		a.available[s] = true
	return a


# ------------------------------------------------------------------------------ AnimState

func _test_anim_state_locomotion() -> void:
	section("locomotion")
	var a: AnimState = _full_machine()
	check(a.update(0.05) == "idle", "starts idle")
	a.speed = 0.3
	check(a.update(0.05) == "idle", "0.3 m/s is still idle (hysteresis)")
	a.speed = 1.5
	check(a.update(0.05) == "walk", "1.5 m/s walks")
	a.speed = 0.25
	check(a.update(0.05) == "walk", "0.25 m/s keeps walking once moving")
	a.speed = 6.0
	check(a.update(0.05) == "run", "6 m/s runs")
	a.speed = 3.1
	check(a.update(0.05) == "run", "just under the threshold keeps running")
	a.speed = 2.0
	check(a.update(0.05) == "walk", "slowing down walks again")
	a.backward = true
	check(a.update(0.05) == "walk_back", "moving backwards asks for walk_back")
	check(a.resolve("walk_back") == "walk", "walk_back falls back to walk")
	a.backward = false
	a.speed = 0.0
	a.in_combat = true
	check(a.update(0.05) == "combat_idle", "standing in combat uses combat_idle")


func _test_anim_state_priorities() -> void:
	section("priorities")
	var a: AnimState = _full_machine()
	check(a.trigger_attack(), "an attack starts")
	check(a.update(0.05) == "attack1", "first swing is attack1")
	check(not a.trigger_attack(), "a double attack in the same tick does not restart the swing")
	check(not a.trigger_hit(), "a hit never interrupts a swing")
	a.update(0.7)
	check(a.update(0.05) == "idle", "the swing ends")
	check(a.trigger_attack(), "second swing")
	check(a.update(0.05) == "attack2", "swings alternate")
	a.update(1.0)
	a.speed = 5.0
	a.update(0.05)
	check(not a.trigger_hit(), "no flinch while running")
	a.speed = 0.0
	a.update(0.05)
	check(a.trigger_hit(), "a flinch while standing")
	check(a.update(0.05) == "hit", "hit plays")
	a.update(1.0)
	a.casting = true
	check(a.update(0.05) == "cast", "casting loops cast")
	check(not a.trigger_hit(), "no flinch while casting")
	a.casting = false
	a.sitting = true
	check(a.update(0.05) == "sit", "sitting")
	check(not a.trigger_attack(), "no swings while sitting")
	a.sitting = false
	a.stunned = true
	check(not a.trigger_attack(), "no swings while stunned")
	check(a.update(0.05) == "idle", "stunned stands still")
	a.stunned = false
	a.update(1.0)
	check(a.trigger_attack(), "a swing")
	a.update(0.05)
	a.stunned = true
	check(a.update(0.05) == "idle", "a stun cuts the swing short")
	a.stunned = false
	a.set_dead(true, false)
	check(a.update(0.05) == "death", "death wins over everything")
	check(not a.death_is_instant(), "dying in front of us animates")
	var b: AnimState = _full_machine()
	b.set_dead(true, true)
	check(b.death_is_instant(), "already dead when we arrived: show the final pose")
	b.set_dead(false, false)
	check(b.update(0.05) == "idle", "revived")


func _test_anim_state_fallbacks() -> void:
	section("fallbacks")
	var a: AnimState = AnimState.new()
	check(a.resolve("run") == "", "no clips at all resolves to nothing (placeholder motion)")
	a.available = {"idle": true, "walk": true, "attack1": true}
	check(a.resolve("run") == "walk", "run falls back to walk")
	check(a.resolve("attack2") == "attack1", "attack2 falls back to attack1")
	check(a.resolve("combat_idle") == "idle", "combat_idle falls back to idle")
	check(a.resolve("cast") == "idle", "cast falls back to idle")
	check(a.resolve("hit") == "", "a missing hit reaction is skipped")
	check(a.resolve("death") == "", "a missing death is procedural")
	a.available = {"idle": true, "run": true}
	check(a.resolve("walk") == "run", "walk falls back to run")
	# Phase 67: a beast's release is a strike, but not on top of the bite whose venom it is.
	a.available = {"idle": true, "attack1": true, "cast": true, "release": true}
	a.trigger_attack(1)
	check(not a.trigger_cast_release() and a.oneshot() == "attack1", "venom from a bite leaves the bite as it is")
	a.update(1.0)
	check(a.trigger_cast_release() and a.oneshot() == "release", "a spell of its own goes off with a strike")
	a.available.erase("release")
	a.update(1.0)
	check(a.trigger_cast_release() and a.oneshot() == "cast", "one without throws out a hand")


func _test_speed_matching() -> void:
	section("speed matching")
	var a: AnimState = _full_machine()
	a.speed = 7.0
	check(near(a.speed_scale("run", 5.2, 1.0), 7.0 / 5.2), "run plays faster at 7 m/s")
	check(near(a.speed_scale("run", 5.2, 2.0), 7.0 / 10.4), "a model twice the size strides twice as far")
	a.speed = 1.0
	check(near(a.speed_scale("run", 5.2, 1.0), 0.4), "clamped at 0.4x")
	check(near(a.speed_scale("idle", 5.2, 1.0), 1.0), "idle is not speed matched")
	a.backward = true
	a.speed = 1.7
	check(a.speed_scale("walk", 1.7, 1.0) < 0.0, "walking backwards plays walk in reverse")
	check(a.speed_scale("walk_back", 1.7, 1.0) > 0.0, "a real walk_back clip plays forwards")


# ------------------------------------------------------------------------------ looks

func _test_player_look() -> void:
	section("player look")
	VisualLibrary.override_data(null)
	# Outfit models (Phase 9): with nothing worn, the class's armour type picks the outfit.
	var l: Dictionary = VisualLibrary.player_look("highlander", 1, "warrior")
	check(str((l["model"] as Dictionary).get("id")) == "folk_human_man_plate", "a highlander warrior wears the plate outfit")
	check(not (l["tints"] as Dictionary).has("Cloth") and not (l["parts"] as Dictionary).has("shoulders"), "outfit models skip class tints and parts")
	check(str((l["held"]["main_hand"] as Dictionary).get("id")) == "sword_basic", "warriors hold a sword")
	check(str((l["held"]["off_hand"] as Dictionary).get("id")) == "shield_round", "and a shield")
	var wiz: Dictionary = VisualLibrary.player_look("highlander", 1, "wizard")
	check(str((wiz["model"] as Dictionary).get("id")) == "polyfork_human_priest", "a wizard wears the cloth outfit")
	var none: Dictionary = {"main_hand": "", "off_hand": "", "ranged": "", "chest": "", "head": ""}
	var robed: Dictionary = none.duplicate()
	robed["chest"] = "cloth_t1_chest"
	var ml: Dictionary = VisualLibrary.player_look("highlander", 1, "warrior", {"main_hand": "", "off_hand": "", "ranged": "", "chest": "chain_t1_chest", "head": ""})
	check(str((ml["model"] as Dictionary).get("id")) == "polyfork_human_warrior" and str(ml["parts"].get("held")) == "", "the chain outfit's own weapons are hidden")
	var rl: Dictionary = VisualLibrary.player_look("highlander", 1, "warrior", robed)
	check(str((rl["model"] as Dictionary).get("id")) == "polyfork_human_priest", "a worn cloth chest piece puts on the cloth outfit")
	check(not rl.has("outfit_tint"), "first-tier armour is untinted")
	var steel: Dictionary = none.duplicate()
	steel["chest"] = "plate_t5_chest"
	var sl: Dictionary = VisualLibrary.player_look("highlander", 1, "warrior", steel)
	check(sl.get("outfit_tint") is Color, "higher-tier armour tints the outfit")
	var helmed: Dictionary = none.duplicate()
	helmed["head"] = "plate_t1_head"
	var hl: Dictionary = VisualLibrary.player_look("highlander", 0, "warrior", helmed)
	check(str(hl["parts"].get("helm")) == "", "the model's own helmet stays hidden under a worn one (Phase 72)")
	check(hl.get("worn") == {"head": {"piece": "plate_head_1", "look": "plate_1"}}, "a worn helm is drawn as a piece of its own")
	_test_worn_armor(none)
	check(str(VisualLibrary.player_look("highlander", 0, "warrior", none)["parts"].get("helm")) == "", "bare-headed, no helmet")
	check(str(VisualLibrary.player_look("highlander", 0, "warrior")["parts"].get("helm")) == "", "previews show the face")
	var v: Dictionary = VisualLibrary.player_look("vaelith", 0, "wizard")
	check(str((v["model"] as Dictionary).get("id")) == "polyfork_elf_mage", "vaelith female wizard")
	var d: Dictionary = VisualLibrary.player_look("deepkin", 1, "cleric")
	check(float((d["model"] as Dictionary).get("nameplate_height")) < 1.8, "deepkin are short")
	var dusk: Dictionary = VisualLibrary.player_look("duskborn", 1, "necromancer")
	check(str((dusk["model"] as Dictionary).get("id")).begins_with("folk_duskborn_man"), "duskborn have a body of their own")
	# The class-styled path (models dressed by class tints and parts) still works for such models.
	VisualLibrary.override_data(_classic_data())
	var c: Dictionary = VisualLibrary.player_look("highlander", 1, "warrior")
	check(str((c["model"] as Dictionary).get("id")) == "humanoid_male", "a class-styled model")
	check((c["tints"] as Dictionary).has("Skin"), "race tints the skin")
	check((c["tints"]["Cloth"] as Color).is_equal_approx(Color.html("#7a2a20")), "class tints the cloth")
	check(str(c["parts"].get("beard")) == "Beard", "race part: beard")
	check(str(c["parts"].get("shoulders")) == "Pauldrons", "class part: pauldrons")
	VisualLibrary.override_data(null)
	var u: Dictionary = VisualLibrary.player_look("no_such_race", 0, "no_such_class")
	check(str((u["model"] as Dictionary).get("id")) == "humanoid", "unknown race falls back to the generic humanoid")
	check(str((VisualLibrary.mob_look("not_a_model")["model"] as Dictionary).get("scene")) == "", "unknown model id is a placeholder")


## The bundled data with the highlander male drawn by the class-styled humanoid model (as before Phase 9).
## Phase 72, 73: a full set of armour, on every body a player can have.
func _test_worn_armor(none: Dictionary) -> void:
	var gear: Dictionary = none.duplicate()
	for slot: String in ArmorMesh.SLOTS:
		gear[slot] = "chain_t5_%s" % slot.trim_suffix("1").trim_suffix("2") if slot != "back" else "martial_back_t5"
	var worn: Dictionary = VisualLibrary.player_look("highlander", 1, "warrior", gear)["worn"]
	check(worn.size() == 11 and worn["feet"] == {"piece": "chain_feet_3", "look": "chain_5"}, "eleven pieces show, in the shapes and colours of their tier")
	check(worn["wrist1"] == {"piece": "chain_wrist_3", "look": "chain_5"} and worn["back"] == {"piece": "cloak_back_3", "look": "cloth_5"}, "bracers and a cloak among them")
	check(VisualLibrary.worn_armor({"back": "bounty_snowlight_shawl"}) == {"back": {"piece": "shawl_back_1", "look": "cloth_2"}}, "a shawl is cut as a shawl")
	check((VisualLibrary.player_look("highlander", 1, "warrior", none)["worn"] as Dictionary).is_empty(), "nothing worn, nothing drawn")
	check(not VisualLibrary.player_look("highlander", 1, "warrior").has("worn"), "nor where the gear is not known")
	var odd: Dictionary = none.duplicate()
	odd["head"] = "no_such_item"
	odd["feet"] = "longsword_t3"
	check(VisualLibrary.worn_armor(odd).is_empty(), "an unknown item, or one that is no armour, draws nothing")
	odd["head"] = ""
	odd["waist"] = "muster_marshals_belt"
	check(VisualLibrary.worn_armor(odd) == {"waist": {"piece": "plate_waist_3", "look": "plate_5"}}, "a reward anyone may wear has a look of its own")
	var looks: Dictionary = VisualLibrary.armor_looks()
	check(looks.size() == 32, "four kinds of armour in eight tiers")
	var missing: Array[String] = []
	for item_id: Variant in VisualLibrary.data().get("armor_of", {}) as Dictionary:
		var of: Dictionary = (VisualLibrary.data()["armor_of"] as Dictionary)[item_id]
		if not ArmorMesh.has_piece(str(of["piece"])) or not looks.has(str(of["look"])):
			missing.append(str(item_id))
	check(missing.is_empty(), "every piece of armour has shapes and colours %s" % [missing])
	var bodies: Dictionary = {}
	for race: Dictionary in (VisualLibrary.data().get("races", {}) as Dictionary).values():
		for g: String in ["female", "male"]:
			for spec: Variant in [race.get(g)] + ((race.get(g, {}) as Dictionary).get("outfits", {}) as Dictionary).values():
				if spec is Dictionary and (spec as Dictionary).has("model"):
					bodies[str((spec as Dictionary)["model"])] = true
	check(bodies.size() >= 57, "the bodies players can have were found (%d)" % bodies.size())
	_test_peoples()
	var bare: Array[String] = []
	var loose: Array[String] = []
	var unbound: Array[String] = []
	var most: int = 0
	for id: String in bodies:
		var l: Dictionary = VisualLibrary.mob_look(id)
		l["worn"] = worn
		var cv: CharacterVisual = _add(l)
		var mi: MeshInstance3D = cv.model_instance().find_child("WornArmor", true, false) as MeshInstance3D if cv.model_instance() != null else null
		if mi == null or mi.mesh == null or mi.mesh.get_surface_count() != 1:
			bare.append(id)
		else:
			var box: AABB = mi.mesh.get_aabb()
			var body: MeshInstance3D = cv.model_instance().find_child("body", true, false) as MeshInstance3D
			var tall: float = body.mesh.get_aabb().end.y if body != null else box.end.y
			if box.position.y < -0.1 * tall or box.end.y > 1.5 * tall or box.size.x > 1.6 * tall:
				loose.append("%s %s" % [id, box])
			var arrays: Array = mi.mesh.surface_get_arrays(0)
			var bones: PackedInt32Array = arrays[Mesh.ARRAY_BONES]
			var share: PackedFloat32Array = arrays[Mesh.ARRAY_WEIGHTS]
			for i: int in range(share.size() / 4):  # (each corner follows bones that are there, by shares that add up)
				if absf(share[i * 4] + share[i * 4 + 1] + share[i * 4 + 2] + share[i * 4 + 3] - 1.0) > 0.01 or \
						maxi(maxi(bones[i * 4], bones[i * 4 + 1]), maxi(bones[i * 4 + 2], bones[i * 4 + 3])) >= mi.skin.get_bind_count():
					unbound.append(id)
					break
			most = maxi(most, mi.mesh.surface_get_array_len(0) / 3)
		cv.queue_free()
	# A glove moves as the hand in it does: each of its corners has the weights the fit gives that very point.
	var fit: Dictionary = (JSON.parse_string(FileAccess.get_file_as_string(ArmorMesh.FIT_PATH)) as Dictionary)["bodies"]["polyfork_human_warrior"]["glove"]
	var pos: PackedFloat32Array = Marshalls.base64_to_raw(str(fit["pos"])).to_float32_array()
	var wts: PackedFloat32Array = Marshalls.base64_to_raw(str(fit["weights"])).to_float32_array()
	var weights_at: Dictionary = {}
	for i: int in range(pos.size() / 3):
		var at: Vector3 = Vector3(pos[i * 3], pos[i * 3 + 1], pos[i * 3 + 2])
		if not weights_at.has(at):
			weights_at[at] = []
		(weights_at[at] as Array).append(wts.slice(i * 4, i * 4 + 4))
	var glove: Dictionary = ArmorMesh._part("polyfork_human_warrior", "hands", "cloth_hands_1", "cloth_1", looks)
	var corners: PackedVector3Array = glove["v"]
	var given: PackedFloat32Array = glove["w"]
	var wrong: int = 0
	var skin_corners: int = Marshalls.base64_to_raw(str(fit["tri"])).size() / 4
	for i: int in range(skin_corners):
		if not (weights_at.get(corners[i], []) as Array).has(given.slice(i * 4, i * 4 + 4)):
			wrong += 1
	check(ArmorMesh.material(looks).vertex_color_is_srgb and ArmorMesh._paint(looks["plate_7"], 0)["colours"][0] == Color.html(str(looks["plate_7"]["main"][0])),
		"armour is drawn in the colours its palette gives")
	check(skin_corners > 0 and wrong == 0, "a glove's corners keep the weights of the hand (%d of %d wrong)" % [wrong, skin_corners])
	check(bare.is_empty(), "every body wears a full set as one mesh with one material %s" % [bare])
	check(loose.is_empty(), "and it stays about the body %s" % [loose])
	check(unbound.is_empty(), "every corner of it moves with the body's bones %s" % [unbound])
	for slot: String in ["wrist1", "wrist2"]:
		var arm: PackedVector3Array = ArmorMesh._part("polyfork_human_warrior", slot, "plate_wrist_3", "plate_5", looks)["v"]
		var astray: int = 0
		for p: Vector3 in arm:
			astray += 1 if p.x * (1.0 if slot == "wrist1" else -1.0) < 0.1 else 0
		check(arm.size() > 0 and astray == 0, "%s is on its own arm alone (%d astray)" % [slot, astray])
	check(most > 500 and most < 16000, "a set is a sane number of triangles (%d)" % most)
	# From afar it is drawn without its smallest parts, and close by with them again.
	var l: Dictionary = VisualLibrary.mob_look("polyfork_human_warrior")
	l["worn"] = worn
	var one: CharacterVisual = _add(l)
	var mi: MeshInstance3D = one.model_instance().find_child("WornArmor", true, false) as MeshInstance3D
	var near_mesh: Mesh = mi.mesh
	ArmorMesh._built_in = -1  # (as in a new frame)
	one.set_distance(20.0)
	check(mi.mesh != near_mesh and mi.mesh.surface_get_array_len(0) < near_mesh.surface_get_array_len(0) * 0.8 and mi.mesh.surface_get_array_len(0) > 3000,
		"far off, armour is drawn without rims and studs (%d of %d)" % [mi.mesh.surface_get_array_len(0) / 3, near_mesh.surface_get_array_len(0) / 3])
	check(mi.cast_shadow == GeometryInstance3D.SHADOW_CASTING_SETTING_OFF, "and casts no shadow of its own")
	one.set_distance(4.0)
	check(mi.mesh == near_mesh and mi.cast_shadow == GeometryInstance3D.SHADOW_CASTING_SETTING_ON, "close by it is whole again")
	var others: Dictionary = worn.duplicate(true)
	others.erase("back")
	ArmorMesh._built_in = -1
	check(ArmorMesh.mesh_for("polyfork_human_warrior", others, looks, true) != null and ArmorMesh.mesh_for("polyfork_human_knight", others, looks, true) == null,
		"no more than one such mesh is built in a frame")
	one.queue_free()
	_test_cloak(worn)


## Phase 74: no people borrows another's body, and the bodies made here (tools/gen_folk.py) move as the others do.
func _test_peoples() -> void:
	var owner: Dictionary = {}
	var shared: Array[String] = []
	var broken: Array[String] = []
	for race: String in (VisualLibrary.data().get("races", {}) as Dictionary):
		var by_gender: Dictionary = (VisualLibrary.data()["races"] as Dictionary)[race]
		for g: String in ["female", "male"]:
			var kinds: Dictionary = (by_gender[g] as Dictionary).get("outfits", {})
			check(kinds.size() == 4, "%s %s have an outfit for each kind of armour" % [race, g])
			for kind: String in kinds:
				var id: String = str((kinds[kind] as Dictionary)["model"])
				var who: String = "%s %s" % [race, g]
				if str(owner.get(id, who)) != who:
					shared.append("%s: %s and %s" % [id, owner[id], who])
				owner[id] = who
	for id: String in owner:
		if not id.begins_with("folk_"):
			continue
		var cv: CharacterVisual = _add(VisualLibrary.mob_look(id))
		var sk: Skeleton3D = cv.get("_skeleton") as Skeleton3D
		if sk == null or sk.get_bone_count() != 22:
			broken.append("%s: no skeleton" % id)
			continue
		var feet: Array[float] = []
		for f: int in range(40):
			cv.step(1.0 / 30.0, 5.0, false, 0.0)
			feet.append(sk.get_bone_global_pose(sk.find_bone("LeftFoot")).origin.z)
		var tall: float = sk.get_bone_global_rest(sk.find_bone("Head")).origin.y
		if feet.max() - feet.min() < 0.25 * tall:
			broken.append("%s does not run (%.2f)" % [id, feet.max() - feet.min()])
		cv.queue_free()
	check(shared.is_empty(), "no two peoples share a body %s" % [shared])
	check(broken.is_empty(), "every body made here runs %s" % [broken])


## Phase 73: a cloak hangs behind its wearer, clear of the legs and off the ground, whatever they do.
func _test_cloak(worn: Dictionary) -> void:
	for id: String in ["polyfork_human_warrior", "polyfork_halfling_monk", "polyfork_orc_berserker"]:
		var l: Dictionary = VisualLibrary.mob_look(id)
		l["worn"] = worn
		var cv: CharacterVisual = _add(l)
		var sk: Skeleton3D = cv.get("_skeleton") as Skeleton3D
		var b: int = sk.find_bone("cloak_2")
		check(b >= 0 and sk.get_bone_parent(b) == sk.find_bone("cloak_1"), "%s has the bones a cloak hangs from" % id)
		var long: float = sk.get_bone_global_rest(b).origin.y
		var still: float = _hem(sk, b, long).z
		check(still < 0.0, "it hangs behind")
		var through: int = 0
		var far: float = 0.0
		for f: int in range(90):
			cv.step(1.0 / 30.0, 6.0, false, 0.0)
			var knee: Vector3 = sk.get_bone_global_pose(b).origin
			var hem: Vector3 = _hem(sk, b, long)
			far = minf(far, hem.z)
			for foot: String in ["LeftFoot", "RightFoot"]:
				var q: Vector3 = sk.get_bone_global_pose(sk.find_bone(foot)).origin
				if f > 15 and q.y > hem.y and q.y < knee.y and q.z < lerpf(hem.z, knee.z, (q.y - hem.y) / (knee.y - hem.y)):
					through += 1
		check(through == 0, "no foot of a runner goes through it (%d)" % through)
		check(far < still - 0.15 * long, "it streams behind a runner (%.2f, %.2f)" % [far, still])
		cv.anim.sitting = true
		for f: int in range(90):
			cv.step(1.0 / 30.0, 0.0, false, 0.0)
		check(_hem(sk, b, long).y > -0.08 * long, "it does not hang through the ground of who sits (%.2f)" % _hem(sk, b, long).y)
		cv.anim.set_dead(true, true)
		for f: int in range(90):
			cv.step(1.0 / 30.0, 0.0, false, 0.0)
		check(absf(_hem(sk, b, long).y) < 0.35 * long, "it lies along the ground under the dead (%.2f)" % _hem(sk, b, long).y)
		cv.queue_free()


func _hem(sk: Skeleton3D, bone: int, long: float) -> Vector3:
	return sk.get_bone_global_pose(bone) * Vector3(0.0, -long, 0.0)


func _classic_data() -> Dictionary:
	var data: Dictionary = (VisualLibrary.data() as Dictionary).duplicate(true)
	(data["races"]["highlander"] as Dictionary)["male"] = {"model": "humanoid_male", "scale": 1.0,
		"tints": {"Skin": "#dcae88", "Hair": "#5a3820"}, "parts": {"hair": "HairShort", "beard": "Beard"}}
	return data


func _add(look: Dictionary, scale: float = 1.0) -> CharacterVisual:
	var cv: CharacterVisual = CharacterVisual.new()
	cv.build(look, scale)
	root.add_child(cv)
	return cv


func _test_model_loads_and_animates() -> void:
	section("outfit model")
	VisualLibrary.override_data(null)
	var mail: Dictionary = {"main_hand": "longsword_t1", "off_hand": "", "ranged": "", "chest": "chain_t1_chest", "head": ""}
	var pf: CharacterVisual = _add(VisualLibrary.player_look("highlander", 1, "warrior", mail))
	await process_frame
	check(not pf.is_placeholder and pf.skeleton() != null, "the outfit GLB loads with a skeleton")
	for s: String in ["idle", "combat_idle", "walk", "run", "attack1", "attack2", "cast", "hit", "death", "sit"]:
		check(pf.has_clip_for(s), "outfit clip mapped for " + s)
	var pba: BoneAttachment3D = pf.attached.get("main_hand") as BoneAttachment3D
	check(pba != null and pba.bone_name == "RightHand", "the sword follows the right hand")
	var pinst: Node3D = pf.model_instance()
	var own_sword: Node3D = pinst.find_child("arming-sword-body", true, false) as Node3D if pinst != null else null
	var body_mesh: Node3D = pinst.find_child("body", true, false) as Node3D if pinst != null else null
	check(own_sword != null and not own_sword.visible, "the model's own sword is hidden")
	check(body_mesh != null and body_mesh.visible, "the body is shown")
	var vc: bool = false
	for n: Node in pinst.find_children("*", "MeshInstance3D", true, false):
		var o: BaseMaterial3D = (n as MeshInstance3D).get_surface_override_material(0) as BaseMaterial3D
		vc = vc or (o != null and o.vertex_color_use_as_albedo)
	check(vc, "vertex colours are its albedo")
	pf.queue_free()
	var plate: Dictionary = {"main_hand": "", "off_hand": "", "ranged": "", "chest": "chain_t5_chest", "head": ""}
	var tinted_pf: CharacterVisual = _add(VisualLibrary.player_look("highlander", 1, "warrior", plate))
	await process_frame
	var tl: Color = tinted_pf.look["outfit_tint"]
	var garment: MeshInstance3D = tinted_pf.model_instance().find_child("garment-tunic", true, false) as MeshInstance3D
	var hair: MeshInstance3D = tinted_pf.model_instance().find_child("garment-hair", true, false) as MeshInstance3D
	check(garment != null and hair != null, "the outfit has a tunic and hair to tint")
	var gm: BaseMaterial3D = garment.get_surface_override_material(0) as BaseMaterial3D if garment != null else null
	var hm: BaseMaterial3D = hair.get_surface_override_material(0) as BaseMaterial3D if hair != null else null
	check(gm != null and gm.albedo_color.is_equal_approx(tl), "the tier tint colours the garments")
	check(hm != null and not hm.albedo_color.is_equal_approx(tl), "but not the hair")
	tinted_pf.queue_free()
	section("humanoid model")
	VisualLibrary.override_data(_classic_data())
	var cv: CharacterVisual = _add(VisualLibrary.player_look("highlander", 1, "warrior"))
	await process_frame
	check(not cv.is_placeholder, "the GLB loads")
	check(cv.skeleton() != null, "it has a skeleton")
	for s: String in ["idle", "combat_idle", "walk", "run", "attack1", "attack2", "cast", "hit", "death", "sit"]:
		check(cv.has_clip_for(s), "clip mapped for " + s)
	check(cv.attached.has("main_hand") and cv.attached.has("off_hand"), "sword and shield attached")
	var ba: BoneAttachment3D = cv.attached.get("main_hand") as BoneAttachment3D
	check(ba != null and ba.bone_name == "hand_R", "the sword follows the right hand bone")
	check(ba != null and ba.get_parent() == cv.skeleton(), "attachments live under the skeleton")
	var inst: Node3D = cv.model_instance()
	check((inst.find_child("Beard", true, false) as Node3D).visible, "beard shown")
	check(not (inst.find_child("HairLong", true, false) as Node3D).visible, "other hair hidden")
	check(not (inst.find_child("WizardHat", true, false) as Node3D).visible, "wizard hat hidden on a warrior")
	check((inst.find_child("Pauldrons", true, false) as Node3D).visible, "warrior pauldrons shown")
	var tinted: bool = false
	for n: Node in inst.find_children("*", "MeshInstance3D", true, false):
		var mi: MeshInstance3D = n as MeshInstance3D
		for i: int in range(mi.mesh.get_surface_count()):
			var m: Material = mi.mesh.surface_get_material(i)
			if m != null and m.resource_name == "Cloth":
				var o: BaseMaterial3D = mi.get_surface_override_material(i) as BaseMaterial3D
				tinted = o != null and o.albedo_color.is_equal_approx(Color.html("#7a2a20"))
	check(tinted, "the Cloth material carries the class tint")
	var player: AnimationPlayer = cv.model_instance().find_children("*", "AnimationPlayer", true, false)[0] as AnimationPlayer
	cv.step(0.05, 0.0, false, 0.0)
	check(player.current_animation == "Idle", "standing plays Idle (got %s)" % player.current_animation)
	for i: int in range(12):
		cv.step(0.05, 6.0, false, 0.0)
	check(player.current_animation == "Run", "6 m/s plays Run (got %s)" % player.current_animation)
	check(near(player.speed_scale, 6.0 / 3.6, 0.05), "Run speed matched to 6 m/s (got %.2f)" % player.speed_scale)
	for i: int in range(12):
		cv.step(0.05, 0.0, false, 0.0)
	cv.anim.trigger_attack(1)
	cv.step(0.05, 0.0, false, 0.0)
	check(player.current_animation == "Attack1", "a swing plays Attack1 (got %s)" % player.current_animation)
	cv.step(0.3, 0.0, false, 0.0)
	player.advance(0.3)
	check(player.current_animation == "Attack1" and player.current_animation_position > 0.1, "the first swing is under way")
	check(cv.anim.trigger_attack(1), "a second swing is accepted")
	cv.step(0.0, 0.0, false, 0.0)
	check(player.current_animation_position < 0.1, "a second swing of the same clip starts from the top")
	cv.anim.casting = true
	cv.step(1.0, 0.0, false, 0.0)
	cv.step(0.05, 0.0, false, 0.0)
	check(player.current_animation == "Cast", "casting plays Cast (got %s)" % player.current_animation)
	cv.anim.casting = false
	cv.anim.sitting = true
	cv.step(0.05, 0.0, false, 0.0)
	check(player.current_animation == "Sit", "sitting plays Sit")
	cv.anim.sitting = false
	cv.anim.set_dead(true, false)
	cv.step(0.05, 0.0, false, 0.0)
	check(player.current_animation == "Death", "dying plays Death")
	check(player.get_animation("Death").loop_mode == Animation.LOOP_NONE, "death does not loop")
	check(player.get_animation("Run").loop_mode == Animation.LOOP_LINEAR, "run loops")
	cv.queue_free()
	VisualLibrary.override_data(null)


func _test_quadruped_fallbacks() -> void:
	section("quadruped")
	var cv: CharacterVisual = _add(VisualLibrary.mob_look("wolf"), 1.0)
	await process_frame
	check(not cv.is_placeholder, "wolf loads the quadruped GLB")
	var player: AnimationPlayer = cv.model_instance().find_children("*", "AnimationPlayer", true, false)[0] as AnimationPlayer
	cv.anim.casting = true
	cv.step(0.05, 0.0, false, 0.0)
	check(player.current_animation == "Idle", "a beast without a cast clip idles (got %s)" % player.current_animation)
	cv.anim.casting = false
	cv.anim.trigger_attack(2)
	cv.step(0.05, 0.0, false, 0.0)
	check(player.current_animation == "Attack", "attack2 falls back to the only attack (got %s)" % player.current_animation)
	cv.anim.sitting = true
	for i: int in range(20):
		cv.step(0.05, 0.0, false, 0.0)
	check(cv.get_node("Body").scale.y < 1.3 * 0.8, "no sit clip: the body squats procedurally")
	check(not (cv.model_instance().find_child("Tusks", true, false) as Node3D).visible, "wolves have no tusks")
	var boar: CharacterVisual = _add(VisualLibrary.mob_look("boar"), 1.0)
	check((boar.model_instance().find_child("Tusks", true, false) as Node3D).visible, "boars do (same mesh, other parts)")
	cv.queue_free()
	boar.queue_free()


func _test_missing_model_uses_placeholder() -> void:
	section("missing model")
	VisualLibrary.override_data(null)
	var data: Dictionary = (VisualLibrary.data() as Dictionary).duplicate(true)
	(data["models"]["folk_human_man_plate"] as Dictionary)["scene"] = "res://assets/models/missing/nope.glb"
	VisualLibrary.override_data(data)
	var cv: CharacterVisual = _add(VisualLibrary.player_look("highlander", 1, "warrior"))
	await process_frame
	check(cv.is_placeholder, "a missing GLB falls back to the placeholder")
	check(cv.attached.has("main_hand"), "the placeholder still holds the sword")
	for i: int in range(10):
		cv.step(0.05, 6.0, false, 0.0)
	check(cv.playing == "run", "placeholders still run the state machine")
	cv.anim.set_dead(true, false)
	for i: int in range(30):
		cv.step(0.05, 0.0, false, 0.0)
	check(cv.get_node("Body").rotation.x < -1.4, "a dead placeholder lies down")
	cv.queue_free()
	VisualLibrary.override_data(null)


func _test_model_swap_is_data_only() -> void:
	section("swap by data")
	var data: Dictionary = (VisualLibrary.data() as Dictionary).duplicate(true)
	(data["races"]["highlander"] as Dictionary)["female"] = {"model": "wolf"}
	VisualLibrary.override_data(data)
	var cv: CharacterVisual = _add(VisualLibrary.player_look("highlander", 0, "monk"))
	await process_frame
	check(str(cv.model_def.get("id")) == "wolf", "a JSON edit swaps the model")
	check(not cv.is_placeholder and cv.has_clip_for("run"), "and it animates with its own map")
	cv.queue_free()
	VisualLibrary.override_data(null)


func _test_third_party_models() -> void:
	section("mob models")
	VisualLibrary.override_data(null)
	# Polyfork monsters carry the 11 retargeted clips the game plays.
	var knight: CharacterVisual = _add(VisualLibrary.mob_look("pf_dark_knight"), 1.1)
	await process_frame
	check(not knight.is_placeholder, "the revenant knight loads")
	for st: String in ["idle", "combat_idle", "walk", "run", "attack1", "attack2", "cast", "hit", "death", "sit"]:
		check(knight.has_clip_for(st), "pf_dark_knight maps " + st)
	var golem: CharacterVisual = _add(VisualLibrary.mob_look("pf_furnace_golem"), 1.6)
	await process_frame
	check(not golem.is_placeholder and golem.has_clip_for("attack1"), "the lava golem loads and attacks")
	var trainer: CharacterVisual = _add(VisualLibrary.mob_look("pf_staff_acolyte"))
	await process_frame
	check(not trainer.is_placeholder and trainer.has_clip_for("cast"), "the acolyte can cast")
	for cv: CharacterVisual in [knight, golem, trainer]:
		cv.queue_free()


func _test_animal_models() -> void:
	section("animal models")
	VisualLibrary.override_data(null)
	# Phase 67: the animals have fight clips of their own. One without (as a new pack's would be) still lunges,
	# flinches and falls over, so take them away here.
	var unarmed: Dictionary = (VisualLibrary.data() as Dictionary).duplicate(true)
	for id: String in ["pf_wolf", "pf_tarantula"]:
		var map: Dictionary = unarmed["animation_maps"][str(unarmed["models"][id]["animations"])]["clips"] as Dictionary
		for s: String in ["attack1", "attack2", "cast", "release", "hit", "death"]:
			map.erase(s)
	VisualLibrary.override_data(unarmed)
	var wolf: CharacterVisual = _add(VisualLibrary.mob_look("pf_wolf"), 0.9)
	await process_frame
	check(not wolf.is_placeholder, "the wolf loads")
	for s: String in ["idle", "walk", "run"]:
		check(wolf.has_clip_for(s), "wolf maps " + s)
	check(not wolf.has_clip_for("attack1") and not wolf.has_clip_for("death"), "no attack or death clip")
	var body: Node3D = wolf.get_node("Body") as Node3D
	wolf.step(0.05, 0.0, false, 0.0)
	var rest: float = body.position.z
	wolf.anim.trigger_attack(1)
	for i: int in range(4):
		wolf.step(0.05, 0.0, false, 0.0)
	check(body.position.z < rest - 0.05, "a swing with no clip lunges forward (%.2f)" % body.position.z)
	# A tiny model scaled up a lot (a 10 cm tarantula) lunges by its drawn size, not its scale factor.
	var spider: CharacterVisual = _add(VisualLibrary.mob_look("pf_tarantula"), 1.0)
	await process_frame
	var sbody: Node3D = spider.get_node("Body") as Node3D
	spider.step(0.05, 0.0, false, 0.0)
	spider.anim.trigger_attack(1)
	var deepest: float = 0.0
	for i: int in range(10):
		spider.step(0.05, 0.0, false, 0.0)
		deepest = minf(deepest, sbody.position.z)
	check(deepest < -0.02 and deepest > -0.6, "a tarantula's lunge stays within its body (%.2f m)" % deepest)
	spider.queue_free()
	wolf.anim.set_dead(true, false)
	for i: int in range(30):
		wolf.step(0.05, 0.0, false, 0.0)
	check(absf(body.rotation.z) > 1.4, "a dead animal lies on its side")
	VisualLibrary.override_data(null)
	var crow: CharacterVisual = _add(VisualLibrary.mob_look("pf_crow"))
	await process_frame
	var players: Array[Node] = crow.model_instance().find_children("*", "AnimationPlayer", true, false) if crow.model_instance() != null else []
	check(not players.is_empty(), "the crow has an animation player")
	if not players.is_empty():
		var player: AnimationPlayer = players[0] as AnimationPlayer
		for i: int in range(12):
			crow.step(0.05, 6.0, false, 0.0)
		check(player.current_animation == "Fly", "a running bird flies (got %s)" % player.current_animation)
	# A new body (a changed outfit) carries on what the old one was doing.
	var before: CharacterVisual = _add(VisualLibrary.player_look("highlander", 1, "wizard"))
	before.anim.casting = true
	before.anim.sitting = true
	var after: CharacterVisual = _add(VisualLibrary.player_look("highlander", 1, "warrior"))
	after.carry_state_from(before)
	check(after.anim.casting and after.anim.sitting, "a swapped body keeps casting and sitting")
	for cv: CharacterVisual in [wolf, crow, before, after]:
		cv.queue_free()


## Phase 67: every creature the world has is a real model, and the animals and our own creatures bite, flinch
## and die by clips of their own.
func _test_bestiary() -> void:
	section("bestiary")
	VisualLibrary.override_data(null)
	var drawn: Dictionary = VisualLibrary.data().get("models", {}) as Dictionary
	var fighters: Array = []
	for id: String in drawn.keys():
		var file: String = str((drawn[id] as Dictionary).get("scene", ""))
		if file.contains("/polyfork_animals/") or file.contains("/emberfall_beasts/"):
			fighters.append(id)
	check(fighters.size() >= 30, "the animals and our own creatures are there (%d)" % fighters.size())
	for id: String in fighters:
		var cv: CharacterVisual = _add(VisualLibrary.mob_look(id))
		await process_frame
		check(not cv.is_placeholder, id + " loads")
		var missing: Array = ["idle", "walk", "run", "attack1", "attack2", "cast", "hit", "death"].filter(func(s: String) -> bool: return not cv.has_clip_for(s))
		check(missing.is_empty(), "%s has a clip for everything it does (missing: %s)" % [id, missing])
		var sk: Skeleton3D = cv.skeleton()
		check(sk != null, id + " has a skeleton")
		if sk == null or not missing.is_empty():
			cv.queue_free()
			continue
		var height: float = maxf(cv.nameplate_height(), 0.2)
		var pose: Callable = func() -> Array:
			var out: Array = []
			for b: int in range(sk.get_bone_count()):
				out.append(cv.to_local(sk.global_transform * sk.get_bone_global_pose(b).origin))
			return out
		var apart: Callable = func(a: Array, b: Array) -> float:
			var most: float = 0.0
			for k: int in range(a.size()):
				most = maxf(most, (a[k] as Vector3).distance_to(b[k] as Vector3))
			return most
		for i: int in range(5):
			cv.step(0.05, 0.0, false, 0.0)
			await process_frame
		var stood: Array = pose.call()
		cv.anim.trigger_attack(1)
		var swing: float = 0.0
		for i: int in range(10):
			cv.step(0.05, 0.0, false, 0.0)
			await process_frame
			swing = maxf(swing, apart.call(stood, pose.call()))
		check(swing > 0.08 * height, "%s strikes with its body (%.2f m of %.2f)" % [id, swing, height])
		for i: int in range(20):
			cv.step(0.05, 0.0, false, 0.0)
			await process_frame
		cv.anim.casting = true
		for i: int in range(40):  # (longer than the clip: it goes on for as long as the cast does)
			cv.step(0.05, 0.0, false, 0.0)
			await process_frame
		check(cv.playing == "cast" and apart.call(stood, pose.call()) > 0.04 * height, "%s gathers itself as it casts" % id)
		cv.anim.casting = false
		cv.anim.trigger_cast_release()
		cv.step(0.05, 0.0, false, 0.0)
		var ap: AnimationPlayer = cv.model_instance().find_children("*", "AnimationPlayer", true, false)[0] as AnimationPlayer
		check(cv.playing == "release" and ap.current_animation_position >= 0.25, "%s strikes as the blow falls, and does not wind up again (%s at %.2f s)" % [id, cv.playing, ap.current_animation_position])
		cv.anim.set_dead(true, false)
		for i: int in range(80):
			cv.step(0.05, 0.0, false, 0.0)
			await process_frame
		var fell: Array = pose.call()
		check(cv.playing == "death" and apart.call(stood, fell) > 0.1 * height, "%s falls when it dies" % id)
		check(absf((cv.get_node("Body") as Node3D).rotation.z) < 0.01, "%s is not also tipped over by code" % id)
		for i: int in range(20):
			cv.step(0.05, 0.0, false, 0.0)
			await process_frame
		check(apart.call(fell, pose.call()) < 0.01, "%s lies still" % id)
		cv.queue_free()
	# The sound table names every model a mob or pet is drawn by that has a voice.
	var bare: Array = []
	var voiced: Dictionary = (JSON.parse_string(FileAccess.get_file_as_string("res://data/sounds.json")) as Dictionary)["voice_models"]
	check(voiced.size() > 50, "the creatures with a voice are listed (%d)" % voiced.size())
	for id: String in voiced.keys():
		if str((drawn.get(id, {}) as Dictionary).get("scene", "")) == "":
			bare.append(id)
	check(bare.is_empty(), "no creature is drawn as a bare shape (%s)" % [bare])


## Spell effects come from effects.json: events, spell overrides, projectiles, lasting states, screen cues.
func _test_effects() -> void:
	section("effects")
	const Effects := preload("res://scripts/world/effects.gd")
	const ScreenCues := preload("res://scripts/ui/screen_cues.gd")
	check(not Effects.effect("hit").is_empty(), "the effect library loads")
	check(Effects.impact_for("heal", "Lay Light") == "heal", "a heal event plays the heal effect")
	check(Effects.projectile_for("Ember Dart") == "fire_bolt", "a spell override picks its projectile")
	check(Effects.projectile_for("Lay Light") == "", "heals do not fly")
	var fx: Effects = Effects.new()
	root.add_child(fx)
	var a: Node3D = Node3D.new()
	var b: Node3D = Node3D.new()
	root.add_child(a)
	root.add_child(b)
	b.position = Vector3(0.0, 0.0, 10.0)
	fx.play_event("spell_hit", a, b, 2, "Ember Dart")
	check(int(fx.played.get("fire_bolt", 0)) == 1, "a nuke at another target flies a projectile first")
	await create_timer(0.9).timeout  # a 10 m flight at 18 m/s
	check(int(fx.played.get("fire_hit", 0)) == 1, "and its impact plays when it arrives")
	# A projectile homes on a target that moves during its flight.
	var orbs_before: int = fx.get_child_count()
	fx.play_event("spell_hit", a, b, 2, "Ember Dart")
	var orb: Node3D = fx.get_child(fx.get_child_count() - 1) as Node3D if fx.get_child_count() > orbs_before else null
	b.position = Vector3(6.0, 0.0, 10.0)
	var near: float = 99.0
	var until: int = Time.get_ticks_msec() + 900
	while Time.get_ticks_msec() < until:
		await process_frame
		if orb != null and is_instance_valid(orb):
			near = minf(near, Vector2(orb.global_position.x, orb.global_position.z).distance_to(Vector2(6.0, 10.0)))
	check(near < 1.0, "a projectile lands on a target that moved (%.2f m off)" % near)
	b.position = Vector3(0.0, 0.0, 10.0)
	# A spell's own impact wins over its projectile's.
	var overrides: Dictionary = Effects.data()["spells"] as Dictionary
	overrides["Test Bolt"] = {"projectile": "fire_bolt", "impact": "drain_hit"}
	fx.play_event("spell_hit", a, b, 2, "Test Bolt")
	await create_timer(0.9).timeout
	check(int(fx.played.get("drain_hit", 0)) == 1 and int(fx.played.get("fire_hit", 0)) == 2, "a spell's impact override plays where its projectile lands")
	overrides.erase("Test Bolt")
	fx.play_event("heal", a, a, 0, "Lay Light")
	check(int(fx.played.get("heal", 0)) == 1, "a self-heal plays in place")
	fx.set_states(b, {"stunned": true, "rooted": true})
	check(b.get_node_or_null("FxState_stunned") != null and b.get_node_or_null("FxState_rooted") != null, "lasting states show markers")
	var spun: Node3D = b.get_node("FxState_stunned").get_child(0) as Node3D
	await create_timer(0.3).timeout
	check(absf(spun.rotation.y) > 0.1, "and their markers spin")
	fx.set_states(b, {"rooted": true})
	await process_frame
	check(b.get_node_or_null("FxState_stunned") == null and b.get_node_or_null("FxState_rooted") != null, "and clear when the state ends")
	fx.set_states(b, {})
	fx.set_states(b, {"rooted": true})  # ends and comes back in one frame
	await process_frame
	check(b.get_node_or_null("FxState_rooted") != null, "a state that comes back in the same frame keeps its marker")
	fx.cast(a, 1, "", true)
	fx.cast(a, 1, "", false)
	fx.cast(a, 1, "", true)  # a cast ends and the next starts in one frame
	fx.cast(a, 1, "", false)
	await process_frame
	check(a.get_node_or_null("FxCast") == null, "the next cast's end stops its motes")
	fx.cast(a, 1, "", true)
	check(a.get_node_or_null("FxCast") != null, "casting shows motes")
	fx.cast(a, 0, "", false)
	var cues: ScreenCues = ScreenCues.new()
	var whole: Control = Control.new()
	whole.size = Vector2(1280, 720)
	root.add_child(whole)
	whole.add_child(cues)
	cues.update_state(0.1, {})
	await process_frame
	for part: Control in [cues._edge, cues._flash]:  # (Phase 60: the glow lay in one corner, and the flash had no size)
		check(part.get_global_rect().size.is_equal_approx(whole.size), "the screen's cues cover it: %s" % part.get_global_rect())
	check(cues.showing == "low_health", "low health shows the red vignette")
	cues.update_state(0.9, {"mezzed": true})
	await process_frame
	check(cues.showing == "mezzed", "being mezzed tints the screen")
	for n: Node in [fx, a, b, whole]:
		n.queue_free()


## Phase 22: signature looks by spell line, area rings sized to the spell, weapon trails.
func _test_spell_visuals() -> void:
	section("spell visuals")
	const Effects := preload("res://scripts/world/effects.gd")
	const WeaponTrail := preload("res://scripts/world/weapon_trail.gd")
	check(Effects.projectile_for("Frost Needle") == "ice_shards", "every rank of a spell line shares its look (cold nukes fly ice)")
	check(Effects.projectile_for("Call Lightning") == "lightning", "a spell's own override wins over its line's")
	check(Effects.projectile_for("Cinder Ring") == "", "a point-blank area spell flies nothing")
	check(Effects.projectile_for("Stinging Swarm") == "" and Effects.impact_override("Stinging Swarm") == "swarm", "a line may travel as nothing and land as a swarm")
	check(Effects.impact_override("Serpent Venom") == "poison_cloud", "poisons land as a cloud")
	check(Effects.impact_for("resist", "Stinging Swarm") == Effects.impact_for("resist", ""), "a resisted swarm shows the resist cue, not the swarm")
	var fx: Effects = Effects.new()
	root.add_child(fx)
	var a: Node3D = Node3D.new()
	var b: Node3D = Node3D.new()
	var b2: Node3D = Node3D.new()
	for n: Node3D in [a, b, b2]:
		root.add_child(n)
	b.position = Vector3(0.0, 0.0, 20.0)
	b2.position = Vector3(3.0, 0.0, 20.0)
	fx.play_event("spell_hit", a, b, 3, "Call Lightning")
	fx.play_event("spell_hit", a, b2, 3, "Call Lightning")  # the same cast's next target
	check(int(fx.played.get("lightning", 0)) == 2 and int(fx.played.get("spark_hit", 0)) == 2, "lightning strikes each target from the sky")
	check(int(fx.played.get("area_ring", 0)) == 1, "one area cast draws one ring")
	check(_ring_of(fx, 8.0, b.global_position), "the ring is the spell's radius wide, on the first target")
	fx.play_event("spell_hit", a, b, 2, "Cinder Ring")
	check(int(fx.played.get("area_ring", 0)) == 2 and _ring_of(fx, 12.0, a.global_position), "a point-blank spell rings its caster")
	check(int(fx.played.get("fire_bolt", 0)) == 0, "and flies no bolt")
	fx.play_event("spell_hit", a, b, 3, "Hailstorm")
	check(int(fx.played.get("hailstone", 0)) == 1, "hail falls")
	await create_timer(1.0).timeout
	check(int(fx.played.get("frost_hit", 0)) == 1, "three hailstones land as one impact")
	fx.play_event("spell_hit", a, b, 4, "Serpent Venom")
	await create_timer(0.9).timeout
	check(int(fx.played.get("poison_cloud", 0)) == 1, "a poison's bolt lands as a cloud")
	# A resisted centre target still centres the ring (the server reports it first).
	var far: Node3D = Node3D.new()
	root.add_child(far)
	far.position = Vector3(0.0, 0.0, 40.0)
	var rings: int = int(fx.played.get("area_ring", 0))
	fx.play_event("resist", b2, far, 3, "Call Lightning")
	fx.play_event("spell_hit", b2, b, 3, "Call Lightning")
	check(int(fx.played.get("area_ring", 0)) == rings + 1 and _ring_of(fx, 8.0, far.global_position), "a resisted centre target still centres the ring")
	# An evading centre target still centres the ring (world.gd passes evades on for that alone).
	far.position = Vector3(0.0, 0.0, 60.0)
	rings = int(fx.played.get("area_ring", 0))
	fx.area_ring(far, b, 3, "Hailstorm")
	fx.play_event("spell_hit", far, b2, 3, "Hailstorm")
	check(int(fx.played.get("area_ring", 0)) == rings + 1 and _ring_of(fx, 10.0, b.global_position), "an evading centre target still centres the ring")
	# A point-blank spell rings its caster when the cast lands, even if it hits nobody; not when it fails.
	var caster: Node3D = Node3D.new()
	root.add_child(caster)
	caster.position = Vector3(-30.0, 0.0, 0.0)
	rings = int(fx.played.get("area_ring", 0))
	fx.cast(caster, 5, "Night Terror Wave", true)
	fx.cast(caster, 0, "", false)
	fx.cast_ended(caster, false)
	check(int(fx.played.get("area_ring", 0)) == rings, "a failed point-blank cast draws no ring")
	fx.cast(caster, 5, "Night Terror Wave", true)
	fx.cast(caster, 0, "", false)
	fx.cast_ended(caster, true)
	check(int(fx.played.get("area_ring", 0)) == rings + 1 and _ring_of(fx, 15.0, caster.global_position), "a point-blank cast that lands rings its caster")
	far.queue_free()
	caster.queue_free()
	fx.play_event("mez", a, b, 1, "Prismatic Flash")
	check(int(fx.played.get("prismatic", 0)) == 1, "prismatic light bursts in many colours")
	# A swung weapon leaves a ribbon from its tip.
	var holder: Node3D = Node3D.new()
	var blade: MeshInstance3D = MeshInstance3D.new()
	var box: BoxMesh = BoxMesh.new()
	box.size = Vector3(0.1, 1.0, 0.1)
	blade.mesh = box
	blade.position = Vector3(0.0, 0.5, 0.0)
	holder.add_child(blade)
	var vis_src: GDScript = GDScript.new()
	vis_src.source_code = "extends Node3D\nvar attached: Dictionary = {}\n"
	vis_src.reload()
	var ent_src: GDScript = GDScript.new()
	ent_src.source_code = "extends Node3D\nvar visual: Node3D\n"
	ent_src.reload()
	var vis: Node3D = vis_src.new() as Node3D
	var swinger: Node3D = ent_src.new() as Node3D
	swinger.add_child(vis)
	vis.add_child(holder)
	vis.set("attached", {"main_hand": holder})
	swinger.set("visual", vis)
	root.add_child(swinger)
	var tip: Vector3 = WeaponTrail.tip_of(holder)
	check(absf(tip.y - 1.0) < 0.01, "the trail follows the blade's tip (%s)" % str(tip))
	var kids: int = fx.get_child_count()
	fx.weapon_trail(swinger, true)
	check(int(fx.played.get("trail_crit", 0)) == 1 and fx.get_child_count() == kids + 1, "a crit leaves a gold ribbon")
	var ribbon: MeshInstance3D = fx.get_child(fx.get_child_count() - 1) as MeshInstance3D
	for k: int in range(6):
		holder.rotation.x = float(k) * 0.4
		await process_frame
	check(ribbon != null and is_instance_valid(ribbon) and (ribbon.mesh as ImmediateMesh).get_surface_count() == 1, "the ribbon is drawn while the weapon moves")
	vis.visible = false  # the wielder drawn no more (past the draw distance)
	await process_frame
	check(not ribbon.visible, "a hidden wielder hides its ribbon")
	vis.visible = true
	await create_timer(1.0).timeout
	check(not is_instance_valid(ribbon), "and fades away after the swing")
	fx.weapon_trail(a, false)
	check(int(fx.played.get("trail_swing", 0)) == 0, "something holding no weapon leaves no ribbon")
	for n: Node in [fx, a, b, b2, swinger]:
		n.queue_free()


## Whether `fx` holds an area ring `radius` wide centred near `at` (a rune circle or a plain ring).
func _ring_of(fx: Node3D, radius: float, at: Vector3) -> bool:
	for n: Node in fx.get_children():
		if n is MeshInstance3D and n.has_meta("area_radius"):
			var p: Vector3 = (n as MeshInstance3D).global_position
			if is_equal_approx(float(n.get_meta("area_radius")), radius) and Vector2(p.x, p.z).distance_to(Vector2(at.x, at.z)) < 0.1:
				return true
	return false


## Phase 23: sprites for effects (flipbooks, bolts, rune circles) and a sound per school and signature.
func _test_fx_sprites() -> void:
	section("effect sprites and sounds")
	const Effects := preload("res://scripts/world/effects.gd")
	var sheets: Dictionary = Effects.sprites()
	var bad: Array[String] = []
	for name: Variant in sheets.keys():
		if str(name).begins_with("_"):
			continue
		var tex: Texture2D = load(str((sheets[name] as Dictionary).get("file", ""))) as Texture2D
		if tex == null:
			bad.append(str(name))
	check(sheets.size() >= 8 and bad.is_empty(), "every effect sprite loads (%s)" % ", ".join(bad))
	check(Effects.sprite_for(Effects.effect("fire_hit"), 0) == "flame", "a fire impact draws flames")
	check(Effects.sprite_for(Effects.effect("hit"), 3) == "frost" and Effects.sprite_for(Effects.effect("hit"), 1) == "spark", "a school's impact draws the school's sprite")
	check(Effects.sprite_for({"sprite": "no_such_sprite"}, 0) == "" and Effects.sprite_for({}, 0) == "", "an unknown or missing sprite draws plain sparks")
	check(Effects.ramp_for(Effects.effect("hit"), 2).size() == 3 and Effects.ramp_for(Effects.effect("hit"), 1).is_empty(), "fire burns through its colours; magic keeps one")
	var fx: Effects = Effects.new()
	root.add_child(fx)
	var a: Node3D = Node3D.new()
	var b: Node3D = Node3D.new()
	for n: Node3D in [a, b]:
		root.add_child(n)
	b.position = Vector3(0.0, 0.0, 12.0)
	fx.spawn("fire_hit", b, 2)
	var flames: CPUParticles3D = fx.get_child(fx.get_child_count() - 1) as CPUParticles3D
	var qm: QuadMesh = flames.mesh as QuadMesh if flames != null else null
	var mat: StandardMaterial3D = qm.material as StandardMaterial3D if qm != null else null
	check(mat != null and mat.billboard_mode == BaseMaterial3D.BILLBOARD_PARTICLES and mat.particles_anim_h_frames == 4 and mat.albedo_texture != null, "an impact's particles are camera-facing sprite quads")
	check(flames != null and is_equal_approx(flames.anim_speed_min, 1.0) and is_equal_approx(flames.angle_max, 0.0) and flames.color_ramp != null, "flames play their frames once, stand upright and burn through a ramp")
	fx.spawn("hit", b, 3)
	var frost: CPUParticles3D = fx.get_child(fx.get_child_count() - 1) as CPUParticles3D
	check(frost != null and frost.angle_max > 0.0, "frost crystals turn at random")
	fx.call("_particles", b.global_position, {"ramp": ["#ff0000", "#0000ff"], "count": 4}, Color.WHITE, false, 0)
	var plain: CPUParticles3D = fx.get_child(fx.get_child_count() - 1) as CPUParticles3D
	check(plain != null and plain.mesh is SphereMesh and plain.color_ramp != null, "plain sparks pass through a ramp too")
	fx.call("_particles", b.global_position, {"colors": ["#ff0000", "#00ff00"], "ramp": ["#ffffff", "#000000"], "count": 4}, Color.WHITE, false, 0)
	var both: CPUParticles3D = fx.get_child(fx.get_child_count() - 1) as CPUParticles3D
	check(both != null and both.color_initial_ramp != null and both.color_ramp != null, "sparks of many colours pass through a ramp too")
	var kids: int = fx.get_child_count()
	fx.play_event("spell_hit", a, b, 1, "Call Lightning")
	var bolt: MeshInstance3D = null
	for i: int in range(kids, fx.get_child_count()):
		var n: Node = fx.get_child(i)
		if n is MeshInstance3D and (n as MeshInstance3D).mesh is QuadMesh:
			bolt = n as MeshInstance3D
	var bm: StandardMaterial3D = bolt.material_override as StandardMaterial3D if bolt != null else null
	check(bm != null and bm.billboard_mode == BaseMaterial3D.BILLBOARD_FIXED_Y and is_equal_approx(bm.uv1_scale.x, 0.25), "lightning is a drawn bolt standing over the target, one of four")
	var rune: MeshInstance3D = null
	for i: int in range(kids, fx.get_child_count()):
		var n: Node = fx.get_child(i)
		if n is MeshInstance3D and (n as MeshInstance3D).mesh is PlaneMesh and not (n as MeshInstance3D).mesh is QuadMesh:  # a QuadMesh is a PlaneMesh too
			rune = n as MeshInstance3D
	check(rune != null and is_equal_approx(((rune.mesh as PlaneMesh).size.x) * Effects.RUNE_EDGE, 16.0) and float(rune.get_meta("area_radius", 0.0)) == 8.0, "an area spell lays a rune circle its radius wide")
	fx.play_event("spell_hit", a, b, 2, "Ember Dart")
	var head: MeshInstance3D = fx.get_child(fx.get_child_count() - 1) as MeshInstance3D
	check(head != null and head.mesh is QuadMesh and (head.material_override as StandardMaterial3D).billboard_mode == BaseMaterial3D.BILLBOARD_ENABLED, "a bolt flies as a glowing sprite")
	await create_timer(1.6).timeout
	check(not is_instance_valid(rune) and not is_instance_valid(bolt), "the rune circle and the bolt fade away")
	# Sounds: each school its own; signature looks their own impact.
	var au: Node = root.get_node_or_null("/root/Audio")
	check(au != null, "the Audio autoload is running")
	if au != null:
		var doc: Dictionary = (load("res://scripts/audio.gd") as GDScript).call("load_doc", "res://data/sounds.json") as Dictionary
		var schools: Dictionary = doc.get("schools", {}) as Dictionary
		var seen: Dictionary = {}
		for k: Variant in schools.keys():
			for which: String in ["cast", "impact"]:
				seen[str((schools[k] as Dictionary).get(which, ""))] = true
		check(seen.size() == 12 and not seen.has("spell_cast") and not seen.has("spell_land"), "every school casts and lands with sounds of its own")
		check(str(au.call("signature_sound", "Call Lightning")) == "thunder", "lightning thunders")
		check(str(au.call("signature_sound", "Hailstorm")) == "" and str(au.call("signature_sound", "")) == "", "other spells sound their school")
		var smite: String = ""
		var by_name: Dictionary = Effects.data().get("by_name", {}) as Dictionary
		for spell_name: Variant in by_name.keys():
			if str((by_name[spell_name] as Dictionary).get("line", "")) == "cleric_smite":
				smite = str(spell_name)
		check(smite != "" and str(au.call("signature_sound", smite)) == "holy_strike", "a smite (%s) rings like a holy strike" % smite)
		var before: int = int(au.get("played"))
		au.call("play_school", "impact", 1, "Call Lightning")
		check(int(au.get("played")) == before + 1, "a signature impact plays once")
		before = int(au.get("played"))
		var first: bool = bool(au.call("play_impact", 77, 3, "Frost Needle"))
		var again: bool = bool(au.call("play_impact", 77, 3, "Frost Needle"))  # its snare, the same moment
		var other: bool = bool(au.call("play_impact", 78, 3, "Frost Needle"))  # someone else's
		check(first and not again and other and int(au.get("played")) == before + 2, "one application sounds once; another caster's sounds too")
	for n: Node in [fx, a, b]:
		n.queue_free()


## Phase 22: icons are composed per spell and item: a sigil, rank pips and a stat gem over the glyph.
func _test_composed_icons() -> void:
	section("composed icons")
	const Icons := preload("res://scripts/ui/icons.gd")
	var Effects := preload("res://scripts/world/effects.gd")
	var dart: Array = Icons.for_spell("Ember Dart")
	check(dart.size() == 3 and str((dart[2] as Dictionary).get("sigil")) == "flame" and int((dart[2] as Dictionary).get("rank", 0)) == 1, "a fire nuke wears a flame and its rank")
	var tex: Texture2D = Icons.composed(dart)
	check(tex != null and tex.get_width() == 128, "a composed icon rasterises at twice its size")
	check(Icons.composed(dart) == tex, "and is drawn once")
	check(Icons.compose_svg(dart).contains("<circle cx=\"6\""), "a ranked spell shows its pips")
	# Every sigil a spell names is drawn; each (glyph, sigil) pair rasterises.
	var sigils: Dictionary = Icons.glyphs().get("sigils", {}) as Dictionary
	var unknown: Array[String] = []
	var drawn: Dictionary = {}
	for spell_name: Variant in (Effects.data().get("by_name", {}) as Dictionary).keys():
		var icon: Array = Icons.for_spell(str(spell_name))
		var sig: String = str((icon[2] as Dictionary).get("sigil", "")) if icon.size() > 2 else ""
		if sig != "" and not sigils.has(sig):
			unknown.append(str(spell_name))
		var key: String = str(icon[0]) + "/" + sig
		if not drawn.has(key):
			drawn[key] = Icons.composed(icon) != null
	check(unknown.is_empty(), "every spell's sigil is drawn (missing: %s)" % ", ".join(unknown.slice(0, 5)))
	check(not drawn.values().has(false), "every spell icon rasterises (%d kinds)" % drawn.size())
	check((Icons.for_item(ItemDb.item("longbow_t4"))[1] as Color).is_equal_approx(Color(str(Icons.ITEM_TINT["bow"]))), "a longbow keeps the bows' wood colour")
	check(str(Icons.for_item(ItemDb.item("greataxe_t3"))[0]) == "greataxe" and str(Icons.for_item(ItemDb.item("rapier_t2"))[0]) == "rapier", "weapons get the icon their name says")
	var scroll: Array = Icons.for_item(ItemDb.item("scroll_lay_light"))
	check(str(scroll[0]) == "scroll" and scroll.size() == 3 and str((scroll[2] as Dictionary).get("sigil", "")) != "", "a scroll wears its spell's sigil")
	var venom: Array = Icons.for_item(ItemDb.item("shortsword_t6"))
	check(str((venom[2] as Dictionary).get("sigil", "")) == "drop", "a poison proc shows on its weapon")
	var items_drawn: Dictionary = {}
	for id: Variant in (ItemDb.data().get("items", {}) as Dictionary).keys():
		var icon: Array = Icons.for_item(ItemDb.item(str(id)))
		var k: String = str(icon[0]) + "/" + JSON.stringify(icon[2] if icon.size() > 2 else {}, "", true)
		if not items_drawn.has(k):
			items_drawn[k] = icon.size() < 3 or Icons.composed(icon) != null
	check(not items_drawn.values().has(false), "every item icon rasterises (%d kinds)" % items_drawn.size())


## Phase 26: the display font draws what titles need, the theme's frames are the drawn art at half their
## pixel size, the backdrop builds its layers and embers, and the login and loading screens use them.
func _test_ui_art() -> void:
	section("ui art")
	const UIArt := preload("res://scripts/ui/ui_art.gd")
	const GameTheme := preload("res://scripts/ui/game_theme.gd")
	const Backdrop := preload("res://scripts/ui/backdrop.gd")
	const LoadingScreen := preload("res://scripts/ui/loading_screen.gd")
	var data: FontFile = load(UIArt.FONT_PATH) as FontFile
	check(data != null, "the display font loads")
	if data != null:
		var missing: Array[String] = []
		for ch: String in "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.,:;'\"!?-()/+":
			if not data.has_char(ch.unicode_at(0)):
				missing.append(ch)
		check(missing.is_empty(), "it draws letters, digits and punctuation (missing: %s)" % "".join(missing))
		check(data.get_font_name() == "Emberfall Display", "its name is Emberfall Display (%s)" % data.get_font_name())
	check(UIArt.display_font() is FontVariation and not (UIArt.display_font() as FontVariation).fallbacks.is_empty(), "the display font falls back for what it does not draw")
	var frames: Dictionary = UIArt.manifest().get("frames", {}) as Dictionary
	for f: String in ["panel", "window", "tooltip", "button_normal", "button_hover", "button_pressed", "button_disabled", "field"]:
		check(frames.has(f) and UIArt.texture(f) != null, "the %s frame is drawn" % f)
	var img: Image = Image.load_from_file(ProjectSettings.globalize_path(UIArt.ART_DIR + "panel.png"))
	var tex: Texture2D = UIArt.texture("panel")
	check(img != null and tex != null and tex.get_size() == Vector2(img.get_size()) / 2.0, "a frame reports half its pixel size (sharp when the UI scales up)")
	var t: Theme = GameTheme.build()
	check(t.get_stylebox("panel", "PanelContainer") is StyleBoxTexture and t.get_stylebox("normal", "Button") is StyleBoxTexture, "panels and buttons use the drawn frames")
	check(t.get_stylebox("hover", "Button") is StyleBoxTexture and t.get_stylebox("normal", "LineEdit") is StyleBoxTexture, "so do hovered buttons and text fields")
	check(t.get_stylebox("embedded_border", "Window") is StyleBoxTexture and t.get_constant("title_height", "Window") == UIArt.title_height(), "a window gets the titled frame and its title band height")
	var flat: StyleBoxFlat = StyleBoxFlat.new()
	flat.set_content_margin_all(5)
	var ws: StyleBox = UIArt.window_style(flat)
	check(ws is StyleBoxTexture and is_equal_approx(ws.get_content_margin(SIDE_LEFT), UIArt.WINDOW_MIN_MARGIN), "a game window takes the frame, keeping its margins clear of the ring")
	var holder: Control = Control.new()
	holder.size = Vector2(1280, 720)
	root.add_child(holder)
	var bd: Control = Backdrop.new()
	holder.add_child(bd)
	await process_frame
	var layers: Array = bd.get("layers") as Array
	check(layers.size() == 3 and (bd.get("embers") as Array).size() == 2, "the backdrop builds three layers and two ember plumes")
	var covers: bool = true
	for l: Variant in layers:
		var r: Rect2 = Rect2((l as Control).position, (l as Control).size)
		covers = covers and r.encloses(Rect2(Vector2.ZERO, bd.size))
	check(covers, "every layer covers the screen")
	holder.size = Vector2(720, 720)
	await process_frame
	var square: Control = layers[2] as Control
	check(square.size.y >= 720.0 and is_equal_approx(square.size.x / square.size.y, 2400.0 / 1350.0), "on a square screen the art is cropped, not stretched")
	holder.queue_free()
	var screen: Control = Control.new()
	screen.size = Vector2(1280, 720)
	root.add_child(screen)
	var box: VBoxContainer = UI.centered_panel(screen, 300)
	var logo: Label = UI.crown_panel(box, "Realms of Emberfall", 64)
	check(logo.name == "Logo" and logo.get_parent().get_node_or_null("Ornament") != null, "the login's logo sits over a gold ornament")
	check(logo.get_theme_font("font") is FontVariation, "titles use the display font")
	check(box.get_parent().get_parent().get_parent() == logo.get_parent(), "the panel moves under the logo")
	screen.queue_free()
	# The game installs its theme so controls on a CanvasLayer (every screen and the HUD) get it too: a
	# theme set only on the root window stops at the layer. This runs last: it changes the default theme.
	var layer: CanvasLayer = CanvasLayer.new()
	root.add_child(layer)
	var on_layer: PanelContainer = PanelContainer.new()
	layer.add_child(on_layer)
	GameTheme.install(self)
	await process_frame
	check(on_layer.get_theme_stylebox("panel") is StyleBoxTexture, "a panel on a canvas layer draws the game's frame")
	check(root.theme != null and root.theme.get_stylebox("normal", "Button") is StyleBoxTexture, "and the root window has the theme")
	layer.queue_free()
	check(LoadingScreen.subtitle({"zone_kind": "dungeon", "level_min": 20, "level_max": 30}) == "Dungeon  -  levels 20 to 30", "the loading screen names a zone's kind and levels")
	check(LoadingScreen.subtitle({}) == "Entering", "and says Entering before the server has said")
	var ls: CanvasLayer = LoadingScreen.new()
	root.add_child(ls)
	await process_frame
	ls.call("show_loading", "The Emberglade")
	check(str(ls.call("title_text")) == "The Emberglade" and ls.visible, "the loading screen shows the zone's name")
	ls.call("hide_loading")
	check(not ls.visible, "and hides")
	ls.queue_free()


## Phase 27: the HUD's drawn frames, bars, hotbar sockets, cooldown sweeps, con jewel, tabs and minimap bezel.
func _test_hud_art() -> void:
	section("hud art")
	const UIArt := preload("res://scripts/ui/ui_art.gd")
	const GameTheme := preload("res://scripts/ui/game_theme.gd")
	const CooldownSweep := preload("res://scripts/ui/cooldown_sweep.gd")
	const Hud := preload("res://scripts/ui/hud.gd")
	const GemSlot := preload("res://scripts/ui/gem_slot.gd")
	const WorldUi := preload("res://scripts/ui/world_ui.gd")
	var ChatWindow: GDScript = load("res://scripts/ui/chat_window.gd")  # it names autoloads: loaded, not preloaded
	for f: String in ["hud", "bar_trough", "bar_fill", "slot", "slot_lit", "gem_socket", "tab_selected", "tab_unselected", "tab_hovered", "jewel", "bezel", "minimap_frame"]:
		check(UIArt.texture(f) != null, "the HUD's %s is drawn" % f)
	check(UIArt.frame("hud") != null and UIArt.frame("slot") != null and UIArt.frame("slot_lit") != null, "the HUD frame and hotbar sockets are nine-slices")
	check(is_equal_approx(UIArt.frame("tab_selected").texture_margin_bottom, 1.0), "a tab's frame is open at its foot")
	var t: Theme = GameTheme.build()
	check(t.get_stylebox("tab_selected", "TabBar") is StyleBoxTexture and t.get_stylebox("tab_unselected", "TabContainer") is StyleBoxTexture, "tabs are drawn")
	# The cooldown sweep: a wedge unwinding clockwise from twelve o'clock, clipped to the slot.
	var sq: Vector2 = Vector2(58, 58)
	check(is_equal_approx(CooldownSweep.start_angle(1.0), 0.0) and is_equal_approx(CooldownSweep.start_angle(0.25), TAU * 0.75), "the shade starts where the time left begins, clockwise from the top")
	check(absf(CooldownSweep.shade_area(sq, 1.0, false) - sq.x * sq.y) < 1.0, "a cooldown just begun shades the whole slot")
	check(absf(CooldownSweep.shade_area(sq, 0.5, false) - sq.x * sq.y * 0.5) < 1.0, "half run, half the slot")
	check(absf(CooldownSweep.shade_area(sq, 0.25, false) - sq.x * sq.y * 0.25) < 1.0, "a quarter left, a quarter")
	check(CooldownSweep.shade_polygons(sq, 0.0, false).is_empty() and CooldownSweep.shade_polygons(Vector2.ZERO, 0.5, false).is_empty(), "nothing when ready, or with no size")
	var r: float = 23.0 - CooldownSweep.CIRCLE_INSET
	var round_area: float = CooldownSweep.shade_area(Vector2(46, 46), 1.0, true)
	check(round_area < PI * r * r and round_area > PI * r * r * 0.98, "a gem's shade is round, inside its ring")
	var west: PackedVector2Array = CooldownSweep.shade_polygons(sq, 0.25, false)[0]
	var all_left: bool = true
	for pt: Vector2 in west:
		all_left = all_left and pt.x <= sq.x * 0.5 + 0.01 and pt.y <= sq.y * 0.5 + 0.01
	check(all_left, "the last quarter is the top left")
	# Bars: a sunken trough and a fill tinted to the bar's colour, retinted on demand; thin bars fit.
	var bar: ProgressBar = ProgressBar.new()
	bar.custom_minimum_size = Vector2(100, 14)
	var fill: StyleBox = UIArt.style_bar(bar, Color(0.75, 0.12, 0.1))
	check(bar.get_theme_stylebox("background") is StyleBoxTexture and fill is StyleBoxTexture and (fill as StyleBoxTexture).modulate_color == Color(0.75, 0.12, 0.1), "a bar is a drawn trough with a fill tinted its colour")
	UIArt.set_bar_color(fill, Color(0.85, 0.2, 0.2))
	check((fill as StyleBoxTexture).modulate_color == Color(0.85, 0.2, 0.2), "a bar can be retinted (an interrupted cast)")
	var thin: ProgressBar = ProgressBar.new()
	thin.custom_minimum_size = Vector2(100, 7)
	var thin_fill: StyleBoxTexture = UIArt.style_bar(thin, Color.RED) as StyleBoxTexture
	var thin_bg: StyleBoxTexture = thin.get_theme_stylebox("background") as StyleBoxTexture
	check(thin_bg.texture_margin_top + thin_bg.texture_margin_bottom <= 7.0 and thin_fill.texture_margin_top + thin_fill.texture_margin_bottom <= 7.0, "a thin bar's slices fit its height")
	var ticked: Control = UIArt.add_ticks(bar, 10)
	check(ticked.get_parent() == bar and ticked.get_index() == 0, "the experience bar's tenths sit under its text")
	bar.free()
	thin.free()
	var hud_flat: StyleBoxFlat = StyleBoxFlat.new()
	hud_flat.set_content_margin_all(3)
	var hs: StyleBox = UIArt.hud_style(hud_flat)
	check(hs is StyleBoxTexture and is_equal_approx(hs.get_content_margin(SIDE_TOP), UIArt.HUD_MIN_MARGIN), "a HUD panel takes the HUD frame, its margins clear of the ring")
	# The HUD: framed player and target frames, a tray, lit and sweeping slots, a con jewel.
	var screen: Control = Control.new()
	screen.size = Vector2(1280, 720)
	root.add_child(screen)
	var hud: Control = Hud.new()
	screen.add_child(hud)
	await process_frame
	hud.set("my_name", "Ashwyn")
	hud.call("set_stats", {"level": 7, "ac": 31, "hp": 80, "max_hp": 120, "endurance": 40, "max_endurance": 60, "mana": 0, "max_mana": 0,
		"xp": 300, "xp_next": 1000, "flags": 2, "auto_attack": true})
	await process_frame
	var name_label: Label = hud.get("_name_label") as Label
	check(name_label.text == "Ashwyn" and name_label.get_theme_font("font") is FontVariation, "the player's name is in the display font")
	check(str((hud.get("_level_label") as Label).text) == "Level 7   AC 31", "beside the level and armour")
	var player_panel: PanelContainer = name_label.get_parent().get_parent().get_parent() as PanelContainer
	check(player_panel != null and player_panel.get_theme_stylebox("panel") is StyleBoxTexture, "the player frame is drawn")
	check((hud.get("_hp") as ProgressBar).get_theme_stylebox("fill") is StyleBoxTexture, "with drawn bars")
	hud.call("set_target", "an ember rat", 3, 5, 40, 1)
	var jewel: TextureRect = hud.get("_target_jewel") as TextureRect
	check(jewel != null and jewel.texture != null and Color(hud.call("target_con_color")) == Hud.CON_COLORS[5], "the target's jewel shows its con (red)")
	check((hud.get("_target_panel") as PanelContainer).get_theme_stylebox("panel") is StyleBoxTexture, "the target frame is drawn")
	var talk: Button = hud.get("_target_train") as Button
	check(not talk.visible, "a monster has no Talk button")
	hud.call("set_target", "an Emberhold townsman", 5, 3, 100, 1, true)
	check(talk.visible, "a townsperson has one: a hail (Phase 37)")
	hud.call("set_target", "Duskrunner", 25, 3, 100, Hud.KIND_NPC, false, true)
	check(talk.visible and talk.text == "Look it over (T)", "a mount for sale is looked over (Phase 50)")
	hud.call("set_target", "Stablemaster Doran Pike", 30, 3, 100, Hud.KIND_NPC)
	check(talk.visible and talk.text == "Talk (T)", "its keeper is talked to")
	hud.call("set_target", "an ember rat", 3, 5, 40, 1)
	var tray: PanelContainer = hud.get("_hotbar_tray") as PanelContainer
	check(tray.get_theme_stylebox("panel") is StyleBoxTexture, "the hotbar sits in a drawn tray")
	await process_frame
	check(Rect2(Vector2.ZERO, screen.size).encloses(tray.get_global_rect()), "inside the screen (%s)" % tray.get_global_rect())
	var slot: Panel = (hud.get("slots") as Array)[0] as Panel
	slot.call("show_state", 0.0, 0.0, true)
	var lit_box: StyleBox = slot.get_theme_stylebox("panel")
	slot.call("show_state", 5.0, 10.0, false)
	check(lit_box is StyleBoxTexture and slot.get_theme_stylebox("panel") != lit_box and bool(slot.get("lit")) == false, "a slot glows while auto-attack is on, and not after")
	check(is_equal_approx(float(slot.call("cooldown_fraction")), 0.5), "a cooldown half run sweeps half the slot")
	slot.call("show_state", 0.00001, 10.0, false)
	slot.call("show_state", 0.0, 10.0, false)
	check(float(slot.call("cooldown_fraction")) == 0.0, "and none once ready, however small its last moment")
	screen.queue_free()
	# A spell gem: a drawn socket, a school ring and a round sweep.
	var gem: Panel = GemSlot.new()
	root.add_child(gem)
	await process_frame
	check(gem.get_theme_stylebox("panel") is StyleBoxTexture and gem.get_node_or_null("Ring") != null, "a spell gem is a drawn socket with a school ring")
	var sweep: Control = gem.get_node("Sweep") as Control
	gem.call("show_state", 3.0, 4.0, false)
	check(bool(sweep.get("circle")) and is_equal_approx(float(sweep.get("fraction")), 0.75), "its recast sweep is round")
	gem.queue_free()
	# The minimap's bezel lies outside the map, which keeps its size.
	var wui: Control = WorldUi.new()
	var wscreen: Control = Control.new()
	wscreen.size = Vector2(1280, 720)
	root.add_child(wscreen)
	wscreen.add_child(wui)
	await process_frame
	var mm: Control = wui.get("_minimap") as Control
	var view: Control = wui.get("_minimap_view") as Control
	var rim: float = UIArt.minimap_rim()
	check(mm.get_node_or_null("Bezel") != null and view.get_parent() == mm and rim > 0.0, "the minimap sits in a bezel")
	check(view.size == Vector2(WorldUi.MINIMAP_SIZE, WorldUi.MINIMAP_SIZE) and is_equal_approx(mm.size.x, WorldUi.MINIMAP_SIZE + rim * 2.0), "the map keeps its size inside it")
	check(Rect2(Vector2.ZERO, wscreen.size).encloses(mm.get_global_rect()), "on the screen")
	wscreen.queue_free()
	# The chat window takes the HUD frame.
	var chat: PanelContainer = ChatWindow.new()
	chat.set("offline", true)
	root.add_child(chat)
	await process_frame
	check(chat.get_theme_stylebox("panel") is StyleBoxTexture, "the chat window is drawn")
	chat.queue_free()
	await process_frame


## Every spell, ability and item resolves to an icon file; the theme builds.
func _test_icons_and_theme() -> void:
	section("icons and theme")
	const Icons := preload("res://scripts/ui/icons.gd")
	const GameTheme := preload("res://scripts/ui/game_theme.gd")
	var Effects := preload("res://scripts/world/effects.gd")
	var EnvironmentArt := preload("res://scripts/world/environment_art.gd")
	var missing: Array[String] = []
	for spell_name: Variant in (Effects.data().get("by_name", {}) as Dictionary).keys():
		var icon: Array = Icons.for_spell(str(spell_name))
		if icon.is_empty() or Icons.texture(str(icon[0])) == null:
			missing.append(str(spell_name))
	check(missing.is_empty(), "every spell and ability has an icon (missing: %s)" % ", ".join(missing.slice(0, 5)))
	var missing_items: Array[String] = []
	for id: Variant in (ItemDb.data().get("items", {}) as Dictionary).keys():
		var icon: Array = Icons.for_item(ItemDb.item(str(id)))
		if Icons.texture(str(icon[0])) == null:
			missing_items.append(str(id))
	check(missing_items.is_empty(), "every item has an icon (missing: %s)" % ", ".join(missing_items.slice(0, 5)))
	check(str(Icons.for_item(ItemDb.item("staff_t3"))[0]) == "staff" and str(Icons.for_item(ItemDb.item("cloth_t1_chest"))[0]) == "chest", "staves and chest pieces get their own icons")
	check(str(Icons.for_spell("Ember Dart")[0]) == "nuke", "a nuke gets the bolt")
	# Graphics quality scales the art systems.
	var st: Node = root.get_node_or_null("/root/Settings")
	if st != null:
		var before: String = str(st.get("quality"))
		st.set("quality", "low")
		st.call("apply_quality")
		check(is_equal_approx(EnvironmentArt.density_scale, 0.0) and Effects.density < 0.5, "Low turns clutter off and thins effects")
		st.set("quality", "high")
		st.call("apply_quality")
		check(is_equal_approx(EnvironmentArt.density_scale, 1.0) and is_equal_approx(Effects.density, 1.0), "High restores them")
		st.set("quality", before)
		st.call("apply_quality")
		# Phase 38: bubbles follow the saved choice, or a run-only override that is never written out.
		var was: Array = [st.get("bubbles"), st.get("bubbles_forced")]
		st.set("bubbles", false)
		st.set("bubbles_forced", false)
		check(not bool(st.call("bubbles_on")), "speech bubbles can be turned off")
		st.set("bubbles_forced", true)
		check(bool(st.call("bubbles_on")), "the autotest's override turns them on")
		var cfg: ConfigFile = st.call("to_config") as ConfigFile
		check(cfg.get_value("interface", "bubbles", true) == false and not cfg.has_section_key("interface", "bubbles_forced"),
			"saving keeps the player's own choice, not the override")
		st.set("bubbles", was[0])
		st.set("bubbles_forced", was[1])
	var t: Theme = GameTheme.build()
	check(t.has_stylebox("panel", "PanelContainer") and t.has_stylebox("normal", "Button"), "the UI theme builds panels and buttons")


## The Credits screen lists every asset row of ASSETS.md, each Polyfork model, and the licence texts.
func _test_credits() -> void:
	section("credits")
	const CreditsWindow := preload("res://scripts/ui/credits_window.gd")
	var d: Dictionary = CreditsWindow.data()
	check((d.get("assets", []) as Array).size() >= 20, "the asset list loads (%d rows)" % (d.get("assets", []) as Array).size())
	check((d.get("model_credits", []) as Array).size() >= 190, "every Polyfork model has a credit line (%d)" % (d.get("model_credits", []) as Array).size())
	var lic: Dictionary = d.get("licenses", {}) as Dictionary
	for pack: String in ["polyfork", "polyfork_animals", "folk", "env"]:
		check(str(lic.get("Notice: " + pack, "")).contains("CC BY 4.0"), "the notice of the models in %s is there" % pack)
	check(lic.has("CC-BY-4.0") and lic.has("CC0-1.0") and lic.has("Godot-LICENSE") and str(lic["CC-BY-4.0"]).contains("Attribution 4.0"), "the licence texts are bundled")
	var w: CreditsWindow = CreditsWindow.new()
	root.add_child(w)
	await process_frame
	check(w.get_child_count() > 0, "the credits window builds")
	w.queue_free()


func _test_facing() -> void:
	section("facing")
	var cv: CharacterVisual = _add(VisualLibrary.mob_look("rat"))
	await process_frame
	cv.step(0.05, 0.0, false, 0.0, NAN)
	check(near(cv.rotation.y, 0.0), "faces its root yaw")
	for i: int in range(5):
		cv.step(0.016, 0.0, false, 0.0, PI / 2.0)
	check(cv.rotation.y > 0.1 and cv.rotation.y < PI / 2.0 - 0.05, "turns toward a target smoothly, not instantly")
	for i: int in range(120):
		cv.step(0.016, 0.0, false, 0.0, PI / 2.0)
	check(near(cv.rotation.y, PI / 2.0, 0.02), "ends up facing the target")
	for i: int in range(120):
		cv.step(0.016, 4.0, false, 0.0, PI / 2.0)
	check(near(cv.rotation.y, 0.0, 0.02), "moving faces the way it moves, not the target")
	cv.queue_free()


## Phase 75: what may be chosen, and that a head is there for every choice.
func _test_looks() -> void:
	section("looks")
	var parts: Array[int] = [4, 2, 0, 1, 3, 11, 7]
	check(HeadMesh.pack(parts) == 0x7B31024 and HeadMesh.unpack(0x7B31024) == parts, "a look is packed as the server packs it")
	check(HeadMesh.unpack(0).max() == 0, "nothing chosen is the first of everything")
	var missing: Array[String] = []
	for race: String in (VisualLibrary.data()["races"] as Dictionary):
		for g: int in range(2):
			var people: String = HeadMesh.people_of(race, g)
			if not HeadMesh.has_heads(people):
				missing.append(people)
				continue
			for f: int in range(HeadMesh.many(people, HeadMesh.FACE)):
				if HeadMesh._part(people, "face:%d" % f).is_empty() or HeadMesh.socket(people, "mask:%d" % f, Vector3(0, 1.6, 0)).is_empty():
					missing.append("%s face %d" % [people, f])
			for i: int in range(HeadMesh.many(people, HeadMesh.HAIR)):
				var style: String = str(((HeadMesh._choices[people] as Dictionary)["hair"] as Array)[i][0])
				if not style in ["shorn", "bald"] and HeadMesh._part(people, "hair:" + style).is_empty():
					missing.append("%s hair %d" % [people, i])
			check(HeadMesh.colours(people, 0).size() <= HeadMesh.STRIP, "%s: the colours fit their strip" % people)
			check(HeadMesh.many(people, HeadMesh.BEARD) == 0 or g == 1, "%s: beards are for men" % people)
	check(missing.is_empty(), "every people has its heads (missing: %s)" % ", ".join(missing))
	check(not HeadMesh.has_heads("nobody_male"), "an unknown people has none")
	check(HeadMesh.mesh_for("highlander_male", 0xFFFFFFF, true, true) != null, "a look beyond the lists still has a head")
	var plain: ArrayMesh = HeadMesh.mesh_for("highlander_male", 0x500000, true, true)
	check(plain == HeadMesh.mesh_for("highlander_male", 0x300000, true, true), "another colour of hair is the same mesh")
	check(HeadMesh.material_for("highlander_male", 0x500000) != HeadMesh.material_for("highlander_male", 0x300000), "in other paint")
	var rng: RandomNumberGenerator = RandomNumberGenerator.new()
	rng.seed = 75
	var fine: bool = true
	for i: int in range(200):
		var c: Array[int] = HeadMesh.unpack(HeadMesh.random_look("deepkin_male", rng))
		for part: int in range(HeadMesh.PARTS):
			fine = fine and c[part] < maxi(1, HeadMesh.many("deepkin_male", part))
	check(fine, "a surprise is always something one may choose")


## The mesh nodes of a visual that show, by name.
func _seen(cv: CharacterVisual) -> Array[String]:
	var out: Array[String] = []
	for n: Node in cv.find_children("*", "MeshInstance3D", true, false):
		if (n as MeshInstance3D).is_visible_in_tree():
			out.append(str(n.name))
	return out


func _corners(cv: CharacterVisual, mesh_name: String) -> int:
	var mi: MeshInstance3D = cv.find_child(mesh_name, true, false) as MeshInstance3D
	return (mi.mesh.surface_get_arrays(0)[Mesh.ARRAY_VERTEX] as PackedVector3Array).size() if mi != null and mi.mesh != null else 0


func _test_chosen_heads() -> void:
	section("chosen heads")
	var built: Dictionary = {}
	for race: String in (VisualLibrary.data()["races"] as Dictionary):
		for g: int in range(2):
			for cls: String in ["warrior", "ranger", "rogue", "wizard"]:
				var look: Dictionary = VisualLibrary.player_look(race, g, cls, {}, 0x0010011)
				var id: String = str((look["model"] as Dictionary)["id"])
				if built.has(id):
					continue
				built[id] = true
				var cv: CharacterVisual = _add(look)
				await process_frame
				var seen: Array[String] = _seen(cv)
				check(seen.has("ChosenHead"), "%s: the chosen head is on" % id)
				var left: Array = ArmorMesh.head_garments(id).filter(func(n: String) -> bool: return seen.has(n))
				check(left.is_empty() and not seen.has("garment-hair") and not seen.has("garment-beard"), "%s: and nothing of the old one %s" % [id, left])
				var head: MeshInstance3D = cv.find_child("ChosenHead", true, false) as MeshInstance3D
				var sk: Skeleton3D = cv.skeleton()
				check(head != null and head.skin != null and head.get_node_or_null(head.skeleton) == sk, "%s: it moves with the body" % id)
				cv.queue_free()
	check(built.size() >= 30, "on every body (%d)" % built.size())

	var bare: CharacterVisual = _add(VisualLibrary.player_look("highlander", 1, "warrior", {}, 0x0000660))
	var capped: CharacterVisual = _add(VisualLibrary.player_look("highlander", 1, "warrior", {"head": "leather_t1_head"}, 0x0000660))
	var veiled: CharacterVisual = _add(VisualLibrary.player_look("highlander", 1, "warrior", {"face": "mystic_face_t1"}, 0x0000660))
	var masked: CharacterVisual = _add(VisualLibrary.player_look("highlander", 1, "warrior", {"face": "martial_face_t1"}, 0x0000660))
	var closed: CharacterVisual = _add(VisualLibrary.player_look("highlander", 1, "warrior", {"head": "plate_t8_head", "face": "martial_face_t1"}, 0x0000660))
	var helmed: CharacterVisual = _add(VisualLibrary.player_look("highlander", 1, "warrior", {"head": "plate_t8_head"}, 0x0000660))
	await process_frame
	var whole: int = _corners(bare, "ChosenHead")
	check(_corners(capped, "ChosenHead") < whole, "the hair goes under a cap")
	check(_corners(veiled, "ChosenHead") < whole and _corners(veiled, "ChosenHead") > _corners(closed, "ChosenHead"), "a beard under a veil, but not the hair")
	check(_corners(masked, "ChosenHead") == whole, "a half-mask hides neither")
	check(_corners(masked, "WornArmor") > 0 and _corners(veiled, "WornArmor") > 0, "and both show")
	check(_corners(closed, "WornArmor") == _corners(helmed, "WornArmor"), "no mask is drawn in a closed helmet")
	for cv: CharacterVisual in [bare, capped, veiled, masked, closed, helmed]:
		cv.queue_free()

	# The body takes the colour of the face, with what bare skin its garments had.
	var dark: CharacterVisual = _add(VisualLibrary.player_look("vaelith", 1, "warrior", {}, 0x0050000))
	await process_frame
	var skin: Color = HeadMesh.choice_colour("vaelith_male", HeadMesh.SKIN, 5).srgb_to_linear()
	var body: MeshInstance3D = dark.find_child("body", true, false) as MeshInstance3D
	var same: int = 0
	for s: int in range(body.mesh.get_surface_count()):
		for c: Color in (body.mesh.surface_get_arrays(s)[Mesh.ARRAY_COLOR] as PackedColorArray):
			if absf(c.r - skin.r) < 0.02 and absf(c.g - skin.g) < 0.02 and absf(c.b - skin.b) < 0.02:
				same += 1
	check(same > 100, "the hands are the colour of the face")
	dark.queue_free()

	# Creatures and townsfolk keep the heads they were made with.
	var npc: CharacterVisual = _add(VisualLibrary.mob_look("folk_human_woman_cloth"))
	await process_frame
	check(not _seen(npc).has("ChosenHead"), "a townswoman has her own head")
	npc.queue_free()

	# Someone who has been to the barber.
	var spawn: Dictionary = {"entity_id": 9, "kind": 0, "name": "Oda", "race": "highlander", "class_id": "warrior", "level": 5, "x": 0.0, "y": 0.0, "z": 0.0,
		"yaw": 0.0, "hp_pct": 100, "flags": 0, "scale": 1.0, "gender": 0, "flags2": 0, "model": "", "owner_id": 0, "look": 0x10}
	for slot: String in VisualLibrary.GEAR_SLOTS:
		spawn[slot] = ""
	var r: RemoteEntity = RemoteEntity.new()
	r.setup(spawn, 0.0)
	root.add_child(r)
	await process_frame
	var before: Node = r.visual
	r.set_chosen_look(0x10)
	check(r.visual == before, "the same look builds nothing anew")
	r.set_chosen_look(0x31)
	check(r.visual != before and r.chosen_look == 0x31, "another look shows at once")
	r.queue_free()


func _test_look_windows() -> void:
	section("look windows")
	var chooser: LookChooser = LookChooser.new()
	root.add_child(chooser)
	await process_frame
	var told: Array[int] = []
	chooser.changed.connect(func(l: int) -> void: told.append(l))
	chooser.set_people("highlander", 1)
	chooser.turn(HeadMesh.FACE, -1)
	check(HeadMesh.unpack(chooser.look)[HeadMesh.FACE] == HeadMesh.many("highlander_male", HeadMesh.FACE) - 1, "before the first face comes the last")
	chooser.turn(HeadMesh.FACE, 1)
	check(chooser.look == 0, "and round again")
	chooser.choose(HeadMesh.EYES, 3)
	check(HeadMesh.unpack(chooser.look)[HeadMesh.EYES] == 3 and told.size() >= 3 and told[-1] == chooser.look, "each choice is told")
	chooser.set_people("highlander", 0)
	check(chooser.look == 0, "another people begins with the first of each")
	chooser.queue_free()

	var barber: BarberUi = BarberUi.new()
	root.add_child(barber)
	await process_frame
	barber.self_source = func() -> Dictionary: return {"race": "deepkin", "gender": 1, "class_id": "cleric", "equipment": {}}
	var asked: Array = []
	barber.restyle_chosen.connect(func(npc: int, l: int, cost: int) -> void: asked.append([npc, l, cost]))
	check(not barber.window_wanted(), "no barber's window comes unasked")
	barber.wanted = true
	check(barber.window_wanted(), "but the one asked for does")
	var msg: Dictionary = {"npc_id": 7, "name": "Hulda", "text": "Sit.", "free": 1, "cost": 700, "look": 0x20}
	barber.show_window(msg)
	check(barber.any_window_open() and barber.chooser.look == 0x20, "it opens on how we look now")
	check(barber._pay.disabled, "with nothing to pay for")
	barber.chooser.choose(HeadMesh.HAIR, 4)
	check(not barber._pay.disabled, "until something is chosen")
	barber._pay.pressed.emit()
	check(asked == [[7, 0x40, 0]], "a free visit is asked for at no cost")
	msg["free"] = 0
	barber.show_window(msg)
	check(barber.chooser.look == 0x40, "a new price keeps what was chosen")
	barber._pay.pressed.emit()
	check(asked[-1] == [7, 0x40, 700], "and is agreed to")
	var off: float = 0.0
	for race: String in (VisualLibrary.data()["races"] as Dictionary):  # (some bodies are drawn larger or smaller than they are made)
		for g: int in range(2):
			for cls: String in ["warrior", "ranger", "cleric", "wizard"]:
				barber.preview.show_character(race, g, cls, {}, 0x1)
				var sk: Skeleton3D = barber.preview.visual.skeleton()
				var head: Vector3 = barber.preview.visual.global_transform.affine_inverse() * sk.global_transform * sk.get_bone_global_rest(sk.find_bone("Head")).origin
				off = maxf(off, absf(barber.preview._face_height() - 0.09 - head.y))
	check(off < 0.03, "a close-up is aimed at the face of every body (%.3f m off)" % off)
	barber.close_windows()
	check(not barber.any_window_open() and barber.preview.visual == null, "closed, nothing turns behind it")
	barber.queue_free()


## Phase 86: homes, and the furniture in them.
func _test_homes() -> void:
	section("homes")
	var placements: Dictionary = JSON.parse_string(FileAccess.get_file_as_string("res://tests/placements.json"))
	for h: Dictionary in RoomRules.doc()["homes"]:
		var id: String = str(h["id"])
		var z: ZoneData = ZoneData.new()
		check(z.load_home(id, "home:7:1", "Aldric's home") and z.loaded and z.kind == "hall", "%s is laid out" % id)
		check(z.layout_hash() == int(PINNED_HOMES[id]), "%s lays out as the server does (got %d)" % [id, z.layout_hash()])
		var place: Node3D = Node3D.new()
		root.add_child(place)
		ZoneBuilder.build(place, z)
		check((place.get_node("HallView") as Node3D).get_node_or_null("Room") != null and place.get_node_or_null("WayOut") != null, "with its room and a way out")
		place.queue_free()
		var solid: Vector2i = Vector2i(z.geom.circles.size(), z.geom.boxes.size())
		var pieces: Array = []
		var wrong: Array = []
		var stood: int = 0
		for row: Array in placements[id]:
			var item: String = str(row[0])
			if item == "":
				pieces = []
				continue
			var x: float = float(row[1]) / 100.0
			var at: float = float(row[2]) / 100.0
			var turn: int = int(row[3])
			var why: String = ""
			if str(RoomRules.def_of(item).get("place", "")) == "wall":
				var on: Dictionary = RoomRules.hang(RoomRules.hangings(z), RoomRules.def_of(item), x, at)
				if on.is_empty():
					why = "That hangs on a wall. There is none near enough with room for it."
				else:
					x = float(on["x"])
					at = float(on["z"])
					turn = int(on["turn"])
			if why == "":
				why = RoomRules.trouble(z, solid, pieces, item, x, at, turn, 0, PackedVector2Array())
			if row.size() == 5:  # the server would not have it (whether the door is shut off is for it alone to say)
				if why != str(row[4]) and not (why == "" and str(row[4]).begins_with("That would shut off")):
					wrong.append([row, why])
				continue
			stood += 1
			if why != "" or absf(x * 100.0 - float(row[5])) > 1.0 or absf(at * 100.0 - float(row[6])) > 1.0 or turn != int(row[7]):
				wrong.append([row, why, x, at, turn])
			pieces.append({"uid": int(row[4]), "item": item, "x": float(row[5]) / 100.0, "y": float(row[8]) / 100.0, "z": float(row[6]) / 100.0, "turn": int(row[7])})
		check(wrong.is_empty() and stood > 10, "%s: furniture stands where the server lets it (%d stood; %d answers differ: %s)" % [id, stood, wrong.size(), wrong.slice(0, 3)])
	check(not ZoneData.new().load_home("castle", "home:1:9", "?") and LoadingScreen.subtitle({"home": "garret"}) == "Home", "a home we do not know is not guessed at")
	section("furniture")
	var kinds: Dictionary = RoomView.meshes()
	var short: Array = []
	for f: Dictionary in RoomRules.doc()["furniture"]:
		var item: String = str(f["item"])
		if not kinds.has(item) or str(IconsLib.for_item(ItemDb.item(item))[0]) != "piece:%d" % RoomRules.order_of(item) or IconsLib.texture(str(IconsLib.for_item(ItemDb.item(item))[0])) == null or ItemDb.furniture_lines(item).is_empty():
			short.append(item)
	check(short.is_empty() and kinds.size() == (RoomRules.doc()["furniture"] as Array).size(), "every piece has its model, its picture and its words (%s)" % [short])
	var zone: ZoneData = ZoneData.new()
	zone.load_home("townhouse", "home:7:3", "Aldric's home")
	var boxes: int = zone.geom.boxes.size()
	var me: Node3D = Node3D.new()
	root.add_child(me)
	var view: RoomView = RoomView.new()
	view.setup(zone, me)
	root.add_child(view)
	var spawn: Dictionary = zone.hall["zone"]["safe_spawn"]
	me.position = Vector3(float(spawn["x"]), 0.0, float(spawn["z"]))
	var sent: Array = []
	view.furnish.connect(func(f: Dictionary) -> void: sent.append(f))
	var refusals: Array = []
	view.refused.connect(func(why: String) -> void: refusals.append(why))
	# A table, a candle on it and a picture, out of what the server wrote down; and a trophy.
	var table: Array = []
	for row: Array in placements["townhouse"]:
		if row.size() > 5 and float(RoomRules.def_of(str(row[0])).get("top", 0.0)) >= RoomRules.TABLE_HIGH and table.is_empty():
			table = row
	var high: int = roundi(float(RoomRules.def_of(str(table[0]))["top"]) * 100.0)
	var state: Dictionary = {"owner": "Aldric", "may": true, "may_take": true, "door": 1, "most": 90, "crate_most": 60, "holds": 12, "items": [str(table[0]), "table_candle", "trophy:rattle_crown", "small_chest"],
		"pieces": [{"uid": 1, "item": 0, "x": table[5], "y": 0, "z": table[6], "turn": table[7]}, {"uid": 2, "item": 1, "x": table[5], "y": high, "z": table[6], "turn": 0}],
		"crate": [{"item_id": "table_candle", "count": 2}], "trophies": ["rattle_crown"]}
	view.show_state(state)
	check(view.pieces.size() == 2 and zone.geom.boxes.size() + zone.geom.circles.size() > boxes, "what stands in the room is in our way")
	check(absf((view.get_node("Piece2") as Node3D).position.y - high / 100.0) < 0.02 and view._lamps.size() == 1, "a candle stands on the table, and is lit")
	var top: Vector3 = Vector3(float(table[5]) / 100.0, float(high) / 100.0, float(table[6]) / 100.0)
	check(view.piece_at(top + Vector3(0.0, 1.5, 0.0), Vector3.DOWN) == 2, "the piece under the mouse is found")
	# Moved a hair, the table takes its candle along: that is not in its way.
	view.take_up(2, str(table[0]), 0, 1)
	check(not (view.get_node("Piece1") as Node3D).visible, "a piece taken up is where the mouse is, not where it stood")
	view.aim(Vector3(top.x, 3.0, top.z), Vector3.DOWN)
	check(str(view._spot["why"]) == "", "a table may be put back under its candle (%s)" % str(view._spot["why"]))
	view.turn_held(-1)
	view.turn_held(1)
	check(view.set_down() and sent.size() == 1 and int(sent[0]["act"]) == 2 and int(sent[0]["uid"]) == 1 and absi(int(sent[0]["x"]) - int(table[5])) <= 1 and int(sent[0]["turn"]) == int(table[7]), "and is asked for where it was set down (%s)" % [sent])
	check(view.held.is_empty() and (view.get_node("Piece1") as Node3D).visible, "with that it is out of our hands")
	sent.clear()
	view.take_up(1, "table_candle")
	view.aim(Vector3(top.x, 3.0, top.z), Vector3.DOWN)
	check(str(view._spot["why"]) != "" and absf(float(view._spot["y"]) - top.y) < 0.02 and not view.set_down() and refusals.size() == 1 and sent.is_empty(), "two candles do not stand in one place")
	check(view.key(KEY_ESCAPE) and view.held.is_empty() and not view.key(KEY_ESCAPE), "Escape lets go, and then is anybody's again")
	view.take_up(6, "trophy:rattle_crown")
	view.aim(Vector3(me.position.x, 3.0, me.position.z), Vector3.DOWN)
	check(str(view._spot["why"]) != "" and view._ghost.get_child_count() == 2, "a trophy comes with its plinth, and not inside the door")
	state["pieces"] = []
	state["may"] = false
	view.show_state(state)
	check(view.held.is_empty() and view.get_node_or_null("Piece1") == null and zone.geom.boxes.size() == boxes and view._lamps.is_empty(), "taken out of the room, nothing of it is left")
	view.take_up(1, "table_candle")
	check(view.held.is_empty(), "who may not furnish takes nothing up")
	state["pieces"] = [{"uid": 9, "item": 3, "x": roundi(me.position.x * 100.0) + 150, "y": 0, "z": roundi(me.position.z * 100.0), "turn": 0}]
	view.show_state(state)
	check(view.chest_near() == 9 and view.chest_near(9) == 9 and view.chest_near(8) == 0, "a chest beside us can be opened")
	me.position.z -= 9.0
	check(view.chest_near() == 0, "one across the room cannot")
	state["holds"] = 0
	me.position.z += 9.0
	view.show_state(state)
	check(view.chest_near() == 0, "nor one that is not ours")
	# From the front room, at the wall between it and the rooms behind: the picture hangs on this side of it.
	state["may"] = true
	state["pieces"] = []
	view.show_state(state)
	view.take_up(1, "sea_painting")
	view.aim(Vector3(0.0, 2.0, 5.0), Vector3(0.0, -0.05, -1.0).normalized())
	check(str(view._spot["why"]) == "" and absf(float(view._spot["z"]) + 2.85) < 0.1 and int(view._spot["turn"]) == 12, "a picture goes on the wall one points at, also inside a home (%s)" % [view._spot])
	view.let_go()
	view.queue_free()
	me.queue_free()
	section("the deed-keeper")
	var ui: HomeUi = HomeUi.new()
	ui.pack = func() -> Array: return [{"code": 0x102, "item_id": "table_candle", "count": 3}]
	ui.make_slot = func(code: int) -> Control:
		var s: Panel = ItemSlot.new()
		s.set("role", "chest")
		s.set("code", code)
		return s
	root.add_child(ui)
	var asked: Array = []
	ui.acted.connect(func(act: int, npc: int, what: String, value: int) -> void: asked.append([act, npc, what, value]))
	check(not ui.window_wanted() and not ui.any_window_open(), "no window comes unasked")
	var msg: Dictionary = {"npc_id": 4, "name": "Odda", "text": "A roof of your own?", "home": "", "door": 0, "pieces": 0, "stored": 0, "guests": [{"owner": "Brenna", "home": "cottage", "inside": 2}]}
	ui.show_window(msg.duplicate())
	check(ui._homes.get_child_count() == 3 and not ui._go.visible and not ui._door_row.visible and ui._mine.text.contains("no rent"), "without a home there are three to choose from")
	(ui._guests.get_child(0).get_child(1) as Button).pressed.emit()
	check(asked == [[1, 4, "Brenna", 0]], "and others to visit")
	asked.clear()
	var buy: Button = ui._homes.get_child(1).get_child(1) as Button
	buy.pressed.emit()
	buy.pressed.emit()
	check(asked.is_empty() and buy.text.begins_with("Spend"), "a double click does not buy a home")
	(ui._homes.get_child(0).get_child(1) as Button).pressed.emit()
	check(buy.text == "Buy", "asking about another forgets the first")
	buy.pressed.emit()
	ui._sure_ms -= 1000
	buy.pressed.emit()
	check(asked == [[3, 4, "cottage", 0]], "a second thought does")
	asked.clear()
	msg.merge({"home": "cottage", "door": 2, "pieces": 1, "stored": 2, "guests": []}, true)
	ui.show_window(msg.duplicate())
	check(ui._go.visible and ui._door.selected == 2 and ui._homes.get_child_count() == 2, "with one, only a larger one is offered")
	check(HomeUi.price(RoomRules.home_row("townhouse"), "cottage") == int(RoomRules.home_row("townhouse")["cost"]) - int(RoomRules.home_row("cottage")["cost"]), "less what the first one cost")
	check(ui._mine.text.contains("1 piece of furniture stands in it. Its chests hold 2 stacks."), ui._mine.text)
	ui._go.pressed.emit()
	ui._door.item_selected.emit(3)
	check(asked == [[0, 4, "", 0], [4, 4, "", 3]], "one goes in, or says who may")
	section("furnishing")
	var edits: Array = []
	ui.editing.connect(func(on: bool) -> void: edits.append(on))
	var took: Array = []
	ui.taken_up.connect(func(act: int, item: String, slot: int) -> void: took.append([act, item, slot]))
	var puts: Array = []
	ui.furnish.connect(func(f: Dictionary) -> void: puts.append([f["act"], f["item_id"], f["slot"]]))
	ui.at_home = true
	state["may"] = false
	ui.show_room(state)
	check(not ui._open.visible, "a guest furnishes nothing")
	state["may"] = true
	ui.show_room(state)
	check(ui._open.visible and not ui.is_editing(), "whose room it is may")
	ui._open.pressed.emit()
	check(ui.is_editing() and edits == [true] and not ui._open.visible and ui._room_door_row.visible, "the panel opens")
	var names: Array = []
	for row: Node in ui._rows.get_children():
		for b: Node in row.get_children():
			if b is Button:
				names.append((b as Button).text)
				(b as Button).pressed.emit()
	check(names == ["Place", "Put away", "Place", "To pack", "Place"], "with what is in the pack, what is put away and what was won (%s)" % [names])
	check(took == [[0, "table_candle", 0x102], [1, "table_candle", 0], [6, "trophy:rattle_crown", 0]] and puts == [[5, "table_candle", 0x102], [4, "table_candle", 0]], "each asks for its own thing (%s, %s)" % [took, puts])
	ui.set_holding("table_candle")
	check(ui._hint.text.contains("wheel"), "how it is turned is said when it matters")
	check(HomeUi.piece_name("trophy:rattle_crown") != "trophy:rattle_crown", "a trophy has a name")
	section("a chest")
	var shut: Array = []
	ui.chest_shut.connect(func() -> void: shut.append(1))
	ui.show_store({"places": 12, "items": [{"slot": 3, "item_id": "table_candle", "count": 2}]})
	check(ui.is_chest_open() and ui._grid.get_child_count() == 12 and str(ui._grid.get_child(3).get("item_id")) == "table_candle", "what is in it is seen")
	ui.show_store({"places": 4, "items": []})
	check(not (ui._grid.get_child(11) as Control).visible and str(ui._grid.get_child(3).get("item_id")) == "", "and what is no longer in it is not")
	ui.show_store({"places": 0, "items": []})
	check(not ui.is_chest_open() and shut.is_empty(), "the server shuts it")
	ui.show_store({"places": 4, "items": []})
	ui.close_windows()
	check(shut.size() == 1 and not ui.any_window_open() and edits[-1] == false, "and so do we")
	ui.queue_free()
	var bag: ItemUi = ItemUi.new()
	root.add_child(bag)
	var moves: Array = []
	bag.chest_move.connect(func(d: bool, c: int, id: String, n: int) -> void: moves.append([d, c, id, n]))
	bag.place_furniture.connect(func(c: int, id: String) -> void: moves.append([c, id]))
	bag.items = {0x102: {"item_id": "table_candle", "count": 3, "expires_ms": 0}}
	check(bag.furniture() == [{"code": 0x102, "item_id": "table_candle", "count": 3}], "the furniture we carry is known")
	var sq: Control = bag._slot("inv", 0x102)
	sq.call("set_item", "table_candle", 3)
	bag.may_furnish = func() -> bool: return true
	bag._on_used(sq)
	bag.chest_open = func() -> bool: return true
	bag._on_used(sq)
	var box: Control = bag._slot("chest", 5)
	box.call("set_item", "table_candle", 1)
	bag._on_used(box)
	bag._on_dropped({"kind": "item", "code": 0x102, "item_id": "table_candle", "count": 1, "source": "inv"}, box)
	bag._on_dropped({"kind": "item", "code": 5, "item_id": "table_candle", "count": 1, "source": "chest"}, sq)
	check(moves == [[0x102, "table_candle"], [true, 0x102, "table_candle", 0], [false, 5, "table_candle", 0], [true, 0x102, "table_candle", 1], [false, 5, "table_candle", 1]], "right-click and drag go where they should (%s)" % [moves])
	sq.free()
	box.free()
	bag.queue_free()


## Phase 77: guild halls and crests.
func _test_halls() -> void:
	section("crests")
	var parts: Dictionary = {"pattern": 4, "symbol": 7, "field": 9, "second": 1, "mark": 2}
	var crest: int = Crest.pack(parts)
	check(crest == (1 << 31) + 4 + (7 << 4) + (9 << 10) + (1 << 14) + (2 << 18) and Crest.unpack(crest) == parts, "a crest is packed as the server reads it")
	check(Crest.known(crest) and not Crest.known(0) and not Crest.known(crest & ~(1 << 31)), "and is there or not")
	check(not Crest.known(Crest.pack({"symbol": Crest.list("symbols").size()})) and Crest.texture(Crest.pack({"pattern": 15})) == null, "one of parts we do not know is not drawn")
	var img: Image = Crest.texture(crest).get_image()
	check(img.get_pixel(2, 2).a == 0.0 and img.get_pixel(64, 8).a == 1.0, "a shield is cut out of it")
	check(img.get_pixel(64, 8).is_equal_approx(Crest.colour(9)), "in the colour of its cloth")
	check(Crest.texture(crest) == Crest.texture(crest) and Crest.texture(crest, Crest.BANNER, 2).get_height() == 2 * Crest.CELL, "drawn once, and again as a banner")
	var seen: Dictionary = {}
	for i: int in range(Crest.list("patterns").size()):
		seen[Crest.texture(Crest.pack({"pattern": i, "field": 1, "second": 5, "mark": 2})).get_image().get_data().hex_encode().hash()] = true
	for i: int in range(1, Crest.list("symbols").size()):
		seen[Crest.texture(Crest.pack({"symbol": i, "field": 1, "second": 5, "mark": 2})).get_image().get_data().hex_encode().hash()] = true
	check(seen.size() == Crest.list("patterns").size() + Crest.list("symbols").size() - 1, "every pattern and every symbol looks like itself")
	section("a crest on a cloak")
	var v: CharacterVisual = CharacterVisual.new()
	var worn: Dictionary = {"main_hand": "", "off_hand": "", "ranged": "", "chest": "", "head": "", "back": "martial_back_t5"}
	v.set_crest(crest)
	v.build(VisualLibrary.player_look("highlander", 1, "paladin", worn))
	root.add_child(v)
	v.set_crest(crest)
	var patch: MeshInstance3D = v.find_child("Crest", true, false) as MeshInstance3D
	check(patch != null and patch.mesh != null, "it is sewn on")
	if patch != null:
		var box: AABB = patch.mesh.get_aabb()
		check(box.get_center().z < -0.1 and box.size.x > 0.15 and box.size.y > 0.15 and box.size.y < 0.6, "behind the wearer, as large as a back (%s)" % box)
		check(patch.skin == (v.find_child("WornArmor", true, false) as MeshInstance3D).skin, "and swings with the cloak")
	v.set_crest(0)
	check(v.find_child("Crest", true, false) == null, "and comes off again")
	v.set_crest(crest)
	var other: CharacterVisual = CharacterVisual.new()
	worn["back"] = ""
	other.build(VisualLibrary.player_look("highlander", 1, "paladin", worn))
	root.add_child(other)
	other.carry_state_from(v)
	check(other.crest == crest and other.find_child("Crest", true, false) == null, "without a cloak there is nothing to sew it on, but it is not forgotten")
	v.queue_free()
	other.queue_free()
	section("guild halls")
	var rows: Array = Crest.doc()["halls"]
	check(rows.size() == 3, "every hall is bundled")
	for h: Dictionary in rows:
		var id: String = str(h["id"])
		var z: ZoneData = ZoneData.new()
		check(z.load_hall(id, "hall:7:1", "The Ashen Company's hall") and z.loaded and z.kind == "hall" and z.id == "hall:7:1", "%s is laid out" % id)
		check(z.layout_hash() == int(PINNED_HALLS[id]), "%s lays out as the server does (got %d)" % [id, z.layout_hash()])
		var place: Node3D = Node3D.new()
		root.add_child(place)
		ZoneBuilder.build(place, z)
		var view: Node3D = place.get_node("HallView") as Node3D
		var plinths: Array = view.get("plinths")
		check(view.get_node_or_null("Room") != null and plinths.size() == (h["plinths"] as Array).size() and not (view.get("banners") as Array).is_empty(), "with its room, plinths and banners")
		check(place.get_node_or_null("SkyCycle") == null and place.get_node_or_null("WayOut") != null, "no sky, and a way out")
		view.call("show_state", {"guild": "Ash", "crest": crest, "trophies": [{"id": "rattle_crown", "who": "Aldric", "at": 1, "place": 2}, {"id": "no_such_thing", "who": "B", "at": 1, "place": 3}, {"id": "mirefang_jaw", "who": "C", "at": 1, "place": 99}]})
		check((plinths[1] as Node3D).get_node_or_null("Trophy") != null and (plinths[0] as Node3D).get_node_or_null("Trophy") == null, "a trophy stands where it was put")
		check((plinths[2] as Node3D).get_node_or_null("Trophy") == null and (plinths[2] as Node3D).get_node_or_null("Words") != null, "one we have no model of has its words")
		view.call("show_state", {"guild": "Ash", "crest": 0, "trophies": []})
		check((plinths[1] as Node3D).get_node_or_null("Trophy") == null and ((view.get("banners") as Array)[0] as MeshInstance3D).material_override != null, "put away, it is gone; and there are banners without a crest")
		# The camera stays between the walls and under the roof, whichever way it looks.
		var spawn: Dictionary = (h["zone"] as Dictionary)["safe_spawn"]
		var head: Vector3 = Vector3(float(spawn["x"]), 1.6, float(spawn["z"]))
		var inside: bool = true
		for a: int in range(24):
			for up: float in [-0.5, 0.0, 0.5, 1.2]:
				var back: Vector3 = Vector3(sin(a * TAU / 24.0) * cos(up), sin(up), cos(a * TAU / 24.0) * cos(up))
				var to: Vector3 = head + back * CameraRig.clear_in_room(z.bounds, head, back, 12.0, float(h["height"]))
				inside = inside and z.bounds.has_point(Vector2(to.x, to.z)) and to.y > 0.0 and to.y < float(h["height"])
		check(inside, "the camera never leaves the room")
		check(is_equal_approx(CameraRig.clear_in_room(Rect2(0, 0, 10, 10), Vector3(1.7, 1.7, 5.0), Vector3.LEFT, 7.0), 1.7 - CameraRig.WALL_CLEARANCE), "a wall is a wall at head height too")
		place.queue_free()
	var kinds: Dictionary = HallView.trophy_meshes()
	for t: Dictionary in Crest.doc()["trophies"]:
		check(kinds.has(str(t["id"])), "there is a model of the trophy '%s'" % t["id"])
	var none: ZoneData = ZoneData.new()
	check(not none.load_hall("palace", "hall:1:9", "?") and not none.loaded, "a hall we do not know is not guessed at")
	check(LoadingScreen.subtitle({"hall": "keep", "zone_kind": "hub"}) == "Guild hall", "and it is called what it is on the way in")
	section("hall-steward")
	var ui: HallUi = HallUi.new()
	root.add_child(ui)
	var asked: Array = []
	ui.acted.connect(func(act: int, npc: int, what: String, value: int) -> void: asked.append([act, npc, what, value]))
	check(not ui.window_wanted(), "no steward's window comes unasked")
	var msg: Dictionary = {"npc_id": 5, "name": "Steward", "text": "Well?", "guild": "", "hall": "", "next": "lodge", "coin": 0, "leads": false, "keeps": false, "open": false, "inside": false,
		"crest": 0, "trophies": [], "guests": [{"guild": "Lanterns", "hall": "keep", "inside": 2}]}
	ui.show_window(msg.duplicate())
	check(ui.any_window_open() and not ui._go.visible and not ui._buy.visible and ui._tabs.is_tab_hidden(1), "without a guild there is nothing to buy or to sew")
	(ui._guests.get_child(0).get_child(1) as Button).pressed.emit()
	check(asked == [[1, 5, "Lanterns", 0]], "but others may be visited")
	msg.merge({"guild": "Ash", "hall": "lodge", "next": "great_hall", "coin": 99999999, "leads": true, "keeps": true, "crest": crest,
		"trophies": [{"id": "rattle_crown", "who": "Aldric", "at": 1790000000, "place": 1}, {"id": "mirefang_jaw", "who": "B", "at": 1790000000, "place": 0}]}, true)
	ui.show_window(msg.duplicate())
	asked.clear()
	ui._buy.pressed.emit()
	ui._buy.pressed.emit()
	check(asked.is_empty(), "a double click does not buy a hall")
	ui._buy_asked_ms -= 1000
	ui._buy.pressed.emit()
	check(asked == [[3, 5, "great_hall", 0]], "a second thought does")
	asked.clear()
	check(ui.design == parts and ui._sew.disabled, "the crest page starts from the crest there is")
	((ui._swatches["field"] as Array)[3] as Button).pressed.emit()
	ui.show_window(msg.duplicate())
	check(int(ui.design["field"]) == 3, "and what is being made up outlives news of something else")
	ui._sew.pressed.emit()
	var changed: Dictionary = parts.duplicate()
	changed["field"] = 3
	check(asked == [[5, 5, "", Crest.pack(changed)]], "it is asked for as one number")
	# The answer comes: what was sent is the guild's now, and stays under one's hands; what was changed since is not lost to it.
	((ui._swatches["field"] as Array)[7] as Button).pressed.emit()
	msg["crest"] = Crest.pack(changed)
	ui.show_window(msg.duplicate())
	check(int(ui.design["field"]) == 7 and not ui._sew.disabled, "a crest being made up outlives the answer to the one before")
	((ui._swatches["field"] as Array)[3] as Button).pressed.emit()
	check(ui.design == changed and ui._sew.disabled, "and the guild's own cannot be sewn again")
	msg["crest"] = crest
	ui.show_window(msg.duplicate())
	check(ui.design == parts, "an untouched one follows the guild's")
	msg["crest"] = Crest.pack(changed)
	for k: String in ui.FIRST:
		ui._design(k, int((ui.FIRST as Dictionary)[k]))
	ui.show_window(msg.duplicate())
	check(ui.design == ui.FIRST, "even one that has become what a new crest starts from")
	msg["crest"] = crest
	for k: String in parts:
		ui._design(k, int(parts[k]))
	ui.show_window(msg.duplicate())
	asked.clear()
	var where: OptionButton = ui._trophies.get_child(1).get_child(1) as OptionButton
	check(where.item_count == 9 and where.selected == 0 and where.get_item_text(1).contains("Rattle King"), "a trophy can go on any plinth, and one sees what stands there")
	where.item_selected.emit(4)
	ui._doors.pressed.emit()
	ui._go.pressed.emit()
	check(asked == [[6, 5, "mirefang_jaw", 4], [4, 5, "", 1], [0, 5, "", 0]], "plinths, doors and the way in are asked for by number")
	msg.merge({"keeps": false, "leads": false}, true)
	ui.show_window(msg.duplicate())
	check(ui._sew.disabled and not ui._doors.visible and not ui._buy.visible and (ui._trophies.get_child(1).get_child(1) as OptionButton).disabled, "a rank without the right may look")
	ui.close_windows()
	check(not ui.any_window_open(), "and it shuts")
	ui.queue_free()
	await process_frame


func _test_preview() -> void:
	section("preview")
	var p: ModelPreview = ModelPreview.new()
	root.add_child(p)
	p.show_character("deepkin", 1, "cleric")
	await process_frame
	check(p.shown_key == "deepkin/1/cleric", "preview shows the choice")
	check(p.visual != null and not p.visual.is_placeholder, "with the real model")
	var first: CharacterVisual = p.visual
	p.show_character("deepkin", 1, "cleric")
	check(p.visual == first, "the same choice does not rebuild")
	p.show_character("deepkin", 0, "cleric")
	check(p.visual != first and p.shown_key == "deepkin/0/cleric", "changing gender rebuilds")
	# Phase 73: with the gear the character list gives.
	var worn: Dictionary = {}
	for slot: String in VisualLibrary.GEAR_SLOTS:
		worn[slot] = ""
	p.show_character("deepkin", 0, "cleric", worn)
	check((p.visual.look["held"] as Dictionary).is_empty() and (p.visual.look["worn"] as Dictionary).is_empty(), "who wears nothing is shown so")
	var bare: CharacterVisual = p.visual
	worn["head"] = "plate_t5_head"
	p.show_character("deepkin", 0, "cleric", worn)
	check(p.visual != bare and (p.visual.look["worn"] as Dictionary).keys() == ["head"], "changing the gear rebuilds")
	p.queue_free()


# ------------------------------------------------------------------------------ Phase 4

func _test_every_race_has_a_look() -> void:
	section("races")
	VisualLibrary.override_data(null)
	var races: Array = (VisualLibrary.data().get("races", {}) as Dictionary).keys()
	check(races.size() >= 6 and races.size() <= 8, "six to eight races have looks (%d)" % races.size())
	for race: Variant in races:
		for g: int in [0, 1]:
			var l: Dictionary = VisualLibrary.player_look(str(race), g, "warrior")
			check(str((l["model"] as Dictionary).get("scene", "")) != "", "%s %d has a real model" % [str(race), g])
	var small: Dictionary = VisualLibrary.player_look("tinkerling", 0, "wizard")
	var big: Dictionary = VisualLibrary.player_look("morrok", 1, "warrior")
	var height: Callable = func(lk: Dictionary) -> float: return float((lk["model"] as Dictionary).get("nameplate_height")) * (lk["scale"] as Vector3).y
	check(float(height.call(small)) < 1.1 and float(height.call(big)) > 2.0, "tinkerlings are tiny and morrok huge (%.2f, %.2f)" % [height.call(small), height.call(big)])


func _test_class_ui() -> void:
	section("class ui")
	var ui: ClassUi = ClassUi.new()
	root.add_child(ui)
	await process_frame
	check(not (ui.get("_pet_win") as Control).visible, "no pet, no pet window")
	ui.set_pet({"pet_id": 7, "name": "Kael's ember servant", "level": 20, "hp_pct": 60, "mode": 1, "target_id": 3, "charmed": false, "charm_ms": 0})
	check((ui.get("_pet_win") as Control).visible, "a pet shows the window")
	check(str((ui.get("_pet_state") as Label).text).begins_with("Guarding, attacking"), "mode and activity shown")
	var orders: Array[int] = []
	ui.pet_command.connect(func(o: int) -> void: orders.append(o))
	for b: Node in (ui.get("_pet_win") as Node).find_children("*", "Button", true, false):
		(b as Button).pressed.emit()
	check(orders == [0, 1, 2, 3, 4], "the five pet buttons send attack, follow, guard, back off, dismiss")
	ui.set_pet({"pet_id": 9, "name": "a gnoll", "level": 12, "hp_pct": 100, "mode": 0, "target_id": 0, "charmed": true, "charm_ms": 42000})
	check(str((ui.get("_pet_name") as Label).text).contains("charmed"), "charmed pets say so")
	check(str((ui.get("_pet_state") as Label).text).contains("42s"), "with the time left")
	ui.set_pet({"pet_id": 0, "name": "", "level": 0, "hp_pct": 0, "mode": 0, "target_id": 0, "charmed": false, "charm_ms": 0})
	check(not (ui.get("_pet_win") as Control).visible, "losing the pet hides the window")
	ui.set_song({"song_id": "hymn_of_mending", "name": "Hymn of Mending", "pulse_ms": 6000, "target_id": 1})
	check((ui.get("_song_panel") as Control).visible and str((ui.get("_song_label") as Label).text).contains("Hymn of Mending"), "song indicator")
	ui.set_song({"song_id": "", "name": "", "pulse_ms": 0, "target_id": 0})
	check(not (ui.get("_song_panel") as Control).visible, "silence hides it")
	ui.set_skills({"announce": false, "skills": [{"id": "backstab", "name": "Backstab", "value": 40, "cap": 55}]})
	ui.set_skills({"announce": true, "skills": [{"id": "backstab", "name": "Backstab", "value": 41, "cap": 55}]})
	check(int((ui.skills[0] as Dictionary)["value"]) == 41, "a skill-up updates the list")
	ui.toggle_skills()
	await process_frame
	check(ui.any_window_open(), "J opens the skills window")
	var cmds: int = 0
	for n: Node in (ui.get("_skills_list") as Node).get_children():
		if n is Button:
			cmds += 1
	check(cmds == ClassUi.COMMANDS.size(), "every hotbar command is listed")
	check(ClassUi.is_command("cmd:pet_attack") and ClassUi.command_label("cmd:pet_attack") == "Pet: Attack", "commands have labels")
	check(not ClassUi.is_command("rising_kick"), "abilities are not commands")
	ui.close_windows()
	check(not ui.any_window_open(), "Esc closes it")
	ui.queue_free()


func _companion(id: String, more: Dictionary = {}) -> Dictionary:
	var c: Dictionary = {"id": id, "name": id.capitalize(), "kind": "Mender", "role": 1, "owner": "", "entity_id": 40, "level": 20, "hp_pct": 80,
		"mana_pct": 50, "state": 0, "mode": 0, "target_id": 0, "seconds": 7200}
	c.merge(more, true)
	return c


func _board_notice(id: int, who: String, over: Dictionary = {}) -> Dictionary:
	var n: Dictionary = {"id": id, "rev": 3, "name": who, "class_id": "shadow_knight", "level": 12, "kind": 3, "zone_id": "rattlebone_warren", "zone": "The Rattlebone Warren",
		"at": "Emberhold", "min_level": 8, "max_level": 14, "roles": 2, "text": "Bring torches", "size": 1, "most": 6, "raid_groups": 0, "others": [],
		"minutes": 41, "mine": false, "ours": false, "asked": false, "fits": true}
	n.merge(over, true)
	return n


func _delve_state(over: Dictionary = {}) -> Dictionary:
	var st: Dictionary = {"phase": 1, "name": "The Beast Pits", "depth": 3, "level": 21, "keeper": "Old Three-Tusk", "keeper_pct": 100, "keeper_x": 40.0, "keeper_z": -12.0,
		"slain": 2, "need": 6, "champion": 1, "seconds": 0, "falls": 4, "may_lead": false, "note": "", "twists": [{"name": "Quickened", "text": "They are fast."}],
		"goal": 0, "elder": false, "doors": 1, "marks": [], "hoard": 0, "hoard_x": 0.0, "hoard_z": 0.0}
	st.merge(over, true)
	return st


func _delve_offers(over: Dictionary = {}) -> Dictionary:
	var ways: Array = []
	for n: String in ["The Beast Pits", "The Hungry Roots", "The Black Stockade"]:
		ways.append({"place": n.to_snake_case(), "name": n, "text": "Deep, and not empty.", "twists": [{"name": "Quickened", "text": "They are fast."}],
			"goal": 0, "goal_name": "Cull", "goal_text": "Put them down.", "elder": ""})
	var o: Dictionary = {"npc_id": 7, "title": "Delve-Warden", "text": "Three ways down today.", "depth": 3, "most": 5, "level": 21, "party": 2, "tally": "delve_tally_copper", "tallies": 2,
		"ways": ways, "open": "", "week": [{"name": "Aldric", "depth": 9, "seconds": 250, "party": 3}, {"name": "Brenna", "depth": 4, "seconds": 61, "party": 1}], "last_week": [],
		"run": 0, "list_ready": true, "place": 2, "own": [{"name": "Brenna", "depth": 4, "seconds": 61, "party": 1}], "week_left": 200000,
		"solo": [{"name": "Brenna", "depth": 4, "seconds": 61, "party": 1}], "solo_place": 1, "solo_own": [{"name": "Brenna", "depth": 4, "seconds": 61, "party": 1}]}
	o.merge(over, true)
	return o


## Phase 66: delves: a floor built from its kind of place and the server's word, the warden's window, and how it goes.
func _test_delves() -> void:
	section("delve names on the minimap")
	var WorldUi: GDScript = load("res://scripts/ui/world_ui.gd")
	for doc: Variant in (JSON.parse_string(FileAccess.get_file_as_string("res://data/delves.json"))["places"] as Dictionary).values():
		var named: String = "%s, floor 99" % str((doc as Dictionary)["name"])
		var fs: int = WorldUi.MapView.fitting(named, WorldUi.MINIMAP_SIZE - 12.0)
		check(ThemeDB.fallback_font.get_string_size(named, HORIZONTAL_ALIGNMENT_LEFT, -1, fs).x <= WorldUi.MINIMAP_SIZE - 12.0, "all of \"%s\" fits" % named)
	check(WorldUi.MapView.fitting("Emberhold", WorldUi.MINIMAP_SIZE - 12.0) == 12, "a short name keeps its size")
	section("delves")
	var places: Dictionary = (JSON.parse_string(FileAccess.get_file_as_string("res://data/delves.json")) as Dictionary)["places"]
	check(places.size() >= 7, "every kind of place is bundled: %d" % places.size())
	for id: String in places:
		var z: ZoneData = ZoneData.new()
		check(z.load_delve(id, "delve:1:3", "Somewhere, floor 3", 8, 4242) and z.loaded and z.dungeon.rooms.size() == 8, "%s is laid out" % id)
		check(z.layout_hash() == int(PINNED_DELVES.get(id, 0)), "%s lays out as the server does (got %d)" % [id, z.layout_hash()])
		var lines: Array = z.zone_lines()
		check(lines.size() == 1 and str(lines[0]["id"]) == "delve_exit" and z.kind == "dungeon" and z.id == "delve:1:3", "with a way up")
		check(not EnvironmentArtLib.settings(z).is_empty(), "and it has a look of its own")
	var nowhere: ZoneData = ZoneData.new()
	check(not nowhere.load_delve("nowhere", "delve:1:1", "?", 8, 1) and not nowhere.loaded, "a place we do not know is not guessed at")
	check(not nowhere.load_delve("beast_pits", "delve:1:1", "?", 0, 1), "nor one without rooms")
	# One whose lights are out is darker than the same one with them.
	var ambient: Array[float] = []
	var flames: Array = []
	for dark: bool in [false, true]:
		var z: ZoneData = ZoneData.new()
		z.load_delve("beast_pits", "delve:1:1", "The Beast Pits, floor 1", 5, 77, dark)
		var holder: Node3D = Node3D.new()
		root.add_child(holder)
		ZoneBuilder.build(holder, z)
		ambient.append((holder.get_node("Environment") as WorldEnvironment).environment.ambient_light_energy)
		for m: Node in holder.find_children("*", "GeometryInstance3D", true, false):
			var lit: ShaderMaterial = (m as GeometryInstance3D).material_override as ShaderMaterial
			if lit != null and lit.shader != null and lit.shader.resource_path.ends_with("dungeon_glow.gdshader"):
				flames.append([float(lit.get_shader_parameter("strength")), float(lit.get_shader_parameter("haze"))])
				break
		holder.queue_free()
		await process_frame
	check(ambient[1] < ambient[0] * 0.5, "a floor without lights is dark: %s" % [ambient])
	check(flames.size() == 2 and float(flames[0][1]) == 0.0 and float(flames[1][0]) < float(flames[0][0]) * 0.5 and float(flames[1][1]) > 0.0, "Phase 68: and its wall lights burn low: %s" % [flames])

	var DelveUi: GDScript = load("res://scripts/ui/delve_ui.gd")
	check(DelveUi.call("rank_text", 2, {"name": "Aldric", "depth": 9, "seconds": 250}) == "2. Aldric, floor 9 (4:10)", "a place on the list")
	check(DelveUi.call("left_text", 200000) == "2 days 7 hours" and DelveUi.call("left_text", 3700) == "1 hour" and DelveUi.call("left_text", -5) == "under an hour", "what is left of the week")
	check(str(DelveUi.call("pays_text", _delve_offers())).contains("2 Copper Tallies"), "what it pays")
	check(DelveUi.call("within", "The Taproot") == "the Taproot" and DelveUi.call("within", "Old Three-Tusk") == "Old Three-Tusk", "a name within a sentence")
	check(DelveUi.call("party_text", 1) == "alone" and DelveUi.call("party_text", 4) == "a party of 4", "who went")
	check(is_equal_approx(DelveUi.call("share_done", _delve_state()), 1.0 / 3.0) and DelveUi.call("share_done", _delve_state({"need": 0})) == 1.0, "how far along")
	check(is_equal_approx(DelveUi.call("share_done", _delve_state({"phase": 2, "keeper_pct": 30})), 0.7), "and with its keeper")
	check(str(DelveUi.call("count_text", _delve_state({"falls": 0}))).contains("One more death"), "the last death there is")
	check(str(DelveUi.call("what_text", _delve_state({"phase": 99}))) != "", "nothing it says breaks it")
	var hud: Control = (load("res://scripts/ui/hud.gd") as GDScript).new()
	var screen: Control = Control.new()
	screen.size = Vector2(1280.0, 720.0)
	root.add_child(screen)
	screen.add_child(hud)
	await process_frame
	var ui: Control = hud.get("delves") as Control
	var tracker: Control = (hud.get("world_ui") as Control).get("_tracker") as Control
	var told: Array = []
	var asked: Array = []
	ui.connect("announced", func(over: String, title: String) -> void: told.append([over, title]))
	ui.connect("depth_wanted", func(npc: int, depth: int) -> void: asked.append(["depth", npc, depth]))
	ui.connect("way_chosen", func(npc: int, depth: int, way: int) -> void: asked.append(["way", npc, depth, way]))
	ui.connect("acted", func(act: int) -> void: asked.append(["act", act]))
	ui.connect("trades_wanted", func(npc: int) -> void: asked.append(["trades", npc]))
	check(not bool(ui.call("offers_wanted")), "an answer nobody asked for opens nothing")
	ui.set("wanted", true)
	check(bool(ui.call("offers_wanted")), "but ours does")
	ui.call("show_offers", _delve_offers())
	for i: int in 3:
		await process_frame
	var win: Control = ui.get("_win") as Control
	check(win.visible and bool(hud.call("any_window_open")), "the warden's window is up")
	check(Rect2(Vector2.ZERO, screen.size).encloses(win.get_global_rect()), "and fits the screen: %s" % win.get_global_rect())
	# As deep as it gets: three of the longest twists to each way, and somebody to follow.
	var full: Array = []
	for i: int in 3:
		var long: Dictionary = {"name": "Falling Roof", "text": "This place will not stand for long. See it to its end before it comes down, or be buried with it."}
		full.append({"place": "beast_pits", "name": "The Beast Pits", "text": "There were gates once, and keepers, and people who paid to watch. The beasts are still here.", "twists": [long, long, long],
			"goal": 1, "goal_name": "Broken Seals", "goal_text": str(long["text"]), "elder": "Old Three-Tusk's Mother"})
	ui.call("show_offers", _delve_offers({"ways": full, "open": "The Bonewright's Cellars, floor 12", "run": 41}))
	for i: int in 3:
		await process_frame
	var trades: Control = win.find_child("Trades", true, false) as Control
	check(Rect2(Vector2.ZERO, screen.size).encloses(win.get_global_rect()) and win.get_global_rect().encloses(trades.get_global_rect()), "with all there can be in it too: %s" % win.get_global_rect())
	var bar: ScrollContainer = ui.get("_scroll") as ScrollContainer
	check((ui.get("_ways") as Control).size.y > bar.size.y and bar.get_v_scroll_bar().visible, "the ways are scrolled through")
	check(int(ui.call("run_of", 0)) == 41 and int(ui.call("run_of", 1)) == 0, "whom we would follow is named")
	ui.call("show_offers", _delve_offers({"list_ready": false, "week": [], "own": [], "place": 0}))
	check(((ui.get("_week") as Control).get_child(0) as Label).text.contains("looked out"), "a list not read yet is not an empty one")
	ui.call("show_offers", _delve_offers())
	for i: int in 3:
		await process_frame
	check((ui.get("_ways") as Control).get_child_count() == 3 and not (ui.get("_open_row") as Control).visible, "three ways, and none open yet")
	(ui.get("_more") as Button).pressed.emit()
	(ui.get("_less") as Button).pressed.emit()
	check(asked == [["depth", 7, 4], ["depth", 7, 2]], "another depth is asked for: %s" % [asked])
	asked.clear()
	ui.call("choose_way", 9)
	ui.call("choose_way", 1)
	ui.call("choose_way", 1)
	check(asked == [["way", 7, 3, 1]], "a way is chosen once: %s" % [asked])
	asked.clear()
	(ui.find_child("Trades", true, false) as Button).pressed.emit()
	check(asked == [["trades", 7]], "what the tallies are traded for")
	ui.call("show_offers", _delve_offers({"depth": 1, "most": 1, "open": "The Beast Pits, floor 4", "week": [], "place": 14, "tallies": 1,
		"last_week": [{"name": "Corin", "depth": 11, "seconds": 300, "party": 6}]}))
	check((ui.get("_more") as Button).disabled and (ui.get("_less") as Button).disabled, "nowhere to go but the first floor")
	asked.clear()
	(ui.find_child("Join", true, false) as Button).pressed.emit()
	check((ui.get("_open_row") as Control).visible and asked == [["act", 0]], "after our group")
	hud.call("close_windows")
	check(not win.visible, "closed with the others")

	check(not bool(ui.call("in_delve")) and tracker.offset_top == 230.0, "in none yet")
	var events: Control = hud.get("events") as Control
	events.set("out_of_the_way", true)
	events.call("set_events", {"events": [_world_event()]})
	check(not bool(events.call("showing")), "what is on elsewhere does not matter down here")
	ui.call("set_state", _delve_state())
	for i: int in 3:
		await process_frame
	var text: String = str(ui.call("shown_text"))
	check(told.is_empty(), "where we are the zone's own banner tells: %s" % [told])
	check(text.contains("Old Three-Tusk") and text.contains("2 of 6") and text.contains("4 deaths") and text.contains("monstrous"), "what is wanted here: %s" % text)
	check(tracker.offset_top > 260.0 and not (ui.get("_deeper") as Button).visible, "over the quest tracker")
	check((ui.call("marks") as Array) == [{"x": 40.0, "z": -12.0, "what": 3}], "the map shows where its keeper sleeps")
	ui.call("set_state", _delve_state({"phase": 2, "keeper_pct": 40, "seconds": 65, "champion": 2}))
	text = str(ui.call("shown_text"))
	check(told.size() == 1 and told[0][1] == "Old Three-Tusk" and text.contains("Slay") and text.contains("40%") and text.contains("1:05") and not text.contains("monstrous"), "awake: %s" % text)
	ui.call("set_state", _delve_state({"phase": 3, "may_lead": true, "note": "Old Three-Tusk is slain."}))
	check((ui.get("_deeper") as Button).visible and told.size() == 2 and (ui.call("marks") as Array).is_empty(), "won: there is a way on")
	asked.clear()
	(ui.get("_deeper") as Button).pressed.emit()
	(ui.get("_leave") as Button).pressed.emit()
	check(asked == [["act", 1], ["act", 2]], "on, and out")
	ui.call("set_state", _delve_state({"phase": 4, "note": "Too many have fallen here."}))
	check(told[2][1] == "Lost" and not (ui.get("_deeper") as Button).visible and str(ui.call("shown_text")).contains("Too many"), "lost")
	# Phase 76: what a floor asks for, its marks, the hoard and the list of those who go alone.
	section("delve goals and hoards")
	var marks: Array = [{"x": 1.0, "z": 2.0, "done": true}, {"x": 3.0, "z": 4.0, "done": false}, {"x": 5.0, "z": 6.0, "done": false}]
	ui.call("set_state", _delve_state({"goal": 1, "slain": 1, "need": 3, "marks": marks}))
	text = str(ui.call("shown_text"))
	check(text.contains("Break the wards") and text.contains("1 of 3 broken"), "wards: %s" % text)
	check((ui.call("marks") as Array) == [{"x": 3.0, "z": 4.0, "what": 3}, {"x": 5.0, "z": 6.0, "what": 3}], "the map shows those still whole")
	ui.call("set_state", _delve_state({"goal": 2, "slain": 0, "need": 3, "marks": [marks[1]]}))
	check(str(ui.call("shown_text")).contains("0 of 2 jailers"), "a captive's jailers: %s" % ui.call("shown_text"))
	ui.call("set_state", _delve_state({"goal": 2, "slain": 2, "need": 3, "marks": [marks[1]]}))
	check(str(ui.call("shown_text")).contains("Go to the captive"), "and then to the captive")
	ui.call("set_state", _delve_state({"goal": 3, "slain": 1, "need": 3, "marks": [marks[1]]}))
	check(str(ui.call("shown_text")).contains("1 of 3 waves") and str(ui.call("shown_text")).contains("Stay by the lamp"), "a lamp")
	ui.call("set_state", _delve_state({"phase": 3, "may_lead": true, "note": "It is slain.", "elder": true, "hoard": 1, "hoard_x": 9.0, "hoard_z": 8.0, "doors": 0}))
	check((ui.get("_look") as Button).visible and (ui.call("marks") as Array) == [{"x": 9.0, "z": 8.0, "what": 3}], "a hoard to look into, and where it is")
	asked.clear()
	(ui.get("_look") as Button).pressed.emit()
	ui.connect("taken", func(item: String) -> void: asked.append(["take", item]))
	var gear: Array = (load("res://scripts/ui/item_db.gd").call("data")["items"] as Dictionary).keys().filter(func(id: String) -> bool: return id.begins_with("hoard_"))
	check(gear.size() >= 16, "the hoards' gear is bundled: %d" % gear.size())
	ui.call("show_hoard", {"items": [{"item": gear[0], "count": 1}, {"item": gear[1], "count": 1}, {"item": "delve_tally_copper", "count": 8}]})
	for i: int in 3:
		await process_frame
	var hoard: Control = ui.get("_hoard_win") as Control
	check(hoard.visible and bool(ui.call("any_window_open")) and Rect2(Vector2.ZERO, screen.size).encloses(hoard.get_global_rect()), "the hoard's window fits: %s" % hoard.get_global_rect())
	var things: Control = ui.get("_hoard_box") as Control
	check(things.get_child_count() == 3, "three things in it")
	var about: String = str(ui.call("about_item", "hoard_stokers_mask", 1))
	check(about.contains("AC +1, HP +8, STR +2, STA +3, Resist Fire +11") and about.contains("Requires level 26") and about.contains("still warm") and not about.contains("Compared"), "everything about a thing in it: %s" % about)
	((things.get_child(1) as Control).find_children("*", "Button", true, false)[0] as Button).pressed.emit()
	check(asked == [["act", 3], ["take", gear[1]]], "looked into, and one taken: %s" % [asked])
	ui.call("set_state", _delve_state({"phase": 3, "may_lead": true, "note": "It is slain.", "elder": true, "hoard": 2}))
	check(not hoard.visible and not (ui.get("_look") as Button).visible and (ui.call("marks") as Array).is_empty(), "had, and shut")
	ui.call("show_offers", _delve_offers())
	(ui.get("_solo_button") as Button).pressed.emit()
	check((ui.get("_week") as Control).get_child_count() == 2 and ((ui.get("_week") as Control).get_child(0) as Label).text.contains("Brenna"), "the list of those who went alone")
	(ui.get("_all_button") as Button).pressed.emit()
	check(((ui.get("_week") as Control).get_child(0) as Label).text.contains("Aldric"), "and everybody's again")
	ui.call("set_state", _delve_state({"phase": 0}))
	check(not bool(ui.call("in_delve")), "out again")
	screen.queue_free()
	for i: int in 2:
		await process_frame
	_test_delve_doors(places)
	await process_frame


## Phase 76: a delve's doors: hung where the server hangs them, walls while they are shut, and drawn so.
func _test_delve_doors(places: Dictionary) -> void:
	section("delve doors")
	for id: String in places:
		var z: ZoneData = ZoneData.new()
		check(z.load_delve(id, "delve:1:5", "Somewhere, floor 5", 8, 4242, false, true) and z.dungeon.vault_room == 8, "%s has a vault" % id)
		check(z.layout_hash() == int(PINNED_VAULTS.get(id, 0)), "%s with a vault lays out as the server does (got %d)" % [id, z.layout_hash()])
		var doors: Array[Dictionary] = z.dungeon.doors()
		if doors.size() != 2:
			check(false, "%s has two doors: %d" % [id, doors.size()])
			continue
		var before: int = z.geom.boxes.size()
		z.shut_doors(3)
		check(z.geom.boxes.size() == before + 2, "both shut")
		var box: PackedFloat32Array = z.dungeon.door_box(doors[0])
		check(z.geom.overlaps(box[0], box[1], 0.4), "a shut door stops a body")
		z.shut_doors(2)
		check(z.geom.boxes.size() == before + 1 and not z.geom.overlaps(box[0], box[1], 0.4), "an open one does not")
		z.shut_doors(0)
		check(z.geom.boxes.size() == before, "both open")
		var holder: Node3D = Node3D.new()
		root.add_child(holder)
		ZoneBuilder.build(holder, z)
		var hung: Node3D = holder.get_node_or_null("DelveDoors") as Node3D
		check(hung != null and (hung.get("doors") as Array).size() == 2, "both are drawn")
		if hung != null:
			hung.call("set_shut", 3, true)
			var leaf: Node3D = (hung.get("doors") as Array)[0]["leaves"][0] as Node3D
			check(is_zero_approx(leaf.rotation.y) and bool(hung.call("set_shut", 2)), "one begins to open")
			hung.call("_process", 9.0)
			check(is_equal_approx(leaf.rotation.y, PI * 0.5) and not bool(hung.call("set_shut", 2)), "and stands open")
		holder.queue_free()


func _event_state(over: Dictionary = {}) -> Dictionary:
	var st: Dictionary = {"id": "raid_steppe", "kind": 0, "phase": 2, "name": "The Ashen Procession", "place": "on the east road", "goal": "Stop the raiders before the crossroads",
		"note": "Cultists on the road!", "done": 3, "want": 12, "lost": 2, "bears": 6, "seconds": 125, "players": 2, "tier": 0, "counts": true, "marks": []}
	st.merge(over, true)
	return st


func _world_event(over: Dictionary = {}) -> Dictionary:
	var e: Dictionary = {"id": "raid_steppe", "kind": 0, "phase": 1, "name": "The Ashen Procession", "zone_id": "shattered_steppe", "zone": "The Shattered Steppe",
		"place": "on the east road", "call": "Cultists on the road!", "min_level": 30, "max_level": 38, "seconds": 180, "suits": true, "may_go": true}
	e.merge(over, true)
	return e


## Phase 65: world events: the panel for the one here or elsewhere, what is told large, the maps, and the rift itself.
func _test_events() -> void:
	section("world events")
	var EventUi: GDScript = load("res://scripts/ui/event_ui.gd")
	check(EventUi.call("clock_text", 125) == "2:05" and EventUi.call("clock_text", -4) == "0:00", "the time left")
	check(EventUi.call("count_text", _event_state()) == "3 of 12 stopped, 2 of 6 got through", "how a raid goes")
	check(EventUi.call("count_text", _event_state({"kind": 1, "done": 1, "want": 3})) == "1 of 3 shards broken", "a rift")
	check(EventUi.call("count_text", _event_state({"kind": 2, "done": 28, "want": 100})) == "72% of its health left", "a giant")
	# Phase 69: a city's gate.
	var gate: Dictionary = _event_state({"kind": 3, "place": "at the east gate", "watch": 3, "watch_of": 4, "stakes": ""})
	check(EventUi.call("count_text", gate) == "3 of 12 stopped, 2 of 6 got through" and EventUi.call("kind_text", 3) == "city attack", "an attack on a city goes as a raid does")
	check(EventUi.call("watch_text", gate) == "3 of 4 of the watch hold the gate" and EventUi.call("watch_text", _event_state()) == "", "how its watch are holding")
	check(EventUi.call("watch_text", _event_state({"watch": 0, "watch_of": 4})) == "The watch at the gate has fallen", "or are not")
	check(EventUi.call("share_done", _event_state({"want": 0})) == 1.0 and is_equal_approx(EventUi.call("share_done", _event_state()), 0.25), "how far along")
	check(str(EventUi.call("part_text", _event_state({"counts": false, "tier": 3}))).contains("not for your level"), "one beneath us pays nothing")
	check(EventUi.call("part_text", _event_state({"tier": 99})) == "You are among the foremost" and EventUi.call("kind_text", 77) == "city attack", "and nothing it says breaks it")
	var hud: Control = (load("res://scripts/ui/hud.gd") as GDScript).new()
	var screen: Control = Control.new()
	screen.size = Vector2(1280.0, 720.0)
	root.add_child(screen)
	screen.add_child(hud)
	await process_frame
	var ui: Control = hud.get("events") as Control
	var world_ui: Control = hud.get("world_ui") as Control
	var tracker: Control = world_ui.get("_tracker") as Control
	var told: Array = []
	var went: Array = []
	ui.connect("announced", func(over: String, title: String) -> void: told.append([over, title]))
	ui.connect("go_requested", func(id: String) -> void: went.append(id))
	check(not bool(ui.call("showing")) and tracker.offset_top == 230.0, "nothing is on")
	ui.call("set_events", {"events": []})
	ui.call("set_events", {"events": [_world_event({"suits": false})]})
	check(not bool(ui.call("showing")) and told.is_empty(), "what is not for us is not put before us")
	ui.call("set_events", {"events": []})
	ui.call("set_events", {"events": [_world_event()]})
	for i: int in 3:
		await process_frame
	check(bool(ui.call("showing")) and told.size() == 1 and told[0][1] == "The Ashen Procession" and str(told[0][0]).contains("The Shattered Steppe"), "the call is told large: %s" % [told])
	check(tracker.offset_top > 260.0 and tracker.offset_top < 420.0, "the quest tracker makes room, and no more than it must: %.0f" % tracker.offset_top)
	check(str(ui.call("shown_text")).contains("levels 30 to 38") and str(ui.call("shown_text")).contains("in "), "what, where and for whom: %s" % ui.call("shown_text"))
	var go: Button = ui.get("_go") as Button
	check(go.visible, "there is a way there")
	go.pressed.emit()
	check(went == ["raid_steppe"], "and we ask to go")
	var quests: Array = []
	for i: int in 5:
		quests.append({"id": "q%d" % i, "name": "Quest %d" % i, "level": 5, "zone": "", "step": 0, "steps": 1, "text": "A long way to walk, and a good deal to see to at the end of it, says everyone who has been there and back, and whoever has not been there says as much and a little more besides", "have": 0, "need": 0,
			"ready": false, "epic": false, "turn_in": ""})
	world_ui.call("set_journal", {"quests": quests, "completed": 0})
	for i: int in 3:
		await process_frame
	var lines: Array = tracker.get_children()
	check(lines.size() == 5 and (lines[0] as Label).visible and not (lines[4] as Label).visible, "the quests there is no room for are left out: from %.0f, %s" % [tracker.offset_top, lines.map(func(l: Label) -> Array: return [l.visible, l.get_combined_minimum_size().y])])
	var low: float = 0.0
	for l: Label in lines:
		if l.visible:
			low = maxf(low, l.get_global_rect().end.y)
	check(low <= 720.0 - 115.0, "none runs down behind the hotbar: %.0f" % low)
	ui.call("set_events", {"events": [_world_event({"phase": 2, "may_go": false})]})
	check(told.size() == 1 and not go.visible and str(ui.call("shown_text")).contains("from any city"), "told once; the way there is from a city")
	check((ui.call("by_zone") as Dictionary).has("shattered_steppe"), "the world map knows where")
	(ui.get("_close") as Button).pressed.emit()
	check(not bool(ui.call("showing")), "waved away")
	var elsewhere: Control = EventUi.new()
	screen.add_child(elsewhere)
	elsewhere.call("set_events", {"events": [_world_event()]})
	check(not bool(elsewhere.call("showing")), "and it stays away in the next zone")
	elsewhere.queue_free()
	for i: int in 2:
		await process_frame
	check(tracker.offset_top == 230.0, "and the tracker is back in its place")
	# Another world scene (we changed zones) does not tell the same one again.
	var again: Control = EventUi.new()
	root.add_child(again)
	var retold: Array = []
	again.connect("announced", func(over: String, title: String) -> void: retold.append([over, title]))
	again.call("set_events", {"events": [_world_event()]})
	check(retold.is_empty(), "nor does going to another zone tell it anew")
	again.queue_free()
	EventUi.call("forget")  # (into the world from the list of characters)
	var anew: Control = EventUi.new()
	root.add_child(anew)
	anew.connect("announced", func(over: String, title: String) -> void: retold.append([over, title]))
	anew.call("set_events", {"events": [_world_event()]})
	check(retold.size() == 1 and bool(anew.call("showing")), "but whoever comes into the world anew is told, and sees it")
	anew.queue_free()
	# In its zone.
	told.clear()
	ui.call("set_state", _event_state({"phase": 1, "seconds": 20}))
	check(bool(ui.call("shows_here")) and told.is_empty() and str(ui.call("shown_text")).contains("Cultists on the road!"), "about to begin")
	check(not (ui.get("_close") as Button).visible, "what goes on around us is not waved away")
	ui.call("set_state", _event_state({"tier": 2, "marks": [{"x": 5.0, "z": 6.0, "what": 0}, {"x": 90.0, "z": 0.0, "what": 1}, {"x": 0.0, "z": 0.0, "what": 3}]}))
	check(told == [["It begins", "The Ashen Procession"]], "it begins: %s" % [told])
	var text: String = str(ui.call("shown_text"))
	check(text.contains("Stop the raiders") and text.contains("3 of 12") and text.contains("doing your share"), "how it goes: %s" % text)
	check((ui.call("marks") as Array).size() == 3, "and where")
	check(not text.contains("If it is lost") and not text.contains("the watch"), "with nothing said of what is not so")
	ui.call("set_state", _event_state({"kind": 3, "tier": 2, "watch": 1, "watch_of": 4, "stakes": "If it is lost, Emberhold is next."}))
	text = str(ui.call("shown_text"))
	check(text.contains("1 of 4 of the watch") and text.contains("Emberhold is next") and text.contains("city attack"), "the watch, and what is at stake: %s" % text)
	ui.call("set_state", _event_state({"phase": 3, "note": "the singing has stopped.", "watch": 1, "watch_of": 4, "stakes": "If it is lost, Emberhold is next."}))
	check(not str(ui.call("shown_text")).contains("Emberhold") and not str(ui.call("shown_text")).contains("the watch"), "won, neither matters")
	check(told.size() == 2 and told[1][1] == "Won" and str(ui.call("shown_text")).contains("the singing has stopped"), "won")
	check((ui.get("_bar") as Control).visible, "with how much was done")
	ui.call("set_state", _event_state({"phase": 4, "done": 1, "want": 1, "note": "badly drilled."}))
	check(str(ui.call("shown_text")).contains("badly drilled.") and not (ui.get("_bar") as Control).visible and not str(ui.call("shown_text")).contains("1 of 1"), "one that was lost shows no full bar")
	ui.call("set_state", _event_state({"phase": 0, "id": "", "name": ""}))
	check(not bool(ui.call("shows_here")) and (ui.call("marks") as Array).is_empty(), "over")
	ui.call("set_events", {"events": []})
	check((ui.call("by_zone") as Dictionary).is_empty() and not bool(ui.call("showing")), "all quiet")
	# On the maps.
	var marks: Array = [{"x": 5.0, "z": 6.0, "what": 0}, {"x": 20.0, "z": 0.0, "what": 1}, {"x": 10.0, "z": 9.0, "what": 2}, {"x": 0.0, "z": 0.0, "what": 3}, {"x": 0.0, "z": 0.0, "what": 250}]
	var where: Array = [Vector3.ZERO]
	world_ui.call("set_map_source", func() -> Dictionary: return {"pos": where[0], "yaw": 0.0, "bounds": Rect2(-500, -500, 1000, 1000), "zone": "The Shattered Steppe", "event": marks}, "shattered_steppe")
	world_ui.call("toggle_map")
	world_ui.call("set_events", {"shattered_steppe": "The Ashen Procession (a raid), on the east road"})
	for i: int in 3:
		await process_frame
	where[0] = Vector3(400.0, 0.0, 400.0)  # (none of it in sight: an arrow)
	for i: int in 3:
		await process_frame
	check((world_ui.get("_world_details") as Label).text.contains("Under way here: The Ashen Procession"), "the world map tells of it")
	screen.queue_free()
	# On the ground.
	var fx: Node3D = (load("res://scripts/world/event_marks.gd") as GDScript).new()
	root.add_child(fx)
	var shards: Array = [{"x": 10.0, "z": 0.0, "what": 2}, {"x": 0.0, "z": 10.0, "what": 2}, {"x": -10.0, "z": -10.0, "what": 2}, {"x": 0.0, "z": 0.0, "what": 4}]
	fx.call("apply", _event_state({"kind": 1, "phase": 1, "want": 3, "done": 0, "marks": shards}))
	var rift: Node3D = fx.get("rift") as Node3D
	check(rift != null and Vector2(rift.position.x, rift.position.z).length() < 0.01, "a rift opens amid its shards")
	fx.call("apply", _event_state({"kind": 1, "want": 3, "done": 2, "marks": shards.slice(0, 1)}))
	check(fx.get("rift") == rift and rift.position.x < 0.01, "and stays there as they break")
	var late: Node3D = (load("res://scripts/world/event_marks.gd") as GDScript).new()
	root.add_child(late)
	late.call("apply", _event_state({"kind": 1, "want": 3, "done": 3, "marks": [{"x": 4.0, "z": 5.0, "what": 4}, {"x": 30.0, "z": 5.0, "what": 1}]}))
	check(late.get("rift") != null and (late.get("rift") as Node3D).position.x == 4.0, "whoever comes when they are all broken sees it in the same place")
	late.queue_free()
	fx.call("apply", _event_state({"kind": 1, "phase": 3, "want": 3, "done": 3}))
	for i: int in 40:
		fx.call("_process", 0.1)
	check(fx.get("rift") == null, "it closes when it is over")
	fx.call("apply", _event_state({"kind": 1, "want": 3, "done": 0, "marks": shards}))
	fx.call("_process", 0.5)
	fx.call("apply", _event_state({"phase": 0, "marks": []}))
	fx.call("_process", 0.1)
	fx.call("apply", _event_state({"kind": 1, "want": 3, "done": 0, "marks": [{"x": 50.0, "z": 60.0, "what": 4}]}))
	check(fx.get("rift") != null and (fx.get("rift") as Node3D).position.x == 50.0, "Phase 68: the next one opens in its own place, even while the last still closes")
	fx.call("apply", _event_state({"phase": 0, "marks": []}))
	for i: int in 40:
		fx.call("_process", 0.1)
	fx.call("apply", _event_state({"marks": [{"x": 1.0, "z": 2.0, "what": 3}]}))
	check(fx.get("goal") != null and (fx.get("goal") as Node3D).position.z == 2.0, "the line raiders must not reach")
	fx.call("apply", _event_state({"phase": 0, "marks": []}))
	check(fx.get("goal") == null, "goes with them")
	fx.queue_free()


func _board_row(ui: BoardUi, i: int) -> Dictionary:
	var row: Node = (ui.get("_rows") as Node).get_child(i)
	var out: Dictionary = {"who": (row.find_child("Who", true, false) as Label).text}
	for b: Button in row.find_children("*", "Button", true, false):
		out[b.text] = b
	return out


## Phase 64: the group board.
func _test_board_ui() -> void:
	section("group board")
	var GameTheme: GDScript = load("res://scripts/ui/game_theme.gd")
	var empty: Image = (GameTheme.call("tick_box", false, false) as Texture2D).get_image()
	var ticked: Image = (GameTheme.call("tick_box", true, false) as Texture2D).get_image()
	check(empty.get_pixel(3, 16).get_luminance() > 0.35 and empty.get_pixel(3, 16).a == 1.0, "an empty tick box has an edge to see on a dark window")
	check(ticked.get_pixel(13, 21).get_luminance() > empty.get_pixel(13, 21).get_luminance() + 0.3, "and a ticked one a tick")
	var screen: Control = Control.new()
	screen.size = Vector2(1280.0, 720.0)
	root.add_child(screen)
	var ui: BoardUi = BoardUi.new()
	screen.add_child(ui)
	await process_frame
	var said: Array = []
	ui.opened.connect(func(on: bool) -> void: said.append(["open", on]))
	ui.posted.connect(func(n: Dictionary) -> void: said.append(["post", n]))
	ui.taken_down.connect(func() -> void: said.append(["down"]))
	ui.joined.connect(func(id: int, rev: int, ask: bool, own: int) -> void: said.append(["join", id, rev, ask, own]))
	ui.answered.connect(func(id: int, yes: bool) -> void: said.append(["answer", id, yes]))
	ui.command.connect(func(t: String) -> void: said.append(["command", t]))
	var group: Array = [{}]
	ui.my_name = "Aldric"
	ui.level_source = func() -> int: return 10
	ui.group_source = func() -> Dictionary: return group[0]
	ui.toggle()
	check(ui.any_window_open() and said == [["open", true]], "it opens, and says so")
	var msg: Dictionary = {"may_post": true, "may_post_raid": false, "why_not": "", "text_max": 120, "asks": [],
		"notices": [_board_notice(3, "Corvin", {"fits": false, "min_level": 30, "max_level": 40}), _board_notice(5, "Brenna"), _board_notice(7, "Dorana", {"asked": true})]}
	ui.show_board(msg)
	check(_board_row(ui, 0)["who"].begins_with("Dorana, level 12 Shadow Knight, in Emberhold. Alone so far. 41 minutes left"), "the latest that suits us comes first: %s" % _board_row(ui, 0)["who"])
	check(_board_row(ui, 2)["who"].begins_with("Corvin"), "what does not suit us comes last")
	check((_board_row(ui, 2)["Ask to join"] as Button).disabled, "nobody asks to join at the wrong level")
	(_board_row(ui, 0)["Withdraw"] as Button).pressed.emit()
	(_board_row(ui, 1)["Ask to join"] as Button).pressed.emit()
	check(said.slice(1) == [["join", 7, 3, false, 0], ["join", 5, 3, true, 0]], "asked, and no longer: %s" % [said])
	check(BoardUi.what_line(_board_notice(1, "X")) == "A dungeon in The Rattlebone Warren, levels 8 to 14. Wanted: Healer", "what it is for: %s" % BoardUi.what_line(_board_notice(1, "X")))
	check(BoardUi.what_line(_board_notice(1, "X", {"zone": "", "kind": 5, "min_level": 9, "max_level": 9, "roles": 0})) == "Something else, level 9", "anywhere, one level, anyone")
	check(BoardUi.who_line(_board_notice(1, "X", {"size": 3, "others": ["cleric", "wizard"], "raid_groups": 2, "minutes": 1})).ends_with("3 of 6, with Cleric, Wizard; 2 groups in the raid. 1 minute left"), "who is with them")
	# A notice that leads somewhere else by now: its button asks for what the row shows.
	var moved: Dictionary = msg.duplicate(true)
	for n: Dictionary in moved["notices"]:
		n["rev"] = 4
	ui.show_board(moved)
	(_board_row(ui, 1)["Ask to join"] as Button).pressed.emit()
	check(said.pop_back() == ["join", 5, 4, true, 0], "asked by the notice as it is now")
	ui.show_board(msg)
	# Time passes: the row under the mouse stays the same row.
	var row: Node = (ui.get("_rows") as Node).get_child(1)
	(msg["notices"] as Array)[1]["minutes"] = 40
	ui.show_board(msg.duplicate(true))
	check((ui.get("_rows") as Node).get_child(1) == row and str(_board_row(ui, 1)["who"]).ends_with("40 minutes left"), "a minute changes the words, not the row")
	# With a group of our own: we cannot join theirs, but may invite one who is alone.
	group[0] = {"group_id": 4, "leader": "Aldric", "members": [{}, {}]}
	ui.refresh()
	check((_board_row(ui, 1)["Ask to join"] as Button).disabled and _board_row(ui, 1).has("Invite"), "a group's leader invites instead")
	(_board_row(ui, 1)["Invite"] as Button).pressed.emit()
	check(said.back() == ["command", "invite Brenna"], "by the usual command")
	(msg["notices"] as Array)[1].merge({"kind": 4, "size": 6}, true)
	ui.show_board(msg.duplicate(true))
	check(not (_board_row(ui, 1)["Ask to join"] as Button).disabled and not _board_row(ui, 1).has("Invite"), "a leader may bring the group to a raid")
	(_board_row(ui, 1)["Ask to join"] as Button).pressed.emit()
	check(said.pop_back() == ["join", 5, 3, true, 4], "and says which group")
	group[0] = {"group_id": 4, "leader": "Brisa", "members": [{}, {}]}
	ui.refresh()
	check((_board_row(ui, 1)["Ask to join"] as Button).disabled, "a member may not")
	# Our own notice.
	group[0] = {}
	check(ui.form() == {"kind": 0, "zone": "", "min_level": 5, "max_level": 15, "roles": 0, "text": ""}, "a new notice starts at our level: %s" % [ui.form()])
	check((ui.get("_kind") as OptionButton).is_item_disabled(BoardUi.RAID), "no raid without a group")
	var zones: OptionButton = ui.get("_zone")
	check(zones.item_count > 20 and str(zones.get_item_metadata(1)) != "" and not zones.get_item_text(1).contains("Emberhold"), "every zone to hunt in, no city: %d" % zones.item_count)
	(ui.get("_from") as SpinBox).value = 20
	(ui.get("_text") as LineEdit).text = "  Rats and worse "
	(ui.get("_role_checks") as Array)[3].button_pressed = true
	ui.show_board(msg.duplicate(true))
	ui.post()
	check(said.back() == ["post", {"kind": 0, "zone": "", "min_level": 15, "max_level": 20, "roles": 8, "text": "Rats and worse"}], "what was written is kept as the board changes, and posted: %s" % [said.back()])
	(ui.get("_text") as LineEdit).text = "é".repeat(100)
	check(str(ui.form()["text"]) == "é".repeat(60), "words are cut to the bytes the server takes")
	var own: Dictionary = _board_notice(9, "Aldric", {"mine": true, "fits": false, "kind": 1})
	(msg["notices"] as Array).append(own)
	msg["asks"] = [{"id": 31, "name": "Borin", "class_id": "warrior", "level": 9, "group_size": 0}]
	ui.show_board(msg.duplicate(true))
	check(str(_board_row(ui, 0)["who"]).begins_with("Aldric") and _board_row(ui, 0).size() == 1, "our own notice stands first, with nothing to ask of it")
	check(int(ui.form()["kind"]) == 1 and str(ui.form()["zone"]) == "rattlebone_warren" and (ui.get("_post") as Button).text == "Change", "the form holds it")
	(ui.get("_text") as LineEdit).text = "Half a thought"
	own["minutes"] = 12
	ui.show_board(msg.duplicate(true))
	check(str(ui.form()["text"]) == "Half a thought", "and what is written over it, as time passes")
	own.merge({"text": "rats, by /lfg", "kind": 5, "zone_id": ""}, true)
	ui.show_board(msg.duplicate(true))
	check(str(ui.form()["text"]) == "rats, by /lfg" and int(ui.form()["kind"]) == 5 and str(ui.form()["zone"]) == "", "one changed by other means shows as it is now")
	own["text"] = ""
	ui.show_board(msg.duplicate(true))
	check(str(ui.form()["text"]) == "", "and so does one whose words are gone")
	(ui.get("_down") as Button).pressed.emit()
	check(said.back() == ["down"], "and it can come down")
	var asks: Array = (ui.get("_asks") as Node).find_children("*", "Button", true, false)
	(asks[0] as Button).pressed.emit()
	check(said.back() == ["answer", 31, true], "one who asks is let in")
	(asks[1] as Button).pressed.emit()
	check(said.back() == ["answer", 31, false], "or turned away")
	check(BoardUi.ask_line({"name": "Borin", "class_id": "warrior", "level": 50, "group_size": 5}) == "Borin, level 50 Warrior, asks to bring a group of 5 to your raid", "a group for the raid")
	var crowd: Array = []
	for i: int in 16:
		crowd.append({"id": 40 + i, "name": "Asker%d" % i, "class_id": "warrior", "level": 9, "group_size": 0})
	msg["asks"] = crowd
	ui.show_board(msg.duplicate(true))
	await process_frame
	await process_frame
	check(Rect2(0.0, 0.0, 1280.0, 720.0).encloses((ui.get("_win") as Control).get_global_rect()) and (ui.get("_ask_scroll") as Control).size.y >= 60.0, "sixteen who ask fit the screen: %s" % (ui.get("_win") as Control).get_global_rect())
	msg["asks"] = []
	# Post is for the kind chosen: a raid's leader whose own group is full.
	msg.merge({"may_post": false, "may_post_raid": true, "why_not": "There is no room for anyone else."}, true)
	ui.show_board(msg.duplicate(true))
	check((ui.get("_post") as Button).disabled, "nothing but a raid can be posted")
	(ui.get("_kind") as OptionButton).select(BoardUi.RAID)
	(ui.get("_kind") as OptionButton).item_selected.emit(BoardUi.RAID)
	check(not (ui.get("_post") as Button).disabled, "a raid can")
	msg.merge({"may_post": true, "may_post_raid": false}, true)
	ui.show_board(msg.duplicate(true))
	check((ui.get("_post") as Button).disabled, "and no longer, once the lead has passed on")
	(ui.get("_kind") as OptionButton).select(0)
	msg.merge({"may_post": false, "why_not": "Only your group's leader can post for it.", "notices": []}, true)
	ui.show_board(msg)
	check((ui.get("_post") as Button).disabled and (ui.get("_status") as Label).text == "Nothing is on the board. Only your group's leader can post for it.", "a member cannot post, and reads why")
	await process_frame
	check(Rect2(0.0, 0.0, 1280.0, 720.0).encloses((ui.get("_win") as Control).get_global_rect()), "it fits a 1280x720 screen: %s" % (ui.get("_win") as Control).get_global_rect())
	ui.close_windows()
	ui.close_windows()
	check(said.back() == ["open", false] and said.count(["open", false]) == 1 and not ui.board_visible(), "closed, once")
	screen.queue_free()


func _test_companion_ui() -> void:
	section("companion ui")
	var ui: CompanionUi = CompanionUi.new()
	root.add_child(ui)
	await process_frame
	check(not ui.offers_visible() and not ui.panel_visible(), "nothing to show at first")
	# The recruiter.
	var hires: Array = []
	ui.hire_chosen.connect(func(npc: int, who: String) -> void: hires.append([npc, who]))
	var person: Dictionary = {"id": "edda", "name": "Edda", "kind": "Mender", "kind_text": "Heals.", "role": 1, "text": "Bandages.", "hired": false, "fee": 1960}
	var other: Dictionary = person.duplicate()
	other.merge({"id": "hale", "name": "Hale", "hired": true, "fee": 2800}, true)
	var msg: Dictionary = {"npc_id": 9, "title": "Gerda", "text": "Hands?", "fee": 2800, "seconds": 7200, "hired": 1, "most": 3, "min_level": 5, "people": [person, other]}
	ui.show_offers(msg)
	check(ui.offers_visible() and ui.any_window_open(), "the recruiter's window opens")
	check(str((ui.get("_offer_terms") as Label).text) == "Each asks 2p 8g for 2 hours at your side. You may keep 3 at once (you have 1).", "with the terms: %s" % (ui.get("_offer_terms") as Label).text)
	var buttons: Array = (ui.get("_offer_list") as Node).find_children("*", "Button", true, false)
	check(buttons.size() == 2 and not (buttons[0] as Button).disabled and (buttons[1] as Button).disabled, "one can be hired, one is hired")
	var heads: Array = (ui.get("_offer_list") as Node).find_children("*", "Label", true, false).map(func(l: Label) -> String: return l.text)
	check(heads.has("Edda, Mender  (a friend: 1p 9g 6s)") and heads.has("Hale, Mender"), "a friend asks less, and it says so: %s" % [heads])
	(buttons[0] as Button).pressed.emit()
	check(hires == [[9, "edda"]], "Hire asks for that one")
	msg["hired"] = 3
	ui.show_offers(msg)
	check(((ui.get("_offer_list") as Node).find_children("*", "Button", true, false)[0] as Button).disabled, "nobody more when one has as many as one may")
	var stale: Array = []
	ui.offers_stale.connect(func(npc: int) -> void: stale.append(npc))
	ui.set_companions({"fee": 2800, "companions": [_companion("tam"), _companion("isolde")]})  # one of the three has gone home
	buttons = (ui.get("_offer_list") as Node).find_children("*", "Button", true, false)
	check(not (buttons[0] as Button).disabled and not (buttons[1] as Button).disabled, "with one gone there is room for another")
	check((ui.get("_offer_terms") as Label).text.ends_with("(you have 2)."), "and it says so")
	check(stale.is_empty(), "nothing to ask while the fee is the same")
	ui.set_companions({"fee": 2900, "companions": [_companion("tam"), _companion("isolde")]})
	ui.set_companions({"fee": 2900, "companions": [_companion("tam"), _companion("isolde")]})
	check(stale == [9], "a new fee: the recruiter is asked again, once: %s" % [stale])
	var hire: Callable = func() -> Button: return (ui.get("_offer_list") as Node).find_children("*", "Button", true, false)[0] as Button
	check((hire.call() as Button).disabled and (ui.get("_offer_terms") as Label).text.begins_with("What they ask has changed"), "nobody is hired at an old price")
	check(ui.offers_wanted(), "the answer is shown in the open window")
	var newer: Dictionary = msg.duplicate(true)
	newer["fee"] = 2900
	ui.show_offers(newer)
	check(not (hire.call() as Button).disabled and (ui.get("_offer_terms") as Label).text.begins_with("Each asks 2p 9g "), "and hiring goes on at the new one")
	var bond: Dictionary = {"id": "edda", "errand": "Raiders.", "have": 19, "want": 20, "done": false, "keepsake": "", "fee": 2900}
	ui.set_ties({"ties": [bond]})
	bond = bond.duplicate()
	bond.merge({"have": 20, "done": true, "fee": 2030}, true)
	ui.set_ties({"ties": [bond]})
	ui.set_ties({"ties": [bond]})
	check(stale == [9, 9] and (hire.call() as Button).disabled, "asked again when one of them becomes a friend: %s" % [stale])
	ui.set_ties({"ties": []})
	ui.set_companions({"fee": 3000, "companions": []})
	ui.close_windows()
	check(stale == [9, 9, 9] and not ui.offers_wanted(), "an answer that comes after the window was closed does not open it again")
	ui.wanted = true
	check(ui.offers_wanted(), "one we asked for does")
	ui.show_offers(newer)
	ui.close_windows()
	check(not ui.offers_wanted(), "once")
	ui.set_companions({"fee": 2900, "companions": []})
	ui.close_windows()
	check(not ui.any_window_open(), "Esc closes it")
	check(CompanionUi.span(59) == "less than a minute" and CompanionUi.span(60) == "1 minute" and CompanionUi.span(3900) == "1 hour 5 minutes" and CompanionUi.span(7200) == "2 hours", "times in words")
	# The panel.
	var orders: Array = []
	ui.ordered.connect(func(order: int, who: String) -> void: orders.append([order, who]))
	var picked: Array = []
	ui.target_requested.connect(func(eid: int) -> void: picked.append(eid))
	ui.set_companions({"fee": 2800, "companions": [_companion("edda"), _companion("hale", {"mana_pct": 255, "entity_id": 41, "target_id": 3}),
		_companion("rhona", {"owner": "Matea", "entity_id": 42})]})
	await process_frame
	check(ui.panel_visible() and ui.mine().size() == 2, "the panel shows ours and our mates'")
	var rows: Array = (ui.get("_rows") as Node).get_children()
	check(rows.size() == 3, "a row each")
	check(is_equal_approx((rows[0].find_child("Health", true, false) as ProgressBar).value, 80.0), "with their health")
	check((rows[0].find_child("Mana", true, false) as Control).visible and not (rows[1].find_child("Mana", true, false) as Control).visible, "mana for those who have any")
	check((rows[0].find_child("What", true, false) as Label).text == "Following, 2 hours left", "and what they are about")
	check((rows[1].find_child("What", true, false) as Label).text.begins_with("Fighting"), "a fight goes first")
	check((rows[2].find_child("What", true, false) as Label).text == "Matea's companion", "a mate's says whose")
	check(rows[2].find_child("Menu", true, false) == null and rows[0].find_child("Menu", true, false) != null, "orders only for ours")
	for b: Node in (ui.find_child("Orders", true, false) as Node).get_children():
		(b as Button).pressed.emit()
	check(orders == [[0, ""], [1, ""], [2, ""], [3, ""]], "attack, follow, hold, stand down for all")
	orders.clear()
	var pop: PopupMenu = (rows[0].find_child("Menu", true, false) as MenuButton).get_popup()
	pop.id_pressed.emit(CompanionUi.RENEW)
	pop.id_pressed.emit(CompanionUi.DISMISS)
	check(orders == [[5, "edda"]], "one is kept on at once; sending one home is asked about first")
	(ui.get("_confirm") as ConfirmationDialog).confirmed.emit()
	check(orders == [[5, "edda"], [4, "edda"]], "and then done")
	(ui.get("_confirm") as ConfirmationDialog).hide()
	var click: InputEventMouseButton = InputEventMouseButton.new()
	click.button_index = MOUSE_BUTTON_LEFT
	click.pressed = true
	(rows[1] as Control).gui_input.emit(click)
	check(picked == [41], "a click targets them")
	# The same ones again: their rows stay (nothing is pulled from under the mouse); a fallen one says so.
	ui.set_companions({"fee": 2800, "companions": [_companion("edda", {"hp_pct": 20}), _companion("hale", {"mana_pct": 255, "entity_id": 41}),
		_companion("rhona", {"owner": "Matea", "entity_id": 42})]})
	check((ui.get("_rows") as Node).get_child(0) == rows[0] and is_equal_approx((rows[0].find_child("Health", true, false) as ProgressBar).value, 20.0), "only the bars move")
	ui.set_companions({"fee": 2800, "companions": [_companion("edda", {"state": 2, "seconds": 40, "entity_id": 0}), _companion("hale", {"state": 1, "entity_id": 0})]})
	check(CompanionUi.doing(ui.companions[0]).begins_with("Fallen, back in 40 seconds") and CompanionUi.doing(ui.companions[1]).begins_with("Waits"), "fallen, and waiting")
	# Phase 63: errands, friends and keepsakes.
	var tie: Label = (ui.get("_rows") as Node).get_child(0).find_child("Tie", true, false)
	check(not tie.visible, "nothing is said of an errand before the server tells of it")
	var edda: Dictionary = {"id": "edda", "errand": "Raiders.", "have": 3, "want": 20, "done": false, "keepsake": "", "fee": 2800}
	ui.set_ties({"ties": [edda]})
	check(tie.visible and tie.text == "Errand: 3 of 20", "how far the errand is")
	check(((ui.get("_rows") as Node).get_child(0) as Control).tooltip_text.contains("Raiders."), "and what it is, in their words")
	ui.keepsakes_source = func() -> Array[String]: return ["keepsake_willow_whistle"] as Array[String]
	var menu: PopupMenu = ((ui.get("_rows") as Node).get_child(0).find_child("Menu", true, false) as MenuButton).get_popup()
	var before: int = menu.item_count
	menu.about_to_popup.emit()
	(menu.get_parent() as MenuButton).about_to_popup.emit()
	check(menu.item_count == before, "no presents from an employer")
	edda.merge({"have": 20, "done": true, "keepsake": "keepsake_whetstone_charm", "fee": 1960}, true)
	ui.set_ties({"ties": [edda]})
	check(tie.text == "A friend (Whetstone Charm)", "a friend, and what they carry: %s" % tie.text)
	check(((ui.get("_rows") as Node).get_child(0) as Control).tooltip_text == "Carries the Whetstone Charm: +6% damage", "and what it adds: %s" % ((ui.get("_rows") as Node).get_child(0) as Control).tooltip_text)
	(menu.get_parent() as MenuButton).about_to_popup.emit()
	(menu.get_parent() as MenuButton).about_to_popup.emit()
	check(menu.item_count == before + 2, "one to ask back and one to give, however often it opens")
	check(menu.get_item_text(before + 1) == "Give the Willow Whistle (+6% healing)", "with what it adds: %s" % menu.get_item_text(before + 1))
	check(menu.get_item_text(menu.get_item_index(CompanionUi.RENEW)).contains("1p 9g 6s"), "a friend's fee")
	var gifts: Array = []
	ui.gift_chosen.connect(func(who: String, what: String) -> void: gifts.append([who, what]))
	menu.id_pressed.emit(menu.get_item_id(before + 1))
	menu.id_pressed.emit(CompanionUi.TAKE_BACK)
	check(gifts == [["edda", "keepsake_willow_whistle"], ["edda", ""]], "given, and asked back")
	# Under the windows above it.
	ui.above_source = func() -> Array[Rect2]: return [Rect2(12.0, 150.0, 250.0, 120.0)] as Array[Rect2]
	await process_frame
	check(is_equal_approx((ui.get("_panel") as Control).position.y, 276.0), "it goes under the group's window")
	ui.set_companions({"fee": 0, "companions": []})
	check(not ui.panel_visible(), "none, no panel")
	ui.queue_free()


func _test_entity_flags2() -> void:
	section("entity flags2")
	var spawn: Dictionary = {"entity_id": 5, "kind": 0, "name": "Mira", "race": "highlander", "class_id": "enchanter", "level": 30, "x": 0.0,
		"y": 0.0, "z": 0.0, "yaw": 0.0, "hp_pct": 100, "flags": 0, "scale": 1.0, "gender": 0, "flags2": 0, "model": "", "owner_id": 0}
	var r: RemoteEntity = RemoteEntity.new()
	r.setup(spawn, 0.0)
	root.add_child(r)
	await process_frame
	var first: Node = r.visual
	r.push_state(0.1, Vector3.ZERO, 0.0, 100, 0, RemoteEntity.FLAG2_FEIGNED)
	check(r.visual.anim.dead, "a feigning player lies as if dead")
	check(r.is_alive(), "but is not dead")
	r.push_state(0.2, Vector3.ZERO, 0.0, 100, 0, RemoteEntity.FLAG2_HIDDEN)
	check(not r.visual.anim.dead, "standing up again")
	var ghost: bool = true
	for n: Node in r.visual.find_children("*", "GeometryInstance3D", true, false):
		ghost = ghost and (n as GeometryInstance3D).transparency > 0.5
	check(ghost, "a hidden player is drawn faintly")
	var wolf: Dictionary = spawn.duplicate()
	wolf["model"] = "wolf"
	r.refresh(wolf)
	check(r.visual != first and str((r.look()["model"] as Dictionary).get("id")) == "wolf", "an illusion rebuilds the body as the creature")
	var deep: Dictionary = spawn.duplicate()
	deep["race"] = "deepkin"
	r.refresh(deep)
	check(str((r.look()["model"] as Dictionary).get("id")).contains("_dwarf_"), "a race illusion looks like that race")
	# Phase 15: a raid mark shows above the name, in the mark's colour, and comes off again.
	var tag: Label3D = r.get("_tag") as Label3D
	r.set_raid_mark(2)
	check(tag.text.begins_with("+ 2 +") and tag.text.contains("Mira"), "a mark tops the name tag: %s" % tag.text)
	check(tag.modulate == RemoteEntity.MARK_COLORS[1], "in the mark's colour")
	r.set_raid_mark(0)
	check(tag.text == "Mira", "unmarked again: %s" % tag.text)
	r.queue_free()
	var pet_spawn: Dictionary = spawn.duplicate()
	pet_spawn.merge({"entity_id": 6, "kind": 1, "name": "Kael's ember servant", "race": "imp", "class_id": "", "flags2": RemoteEntity.FLAG2_PET, "owner_id": 2}, true)
	var pet: RemoteEntity = RemoteEntity.new()
	pet.setup(pet_spawn, 0.0)
	root.add_child(pet)
	await process_frame
	check(pet.is_pet() and pet.owner_id == 2, "pets know their owner")
	check(pet._tag_color().is_equal_approx(Color(0.6, 1.0, 0.85)), "and wear a friendly name colour")
	check(not pet.is_prey(), "pets are never prey")
	check(not pet.can_hail(), "nor hailed")
	pet.queue_free()
	# Phase 62: a hired companion is a pet that looks as a player does: by race, class and what it wears.
	var hired_spawn: Dictionary = pet_spawn.duplicate()
	hired_spawn.merge({"entity_id": 12, "name": "Hale Brannock", "race": "highlander", "class_id": "warrior", "gender": 1, "guild": "Kael's companion",
		"main_hand": "", "off_hand": "", "ranged": "", "chest": "", "head": ""}, true)
	var hired: RemoteEntity = RemoteEntity.new()
	hired.setup(hired_spawn, 0.0)
	root.add_child(hired)
	await process_frame
	check(hired.is_companion() and hired.is_pet() and not hired.is_prey() and not hired.can_hail(), "a companion is nobody's prey")
	check(hired.look() == VisualLibrary.player_look("highlander", 1, "warrior", hired.equipment), "and looks like a player")
	check(hired._tag_text() == "Hale Brannock\n<Kael's companion>", "and says whose they are: %s" % hired._tag_text())
	hired.queue_free()
	# Phase 36: a townsperson wears a name colour of its own and is never prey.
	var folk_spawn: Dictionary = spawn.duplicate()
	folk_spawn.merge({"entity_id": 7, "kind": 1, "name": "an Emberhold townsman", "race": "human", "class_id": "", "flags2": RemoteEntity.FLAG2_CIVILIAN}, true)
	var folk: RemoteEntity = RemoteEntity.new()
	folk.setup(folk_spawn, 0.0)
	root.add_child(folk)
	await process_frame
	check(folk.is_civilian() and not folk.is_pet() and not folk.is_prey(), "townsfolk are not prey")
	check(folk._tag_color().is_equal_approx(RemoteEntity.CIVILIAN_COLOR), "and wear a townsperson's name colour")
	check(folk.can_hail(), "a townsperson can be hailed (Phase 37)")
	check(not folk.is_guard(), "and is no guard")
	folk.display_name = "an Emberhold watchman"
	check(folk.is_guard(), "a watchman is one")
	folk.display_name = "a bandit raider"
	check(not folk.is_guard() and folk.can_hail(), "a bandit is not, for all that he talks")
	folk.display_name = "an Emberhold townsman"
	check(folk.service_role() == "" and folk._tag_text() == "an Emberhold townsman", "who is nobody in particular")
	# Phase 46: a hawker and a porter are townsfolk who trade and give quests: the server says so in class_id.
	for who: Array in [["vendor", "Jory Pepperday", "Hawker"], ["questgiver", "Bram Tolliver", "Questgiver"]]:
		var walker_spawn: Dictionary = folk_spawn.duplicate()
		walker_spawn.merge({"entity_id": 11, "name": who[1], "class_id": who[0]}, true)
		var walker: RemoteEntity = RemoteEntity.new()
		walker.setup(walker_spawn, 0.0)
		root.add_child(walker)
		await process_frame
		check(walker.service_role() == str(who[0]) and walker.can_hail() and not walker.is_prey(), "%s can be dealt with" % who[1])
		check(walker._tag_text() == "%s\n<%s>" % [who[1], who[2]], "and wears a title: %s" % walker._tag_text())
		check(walker._tag_color().is_equal_approx(RemoteEntity.NPC_COLOR), "and an NPC's name colour")
		walker.queue_free()
	var world_script: GDScript = load("res://scripts/world/world.gd")
	check(world_script.call("npc_dot", "questgiver") != world_script.call("npc_dot", "vendor"), "quest givers have a map dot of their own")
	var guard_spawn: Dictionary = spawn.duplicate()
	guard_spawn.merge({"entity_id": 8, "kind": 1, "name": "an Emberhold watchman", "race": "human", "class_id": "", "flags2": 0}, true)
	var guard: RemoteEntity = RemoteEntity.new()
	guard.setup(guard_spawn, 0.0)
	root.add_child(guard)
	await process_frame
	check(guard.can_hail(), "a guard has a Talk button too, in a city or out in the wilds")
	guard.queue_free()
	var rat_spawn: Dictionary = spawn.duplicate()
	rat_spawn.merge({"entity_id": 9, "kind": 1, "name": "a sewer rat", "race": "rat", "class_id": "", "flags2": 0}, true)
	var rat: RemoteEntity = RemoteEntity.new()
	rat.setup(rat_spawn, 0.0)
	root.add_child(rat)
	await process_frame
	check(not rat.can_hail(), "a monster has none")
	rat.queue_free()
	# Phase 39: the wild peoples talk too (a hail gets a glare, or "is asleep"), and a camp's sleeper sits by its fire.
	var bandit_spawn: Dictionary = spawn.duplicate()
	bandit_spawn.merge({"entity_id": 10, "kind": 1, "name": "a bandit raider", "race": "pf_forest_bandit", "class_id": "", "flags2": 0,
		"flags": RemoteEntity.FLAG_SITTING}, true)
	var bandit: RemoteEntity = RemoteEntity.new()
	bandit.setup(bandit_spawn, 0.0)
	root.add_child(bandit)
	await process_frame
	check(bandit.can_hail() and bandit.is_prey(), "a camp's people can be hailed, and fought")
	check(bandit.visual != null and bool(bandit.visual.anim.get("sitting")), "a camp's sleeper is drawn sitting by its fire")
	bandit.queue_free()
	folk.queue_free()


# ------------------------------------------------------------------------------ Phase 5: items

func _test_item_db() -> void:
	section("item db")
	check(ItemDb.item("plate_t1_chest").get("armor", "") == "plate", "the synced item data loads")
	check((ItemDb.data()["items"] as Dictionary).size() >= 600, "600+ items in the client copy")
	check(ItemDb.code(ItemDb.CONT_GENERAL, 3) == 0x0103, "slot codes match the server")
	check(ItemDb.is_bag_content(ItemDb.code(ItemDb.CONT_GENERAL_BAG + 2, 0)), "bag contents")
	check(ItemDb.bag_parent(ItemDb.code(ItemDb.CONT_BANK_BAG + 4, 1)) == ItemDb.code(ItemDb.CONT_BANK, 4), "bag parent in the bank")
	check(ItemDb.in_bank(ItemDb.code(ItemDb.CONT_BANK, 0)) and not ItemDb.in_bank(ItemDb.code(ItemDb.CONT_GENERAL, 0)), "bank slots")
	check(ItemDb.equip_slots_of(ItemDb.item("mystic_finger_t1")) == [10, 11], "rings fit both fingers")
	check(ItemDb.fits(ItemDb.item("longsword_t1"), ItemDb.SECONDARY), "one-handers fit the off hand")
	check(not ItemDb.fits(ItemDb.item("greatsword_t1"), ItemDb.SECONDARY), "two-handers do not")
	var tip: String = ItemDb.tooltip("plate_t5_chest", 1)
	check(tip.contains("Plate armor") and tip.contains("AC +") and tip.contains("Requires level 30"), "tooltips show type, AC and level")
	var cmp: Array[String] = ItemDb.compare_lines(ItemDb.item("plate_t5_chest"), ItemDb.item("plate_t1_chest"))
	check(cmp.size() > 0 and cmp[0].contains("+") and cmp[0].contains("AC"), "comparison shows the AC gain first")
	var wtip: String = ItemDb.tooltip("longsword_t10", 1, ItemDb.item("longsword_t1"))
	check(wtip.contains("Damage/sec") and wtip.contains("Compared to"), "weapon tooltips compare damage per second")
	check(ItemDb.tooltip("greater_draught", 3).contains("Use:"), "consumables say what they do")
	check(ItemDb.comparison_item(ItemDb.item("plate_t1_chest"), {5: "plate_t2_chest"}).get("id", "") == "plate_t2_chest", "compares with the worn chest")
	check(ItemDb.comparison_item(ItemDb.item("mystic_finger_t1"), {10: "mystic_finger_t2"}).is_empty(), "an empty finger means nothing to compare")
	check(ItemUi.parse_coin("2p 5g 3s 1c") == 2531 and ItemUi.parse_coin("250") == 250 and ItemUi.parse_coin("1.5p") == 1500, "coin parsing")
	check(ItemUi.parse_coin("2p 5gg") == -1 and ItemUi.parse_coin("-3") == -1 and ItemUi.parse_coin("abc") == -1 and ItemUi.parse_coin("") == 0,
		"malformed amounts are rejected whole, not partly read")
	check(ItemDb.format_coin(2531) == "2p 5g 3s 1c", "coin formatting")


func _test_item_ui() -> void:
	section("item ui")
	var ui: ItemUi = ItemUi.new()
	root.add_child(ui)
	await process_frame
	var inv: Dictionary = {"coin": 1234, "bank_coin": 50, "bank_slots": 16, "items": [
		{"slot": 0x000F, "item_id": "training_sword", "count": 1, "expires_ms": 0},
		{"slot": 0x0100, "item_id": "small_sack", "count": 1, "expires_ms": 0},
		{"slot": 0x1003, "item_id": "trail_rations", "count": 5, "expires_ms": 0},
		{"slot": 0x0101, "item_id": "plate_t1_chest", "count": 1, "expires_ms": 0},
	]}
	ui.set_inventory(inv)
	await process_frame
	check(ui.count_of("trail_rations") == 5, "inventory parsed by slot code")
	# Phase 73: the helmet box follows the server, and asks it.
	var box: CheckBox = ui.get("_helmet_box") as CheckBox
	var asked: Array = []
	ui.show_helmet.connect(func(on: bool) -> void: asked.append(on))
	check(box.disabled and box.button_pressed, "the helmet box waits for the character sheet")
	var known: Dictionary = {}
	for f: String in ["ac", "max_hp", "max_mana", "max_endurance", "str", "sta", "agi", "dex", "wis", "intel", "cha", "haste", "weapon_damage", "weapon_delay_ms",
			"offhand_damage", "offhand_delay_ms", "crit_pct", "resist_magic", "resist_fire", "resist_cold", "resist_poison", "resist_disease"]:
		known[f] = 0
	known["helmet_hidden"] = true
	ui.set_sheet(known)
	check(not box.disabled and not box.button_pressed and asked.is_empty(), "and shows what the server keeps, without asking for it again")
	box.button_pressed = true
	check(asked == [true] and not box.button_pressed and box.disabled, "ticking it asks the server to show the helmet, and waits for its answer")
	ui.set_sheet(known)
	check(box.disabled, "a character sheet about something else is no answer")
	ui.call("_free_helmet_box")
	check(not box.disabled and not box.button_pressed, "no answer: it is as it was, and can be tried again")
	box.button_pressed = true
	known["helmet_hidden"] = false
	ui.set_sheet(known)
	check(box.button_pressed and not box.disabled and asked == [true, true] and (ui.get("_helmet_wait") as Timer).is_stopped(), "its answer turns the box and ends the wait")
	ui.set_sheet({})
	check(ItemDb.gear_shown([{"slot": 0, "item_id": "plate_t5_head"}])["head"] == "plate_t5_head" and
		ItemDb.gear_shown([{"slot": 0, "item_id": "plate_t5_head"}], true)["head"] == "", "a hidden helmet is left out of our own look")
	var masked: Array = [{"slot": 1, "item_id": "mystic_face_t1"}]
	check(ItemDb.gear_shown(masked)["face"] == "mystic_face_t1" and ItemDb.gear_shown(masked, true)["face"] == "", "and so is a mask")
	check(ui.free_pack_slot("rat_whisker") == 0x0102, "the first empty pack slot")
	check(ui.free_pack_slot("cloth_pouch") == 0x0102, "bags only go in pack slots")
	var bag_rows: int = (ui.get("_bags") as Node).get_child_count()
	check(bag_rows == 1, "an open bag gets its own row")
	var moves: Array = []
	ui.move_item.connect(func(f: int, t: int, n: int) -> void: moves.append([f, t, n]))
	var uses: Array[int] = []
	ui.use_item.connect(func(c: int) -> void: uses.append(c))
	var sells: Array = []
	ui.vendor_sell.connect(func(npc: int, c: int, n: int) -> void: sells.append([npc, c, n]))
	# Find the pack square holding the chest and drop it on the chest square of the paper doll.
	var chest_slot: Control = null
	var doll_chest: Control = null
	for n: Node in ui.find_children("*", "Panel", true, false):
		if n.get("code") == 0x0101 and n.get("role") == "inv":
			chest_slot = n as Control
		if n.get("code") == 0x0005 and n.get("role") == "equip":
			doll_chest = n as Control
	check(chest_slot != null and doll_chest != null, "pack and paper doll squares exist")
	if chest_slot != null and doll_chest != null:
		var data: Variant = chest_slot.call("_get_drag_data", Vector2.ZERO)
		check(data is Dictionary and int((data as Dictionary)["code"]) == 0x0101, "dragging a pack item carries its slot")
		check(bool(doll_chest.call("_can_drop_data", Vector2.ZERO, data)), "the paper doll accepts it")
		doll_chest.call("_drop_data", Vector2.ZERO, data)
		check(moves.size() == 1 and int(moves[0][0]) == 0x0101 and int(moves[0][1]) == 0x0005, "dropping sends a move")
		check(str(doll_chest.get("tooltip_text")) == "Chest", "an empty doll square names its slot")
		check(str(chest_slot.get("tooltip_text")).contains("Compared to nothing worn"), "pack tooltips compare with what is worn")
		chest_slot.call("_gui_input", _right_click())
		check(uses == [0x0101], "right-click uses (equips) an item")
		ui.show_vendor({"npc_id": 42, "name": "Tamsin", "greeting": "Hello", "sell_permille": 250,
			"entries": [{"item_id": "longsword_t1", "price": 20, "stock": -1, "buyback": false}, {"item_id": "rat_whisker", "price": 2, "stock": 3, "buyback": true}]})
		check(ui.is_vendor_open(), "vendor window opens")
		chest_slot.call("_gui_input", _right_click())
		check(sells.size() == 1 and int(sells[0][0]) == 42 and int(sells[0][1]) == 0x0101, "right-click sells while a vendor is open")
		var buys: Array = []
		ui.vendor_buy.connect(func(npc: int, id: String, n: int, bb: bool) -> void: buys.append([npc, id, n, bb]))
		for b: Node in (ui.get("_vendor_list") as Node).find_children("*", "Button", true, false):
			(b as Button).pressed.emit()
		check(buys.size() == 2 and str(buys[0][1]) == "longsword_t1" and bool(buys[1][3]), "buy buttons, including buyback")
	ui.show_trade({"trade_id": 1, "partner_id": 7, "partner_name": "Bob", "mine": [{"index": 2, "item_id": "trail_rations", "count": 5, "expires_ms": 0}],
		"my_coin": 10, "my_accept": false, "theirs": [{"index": 0, "item_id": "longsword_t2", "count": 1, "expires_ms": 0}], "their_coin": 0, "their_accept": true})
	check(ui.is_trading(), "trade window opens")
	check(str(((ui.get("_trade_theirs") as Node).get_child(0)).get("item_id")) == "longsword_t2", "their offer is shown")
	check(str((ui.get("_trade_status") as Label).text).contains("(accepted)"), "acceptance is shown")
	ui.close_trade({"trade_id": 1, "completed": true, "message": "The trade is complete."})
	check(not ui.is_trading(), "trade window closes")
	var rolled: Array = []
	ui.roll_choice.connect(func(r: int, c: int) -> void: rolled.append([r, c]))
	ui.show_roll({"roll_id": 9, "corpse_id": 3, "item_id": "plate_t2_chest", "count": 1, "expires_ms": 30000, "can_need": false})
	await process_frame
	var need_disabled: bool = false
	for b: Node in (ui.get("_rolls_box") as Node).find_children("*", "Button", true, false):
		if (b as Button).text == "Need":
			need_disabled = (b as Button).disabled
		if (b as Button).text == "Greed":
			(b as Button).pressed.emit()
	check(need_disabled, "need is disabled when you cannot use it")
	check(rolled == [[9, 1]], "greed answers the roll")
	ui.show_loot({"corpse_id": 5, "name": "a rat's corpse", "coin": 0, "items": [{"index": 0, "item_id": "rat_whisker", "count": 2, "owner": "Bob", "mine": false}]})
	check(ui.is_loot_open() and ui.loot_corpse() == 5, "loot window")
	var take_disabled: bool = false
	for b: Node in (ui.get("_loot_list") as Node).find_children("*", "Button", true, false):
		take_disabled = (b as Button).disabled
	check(take_disabled, "items reserved for someone else cannot be taken")
	ui.queue_free()


func _test_guild_bank() -> void:
	section("guild bank")
	var ui: ItemUi = ItemUi.new()
	root.add_child(ui)
	await process_frame
	ui.set_inventory({"coin": 100, "bank_coin": 0, "bank_slots": 16, "items": [{"slot": 0x0101, "item_id": "rat_whisker", "count": 5, "expires_ms": 0}]})
	var looks: Array[bool] = []
	ui.guild_bank_look.connect(func(on: bool) -> void: looks.append(on))
	var moves: Array = []
	ui.guild_bank_move.connect(func(d: bool, c: int, id: String, n: int) -> void: moves.append([d, c, id, n]))
	var own: Array = []
	ui.move_item.connect(func(f: int, t: int, n: int) -> void: own.append([f, t, n]))
	var coins: Array = []
	ui.guild_bank_coin.connect(func(d: bool, n: int) -> void: coins.append([d, n]))
	var notices: Array[String] = []
	ui.notice.connect(func(t: String) -> void: notices.append(t))
	ui.show_bank({"npc_id": 3, "name": "Odell", "slots": 16})
	check(ui.is_bank_open() and not ui.is_guild_bank_open() and looks.is_empty(), "the bank opens on one's own side")
	ui.show_guild_page(true)
	check(looks == [true] and ui.is_guild_bank_open(), "turning to the guild's side asks for it")
	var pack: Control = null
	for n: Node in ui.find_children("*", "Panel", true, false):
		if n.get("role") == "inv" and n.get("code") == 0x0101 and not n.is_queued_for_deletion():
			pack = n as Control
	pack.call("_gui_input", _right_click())
	check(moves.is_empty() and notices.size() == 1, "nothing goes in without a guild")
	var w: Dictionary = {"guild_id": 4, "coin": 1234, "slots": 48, "may_deposit": true, "may_withdraw": false,
		"items": [{"slot": 2, "item_id": "rat_whisker", "count": 7}, {"slot": 50, "item_id": "longsword_t1", "count": 1}],
		"log": [{"ago": 30, "who": "Brenna", "kind": 1, "item_id": "longsword_t1", "amount": 1}, {"ago": 7300, "who": "Aldric", "kind": 2, "item_id": "", "amount": 250},
			{"ago": 200000, "who": "Aldric", "kind": 0, "item_id": "rat_whisker", "amount": 7}]}
	ui.set_guild_bank(w)
	var page: Control = ui.guild_page
	var grid: Node = page.get("_grid")
	check(grid.get_child_count() == 51 and int(grid.get_child(2).get("count")) == 7 and str(grid.get_child(50).get("item_id")) == "longsword_t1",
		"each stack lies in its slot, one past the end too")
	check(page.call("line_text", w["log"][0]) == "just now: Brenna took out %s" % ItemDb.name_of("longsword_t1"), "the list: an item out")
	check(page.call("line_text", w["log"][1]) == "2 h ago: Aldric put in %s" % ItemDb.format_coin(250), "the list: coin in")
	check(page.call("line_text", w["log"][2]) == "2 days ago: Aldric put in 7 x %s" % ItemDb.name_of("rat_whisker"), "the list: a stack in")
	pack.call("_gui_input", _right_click())
	check(moves == [[true, 0x0101, "rat_whisker", 0]] and own.is_empty(), "right-click puts a stack in the guild's bank, not one's own")
	grid.get_child(2).call("_gui_input", _right_click())
	check(moves.size() == 1 and grid.get_child(2).call("_get_drag_data", Vector2.ZERO) == null, "what the rank may not take out stays")
	check((page.get("_take") as Button).disabled and not (page.get("_put") as Button).disabled, "the buttons say so")
	w["may_withdraw"] = true
	ui.set_guild_bank(w)
	pack.call("_drop_data", Vector2.ZERO, {"kind": "item", "code": 2, "item_id": "rat_whisker", "count": 1, "source": "gbank"})
	check(moves.size() == 2 and moves[1] == [false, 2, "rat_whisker", 1], "dragged onto the pack, it comes out")
	grid.get_child(0).call("_drop_data", Vector2.ZERO, {"kind": "item", "code": 0x0101, "item_id": "rat_whisker", "count": 0, "source": "inv"})
	check(moves.size() == 3 and moves[2] == [true, 0x0101, "rat_whisker", 0], "and dragged from it, it goes in")
	(page.get("_amount") as LineEdit).text = "2g"
	(page.get("_take") as Button).pressed.emit()
	(page.get("_amount") as LineEdit).text = "nonsense"
	(page.get("_put") as Button).pressed.emit()
	check(coins == [[false, ItemUi.parse_coin("2g")]] and notices.size() == 2, "coin by the amount typed")
	# Phase 71: room and limits, for the leader; what is left of the day, for a rank that has one.
	check(not (page.get("_lead") as Control).visible and not (page.get("_today") as Control).visible, "neither the leader's buttons nor an allowance where there are none")
	var rooms: Array = []
	ui.guild_bank_room.connect(func(n: int) -> void: rooms.append(n))
	var limits: Array = []
	ui.guild_bank_limit.connect(func(rk: int, n: int, c: int) -> void: limits.append([rk, n, c]))
	w.merge({"leads": true, "slots": 96, "next_slots": 0, "next_cost": 0, "left_stacks": 65535, "left_coin": -1, "day_left": 7300,
		"limits": [{"rank": 1, "name": "Officer", "stacks": 3, "coin": 5000}]}, true)
	ui.set_guild_bank(w)
	check((page.get("_room") as Button).disabled and grid.get_child_count() == 96, "the largest bank shows its 96 places and offers no more")
	check((page.get("_grid_scroll") as Control).custom_minimum_size.y < 200.0, "and is no taller for it")
	w.merge({"next_slots": 108, "next_cost": 60000}, true)
	ui.set_guild_bank(w)
	(page.get("_room") as Button).pressed.emit()
	check(rooms.is_empty() and (page.get("_room") as Button).text.contains(ItemDb.format_coin(60000)), "one click asks")
	(page.get("_room") as Button).pressed.emit()
	check(rooms.is_empty(), "a double click is no answer")
	page.set("_room_asked_ms", -1000)
	(page.get("_room") as Button).pressed.emit()
	check(rooms == [108], "the next buys the size that was shown")
	var typed: Array[Node] = (page.get("_limits") as Node).find_children("*", "LineEdit", true, false)
	check(typed.size() == 2 and (typed[0] as LineEdit).text == "3" and (typed[1] as LineEdit).text == "5p", "a rank's limits as they are")
	(typed[0] as LineEdit).text = ""
	ui.set_guild_bank(w)
	check((page.get("_limits") as Node).find_children("*", "LineEdit", true, false)[0] == typed[0] and (typed[0] as LineEdit).text == "", "somebody's move does not undo what is being typed")
	page.emit_signal("limit_asked", 1, "", "2p")
	page.emit_signal("limit_asked", 1, "4", "")
	page.emit_signal("limit_asked", 1, "0", "0")
	page.emit_signal("limit_asked", 1, "many", "")
	page.emit_signal("limit_asked", 1, "1", "lots")
	page.emit_signal("limit_asked", 1, "1", ",")
	check(limits == [[1, 65535, 2000], [1, 4, -1], [1, 0, 0]] and notices.size() == 5, "empty is no limit, nonsense is refused")
	check(page.call("today_text", {"left_stacks": 1, "left_coin": 0, "day_left": 7300}) == "Today you may still take out 1 stack and no more coin (a new day in 2 h).", "the day's allowance")
	w.merge({"left_stacks": 0, "left_coin": 0, "day_left": 7300}, true)
	ui.set_guild_bank(w)
	looks.clear()
	page.set("_said_ms", Time.get_ticks_msec() - 3700 * 1000)
	page.call("_tick_day")
	check(looks.is_empty() and (page.get("_today") as Label).text.contains("in 1 h"), "the hours run down while the page is open")
	page.set("_said_ms", Time.get_ticks_msec() - 7302 * 1000)
	page.call("_tick_day")
	check(looks == [true], "past midnight the new day's allowance is asked for")
	looks.assign([true])
	check(ItemUi.parse_coin(ItemDb.format_coin(9007199254740993)) == 9007199254740993, "a great fortune is read back to the copper")
	check(page.call("today_text", {"left_stacks": 65535, "left_coin": -1, "day_left": 5}) == "", "no limit, no words")
	check(page.call("line_text", {"ago": 5, "who": "Aldric", "kind": 4, "item_id": "", "amount": 50000}) == "just now: Aldric bought more room for 50p", "the list: more room")
	var sent: PackedByteArray = ProtoLib.encode_guild_bank_limit({"rank": 1, "stacks": 65535, "coin": -1})
	check(sent.size() == 13 and sent.slice(3).hex_encode() == "ff".repeat(10), "no limit goes over the wire as all bits set")
	ui.set_guild_bank({"guild_id": 0, "coin": 0, "slots": 0, "may_deposit": false, "may_withdraw": false, "items": [], "log": []})
	check(not (page.get("_grid_scroll") as Control).visible and not (page.get("_lead") as Control).visible and str((page.get("_note") as Label).text).contains("not in a guild"), "put out of the guild, nothing of it shows")
	ui.show_bank({"npc_id": 0, "name": "", "slots": 0})
	check(looks == [true, false] and not ui.is_bank_open() and not page.visible, "walking away looks away")
	ui.queue_free()


func _right_click() -> InputEventMouseButton:
	var e: InputEventMouseButton = InputEventMouseButton.new()
	e.button_index = MOUSE_BUTTON_RIGHT
	e.pressed = true
	return e


func _test_equipment_visuals() -> void:
	section("equipment visuals")
	var held: Dictionary = VisualLibrary.equipment_held({"main_hand": "longsword_t3", "off_hand": "dagger_t2", "ranged": "shortbow_t1"})
	check(held.has("main_hand") and held.has("off_hand") and held.has("back"), "worn weapons become held visuals")
	check(str((held["off_hand"] as Dictionary).get("attach_point", "")) == "off_hand", "a main-hand mesh in the off hand attaches there")
	var bare: Dictionary = VisualLibrary.player_look("highlander", 0, "warrior", {"main_hand": "", "off_hand": "", "ranged": ""})
	check((bare["held"] as Dictionary).is_empty(), "nothing worn, nothing held (no class training gear)")
	var classic: Dictionary = VisualLibrary.player_look("highlander", 0, "warrior")
	check(not (classic["held"] as Dictionary).is_empty(), "previews keep the class look")
	var r: RemoteEntity = RemoteEntity.new()
	r.setup({"entity_id": 77, "kind": 0, "name": "Armed", "race": "highlander", "class_id": "warrior", "level": 5, "x": 0.0, "y": 0.0, "z": 0.0,
		"yaw": 0.0, "hp_pct": 100, "flags": 0, "scale": 1.0, "gender": 0, "flags2": 0, "model": "", "owner_id": 0,
		"main_hand": "mace_t2", "off_hand": "", "ranged": "", "chest": "leather_t1_chest", "head": ""}, 0.0)
	check(str((r.look()["model"] as Dictionary).get("id")) == "polyfork_human_assassin", "a spawned player wears its chest piece's outfit")
	check((r.look()["held"] as Dictionary).has("main_hand"), "a spawned player holds its worn weapon")
	r.set_equipment({"main_hand": "", "off_hand": "buckler_t1", "ranged": "", "chest": "", "head": ""})
	check((r.look()["held"] as Dictionary).has("off_hand") and not (r.look()["held"] as Dictionary).has("main_hand"), "equipment changes update the look")
	r.free()


# ------------------------------------------------------------------------------ Phase 6: world

## The dungeon generator and the collision rule must match the server's (server/tests/test_world.cpp
## pins the same numbers).
func _test_world_geometry() -> void:
	section("world geometry")
	check(DungeonGen.xorshift_first(1) == 270369, "xorshift32 from 1 matches the server")
	var d: DungeonGen = DungeonGen.new()
	d.seed_value = 12345
	d.rooms_wanted = 10
	d.generate()
	check(d.rooms.size() == 10, "exact room count")
	check(d.hash_value() == 3734157024, "golden dungeon hash matches the server (got %d)" % d.hash_value())
	var g: ZoneGeom = ZoneGeom.new()
	g.circles.append(PackedFloat32Array([0.0, 0.0, 2.0]))
	check(near(g.resolve(Vector2(1.0, 0.0), 0.5).x, 2.5, 0.001), "pushed out of a circle")
	var b: ZoneGeom = ZoneGeom.new()
	b.boxes.append(PackedFloat32Array([0.0, 0.0, 5.0, 1.0, PI / 2.0]))
	var out: Vector2 = b.resolve(Vector2(0.5, 3.0), 0.4)
	check(near(out.x, 1.4, 0.001) and near(out.y, 3.0, 0.001), "out of a rotated box through its nearest face")
	check(b.overlaps(0.0, 4.0, 0.4) and not b.overlaps(4.0, 0.0, 0.4), "rotated box overlap")
	var t: ZoneGeom = ZoneGeom.new()
	t.tile_w = 3
	t.tile_h = 3
	t.tile_cell = 2.0
	t.tiles = PackedByteArray([1, 1, 1, 1, 0, 1, 1, 1, 1])
	check(t.resolve(Vector2(2.1, 3.0), 0.4).x >= 2.4 - 0.0001, "out of a wall tile")
	check(t.overlaps(-5.0, -5.0, 0.1), "outside the tile grid is wall")
	# Phase 19 (audit M15): a body near a solid cell's corner is tested as a circle against its box, as the
	# server does: diagonally clear of the corner is not blocked, though a square around it would touch.
	var corner: ZoneGeom = ZoneGeom.new()
	corner.tile_w = 3
	corner.tile_h = 3
	corner.tile_cell = 2.0
	corner.tiles = PackedByteArray([1, 0, 0, 0, 0, 0, 0, 0, 0])  # only the first cell is wall
	check(not corner.overlaps(2.35, 2.35, 0.4), "clear of a wall cell's corner, diagonally")
	check(corner.overlaps(2.2, 2.2, 0.4), "but touching it closer in")
	# The same slide along a wall as the server's movement test.
	var w: ZoneGeom = ZoneGeom.new()
	w.boxes.append(PackedFloat32Array([5.0, 0.0, 1.0, 10.0, 0.0]))
	w.hills.append(PackedFloat32Array([0.0, 0.0, 50.0, 4.0]))
	var p: Vector3 = Vector3.ZERO
	for i: int in range(40):
		p = w.step(p, 0.8, 0.6, 7.0, 0.05, Rect2(-100, -100, 200, 200), 0.4)
	check(p.x <= 3.6 + 0.001 and p.z > 5.0, "slides along a wall")
	check(near(p.y, w.height(p.x, p.z), 0.0001), "follows the terrain")
	# A wall against the zone's edge never traps a body (the server's movement test does the same).
	var edge: ZoneGeom = ZoneGeom.new()
	edge.boxes.append(PackedFloat32Array([0.5, 5.0, 0.5, 5.0, 0.0]))
	var q: Vector3 = Vector3(1.5, 0.0, 5.0)
	var trapped: bool = false
	for i: int in range(20):
		q = edge.step(q, -1.0, 0.0, 7.0, 0.05, Rect2(0, 0, 10, 10), 0.4)
		trapped = trapped or edge.overlaps(q.x, q.z, 0.4)
	check(not trapped, "the edge clamp never pushes into a wall")
	var r: Vector3 = Vector3(0.25, 0.0, 5.0)
	for i: int in range(20):
		r = edge.step(r, 1.0, 0.0, 7.0, 0.05, Rect2(0, 0, 10, 10), 0.4)
	check(r.x > 1.4 and not edge.overlaps(r.x, r.z, 0.4), "walks out of a wall at the edge")
	# Phase 25: the same river and bridge numbers as the server's terrain test.
	var rv: ZoneGeom = ZoneGeom.new()
	rv.add_river(PackedFloat32Array([-50.0, 0.0, 50.0, 0.0]), 10.0, 5.0, -0.4, 1.2)
	check(near(rv.ground(0.0, 0.0), -1.6, 0.0001) and near(rv.ground(0.0, 2.5), -1.3, 0.0001) and near(rv.ground(0.0, 5.0), -0.4, 0.0001),
		"a river's bed: deepest in the middle, at its level at the water's edge")
	check(near(rv.ground(0.0, 7.5), -0.2, 0.0001) and rv.ground(0.0, 10.0) == 0.0 and near(rv.ground(55.0, 0.0), -0.4, 0.0001)
		and near(rv.ground(57.5, 0.0), -0.2, 0.0001) and rv.ground(61.0, 0.0) == 0.0, "its banks rise to the ground, round its ends too")
	rv.hills.append(PackedFloat32Array([0.0, 30.0, 8.0, -3.0]))
	check(near(rv.ground(0.0, 30.0), -3.0, 0.0001), "lower ground stays as it is")
	rv.bridges.append(PackedFloat32Array([0.0, 0.0, 0.0, 20.0, 4.0, 0.3]))
	check(near(rv.height(0.0, 0.0), 0.3, 0.0001) and near(rv.ground(0.0, 0.0), -1.6, 0.0001) and near(rv.height(0.0, 9.9), 0.3, 0.0001)
		and rv.height(0.0, 10.5) == rv.ground(0.0, 10.5) and rv.height(3.0, 0.0) == rv.ground(3.0, 0.0), "a bridge's deck carries walkers over the bed")
	var turned: ZoneGeom = ZoneGeom.new()
	turned.bridges.append(PackedFloat32Array([0.0, 0.0, 1.5707964, 20.0, 4.0, 2.0]))
	check(near(turned.height(9.0, 0.0), 2.0, 0.0001) and turned.height(0.0, 9.0) == 0.0, "turned a quarter, it runs along +X")
	var walker: Vector3 = Vector3(0.0, 0.0, -8.0)
	for i: int in range(20):
		walker = rv.step(walker, 0.0, 1.0, 7.0, 0.05, Rect2(-100, -100, 200, 200), 0.4)
	check(near(walker.y, 0.3, 0.0001), "walking across, a body stays on the deck")


## Every bundled zone loads, its geometry is sane, and dungeons build their rooms.
func _test_zone_data() -> void:
	section("zone data")
	var files: PackedStringArray = DirAccess.get_files_at(ZoneData.DATA_DIR)
	var n: int = 0
	for f: String in files:
		if not f.ends_with(".json"):
			continue
		n += 1
		var z: ZoneData = ZoneData.new()
		z.load_file(f.get_basename())
		check(z.loaded, "%s loads" % f)
		check(z.layout_hash() != 0, "%s has a layout hash" % f)
		check(z.bounds.size.x > 0.0 and z.bounds.size.y > 0.0, "%s has bounds" % f)
		if z.kind == "dungeon":
			check(z.dungeon != null and not z.dungeon.rooms.is_empty(), "%s builds its rooms" % f)
			for l: Variant in z.zone_lines():
				var ld: Dictionary = l as Dictionary
				check(not z.geom.overlaps(float(ld["x"]), float(ld["z"]), 0.3), "%s: its exit is on the floor" % f)
		for l2: Variant in z.zone_lines():
			check(FileAccess.file_exists(ZoneData.DATA_DIR.path_join(str((l2 as Dictionary)["to"]) + ".json")), "%s: line target bundled" % f)
		var root: Node3D = Node3D.new()
		get_root().add_child(root)
		ZoneBuilder.build(root, z)
		check(root.get_child_count() > 2, "%s builds visuals" % f)
		root.queue_free()
	check(n >= 4, "zones are bundled")
	var world: Variant = JSON.parse_string(FileAccess.get_file_as_string("res://data/world.json"))
	check(world is Dictionary and (world as Dictionary).has("zones"), "the world map index is bundled")


## Phase 24: the sky through the day (sun, moon, stars, lamps) and the weather (cloud, fog, light, what
## falls, its sound, lightning), as the server's WorldTime sets them.
func _test_sky_and_weather() -> void:
	section("day, night and weather")
	# Daylight keys blend, wrapping past midnight.
	var keys: Array = (SkyCycleLib.daylight().get("keys", []) as Array)
	check(keys.size() >= 4, "the daylight keys are bundled")
	var noon: Dictionary = SkyCycleLib.daylight_at(keys, 13.0)
	var midnight: Dictionary = SkyCycleLib.daylight_at(keys, 0.0)
	check(is_equal_approx(float(noon["sun_energy"]), 1.0) and float(noon["stars"]) == 0.0 and noon["sky"] == Color.WHITE, "midday is the zone as it is")
	check(float(midnight["stars"]) > 0.9 and (midnight["sky"] as Color).v < 0.4 and float(midnight["lamps"]) > float(noon["lamps"]), "midnight is dark, starry and lamplit")
	var wrap: Array = [{"hour": 22.0, "stars": 1.0}, {"hour": 2.0, "stars": 0.0}]
	check(is_equal_approx(float(SkyCycleLib.daylight_at(wrap, 0.0)["stars"]), 0.5) and is_equal_approx(float(SkyCycleLib.daylight_at(wrap, 23.0)["stars"]), 0.75),
		"keys blend across midnight")
	check(is_equal_approx(float(SkyCycleLib.daylight_at([], 3.0)["sun_energy"]), 1.0), "no keys: the zone as it is")
	# The sun by day, the moon by night, never along the ground.
	var p_noon: Vector3 = SkyCycleLib.sun_pose(13.0, 6.0, 20.0, 52.0, 48.0)
	var p_rise: Vector3 = SkyCycleLib.sun_pose(6.0, 6.0, 20.0, 52.0, 48.0)
	var p_night: Vector3 = SkyCycleLib.sun_pose(1.0, 6.0, 20.0, 52.0, 48.0)
	check(is_equal_approx(p_noon.x, 52.0) and is_equal_approx(p_noon.y, 0.0) and is_equal_approx(p_noon.z, 1.0), "the sun stands highest halfway through the day")
	check(is_equal_approx(p_rise.x, SkyCycleLib.MIN_PITCH) and p_rise.z == 0.0 and p_rise.y < -70.0, "at sunrise it sits low in the east, faded out")
	check(p_night.x > 40.0 and p_night.z == 1.0, "the moon rides high at night")
	# Weather looks scale with strength; cloud cover never thins below the biome's own.
	var clear: Dictionary = SkyCycleLib.weather_params("clear", 0, 0.35)
	var storm: Dictionary = SkyCycleLib.weather_params("storm", 100, 0.35)
	var half: Dictionary = SkyCycleLib.weather_params("storm", 50, 0.35)
	check(is_equal_approx(float(clear["cover"]), 0.35) and float(clear["fog"]) == 1.0 and float(clear["light"]) == 1.0, "clear weather keeps the biome's look")
	check(float(storm["cover"]) == 1.0 and float(storm["fog"]) > 2.0 and float(storm["light"]) < 0.5, "a storm is overcast, foggy and dark")
	check(is_equal_approx(float(half["fog"]), (1.0 + float(storm["fog"])) / 2.0), "half a storm is halfway there")
	check(is_equal_approx(float(SkyCycleLib.weather_params("mist", 100, 0.95)["cover"]), 0.95), "weather never thins a biome's clouds")
	var mid: Dictionary = SkyCycleLib.blend(clear, storm, 0.5)
	check(is_equal_approx(float(mid["fog"]), float(half["fog"])) and (mid["clouds"] as Color).is_equal_approx((clear["clouds"] as Color).lerp(storm["clouds"] as Color, 0.5)), "looks blend number by number and colour by colour")

	# A hub with lamps, built as the game builds it, with a camera.
	var root3: Node3D = Node3D.new()
	get_root().add_child(root3)
	var cam: Camera3D = Camera3D.new()
	root3.add_child(cam)
	cam.current = true
	var z: ZoneData = ZoneData.new()
	z.load_file("emberhold")
	ZoneBuilder.build(root3, z)
	var cycle: SkyCycleLib = root3.get_node_or_null("SkyCycle") as SkyCycleLib
	check(cycle != null, "a zone with a sky gets a SkyCycle")
	if cycle == null:
		root3.queue_free()
		return
	check(cycle.lamp_count() > 0, "the hub's lamps and braziers are found")
	check(float(cycle.base["fog_density"]) > 0.0, "the hub has fog for the weather to thicken")
	# Phase 50: a campfire burns low by day, smoking, and is built up at dusk; its light is its own, not a lamp's.
	var hearth: Node3D = (load("res://zones/props/campfire.tscn") as PackedScene).instantiate() as Node3D
	root3.add_child(hearth)
	var lamps_before: int = cycle.lamp_count()
	var first_lamp: OmniLight3D = root3.find_children("Light", "OmniLight3D", true, false).filter(func(n: Node) -> bool: return n.has_meta("base_energy"))[0] as OmniLight3D
	var as_built: float = float(first_lamp.get_meta("base_energy"))
	cycle.collect_lamps(root3)
	cycle.collect_lamps(root3)
	check(cycle.lamp_count() == lamps_before and cycle.fires().size() == 1 and hearth.find_children("Fire*", "", false, false).size() == 1, "a campfire is lit once, and is no lamp")
	check(is_equal_approx(float(first_lamp.get_meta("base_energy")), as_built), "looking for the lamps again does not dim them")
	var blaze: Node3D = cycle.fires()[0]
	var hearth_light: OmniLight3D = hearth.get_node("Light") as OmniLight3D
	var seen_at: Dictionary = {}
	for at_hour: float in [12.0, 19.0, 20.5, 23.0, 5.0, 9.0]:
		cycle.set_clock(at_hour * 60.0, 0.0)
		cycle.apply()
		seen_at[at_hour] = [float(blaze.call("height")), hearth_light.light_energy, (blaze.get("smoke") as CPUParticles3D).emitting]
	check(float(seen_at[12.0][0]) < 0.8 and bool(seen_at[12.0][2]), "at noon it burns low and smokes (%s)" % [seen_at[12.0]])
	check(float(seen_at[23.0][0]) > float(seen_at[12.0][0]) * 2.0 and float(seen_at[23.0][1]) > float(seen_at[12.0][1]) * 4.0 and not bool(seen_at[23.0][2]),
		"by night it burns high and clear (%s)" % [seen_at[23.0]])
	check(float(seen_at[19.0][0]) < float(seen_at[20.5][0]) and float(seen_at[9.0][0]) < float(seen_at[5.0][0]), "it is built up at dusk and left to burn down in the morning")
	var nights: Array[bool] = []
	cycle.night_changed.connect(func(n: bool) -> void: nights.append(n))
	cycle.set_clock(13.0 * 60.0, 0.0)
	cycle.set_weather("clear", 0, false)
	cycle.apply()
	var sun_noon: float = cycle.sun.light_energy
	var lamp: OmniLight3D = root3.find_children("Light", "OmniLight3D", true, false)[0] as OmniLight3D
	var lamp_noon: float = lamp.light_energy
	var fog_clear: float = cycle.env.fog_density
	check(cycle.env.ambient_light_source == Environment.AMBIENT_SOURCE_SKY and is_equal_approx(cycle.env.ambient_light_sky_contribution, 1.0),
		"at midday the sky lights the zone as built")
	check(is_equal_approx(sun_noon, float(cycle.base["sun_energy"])), "at midday the sun shines as the biome sets it")
	cycle.set_clock(0.0, 0.0)
	cycle.apply()
	check(cycle.is_night and nights == [true], "midnight is night, and the world hears so")
	check(cycle.sun.light_energy < sun_noon * 0.5 and lamp.light_energy > lamp_noon * 2.0, "by night the moon is dim and the lamps bright")
	check(float(cycle.sky_mat.get_shader_parameter("stars")) > 0.5, "the stars are out")
	check(cycle.env.ambient_light_sky_contribution < 0.7 and cycle.env.ambient_light_color == Color.BLACK, "and the ambient light is dimmer")
	cycle.set_clock(13.0 * 60.0, 0.0)
	cycle.apply()
	check(not cycle.is_night and nights == [true, false], "and back to day")
	# The clock runs on from the server's time.
	cycle.set_clock(100.0, 3000.0)
	cycle.advance_clock(3.0)
	check(absf(cycle.minute - 101.0) < 0.01, "the clock runs a game minute every 3 s")
	cycle._process(0.016)
	check(cycle.minute >= 101.0 and cycle.minute < 101.1, "and on by real time between frames")
	cycle.set("_clock_us", int(cycle.get("_clock_us")) - 3000000)  # a 3 s stall: the frame's delta says 0.016
	var before_stall: float = cycle.minute
	cycle._process(0.016)
	check(cycle.minute - before_stall > 0.99 and cycle.minute - before_stall < 1.1, "a stalled frame still moves the clock its real time")
	cycle.set_clock(1439.5, 3000.0)
	cycle.advance_clock(3.0)
	check(absf(cycle.minute - 0.5) < 0.01, "and past midnight to 0")
	cycle.set_clock(13.0 * 60.0, 0.0)
	# Rain: thicker cloud and fog, rain falling around the camera, its sound on the weather channel.
	var au: Node = get_root().get_node_or_null("/root/Audio")
	cycle.set_weather("rain", 80, false)
	cycle.apply()
	var fx: Node = cycle.fx
	check(cycle.env.fog_density > fog_clear * 1.5 and float(cycle.sky_mat.get_shader_parameter("cover")) > float(cycle.base["cover"]), "rain brings cloud and fog at once")
	check(cycle.env.ambient_light_sky_contribution < 0.8, "and dims the light")
	check((fx.get("layers") as Array).size() == 1 and int(fx.call("falling")) > 100, "rain falls around us")
	check(au == null or str((au.get("channel_event") as Dictionary).get("weather", "")) == "rain_loop", "rain plays on the weather channel")
	# A change while we watch fades: halfway through, halfway there; the old rain thins out and goes.
	cycle.set_weather("clear", 0, true)
	cycle.apply()
	var fog_rain: float = cycle.env.fog_density
	check(fog_rain > fog_clear * 1.5, "a fading change starts from what is drawn")
	cycle._process(SkyCycleLib.FADE_S / 2.0)
	cycle.apply()
	check(cycle.env.fog_density < fog_rain and cycle.env.fog_density > fog_clear, "halfway through the fade, halfway there")
	cycle._process(SkyCycleLib.FADE_S)
	cycle.apply()
	check(is_equal_approx(cycle.env.fog_density, fog_clear), "the fade ends at the new weather")
	fx._process(WeatherFxLib.FADE_S + 1.0)
	check((fx.get("layers") as Array).is_empty(), "the old rain is gone once faded")
	check(au == null or str((au.get("channel_event") as Dictionary).get("weather", "x")) == "", "and its sound with it")
	# Snow drifts and turns; a storm flashes lightning.
	cycle.set_weather("snow", 90, false)
	var flakes: CPUParticles3D = ((fx.get("layers") as Array)[0] as Dictionary)["node"] as CPUParticles3D
	check(flakes.angle_max > 0.0 and flakes.lifetime > 2.0 and flakes.color_ramp != null, "snowflakes drift, turn and fade in and out")
	cycle.set_weather("storm", 100, false)
	fx.set("_flash_in", 0.001)
	fx._process(0.01)
	check(float(cycle.get("_flash")) > 0.5, "a storm's lightning lights the world")
	cycle._process(1.0)
	check(float(cycle.get("_flash")) == 0.0, "for a moment")
	# A storm at strength 0 looks clear: no lightning, no sound.
	cycle.set_weather("storm", 0, false)
	check(int(fx.get("_flash_in")) < 0 and (au == null or str((au.get("channel_event") as Dictionary).get("weather", "x")) == ""), "a storm at strength 0 neither flashes nor sounds")
	# A new effects quality rebuilds what falls.
	cycle.set_weather("snow", 90, false)
	var before: Node = ((fx.get("layers") as Array)[0] as Dictionary)["node"] as Node
	fx.call("_on_quality_changed")
	var after: Array = fx.get("layers") as Array
	check(after.size() == 1 and (after[0] as Dictionary)["node"] != before and str(fx.get("kind")) == "snow", "a quality change rebuilds the snow")
	cycle.set_weather("rain", 80, true)
	fx._process(WeatherFxLib.FADE_S / 2.0)
	fx.call("_on_quality_changed")
	var mid_fade: Array = fx.get("layers") as Array
	check(mid_fade.size() == 2 and is_equal_approx(float((mid_fade[0] as Dictionary)["level"]), 0.5) and is_equal_approx(float((mid_fade[1] as Dictionary)["level"]), 0.5)
		and float((mid_fade[0] as Dictionary)["target"]) == 0.0, "and keeps a fade where it stood")
	# Through the real settings: a light snow too thin to draw at Low comes back at High.
	var settings: Node = get_root().get_node_or_null("/root/Settings")
	if settings != null:
		var was_quality: String = str(settings.get("quality"))
		var snow_precip: Dictionary = ((EnvironmentArtLib.data()["weather"] as Dictionary)["snow"] as Dictionary)["precip"] as Dictionary
		var was_count: Variant = snow_precip["count"]
		snow_precip["count"] = 20
		settings.set("quality", "high")
		settings.call("apply_quality")
		cycle.set_weather("snow", 100, false)
		check((fx.get("layers") as Array).size() == 1 and int(fx.call("falling")) == 20, "a light snow at High")
		settings.set("quality", "low")
		settings.call("apply_quality")
		check((fx.get("layers") as Array).is_empty(), "too thin to draw at Low")
		settings.set("quality", "high")
		settings.call("apply_quality")
		check((fx.get("layers") as Array).size() == 1 and int(fx.call("falling")) == 20 and float(((fx.get("layers") as Array)[0] as Dictionary)["level"]) == 1.0,
			"and back at High")
		snow_precip["count"] = was_count
		settings.set("quality", was_quality)
		settings.call("apply_quality")
	# Weather it does not know looks clear; no precipitation without a look.
	cycle.set_weather("hail", 70, false)
	check((fx.get("layers") as Array).is_empty() and is_equal_approx(float(SkyCycleLib.weather_params("hail", 70, 0.3)["cover"]), 0.3), "an unknown weather looks clear")
	cycle.set_weather("rain", 80, false)
	check(au == null or str((au.get("channel_event") as Dictionary).get("weather", "")) == "rain_loop", "rain sounds again")
	root3.queue_free()
	await process_frame
	check(au == null or str((au.get("channel_event") as Dictionary).get("weather", "x")) == "", "leaving the zone silences the weather")
	# A dungeon has no sky.
	var root4: Node3D = Node3D.new()
	get_root().add_child(root4)
	var dz: ZoneData = ZoneData.new()
	dz.load_file("hollowmere_crypts")
	ZoneBuilder.build(root4, dz)
	check(root4.get_node_or_null("SkyCycle") == null, "a dungeon has no sky cycle")
	root4.queue_free()


## Phase 25: roads and rivers painted into the ground's mask, river water, bridges, gateways and veils.
func _test_routes() -> void:
	section("roads and rivers")
	var Routes := preload("res://scripts/world/routes.gd")
	var Surfaces := preload("res://scripts/world/surfaces.gd")
	var z: ZoneData = ZoneData.new()
	z.from_doc({"id": "routes_test", "kind": "outdoor", "bounds": {"min_x": -100, "min_z": -100, "max_x": 100, "max_z": 100},
		"theme": {"biome": "meadow"},
		"terrain": {"base": 0.0, "rivers": [{"points": [[-150, 40], [150, 40]], "width": 10, "bank": 5, "level": -0.4, "depth": 1.2}],
			"bridges": [{"x": 0, "z": 40, "yaw": 0.0, "length": 24, "width": 5, "deck": 0.25}]},
		"zone_lines": [{"id": "to_town", "x": -94, "z": 0, "hx": 6, "hz": 30, "to": "emberhold", "entry": "east_gate",
			"gate": {"x": -84, "z": 0, "yaw": 1.5708}}],
		"roads": [{"kind": "path", "width": 5, "points": [[0, -90], [0, 90]]}, {"kind": "street", "width": 20, "points": [[-60, -60]]},
			{"kind": "path", "width": 5, "points": "bad"}, "bad", {"kind": "path", "points": []}]})
	check(Routes.roads(z).size() == 2, "malformed roads are skipped")
	var on_path: Color = Routes.sample(z, 0.0, -50.0)
	check(on_path.r > 0.9 and on_path.g == 0.0 and Routes.sample(z, 6.0, -50.0).r == 0.0, "a path is painted its width wide")
	check(Routes.sample(z, -52.0, -60.0).g > 0.9 and Routes.sample(z, -48.5, -60.0).g == 0.0, "a one-point street is a round plaza")
	var water: Color = Routes.sample(z, 50.0, 40.0)
	var bank: Color = Routes.sample(z, 50.0, 48.0)
	check(water.a > 0.9 and water.b > 0.9 and bank.a == 0.0 and bank.b > 0.0 and Routes.sample(z, 50.0, 51.0).b == 0.0,
		"a river: its water, and its banks fading out to its reach")
	check(not Routes.clear_at(z, 0.0, -50.0) and not Routes.clear_at(z, 50.0, 40.0) and Routes.clear_at(z, 50.0, -50.0),
		"clutter keeps off roads and water")
	check(Routes.sample(z, 500.0, 0.0) == Color(0, 0, 0, 0), "off the mask nothing is painted")
	check(Routes.mask(z) == Routes.mask(z), "the mask is built once")
	var plain: ZoneData = ZoneData.new()
	plain.from_doc({"id": "plain", "kind": "outdoor", "bounds": {"min_x": -50, "min_z": -50, "max_x": 50, "max_z": 50}})
	check(Routes.mask(plain) == null and Routes.clear_at(plain, 0.0, 0.0) and Routes.mask_texture(plain).is_empty(), "no roads, no mask")
	# A river's width, bank, level and depth are 32-bit floats, as the server holds them (its layout hash).
	var narrow: ZoneData = ZoneData.new()
	narrow.from_doc({"id": "narrow", "kind": "outdoor", "bounds": {"min_x": -50, "min_z": -50, "max_x": 50, "max_z": 50},
		"terrain": {"rivers": [{"points": [[-60, 0], [60, 0]], "width": 2.14500001, "bank": 5.0050000001, "level": -0.3950000001, "depth": 1.0050000001}]}})
	var nr: Dictionary = narrow.geom.rivers[0]
	var f32: PackedFloat32Array = PackedFloat32Array([2.14500001, 5.0050000001, -0.3950000001, 1.0050000001])
	check(float(nr["width"]) == f32[0] and float(nr["bank"]) == f32[1] and float(nr["level"]) == f32[2] and float(nr["depth"]) == f32[3],
		"a river's measures are narrowed to 32 bits, as on the server")
	# The river's segment index finds the same distances as a search of every segment, within the reach.
	var wiggle: ZoneGeom = ZoneGeom.new()
	var pts: PackedFloat32Array = PackedFloat32Array()
	for i: int in range(40):
		pts.append(-200.0 + float(i) * 10.0)
		pts.append(25.0 * sin(float(i) * 0.4))
	wiggle.add_river(pts, 12.0, 6.0, -0.4, 1.3)
	var r: Dictionary = wiggle.rivers[0]
	var rng: RandomNumberGenerator = RandomNumberGenerator.new()
	rng.seed = 25
	var agree: bool = true
	for k: int in range(400):
		var x: float = rng.randf_range(-210.0, 200.0)
		var zz: float = rng.randf_range(-45.0, 45.0)
		var best: float = 1e30
		for i: int in range(0, pts.size() - 3, 2):
			var a: Vector2 = Vector2(pts[i], pts[i + 1])
			var bb: Vector2 = Vector2(pts[i + 2], pts[i + 3])
			best = minf(best, Geometry2D.get_closest_point_to_segment(Vector2(x, zz), a, bb).distance_to(Vector2(x, zz)))
		var got: float = ZoneGeom.river_distance(r, x, zz)
		agree = agree and (absf(got - best) < 0.001 if best < 12.0 else got >= 12.0 - 0.001)
	check(agree, "the river's segment index gives exact distances within its reach (12 m)")
	# Inside the bounds the drawn ground (the skirt function) is carved like the walked ground.
	var no_sea: Array[String] = []
	check(near(Surfaces.skirt_height(z, 50.0, 40.0, 25.0, no_sea, 0.0), z.geom.ground(50.0, 40.0), 0.0001)
		and near(z.geom.ground(50.0, 40.0), -1.6, 0.0001), "the terrain mesh carves the river's channel")
	check(Surfaces.skirt_height(z, 50.0, 140.0, 25.0, no_sea, 0.0) > 0.0 and Surfaces.skirt_height(z, 140.0, 40.0, 25.0, no_sea, 0.0) < -1.0,
		"past the edge the hills rise, and the river runs on through them")
	check(is_equal_approx(ZoneBuilder.terrain_step(z), 3.5) and is_equal_approx(ZoneBuilder.terrain_step(plain), 4.0),
		"a river zone's terrain grid is finer")
	var ribbon: ArrayMesh = Routes.river_mesh(r)
	var verts: PackedVector3Array = ribbon.surface_get_arrays(0)[Mesh.ARRAY_VERTEX]
	var flat: bool = verts.size() == pts.size()
	for v: Vector3 in verts:
		flat = flat and is_equal_approx(v.y, -0.4)
	check(flat, "a river's water is a ribbon at its level, two vertices a point")
	# A built zone: water, the bridge, the gateway with its signpost, the veil, roads on the ground.
	var root: Node3D = Node3D.new()
	get_root().add_child(root)
	# Grass at full density whatever quality this machine saved (Low turns clutter off).
	var density: float = EnvironmentArtLib.density_scale
	EnvironmentArtLib.density_scale = 1.0
	ZoneBuilder.build(root, z)
	EnvironmentArtLib.density_scale = density
	var river: MeshInstance3D = root.get_node_or_null("Rivers/River0") as MeshInstance3D
	check(river != null and (river.material_override as ShaderMaterial).shader == Routes.RIVER_SHADER, "the river flows")
	var bridge: MeshInstance3D = root.get_node_or_null("Bridges/Bridge0") as MeshInstance3D
	check(bridge != null and near(bridge.mesh.get_aabb().end.y, 0.25 + Routes.RAIL_HEIGHT, 0.01)
		and bridge.mesh.get_aabb().position.y < -1.0, "the bridge: its rail above the deck, its posts down in the bed")
	var label: Label3D = root.get_node_or_null("Gate_emberhold/Signpost/Destination") as Label3D
	check(label != null and label.text == "To Emberhold", "the gateway's signpost names where the road goes")
	var gate: Node3D = root.get_node_or_null("Gate_emberhold") as Node3D
	check(gate != null and gate.get_child_count() >= 2 and near(gate.rotation.y, 1.5708, 0.001), "the gateway stands on its gate, turned to the road")
	var veil: MeshInstance3D = root.get_node_or_null("ZoneLine_to_town") as MeshInstance3D
	check(veil != null and veil.mesh is QuadMesh and (veil.mesh as QuadMesh).size == Vector2(60.0, ZoneBuilder.VEIL_HEIGHT)
		and near(veil.rotation.y, PI * 0.5, 0.001) and str(veil.get_meta("to", "")) == "emberhold", "the zone line is a veil along it")
	var ground_mat: ShaderMaterial = (root.get_node("Terrain") as MeshInstance3D).material_override as ShaderMaterial
	check((ground_mat.get_shader_parameter("route_rect") as Vector4).z >= 200.0 and near(float(ground_mat.get_shader_parameter("river_level")), -0.4, 0.0001),
		"the ground draws the roads and the river's banks")
	# (Clutter placement asks Routes.clear_at, checked above: a headless run keeps no MultiMesh transforms to look at.)
	check(root.get_node_or_null("Clutter") != null, "the zone still grows its grass")
	root.queue_free()
	# The cities' waystone is the generated model, still lit and solid.
	var ws: Node3D = (load("res://zones/props/waystone.tscn") as PackedScene).instantiate() as Node3D
	check(ws.get_node_or_null("Light") is OmniLight3D and ws.get_node_or_null("Collision") is StaticBody3D and ws.get_node_or_null("V0/P0") != null,
		"the waystone keeps its lamp and collision, drawn by its model")
	ws.free()
	# Phase 39: a wild camp's fire is lit and solid; its bedrolls are walked over.
	var fire: Node3D = (load("res://zones/props/campfire.tscn") as PackedScene).instantiate() as Node3D
	check(fire.get_node_or_null("Light") is OmniLight3D and fire.get_node_or_null("Collision") is StaticBody3D, "a campfire is lit and solid")
	fire.free()
	# Phase 50: the pen beside the stablemasters is solid, and its rail is where the mounts' reins are tied.
	var pen: Node3D = (load("res://zones/props/mount_pen.tscn") as PackedScene).instantiate() as Node3D
	var rail: MeshInstance3D = pen.get_node_or_null("Mesh0") as MeshInstance3D
	check(pen.get_node_or_null("Collision") is StaticBody3D and rail != null and absf(rail.position.y - CharacterVisual.RAIL_HIGH) < 0.01 and absf(rail.position.z) < 0.01,
		"a mount pen is solid, its rail at the height the reins are tied")
	pen.free()
	var roll: Node3D = (load("res://zones/props/bedroll.tscn") as PackedScene).instantiate() as Node3D
	check(roll.get_node_or_null("Collision") == null, "a bedroll blocks nobody")
	roll.free()


## Phase 56: the mounts for sale drink where the groom has poured, come up to be brushed, and look at who comes.
func _test_rail_manners() -> void:
	section("manners at the rail")
	var nobody: Vector3 = RailManners.NOBODY
	# The trough they drink from is the one the pen has: its water where they put their mouths, under the rail.
	var pen: Node3D = (load("res://zones/props/mount_pen.tscn") as PackedScene).instantiate() as Node3D
	var waters: Array[AABB] = []
	for mi: Node in pen.find_children("*", "MeshInstance3D", true, false):
		var box: BoxMesh = (mi as MeshInstance3D).mesh as BoxMesh
		if box != null and absf(box.size.x - 1.38) < 0.01:
			waters.append(AABB((mi as MeshInstance3D).position - box.size * 0.5, box.size))
	check(waters.size() == 2, "the pen has two troughs of water")
	pen.free()
	for m: Array in [["pf_thorn_boar", -3.45, -2.3], ["pf_wolf", -1.15, -2.3], ["pf_frost_wolf", 1.15, 2.3], ["pf_stag_beetle", 3.45, 2.3]]:
		var id: String = m[0]
		var beside: float = float(m[2]) - float(m[1])
		var cv: CharacterVisual = _add(VisualLibrary.rail_look(id))
		cv.manners.rng.seed = 56
		var run: Callable = func(seconds: float) -> void:
			for i: int in range(int(seconds * 20.0)):
				cv.step(0.05, 0.0, false, 0.0)
		run.call(1.0)
		var drinks: bool = id != "pf_stag_beetle"
		check(cv.manners.can_drink() == drinks, "%s %s" % [id, "can drink" if drinks else "has no neck to drink with"])
		# The bucket is carried past, then emptied beside it.
		cv.manners.see(Vector3(beside, 0.0, -3.1), RailManners.Task.NONE, nobody)
		run.call(1.0)
		cv.manners.see(nobody, RailManners.Task.NONE, nobody)
		run.call(4.0)
		check(cv.manners.mode != RailManners.Mode.DRINK and cv.position == Vector3.ZERO, "%s: no water, no drinking" % id)
		cv.manners.see(Vector3(beside * 3.0, 0.0, -3.1), RailManners.Task.POUR, nobody)
		run.call(1.0)
		cv.manners.see(nobody, RailManners.Task.NONE, nobody)
		run.call(4.0)
		check(cv.manners.mode != RailManners.Mode.DRINK, "%s: nor at the other trough's" % id)
		cv.manners.see(Vector3(beside - signf(beside) * 0.4, 0.0, -3.1), RailManners.Task.POUR, nobody)  # (the groom stops a little short)
		run.call(3.0)
		check(cv.manners.mode != RailManners.Mode.DRINK, "%s waits while it is poured" % id)
		cv.manners.see(nobody, RailManners.Task.NONE, nobody)
		var down: float = 0.0
		var off: float = INF
		var rose: bool = false
		var slid: float = 0.0
		var lowest: float = INF
		var at: Vector3 = cv.position
		for i: int in range(600):
			cv.step(0.05, 0.0, false, 0.0)
			slid = maxf(slid, cv.position.distance_to(at) / 0.05)
			at = cv.position
			if cv.manners.dip() >= 1.0:
				down += 0.05
				var mouth: Vector3 = cv.transform * (cv.call("rail_mouth") as Vector3)  # from where it is tied
				off = minf(off, 1.0) if off < INF else 0.0
				off = maxf(off, (cv.call("rail_mouth") as Vector3).distance_to(cv.manners.water_at()))
				lowest = minf(lowest, mouth.y)
				var in_pen: Vector3 = mouth + Vector3(float(m[1]), 0.0, RailManners.RAIL_AHEAD)
				var in_water: bool = waters.any(func(w: AABB) -> bool: return w.grow(0.03).has_point(in_pen))
				if not in_water:
					off = maxf(off, 1.0)
			elif down > 0.0 and cv.manners.dip() > 0.4 and cv.manners.dip() < 0.5:
				rose = true
		if drinks:
			check(down > 6.0 and off < 0.02, "%s drinks: its mouth at the water for %.1f s (off by %.3f m)" % [id, down, off])
			check(rose, "%s looks up now and then" % id)
			check(slid <= RailManners.STEP_SPEED + 0.01, "%s walks up, it does not jump (%.2f m/s)" % [id, slid])
			var tack: Node3D = cv.get_node("Tack") as Node3D
			check((tack.get_node("Reins") as Node3D).visible, "%s is still tied" % id)
		else:
			check(down == 0.0, "%s does not drink" % id)
		check(cv.manners.mode != RailManners.Mode.DRINK and cv.position.length() < 0.001 and absf(cv.rotation.y) < 0.001, "%s is back where it is tied" % id)
		# Brushed: the head goes down into it and with the strokes; another mount's brushing is nothing to it.
		var head: Callable = func() -> Vector3:
			var sk: Skeleton3D = cv.skeleton()
			return sk.global_transform * (sk.get_bone_global_pose(sk.find_bone("Head")) * Vector3(0.0, 0.0, 1.0))
		cv.manners.see(Vector3(2.3, 0.0, -3.1), RailManners.Task.BRUSH, nobody)
		run.call(1.0)
		check(cv.manners.mode != RailManners.Mode.BRUSHED, "%s: the next one is being brushed" % id)
		cv.manners.see(Vector3(0.0, 0.0, -3.1), RailManners.Task.BRUSH, nobody)
		run.call(3.0)
		check(cv.manners.speed() == 0.0 and cv.playing == "idle", "%s stands while it is brushed" % id)
		var a: Vector3 = head.call() as Vector3
		var moved: float = 0.0
		for i: int in range(30):
			cv.step(0.05, 0.0, false, 0.0)
			moved = maxf(moved, (head.call() as Vector3).distance_to(a))
		check(cv.manners.mode == RailManners.Mode.BRUSHED and moved > 0.0, "%s goes with the brush" % id)
		check(cv.position.z <= 0.0 and cv.position.z > -RailManners.STEP_MAX - 0.001, "%s is on its own side of the rail" % id)
		# Someone comes up in front to its left: its head turns that way; behind it or far off, it does not.
		cv.manners.see(nobody, RailManners.Task.NONE, nobody)
		var walked: Vector3 = Vector3.ZERO  # (by the speed it walks at, which is what moves its feet)
		var from: Vector3 = cv.position
		for i: int in range(120):
			cv.step(0.05, 0.0, false, 0.0)
			walked.z += cv.manners.speed() * 0.05 * (1.0 if cv.manners.backing() else -1.0)
		check(cv.position.length() < 0.001, "%s steps back when it is done" % id)
		check((from + walked).length() < 0.001, "%s walks just as far as it moves" % id)
		cv.manners.see(nobody, RailManners.Task.NONE, Vector3(-2.0, 0.0, -2.5))
		run.call(1.5)
		check(cv.manners.mode == RailManners.Mode.LOOK and (cv.manners.get("_aim") as Vector2).x > 0.4, "%s looks at who comes up on its left" % id)
		run.call(20.0)
		var looks: int = 0
		for i: int in range(400):
			cv.step(0.05, 0.0, false, 0.0)
			looks += 1 if cv.manners.mode == RailManners.Mode.LOOK else 0
		check(looks > 40 and looks < 360, "%s looks for a while, then away (%d of 400)" % [id, looks])
		for away: Vector3 in [Vector3(1.0, 0.0, 3.0), Vector3(0.0, 0.0, -6.5)]:
			cv.manners.see(nobody, RailManners.Task.NONE, away)
			run.call(1.0)
			check(cv.manners.mode == RailManners.Mode.STAND, "%s does not look at someone at %s" % [id, away])
		cv.queue_free()
	# A head turned by +yaw faces the mount's left (-x): the bone itself, not only the number.
	var wolf: CharacterVisual = _add(VisualLibrary.rail_look("pf_wolf"))
	for i: int in range(20):
		wolf.step(0.05, 0.0, false, 0.0)
	var ahead: Vector3 = wolf.call("rail_mouth") as Vector3
	wolf.manners.see(nobody, RailManners.Task.NONE, Vector3(-2.0, 0.0, -2.0))
	for i: int in range(30):
		wolf.step(0.05, 0.0, false, 0.0)
	var turned: Vector3 = wolf.call("rail_mouth") as Vector3
	check(turned.x < ahead.x - 0.15, "its muzzle goes toward them (%.2f m)" % (ahead.x - turned.x))
	wolf.queue_free()
	# The world tells each mount who is about: the groom with the bucket at work, the player, from its own place.
	var world: Node3D = (load("res://scripts/world/world.gd") as GDScript).new() as Node3D
	var me: Node3D = (load("res://scripts/world/local_player.gd") as GDScript).new() as Node3D
	var spawn: Dictionary = {"entity_id": 5, "kind": 3, "name": "Duskrunner", "race": "pf_wolf", "class_id": "mount", "level": 10, "x": 10.0, "y": 0.0, "z": 20.0,
		"yaw": PI, "hp_pct": 100, "flags": 0, "scale": 1.0}
	var mount: RemoteEntity = RemoteEntity.new()
	mount.setup(spawn, 0.0)
	root.add_child(mount)
	var groom: RemoteEntity = RemoteEntity.new()
	groom.setup({"entity_id": 6, "kind": 1, "name": "Groom", "race": "highlander", "class_id": "", "level": 10, "x": 8.85, "y": 0.0, "z": 23.1, "yaw": 0.0,
		"hp_pct": 100, "flags": 0, "flags2": RemoteEntity.FLAG2_CIVILIAN | RemoteEntity.FLAG2_WORKING, "scale": 1.0, "carry": "carry_bucket"}, 0.0)
	root.add_child(groom)
	world.set("local_player", me)
	(world.get("remotes") as Dictionary).merge({5: mount, 6: groom})
	me.position = Vector3(10.0, 0.0, 23.0)
	world.call("_mind_rails", 1.0)
	check(mount.visual.manners != null and (mount.visual.manners.get("_groom") as Vector3).distance_to(Vector3(1.15, 0.0, -3.1)) < 0.01
		and int(mount.visual.manners.get("_task")) == RailManners.Task.POUR, "a mount is told of the groom at the trough, from its own place")
	check((mount.visual.manners.get("_near") as Vector3).distance_to(Vector3(0.0, 0.0, -3.0)) < 0.01, "and of the player in front of it")
	var behind: RemoteEntity = RemoteEntity.new()
	behind.setup({"entity_id": 7, "kind": 0, "name": "Passerby", "race": "highlander", "class_id": "warrior", "level": 10, "x": 10.0, "y": 0.0, "z": 19.0,
		"yaw": 0.0, "hp_pct": 100, "flags": 0, "scale": 1.0}, 0.0)
	(world.get("remotes") as Dictionary)[7] = behind
	world.call("_mind_rails", 1.0)
	check((mount.visual.manners.get("_near") as Vector3).distance_to(Vector3(0.0, 0.0, -3.0)) < 0.01, "not of someone nearer, but behind it")
	(world.get("remotes") as Dictionary).erase(7)
	behind.free()
	# Up at the trough, its tag, the ring under it and where a click finds it go with it; its own place does not.
	groom.call("_sync_flags", false)
	var stays: Vector3 = mount.position
	groom.flags2 = RemoteEntity.FLAG2_CIVILIAN
	for i: int in range(140):
		mount.update_visual(0.05)
		if i == 10:
			groom.call("_sync_flags", false)
			world.call("_mind_rails", 1.0)
	var body: Vector3 = mount.visual.global_position
	var ring: Node3D = TargetReticle.new()
	root.add_child(ring)
	ring.call("follow", mount, 0.05)
	var flat: Callable = func(p: Vector3) -> Vector3: return Vector3(p.x, 0.0, p.z)
	check(mount.position == stays and flat.call(body).distance_to(flat.call(stays)) > 0.5, "a mount at the trough is drawn there, and is still where the server has it")
	for p: Vector3 in [mount.pick_point(), ring.global_position, (mount.get("_tag") as Node3D).global_position]:
		check(flat.call(p).distance_to(flat.call(body)) < 0.01, "what marks it is where it is drawn (%s)" % p)
	ring.free()
	groom.flags2 = RemoteEntity.FLAG2_CIVILIAN
	groom.call("_sync_flags", false)
	me.position = Vector3(40.0, 0.0, 23.0)
	world.call("_mind_rails", 1.0)
	check(int(mount.visual.manners.get("_task")) == RailManners.Task.NONE and not (mount.visual.manners.get("_near") as Vector3).is_finite(),
		"a groom only walking by is at nothing, and a player far off is not about")
	for n: Node in [mount, groom, me, world]:
		n.free()


## Phase 33: roads speed walkers (the server's on_road and road bonus, line for line), mounts ride under their
## riders, and the protocol carries both.
func _test_roads_speed() -> void:
	section("roads and mounts")
	var Routes := preload("res://scripts/world/routes.gd")
	# The same cases as server/tests/test_world.cpp "roads: a walker is on one ...".
	var z: ZoneData = ZoneData.new()
	z.from_doc({"id": "road_speed_test", "kind": "outdoor", "bounds": {"min_x": -100, "min_z": -100, "max_x": 100, "max_z": 100},
		"roads": [{"kind": "street", "width": 7, "points": [[0, 0], [40, 0], [40, 30]]}, {"kind": "street", "width": 20, "points": [[-50, -50]]}]})
	var roads: Array[Dictionary] = Routes.walk_roads(z)
	check(roads.size() == 2, "both roads are walkable")
	check(Routes.on_road(roads, 20, 0) and Routes.on_road(roads, 20, 3.4) and not Routes.on_road(roads, 20, 3.6), "a road is its width wide")
	check(Routes.on_road(roads, -3.0, 1.0) and not Routes.on_road(roads, -3.0, 2.0), "past its end a road rounds off")
	check(Routes.on_road(roads, 42, 15) and not Routes.on_road(roads, 20, 20), "each leg counts, the bend's inside does not")
	check(Routes.on_road(roads, -43, -43) and not Routes.on_road(roads, -42, -42), "a one-point road is a round plaza")
	check(not Routes.on_road([], 0, 0), "no roads, no road")
	check(is_equal_approx(Routes.road_speed_multiplier(true, false, 25.0), 1.25) and Routes.road_speed_multiplier(true, true, 25.0) == 1.0
		and Routes.road_speed_multiplier(false, false, 25.0) == 1.0 and is_equal_approx(Routes.road_speed_multiplier(true, false, 500.0), 2.0),
		"a road adds its bonus only out of combat, at most double")
	# Prediction steps faster on a road, as the server does, and not in a fight, sneaking or running in fear.
	# (LocalPlayer.road_factor is Routes.step_factor with its own state.)
	check(is_equal_approx(Routes.step_factor(roads, 20, 0, false, false, 25.0), 1.25), "a step on a road goes a quarter faster")
	check(Routes.step_factor(roads, 20, 20, false, false, 25.0) == 1.0, "a step off it does not")
	check(Routes.step_factor(roads, 20, 0, true, false, 25.0) == 1.0, "nor one in a fight or sneaking")
	check(Routes.step_factor(roads, 20, 0, false, true, 25.0) == 1.0, "nor a fear's run")
	# Zones with roads hash them; the server pins the same numbers (test_world.cpp "shipped roads").
	var pinned: Dictionary = {"emberhold": 900708446, "thornwood": 4161374195, "cragmouth": 3039988507, "emberglade": 1654745890}
	for zid: String in pinned.keys():
		var zz: ZoneData = ZoneData.new()
		zz.load_file(zid)
		check(zz.layout_hash() == int(pinned[zid]), "%s's roads hash as on the server (got %d)" % [zid, zz.layout_hash()])
	# The protocol: a spawn carries the mount, entering a world the road bonus.
	var sp: Dictionary = ProtoLib.decode(ProtoLib.encode_entity_spawn({"entity_id": 7, "kind": 0, "name": "Rider", "mount": "pf_wolf"}))
	check(str(sp.get("mount", "")) == "pf_wolf", "EntitySpawn carries the mount ridden")
	var ew: Dictionary = ProtoLib.decode(ProtoLib.encode_enter_world_result({"ok": true, "road_speed_pct": 25.0}))
	check(is_equal_approx(float(ew.get("road_speed_pct", 0.0)), 25.0), "EnterWorldResult carries the road bonus")
	# A mount is drawn under its rider, who sits in the saddle while it runs.
	VisualLibrary.override_data(null)
	var foot: CharacterVisual = _add(VisualLibrary.player_look("highlander", 1, "warrior"))
	var rider: CharacterVisual = _add(VisualLibrary.with_mount(VisualLibrary.player_look("highlander", 1, "warrior"), "pf_wolf"))
	check(foot.mount == null and rider.mount != null and rider.get_node_or_null("Mount") != null, "a rider has a mount, a walker none")
	check(rider.nameplate_height() > foot.nameplate_height() + 0.5, "a rider's name floats above the saddle")
	check(rider.mount != null and absf(float(rider.mount.call("nameplate_height")) - CharacterVisual.MOUNT_HEIGHT) < 0.01,
		"every mount is drawn the same height, whatever its size as a creature")
	for i: int in range(10):
		rider.step(0.05, 9.0, false, 0.0)
	check(rider.playing == "sit", "the rider sits (got %s)" % rider.playing)
	check(rider.mount != null and str(rider.mount.get("playing")) == "run", "the mount runs (got %s)" % str(rider.mount.get("playing")))
	check(VisualLibrary.with_mount({}, "").is_empty(), "on foot the look has no mount")
	# Phase 35: astride, each thigh hangs down and out along the mount's flank (not forward, as on a chair).
	var sk: Skeleton3D = rider.skeleton()
	check(sk != null and (rider.get("_legs") as Array).size() == 2, "the rider's legs are found by their bone names")
	if sk != null:
		var to_model: Basis = rider.model_instance().global_transform.basis.inverse() * sk.global_transform.basis
		for leg: Array in [["LeftUpLeg", "LeftLeg"], ["RightUpLeg", "RightLeg"]]:
			var hip: Vector3 = sk.get_bone_global_pose(sk.find_bone(str(leg[0]))).origin
			var knee: Vector3 = sk.get_bone_global_pose(sk.find_bone(str(leg[1]))).origin
			var d: Vector3 = (to_model * (knee - hip)).normalized()
			check(d.y < -0.45 and absf(d.x) > 0.3, "a thigh hangs down and out astride (%s: %s)" % [leg[0], d])
	# Every race sits on the mount's back: its seat (just under the hips) lands on the wolf's seat, tall or small.
	var wolf_seat: Array = VisualLibrary.model("pf_wolf").get("seat", []) as Array
	check(wolf_seat.size() == 2, "the wolf has a seat")
	for r: Array in [["highlander", 1], ["tinkerling", 0], ["morrok", 1], ["hollowfolk", 0]]:
		var cv: CharacterVisual = _add(VisualLibrary.with_mount(VisualLibrary.player_look(str(r[0]), int(r[1]), "warrior"), "pf_wolf"))
		for i: int in range(20):
			cv.step(0.05, 0.0, false, 0.0)
		var seat_at: Vector3 = cv.seat_position()
		var on_back: float = float(wolf_seat[1]) if wolf_seat.size() == 2 else 0.0
		check(absf(seat_at.y - on_back) < 0.03, "a %s sits on the wolf's back (seat at %.2f m, back %.2f m)" % [r[0], seat_at.y, on_back])
		var along: float = seat_at.z - cv.mount.position.z
		check(wolf_seat.size() == 2 and absf(along - float(wolf_seat[0])) < 0.03, "and at the right place along it (%.2f m)" % along)
		cv.queue_free()
	# Phase 42: the mount's stride moves the rider, who leans into the ride and holds the reins.
	var gal: CharacterVisual = _add(VisualLibrary.with_mount(VisualLibrary.player_look("highlander", 1, "warrior"), "pf_wolf"))
	var gsk: Skeleton3D = gal.skeleton()
	check(gsk != null and (gal.get("_arms") as Array).size() == 2 and (gal.get("_spine") as Array).size() == 3,
		"the rider's arms and spine are found by their bone names")
	var bone_at: Callable = func(cv: CharacterVisual, bone: String) -> Vector3:
		var s3: Skeleton3D = cv.skeleton()
		return (cv.global_transform.affine_inverse() * s3.global_transform) * s3.get_bone_global_pose(s3.find_bone(bone)).origin
	for i: int in range(60):  # standing: settle in
		gal.step(1.0 / 30.0, 0.0, false, 0.0)
	var still_lean: Vector3 = bone_at.call(gal, "Head") - bone_at.call(gal, "Hips")
	var still_lo: float = INF
	var still_hi: float = -INF
	for i: int in range(90):
		gal.step(1.0 / 30.0, 0.0, false, 0.0)
		still_lo = minf(still_lo, gal.seat_position().y)
		still_hi = maxf(still_hi, gal.seat_position().y)
	check(not is_nan(gal.mount_back_height()), "the wolf's back is measured under the seat")
	var wsk: Skeleton3D = gal.mount.get("_skeleton") as Skeleton3D
	var back_bone: int = int(gal.get("_back_bone"))
	var saddle_bone: String = wsk.get_bone_name(back_bone) if wsk != null and back_bone >= 0 else ""
	check(wsk != null and back_bone >= 0 and wsk.get_bone_name(back_bone) in ["Hips", "Spine"], "the bone under the saddle is the wolf's hips or spine (%s)" % (wsk.get_bone_name(back_bone) if wsk != null and back_bone >= 0 else "none"))
	var run_lo: float = INF
	var run_hi: float = -INF
	var gap_lo: float = INF
	var gap_hi: float = -INF
	for i: int in range(150):  # at a run: a couple of seconds to get into the stride, then three measured
		gal.step(1.0 / 30.0, 9.0, false, 0.0)
		if i < 60:
			continue
		var y: float = gal.seat_position().y
		run_lo = minf(run_lo, y)
		run_hi = maxf(run_hi, y)
		var gap: float = y - gal.mount_back_height()
		gap_lo = minf(gap_lo, gap)
		gap_hi = maxf(gap_hi, gap)
	check(run_hi - run_lo > 0.02, "at a run the rider rises and falls with the stride (%.3f m)" % (run_hi - run_lo))
	check(run_hi - run_lo > 2.0 * (still_hi - still_lo), "more than standing still (%.3f m)" % (still_hi - still_lo))
	check(gap_hi - gap_lo < 0.5 * (run_hi - run_lo), "in step with the wolf's back under it (the gap moves %.3f m)" % (gap_hi - gap_lo))
	var run_lean: Vector3 = bone_at.call(gal, "Head") - bone_at.call(gal, "Hips")
	# (Characters face -Z: leaning forward takes the head toward -Z, over the mount's neck.)
	check(run_lean.z < still_lean.z - 0.05, "at a run the rider leans into the ride (head %.2f m forward of standing)" % (still_lean.z - run_lean.z))
	var chest: Vector3 = bone_at.call(gal, "Spine2")
	for side: String in ["Left", "Right"]:
		var hand: Vector3 = bone_at.call(gal, side + "Hand")
		var shoulder: Vector3 = bone_at.call(gal, side + "Arm")
		check(hand.z < chest.z - 0.1 and hand.y < shoulder.y - 0.1, "the %s hand holds the reins, in front of the chest and below the shoulder (%s)" % [side.to_lower(), hand - chest])
	var lh: Vector3 = bone_at.call(gal, "LeftHand")
	var rh: Vector3 = bone_at.call(gal, "RightHand")
	var ls: Vector3 = bone_at.call(gal, "LeftArm")
	var rs: Vector3 = bone_at.call(gal, "RightArm")
	check(lh.distance_to(rh) < ls.distance_to(rs), "the hands come in together, closer than the shoulders")
	gal.queue_free()
	# Phase 45: every mount given tack wears it, and at a run its rider stays on its back, saddle and all. (A mount may
	# have none, and is ridden bareback: below.)
	var ridden: Dictionary = {}
	var all_models: Dictionary = VisualLibrary.data().get("models", {}) as Dictionary
	for id: String in all_models.keys():
		if (all_models[id] as Dictionary).has("seat") and (all_models[id] as Dictionary).has("tack"):
			ridden[id] = all_models[id]
	check(not ridden.is_empty(), "there are mounts with tack (%d)" % ridden.size())
	for id: String in ridden.keys():
		var tr: CharacterVisual = _add(VisualLibrary.with_mount(VisualLibrary.player_look("highlander", 1, "warrior"), id))
		var tack: Node3D = tr.mount.get_node_or_null("Tack") as Node3D if tr.mount != null else null
		check(tack != null and tack.get_node_or_null("Back/Cloth") != null and tack.get_node_or_null("Back/Saddle") != null, "%s has a saddle and its cloth" % id)
		if tack == null:
			tr.queue_free()
			continue
		var msk: Skeleton3D = tr.mount.get("_skeleton") as Skeleton3D
		var st: Array = (ridden[id] as Dictionary)["seat"] as Array
		for speed: float in [0.0, 9.0]:
			var off_back: float = 0.0
			var off_saddle: float = 0.0
			var off_hand: float = 0.0
			for i: int in range(60):
				tr.step(1.0 / 30.0, speed, false, 0.0)
				if i < 30:
					continue
				# Where the bind pose's seat is now, worked out here from the bone under it.
				var mi: Transform3D = tr.mount.global_transform.affine_inverse() * msk.global_transform
				var bone: int = int(tr.get("_back_bone"))
				var place: Vector3 = (mi * msk.get_bone_global_pose(bone)) * ((mi * msk.get_bone_global_rest(bone)).affine_inverse() * Vector3(0.0, float(st[1]), float(st[0])))
				var sat: Vector3 = tr.mount.transform.affine_inverse() * tr.seat_position()
				off_back = maxf(off_back, Vector2(sat.y - place.y, sat.z - place.z).length())
				var saddle_at: Vector3 = tr.mount.global_transform.affine_inverse() * (tack.get_node("Back/Saddle") as Node3D).global_position
				off_saddle = maxf(off_saddle, saddle_at.distance_to(place))
				var rsk: Skeleton3D = tr.skeleton()
				for side: Array in [["LeftHand", "Rein4"], ["RightHand", "Rein9"]]:
					var palm: Vector3 = rsk.global_transform * rsk.get_bone_global_pose(rsk.find_bone(str(side[0]))).origin
					var last: Node3D = tack.get_node("Reins/" + str(side[1])) as Node3D
					var ends: Vector3 = last.global_transform * Vector3(0.0, 0.0, -0.5)
					off_hand = maxf(off_hand, minf(ends.distance_to(palm), (last.global_transform * Vector3(0.0, 0.0, 0.5)).distance_to(palm)))
			check(off_back < 0.03, "%s at %.0f m/s: the rider is on its back (off by %.3f m at most)" % [id, speed, off_back])
			check(off_saddle < 0.01, "%s at %.0f m/s: so is the saddle (%.3f m)" % [id, speed, off_saddle])
			check((tack.get_node("Reins") as Node3D).visible and off_hand < 0.03, "%s at %.0f m/s: the reins are in both hands (%.3f m)" % [id, speed, off_hand])
		# Phase 49: a foot in each stirrup, hung on a strap from the saddle that passes outside the cloth.
		var won: bool = bool(((ridden[id] as Dictionary)["tack"] as Dictionary).get("fine", false))
		check(bool(tack.get("fine")) == won and (tack.get_node_or_null("Head/RosetteLeft") != null) == won, "%s wears %s tack" % [id, "fine" if won else "plain"])
		var foot_sk: Skeleton3D = tr.skeleton()
		var to_tack: Transform3D = tr.mount.global_transform.affine_inverse() * foot_sk.global_transform
		for k: int in range(2):
			var side_name: String = ["Left", "Right"][k]
			var iron: Node3D = tack.get_node("Stirrups/" + side_name) as Node3D
			var ball: Vector3 = to_tack * foot_sk.get_bone_global_pose(foot_sk.find_bone(side_name + "ToeBase")).origin
			check(iron.position.distance_to(ball) < 0.1 and signf(iron.position.x) == (-1.0 if k == 0 else 1.0), "%s: the %s foot is in its stirrup (%.3f m)" % [id, side_name.to_lower(), iron.position.distance_to(ball)])
			var top: Vector3 = iron.transform * Vector3(0.0, MountTackLib.BOW_HIGH, 0.0)
			var path: PackedVector3Array = tack.call("strap_path", k, top) as PackedVector3Array
			check(path.size() >= 2 and path[path.size() - 1].distance_to(top) < 0.01, "%s: its strap reaches it" % id)
			var still: Transform3D = (tack.get_node("Back") as Node3D).transform.affine_inverse()
			var deep: float = 0.0  # how far inside the cloth's outline at the seat any of it runs
			for q: int in range(path.size() - 1):
				for h: int in range(11):
					var p: Vector3 = still * path[q].lerp(path[q + 1], float(h) / 10.0)
					var line: PackedVector2Array = tack.get("_side_line") as PackedVector2Array
					for g: int in range(line.size() - 1):
						if p.y <= line[g].y and p.y > line[g + 1].y and p.y < (still * path[0]).y - 0.01:
							deep = maxf(deep, lerpf(line[g].x, line[g + 1].x, (line[g].y - p.y) / (line[g].y - line[g + 1].y)) - absf(p.x))
			check(deep < 0.012, "%s: its strap passes outside the cloth (%.3f m inside it)" % [id, deep])
		tr.anim.set_dead(true, false)
		tr.step(1.0 / 30.0, 0.0, false, 0.0)
		check(not (tack.get_node("Reins") as Node3D).visible, "%s: feigning death lets go of the reins" % id)
		var loose: Node3D = tack.get_node("Stirrups/Left") as Node3D
		check(loose.position.y < float(st[1]) - 0.2 and absf(loose.position.z - float(st[0])) < 0.4, "%s: and the stirrups hang loose at its sides" % id)
		tr.queue_free()
	# Phase 50: for sale at the rail: the size it is ridden at, its tack on, stirrups hanging, tied to the rail.
	for id: String in ["pf_thorn_boar", "pf_wolf", "pf_frost_wolf", "pf_stag_beetle"]:
		var sale: CharacterVisual = _add(VisualLibrary.rail_look(id))
		for i: int in range(20):
			sale.step(0.05, 0.0, false, 0.0)
		var on: Node3D = sale.get_node_or_null("Tack") as Node3D
		check(on != null and sale.mount == null and on.get_node_or_null("Back/Saddle") != null, "%s stands saddled, with no rider" % id)
		var under: CharacterVisual = _add(VisualLibrary.with_mount(VisualLibrary.player_look("highlander", 1, "warrior"), id))
		check(is_equal_approx(sale.entity_scale, float(under.mount.get("entity_scale"))), "%s is the size it is ridden at" % id)
		under.queue_free()
		if on != null:
			var knot: Vector3 = Vector3(0.0, CharacterVisual.RAIL_HIGH, -CharacterVisual.RAIL_AHEAD)
			var tied: Vector3 = (on.get_node("Reins/Rein4") as Node3D).transform * Vector3(0.0, 0.0, -0.5)
			var bitten: Vector3 = (on.get_node("Reins/Rein0") as Node3D).transform * Vector3(0.0, 0.0, 0.5)
			check((on.get_node("Reins") as Node3D).visible and tied.distance_to(knot) < 0.1 and bitten.distance_to(on.call("bit_at", -1.0) as Vector3) < 0.03,
				"%s: its reins run from the bit to the rail (%.3f m, %.3f m off)" % [id, bitten.distance_to(on.call("bit_at", -1.0) as Vector3), tied.distance_to(knot)])
			check((on.get_node("Stirrups/Left") as Node3D).position.y < float(((ridden[id] as Dictionary)["seat"] as Array)[1]) - 0.2, "%s: its stirrups hang" % id)
			check((on.call("bit_at", 1.0) as Vector3).z > -CharacterVisual.RAIL_AHEAD, "%s: its head is behind the rail" % id)
		sale.queue_free()
	var seller: Dictionary = {"entity_id": 5, "kind": 3, "name": "Bristleback", "race": "pf_thorn_boar", "class_id": "mount", "level": 10, "x": 0.0, "y": 0.0, "z": 0.0,
		"yaw": 0.0, "hp_pct": 100, "flags": 0, "scale": 1.0}
	var tied_up: RemoteEntity = RemoteEntity.new()
	tied_up.setup(seller, 0.0)
	check(bool(tied_up.look().get("at_rail", false)) and tied_up.call("_tag_text") == "Bristleback\n<For Sale>", "a mount the server has for sale is drawn so, and says so")
	tied_up.free()
	# A mount whose body bones have names we do not know still has its bridle on the bone its tack names.
	var odd: CharacterVisual = _add(VisualLibrary.with_mount(VisualLibrary.player_look("highlander", 1, "warrior"), "pf_wolf"))
	odd.set("_back_bone", -1)
	for i: int in range(20):
		odd.step(0.05, 9.0, false, 0.0)
	var odd_reins: Node3D = odd.mount.get_node_or_null("Tack/Reins") as Node3D
	var odd_head: Node3D = odd.mount.get_node_or_null("Tack/Head") as Node3D
	check(odd_reins != null and odd_reins.visible and odd_head != null and not odd_head.transform.is_equal_approx(Transform3D.IDENTITY),
		"with no back bone known, the bridle still goes with the head and the reins are held")
	odd.queue_free()
	# Riding off and back into view, the saddle casts its shadow again and the cloth and reins still cast none.
	var far: CharacterVisual = _add(VisualLibrary.with_mount(VisualLibrary.player_look("highlander", 1, "warrior"), "pf_wolf"))
	var casts: Callable = func(path: String) -> bool:
		var n: Node = far.mount.get_node_or_null("Tack/" + path)
		var g: GeometryInstance3D = n as GeometryInstance3D if n is GeometryInstance3D else n.find_children("*", "GeometryInstance3D", true, false)[0] as GeometryInstance3D
		return g.cast_shadow != GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	far.set_distance(CharacterVisual.lod_full * 3.0)
	check(not casts.call("Back/Saddle"), "far off a saddle casts no shadow")
	far.set_distance(1.0)
	check(casts.call("Back/Saddle") and not casts.call("Back/Cloth") and not casts.call("Back/Girth") and not casts.call("Reins/Rein0"),
		"near again the saddle does, its cloth, girth and reins still do not")
	far.queue_free()
	# On a broad back the knees go out over it, not down inside it.
	var knees: Dictionary = {}
	for id: String in ["pf_wolf", "pf_stag_beetle"]:
		var kr: CharacterVisual = _add(VisualLibrary.with_mount(VisualLibrary.player_look("highlander", 1, "warrior"), id))
		for i: int in range(20):
			kr.step(0.05, 0.0, false, 0.0)
		knees[id] = absf((bone_at.call(kr, "LeftLeg") as Vector3).x - (bone_at.call(kr, "RightLeg") as Vector3).x)
		kr.queue_free()
	check(float(knees["pf_stag_beetle"]) > float(knees["pf_wolf"]) + 0.15, "the knees are wider apart on a stag beetle than on a wolf (%.2f m, %.2f m)" % [knees["pf_stag_beetle"], knees["pf_wolf"]])
	# A wolf on its own has none, nor has a mount whose model names no tack (it is still ridden).
	var wild: CharacterVisual = _add(VisualLibrary.mob_look("pf_wolf"))
	check(wild.find_child("Tack", true, false) == null, "a wild wolf wears no saddle")
	wild.queue_free()
	var bare_look: Dictionary = VisualLibrary.with_mount(VisualLibrary.player_look("highlander", 1, "warrior"), "pf_wolf")
	var bare_mount: Dictionary = (bare_look["mount"] as Dictionary).duplicate(true)
	(bare_mount["model"] as Dictionary).erase("tack")
	bare_look["mount"] = bare_mount
	var bareback: CharacterVisual = _add(bare_look)
	for i: int in range(5):
		bareback.step(0.05, 9.0, false, 0.0)
	check(bareback.mount != null and bareback.mount.get_node_or_null("Tack") == null and bareback.playing == "sit", "a mount with no tack is ridden bareback")
	bareback.queue_free()
	# A mount with no skeleton: the rider follows its body, which bobs as it runs, and sits still once it stops.
	var flat: Dictionary = VisualLibrary.with_mount(VisualLibrary.player_look("highlander", 1, "warrior"), "pf_wolf")
	var flat_mount: Dictionary = (flat["mount"] as Dictionary).duplicate(true)
	var fm: Dictionary = (flat_mount.get("model", {}) as Dictionary).duplicate(true)
	fm["scene"] = ""
	flat_mount["model"] = fm
	flat["mount"] = flat_mount
	var plain: CharacterVisual = _add(flat)
	check(plain.mount != null and bool(plain.mount.get("is_placeholder")), "a mount whose model is missing is drawn as a placeholder")
	check(plain.mount.get_node_or_null("Tack") == null, "with no tack (it was fitted to the model)")
	var p_lo: float = INF
	var p_hi: float = -INF
	var pg_lo: float = INF
	var pg_hi: float = -INF
	for i: int in range(150):
		plain.step(1.0 / 30.0, 9.0, false, 0.0)
		if i < 60:
			continue
		var py: float = plain.seat_position().y
		p_lo = minf(p_lo, py)
		p_hi = maxf(p_hi, py)
		var pgap: float = py - plain.mount_back_height()
		pg_lo = minf(pg_lo, pgap)
		pg_hi = maxf(pg_hi, pgap)
	check(not is_nan(plain.mount_back_height()) and p_hi - p_lo > 0.02, "it rises and falls at a run with its body (%.3f m)" % (p_hi - p_lo))
	check(pg_hi - pg_lo < 0.5 * (p_hi - p_lo), "in step with it, never sinking in or lifting off (the gap moves %.3f m)" % (pg_hi - pg_lo))
	for i: int in range(150):
		plain.step(1.0 / 30.0, 0.0, false, 0.0)
	var s_lo: float = INF
	var s_hi: float = -INF
	for i: int in range(30):
		plain.step(1.0 / 30.0, 0.0, false, 0.0)
		s_lo = minf(s_lo, plain.seat_position().y)
		s_hi = maxf(s_hi, plain.seat_position().y)
	check(s_hi - s_lo < 0.005, "and sits still once it stops (%.4f m)" % (s_hi - s_lo))
	plain.queue_free()
	# A placeholder rider leans into the ride by tipping its body; feigning death in the saddle lies flat all the
	# same, the lean and the stride left off.
	var ph_look: Dictionary = VisualLibrary.with_mount(VisualLibrary.player_look("highlander", 1, "warrior"), "pf_wolf")
	var ph_model: Dictionary = (ph_look.get("model", {}) as Dictionary).duplicate(true)
	ph_model["scene"] = ""
	ph_look["model"] = ph_model
	var ph: CharacterVisual = _add(ph_look)
	for i: int in range(90):
		ph.step(1.0 / 30.0, 9.0, false, 0.0)
	var ph_body: Node3D = ph.get_node("Body") as Node3D
	check(ph.is_placeholder and ph.mount != null and absf(ph_body.rotation.x) > 0.1, "a placeholder rider leans into the ride (%.2f rad)" % ph_body.rotation.x)
	ph.anim.set_dead(true, false)
	for i: int in range(30):
		ph.step(1.0 / 30.0, 0.0, false, 0.0)
	check(absf(ph_body.rotation.x + PI / 2.0) < 0.01, "and lies flat feigning death in the saddle (%.2f rad)" % ph_body.rotation.x)
	check(is_zero_approx(float(ph.get("_ride_bob"))) and is_zero_approx(float(ph.get("_lean"))), "with no stride or lean left over")
	ph.anim.set_dead(false, false)
	for i: int in range(60):
		ph.step(1.0 / 30.0, 9.0, false, 0.0)
	check(absf(ph_body.rotation.x) > 0.1, "and leans in again once back up and running")
	ph.queue_free()
	# Getting on: a hop up into the saddle as the mount grows into place; getting off: a hop down as it shrinks away.
	var on: CharacterVisual = _add(VisualLibrary.with_mount(VisualLibrary.player_look("highlander", 1, "warrior"), "pf_wolf"))
	on.carry_state_from(foot)
	check(on.hopping() and on.ride_lift() < 0.05 and on.mount.scale.x < 0.5, "getting on starts on the ground, the mount small")
	on.step(0.05, 0.0, false, 0.0)
	var on_reins: Node3D = on.mount.get_node_or_null("Tack/Reins") as Node3D
	check(on_reins != null and not on_reins.visible, "the reins are not taken up until in the saddle")
	on.step(0.05, 0.0, false, 0.0)
	# An outfit change mid-hop rebuilds the look: the hop carries on where it was, it does not snap.
	var redressed: CharacterVisual = _add(VisualLibrary.with_mount(VisualLibrary.player_look("highlander", 1, "warrior"), "pf_wolf"))
	redressed.carry_state_from(on)
	check(redressed.hopping() and absf(redressed.ride_lift() - on.ride_lift()) < 0.01, "a hop carries on through an outfit change")
	redressed.queue_free()
	for i: int in range(12):
		on.step(0.05, 0.0, false, 0.0)
	var seat: float = float(on.get("_ride_lift"))
	check(not on.hopping() and is_equal_approx(on.ride_lift(), seat) and is_equal_approx(on.mount.scale.x, 1.0), "and ends in the saddle")
	check(on_reins != null and on_reins.visible, "with the reins in hand")
	# Phase 42: the bone under the saddle was found as the mount grew in (small, not yet slid under the seat): the same.
	var on_sk: Skeleton3D = on.mount.get("_skeleton") as Skeleton3D
	var on_bone: int = int(on.get("_back_bone"))
	check(on_sk != null and on_bone >= 0 and on_sk.get_bone_name(on_bone) == saddle_bone,
		"getting on finds the same bone under the saddle (%s)" % (on_sk.get_bone_name(on_bone) if on_sk != null and on_bone >= 0 else "none"))
	var off: CharacterVisual = _add(VisualLibrary.player_look("highlander", 1, "warrior"))
	off.carry_state_from(on)
	check(off.hopping() and off.ride_lift() > seat * 0.9 and off.get_node_or_null("Mount") != null, "getting off starts in the saddle, the mount still there")
	check(on_reins != null and not on_reins.visible, "the reins let go")
	off.step(0.05, 0.0, false, 0.0)
	var off2: CharacterVisual = _add(VisualLibrary.player_look("highlander", 1, "warrior"))
	off2.carry_state_from(off)
	check(off2.hopping() and off2.get_node_or_null("Mount") != null and off.get_node_or_null("Mount") == null,
		"getting off through an outfit change: the hop and the departing mount move to the new look")
	off.queue_free()
	off = off2
	for i: int in range(12):
		off.step(0.05, 0.0, false, 0.0)
	var left: Node = off.get_node_or_null("Mount")
	check(not off.hopping() and off.ride_lift() == 0.0 and (left == null or left.is_queued_for_deletion()), "and ends on foot, the mount gone")
	# Off again before the mount has grown in: it shrinks from the size it had, never jumping to full size first.
	var quick: CharacterVisual = _add(VisualLibrary.with_mount(VisualLibrary.player_look("highlander", 1, "warrior"), "pf_wolf"))
	quick.carry_state_from(foot)
	quick.step(0.05, 0.0, false, 0.0)
	var small: float = quick.mount.scale.x
	var quick_off: CharacterVisual = _add(VisualLibrary.player_look("highlander", 1, "warrior"))
	quick_off.carry_state_from(quick)
	quick_off.step(0.05, 0.0, false, 0.0)
	var going: Node3D = quick_off.get_node_or_null("Mount") as Node3D
	check(small < 0.9 and going != null and going.scale.x <= small + 0.001, "a mount got off mid-hop shrinks from its own size (%.2f -> %.2f)" % [small, going.scale.x if going != null else -1.0])
	check(quick_off.height_changing() and quick_off.nameplate_height() > foot.nameplate_height() + 0.05, "the name tag comes down with the rider, not before")
	quick.queue_free()
	quick_off.queue_free()
	var seen: CharacterVisual = _add(VisualLibrary.with_mount(VisualLibrary.player_look("highlander", 1, "warrior"), "pf_wolf"))
	check(not seen.hopping(), "someone who comes into view riding does not hop")
	foot.queue_free()
	rider.queue_free()
	on.queue_free()
	off.queue_free()
	seen.queue_free()
	# Mounts are items of their own kind, sold by the stablemasters.
	var saddle: Dictionary = ItemDb.item("bristleback_saddle")
	check(str(saddle.get("kind", "")) == "mount" and saddle.get("click") is Dictionary, "a mount is a clicky item of kind mount")
	check(ItemUi.KINDS.has("mount"), "the auction board can filter mounts")
	check(str(IconsLib.for_item(saddle)[0]) == "pet", "a mount's icon is the creature glyph")

## The world's surfaces (Phase 11): textures, the ground past a zone's edge, water, sky and dungeon blocks.
## Phase 43: a camp member carrying a find home holds it in both arms against its chest; the server says what it
## carries on the mob's spawn and in EntityEquipment.carry.
func _test_camp_stock() -> void:
	section("left by the fire")
	VisualLibrary.override_data(null)
	for f: String in ["stock_woodpile", "stock_game", "stock_game_large", "stock_fish", "stock_sack", "stock_reeds", "stock_rock"]:
		var v: Dictionary = VisualLibrary.visual_by_id(f)
		check(str(v.get("slot", "")) == "stock" and VisualLibrary.load_scene(str(v.get("scene", ""))) != null, "%s is left by the fire, and loads" % f)
	var z: ZoneData = ZoneData.new()
	z.load_file("redrock_badlands")
	var cs: CampStock = CampStock.new()
	cs.zone = z
	root.add_child(cs)
	# Two piles round a fire at (40, 30): firewood three long to the east, a giant's deer to the west.
	var fire: Vector3 = Vector3(40.0, 0.0, 30.0)
	var east: Vector3 = fire + Vector3(4.5, 0.0, 0.0)
	var west: Vector3 = fire - Vector3(4.5, 0.0, 0.0)
	cs.apply({"camp": 3, "piles": [
		{"visual": "stock_woodpile", "x": east.x, "z": east.z, "yaw": atan2(fire.x - east.x, fire.z - east.z), "count": 3},
		{"visual": "stock_game_large", "x": west.x, "z": west.z, "yaw": atan2(fire.x - west.x, fire.z - west.z), "count": 1}]})
	check(cs.copies(3) == 4 and cs.copies(3, "stock_woodpile") == 3 and cs.copies(3, "stock_game_large") == 1, "a camp's piles stand by its fire, each as many as lie there")
	var wood: Array[Node3D] = []
	for c: Node3D in cs.copy_nodes(3):
		if str(c.get_meta("visual")) == "stock_woodpile":
			wood.append(c)
		var mesh_count: int = c.find_children("*", "MeshInstance3D", true, false).size()
		check(mesh_count > 0 and not (c.get_child(0) is MeshInstance3D and (c.get_child(0) as MeshInstance3D).mesh is BoxMesh), "%s is drawn from its model" % c.name)
		check(absf(c.position.y - Surfaces.ground_height(z, c.position.x, c.position.z)) < 0.001, "%s stands on the ground" % c.name)
	wood.sort_custom(func(a: Node3D, b: Node3D) -> bool: return a.position.z < b.position.z)
	check(wood.size() == 3 and Vector2(wood[1].position.x, wood[1].position.z).distance_to(Vector2(east.x, east.z)) < 0.001, "the middle of a pile is where the server put it")
	if wood.size() == 3:
		check(absf(wood[0].position.distance_to(wood[1].position) - CampStock.SPACING) < 0.05 and absf(wood[0].position.x - east.x) < 0.001,
			"its copies stand side by side across the way to the fire (%s)" % [wood.map(func(n: Node3D) -> Vector3: return n.position)])
		var to_fire: Vector3 = (fire - wood[1].position) * Vector3(1, 0, 1)
		check(wood[1].global_transform.basis.z.normalized().dot(to_fire.normalized()) > 0.99, "each faces the fire (+Z toward it)")
	for c: Node3D in cs.copy_nodes(3):
		if str(c.get_meta("visual")) == "stock_game_large":
			check(absf(c.scale.x - 1.45) < 0.001, "a giant's deer is hung larger (its visual's scale)")
	# Told again: the camp's piles are what it was last told, not more.
	cs.apply({"camp": 3, "piles": [{"visual": "stock_woodpile", "x": east.x, "z": east.z, "yaw": 0.0, "count": 1}]})
	check(cs.copies(3) == 1, "told again, a camp's piles are rebuilt to what lies there now")
	cs.apply({"camp": 5, "piles": [{"visual": "stock_sack", "x": 0.0, "z": 0.0, "yaw": 0.0, "count": 2}]})
	check(cs.copies(5) == 2 and cs.copies(3) == 1, "camps keep their own piles")
	cs.apply({"camp": 3, "piles": []})
	check(cs.copies(3) == 0 and cs.copies(5) == 2, "a bare fire has nothing by it")
	# Whatever it is told, it draws something sane.
	cs.apply({"camp": 6, "piles": [{"visual": "stock_anvil", "x": 1.0, "z": 1.0, "yaw": NAN, "count": 200}]})
	check(cs.copies(6) == CampStock.MAX_COPIES, "an unknown visual stands as a placeholder, as many as it may be")
	for c: Node3D in cs.copy_nodes(6):
		check(is_finite(c.rotation.y), "with a turn it can draw")
		break
	# Phase 48: a fed fire burns high till it is told otherwise, whatever lies by it.
	check(not cs.fire_high(7), "a fire burns low until it is fed")
	var told: Dictionary = {"camp": 7, "piles": [], "fire_x": fire.x, "fire_z": fire.z, "fire_high": true}
	cs.apply(told)
	var high: Node3D = cs.get_node_or_null("Fire_7") as Node3D
	check(cs.fire_high(7) and high != null and (high.get_node("Flames") as CPUParticles3D).emitting, "fed, it burns high over a bare camp too")
	check(high != null and Vector2(high.position.x - fire.x, high.position.z - fire.z).length() < 0.001
		and absf(high.position.y - Surfaces.ground_height(z, fire.x, fire.z)) < 0.001, "where the camp's fire is")
	cs.apply(told)
	check(cs.get_node_or_null("Fire_7") == high and cs.find_children("Fire_*", "Node3D", false, false).size() == 1, "told again, it is the same fire")
	told["fire_high"] = false
	cs.apply(told)
	check(not cs.fire_high(7) and not (high.get_node("Flames") as CPUParticles3D).emitting, "and then it burns down")
	cs.apply({"camp": 8, "piles": [], "fire_x": NAN, "fire_z": 0.0, "fire_high": true})
	check(not cs.fire_high(8), "a fire nowhere is not lit")
	# The loads townsfolk set down stand on the ground too (they are modelled round where the arms hold them).
	var loads: Array = []
	var kinds: Array = ["carry_crate", "carry_keg", "carry_sack", "carry_parcels", "carry_basket", "carry_pot", "carry_reeds", "carry_firewood"]
	for k: int in range(kinds.size()):
		loads.append({"visual": kinds[k], "x": 10.0 + 2.0 * float(k), "z": 20.0, "yaw": 0.4, "count": 1})
	cs.apply({"camp": 9, "piles": loads})
	check(cs.copies(9) == kinds.size(), "a townsperson's loads lie where they were set down")
	check(cs.laid_loads().size() == kinds.size(), "and are told from what a camp has by its fire")
	for c: Node3D in cs.copy_nodes(9):
		var low: float = INF
		for n: Node in c.find_children("*", "MeshInstance3D", true, false):
			low = minf(low, (cs.global_transform.affine_inverse() * (n as MeshInstance3D).global_transform * (n as MeshInstance3D).get_aabb()).position.y)
		check(absf(low - Surfaces.ground_height(z, c.position.x, c.position.z)) < 0.01, "the %s stands on the ground" % str(c.get_meta("visual")).trim_prefix("carry_"))
	# Someone sitting on a rock is told how high its top is; nobody sits on a woodpile, nor beside the rock.
	cs.apply({"camp": 3, "piles": [{"visual": "stock_rock", "x": east.x, "z": east.z, "yaw": 0.0, "count": 2}]})
	var rock: Node3D = cs.copy_nodes(3)[0]
	var top: float = cs.seat_at(Vector3(rock.position.x, rock.position.y, rock.position.z))
	check(is_finite(top) and absf(top - 0.52 * 1.45) < 0.01, "a rock's top is a seat (%.2f m)" % top)
	check(is_nan(cs.seat_at(rock.position + Vector3(0.0, 0.0, 1.2))), "beside it is the ground")
	cs.apply({"camp": 3, "piles": [{"visual": "stock_woodpile", "x": east.x, "z": east.z, "yaw": 0.0, "count": 1}]})
	check(is_nan(cs.seat_at(cs.copy_nodes(3)[0].position)), "and nobody sits on a woodpile")
	# Every giant that sits there has its seat on the top, its knees out in front and its feet below them.
	for model: String in ["pf_orc_brute", "eb_ogre", "pf_ashen_troll", "eb_frost_giant", "eb_storm_giant"]:
		var giant: CharacterVisual = CharacterVisual.new()
		giant.build(VisualLibrary.mob_look(model), 1.3)
		root.add_child(giant)
		giant.anim.sitting = true
		for i: int in range(30):
			giant.step(1.0 / 30.0, 0.0, false, 0.0)
		var on_ground: float = giant.seat_position().y
		giant.perch = top
		for i: int in range(30):
			giant.step(1.0 / 30.0, 0.0, false, 0.0)
		var sits: Vector3 = giant.seat_position()
		check(absf(sits.y - top) < 0.03 and absf(sits.x) < 0.03, "%s sits on the rock (%s, %.2f m on the ground)" % [model.trim_prefix("pf_"), sits, on_ground])
		var sk: Skeleton3D = giant.skeleton()
		var bone: Callable = func(b: String) -> Vector3:
			return (giant.global_transform.affine_inverse() * sk.global_transform) * sk.get_bone_global_pose(sk.find_bone(b)).origin
		# (Its hips are lower than when it stands, rock and all: the name tag, over a standing head, is over it here too.)
		var crown: Vector3 = bone.call("Head")
		check(crown.y < giant.nameplate_height() and giant.nameplate_height() - crown.y < 1.6, "its name is over its head (%.2f m, head %.2f m)" % [giant.nameplate_height(), crown.y])
		var knee: Vector3 = bone.call("LeftLeg")
		var foot: Vector3 = bone.call("LeftFoot")
		check(knee.z < sits.z - 0.2 and foot.y < knee.y - 0.2 and foot.y > -0.25, "%s's knees are out in front, its feet down by the ground (knee %s, foot %s)" % [model.trim_prefix("pf_"), knee, foot])
		giant.anim.sitting = false
		giant.perch = NAN
		for i: int in range(30):
			giant.step(1.0 / 30.0, 0.0, false, 0.0)
		check(absf(giant.model_instance().get_parent_node_3d().position.y) < 0.01, "and stands on the ground again after")
		giant.queue_free()
	# Each of the peoples that works at what its camp has brought home bends to it, its hands down before it.
	for model: String in ["pf_forest_bandit", "pf_crossbowman", "pf_rat_kobold", "pf_bog_fiend", "pf_undersea_priest", "pf_fire_cultist",
			"pf_hooded_cultist", "pf_orc_brute", "eb_ogre", "pf_ashen_troll", "eb_frost_giant", "eb_storm_giant"]:
		var hand: CharacterVisual = CharacterVisual.new()
		hand.build(VisualLibrary.mob_look(model), 1.0)
		root.add_child(hand)
		var bones: Skeleton3D = hand.skeleton()
		var where: Callable = func(b: String) -> Vector3:
			return (hand.global_transform.affine_inverse() * bones.global_transform) * bones.get_bone_global_pose(bones.find_bone(b)).origin
		for i: int in range(30):
			hand.step(1.0 / 30.0, 0.0, false, 0.0)
		var upright: Vector3 = where.call("Head")
		check(hand.can_be_busy(), "%s has the arms to work with" % model.trim_prefix("pf_"))
		hand.busy = true
		var least: float = INF
		var most: float = -INF
		for i: int in range(60):
			hand.step(1.0 / 30.0, 0.0, false, 0.0)
			if i >= 20:
				var l: Vector3 = where.call("LeftHand")
				least = minf(least, l.y)
				most = maxf(most, l.y)
		var bent: Vector3 = where.call("Head")
		var chest: Vector3 = where.call("Spine2" if bones.find_bone("Spine2") >= 0 else "Chest")
		check(bent.z < upright.z - 0.05 and bent.y < upright.y, "%s bends to its work (its head %s, was %s)" % [model.trim_prefix("pf_"), bent, upright])
		for side: String in ["LeftHand", "RightHand"]:
			var h: Vector3 = where.call(side)
			check(h.z < chest.z - 0.1 and h.y < chest.y, "its %s is down before it (%s from the chest)" % [side, h - chest])
		check(most - least > 0.04, "and never still (%.2f m)" % (most - least))
		hand.busy = false
		for i: int in range(60):
			hand.step(1.0 / 30.0, 0.0, false, 0.0)
		check((where.call("Head") as Vector3).distance_to(upright) < 0.12, "then it straightens up")
		hand.queue_free()
	cs.queue_free()


## Phase 70: a giant's own weapon is in its hand, but laid by while it carries, works or sits.
func _test_wielded() -> void:
	section("wielded")
	for model: String in ["eb_frost_giant", "eb_storm_giant", "eb_ogre"]:
		var v: CharacterVisual = _add(VisualLibrary.mob_look(model))
		var weapon: Node3D = v.model_instance().find_child("Weapon", true, false) as Node3D
		var after: Callable = func(frames: int) -> bool:
			for i: int in range(frames):
				v.step(1.0 / 30.0, 0.0, false, 0.0)
			return weapon != null and weapon.visible
		check(after.call(2), "%s stands with its weapon in its hand" % model)
		v.anim.sitting = true
		check(v.has_clip_for("sit") and not after.call(20), "lays it by to sit")
		v.anim.sitting = false
		check(after.call(20), "takes it up again")
		v.busy = true
		check(not after.call(20), "has both hands free to work")
		v.busy = false
		check(after.call(60), "and has it again when the work is done")
		v.set_carry(VisualLibrary.visual_by_id("carry_rock"))
		check(v.arms_full() and not after.call(2), "carries a rock in both arms, not a weapon as well")
		v.set_carry({})
		check(after.call(2), "and has its hand free for it after")
		v.anim.trigger_attack(0)
		check(after.call(3), "and strikes with it")
		after.call(40)
		v.busy = true
		after.call(20)
		v.busy = false
		v.anim.trigger_attack(0)
		check(after.call(1), "and has it at once when a fight breaks into its work")
		v.queue_free()


func _test_carried_finds() -> void:
	section("carried finds")
	VisualLibrary.override_data(null)
	var plain: Dictionary = VisualLibrary.mob_look("pf_forest_bandit")
	var wood: Dictionary = VisualLibrary.with_carry(plain, "carry_firewood")
	check(((wood.get("held", {}) as Dictionary).get("carry", {}) as Dictionary).get("slot", "") == "carry", "a look can carry a find in its arms")
	check(not (plain.get("held", {}) as Dictionary).has("carry"), "without touching the look it came from")
	check(VisualLibrary.with_carry(plain, "") == plain and VisualLibrary.with_carry(plain, "carry_anvil") == plain, "nothing, or an unknown find, carries nothing")
	for f: String in ["carry_firewood", "carry_game", "carry_fish", "carry_sack", "carry_reeds", "carry_rock", "carry_crate", "carry_keg",
			"carry_parcels", "carry_basket", "carry_pot", "carry_tray"]:
		check(str(VisualLibrary.visual_by_id(f).get("slot", "")) == "carry", "the %s is carried in the arms" % f.trim_prefix("carry_"))
	var cv: CharacterVisual = _add(wood)
	await process_frame
	check(not cv.is_placeholder and cv.attached.has("carry"), "a bandit holds its firewood (from Spine2, its model naming no carry point)")
	var at: Callable = func(v: CharacterVisual, bone: String) -> Vector3:
		var s3: Skeleton3D = v.skeleton()
		return (v.global_transform.affine_inverse() * s3.global_transform) * s3.get_bone_global_pose(s3.find_bone(bone)).origin
	for speed: float in [0.0, 1.6]:
		for i: int in range(30):
			cv.step(1.0 / 30.0, speed, false, 0.0)
		await process_frame  # (the skeleton's update reaches the find's attachment before it is measured)
		var what: String = "walking" if speed > 0.0 else "standing"
		var grip: Node3D = cv.attached["carry"] as Node3D
		if grip is BoneAttachment3D and grip.get_child_count() > 0:
			grip = grip.get_child(0) as Node3D  # (the bone; the find hangs from it at the carry point's offset)
		var held_at: Vector3 = cv.global_transform.affine_inverse() * grip.global_position
		var chest: Vector3 = at.call(cv, "Spine2")
		var hips: Vector3 = at.call(cv, "Hips")
		var head: Vector3 = at.call(cv, "Head")
		# (Characters face -Z: in front of the chest is toward -Z.)
		check(held_at.z < chest.z - 0.15 and held_at.y > hips.y and held_at.y < head.y, "%s, it holds it in front of its chest (%s from the chest)" % [what, held_at - chest])
		for side: String in ["Left", "Right"]:
			var hand: Vector3 = at.call(cv, side + "Hand")
			check(hand.z < chest.z - 0.1 and hand.y > hips.y - 0.1, "%s, its %s hand is out in front, under it (%s from the chest)" % [what, side.to_lower(), hand - chest])
		check((at.call(cv, "LeftHand") as Vector3).distance_to(at.call(cv, "RightHand")) < (at.call(cv, "LeftArm") as Vector3).distance_to(at.call(cv, "RightArm")) + 0.1,
			"%s, its arms close round it" % what)
	# Set down and picked up again in place, without rebuilding the model.
	var model_before: Node = cv.model_instance()
	cv.set_carry({})
	check(not cv.attached.has("carry") and not (cv.look.get("held", {}) as Dictionary).has("carry"), "set down, it carries nothing")
	cv.set_carry(VisualLibrary.visual_by_id("carry_game"))
	check(cv.attached.has("carry") and cv.model_instance() == model_before, "and picks up another in place (no rebuild)")
	cv.queue_free()
	# Phase 47: each kind of townsfolk holds what it carries about the city (tools/town_roster.py LOADS).
	for pair: Array in [["pf_street_vendor", "carry_tray"], ["pf_tradesman", "carry_crate"], ["pf_merchant", "carry_parcels"], ["pf_farmer", "carry_basket"],
			["pf_village_gardener", "carry_pot"], ["pf_townswoman", "carry_basket"], ["pf_villager", "carry_keg"]]:
		var folk: CharacterVisual = _add(VisualLibrary.with_carry(VisualLibrary.mob_look(str(pair[0])), str(pair[1])))
		await process_frame
		check(not folk.is_placeholder and folk.attached.has("carry"), "%s holds its %s" % [str(pair[0]).trim_prefix("pf_"), str(pair[1]).trim_prefix("carry_")])
		# What the model itself holds (a hoe, tongs) is put away meanwhile.
		var own: Array = folk.model_def.get("in_hands", []) as Array
		check(own.all(func(n: Variant) -> bool: return not (folk.model_instance().find_child(str(n), true, false) as Node3D).visible), "with nothing else in its hands")
		folk.set_carry({})
		check(own.all(func(n: Variant) -> bool: return (folk.model_instance().find_child(str(n), true, false) as Node3D).visible), "and its own things back when it sets it down")
		folk.queue_free()
	# A tray is held by its sides: level, the hands apart at its edges.
	var hawker: CharacterVisual = _add(VisualLibrary.with_carry(VisualLibrary.mob_look("pf_street_vendor"), "carry_tray"))
	for i: int in range(30):
		hawker.step(1.0 / 30.0, 0.0, false, 0.0)
	await process_frame
	var left: Vector3 = at.call(hawker, "LeftHand")
	var right: Vector3 = at.call(hawker, "RightHand")
	check(absf(left.x - right.x) > 0.45 and absf(left.x - right.x) < 0.9, "a hawker's hands are at the sides of the tray (%.2f m apart)" % absf(left.x - right.x))
	check(left.z < -0.1 and right.z < -0.1, "out in front (%s, %s)" % [left, right])
	for speed: float in [0.0, 1.6, 6.0]:  # standing, walking and running (it keeps the tray when it flees)
		var worst: float = 0.0
		for i: int in range(40):
			hawker.step(1.0 / 30.0, speed, false, 0.0)
			await process_frame  # (the skeleton's update reaches the tray's attachment)
			var tray: Node3D = (hawker.attached["carry"] as Node3D).get_child(0) as Node3D
			worst = maxf(worst, rad_to_deg(tray.global_basis.y.angle_to(Vector3.UP)))
		check(worst < 6.0, "at %.1f m/s the tray stays level (at most %.1f degrees off)" % [speed, worst])
	hawker.queue_free()
	# Phase 51: one of a hawker's goods, just bought, is held in both hands out in front, the hands at it, and kept
	# level; each kind of townsfolk who buys holds it so.
	for model: String in ["pf_merchant", "pf_farmer", "pf_townswoman", "pf_villager", "pf_village_gardener", "pf_tradesman"]:
		var buyer: CharacterVisual = _add(VisualLibrary.with_carry(VisualLibrary.mob_look(model), "ware_book_red"))
		await process_frame
		var who: String = model.trim_prefix("pf_")
		check(not buyer.is_placeholder and buyer.attached.has("carry"), "a %s holds the book it bought" % who)
		var own: Array = buyer.model_def.get("in_hands", []) as Array
		check(own.all(func(n: Variant) -> bool: return not (buyer.model_instance().find_child(str(n), true, false) as Node3D).visible), "with nothing else in its hands")
		for speed: float in [0.0, 1.6]:
			var tilt: float = 0.0
			for i: int in range(30):
				buyer.step(1.0 / 30.0, speed, false, 0.0)
				await process_frame
				tilt = maxf(tilt, rad_to_deg(((buyer.attached["carry"] as Node3D).get_child(0) as Node3D).global_basis.y.angle_to(Vector3.UP)))
			var what: String = "walking" if speed > 0.0 else "standing"
			var held: Vector3 = buyer.global_transform.affine_inverse() * ((buyer.attached["carry"] as Node3D).get_child(0) as Node3D).global_position
			var chest: Vector3 = at.call(buyer, "Spine2")
			var hips: Vector3 = at.call(buyer, "Hips")
			check(held.z < chest.z - 0.25 and held.y < chest.y - 0.05 and held.y > hips.y,
				"%s, a %s holds it out in front (%s from the chest)" % [what, who, held - chest])
			for side: String in ["Left", "Right"]:
				var d: float = (at.call(buyer, side + "Hand") as Vector3).distance_to(held)
				check(d < 0.24, "%s, its %s hand is at it (%.2f m)" % [what, side.to_lower(), d])
			check(tilt < 8.0, "%s, it keeps it level (at most %.1f degrees off)" % [what, tilt])
		buyer.set_carry({})
		check(own.all(func(n: Variant) -> bool: return (buyer.model_instance().find_child(str(n), true, false) as Node3D).visible), "and its own things back once it is put away")
		buyer.queue_free()
	# Phase 52: whoever says a line nods as it talks and lifts its free hand out in front, and lets it fall when it is
	# done; carrying something, it only nods.
	check(is_equal_approx(CharacterVisual.talk_seconds("Hi."), 1.5) and is_equal_approx(CharacterVisual.talk_seconds("x".repeat(200)), 4.5),
		"a short line is talked for a moment, a long one a few seconds")
	var head_up: Callable = func(cv2: CharacterVisual) -> Vector3:
		var sk: Skeleton3D = cv2._skeleton
		return (cv2.global_transform.affine_inverse().basis * sk.global_transform.basis * sk.get_bone_global_pose(sk.find_bone("Head")).basis).y.normalized()
	for model: String in ["pf_merchant", "pf_farmer", "pf_townswoman", "pf_villager", "pf_village_gardener", "pf_tradesman"]:
		var talker: CharacterVisual = _add(VisualLibrary.mob_look(model))
		var who: String = model.trim_prefix("pf_")
		for i: int in range(20):
			talker.step(1.0 / 30.0, 0.0, false, 0.0)
			await process_frame
		var rest_hand: Vector3 = at.call(talker, "LeftHand")
		var rest_up: Vector3 = head_up.call(talker)
		var still_nod: float = 0.0  # how far the head moves on its own (the idle clip)
		for i: int in range(45):
			talker.step(1.0 / 30.0, 0.0, false, 0.0)
			await process_frame
			still_nod = maxf(still_nod, rad_to_deg(rest_up.angle_to(head_up.call(talker))))
		rest_hand = (rest_hand + (at.call(talker, "LeftHand") as Vector3)) * 0.5
		talker.talk(3.0)
		var nod: float = 0.0
		for i: int in range(45):
			talker.step(1.0 / 30.0, 0.0, false, 0.0)
			await process_frame
			nod = maxf(nod, rad_to_deg(rest_up.angle_to(head_up.call(talker))))
		var hand: Vector3 = at.call(talker, "LeftHand")
		var chest: Vector3 = at.call(talker, "Spine2")
		check(talker.talk_amount() > 0.99, "a %s talks when it says a line" % who)
		check(nod > still_nod + 4.0, "a %s nods as it talks (%.1f degrees, %.1f on its own)" % [who, nod, still_nod])
		check(hand.z < chest.z - 0.2 and hand.y > rest_hand.y + 0.2, "a %s lifts its free hand out in front (%s from the chest, %.2f m up)" % [who, hand - chest, hand.y - rest_hand.y])
		var own: Array = talker.model_def.get("in_hands", []) as Array
		check(own.all(func(n: Variant) -> bool: return (talker.model_instance().find_child(str(n), true, false) as Node3D).visible), "a %s keeps hold of its own things" % who)
		for i: int in range(75):
			talker.step(1.0 / 30.0, 0.0, false, 0.0)
			await process_frame
		check(talker.talk_amount() == 0.0 and (at.call(talker, "LeftHand") as Vector3).distance_to(rest_hand) < 0.12,
			"and lets the hand fall when it is done (%.2f m from where it hung)" % (at.call(talker, "LeftHand") as Vector3).distance_to(rest_hand))
		# Carrying something, both hands are on it: it only nods.
		talker.set_carry(VisualLibrary.visual_by_id("carry_basket"))
		for i: int in range(30):
			talker.step(1.0 / 30.0, 0.0, false, 0.0)
			await process_frame
		var carrying: Vector3 = at.call(talker, "LeftHand")
		talker.talk(3.0)
		var moved: float = 0.0
		for i: int in range(30):
			talker.step(1.0 / 30.0, 0.0, false, 0.0)
			await process_frame
			moved = maxf(moved, carrying.distance_to(at.call(talker, "LeftHand")))
		check(not talker.hand_free() and moved < 0.08, "carrying, a %s keeps both hands on it as it talks (%.2f m)" % [who, moved])
		talker.queue_free()
	# A line said while it was not drawn (too far off) runs out all the same: it is not gestured once it is in sight.
	var unseen: CharacterVisual = _add(VisualLibrary.mob_look("pf_villager"))
	unseen.talk(2.0)
	unseen.talk_pass(2.5)
	for i: int in range(10):
		unseen.step(1.0 / 30.0, 0.0, false, 0.0)
		await process_frame
	check(unseen.talk_amount() == 0.0, "a line said out of sight is not gestured late")
	unseen.queue_free()
	var capsule: CharacterVisual = _add(VisualLibrary.mob_look("beetle"))
	capsule.talk(2.0)
	for i: int in range(10):
		capsule.step(1.0 / 30.0, 0.0, false, 0.0)
	check(capsule.is_placeholder, "a placeholder told to talk carries on as it was")
	capsule.queue_free()
	# Phase 49: the day's goods lie on the tray, each in its own place, on the board and inside the rim; a sold-out
	# one's place is bare; changed goods are laid out afresh.
	var on_tray: Callable = func(cv2: CharacterVisual) -> Dictionary:  # place -> ware
		var found: Dictionary = {}
		for n: Node in (cv2.attached["carry"] as Node).find_children("Ware*", "Node3D", true, false):
			if n.has_meta("ware") and not n.is_queued_for_deletion():
				found[int(str(n.name).trim_prefix("Ware"))] = str(n.get_meta("ware"))
		return found
	var trader: CharacterVisual = _add(VisualLibrary.with_carry(VisualLibrary.mob_look("pf_street_vendor"), "carry_tray",
		["ware_loaf", "", "ware_book_red", "ware_tonics"]))
	check(on_tray.call(trader) == {0: "ware_loaf", 2: "ware_book_red", 3: "ware_tonics"}, "a hawker's goods lie on the tray, a sold-out one's place bare (%s)" % on_tray.call(trader))
	trader.set_carry(VisualLibrary.carry_visual("carry_tray", ["ware_loaf", "ware_ring", "ware_anvil", "carry_keg", "ware_pack"]))
	check(on_tray.call(trader) == {0: "ware_loaf", 1: "ware_ring"}, "new goods in place of the old; unknown ones, what is no ware, and more than it has places for are left off")
	trader.queue_free()
	check(not VisualLibrary.visual_by_id("carry_tray").has("wares"), "the shared tray's data is untouched")
	var places: Array = VisualLibrary.visual_by_id("carry_tray").get("places", []) as Array
	check(places.size() == 4, "a tray has four places")
	# Every ware, four to a tray, as it is laid there: in its own place, on the board and within its quarter of the tray.
	var ware_ids: Array = []
	var all_visuals: Dictionary = VisualLibrary.data().get("item_visuals", {}) as Dictionary
	for id: String in all_visuals.keys():
		if str((all_visuals[id] as Dictionary).get("slot", "")) == "ware":
			ware_ids.append(id)
	var ware_count: int = 0
	for first: int in range(0, ware_ids.size(), 4):
		var full: CharacterVisual = _add(VisualLibrary.with_carry(VisualLibrary.mob_look("pf_street_vendor"), "carry_tray", ware_ids.slice(first, first + 4)))
		for n: Node in (full.attached["carry"] as Node).find_children("Ware*", "Node3D", true, false):
			if not n.has_meta("ware"):
				continue
			ware_count += 1
			var at_place: Array = places[int(str(n.name).trim_prefix("Ware"))] as Array
			var to_tray: Transform3D = (n.get_parent() as Node3D).global_transform.affine_inverse()
			var box: AABB = AABB()
			for mi: Node in ([n] if n is MeshInstance3D else []) + n.find_children("*", "MeshInstance3D", true, false):
				var part: AABB = (to_tray * (mi as MeshInstance3D).global_transform) * (mi as MeshInstance3D).mesh.get_aabb()
				box = part if box.size == Vector3.ZERO else box.merge(part)
			box.position -= Vector3(float(at_place[0]), float(at_place[1]), float(at_place[2]))
			check(box.position.y > -0.002 and box.end.y > 0.04 and box.end.y < 0.23 and maxf(-box.position.x, box.end.x) < 0.15 and maxf(-box.position.z, box.end.z) < 0.085,
				"%s lies within its quarter of the tray (%s)" % [n.get_meta("ware"), box])
		full.queue_free()
	check(ware_count == ware_ids.size(), "every ware is drawn (%d of %d)" % [ware_count, ware_ids.size()])
	# A ware visual's own size and offset count, as any item visual's do.
	var sized: Dictionary = (VisualLibrary.data() as Dictionary).duplicate(true)
	(sized["item_visuals"]["ware_loaf"] as Dictionary).merge({"scale": 0.5, "position": [0.0, 0.1, 0.0]}, true)
	VisualLibrary.override_data(sized)
	var small: CharacterVisual = _add(VisualLibrary.with_carry(VisualLibrary.mob_look("pf_street_vendor"), "carry_tray", ["ware_loaf"]))
	var loaf: Node3D = (small.attached["carry"] as Node).find_children("Ware0", "Node3D", true, false)[0] as Node3D
	check(loaf.scale.is_equal_approx(Vector3.ONE * 0.5) and is_equal_approx(loaf.position.y, float(places[0][1]) + 0.1), "a ware's own scale and position are used")
	small.queue_free()
	VisualLibrary.override_data(null)
	check(ware_count >= 24, "there are wares to show (%d)" % ware_count)
	# A placeholder holds one too, in front of it.
	var data: Dictionary = (VisualLibrary.data() as Dictionary).duplicate(true)
	(data["models"]["pf_forest_bandit"] as Dictionary)["scene"] = ""
	VisualLibrary.override_data(data)
	var ph: CharacterVisual = _add(VisualLibrary.with_carry(VisualLibrary.mob_look("pf_forest_bandit"), "carry_sack"))
	check(ph.is_placeholder and ph.attached.has("carry") and (ph.attached["carry"] as Node3D).position.z < -0.2, "a placeholder holds its find in front of it")
	ph.queue_free()
	VisualLibrary.override_data(null)
	# What the server says: the mob's spawn, then EntityEquipment as it picks something up and sets it down.
	var sp: Dictionary = ProtoLib.decode(ProtoLib.encode_entity_spawn({"entity_id": 9, "kind": 1, "name": "a bandit raider", "race": "pf_forest_bandit",
		"carry": "carry_game"}))
	check(str(sp.get("carry", "")) == "carry_game", "EntitySpawn carries what a mob carries")
	var eq: Dictionary = ProtoLib.decode(ProtoLib.encode_entity_equipment({"entity_id": 9, "carry": "carry_fish"}))
	check(str(eq.get("carry", "")) == "carry_fish", "and so does EntityEquipment")
	var spawn: Dictionary = {"entity_id": 9, "kind": 1, "name": "a bandit raider", "race": "pf_forest_bandit", "class_id": "", "level": 12, "x": 0.0,
		"y": 0.0, "z": 0.0, "yaw": 0.0, "hp_pct": 100, "flags": 0, "scale": 1.0, "gender": 0, "flags2": 0, "model": "", "owner_id": 0, "carry": "carry_game"}
	var sp2: Dictionary = ProtoLib.decode(ProtoLib.encode_entity_spawn({"entity_id": 9, "kind": 1, "race": "pf_street_vendor", "carry": "carry_tray", "wares": ["ware_loaf", "", "ware_ring"]}))
	check(sp2.get("wares", []) == ["ware_loaf", "", "ware_ring"] and (sp.get("wares", [1]) as Array).is_empty(), "EntitySpawn says what lies on a hawker's tray (Phase 49)")
	var eq2: Dictionary = ProtoLib.decode(ProtoLib.encode_entity_equipment({"entity_id": 9, "carry": "carry_tray", "wares": ["", "ware_ring"]}))
	check(eq2.get("wares", []) == ["", "ware_ring"], "and so does EntityEquipment")
	var h_spawn: Dictionary = sp2.merged({"entity_id": 10, "name": "Jory Pepperday", "level": 5, "scale": 1.0}, true)
	var hr: RemoteEntity = RemoteEntity.new()
	hr.setup(h_spawn, 0.0)
	root.add_child(hr)
	await process_frame
	check(on_tray.call(hr.visual) == {0: "ware_loaf", 2: "ware_ring"}, "a hawker comes into view with the goods laid out")
	hr.set_carry("carry_tray", ["", "", "ware_ring"])
	check(on_tray.call(hr.visual) == {2: "ware_ring"}, "and loses one sold out")
	var same: Node = hr.visual.attached["carry"]
	hr.set_carry("carry_tray", ["", "", "ware_ring"])
	check(hr.visual.attached["carry"] == same, "the same again changes nothing")
	hr.queue_free()
	var r: RemoteEntity = RemoteEntity.new()
	r.setup(spawn, 0.0)
	root.add_child(r)
	await process_frame
	check(r.carry == "carry_game" and r.visual.attached.has("carry"), "a mob seen carrying something comes into view holding it")
	var first: Node = r.visual
	r.set_carry("")
	check(not r.visual.attached.has("carry") and r.visual == first, "it sets it down without being rebuilt")
	r.set_carry("carry_firewood")
	check(r.visual.attached.has("carry") and r.look() == VisualLibrary.with_carry(VisualLibrary.mob_look("pf_forest_bandit"), "carry_firewood"),
		"and its look carries what it picked up (kept through any rebuild)")
	r.queue_free()
	var player_spawn: Dictionary = spawn.duplicate()
	player_spawn.merge({"entity_id": 10, "kind": 0, "race": "highlander", "class_id": "warrior", "carry": "carry_rock"}, true)
	var pl: RemoteEntity = RemoteEntity.new()
	pl.setup(player_spawn, 0.0)
	check(pl.carry == "", "players carry nothing in their arms")
	pl.free()


func _test_surfaces() -> void:
	section("surfaces")
	var Surfaces := preload("res://scripts/world/surfaces.gd")
	var EnvironmentArt := preload("res://scripts/world/environment_art.gd")
	# Every texture a biome names is bundled.
	var named: Dictionary = {"macro": true, "clouds": true, "water_normal": true}
	# Phase 20 (audit, low): clutter meshes with no material share one tinted material per tint.
	var clutter_tint: Color = Color(0.9, 0.8, 0.7)
	var m1: Material = EnvironmentArt._clutter_material(ArrayMesh.new(), clutter_tint)
	var m2: Material = EnvironmentArt._clutter_material(ArrayMesh.new(), clutter_tint)
	check(m1 == m2, "material-less clutter meshes share their tinted material")
	var env: Dictionary = EnvironmentArt.data()
	var blocks: Array = [env.get("default", {})]
	blocks.append_array((env.get("biomes", {}) as Dictionary).values())
	for b: Variant in blocks:
		for key: String in ["ground", "dungeon"]:
			var blk: Variant = (b as Dictionary).get(key)
			if blk is Dictionary:
				for layer: String in ["base", "high", "slope", "shore", "floor", "wall", "wall_top"]:
					if (blk as Dictionary).has(layer):
						named[str((blk as Dictionary)[layer])] = true
	for t: String in named:
		check(Surfaces.texture(t) != null, "texture %s is bundled" % t)
	check(named.size() >= 10, "biomes use a range of textures")

	var meadow: ZoneData = ZoneData.new()
	meadow.load_file("emberglade")
	var shore: ZoneData = ZoneData.new()
	shore.load_file("duskmere_shore")
	var bog: ZoneData = ZoneData.new()
	bog.load_file("gloomfen_bog")
	# Water comes from the zone theme.
	check(Surfaces.water(meadow).is_empty(), "the meadow has no water")
	var sw: Dictionary = Surfaces.water(shore)
	check(not sw.is_empty() and is_equal_approx(float(sw["level"]), -0.6), "the shore has its water level")
	check((sw["sea"] as Array) == ["-z"], "and the sea lies past its -z edge")
	var bw: Dictionary = Surfaces.water(bog)
	var pooled: bool = false
	for h: PackedFloat32Array in bog.geom.hills:
		if bog.geom.height(h[0], h[1]) < float(bw.get("level", 0.0)) - 0.2:
			pooled = true
	check(pooled, "the bog has hollows below its water: pools")

	# The skirt: the zone's own height inside, hills rising outside, the sea side sinking.
	var no_sea: Array[String] = []
	var b: Rect2 = meadow.bounds
	var inside: Vector2 = b.get_center() + Vector2(37.0, -51.0)
	check(is_equal_approx(Surfaces.skirt_height(meadow, inside.x, inside.y, 25.0, no_sea, 0.0), meadow.geom.height(inside.x, inside.y)),
		"inside the bounds the skirt is the zone's terrain")
	var edge: float = meadow.geom.height(b.end.x, 0.0)
	var near: float = Surfaces.skirt_height(meadow, b.end.x + 1.0, 0.0, 25.0, no_sea, 0.0)
	var mid: float = Surfaces.skirt_height(meadow, b.end.x + 150.0, 0.0, 25.0, no_sea, 0.0)
	var far: float = Surfaces.skirt_height(meadow, b.end.x + Surfaces.SKIRT, 0.0, 25.0, no_sea, 0.0)
	check(absf(near - edge) < 0.05, "the skirt meets the zone's edge without a step")
	check(mid > edge and far > mid and far - edge > 25.0 * 0.4, "and rises into hills away from it")
	var sea: Array[String] = ["-z"]
	var level: float = float(sw["level"])
	var shelf: float = Surfaces.skirt_height(shore, 0.0, shore.bounds.position.y - Surfaces.SEA_SHELF, 20.0, sea, level)
	check(shelf < level - Surfaces.SEA_DEPTH + 0.01, "a sea side sinks under the water")
	check(Surfaces.skirt_height(shore, 0.0, shore.bounds.end.y + 150.0, 20.0, sea, level) > level, "the other sides stay dry")
	# Past the corner of a sea side and a land side, the coast bends: no cliff along the diagonal.
	var cx: float = shore.bounds.end.x
	var cz: float = shore.bounds.position.y
	var steepest: float = 0.0
	for dd: float in [20.0, 60.0, 120.0, 200.0]:
		var a: float = Surfaces.skirt_height(shore, cx + dd + 1.0, cz - dd, 20.0, sea, level)
		var c: float = Surfaces.skirt_height(shore, cx + dd, cz - dd - 1.0, 20.0, sea, level)
		steepest = maxf(steepest, absf(a - c))
	check(steepest < 1.0, "a sea corner has no cliff (%.2f m across 1.4 m)" % steepest)
	# The terrain grid keeps the pre-skirt samples inside the bounds, even when the size is not a whole
	# number of steps (a 899 m side on a 5.625 m grid still ends on 899), and reaches SKIRT outside.
	for span: Array in [[-450.0, 450.0, 5.625], [0.0, 899.0, 5.625], [-400.0, 400.0, 5.0], [10.0, 33.0, 4.0]]:
		var lo: float = span[0]
		var hi: float = span[1]
		var stp: float = span[2]
		var g: PackedFloat32Array = Surfaces.grid_coords(lo, hi, stp)
		var old: PackedFloat32Array = PackedFloat32Array()
		for i: int in range(int(ceilf((hi - lo) / stp)) + 1):
			old.append(minf(lo + float(i) * stp, hi))
		var at: int = g.find(lo)
		var same: bool = at >= 0 and at + old.size() <= g.size()
		for i: int in range(old.size()):
			same = same and is_equal_approx(g[at + i], old[i])
		var rising: bool = true
		for i: int in range(1, g.size()):
			rising = rising and g[i] > g[i - 1]
		check(same and rising, "grid %s..%s: the in-bounds samples are unchanged" % [lo, hi])
		check(g[0] <= lo - Surfaces.SKIRT and g[g.size() - 1] >= hi + Surfaces.SKIRT, "grid %s..%s: the skirt reaches out" % [lo, hi])
	# Zones that draw no skirt use their own terrain height (the lineup camera).
	var hub: ZoneData = ZoneData.new()
	hub.load_file("emberhold")
	check(is_equal_approx(Surfaces.ground_height(hub, hub.bounds.end.x + 100.0, 0.0), hub.geom.height(hub.bounds.end.x + 100.0, 0.0)),
		"a hub has no skirt height")
	# Dungeon wall tops follow the wall's scale, floors their own.
	var mine: ZoneData = ZoneData.new()
	mine.load_file("cinderdeep_mines")
	var dm: Array[ShaderMaterial] = Surfaces.dungeon_materials(mine)
	check(is_equal_approx(float(dm[1].get_shader_parameter("top_scale")), float(dm[1].get_shader_parameter("side_scale"))),
		"wall tops use the wall scale")
	check(not is_equal_approx(float(dm[0].get_shader_parameter("top_scale")), float(dm[1].get_shader_parameter("top_scale"))),
		"and the mine's floor keeps its own")

	# Materials.
	var gm: ShaderMaterial = Surfaces.ground_material(bog, bog.geom.base, 3.0)
	check(gm.shader != null and gm.get_shader_parameter("base_tex") != null, "the ground material has its textures")
	check(is_equal_approx(float(gm.get_shader_parameter("water_level")), float(bw["level"])), "and knows the water level")
	var mm: ShaderMaterial = Surfaces.ground_material(meadow, 0.0, 3.0)
	check(float(mm.get_shader_parameter("water_level")) < -1000.0, "a dry zone has no shore band")
	var ground: Color = meadow.color("ground", Color.BLACK)
	var tint: Color = mm.get_shader_parameter("base_tint")
	check(tint.get_luminance() < ground.get_luminance() and tint.get_luminance() > 0.0, "the theme colour is darkened for the screen")

	# Built zones: terrain past the edge, water where the theme has it, textured sky and dungeons.
	for zid: String in ["emberglade", "duskmere_shore", "gloomfen_bog", "hollowmere_crypts"]:
		var z: ZoneData = ZoneData.new()
		z.load_file(zid)
		var root: Node3D = Node3D.new()
		get_root().add_child(root)
		ZoneBuilder.build(root, z)
		var we: WorldEnvironment = root.get_node_or_null("Environment") as WorldEnvironment
		if z.kind == "dungeon":
			# Phase 31: one MultiMesh per sector under each holder.
			var floor_mmi: MultiMeshInstance3D = _first_piece(root, "Floor")
			var walls: MultiMeshInstance3D = _first_piece(root, "Walls")
			check(floor_mmi != null and floor_mmi.material_override is ShaderMaterial, "%s: textured floor" % zid)
			check(walls != null and walls.material_override is ShaderMaterial, "%s: textured walls" % zid)
		else:
			check(we != null and we.environment.sky != null and we.environment.sky.sky_material is ShaderMaterial, "%s: the cloud sky" % zid)
			var terrain: MeshInstance3D = root.get_node_or_null("Terrain") as MeshInstance3D
			check(terrain != null and terrain.material_override is ShaderMaterial, "%s: textured terrain" % zid)
			if terrain != null:
				var box: AABB = terrain.get_aabb()
				check(box.position.x <= z.bounds.position.x - Surfaces.SKIRT + 1.0 and box.end.z >= z.bounds.end.y + Surfaces.SKIRT - 1.0,
					"%s: the ground reaches past the zone's edge" % zid)
			check((root.get_node_or_null("Water") != null) == not Surfaces.water(z).is_empty(), "%s: water only where the theme has it" % zid)
		root.free()


## Phase 29: dungeon architecture. The layout analysis is sound and repeatable, every dungeon gets its biome's
## style, and nothing a player can walk into stands more than REACH out from a wall (they keep 0.4 m off).
func _test_dungeon_architecture() -> void:
	section("dungeon architecture")
	var ids: Array[String] = ["cinderdeep_mines", "deathless_sanctum", "emberwyrm_lair", "gloomroot_caverns", "hollowmere_crypts",
		"mirefang_hollow", "obsidian_citadel", "rattlebone_warren", "stormspire_ruins", "sunken_bastion"]
	# What each style must build (MultiMesh names start with these).
	var expect: Dictionary = {"cinderdeep_mines": ["Frame", "Posts", "Plate", "Lanterns", "Rubble"],
		"deathless_sanctum": ["ArchP", "Pilasters", "Plinth", "Cornice", "Sconces", "Seal"],
		"emberwyrm_lair": ["Buttress", "Lintel", "Embers", "Rubble"], "gloomroot_caverns": ["Buttress", "Lintel", "Fungus"],
		"hollowmere_crypts": ["ArchP", "RibP", "Pilasters", "Plinth", "Cornice", "Sconces", "Flames", "GlowWall", "Seal"],
		"obsidian_citadel": ["ArchP", "Crystals", "Seal"], "stormspire_ruins": ["ArchR", "Plinth", "Rubble", "Seal"]}
	var bad_doors: Array[String] = []
	var bad_crossings: Array[String] = []
	for zid: String in ids:
		var z: ZoneData = ZoneData.new()
		z.load_file(zid)
		var d: DungeonGen = z.dungeon
		var p: Dictionary = DungeonArch.plan(d)
		var again: Dictionary = DungeonArch.plan(d)
		check(str(p["faces"]) == str(again["faces"]) and str(p["doors"]) == str(again["doors"])
			and str(p["crossings"]) == str(again["crossings"]), "%s: the same layout, the same pieces" % zid)
		check((p["doors"] as Array).size() >= d.rooms.size() - 1, "%s: a doorway for most rooms (%d doors, %d rooms)" % [zid, (p["doors"] as Array).size(), d.rooms.size()])
		for door: Dictionary in p["doors"] as Array[Dictionary]:
			var r: Dictionary = d.rooms[int(door["room"])]
			var s: int = int(door["side"])
			var line: int = [int(r["z"]) - 1, int(r["x"]) + int(r["w"]), int(r["z"]) + int(r["h"]), int(r["x"]) - 1][s]
			var at: Callable = func(t: int) -> bool:
				return d.solid[line * d.w + t] == 0 if s % 2 == 0 else d.solid[t * d.w + line] == 0
			var ok: bool = not at.call(int(door["start"]) - 1) and not at.call(int(door["start"]) + int(door["cells"])) and int(door["cells"]) <= DungeonArch.MAX_SPAN
			for t: int in range(int(door["start"]), int(door["start"]) + int(door["cells"])):
				ok = ok and at.call(t)
			if not ok:
				bad_doors.append("%s %s" % [zid, door])
		for c: Dictionary in p["crossings"] as Array[Dictionary]:
			var ax: int = int(c["axis"])
			var x0: int = int(c["x"])
			var z0: int = int(c["z"])
			var n: int = int(c["cells"])
			var open: Callable = func(k: int) -> bool:
				return d.solid[z0 * d.w + x0 + k] == 0 if ax == 0 else d.solid[(z0 + k) * d.w + x0] == 0
			var ok2: bool = not open.call(-1) and not open.call(n)
			for k: int in range(n):
				ok2 = ok2 and open.call(k)
			if not ok2:
				bad_crossings.append("%s %s" % [zid, c])
		var root: Node3D = Node3D.new()
		get_root().add_child(root)
		ZoneBuilder.build(root, z)
		var arch: Node3D = root.get_node_or_null("Architecture") as Node3D
		check(arch != null and arch.get_child_count() > 0, "%s: built its architecture" % zid)
		if arch != null:
			var names: Array[String] = []
			var pieces: int = 0
			for n2: Node in arch.get_children():
				names.append(str(n2.name))
				if n2 is MultiMeshInstance3D:
					pieces += (n2 as MultiMeshInstance3D).multimesh.instance_count
			for want: String in (expect.get(zid, []) as Array):
				check(names.any(func(nm: String) -> bool: return nm.begins_with(want)), "%s: has %s (%s)" % [zid, want, ", ".join(names)])
			check(pieces >= 100 and pieces <= 20000, "%s: %d pieces" % [zid, pieces])
			check(arch.find_children("*", "CollisionObject3D", true, false).is_empty(), "%s: the architecture is walk-through" % zid)
			# Phase 32: each kind of piece is one MultiMesh per sector it has pieces in (named kind_x_z).
			var kinds: Dictionary = {}
			for nm: String in names:
				kinds[_piece_kind(nm)] = true
			check(kinds.size() <= 40 and arch.get_child_count() <= 40 * _sectors(z.dungeon),
				"%s: a handful of kinds of piece (%d), split by sector (%d draw calls)" % [zid, kinds.size(), arch.get_child_count()])
		check(root.get_node_or_null("Halls") != null, "%s: corridor floors drawn apart from the rooms'" % zid)
		root.free()
	check(bad_doors.is_empty(), "every doorway is open across its width and walled on both hands %s" % str(bad_doors.slice(0, 3)))
	check(bad_crossings.is_empty(), "every corridor crossing is open across and walled at both ends %s" % str(bad_crossings.slice(0, 3)))
	# Nothing below head height stands more than REACH from its wall: pieces built against a wall (reaching +z),
	# and pieces built across a gap (the jambs reach in from x = +-span/2, and the thickness through it).
	var wall_pieces: Dictionary = {"plinth": DungeonArch._plinth_mesh(4.0), "pilaster": DungeonArch._pilaster_mesh(), "post": DungeonArch._post_mesh(),
		"sconce": DungeonArch._sconce_mesh(), "lantern": DungeonArch._lantern_mesh(), "fungus": DungeonArch._fungus_mesh(),
		"cornice": DungeonArch._cornice_mesh(4.0), "plate": DungeonArch._plate_mesh(4.0)}
	for v: int in range(4):
		wall_pieces["buttress%d" % v] = DungeonArch._buttress_mesh(v)
	for v: int in range(3):
		wall_pieces["rubble%d" % v] = DungeonArch._rubble_mesh(v)
	var far: Array[String] = []
	for key: String in wall_pieces.keys():
		var reach: float = _reach_below_head(wall_pieces[key] as Mesh, 0.0)
		if reach > DungeonArch.REACH + 0.001:
			far.append("%s %.2f" % [key, reach])
	for cells: int in range(1, DungeonArch.MAX_SPAN + 1):
		var span: float = float(cells) * 4.0
		# Door pieces stand in the corridor's mouth: nothing below head height on the room's side (z > 0).
		var door_pieces: Array[Mesh] = [DungeonArch._arch_mesh(span, true, 0.56), DungeonArch._arch_mesh(span, false, 0.56),
			DungeonArch._lintel_mesh(span), DungeonArch._frame_mesh(span)]
		for i: int in range(door_pieces.size()):
			var shift: float = -0.23 if i == 3 else 0.0  # the mine's frame is placed 0.23 m into the corridor
			var reach2: float = _reach_below_head(door_pieces[i], span * 0.5, true)
			var room_side: float = _reach_below_head(door_pieces[i], 0.0) + shift
			if reach2 > DungeonArch.REACH + 0.001 or room_side > 0.001:
				far.append("a %d-cell door piece %d: %.2f in, %.2f on the room side" % [cells, i, reach2, room_side])
		for m: Mesh in [DungeonArch._arch_mesh(span, true, 0.5, true), DungeonArch._arch_mesh(span, false, 0.5, true), DungeonArch._frame_mesh(span)]:
			var reach3: float = _reach_below_head(m, span * 0.5, true)
			if reach3 > DungeonArch.REACH + 0.001:
				far.append("a %d-cell corridor piece %.2f" % [cells, reach3])
	check(far.is_empty(), "nothing below head height stands more than %.2f m from a wall %s" % [DungeonArch.REACH, str(far)])
	# A seal only where the biome asks for one, and the mine has none.
	var mine: ZoneData = ZoneData.new()
	mine.load_file("cinderdeep_mines")
	check(str(DungeonArch.settings(mine).get("style", "")) == "timber" and str(DungeonArch.settings(mine).get("seal", "x")) == "", "the mine is timbered, with no seal")


## Phase 71: the modelled kits. Each biome's kit has what its style asks for, and every piece keeps the clearances the
## generated ones keep, so what a player sees is still what the server blocks.
func _test_dungeon_kits() -> void:
	section("dungeon kits")
	const DungeonKit := preload("res://scripts/world/dungeon_kit.gd")
	var envs: Dictionary = JSON.parse_string(FileAccess.get_file_as_string("res://data/environments.json")) as Dictionary
	var masonry: Array[String] = ["arch1", "arch2", "arch3", "rib1", "rib2", "rib3", "plinth", "cornice", "cornice_hall", "pilaster", "column",
		"pedestal", "corbel", "boss", "stairs", "panel", "leaf_l", "leaf_r", "statue_a", "statue_b"]
	var need: Dictionary = {"masonry": masonry,
		"timber": ["arch1", "arch2", "arch3", "post", "plate", "column", "pedestal", "corbel", "stairs", "panel", "leaf_l", "leaf_r", "rubble0", "rubble1", "rubble2", "statue_a", "statue_b"],
		"rock": ["arch1", "arch2", "arch3", "column0", "column1", "column2", "column3", "buttress0", "buttress1", "buttress2", "buttress3", "pedestal",
			"stairs", "panel", "rubble0", "rubble1", "rubble2", "statue_a", "statue_b"]}
	var r: float = 4.0 * 0.15625
	var most: float = DungeonArch.REACH + 0.001
	var kits: Dictionary = {}
	var bad: Array[String] = []
	for biome: String in (envs["biomes"] as Dictionary).keys():
		var arch: Dictionary = ((envs["biomes"] as Dictionary)[biome] as Dictionary).get("architecture", {}) as Dictionary
		var kit: String = str(arch.get("kit", ""))
		if kit == "" or kits.has(kit):
			continue
		kits[kit] = true
		var have: Dictionary = DungeonKit.pieces(kit)
		var total: int = 0
		for name: String in need[str(arch.get("style", "masonry"))] as Array:
			if not have.has(name):
				bad.append("%s has no %s" % [kit, name])
		for name: String in have.keys():
			var m: Mesh = have[name] as Mesh
			var box: AABB = m.get_aabb()
			for si: int in range(m.get_surface_count()):
				var arrays: Array = m.surface_get_arrays(si)
				total += (arrays[Mesh.ARRAY_INDEX] as PackedInt32Array).size() / 3
				if arrays[Mesh.ARRAY_COLOR] == null or arrays[Mesh.ARRAY_TEX_UV] == null:
					bad.append("%s %s has no paint" % [kit, name])
			if name.begins_with("arch"):
				var half: float = float(name.right(1).to_int()) * 2.0
				# The mine's frame is placed 0.23 m into the corridor.
				var room_side: float = _reach_below_head(m, 0.0) - (0.23 if str(arch.get("style", "")) == "timber" else 0.0)
				if _reach_below_head(m, half, true) > most or room_side > 0.001:
					bad.append("%s %s: %.2f in, %.2f on the room's side" % [kit, name, _reach_below_head(m, half, true), room_side])
			elif name.begins_with("rib"):
				if _reach_below_head(m, float(name.right(1).to_int()) * 2.0, true) > most:
					bad.append("%s %s: %.2f in" % [kit, name, _reach_below_head(m, float(name.right(1).to_int()) * 2.0, true)])
			elif name.begins_with("column"):
				var reach: Vector2 = _radial_below_head(m)
				if not is_finite(reach.x) or reach.y > r + most or reach.x < r * 0.85:  # (infinite: it does not come down to the floor)
					bad.append("%s %s: %.2f..%.2f" % [kit, name, reach.x, reach.y])
			elif name == "pedestal":
				if _radial_below_head(m).y > r + most or _radial_below_head(m, 0.1).y < r:
					bad.append("%s pedestal: %.2f, foot %.2f" % [kit, _radial_below_head(m).y, _radial_below_head(m, 0.1).y])
			elif name.begins_with("statue"):
				if _radial_below_head(m, 6.0).y > r + most or box.position.y < -0.05 or box.end.y > 3.3:
					bad.append("%s %s: %.2f out, %s" % [kit, name, _radial_below_head(m, 6.0).y, box])
			elif name == "stairs":
				if box.position.x < -DungeonArch.STAIR_LONG - 0.06 or box.end.x > DungeonArch.STAIR_LONG + 0.06 or absf(box.position.z) > DungeonArch.STAIR_WIDE + 0.06 \
						or box.end.z > DungeonArch.STAIR_WIDE + 0.06 or box.end.y < DungeonArch.CEILING - 0.05:
					bad.append("%s stairs: %s" % [kit, box])
			elif name == "boss":
				if box.position.y < DungeonArch.HEAD + 1.0:
					bad.append("%s boss hangs to %.2f" % [kit, box.position.y])
			elif _reach_below_head(m, 0.0) > most:
				bad.append("%s %s: %.2f" % [kit, name, _reach_below_head(m, 0.0)])
			if name in ["leaf_l", "leaf_r"] and (box.size.x > 4.0 - DungeonArch.HINGE or absf(box.get_center().x) > 2.0):
				bad.append("%s %s is %.2f wide" % [kit, name, box.size.x])
			# Only what is meant to glows (glTF counts v from the top, so a kit written wrongly would light every stone).
			var lit: int = 0
			var paint: Variant = m.surface_get_arrays(0)[Mesh.ARRAY_TEX_UV]
			var uvs: PackedVector2Array = paint if paint != null else PackedVector2Array()  # (none is reported above)
			for q: Vector2 in uvs:
				lit += 1 if q.y > 0.5 else 0
			if lit * 3 > uvs.size():
				bad.append("%s %s glows all over" % [kit, name])
		if total > 40000:
			bad.append("%s has %d triangles" % [kit, total])
	check(kits.size() == 7 and bad.is_empty(), "%d kits have every piece their style needs, in the generated pieces' clearances %s" % [kits.size(), str(bad)])
	var crypt: Dictionary = {"kit": "crypt"}
	check(DungeonKit.piece(crypt, 4.0, "arch1") != null and DungeonKit.piece(crypt, 2.0, "arch1") == null and DungeonKit.piece({}, 4.0, "arch1") == null
		and DungeonKit.piece(crypt, 4.0, "no_such") == null, "a kit's piece is used only where it fits")
	# What only the kits have, as placed.
	for zid: String in ["hollowmere_crypts", "sunken_bastion", "deathless_sanctum", "obsidian_citadel", "cinderdeep_mines", "gloomroot_caverns", "emberwyrm_lair"]:
		var z: ZoneData = ZoneData.new()
		z.load_file(zid)
		var d: DungeonGen = z.dungeon
		var a: Dictionary = DungeonArch.settings(z)
		var p: Dictionary = DungeonArch.plan(d)
		var leaves: Dictionary = DungeonArch.leaf_faces(d, p, a)
		var panels: Array[Vector3i] = DungeonArch.panel_faces(d, p, a)
		var faces: Dictionary = {}
		for f: Vector3i in p["faces"] as Array[Vector3i]:
			faces[f] = true
		var ok: bool = true
		for f: Vector3i in leaves.keys():
			ok = ok and faces.has(f) and int((p["room_of"] as PackedInt32Array)[f.y * d.w + f.x]) < 0
		for f: Vector3i in panels:
			ok = ok and int((p["room_of"] as PackedInt32Array)[f.y * d.w + f.x]) >= 0 and not leaves.has(f)
		var root: Node3D = Node3D.new()
		get_root().add_child(root)
		ZoneBuilder.build(root, z)
		var n: Dictionary = {}
		for c: Node in (root.get_node("Architecture") as Node3D).get_children():
			if c is MultiMeshInstance3D:
				var k: String = _piece_kind(str(c.name))
				n[k] = int(n.get(k, 0)) + (c as MultiMeshInstance3D).multimesh.instance_count
		var doors: bool = str(a.get("style", "")) != "rock"
		check(ok and leaves.is_empty() != doors and int(n.get("LeafL", 0)) + int(n.get("LeafR", 0)) == leaves.size() and not panels.is_empty()
			and int(n.get("Panels", 0)) == panels.size() and int(n.get("Stairs", 0)) == z.zone_lines().size() and not n.has("Statues"),
			"%s: %d door leaves on corridor walls, %d carvings in rooms, a stair at the way out" % [zid, leaves.size(), panels.size()])
		check(root.find_children("ZoneLine_*", "MeshInstance3D", true, false).size() == z.zone_lines().size()
			and root.find_children("ZoneVeil_*", "MeshInstance3D", true, false).size() == z.zone_lines().size(), "%s: the way out glows on both sides" % zid)
		root.free()


## How far a piece reaches below head height (its triangles clipped at HEAD, so a sloping edge counts where
## it passes under): for a piece against a wall (half_span 0) its greatest z; for one across a gap, the
## furthest it reaches in from the gap's sides, and unless across_only, out through its thickness too.
func _reach_below_head(m: Mesh, half_span: float, across_only: bool = false) -> float:
	var worst: float = 0.0
	for si: int in range(m.get_surface_count()):
		var arrays: Array = m.surface_get_arrays(si)
		var verts: PackedVector3Array = arrays[Mesh.ARRAY_VERTEX]
		var idx: PackedInt32Array = arrays[Mesh.ARRAY_INDEX] if arrays[Mesh.ARRAY_INDEX] != null else PackedInt32Array()
		var count: int = idx.size() if not idx.is_empty() else verts.size()
		for t: int in range(0, count - 2, 3):
			var tri: Array[Vector3] = []
			for k: int in range(3):
				tri.append(verts[idx[t + k]] if not idx.is_empty() else verts[t + k])
			var pts: Array[Vector3] = []
			for k: int in range(3):
				var p0: Vector3 = tri[k]
				var p1: Vector3 = tri[(k + 1) % 3]
				if p0.y < DungeonArch.HEAD:
					pts.append(p0)
				if (p0.y < DungeonArch.HEAD) != (p1.y < DungeonArch.HEAD):
					pts.append(p0.lerp(p1, (DungeonArch.HEAD - p0.y) / (p1.y - p0.y)))
			# A piece spanning the walkway's middle below head height blocks the whole gap.
			if half_span > 0.0 and pts.size() >= 2:
				var lo: float = INF
				var hi: float = -INF
				for v: Vector3 in pts:
					lo = minf(lo, v.x)
					hi = maxf(hi, v.x)
				if lo < 0.0 and hi > 0.0:
					worst = maxf(worst, half_span)
			for v: Vector3 in pts:
				if half_span <= 0.0:
					worst = maxf(worst, v.z)
				elif across_only:
					worst = maxf(worst, half_span - absf(v.x))
				else:
					worst = maxf(worst, maxf(half_span - absf(v.x), absf(v.z)))
	return worst


## A floor of each kind of place a delve leads to (8 rooms, seed 4242), as test_delves.cpp has it from the server.
## How the halls lie, as server/tests/test_halls.cpp has it.
const PINNED_HOMES: Dictionary = {"garret": 253090493, "cottage": 3712667081, "townhouse": 2323428292}  # (server/tests/test_homes.cpp)
const PINNED_HALLS: Dictionary = {"lodge": 2948542986, "great_hall": 4086916673, "keep": 1536497388}
const PINNED_DELVES: Dictionary = {
	"bonewright_cellars": 3320540570,
	"drowned_galleries": 584547164,
	"old_slagworks": 132779189,
	"hungry_roots": 132779189,
	"whispering_chapel": 3152517957,
	"beast_pits": 132779189,
	"black_stockade": 1033598846,
	"red_muster": 2926111130,
}


## Phase 76: the same with a vault behind the keeper's room: the same seed, as test_delves.cpp has it from the server.
const PINNED_VAULTS: Dictionary = {
	"bonewright_cellars": 3950314361,
	"drowned_galleries": 935926848,
	"old_slagworks": 1513130527,
	"hungry_roots": 1513130527,
	"whispering_chapel": 2121340869,
	"beast_pits": 1513130527,
	"black_stockade": 3773934041,
	"red_muster": 2339864033,
}


## Phase 30: the layout hashes the server pins (server/tests/test_world.cpp "layout hashes pinned for the
## client"); a dungeon the two sides furnish differently fails on both.
const PINNED_LAYOUTS: Dictionary = {
	"cinderdeep_mines": 1437422251, "deathless_sanctum": 2042300537, "emberwyrm_lair": 3130560777, "gloomroot_caverns": 4219443024,
	"hollowmere_crypts": 918391351, "mirefang_hollow": 1769175475, "obsidian_citadel": 2808755050, "rattlebone_warren": 3283761421,
	"stormspire_ruins": 3286878913, "sunken_bastion": 3240801332,
}


## Phase 31: the follow camera keeps inside a dungeon's rooms, every floor and wall piece is lit by at most
## the 8 lights the Compatibility renderer gives a mesh, and the boss room's columns carry its lights.
func _test_dungeon_camera_and_light() -> void:
	section("dungeon camera and light")
	var d: DungeonGen = DungeonGen.new()
	d.seed_value = 12345
	d.rooms_wanted = 10
	d.generate()
	# From the middle of the boss room, straight back toward each wall: the camera stops short of it, with
	# room to spare, and never closer than the least distance; above the walls nothing stops it.
	var c2: Vector2 = d.room_center(d.boss)
	var head: Vector3 = Vector3(c2.x, CameraRig.HEAD, c2.y)
	var half: float = float(int(d.rooms[d.boss]["w"])) * d.cell * 0.5
	var bad: Array[String] = []
	for k: int in range(4):
		var back: Vector3 = Vector3(float(DungeonArch.DX[k]), 0.0, float(DungeonArch.DZ[k]))
		var got: float = CameraRig.clear_distance(d, head, back, 60.0)
		# The room is open at least to its walls (a corridor may carry the camera further on).
		if got < half - CameraRig.WALL_CLEARANCE - 0.21 or got >= 60.0:
			bad.append("side %d: %.2f (walls at %.2f)" % [k, got, half])
		if CameraRig._blocked(d, head + back * got) or not CameraRig._blocked(d, head + back * (got + 0.2001)):
			bad.append("side %d: not just short of a wall at %.2f" % [k, got])
	check(bad.is_empty(), "the camera stops just short of the walls around the boss room %s" % str(bad))
	check(is_equal_approx(CameraRig.clear_distance(d, head, Vector3.BACK, 3.0), 3.0), "a camera with room keeps its distance")
	var up: Vector3 = Vector3(1.0, 1.0, 0.0).normalized()
	check(CameraRig.clear_distance(d, Vector3(c2.x, CameraRig.WALL_TOP + 1.0, c2.y), up, 80.0) == 80.0, "above the walls nothing stops the camera")
	# Backed against a wall, the camera stays at the head rather than going into the wall.
	var hug: Vector3 = head + Vector3(float(DungeonArch.DX[1]), 0.0, float(DungeonArch.DZ[1])) * (CameraRig.clear_distance(d, head,
		Vector3(float(DungeonArch.DX[1]), 0.0, float(DungeonArch.DZ[1])), 60.0))
	var into: Vector3 = Vector3(float(DungeonArch.DX[1]), 0.0, float(DungeonArch.DZ[1]))
	var close: float = CameraRig.clear_distance(d, hug, into, 7.0)
	check(close < 0.2 and not CameraRig._blocked(d, hug + into * close), "backed against a wall, the camera stays out of it (%.2f)" % close)
	check(CameraRig.ease_reach(7.0, 3.0, 0.016) == 3.0 and is_equal_approx(CameraRig.ease_reach(3.0, 7.0, 0.1), 3.0 + CameraRig.EASE_OUT * 0.1)
		and CameraRig.ease_reach(6.9, 7.0, 1.0) == 7.0, "the camera pulls in at once and eases back out")
	# Built dungeons: the light budget per piece, and the boss room's columns lit.
	var over: Array[String] = []
	var lit_boss: int = 0
	for zid: String in ["cinderdeep_mines", "deathless_sanctum", "emberwyrm_lair", "gloomroot_caverns", "hollowmere_crypts",
			"mirefang_hollow", "obsidian_citadel", "rattlebone_warren", "stormspire_ruins", "sunken_bastion"]:
		var z: ZoneData = ZoneData.new()
		z.load_file(zid)
		var root: Node3D = Node3D.new()
		get_root().add_child(root)
		ZoneBuilder.build(root, z)
		var lights: Array[OmniLight3D] = []
		for n: Node in root.find_children("*", "OmniLight3D", true, false):
			lights.append(n as OmniLight3D)
		var pieces: int = 0
		# Phase 32: the ceiling and the architecture's pieces too (split by sector like the floors).
		for holder: String in ["Floor", "Halls", "Walls", "Ceiling", "Architecture"]:
			var hn: Node = root.get_node_or_null(holder)
			if hn == null:
				over.append("%s: no %s" % [zid, holder])
				continue
			for mmi: Node in hn.get_children():
				if not (mmi is MultiMeshInstance3D):
					continue
				var box: AABB = _piece_box(mmi as MultiMeshInstance3D)
				if box.size == Vector3.ZERO:
					over.append("%s %s: no bounds" % [zid, mmi.name])
				var reach: int = _lights_reaching(box, lights)
				pieces += 1
				if reach > 8:
					over.append("%s %s: %d lights" % [zid, mmi.name, reach])
		if pieces < 4:
			over.append("%s: only %d pieces" % [zid, pieces])
		var fp: MultiMeshInstance3D = _first_piece(root, "Floor")
		var wp: MultiMeshInstance3D = _first_piece(root, "Walls")
		var fl: ShaderMaterial = fp.material_override as ShaderMaterial if fp != null else null
		var wl: ShaderMaterial = wp.material_override as ShaderMaterial if wp != null else null
		if fl == null or wl == null or fl.shader.resource_path != "res://shaders/dungeon_floor.gdshader" \
				or wl.shader.resource_path != "res://shaders/dungeon.gdshader":
			over.append("%s: floor %s, walls %s" % [zid, fl.shader.resource_path if fl != null else "none",
				wl.shader.resource_path if wl != null else "none"])
		var boss_columns: int = 0
		for q: Dictionary in z.dungeon.pillars:
			if int(q["room"]) == z.dungeon.boss and int(q["kind"]) == DungeonGen.PILLAR_COLUMN:
				boss_columns += 1
		var col_lights: int = root.find_children("ColumnLight*", "OmniLight3D", true, false).size()
		var kind: String = str(DungeonArch.settings(z).get("lights", "torch"))
		check(col_lights == (boss_columns if kind != "" else 0), "%s: a light on each of the boss room's %d columns (%d)" % [zid, boss_columns, col_lights])
		var dais_lights: int = root.find_children("DaisLight*", "OmniLight3D", true, false).size()
		check(dais_lights == (1 if z.dungeon.has_dais and kind != "" else 0), "%s: a light over the dais where there is one (%d)" % [zid, dais_lights])
		if col_lights > 0:
			lit_boss += 1
		root.free()
	check(over.is_empty(), "no floor, wall, ceiling or architecture piece is reached by more than 8 lights, and only walls fade %s" % str(over.slice(0, 4)))
	# The fade's globals are declared (a shader naming an undeclared global fails to compile).
	check(["occlude_eye", "occlude_at", "occlude_on"].all(func(g: String) -> bool: return ProjectSettings.has_setting("shader_globals/" + g)),
		"the fade's shader globals are declared in project.godot")
	check(lit_boss >= 7, "most boss rooms have lit columns (%d)" % lit_boss)
	# The counting itself: nine lights around a piece away from the world's origin are all counted, and one
	# beyond its range is not (MultiMesh bounds are empty without a renderer, so pieces are measured from
	# their instances).
	var probe_parent: Node3D = Node3D.new()
	get_root().add_child(probe_parent)
	var probe_at: Array[Vector3] = [Vector3(202.0, 0.0, -148.0), Vector3(206.0, 0.0, -144.0)]
	var probe_mesh: BoxMesh = BoxMesh.new()
	probe_mesh.size = Vector3(4.0, 6.0, 4.0)
	ZoneBuilder._multimesh(probe_parent, "Probe", probe_mesh, null, probe_at, 3.0)
	var probe: AABB = _piece_box(probe_parent.get_child(0) as MultiMeshInstance3D)
	check(probe.position.is_equal_approx(Vector3(200.0, 0.0, -150.0)) and probe.size.is_equal_approx(Vector3(8.0, 6.0, 8.0)),
		"a piece's bounds are where its instances were placed (%s)" % str(probe))
	probe_parent.free()
	var ring: Array[OmniLight3D] = []
	for k: int in range(10):
		var l: OmniLight3D = OmniLight3D.new()
		l.omni_range = 5.0
		# Diagonally off a corner: 6.4 m from it (past a 5 m sphere), but the light's 5 m cube overlaps it.
		l.position = probe.end + Vector3(4.5, -3.0 + 0.1 * float(k), 4.5) if k < 9 else probe.get_center() + Vector3(30.0, 0.0, 0.0)
		get_root().add_child(l)
		ring.append(l)
	check(_lights_reaching(probe, ring) == 9, "the light count pairs lights with a piece as the renderer does, by their bounds (%d)" % _lights_reaching(probe, ring))
	for l: OmniLight3D in ring:
		l.free()
	# Low column fixtures fit the column's envelope at the smallest, shipped and largest cells.
	var low_over: Array[String] = []
	for cell: float in [1.0, 4.0, 16.0]:
		var rc: float = cell * 0.15625
		for kind2: String in ["fungus", "ember"]:
			var m: Mesh = DungeonArch._fungus_mesh() if kind2 == "fungus" else DungeonArch._rubble_mesh(2)
			var k2: float = DungeonArch.low_fixture_scale(m, rc, rc + DungeonArch.REACH - 0.01)
			var got: float = DungeonArch.low_fixture_reach(m, rc, k2)
			if got > rc + DungeonArch.REACH or (cell == 4.0 and k2 < 0.5):
				low_over.append("cell %d %s: %.2f at %.2f" % [int(cell), kind2, got, k2])
	check(low_over.is_empty(), "fungus and embers on a column stay within its circle and %.2f m %s" % [DungeonArch.REACH, str(low_over)])


## Phase 32: every room and corridor has a ceiling at the walls' tops, what hangs from it stays well above
## the player's head and spans each room wall to wall, the columns carry it, and the camera, the dais light
## and anything falling from the sky keep below it.
func _test_dungeon_ceilings() -> void:
	section("dungeon ceilings")
	const Effects := preload("res://scripts/world/effects.gd")
	var kinds: Dictionary = {"masonry": "ribs", "timber": "beams", "rock": "rock", "none": "flat"}
	var defaults_ok: bool = true
	for style: String in kinds.keys():
		defaults_ok = defaults_ok and DungeonArch.ceiling_kind({"style": style}) == kinds[style]
	check(defaults_ok and DungeonArch.ceiling_kind({"style": "rock", "ceiling": "none"}) == "none"
		and DungeonArch.ceiling_kind({"ceiling": "dome"}) == "ribs", "each style hangs its own ceiling unless the biome names one")
	var low: float = DungeonArch.CEILING - DungeonArch.CEILING_TRIM
	check(DungeonArch.ceiling_low({"style": "masonry"}) == low and DungeonArch.ceiling_low({"style": "timber"}) == low
		and DungeonArch.ceiling_low({"style": "rock"}) == DungeonArch.CEILING and DungeonArch.ceiling_low({"ceiling": "none"}) == INF,
		"the camera keeps below ribs and beams, the slab elsewhere, and nothing with no ceiling")
	# What hangs stays between the ceiling and well above head height; the columns reach up to carry it.
	var hang: Array[String] = []
	for span: float in [4.0, 16.0, 32.0]:
		for m: Mesh in [DungeonArch._ceiling_rib_mesh(span), DungeonArch._ceiling_beam_mesh(span)]:
			var b: AABB = m.get_aabb()
			if b.position.y < low - 0.001 or b.end.y > DungeonArch.CEILING + 0.06 or not is_equal_approx(b.size.x, span):
				hang.append("a %d m rib or beam %s" % [int(span), str(b)])
	for v: int in range(4):
		var b: AABB = DungeonArch._stalactites_mesh(v).get_aabb()
		if b.position.y < DungeonArch.CEILING - DungeonArch.STALACTITE_MAX - 0.001 or b.position.y < DungeonArch.HEAD + 1.0:
			hang.append("stalactites %d reach down to %.2f" % [v, b.position.y])
	for style: String in ["masonry", "timber", "rock"]:
		var top: float = DungeonArch._column_mesh(style, 0.625, 1).get_aabb().end.y
		if absf(top - DungeonArch.CEILING) > 0.01:
			hang.append("a %s column tops out at %.2f" % [style, top])
	check(hang.is_empty(), "ribs and beams hang %.2f m, stalactites at most %.1f, and columns meet the ceiling %s"
		% [DungeonArch.CEILING_TRIM, DungeonArch.STALACTITE_MAX, str(hang)])
	check(DungeonArch.DAIS_LIGHT_HEIGHT < low - 0.1, "the dais light hangs below the ribs and beams")
	# The camera: at its usual pitch and distance it fits under the ribs; pitched steeply over the player it
	# pulls in until it does, and stops just short of them.
	check(CameraRig.HEAD + 7.0 * sin(0.35) + CameraRig.WALL_CLEARANCE < low, "the usual camera fits under a ribbed ceiling")
	var d: DungeonGen = DungeonGen.new()
	d.seed_value = 12345
	d.rooms_wanted = 10
	d.generate()
	var c2: Vector2 = d.room_center(d.boss)
	var head: Vector3 = Vector3(c2.x, CameraRig.HEAD, c2.y)
	var steep: Vector3 = Vector3(0.0, sin(1.3), cos(1.3))
	var t: float = CameraRig.clear_distance(d, head, steep, 25.0, low)
	var y: float = head.y + steep.y * t
	check(y + CameraRig.WALL_CLEARANCE <= low and head.y + steep.y * (t + 0.2001) + CameraRig.WALL_CLEARANCE > low,
		"a steep camera pulls in to just under the ceiling (%.2f m, at %.2f)" % [t, y])
	check(CameraRig.clear_distance(d, head, steep, 25.0) > t, "without a ceiling the same camera stands further out")
	check(Effects.sky_rise(14.0, INF, 0.0) == 14.0 and is_equal_approx(Effects.sky_rise(14.0, low, 0.0), low - 0.3)
		and Effects.sky_rise(14.0, low, 4.0) == 2.0, "bolts and meteors start under a dungeon's ceiling, from at least 2 m")
	# Built: every open cell is roofed, in the ceiling's own shader, and each style hangs its pieces.
	var bad: Array[String] = []
	var want_kind: Dictionary = {"ribs": "CeilingRibs", "beams": "CeilingBeams", "rock": "Stalactites"}
	for zid: String in ["cinderdeep_mines", "gloomroot_caverns", "hollowmere_crypts", "obsidian_citadel", "stormspire_ruins"]:
		var z: ZoneData = ZoneData.new()
		z.load_file(zid)
		var root: Node3D = Node3D.new()
		get_root().add_child(root)
		ZoneBuilder.build(root, z)
		var open: int = 0
		for s: int in z.dungeon.solid:
			if s == 0:
				open += 1
		var roofed: int = 0
		var slab: ShaderMaterial = null
		var ceil_node: Node = root.get_node_or_null("Ceiling")
		for n: Node in (ceil_node.get_children() if ceil_node != null else []):
			var mmi: MultiMeshInstance3D = n as MultiMeshInstance3D
			var sm: ShaderMaterial = mmi.material_override as ShaderMaterial if mmi != null else null
			if sm == null or sm.shader.resource_path != "res://shaders/dungeon_ceiling.gdshader" or float(sm.get_shader_parameter("ceiling_cut")) != DungeonArch.CEILING:
				bad.append("%s: ceiling piece %s is not in the ceiling's shader" % [zid, n.name])
				continue
			roofed += mmi.multimesh.instance_count
			slab = sm
		if roofed != open or slab == null:
			bad.append("%s: %d of %d cells roofed" % [zid, roofed, open])
		var kind: String = DungeonArch.ceiling_kind(DungeonArch.settings(z))
		var hung: int = 0
		var arch: Node = root.get_node_or_null("Architecture")
		for n: Node in (arch.get_children() if arch != null else []):
			if not str(n.name).begins_with(str(want_kind.get(kind, "-"))):
				continue
			var mmi: MultiMeshInstance3D = n as MultiMeshInstance3D
			var hm: ShaderMaterial = mmi.material_override as ShaderMaterial if mmi != null else null
			if hm == null or hm.shader.resource_path != "res://shaders/dungeon_ceiling_trim.gdshader":
				bad.append("%s: %s is not in the hung pieces' shader" % [zid, n.name])
			else:
				hung += 1
		if hung == 0:
			bad.append("%s: no %s hung from the ceiling" % [zid, kind])
		for l: Node in root.find_children("DaisLight*", "OmniLight3D", true, false):
			if (l as Node3D).global_position.y >= DungeonArch.ceiling_low(DungeonArch.settings(z)):
				bad.append("%s: the dais light is in the ceiling" % zid)
		# Where each piece goes (MultiMesh transforms are not kept without a renderer, so from the builder):
		# ribs and beams end at the room's walls, stalactites hang over open cells.
		var a: Dictionary = DungeonArch.settings(z)
		var p: Dictionary = DungeonArch.plan(z.dungeon)
		var room_of: PackedInt32Array = p["room_of"]
		var groups: Dictionary = {}
		DungeonArch._ceiling(groups, z.dungeon, p, a, DungeonArch._materials(z, a, slab))
		var placed: int = 0
		for key: String in groups.keys():
			for xf: Transform3D in groups[key]["at"] as Array[Transform3D]:
				placed += 1
				var cell_of: Callable = func(q: Vector3) -> Vector2i:
					return Vector2i(floori((q.x - z.dungeon.origin.x) / z.dungeon.cell), floori((q.z - z.dungeon.origin.y) / z.dungeon.cell))
				if key.begins_with("Stalactites"):
					var c: Vector2i = cell_of.call(xf.origin)
					if not DungeonArch._open(z.dungeon, c.x, c.y):
						bad.append("%s: stalactites over rock at %s" % [zid, str(c)])
					continue
				var cells: int = int(key.trim_prefix("CeilingRibs").trim_prefix("CeilingBeams"))
				var half: Vector3 = xf.basis.x.normalized() * float(cells) * z.dungeon.cell * 0.5
				var mid: Vector2i = cell_of.call(xf.origin - xf.basis.x.normalized() * 0.01)
				var room: int = room_of[mid.y * z.dungeon.w + mid.x]
				for sg: float in [-1.0, 1.0]:
					var inside: Vector2i = cell_of.call(xf.origin + half * sg - half.normalized() * sg * 0.1 - xf.basis.z.normalized() * 0.01)
					var past: Vector2i = cell_of.call(xf.origin + half * sg + half.normalized() * sg * 0.1 - xf.basis.z.normalized() * 0.01)
					var in_room: bool = room_of[inside.y * z.dungeon.w + inside.x] == room
					var beyond: bool = not DungeonArch._open(z.dungeon, past.x, past.y) or room_of[past.y * z.dungeon.w + past.x] != room
					if room < 0 or not in_room or not beyond:
						bad.append("%s: a %s end at %s is not at its room's wall" % [zid, key, str(xf.origin + half * sg)])
		if placed == 0:
			bad.append("%s: nothing hung" % zid)
		root.free()
	check(bad.is_empty(), "every open cell is roofed, each style hangs its own pieces where they belong %s" % str(bad.slice(0, 4)))


## Phase 32: an architecture piece's kind, from its name (kind_x_z, by sector).
static func _piece_kind(n: String) -> String:
	var parts: PackedStringArray = n.split("_")
	if parts.size() >= 3 and parts[-1].is_valid_int() and parts[-2].is_valid_int():
		return "_".join(parts.slice(0, parts.size() - 2))
	return n


## Phase 32: how many layout sectors a dungeon spans.
static func _sectors(d: DungeonGen) -> int:
	var span: float = float(d.sector) * d.cell
	return maxi(1, ceili(float(d.w) * d.cell / span) * ceili(float(d.h) * d.cell / span))


## Phase 31: the first MultiMesh piece under a dungeon's Floor, Halls or Walls holder, or null.
static func _first_piece(root: Node, holder: String) -> MultiMeshInstance3D:
	var h: Node = root.get_node_or_null(holder)
	return h.get_child(0) as MultiMeshInstance3D if h != null and h.get_child_count() > 0 else null


## Phase 31: a MultiMesh piece's bounds in the world, as the builder placed its instances (without a renderer
## a MultiMesh reports identity transforms and empty bounds).
static func _piece_box(mmi: MultiMeshInstance3D) -> AABB:
	return mmi.global_transform * (mmi.get_meta("bounds", AABB()) as AABB)


## How many of the lights the renderer pairs with a box: as Godot does, those whose own bounds (a cube
## reaching the light's range each way, scaled with the light) overlap it.
static func _lights_reaching(box: AABB, lights: Array[OmniLight3D]) -> int:
	var n: int = 0
	for l: OmniLight3D in lights:
		var reach: float = l.omni_range * absf(l.global_basis.get_scale().x)
		if AABB(l.global_position - Vector3.ONE * reach, Vector3.ONE * reach * 2.0).intersects(box):
			n += 1
	return n


## Phase 30: the furnishing matches the server's, and what the client draws of it stays within what the
## server blocks (columns and statues) or lifts (the dais).
func _test_dungeon_rooms() -> void:
	section("dungeon rooms")
	var d: DungeonGen = DungeonGen.new()
	d.seed_value = 12345
	d.rooms_wanted = 10
	d.generate()
	var plain: int = d.hash_value()
	d.columns = 100
	d.alcoves = 50
	d.dais = true
	d.generate()
	check(plain == 3734157024 and d.hash_value() == 4086022425, "the furnished golden layout matches the server (got %d)" % d.hash_value())
	# The same settings furnish the same way, in another instance and when generated again.
	var twin: DungeonGen = DungeonGen.new()
	twin.seed_value = 12345
	twin.rooms_wanted = 10
	twin.columns = 100
	twin.alcoves = 50
	twin.dais = true
	twin.generate()
	var first: String = str(d.pillars)
	d.generate()
	check(str(twin.pillars) == first and str(d.pillars) == first and twin.hash_value() == d.hash_value(),
		"the same settings furnish the same way, in another instance and generated again")
	# The smallest boss room (sector 8, six cells) still gets its columns, as on the server.
	var small: DungeonGen = DungeonGen.new()
	small.seed_value = 77
	small.rooms_wanted = 6
	small.sector = 8
	small.min_room = 3
	small.max_room = 6
	small.corridor = 1
	small.columns = 100
	small.generate()
	var boss_cols: int = 0
	for q: Dictionary in small.pillars:
		if int(q["room"]) == small.boss:
			boss_cols += 1
	check(small.hash_value() == 2703125032 and boss_cols == 4,
		"the smallest boss room gets its columns, as on the server (got %d, %d columns)" % [small.hash_value(), boss_cols])
	var statues: int = 0
	var columns: int = 0
	for pl: Dictionary in d.pillars:
		if int(pl["kind"]) == DungeonGen.PILLAR_STATUE:
			statues += 1
		else:
			columns += 1
	check(statues > 0 and columns >= 4 and d.has_dais, "alcoves, columns and a dais (%d statues, %d columns)" % [statues, columns])
	for zid: String in PINNED_LAYOUTS.keys():
		var z: ZoneData = ZoneData.new()
		z.load_file(zid)
		check(z.layout_hash() == int(PINNED_LAYOUTS[zid]), "%s lays out as the server does (got %d)" % [zid, z.layout_hash()])
		if z.dungeon != null and z.dungeon.has_dais:
			var c: Vector2 = z.dungeon.room_center(z.dungeon.boss)
			check(near(z.geom.height(c.x, c.y), z.geom.base + z.dungeon.dais_rise(), 0.001), "%s: the boss stands on the dais" % zid)
	# What the client draws of a column or pedestal: about r across below head height, never more than REACH
	# past it, at the smallest, shipped and largest cells (1, 4 and 16 m).
	var far: Array[String] = []
	var r: float = 4.0 * 0.15625  # the shipped cell's pillar radius, which the statues below fit
	for cell: float in [1.0, 4.0, 16.0]:
		var rc: float = cell * 0.15625
		for style: String in ["masonry", "timber", "rock"]:
			for v: int in range(4 if style == "rock" else 1):
				var reach: Vector2 = _radial_below_head(DungeonArch._column_mesh(style, rc, v))
				if reach.y > rc + DungeonArch.REACH + 0.001 or reach.x < rc * 0.85:
					far.append("cell %d %s column %d: %.2f..%.2f" % [int(cell), style, v, reach.x, reach.y])
			# A pedestal narrows under its statue, but its foot (the lowest 10 cm band) reaches the circle.
			var ped: Vector2 = _radial_below_head(DungeonArch._pedestal_mesh(style, rc))
			var foot: float = _radial_below_head(DungeonArch._pedestal_mesh(style, rc), 0.1).y
			if ped.y > rc + DungeonArch.REACH + 0.001 or foot < rc:
				far.append("cell %d %s pedestal %.2f, foot %.2f" % [int(cell), style, ped.y, foot])
	check(far.is_empty(), "columns stand where the server blocks, within %.2f m of it %s" % [DungeonArch.REACH, str(far)])
	# Every biome's alcove statues fit their circle once scaled.
	var envs: Dictionary = JSON.parse_string(FileAccess.get_file_as_string("res://data/environments.json")) as Dictionary
	var wide: Array[String] = []
	var fitted: int = 0
	for biome: String in (envs["biomes"] as Dictionary).keys():
		var arch: Dictionary = ((envs["biomes"] as Dictionary)[biome] as Dictionary).get("architecture", {}) as Dictionary
		for spec: Dictionary in arch.get("alcove", []) as Array:
			var n: Node3D = DungeonArch._statue(str(spec["model"]), float(spec.get("scale", 1.0)), r + DungeonArch.REACH)
			if n == null:
				wide.append("%s missing" % spec["model"])
				continue
			fitted += 1
			var ext: float = DungeonArch._radial_extent(n) * n.scale.x
			if ext > r + DungeonArch.REACH + 0.01:
				wide.append("%s %.2f" % [spec["model"], ext])
			n.free()
	check(fitted >= 10 and wide.is_empty(), "%d alcove statues fit their circle %s" % [fitted, str(wide)])
	# The dais mesh is the ground the server lifts: every vertex at the lift of its radius.
	var dm: Mesh = DungeonArch._dais_mesh(6.0, 1.0, 0.5)
	var dais_ok: bool = true
	var verts: PackedVector3Array = dm.surface_get_arrays(0)[Mesh.ARRAY_VERTEX]
	var rec: PackedFloat32Array = PackedFloat32Array([0.0, 0.0, 6.0, 1.0, 0.5])
	for p: Vector3 in verts:
		var want: float = ZoneGeom.dais_lift(rec, p.x, p.z) if Vector2(p.x, p.z).length() < 5.999 else 0.0
		dais_ok = dais_ok and near(p.y, want, 0.01)
	check(dais_ok and verts.size() > 0, "the dais is drawn at the height bodies stand on it")
	# Built: each furnished dungeon draws its columns, pedestals and statues, and the dais where it has one.
	for zid: String in ["hollowmere_crypts", "cinderdeep_mines", "gloomroot_caverns", "obsidian_citadel"]:
		var z: ZoneData = ZoneData.new()
		z.load_file(zid)
		var root: Node3D = Node3D.new()
		get_root().add_child(root)
		ZoneBuilder.build(root, z)
		var arch_node: Node3D = root.get_node_or_null("Architecture") as Node3D
		var cols: int = 0
		var peds: int = 0
		var placed: int = 0
		var has_dais: bool = false
		if arch_node != null:
			for n2: Node in arch_node.get_children():
				# Phase 32: pieces are split by sector (kind_x_z).
				if str(n2.name).begins_with("Column"):
					cols += (n2 as MultiMeshInstance3D).multimesh.instance_count
				elif _piece_kind(str(n2.name)) == "Pedestals":
					peds += (n2 as MultiMeshInstance3D).multimesh.instance_count
				elif str(n2.name) == "Statues":
					placed += n2.get_child_count()
				elif _piece_kind(str(n2.name)) in ["StatueA", "StatueB"]:  # Phase 71: the kit's own
					placed += (n2 as MultiMeshInstance3D).multimesh.instance_count
				elif _piece_kind(str(n2.name)) == "Dais":
					has_dais = true
			check(arch_node.find_children("*", "CollisionObject3D", true, false).is_empty(), "%s: drawn pieces add no collision of their own" % zid)
		var want_cols: int = 0
		var want_peds: int = 0
		for pl: Dictionary in z.dungeon.pillars:
			if int(pl["kind"]) == DungeonGen.PILLAR_COLUMN:
				want_cols += 1
			else:
				want_peds += 1
		check(cols == want_cols and peds == want_peds and placed == want_peds and has_dais == z.dungeon.has_dais,
			"%s draws %d columns, %d alcoves with statues%s (drew %d, %d, %d)" % [zid, want_cols, want_peds, ", a dais" if z.dungeon.has_dais else "", cols, peds, placed])
		root.free()


## The nearest and furthest a mesh reaches from its vertical axis below head height (triangles clipped at
## HEAD): x is the least of the furthest reach at each height band, y the furthest anywhere.
## (the narrowest 10 cm band's widest point, the widest point) of a mesh's stone below `top`
## (head height by default), measured out from its y axis.
func _radial_below_head(m: Mesh, top: float = DungeonArch.HEAD) -> Vector2:
	var worst: float = 0.0
	var bands: PackedFloat32Array = PackedFloat32Array()
	bands.resize(maxi(1, ceili(top / 0.1)))  # 0.1 m bands up to top
	for si: int in range(m.get_surface_count()):
		var arrays: Array = m.surface_get_arrays(si)
		var verts: PackedVector3Array = arrays[Mesh.ARRAY_VERTEX]
		if arrays[Mesh.ARRAY_INDEX] != null and not (arrays[Mesh.ARRAY_INDEX] as PackedInt32Array).is_empty():
			var flat: PackedVector3Array = PackedVector3Array()
			for i: int in arrays[Mesh.ARRAY_INDEX] as PackedInt32Array:
				flat.append(verts[i])
			verts = flat
		for t: int in range(0, verts.size() - 2, 3):
			for k: int in range(3):
				var p0: Vector3 = verts[t + k]
				var p1: Vector3 = verts[t + (k + 1) % 3]
				var pts: Array[Vector3] = []
				if p0.y < top:
					pts.append(p0)
				if (p0.y < top) != (p1.y < top):
					pts.append(p0.lerp(p1, (top - p0.y) / (p1.y - p0.y)))
				for v: Vector3 in pts:
					var rr: float = Vector2(v.x, v.z).length()
					worst = maxf(worst, rr)
					var bi: int = clampi(int(v.y / 0.1), 0, bands.size() - 1)
					bands[bi] = maxf(bands[bi], rr)
	var least: float = INF
	for bv: float in bands:
		if bv > 0.0:
			least = minf(least, bv)
	return Vector2(least, worst)


## The world HUD (Phase 6f): dialogue, journal and tracker, factions, map views.
## Phase 59: bounties and the rewards a quest lets you choose from, in the dialogue window.
func _test_reward_options(WorldUi: GDScript, ui: Control) -> void:
	const ItemDb := preload("res://scripts/ui/item_db.gd")
	check(WorldUi.reward_of("choose:seals_redrock:bounty_red_dust_shawl") == "bounty_red_dust_shawl", "a reward option names its item")
	check(WorldUi.reward_of("offer:q1") == "" and WorldUi.reward_of("choose:q1") == "" and WorldUi.reward_of("back") == "", "other options name none")
	var shawl: String = "bounty_red_dust_shawl"
	var worn: Dictionary = {ItemDb.equip_slots_of(ItemDb.item(shawl))[0]: "mystic_back_t4"}
	ui.set("worn_source", func() -> Dictionary: return worn)
	ui.call("show_dialog", {"npc_id": 7, "name": "Clerk", "text": "Choose.", "options": [
		{"key": "choose:seals_redrock:" + shawl, "label": "Red Dust Shawl"}, {"key": "choose:q:no_such_item", "label": "Something new"},
		{"key": "offer:b1", "label": "Bounty: Ogres (level 25)"}, {"key": "offer:b2", "label": "[Done today] Bounty: Wolves"}, {"key": "back", "label": "Let me think."}]})
	await process_frame
	var b: Array[Button] = []
	for c: Node in (ui.get("_dialog_list") as Node).get_children():
		if c is Button and not c.is_queued_for_deletion():
			b.append(c as Button)
	check(b.size() == 5, "every option has its button (%d)" % b.size())
	check(b[0].text == "Red Dust Shawl  (back)" and b[0].get_theme_color("font_color") == ItemDb.rarity_color(shawl), "a reward says what it is, in its rarity's colour")
	check(b[0].tooltip_text.contains("Red Dust Shawl") and b[0].tooltip_text == ItemDb.tooltip(shawl, 1, ItemDb.item("mystic_back_t4")), "and its tooltip compares it with what is worn")
	ui.set("worn_source", func() -> Dictionary: return {})
	ui.call("refresh_rewards")
	check(b[0].tooltip_text == ItemDb.tooltip(shawl, 1, {}), "and again when what is worn changes")
	check(b[1].text == "Something new" and b[1].tooltip_text == "", "an item this client does not know keeps the server's words")
	check(b[2].get_theme_color("font_color") != b[4].get_theme_color("font_color") and b[3].get_theme_color("font_color") != b[2].get_theme_color("font_color"),
		"a bounty stands out, one done for today does not")
	ui.set("worn_source", Callable())
	# A long list stays clear of the chat window and the hotbar; a short one stays where it always was.
	var chat: Rect2 = Rect2(12, 460, 380, 236)
	ui.set("chat_rect", func() -> Rect2: return chat)
	var opts: Array = []
	for i: int in range(9):
		opts.append({"key": "offer:q%d" % i, "label": "Something to do, number %d (level 20)" % i})
	ui.call("show_dialog", {"npc_id": 7, "name": "Clerk", "text": "A good many words to say about it all, so that it takes some lines. ".repeat(3), "options": opts})
	for i: int in range(3):
		await process_frame
	var win: Rect2 = (ui.get("_dialog_win") as Control).get_global_rect()
	check(not win.intersects(chat) and win.position.y >= 0.0 and win.end.y <= 720.0 - 100.0, "a long dialogue keeps clear of the chat and the hotbar (%s)" % win)
	ui.call("show_dialog", {"npc_id": 7, "name": "Clerk", "text": "Hello.", "options": [{"key": "offer:q1", "label": "Rats (level 2)"}]})
	for i: int in range(3):
		await process_frame
	win = (ui.get("_dialog_win") as Control).get_global_rect()
	check(win.position == Vector2(40, 160) and not win.intersects(chat), "a short one is at its usual place (%s)" % win)
	ui.set("chat_rect", Callable())


func _test_world_ui() -> void:
	section("world ui")
	var WorldUi: GDScript = load("res://scripts/ui/world_ui.gd")
	var screen: Control = Control.new()  # a 1280x720 HUD to lay the windows out in
	screen.size = Vector2(1280, 720)
	get_root().add_child(screen)
	var ui: Control = WorldUi.new()
	screen.add_child(ui)
	await process_frame
	var chosen: Array = []
	ui.connect("dialog_chosen", func(npc: int, key: String) -> void: chosen.append([npc, key]))
	ui.call("show_dialog", {"npc_id": 7, "name": "Captain", "text": "Hello.", "options": [{"key": "offer:q1", "label": "Rats (level 2)"}]})
	check(bool(ui.call("dialog_visible")), "dialogue opens")
	ui.call("choose", "offer:q1")
	check(chosen.size() == 1 and int(chosen[0][0]) == 7 and str(chosen[0][1]) == "offer:q1", "a choice is sent back with its key")
	await _test_reward_options(WorldUi, ui)
	var q: Dictionary = {"id": "q1", "name": "Rats", "level": 2, "zone": "emberglade", "step": 0, "steps": 1, "text": "Slay 8 in The Emberglade",
		"have": 3, "need": 8, "ready": false, "epic": false, "turn_in": "Captain"}
	check(WorldUi.quest_line(q) == "Slay 8 in The Emberglade (3/8)", "journal line shows progress")
	ui.call("set_journal", {"quests": [q], "completed": 4})
	await process_frame
	check((ui.get("_tracker") as Control).get_child_count() == 1, "the tracker lists the quest")
	var long: Dictionary = q.duplicate()
	long["text"] = "Slay Silkmother Ysk or Old Gnarl in the Gloomroot Caverns, whichever of them is there today"
	ui.call("set_journal", {"quests": [long], "completed": 4})
	for i: int in range(2):
		await process_frame
	var tracked: Rect2 = (ui.get("_tracker") as Control).get_global_rect()
	check(tracked.end.x <= 1280.0 and tracked.size.y > 40.0, "a long step wraps inside the screen (%s)" % tracked)
	ui.call("set_journal", {"quests": [q], "completed": 4})
	await process_frame
	ui.call("set_factions", [{"id": "emberhold_watch", "name": "The Emberhold Watch", "standing": 320, "regard": 3}])
	await process_frame
	check((ui.get("_faction_list") as Control).get_child_count() == 1, "the factions tab lists standings")
	var z: RefCounted = ZoneData.new()
	z.load_file("rattlebone_warren")
	ui.call("set_map_source", func() -> Dictionary:
		return {"pos": Vector3.ZERO, "yaw": 0.0, "dots": [[Vector3(5, 0, 5), Color.RED]], "lines": z.call("zone_lines"), "bounds": z.get("bounds"),
			"zone": "Rattlebone Warren", "walls": [], "circles": [],
			"tiles": {"cell": z.get("dungeon").get("cell"), "origin": z.get("dungeon").get("origin"), "w": z.get("dungeon").get("w"), "solid": z.get("dungeon").get("solid")}},
		"rattlebone_warren")
	ui.call("toggle_map")
	await process_frame
	await process_frame
	check(bool(ui.call("map_visible")), "the map opens and draws")
	# Phase 12: a level gained with the map open recolours the world map at once.
	var lvl: Array = [12]
	ui.set("level_source", func() -> int: return int(lvl[0]))
	ui.call("refresh_level")
	check(int((ui.get("world_map") as Control).get("level")) == 12, "the open world map takes the level")
	lvl[0] = 30
	ui.call("refresh_level")
	check(int((ui.get("world_map") as Control).get("level")) == 30, "and follows a level-up")
	ui.call("toggle_journal")
	await process_frame
	check(bool(ui.call("windows_on_screen")), "the map, journal, minimap and tracker all lie inside the viewport: %s" % str(ui.call("offscreen")))
	check(bool(ui.call("any_window_open")), "open windows are known to the HUD")
	ui.call("close_windows")
	check(not bool(ui.call("any_window_open")), "Escape closes them")
	screen.queue_free()


## Phase 60: signs over the people with quests, goals on the maps, and sharing a quest.
func _test_quest_guide() -> void:
	section("quest guide")
	var root: Node3D = Node3D.new()
	get_root().add_child(root)
	var r: RemoteEntity = RemoteEntity.new()
	r.setup({"entity_id": 5, "kind": 3, "name": "Captain Brack", "race": "", "class_id": "questgiver", "level": 50, "x": 0.0, "y": 0.0, "z": 0.0,
		"yaw": 0.0, "hp_pct": 100, "flags": 0, "scale": 1.0, "gender": 0, "flags2": 0, "model": "", "owner_id": 0, "main_hand": "", "off_hand": "",
		"ranged": "", "guild": "", "chest": "", "head": "", "mount": "", "carry": "", "wares": []}, 0.0)
	r.set_quest_mark(1)  # told before it is in the scene
	root.add_child(r)
	await process_frame
	var tag_sign: Label3D = r._tag.get_node_or_null("QuestSign") as Label3D
	check(tag_sign != null and tag_sign.text == "!", "one with a quest for us wears a sign")
	r.set_quest_mark(2)
	check(tag_sign.text == "!" and tag_sign.modulate.b > tag_sign.modulate.r, "a bounty's is blue")
	r.set_quest_mark(3)
	check(tag_sign.text == "?" and tag_sign.modulate.r > tag_sign.modulate.b, "one waiting for us wears another")
	check(tag_sign.position.y > 0.2, "above the name")
	r.set_quest_mark(0)
	await process_frame
	check(r._tag.get_node_or_null("QuestSign") == null, "and none when there is nothing")
	root.queue_free()

	var WorldUi: GDScript = load("res://scripts/ui/world_ui.gd")
	var screen: Control = Control.new()
	screen.size = Vector2(1280, 720)
	get_root().add_child(screen)
	var ui: Control = WorldUi.new()
	screen.add_child(ui)
	await process_frame
	var in_group: Array = [false]
	ui.set("grouped", func() -> bool: return bool(in_group[0]))
	var shared: Array = []
	ui.connect("quest_shared", func(id: String) -> void: shared.append(id))
	var q: Dictionary = {"id": "q1", "name": "Rats", "level": 2, "zone": "emberglade", "step": 0, "steps": 1, "text": "Slay 8 rats",
		"have": 3, "need": 8, "ready": false, "epic": false, "turn_in": "Captain"}
	var epic: Dictionary = q.duplicate()
	epic.merge({"id": "q2", "name": "The Long Road", "epic": true}, true)
	ui.call("set_journal", {"quests": [q, epic], "completed": 0})
	await process_frame
	await process_frame
	var share_of: Callable = func(i: int) -> Button:
		return ((ui.get("_journal_list") as Control).get_child(i + 1)).find_child("Share", true, false) as Button
	check((share_of.call(0) as Button).disabled, "alone, there is nobody to share a quest with")
	in_group[0] = true
	ui.call("refresh_sharing")
	check(not (share_of.call(0) as Button).disabled and (share_of.call(1) as Button).disabled, "in a group a quest can be shared, an epic one not")
	(share_of.call(0) as Button).pressed.emit()
	check(shared == ["q1"], "and Share says which")
	var goals: Array = [
		{"quest_id": "q1", "kind": 2, "x": 20.0, "z": 10.0, "radius": 12.0, "npc_id": 0, "zone": "emberglade", "label": ""},
		{"quest_id": "q1", "kind": 2, "x": 300.0, "z": 0.0, "radius": 12.0, "npc_id": 0, "zone": "emberglade", "label": ""},
		{"quest_id": "q2", "kind": 3, "x": 0.0, "z": -400.0, "radius": 4.0, "npc_id": 0, "zone": "ashen_reach", "label": "The Ashen Reach"},
		{"quest_id": "gone", "kind": 1, "x": 0.0, "z": 0.0, "radius": 0.0, "npc_id": 9, "zone": "emberglade", "label": "Nobody"}]
	var kept: Dictionary = {}
	ui.set("hidden_quests", kept)
	ui.call("set_goals", goals)
	await process_frame
	var shown: Array = ui.call("shown_goals")
	check(shown.size() == 3 and str((shown[0] as Dictionary)["quest"]) == "Rats", "the maps show the goals of quests we have, by name")
	var map: Control = ui.get("world_map")
	check((map.get("goals") as Dictionary).has("ashen_reach") and (map.get("goals") as Dictionary).size() == 2, "the world map marks their zones")
	check(str(map.call("details", "ashen_reach")).contains("Your quests here: The Long Road"), "and says which quest it is")
	var lines: String = ""
	for l: Node in (ui.get("_tracker") as Control).get_children():
		if not l.is_queued_for_deletion():
			lines += (l as Label).text + "|"
	check(lines.contains("The Long Road") and lines.contains("(in The Ashen Reach)"), "the tracker names the zone to go to: %s" % lines)
	ui.call("set_map_source", func() -> Dictionary:
		return {"pos": Vector3.ZERO, "yaw": 0.0, "dots": [], "lines": [], "bounds": Rect2(-500, -500, 1000, 1000), "zone": "Test", "walls": [], "circles": [],
			"signs": [[Vector3(5, 0, 5), "!", Color.GOLD]], "goals": ui.call("shown_goals")}, "emberglade")
	ui.call("open_map")
	await process_frame
	await process_frame
	check(bool(ui.call("map_visible")), "the maps draw goals and signs")
	map.call("select", "emberglade")
	check((ui.get("_world_details") as Label).text.contains("Your quests here: Rats"), "a zone picked on the world map tells of our quests there")
	ui.call("track_quest", "q1", false)
	check((ui.call("shown_goals") as Array).size() == 1, "a quest can be left off the maps")
	check(kept.has("q1"), "and the session remembers it for the next zone")
	check(not (ui.get("_world_details") as Label).text.contains("Rats"), "at once, the picked zone's words too")
	ui.call("track_quest", "q1", true)
	check((ui.call("shown_goals") as Array).size() == 3, "and put back")
	screen.queue_free()


## Phase 60: the ground a strike will hit: the shapes as the server judges them, the warning's life, and its words.
func _test_strike_marks() -> void:
	section("strike marks")
	var Marks: GDScript = load("res://scripts/world/strike_marks.gd")
	var area: Callable = func(shape: int, reach: float, width: float, yaw: float = 0.0) -> Dictionary:
		return {"shape": shape, "x": 0.0, "z": 0.0, "yaw": yaw, "range": reach, "width": width}
	var cases: Array = [  # as server/tests/test_strikes.cpp
		[area.call(0, 4.0, 0.0), 4.0, 0.0, true], [area.call(0, 4.0, 0.0), 4.1, 0.0, false],
		[area.call(1, 12.0, 5.0), 4.9, 0.0, false], [area.call(1, 12.0, 5.0), 0.0, 5.1, true], [area.call(1, 12.0, 5.0), 0.0, 12.1, false],
		[area.call(2, 10.0, 90.0), 0.0, -9.0, true], [area.call(2, 10.0, 90.0), 4.0, -4.1, true], [area.call(2, 10.0, 90.0), 4.2, -4.0, false],
		[area.call(2, 10.0, 90.0), 0.0, 3.0, false], [area.call(3, 20.0, 4.0, -PI / 2.0), 19.0, 1.9, true],
		[area.call(3, 20.0, 4.0, -PI / 2.0), 10.0, 2.1, false], [area.call(3, 20.0, 4.0, -PI / 2.0), -1.0, 0.0, false]]
	for c: Array in cases:
		check(bool(Marks.contains(c[0], float(c[1]), float(c[2]))) == bool(c[3]), "shape %d at %.1f, %.1f" % [int((c[0] as Dictionary)["shape"]), float(c[1]), float(c[2])])
	var marks: Node3D = Marks.new()
	get_root().add_child(marks)
	var msg: Dictionary = {"strike_id": 7, "entity_id": 40, "ability": "Bone Storm", "school": 1, "warn_ms": 2500, "land_ms": 1250,
		"areas": [area.call(0, 8.0, 0.0), area.call(2, 14.0, 70.0), area.call(3, 20.0, 5.0), area.call(1, 16.0, 5.0)]}
	marks.call("apply", msg)
	check(marks.get_child_count() == 4, "each area is drawn")
	var mat: ShaderMaterial = (marks.get_child(0) as MeshInstance3D).material_override as ShaderMaterial
	check(near(float(mat.get_shader_parameter("fill")), 0.5, 0.05), "one we come to half way is half full")
	for i: int in 4:
		var box: AABB = (marks.get_child(i) as MeshInstance3D).mesh.get_aabb()
		check(box.size.x > 4.0 and box.size.z > 7.0, "its mesh covers it (%s)" % box)
	check(str((marks.call("over", 0.0, -3.0) as Dictionary).get("ability", "")) == "Bone Storm", "whoever stands in it can be told")
	check((marks.call("over", 40.0, 0.0) as Dictionary).is_empty(), "and whoever does not")
	check((marks.call("points", marks.call("soonest"), 12) as PackedVector3Array).size() == 12, "it bursts all over")
	var done: Dictionary = marks.call("finish", 7, true)
	check(str(done.get("ability", "")) == "Bone Storm" and (marks.get("strikes") as Dictionary).is_empty(), "it lands once")
	check((marks.call("finish", 7, true) as Dictionary).is_empty(), "and only once")
	marks.call("apply", msg)
	marks.call("forget", 40)
	check((marks.get("strikes") as Dictionary).is_empty(), "a creature gone takes its strikes with it")
	marks.queue_free()

	var Alert: GDScript = load("res://scripts/ui/strike_alert.gd")
	var alert: Control = Alert.new()
	get_root().add_child(alert)
	alert.call("show_strike", {"ability": "Bone Storm", "warn": 2.5, "left": 1.0}, true)
	check(alert.visible and str(alert.get("text")) == "Bone Storm: get clear!" and bool(alert.get("danger")), "standing in it, we are told to move")
	alert.call("show_strike", {"ability": "Bone Storm", "warn": 2.5, "left": 1.0}, false)
	check(str(alert.get("text")) == "Bone Storm" and not bool(alert.get("danger")), "standing clear, only what it is")
	alert.call("show_strike", {}, false)
	check(not alert.visible, "and nothing when nothing is coming")
	# Phase 85: what is to be stood in.
	var share: Dictionary = {"ability": "Falling Sun", "warn": 5.0, "left": 2.0, "kind": 1, "need": 0}
	alert.call("show_strike", share, false)
	check(str(alert.get("text")) == "Falling Sun: share it, into the blue!" and bool(alert.get("danger")), "outside a shared one we are called in")
	alert.call("show_strike", share, true)
	check(str(alert.get("text")) == "Falling Sun: stay together!" and not bool(alert.get("danger")), "inside it all is well")
	var hold: Dictionary = {"ability": "Breaking Seals", "warn": 6.0, "left": 2.0, "kind": 2, "need": 2}
	alert.call("show_strike", hold, false)
	check(str(alert.get("text")) == "Breaking Seals: 2 in every blue mark!" and bool(alert.get("danger")), "marks say how many they want")
	alert.call("show_strike", hold, true)
	check(str(alert.get("text")) == "Breaking Seals: hold this mark!" and not bool(alert.get("danger")), "and to stay")
	alert.queue_free()

	var held: Node3D = Marks.new()
	get_root().add_child(held)
	held.set("people", func() -> PackedVector2Array: return PackedVector2Array([Vector2(0.0, 1.0), Vector2(1.0, 0.0), Vector2(20.0, 0.5)]))
	var far: Dictionary = area.call(0, 3.0, 0.0)
	far["x"] = 20.0
	held.call("apply", {"strike_id": 8, "entity_id": 41, "ability": "Breaking Seals", "school": 0, "warn_ms": 6000, "land_ms": 6000, "areas": [area.call(0, 3.0, 0.0), far], "kind": 2, "need": 2})
	var seals: Dictionary = held.call("soonest")
	check((held.call("standing", seals) as PackedInt32Array) == PackedInt32Array([2, 1]), "who stands in each mark is counted")
	var labels: Array = seals["counts"]
	check((labels[0] as Label3D).text == "2 / 2" and (labels[1] as Label3D).text == "1 / 2", "and told over it")
	check((labels[0] as Label3D).modulate != (labels[1] as Label3D).modulate, "a held mark looks it")
	held.call("apply", {"strike_id": 9, "entity_id": 42, "ability": "Bone Storm", "school": 1, "warn_ms": 9000, "land_ms": 9000, "areas": [area.call(0, 8.0, 0.0)], "kind": 0, "need": 0})
	check(str((held.call("over", 0.0, 0.0) as Dictionary)["ability"]) == "Bone Storm", "what has to be left comes first")
	held.queue_free()

	var Icon: GDScript = load("res://scripts/ui/buff_icon.gd")
	var brand: Control = Icon.new()
	get_root().add_child(brand)
	var info: Dictionary = {"spell_id": "kiln_brand_55", "name": "Kiln Brand", "remaining_ms": 24000, "beneficial": false, "caster": "Gatewarden Korrum", "school": 0, "stacks": 3}
	brand.call("setup", info, "", Time.get_ticks_msec())
	check((brand.get("stacks_label") as Label).text == "3" and brand.tooltip_text.contains("3 times over"), "an effect that adds up says how far")
	brand.queue_free()
	var plain: Control = Icon.new()
	get_root().add_child(plain)
	info["stacks"] = 0
	plain.call("setup", info, "", Time.get_ticks_msec())
	check(plain.get("stacks_label") == null, "and one that does not, nothing")
	plain.queue_free()


## Phase 61: a fight in stages on the target's frame, and the word of a new one.
func _test_fight_stages() -> void:
	section("fight stages")
	var msg: Dictionary = {"entity_id": 9, "stage": 1, "marks": [{"at_pct": 65, "name": "The Unmasking"}, {"at_pct": 30, "name": "The Last Prayer"}]}
	var hud: Control = (load("res://scripts/ui/hud.gd") as GDScript).new()
	get_root().add_child(hud)
	await process_frame
	check(str(hud.call("stage_line", msg)) == "Stage 1 of 3", "the first stage has no name")
	msg["stage"] = 3
	check(str(hud.call("stage_line", msg)) == "Stage 3 of 3: The Last Prayer", "a later one has")
	check(str(hud.call("stage_line", {})) == "", "and most fights have none")
	hud.call("set_target", "High Priest Vaurn", 53, 3, 60, 1)
	hud.call("set_fight_stage", msg)
	var line: Label = hud.get("_target_stage") as Label
	check(line.visible and line.text.contains("The Last Prayer"), "the target's frame tells of it")
	await process_frame  # (its notches are drawn)
	hud.call("clear_target")
	check(not line.visible and (hud.get("fight_stage") as Dictionary).is_empty(), "and forgets it with the target")
	hud.queue_free()
	var banner: Control = (load("res://scripts/ui/stage_banner.gd") as GDScript).new()
	get_root().add_child(banner)
	check(not banner.visible, "nothing to tell at first")
	banner.call("announce", "High Priest Vaurn", "The Unmasking")
	check(banner.visible and str(banner.get("text")) == "The Unmasking", "a new stage is announced")
	banner.queue_free()


## Phase 61: titles in the journal, on a name plate, and a contract's look.
func _test_titles() -> void:
	section("titles")
	var ui: Control = (load("res://scripts/ui/world_ui.gd") as GDScript).new()
	get_root().add_child(ui)
	await process_frame
	var list: VBoxContainer = ui.get("_title_list") as VBoxContainer
	var picked: Array = []
	ui.connect("title_chosen", func(id: String) -> void: picked.append(id))
	var titles: Array = [{"id": "outrider", "text": "the Outrider", "how": "Finish every quest.", "earned": false}, {"id": "seasoned", "text": "the Seasoned", "how": "Reach level 20.", "earned": true}]
	ui.call("set_titles", {"titles": titles, "chosen": ""})
	check(list.get_child_count() == 4, "a count, no title, the earned and the others")
	var none: Button = list.get_node("Title_none") as Button
	var mine: Button = list.get_node("Title_seasoned") as Button
	check(none.button_pressed and not mine.button_pressed, "none is chosen yet")
	check((list.get_child(3) as Label).text == "the Outrider: Finish every quest.", "the others say how")
	mine.pressed.emit()
	check(picked == ["seasoned"] and not mine.button_pressed, "choosing one asks the server")
	ui.call("set_titles", {"titles": titles, "chosen": "seasoned"})
	check((list.get_node("Title_seasoned") as Button).button_pressed, "and it is ours when the server says so")
	ui.call("set_titles", {"titles": [titles[0]], "chosen": ""})
	check(list.get_child_count() == 2, "with none earned there is nothing to choose")
	var b: Button = Button.new()
	b.text = "Contract: The Cinderdeep Contract (level 26)"
	ui.call("_dress_option", b, "offer:contract_redrock_mines")
	check(b.has_theme_color_override("font_color"), "a contract stands out on the board")
	b.free()
	var over: int = (ui.get("_journal_win") as Node).get_index()
	check(over > (ui.get("_tracker") as Node).get_index() and over > (ui.get("_minimap") as Node).get_index(), "the open journal lies over the tracker and the minimap")
	ui.queue_free()

	var me: Node3D = (load("res://scripts/world/local_player.gd") as GDScript).new()
	me.set("display_name", "Bram")
	me.set("_tag", Label3D.new())
	me.call("go_by", "the Seasoned")
	check((me.get("_tag") as Label3D).text == "Bram the Seasoned", "our own name plate has our title")
	me.call("go_by", "")
	var Mark: GDScript = load("res://scripts/world/deed_mark.gd") as GDScript  # Phase 69
	check(me.get_node_or_null("DeedMark") == null and Mark.call("texture", 0) == null, "no deeds, no mark")
	me.call("wear_mark", 2)
	var worn: Sprite3D = (me.get("_tag") as Label3D).get_node_or_null("DeedMark") as Sprite3D
	check(worn != null and worn.texture == Mark.call("texture", 2) and worn.position.y > 0.1, "a mark over our name")
	me.call("wear_mark", 5)
	check((me.get("_tag") as Label3D).get_child_count() == 1 and worn.texture == Mark.call("texture", 5), "a better one takes its place")
	check(Mark.call("texture", 200) == Mark.call("texture", 5) and Mark.call("texture", -1) == null, "one we do not know is the best we know")
	me.call("wear_mark", 0)
	check((me.get("_tag") as Label3D).get_node_or_null("DeedMark") == null, "and it can go again")
	var seen: Dictionary = {}
	for i: int in range(1, 6):
		var img: Image = Mark.call("picture", i) as Image
		seen[hash(img.get_data())] = true
		check(img.get_pixel(32, 38).a > 0.9 and img.get_pixel(0, 0).a < 0.1, "mark %d is a flame on nothing" % i)
	check(seen.size() == 5, "no two marks look alike")
	check((me.get("_tag") as Label3D).text == "Bram", "and none once we go by none")
	(me.get("_tag") as Label3D).free()
	me.free()

	var r: Node3D = (load("res://scripts/world/remote_entity.gd") as GDScript).new()
	r.set("kind", 0)
	r.set("display_name", "Asha")
	check(str(r.call("_tag_text")) == "Asha", "a name alone")
	r.set("title", "the Road-Warden")
	check(str(r.call("_tag_text")) == "Asha the Road-Warden", "with a title")
	r.set("guild", "Dawn")
	check(str(r.call("_tag_text")) == "Asha the Road-Warden\n<Dawn>", "and a guild under both")
	r.free()


## Phase 63: the journal's deeds page, and keepsakes in the pack.
func _test_deeds() -> void:
	section("deeds")
	var ui: Control = (load("res://scripts/ui/world_ui.gd") as GDScript).new()
	get_root().add_child(ui)
	await process_frame
	var asked: Array = []
	ui.connect("deeds_wanted", func() -> void: asked.append(1))
	ui.call("toggle_journal")
	check(asked.is_empty(), "opening the journal on its quests asks for no deeds")
	var tabs: TabContainer = ui.get("_journal_tabs") as TabContainer
	tabs.current_tab = tabs.get_node("Deeds").get_index()
	check(asked.size() == 1, "looking at the deeds page does")
	var deed: Dictionary = {"id": "a", "group": "Battles", "name": "Blooded", "text": "Slay 100 creatures.", "points": 5, "have": 40, "want": 100}
	var full: Dictionary = deed.duplicate()
	full.merge({"id": "b", "name": "Gravewarden", "points": 15, "have": 500, "want": 500}, true)
	var other: Dictionary = deed.duplicate()
	other.merge({"id": "c", "group": "Work", "name": "Odd Jobs", "have": 0, "want": 1}, true)
	ui.call("set_deeds", {"deeds": [deed, full, other]})
	var list: VBoxContainer = ui.get("_deed_list") as VBoxContainer
	check((list.get_node("Total") as Label).text == "1 of 3 deeds, 15 of 25 points", "how many, and what they are worth: %s" % (list.get_node("Total") as Label).text)
	check(list.get_node("Deed_b").get_index() < list.get_node("Deed_a").get_index(), "what is done goes first under its heading")
	check((list.get_node("Deed_a/How") as Label).text == "Slay 100 creatures.  40 of 100", "how far along the others are")
	check(is_equal_approx((list.get_node("Deed_a/Bar") as ProgressBar).value, 0.4), "with a bar")
	check(list.get_node_or_null("Deed_b/Bar") == null and list.get_node_or_null("Deed_c/Bar") == null, "none for what is done or done at one stroke")
	check(list.get_node_or_null("Mark") == null, "no marks told of, none shown")
	var some: Array = [{"points": 5, "name": "Spark"}, {"points": 9000, "name": "Candle"}]
	ui.call("set_deeds", {"deeds": [deed, full, other], "marks": some})
	check(list.get_node_or_null("Marks") != null and list.get_node("Marks").get_child_count() == 2, "the marks, and which are ours")
	check(ui.call("mark_text", some, 0) == "5 more points for the Spark, for all to see over your name.", "what the first wants")
	check(ui.call("mark_text", some, 9) == "Over your name: the Spark. 8991 more points for the Candle, for all to see over your name.", "and the next")
	check(str(ui.call("mark_text", some, 9000)).contains("none higher"), "and the last")
	ui.call("set_deeds", {"deeds": [deed]})
	check(list.get_child_count() == 3, "a new list takes the old one's place")
	ui.queue_free()

	check(ItemDb.tooltip_lines("keepsake_hawk_feather", 1).has("+9% damage"), "a keepsake says what it adds")
	var pack: Control = (load("res://scripts/ui/item_ui.gd") as GDScript).new()
	pack.set("items", {100: {"item_id": "keepsake_willow_whistle", "count": 1}, 101: {"item_id": "keepsake_hawk_feather", "count": 1}, 102: {"item_id": "keepsake_hawk_feather", "count": 1}})
	check(pack.call("keepsakes") == ["keepsake_hawk_feather", "keepsake_willow_whistle"], "the keepsakes in the pack, each kind once: %s" % [pack.call("keepsakes")])
	pack.free()


## The drawn world map (Phase 12): every place has a cell, roads join them, a route is found, and a
## click picks the place under the pointer.
func _test_world_map() -> void:
	section("world map")
	var WorldMap: GDScript = load("res://scripts/ui/world_map.gd")
	var world: Variant = JSON.parse_string(FileAccess.get_file_as_string("res://data/world.json"))
	check(world is Dictionary, "the world index is bundled")
	var map: Control = WorldMap.new()
	map.call("set_world", world)
	# Level bands, as the con colours: inside the band white, above you yellow then red, below blue,
	# green and grey.
	check(int(WorldMap.band_con(5, 1, 8)) == 3, "inside the band: white")
	check(int(WorldMap.band_con(5, 6, 10)) == 4 and int(WorldMap.band_con(5, 8, 15)) == 5, "above you: yellow, then red")
	check(int(WorldMap.band_con(10, 1, 8)) == 2 and int(WorldMap.band_con(14, 1, 8)) == 1 and int(WorldMap.band_con(40, 1, 8)) == 0,
		"below you: blue, green, grey")
	# Every place but the test zone is on the map; no two cities or zones share a cell.
	var cells: Dictionary = {}
	var placed: int = 0
	for z: Variant in (world as Dictionary)["zones"]:
		var zd: Dictionary = z as Dictionary
		var id: String = str(zd["id"])
		if str(zd["kind"]) == "test":
			check(map.call("cell_of", id) == null, "the test zone is not on the map")
			continue
		var c: Variant = map.call("cell_of", id)
		check(c != null, "%s is on the map" % id)
		placed += 1
		if str(zd["kind"]) != "dungeon":
			check(not cells.has(c), "%s has a cell of its own" % id)
			cells[c] = id
	check(placed >= 26, "every city, zone and dungeon is placed")
	# Roads go both ways, and a route leads from the first city to the far north and into a dungeon.
	check((map.call("neighbours", "emberhold") as PackedStringArray).has("emberglade"), "a city's road comes from its neighbour's zone line")
	var way: PackedStringArray = map.call("path", "emberhold", "stormcrown_peaks")
	check(way.size() >= 6 and way[0] == "emberhold" and way[way.size() - 1] == "stormcrown_peaks", "a route to the Stormcrown Peaks: %s" % str(way))
	var into: PackedStringArray = map.call("path", "emberhold", "rattlebone_warren")
	check(into == PackedStringArray(["emberhold", "emberglade", "rattlebone_warren"]), "and into the Rattlebone Warren")
	map.call("set_current", "emberhold", 3)
	map.call("select", "saltmarsh_fens")
	var text: String = str(map.call("details", "saltmarsh_fens"))
	check(text.contains("The way there: Emberhold > The Emberglade > The Saltmarsh Fens"), "the details give the way there: %s" % text)
	check(text.contains("Dungeons: Mirefang Hollow"), "and the zone's dungeons")
	check(str(map.call("details", "emberhold")).contains("You are here."), "where you are")
	# Drawn in a window: clicking a box picks its zone, a diamond its dungeon.
	map.size = Vector2(700, 420)
	get_root().add_child(map)
	map.queue_redraw()
	await process_frame
	await process_frame
	var boxes: Dictionary = map.get("_boxes")
	check(boxes.has("duskmere_shore") and boxes.has("sunken_bastion"), "zones and dungeons are drawn")
	var picked: Array = []
	map.connect("picked", func(id: String) -> void: picked.append(id))
	for id: String in ["duskmere_shore", "sunken_bastion"]:
		var ev: InputEventMouseButton = InputEventMouseButton.new()
		ev.button_index = MOUSE_BUTTON_LEFT
		ev.pressed = true
		ev.position = (boxes[id] as Rect2).get_center()
		map.call("_gui_input", ev)
	check(picked == ["duskmere_shore", "sunken_bastion"], "a click picks the zone, or the dungeon inside it: %s" % str(picked))
	map.queue_free()


# ------------------------------------------------------------------------------ Phase 7: chat and social windows

func _test_reticle_and_tags() -> void:
	section("reticle and name tags")
	var cons: Array[Color] = [Color.GRAY, Color.GREEN, Color.BLUE, Color.WHITE, Color.YELLOW, Color.RED]
	check(TargetReticle.color_for(RemoteEntity.KIND_MOB, 5, cons) == Color.RED, "a monster's ring takes its con colour")
	check(TargetReticle.color_for(RemoteEntity.KIND_MOB, -1, cons) == TargetReticle.MOB_COLOR, "white until the con is known")
	check(TargetReticle.color_for(RemoteEntity.KIND_PLAYER, 5, cons) == TargetReticle.PLAYER_COLOR, "players are green")
	check(TargetReticle.color_for(RemoteEntity.KIND_NPC, 0, cons) == TargetReticle.NPC_COLOR, "NPCs gold")
	check(TargetReticle.color_for(RemoteEntity.KIND_CORPSE, 3, cons) == TargetReticle.CORPSE_COLOR, "corpses grey")
	check(near(TargetReticle.ring_radius(0.1), TargetReticle.MIN_RADIUS) and TargetReticle.ring_radius(3.0) > 3.0, "the ring is never tiny, and wider than a big body")
	var holder: Node3D = Node3D.new()
	root.add_child(holder)
	var ret: TargetReticle = TargetReticle.new()
	holder.add_child(ret)
	var thing: Node3D = Node3D.new()
	holder.add_child(thing)
	thing.position = Vector3(4.0, 1.0, -2.0)
	await process_frame
	check(not ret.visible, "hidden with no target")
	ret.follow(thing, 0.1)
	check(ret.visible and ret.global_position.distance_to(Vector3(4.0, 1.0 + TargetReticle.HEIGHT, -2.0)) < 0.01, "it sits under the target")
	ret.set_color(Color.RED)
	check(ret.color == Color.RED, "and takes a colour")
	ret.follow(null, 0.1)
	check(not ret.visible, "and hides when the target goes")
	holder.queue_free()
	check(near(RemoteEntity.tag_scale(RemoteEntity.TAG_REF_DISTANCE), 1.0), "a name tag is its natural size at the reference distance")
	check(near(RemoteEntity.tag_scale(1.0), RemoteEntity.TAG_MIN_SCALE) and near(RemoteEntity.tag_scale(500.0), RemoteEntity.TAG_MAX_SCALE),
		"smaller up close, larger far off, within limits")
	# Phase 16: recipe books in the pack.
	var tip: String = "
".join(ItemDb.tooltip_lines("smithing_book_2", 1))
	check(tip.contains("Recipe book (Smithing): use it to read"), "a recipe book's tooltip says what to do: %s" % tip)
	check(str(IconsLib.for_item(ItemDb.item("smithing_book_2"))[0]) == "scroll", "books have an icon")
	check(ItemUi.KINDS.has("book"), "books can be searched for at the auction board")


## Phase 58: a smith's hammer and tongs and a washer's board and linen, held in the right hand. Carried, the hammer
## hangs head down; at work it is raised and brought down hard. The tongs point down into the coals or the tub, held
## in both hands; the board goes down into the tub in both hands; the linen is held up high to the line.
func _test_trade_poses() -> void:
	section("the trades' tools")
	VisualLibrary.override_data(null)
	for f: String in ["carry_hammer", "carry_tongs", "carry_washboard", "carry_linen"]:
		var v: Dictionary = VisualLibrary.visual_by_id(f)
		check(str(v.get("slot", "")) == "carry" and str(v.get("attach_point", "")) == "main_hand", "the %s is carried in the right hand" % f.trim_prefix("carry_"))
	var at: Callable = func(v: CharacterVisual, bone: String) -> Vector3:
		var s3: Skeleton3D = v.skeleton()
		return (v.global_transform.affine_inverse() * s3.global_transform) * s3.get_bone_global_pose(s3.find_bone(bone)).origin
	var held: Callable = func(v: CharacterVisual) -> Node3D:
		return ((v.attached["carry"] as Node3D).get_child(0) as Node3D)
	var run: Callable = func(v: CharacterVisual, seconds: float, speed: float) -> void:
		for i: int in range(int(seconds * 30.0)):
			v.step(1.0 / 30.0, speed, false, 0.0)
	var smith: CharacterVisual = _add(VisualLibrary.with_carry(VisualLibrary.mob_look("pf_black_smith"), "carry_hammer"))
	await process_frame
	check(not smith.is_placeholder and smith.attached.has("carry") and not smith.arms_full(), "a smith holds a hammer in one hand")
	var ahead: Vector3 = smith.global_transform.basis * Vector3.FORWARD  # (characters face -Z)
	run.call(smith, 1.0, 1.6)
	await process_frame
	var haft: Vector3 = (held.call(smith) as Node3D).global_basis.z.normalized()
	check(haft.y < -0.6, "walking, it carries the hammer head down (its haft %s)" % haft)
	smith.busy = true
	var low: float = INF
	var high: float = -INF
	var tilt_lo: float = INF
	var tilt_hi: float = -INF
	for i: int in range(60):
		smith.step(1.0 / 30.0, 0.0, false, 0.0)
		await process_frame
		var y: float = (at.call(smith, "RightHand") as Vector3).y
		low = minf(low, y)
		high = maxf(high, y)
		var h: Vector3 = (held.call(smith) as Node3D).global_basis.z.normalized()
		var lean: float = atan2(h.dot(ahead), h.y)  # (0 upright, toward 90 degrees swung ahead)
		tilt_lo = minf(tilt_lo, lean)
		tilt_hi = maxf(tilt_hi, lean)
	check(high - low > 0.2, "hammering, its right hand goes up and comes down (%.2f m)" % (high - low))
	check(rad_to_deg(tilt_hi - tilt_lo) > 60.0, "and the hammer swings from raised to the blow (%.0f degrees)" % rad_to_deg(tilt_hi - tilt_lo))
	var chest: Vector3 = at.call(smith, "Spine2")
	check((at.call(smith, "LeftHand") as Vector3).z < chest.z - 0.2, "its left hand is out on the work")
	smith.busy = false
	smith.set_carry(VisualLibrary.visual_by_id("carry_tongs"))
	smith.busy = true
	run.call(smith, 1.5, 0.0)
	await process_frame
	chest = at.call(smith, "Spine2")
	for side: String in ["Left", "Right"]:
		var hand: Vector3 = at.call(smith, side + "Hand")
		check(hand.z < chest.z - 0.2 and hand.y < chest.y, "at the fire, its %s hand is out in front, low (%s from the chest)" % [side.to_lower(), hand - chest])
	var tongs: Vector3 = (held.call(smith) as Node3D).global_basis.z.normalized()
	check(tongs.y < -0.3 and tongs.dot(ahead) > 0.3, "the tongs point ahead and down into it (%s)" % tongs)
	smith.busy = false
	var washer: CharacterVisual = _add(VisualLibrary.with_carry(VisualLibrary.mob_look("pf_townswoman"), "carry_washboard"))
	await process_frame
	check(not washer.is_placeholder and not washer.arms_full(), "a washer holds a washboard in one hand")
	washer.busy = true
	low = INF
	high = -INF
	for i: int in range(60):
		washer.step(1.0 / 30.0, 0.0, false, 0.0)
		await process_frame
		var z: float = (at.call(washer, "RightHand") as Vector3).z
		low = minf(low, z)
		high = maxf(high, z)
	chest = at.call(washer, "Spine2")
	for side: String in ["Left", "Right"]:
		var hand: Vector3 = at.call(washer, side + "Hand")
		check(hand.z < chest.z - 0.2 and hand.y < chest.y - 0.1, "scrubbing, its %s hand is down in the tub (%s from the chest)" % [side.to_lower(), hand - chest])
	check(high - low > 0.05, "and rubs to and fro (%.2f m)" % (high - low))
	var board: Vector3 = -(held.call(washer) as Node3D).global_basis.y.normalized()
	check(board.dot(washer.global_transform.basis * Vector3.FORWARD) > 0.5, "the board's foot is ahead, in the tub (%s)" % board)
	washer.busy = false
	washer.set_carry(VisualLibrary.visual_by_id("carry_linen"))
	washer.busy = true
	run.call(washer, 1.5, 0.0)
	await process_frame
	chest = at.call(washer, "Spine2")
	var head: Vector3 = at.call(washer, "Head")
	for side: String in ["Left", "Right"]:
		var hand: Vector3 = at.call(washer, side + "Hand")
		check(hand.y > head.y - 0.05 and hand.z < chest.z - 0.1, "hanging it out, its %s hand is up at the line (%s from the head)" % [side.to_lower(), hand - head])
	washer.busy = false
	smith.queue_free()
	washer.queue_free()


## Phase 58: a mob sitting at night with nothing in hand dozes, its head sunk; getting up by day it stretches, arms up;
## at night it only starts. A player, one holding something, or one sitting by day does not doze.
func _test_mornings() -> void:
	section("dozing and stretching")
	VisualLibrary.override_data(null)
	var top: Callable = func(v: CharacterVisual) -> Vector3:  # (a point at the top of the head, in the body's own space)
		var sk: Skeleton3D = v.skeleton()
		return (v.global_transform.affine_inverse() * sk.global_transform) * (sk.get_bone_global_pose(sk.find_bone("Head")) * Vector3(0.0, 0.25, 0.0))
	var at: Callable = func(v: CharacterVisual, bone: String) -> Vector3:
		var s3: Skeleton3D = v.skeleton()
		return (v.global_transform.affine_inverse() * s3.global_transform) * s3.get_bone_global_pose(s3.find_bone(bone)).origin
	var run: Callable = func(v: CharacterVisual, seconds: float) -> void:
		for i: int in range(int(seconds * 30.0)):
			v.step(1.0 / 30.0, 0.0, false, 0.0)
	CharacterVisual.night = true
	var m: CharacterVisual = _add(VisualLibrary.mob_look("pf_villager"))
	m.sleeper = true
	m.anim.sitting = true
	run.call(m, 0.5)
	await process_frame
	var awake: Vector3 = top.call(m)
	run.call(m, 4.0)
	await process_frame
	check(m.dozed() > 0.95, "sitting at night, a mob dozes off (%.2f)" % m.dozed())
	var sunk: Vector3 = top.call(m)
	check(sunk.y < awake.y - 0.03, "its head sinks (%.3f m)" % (awake.y - sunk.y))
	# By day it gets up and stretches: both hands up over its head, then down again.
	CharacterVisual.night = false
	m.anim.sitting = false
	var most: float = 0.0
	var over: bool = false
	for i: int in range(45):
		m.step(1.0 / 30.0, 0.0, false, 0.0)
		await process_frame
		most = maxf(most, m.stretching())
		if m.stretching() > 0.8:
			var h: float = (at.call(m, "Head") as Vector3).y
			over = over or ((at.call(m, "LeftHand") as Vector3).y > h and (at.call(m, "RightHand") as Vector3).y > h)
	check(most > 0.9, "up by day, it stretches (%.2f)" % most)
	check(over, "both hands up over its head")
	run.call(m, 3.0)
	check(m.stretching() == 0.0 and m.dozed() == 0.0, "and is done with it, awake")
	# Woken at night (a start, or a cry), it does not stretch.
	CharacterVisual.night = true
	m.anim.sitting = true
	run.call(m, 4.0)
	m.anim.sitting = false
	most = 0.0
	var start: float = 0.0
	for i: int in range(60):
		m.step(1.0 / 30.0, 0.0, false, 0.0)
		most = maxf(most, m.stretching())
		start = maxf(start, m.started())
	check(most == 0.0, "up at night, it does not stretch")
	check(start > 0.5, "but starts awake (%.2f s)" % start)
	# Up while out of sight (not stepped), it neither stretches nor starts once it is seen again.
	run.call(m, 3.0)
	m.anim.sitting = true
	run.call(m, 4.0)
	CharacterVisual.night = false
	m.anim.sitting = false
	m.morning_pass()
	most = 0.0
	start = 0.0
	for i: int in range(45):
		m.step(1.0 / 30.0, 0.0, false, 0.0)
		most = maxf(most, m.stretching())
		start = maxf(start, m.started())
	check(most == 0.0 and start == 0.0 and m.dozed() == 0.0, "up out of sight, it is just up when seen")
	CharacterVisual.night = true
	# Walking off at once, it lets go of the stretch.
	m.anim.sitting = true
	run.call(m, 4.0)
	CharacterVisual.night = false
	m.anim.sitting = false
	run.call(m, 0.5)
	for i: int in range(12):
		m.step(1.0 / 30.0, 2.0, false, 0.0)
	check(m.stretching() < 0.1, "walking off, it lets go of its stretch (%.2f)" % m.stretching())
	# Nobody else dozes: a player, one with something in hand, one sitting by day.
	CharacterVisual.night = true
	var p: CharacterVisual = _add(VisualLibrary.player_look("highlander", 1, "warrior"))
	p.anim.sitting = true
	var eater: CharacterVisual = _add(VisualLibrary.with_carry(VisualLibrary.mob_look("pf_villager"), "portion_meat"))
	eater.sleeper = true
	eater.anim.sitting = true
	run.call(p, 4.0)
	run.call(eater, 4.0)
	check(p.dozed() == 0.0, "a player sitting at night does not doze")
	check(eater.dozed() == 0.0, "nor does one with something in hand (eating)")
	CharacterVisual.night = false
	var day: CharacterVisual = _add(VisualLibrary.mob_look("pf_villager"))
	day.sleeper = true
	day.anim.sitting = true
	run.call(day, 4.0)
	check(day.dozed() == 0.0, "nor one sitting by day")
	for v: CharacterVisual in [m, p, eater, day]:
		v.queue_free()


## Phase 58: a mount under a rider who stands still: after a moment it looks about now and then, and shakes itself;
## moving, or its rider in a fight, it does neither.
func _test_ridden_manners() -> void:
	section("a ridden mount's manners")
	VisualLibrary.override_data(null)
	var rider: CharacterVisual = _add(VisualLibrary.with_mount(VisualLibrary.player_look("highlander", 1, "warrior"), "pf_wolf"))
	await process_frame
	var mount: CharacterVisual = rider.mount as CharacterVisual
	check(mount != null and mount.ridden_manners != null, "a ridden mount has its manners")
	if mount == null or mount.ridden_manners == null:
		return
	mount.ridden_manners.rng.seed = 58
	var head: Callable = func() -> Vector3:
		var sk: Skeleton3D = mount.skeleton()
		return (mount.global_transform.affine_inverse() * sk.global_transform) * (sk.get_bone_global_pose(sk.find_bone("Head")) * Vector3(0.0, 0.0, 0.3))
	var idle: bool = false
	for i: int in range(int(1.5 * 30.0)):
		rider.step(1.0 / 30.0, 0.0, false, 0.0)
		idle = idle or mount.ridden_idle()
	check(not idle, "standing a moment, it stands")
	var rest: Vector3 = head.call()
	var looked: float = 0.0
	var shook: bool = false
	for i: int in range(int(40.0 * 30.0)):
		rider.step(1.0 / 30.0, 0.0, false, 0.0)
		if i % 15 == 0:
			looked = maxf(looked, (head.call() as Vector3).distance_to(rest))
		shook = shook or mount.ridden_manners.shaking()
	check(looked > 0.05, "standing on, it looks about (its head moves %.2f m)" % looked)
	check(shook, "and shakes itself now and then")
	mount.ridden_manners.shake()
	rider.step(1.0 / 30.0, 6.0, false, 0.0)
	check(not mount.ridden_manners.shaking(), "off again, it stops shaking at once")
	var busy: bool = false
	for i: int in range(int(3.0 * 30.0)):
		rider.step(1.0 / 30.0, 6.0, false, 0.0)
		busy = busy or (i > 40 and mount.ridden_idle())
	check(not busy, "under way, it keeps its head to the road")
	rider.anim.in_combat = true
	busy = false
	for i: int in range(int(8.0 * 30.0)):
		rider.step(1.0 / 30.0, 0.0, false, 0.0)
		busy = busy or (i > 30 and mount.ridden_idle())
	check(not busy, "its rider in a fight, it minds the fight")
	rider.queue_free()


## Phase 17: the ranged auto-attack's controls, thrown weapons, and other players seen at work.
## Phase 54: a groom's bucket and brush, held in the right hand: the arms are its own (it walks with them, and talks with
## its free hand); the bucket hangs plumb, and at work is held out in both hands and tipped; the brush is held upright,
## bristles to the front, and at work stroked up and down before it.
func _test_one_handed() -> void:
	section("one-handed things")
	VisualLibrary.override_data(null)
	for f: String in ["carry_bucket", "carry_brush"]:
		var v: Dictionary = VisualLibrary.visual_by_id(f)
		check(str(v.get("slot", "")) == "carry" and str(v.get("attach_point", "")) == "main_hand", "the %s is carried in the right hand" % f.trim_prefix("carry_"))
	var at: Callable = func(v: CharacterVisual, bone: String) -> Vector3:
		var s3: Skeleton3D = v.skeleton()
		return (v.global_transform.affine_inverse() * s3.global_transform) * s3.get_bone_global_pose(s3.find_bone(bone)).origin
	var held: Callable = func(v: CharacterVisual) -> Node3D:
		return ((v.attached["carry"] as Node3D).get_child(0) as Node3D)
	var groom: CharacterVisual = _add(VisualLibrary.with_carry(VisualLibrary.mob_look("pf_villager"), "carry_bucket"))
	await process_frame
	check(not groom.is_placeholder and groom.attached.has("carry"), "a groom holds a bucket")
	check(not groom.arms_full() and groom.hand_free(), "in one hand: its arms are its own, the other hand free")
	for speed: float in [0.0, 1.6]:
		var tilt: float = 0.0
		var far: float = 0.0
		for i: int in range(40):
			groom.step(1.0 / 30.0, speed, false, 0.0)
			await process_frame
			tilt = maxf(tilt, rad_to_deg((held.call(groom) as Node3D).global_basis.y.angle_to(Vector3.UP)))
			far = maxf(far, (groom.global_transform.affine_inverse() * (held.call(groom) as Node3D).global_position).distance_to(at.call(groom, "RightHand")))
		var what: String = "walking" if speed > 0.0 else "standing"
		check(tilt < 5.0, "%s, the bucket hangs plumb (at most %.1f degrees off)" % [what, tilt])
		check(far < 0.2, "%s, from the right hand (at most %.2f m off it)" % [what, far])
	groom.busy = true
	for i: int in range(40):
		groom.step(1.0 / 30.0, 0.0, false, 0.0)
	await process_frame
	var bucket: Node3D = held.call(groom) as Node3D
	var tip: float = rad_to_deg(bucket.global_basis.y.angle_to(Vector3.UP))
	var ahead: Vector3 = groom.global_transform.basis * Vector3.FORWARD  # (characters face -Z)
	check(absf(tip - rad_to_deg(CharacterVisual.POUR_TIP)) < 8.0 and bucket.global_basis.y.dot(ahead) > 0.3, "pouring, it tips the bucket forward (%.0f degrees)" % tip)
	var chest: Vector3 = at.call(groom, "Spine2")
	for side: String in ["Left", "Right"]:
		var hand: Vector3 = at.call(groom, side + "Hand")
		check(hand.z < chest.z - 0.2, "pouring, its %s hand is out in front (%s from the chest)" % [side.to_lower(), hand - chest])
	groom.busy = false
	groom.set_carry(VisualLibrary.visual_by_id("carry_brush"))
	for i: int in range(30):
		groom.step(1.0 / 30.0, 1.6, false, 0.0)
	await process_frame
	var brush: Node3D = held.call(groom) as Node3D
	check(rad_to_deg(brush.global_basis.z.angle_to(Vector3.UP)) < 6.0 and (-brush.global_basis.y).dot(ahead) > 0.95, "walking, it holds the brush upright, bristles to the front")
	groom.busy = true
	var low: float = INF
	var high: float = -INF
	for i: int in range(60):
		groom.step(1.0 / 30.0, 0.0, false, 0.0)
		await process_frame
		var y: float = (at.call(groom, "RightHand") as Vector3).y
		low = minf(low, y)
		high = maxf(high, y)
	chest = at.call(groom, "Spine2")
	var right: Vector3 = at.call(groom, "RightHand")
	var left: Vector3 = at.call(groom, "LeftHand")
	check(right.z < chest.z - 0.3 and high > chest.y - 0.25 and low < chest.y + 0.1, "brushing, its right hand is out in front, about chest high (%s from the chest)" % (right - chest))
	check(high - low > 0.08, "and strokes up and down (%.2f m)" % (high - low))
	check(left.z < chest.z - 0.25, "its left hand on the beast before it (%s from the chest)" % (left - chest))
	groom.busy = false
	for i: int in range(60):  # (at rest first)
		groom.step(1.0 / 30.0, 0.0, false, 0.0)
	var still: Vector3 = at.call(groom, "LeftHand")
	# It talks with its free hand while it holds the brush: the hand comes up or out (not only the talk's timer runs).
	groom.talk(2.0)
	var moved: float = 0.0
	for i: int in range(30):
		groom.step(1.0 / 30.0, 0.0, false, 0.0)
		moved = maxf(moved, (at.call(groom, "LeftHand") as Vector3).distance_to(still))
	check(groom.talk_amount() > 0.9, "holding the brush, it talks")
	check(moved > 0.1, "and gestures with its free hand as it does (%.2f m)" % moved)
	groom.queue_free()


## Phase 55: supper by the fire: what cooks over it (a pile at the fire's middle) and each people eating at its seat.
func _test_supper() -> void:
	section("supper by the fire")
	VisualLibrary.override_data(null)
	for f: String in ["portion_meat", "portion_bowl", "portion_fish"]:
		var v: Dictionary = VisualLibrary.visual_by_id(f)
		check(str(v.get("slot", "")) == "carry" and str(v.get("grip", "")) == "food" and str(v.get("attach_point", "")) == "main_hand"
				and VisualLibrary.load_scene(str(v.get("scene", ""))) != null, "%s is eaten from the right hand, and loads" % f)
	for f: String in ["cook_spit", "cook_pot", "cook_fish"]:
		var v: Dictionary = VisualLibrary.visual_by_id(f)
		check(str(v.get("slot", "")) == "cook" and VisualLibrary.load_scene(str(v.get("scene", ""))) != null, "%s cooks over the fire, and loads" % f)
	for f: String in ["stock_bundle", "stock_bundle_large", "stock_potted"]:  # Phase 57
		var v: Dictionary = VisualLibrary.visual_by_id(f)
		check(str(v.get("slot", "")) == "stock" and VisualLibrary.load_scene(str(v.get("scene", ""))) != null, "%s is kept by the fire for breakfast, and loads" % f)
	var z: ZoneData = ZoneData.new()
	z.load_file("redrock_badlands")
	var cs: CampStock = CampStock.new()
	cs.zone = z
	root.add_child(cs)
	var hearth: Node3D = (load("res://zones/props/campfire.tscn") as PackedScene).instantiate() as Node3D
	hearth.position = Vector3(40.2, 0.0, 30.1)
	root.add_child(hearth)
	var burning: Node3D = (load("res://scripts/world/camp_fire.gd") as GDScript).call("make", hearth) as Node3D
	burning.call("set_level", 1.0)
	var tall: float = float(burning.call("height"))
	cs.apply({"camp": 5, "fire_x": 40.0, "fire_z": 30.0, "fire_high": true, "piles": [{"visual": "cook_spit", "x": 40.0, "z": 30.0, "yaw": 0.0, "count": 1}]})
	check(cs.copies(5, "cook_spit") == 1, "the spit is over the fire")
	check(cs.banked(5) and bool(burning.get("banked")) and float(burning.call("height")) < 0.5 * tall and not cs.fire_high(5),
		"the fire is banked low under it, and does not flare up through it")
	if cs.copies(5) == 1:
		var spit: Node3D = cs.copy_nodes(5)[0]
		check(Vector2(spit.position.x, spit.position.z).distance_to(Vector2(40.0, 30.0)) < 0.001 and absf(spit.position.y - Surfaces.ground_height(z, 40.0, 30.0)) < 0.001,
			"at the fire's middle, on the ground")
		var meshes: Array[Node] = spit.find_children("*", "MeshInstance3D", true, false)
		check(meshes.size() > 0 and not (meshes[0] as MeshInstance3D).mesh is BoxMesh, "drawn from its model")
	cs.apply({"camp": 5, "fire_x": 40.0, "fire_z": 30.0, "piles": []})
	check(cs.copies(5) == 0, "and taken off when supper is over")
	check(not cs.banked(5) and not bool(burning.get("banked")) and is_equal_approx(float(burning.call("height")), tall), "the fire burns as the hour has it again")
	cs.queue_free()
	hearth.queue_free()
	var at: Callable = func(v: CharacterVisual, bone: String) -> Vector3:
		var s3: Skeleton3D = v.skeleton()
		return (v.global_transform.affine_inverse() * s3.global_transform) * s3.get_bone_global_pose(s3.find_bone(bone)).origin
	for pair: Array in [["pf_forest_bandit", "portion_meat"], ["pf_rat_kobold", "portion_bowl"], ["pf_bog_fiend", "portion_fish"],
			["pf_orc_brute", "portion_meat"], ["eb_ogre", "portion_meat"], ["eb_frost_giant", "portion_meat"], ["eb_frost_giant", "portion_meat", 0.75]]:
		var model: String = str(pair[0]).trim_prefix("pf_") + (" on a seat" if pair.size() > 2 else "")
		var v: CharacterVisual = _add(VisualLibrary.with_carry(VisualLibrary.mob_look(str(pair[0])), str(pair[1])))
		await process_frame
		check(not v.is_placeholder and v.attached.has("carry") and not v.arms_full(), "a %s holds its %s in one hand" % [model, str(pair[1]).trim_prefix("portion_")])
		v.anim.sitting = true
		v.busy = true
		if pair.size() > 2:
			v.perch = float(pair[2])  # (on something it sits on up off the ground: eats all the same)
		for i: int in range(30):
			v.step(1.0 / 30.0, 0.0, false, 0.0)
		check(pair.size() < 3 or v.perched("sit"), "the %s is up on it" % model)
		var near: float = INF
		var far: float = 0.0
		var tilt: float = 0.0
		var off: float = 0.0
		for i: int in range(int(CharacterVisual.EAT_EVERY * 30.0) + 2):
			v.step(1.0 / 30.0, 0.0, false, 0.0)
			await process_frame
			var held: Node3D = (v.attached["carry"] as Node3D).get_child(0) as Node3D
			var hand: Vector3 = at.call(v, "RightHand")
			var d: float = hand.distance_to(at.call(v, "Head"))
			near = minf(near, d)
			far = maxf(far, d)
			tilt = maxf(tilt, rad_to_deg(held.global_basis.y.angle_to(Vector3.UP)))
			off = maxf(off, (v.global_transform.affine_inverse() * held.global_position).distance_to(hand))
		check(v.playing == "sit", "the %s sits to eat" % model)
		check(near < far * 0.6 and far - near > 0.1, "the %s brings it to its mouth and back (%.2f to %.2f m from its head)" % [model, near, far])
		check(tilt < 8.0, "held upright (at most %.1f degrees off)" % tilt)
		check(off < 0.25 * maxf(1.0, v.scale.x), "in its right hand (at most %.2f m off it)" % off)
		v.queue_free()


func _test_ranged_and_work() -> void:
	section("ranged attack and work pose")
	check(ClassUi.is_command("cmd:auto_fire") and ClassUi.command_label("cmd:auto_fire") == "Ranged attack", "the ranged attack is a hotbar command")
	var bound: bool = false
	for a: Array in KeybindsLib.ACTIONS:
		bound = bound or str(a[0]) == "auto_fire"
	check(bound, "the ranged attack has a key")
	check(int(ItemDb.item("throwing_axe_t1").get("stack", 1)) > 1, "thrown weapons stack")
	var fire: PackedByteArray = ProtoLib.encode_auto_attack({"enabled": true, "ranged": true})
	var melee: PackedByteArray = ProtoLib.encode_auto_attack({"enabled": true, "ranged": false})
	check(fire.size() == melee.size() and fire[fire.size() - 1] == 1 and melee[melee.size() - 1] == 0,
		"AutoAttack carries the ranged flag (its last byte)")
	var r: RemoteEntity = RemoteEntity.new()
	r.setup({"entity_id": 78, "kind": 0, "name": "Crafter", "race": "highlander", "class_id": "warrior", "level": 5, "x": 0.0, "y": 0.0, "z": 0.0,
		"yaw": 0.0, "hp_pct": 100, "flags": 0, "scale": 1.0, "gender": 0, "flags2": 0, "model": "", "owner_id": 0,
		"main_hand": "", "off_hand": "", "ranged": "", "chest": "", "head": ""}, 0.0)
	root.add_child(r)  # its body is built on entering the tree
	r.push_state(0.1, Vector3.ZERO, 0.0, 100, 0, RemoteEntity.FLAG2_WORKING)
	check(r.is_working() and bool(r.visual.anim.casting), "another player working at a station shows the casting pose")
	r.on_cast_start(null)
	r.on_cast_end(true, false)
	check(bool(r.visual.anim.casting), "a cast ending under it leaves the work pose")
	r.push_state(0.2, Vector3.ZERO, 0.0, 100, 0, 0)
	check(not r.is_working() and not bool(r.visual.anim.casting), "and the pose ends with the work")
	r.queue_free()


func _test_craft_ui() -> void:
	section("craft ui")
	# The bundled recipes and the server's rules, mirrored for display.
	var smithing: Array = CraftUi.recipes_for("smithing")
	check(smithing.size() > 100, "the forge's recipes are bundled")
	check(int((smithing[0] as Dictionary)["trivial"]) <= int((smithing[smithing.size() - 1] as Dictionary)["trivial"]), "easiest first")
	check(str(((CraftUi.recipe("copper_bar")["result"]) as Dictionary)["item"]) == "copper_bar", "a recipe by id")
	check(str(CraftUi.tradeskill_def("tailoring").get("station", "")) == "loom", "a tradeskill's station")
	check(CraftUi.difficulty(30, 20) == CraftUi.TRIVIAL and CraftUi.difficulty(10, 20) == CraftUi.EASY, "grey at the trivial, green close below")
	check(CraftUi.difficulty(0, 40) == CraftUi.FAIR and CraftUi.difficulty(0, 90) == CraftUi.HARD, "yellow, then red, further off")
	check(near(CraftUi.success_chance(20, 20), 0.95) and near(CraftUi.success_chance(10, 20), 0.83) and near(CraftUi.success_chance(0, 290), 0.05),
		"the success chance matches the server's")
	var counts: Dictionary = CraftUi.pack_counts([{"slot": 0x0100, "item_id": "copper_ore", "count": 3}, {"slot": 0x1000, "item_id": "copper_ore", "count": 2},
		{"slot": 0x0200, "item_id": "copper_ore", "count": 50}, {"slot": 0x000F, "item_id": "training_sword", "count": 1}])
	check(int(counts.get("copper_ore", 0)) == 5 and not counts.has("training_sword"), "the pack counts its bags, never the bank or worn gear")

	var ui: Control = CraftUi.new()
	var sent: Array = []
	ui.connect("combine", func(npc: int, rid: String, req: int) -> void: sent.append([npc, rid, req]))
	root.add_child(ui)
	await process_frame
	ui.call("set_craft_skills", {"announce": false, "skills": [{"id": "smithing", "name": "Smithing", "value": 10, "cap": 300},
		{"id": "tailoring", "name": "Tailoring", "value": 0, "cap": 300}]})
	ui.call("set_inventory", {"items": [{"slot": 0x0100, "item_id": "copper_ore", "count": 3}, {"slot": 0x0101, "item_id": "forge_coal", "count": 1},
		{"slot": 0x0200, "item_id": "copper_bar", "count": 40}]})
	check(not ui.call("any_window_open"), "closed until a station opens it")
	ui.call("show_station", {"npc_id": 5, "name": "Forge", "tradeskill": "smithing"})
	await process_frame
	check(ui.call("any_window_open"), "a station opens the window")
	check(str((ui.get("_title") as Label).text) == "Forge - Smithing", "titled by station and tradeskill")
	check(str((ui.get("_skill_label") as Label).text) == "Your Smithing: 10 / 300", "with your skill")
	check((ui.call("visible_recipes") as Array).size() == smithing.size(), "every smithing recipe is listed")
	ui.set("only_makeable", true)
	var makeable: Array = ui.call("visible_recipes")
	check(makeable.size() == 1 and str((makeable[0] as Dictionary)["id"]) == "copper_bar", "only the bar can be made from ore and coal (the bank's bars do not count)")
	ui.set("only_makeable", false)
	ui.set("search_text", "coif")
	var coifs: Array = ui.call("visible_recipes")
	check(coifs.size() == 8 and str(ItemDb.name_of(str(((coifs[0] as Dictionary)["result"] as Dictionary)["item"]))).contains("Coif"), "searching by name")
	ui.set("search_text", "")
	ui.call("set_craft_skills", {"announce": true, "skills": [{"id": "smithing", "name": "Smithing", "value": 25, "cap": 300}]})
	ui.set("hide_trivial", true)
	check(not (ui.call("visible_recipes") as Array).any(func(r: Dictionary) -> bool: return str(r["id"]) == "copper_bar"), "trivial recipes can be hidden")
	check(int((ui.get("skills") as Dictionary)["tailoring"]["value"]) == 0, "a skill-up leaves the other tradeskills alone")
	ui.set("hide_trivial", false)

	ui.call("select", "copper_bar")
	var text: String = str(ui.call("describe", "copper_bar"))
	check(text.contains("1 x Copper Ore (you have 3)") and text.contains("Trivial at 10"), "the recipe's needs against the pack: %s" % text)
	check(not (ui.get("_combine_btn") as Button).disabled, "Combine is ready")
	var work_on: Array = []
	ui.connect("working", func(on: bool) -> void: work_on.append(on))
	ui.call("start_combine", 2)
	check(sent.size() == 1 and int((sent[0] as Array)[0]) == 5 and str((sent[0] as Array)[1]) == "copper_bar", "Combine sends the station and recipe")
	ui.call("start_combine", 1)
	check(sent.size() == 1, "one combine at a time")
	# Phase 16: the server starts the work; a bar fills until the result.
	ui.call("on_started", {"recipe_id": "copper_bar", "request": int((sent[0] as Array)[2]), "work_ms": 2500})
	check((ui.get("_progress") as ProgressBar).visible and work_on == [true], "the work bar shows, and the character gets to work")
	ui.set("clock_offset_ms", 1250)
	check(near(float(ui.call("work_fraction")), 0.5, 0.05), "half way after half the time")
	ui.set("clock_offset_ms", 0)
	ui.call("on_started", {"recipe_id": "copper_bar", "request": 999, "work_ms": 2500})
	check(work_on.size() == 1, "another combine's start is not ours")
	ui.call("on_result", {"recipe_id": "copper_bar", "success": true, "made": 1, "request": int((sent[0] as Array)[2])})
	check(str((ui.get("_status") as Label).text) == "Made Copper Bar.", "the result is reported")
	check(not (ui.get("_progress") as ProgressBar).visible and work_on == [true, false], "the bar goes, and so does the work")
	ui.call("_process", 0.0)
	check(sent.size() == 2, "a run of combines sends the next one straight away (the work itself is the pace)")
	check(int((sent[1] as Array)[2]) != int((sent[0] as Array)[2]), "each combine has its own number")
	ui.call("on_result", {"recipe_id": "copper_bar", "success": false, "made": 0, "request": int((sent[1] as Array)[2])})
	check(str((ui.get("_status") as Label).text) == "Failed to make Copper Bar.", "and a failure too")
	check(int(ui.get("repeat_left")) == 0, "the run is over")
	ui.call("_process", 0.0)
	check(not (ui.get("_combine_btn") as Button).disabled, "Combine is ready again")
	# A late answer to an older combine (the window closed and reopened meanwhile) changes nothing, even for
	# the same recipe at the same station.
	ui.call("start_combine", 2)
	var before: int = sent.size()
	var mine: int = int((sent[before - 1] as Array)[2])
	ui.call("on_result", {"recipe_id": "copper_bar", "success": true, "made": 1, "request": int((sent[1] as Array)[2])})
	check(bool(ui.get("_waiting")) and int(ui.get("repeat_left")) == 1, "a stale result is ignored")
	ui.call("on_result", {"recipe_id": "copper_bar", "success": true, "made": 1, "request": mine})
	check(not bool(ui.get("_waiting")), "its own result is not")
	ui.call("select", "chain_t1_head")
	check(int(ui.get("repeat_left")) == 0 and sent.size() == before, "choosing another recipe ends the run")
	# A combine still in flight when the window closes holds the next one back until its answer.
	ui.call("select", "copper_bar")
	ui.call("start_combine", 1)
	var flying: int = sent.size()
	check(flying == before + 1, "a combine goes out")
	ui.call("show_station", {"npc_id": 0, "name": "", "tradeskill": ""})
	ui.call("show_station", {"npc_id": 5, "name": "Forge", "tradeskill": "smithing"})
	ui.call("select", "copper_bar")
	ui.call("start_combine", 1)
	ui.call("_process", 0.0)
	check(sent.size() == flying and (ui.get("_combine_btn") as Button).disabled, "a combine in flight when the window closed still holds the next one back")
	(ui.get("_status") as Label).text = ""
	ui.call("show_station", {"npc_id": 6, "name": "Loom", "tradeskill": "tailoring"})
	ui.call("on_result", {"recipe_id": "copper_bar", "success": true, "made": 1, "request": int((sent[flying - 1] as Array)[2])})
	check(not bool(ui.get("_waiting")), "its result, however late, ends the wait")
	check(str((ui.get("_status") as Label).text) == "", "but the Forge's result is not shown as the Loom's")
	ui.call("show_station", {"npc_id": 5, "name": "Forge", "tradeskill": "smithing"})
	ui.call("select", "copper_bar")
	# A refusal (moving off, a fight) ends the wait at once and ends a run.
	ui.call("start_combine", 3)
	check(sent.size() == flying + 1, "the next combine goes")
	ui.call("on_started", {"recipe_id": "copper_bar", "request": int((sent[flying] as Array)[2]), "work_ms": 2500})
	ui.call("on_result", {"recipe_id": "copper_bar", "success": false, "made": 0, "request": int((sent[flying] as Array)[2]), "refused": true})
	check(not bool(ui.get("_waiting")) and int(ui.get("repeat_left")) == 0 and not (ui.get("_progress") as ProgressBar).visible,
		"a stopped combine frees the window at once and ends the run")
	check(str((ui.get("_status") as Label).text) == "Not combined (see chat).", "and says so")
	# A combine whose request is merely slow keeps holding the window, however long: only its answer frees it.
	ui.call("start_combine", 1)
	check(sent.size() == flying + 2, "a combine right after a refusal")
	ui.set("clock_offset_ms", 120000)
	ui.call("_process", 0.0)
	ui.call("start_combine", 1)
	ui.call("_process", 0.0)
	check(bool(ui.get("_waiting")) and sent.size() == flying + 2 and (ui.get("_combine_btn") as Button).disabled,
		"a request still unanswered after two minutes holds the next one back")
	ui.call("on_result", {"recipe_id": "copper_bar", "success": true, "made": 1, "request": int((sent[flying + 1] as Array)[2])})
	check(not bool(ui.get("_waiting")), "until its answer comes")
	ui.set("clock_offset_ms", 0)
	# Phase 16: recipe books. Iron bars need the second volume: listed dimmed, named in the details, not combinable.
	var iron: Dictionary = CraftUi.recipe("iron_bar")
	check(str(iron.get("book", "")) == "smithing_book_2", "a later recipe names its book")
	ui.call("set_inventory", {"items": [{"slot": 0x0100, "item_id": "iron_ore", "count": 3}, {"slot": 0x0101, "item_id": "forge_coal", "count": 3}]})
	ui.call("select", "iron_bar")
	check(not bool(ui.call("knows", iron)) and str(ui.call("describe", "iron_bar")).contains("Not learned: read Forgemaster's Folio, Volume II"),
		"an unread book's recipe says which book teaches it")
	check((ui.get("_combine_btn") as Button).disabled, "and cannot be combined")
	var all_count: int = (ui.call("visible_recipes") as Array).size()
	ui.set("hide_unlearned", true)
	var learned: Array = ui.call("visible_recipes")
	check(learned.size() < all_count and learned.all(func(r: Dictionary) -> bool: return str(r.get("book", "")) == ""), "unlearned recipes can be hidden")
	ui.set("hide_unlearned", false)
	ui.call("set_craft_skills", {"announce": false, "skills": [{"id": "smithing", "name": "Smithing", "value": 80, "cap": 300}], "books": ["smithing_book_2"]})
	ui.call("select", "iron_bar")
	check(bool(ui.call("knows", iron)) and not (ui.get("_combine_btn") as Button).disabled, "once read, it can be made")
	ui.call("close_windows")
	ui.call("show_station", {"npc_id": 5, "name": "Forge", "tradeskill": "smithing"})
	var coif: String = str((coifs[0] as Dictionary)["id"])
	ui.call("select", coif)
	check(str(ui.call("describe", coif)).contains("Smithing Hammer  - not in your pack") and (ui.get("_combine_btn") as Button).disabled,
		"a missing tool is named and Combine waits")
	ui.call("show_station", {"npc_id": 0, "name": "", "tradeskill": ""})
	check(not ui.call("any_window_open"), "walking away closes it")
	ui.queue_free()
	# The skills window lists the tradeskills under the combat skills.
	var cu: ClassUi = ClassUi.new()
	root.add_child(cu)
	await process_frame
	cu.set_craft_skills({"announce": false, "skills": [{"id": "smithing", "name": "Smithing", "value": 12, "cap": 300}]})
	cu.set_craft_skills({"announce": true, "skills": [{"id": "smithing", "name": "Smithing", "value": 13, "cap": 300}]})
	cu.toggle_skills()
	await process_frame
	var found: bool = false
	for n: Node in (cu.get("_skills_list") as Node).find_children("*", "Label", true, false):
		if (n as Label).text == "13 / 300":
			found = true
	check(found, "a tradeskill's value in the skills window")
	cu.queue_free()


func _test_chat_window() -> void:
	section("chat window")
	var ChatWindow: GDScript = load("res://scripts/ui/chat_window.gd")
	var chat: PanelContainer = ChatWindow.new()
	chat.set("offline", true)
	chat.size = Vector2(380, 240)
	get_root().add_child(chat)
	await process_frame
	# Whatever this machine's saved filters say, the test starts with every channel shown (offline: nothing is saved).
	for f: Variant in ChatWindow.get_script_constant_map()["FILTERABLE"]:
		chat.call("set_filter", int((f as Array)[0]), true)
	chat.set("my_name", "Aldric")
	var cmds: Array = []
	chat.connect("command", func(n: String, a: String) -> void: cmds.append([n, a]))
	chat.call("say", "hello there")
	chat.call("say", "/ooc anyone selling bread?")
	chat.call("say", "/tell Brenna meet at the gate")
	chat.call("say", "/g pull")
	chat.call("say", "/gu evening all")
	chat.call("say", "/me waves.")
	chat.call("say", "/invite Brenna")
	var sent: Array = chat.get("sent")
	check(sent.size() == 6, "six chat lines sent (%d)" % sent.size())
	if sent.size() == 6:
		check(int(sent[0]["channel"]) == 0, "plain text is said")
		check(int(sent[1]["channel"]) == 4 and str(sent[1]["text"]) == "anyone selling bread?", "/ooc goes out of character")
		check(int(sent[2]["channel"]) == 5 and str(sent[2]["target"]) == "Brenna" and str(sent[2]["text"]) == "meet at the gate", "/tell NAME text")
		check(int(sent[3]["channel"]) == 7, "/g is the group")
		check(int(sent[4]["channel"]) == 8, "/gu is the guild")
		check(int(sent[5]["channel"]) == 9, "/me emotes")
	check(cmds.size() == 1 and str(cmds[0][0]) == "invite" and str(cmds[0][1]) == "Brenna", "other slash lines are commands")
	# Incoming lines read naturally and land in their tabs; the All tab honours its filters.
	chat.call("add_message", 5, "Brenna", "on my way")
	check(str(chat.get("last_tell_from")) == "Brenna", "a tell remembers who to reply to")
	chat.call("say", "/r coming")
	sent = chat.get("sent")
	check(int(sent.back()["channel"]) == 5 and str(sent.back()["target"]) == "Brenna", "/r replies to the last tell")
	(chat.get("_input") as LineEdit).release_focus()
	chat.set("last_tell_from", "")
	chat.call("focus_input")  # typing before anyone has sent a tell...
	chat.call("add_message", 5, "Brenna", "on my way")  # ...one arrives
	chat.call("say", "/r oops")
	check(str(sent.back()["text"]) != "oops", "a reply started with nobody to answer is not sent to whoever writes next")
	(chat.get("_input") as LineEdit).release_focus()
	chat.call("focus_input")  # typing a reply to Brenna...
	chat.call("add_message", 5, "Corvin", "psst")  # ...when Corvin's tell arrives
	chat.call("say", "/r still for Brenna")
	sent = chat.get("sent")
	check(str(sent.back()["target"]) == "Brenna", "a tell arriving mid-reply does not redirect it")
	(chat.get("_input") as LineEdit).release_focus()
	check(str(chat.call("reply_target")) == "Corvin", "the next reply goes to the newest sender")
	chat.call("add_message", 7, "Corvin", "inc now")
	chat.call("add_message", 8, "", "Guild message of the day: Raid at dusk")
	chat.call("add_message", 6, "Brenna", "coming")
	check(str(chat.call("tab_text", "Group")).contains("Corvin tells the group"), "group tab: " + str(chat.call("tab_text", "Group")))
	check(str(chat.call("tab_text", "Guild")).contains("Raid at dusk"), "guild notices go to the guild tab")
	check(str(chat.call("tab_text", "Tells")).contains("Brenna tells you"), "tells tab has incoming tells")
	check(str(chat.call("tab_text", "Tells")).contains("You told Brenna"), "...and the echo of yours")
	check(not str(chat.call("tab_text", "Chat")).contains("inc now"), "the chat tab leaves group lines out")
	chat.call("set_filter", 4, false)
	chat.call("add_message", 4, "Spammer", "wts stuff")
	check(not str(chat.call("tab_text", "All")).contains("wts stuff"), "a filtered channel stays off the All tab")
	check(str(chat.call("tab_text", "Chat")).contains("wts stuff"), "...but its own tab still has it")
	chat.call("add_message", 3, "Aldric", "over here")
	check(str(chat.call("tab_text", "All")).contains("You shout"), "your own shout reads as yours")
	# On the Group tab, plain text goes to the group.
	chat.call("show_tab_named", "Group")
	chat.call("say", "ready")
	sent = chat.get("sent")
	check(int(sent.back()["channel"]) == 7, "the group tab speaks to the group")
	# Phase 14: the raid channel, its prefix and its tab.
	chat.call("say", "/rs pull on three")
	sent = chat.get("sent")
	check(int(sent.back()["channel"]) == 11 and str(sent.back()["text"]) == "pull on three", "/rs speaks to the raid")
	chat.call("add_message", 11, "Hilde", "ready")
	chat.call("add_message", 11, "", "Garrick's group has joined the raid.")
	check(str(chat.call("tab_text", "Raid")).contains("Hilde tells the raid, 'ready'"), "raid tab: " + str(chat.call("tab_text", "Raid")))
	check(str(chat.call("tab_text", "Raid")).contains("has joined the raid"), "raid notices go to the raid tab")
	check(not str(chat.call("tab_text", "Group")).contains("Hilde"), "the group tab leaves raid lines out")
	chat.call("show_tab_named", "Raid")
	chat.call("say", "go")
	sent = chat.get("sent")
	check(int(sent.back()["channel"]) == 11, "the raid tab speaks to the raid")
	chat.queue_free()


## Phase 38: say, shout and emote lines float over whoever said them.
func _test_speech_bubbles() -> void:
	section("speech bubbles")
	check(SpeechBubbles.bubbled(SpeechBubbles.CHANNEL_SAY) and SpeechBubbles.bubbled(SpeechBubbles.CHANNEL_SHOUT) and SpeechBubbles.bubbled(SpeechBubbles.CHANNEL_EMOTE),
		"say, shout and emote lines make bubbles")
	var ChatWindow: GDScript = load("res://scripts/ui/chat_window.gd")  # loaded, not preloaded: it needs the network autoload
	var channels: Dictionary = ChatWindow.get_script_constant_map()
	check(int(channels["CHANNEL_SAY"]) == SpeechBubbles.CHANNEL_SAY and int(channels["CHANNEL_SHOUT"]) == SpeechBubbles.CHANNEL_SHOUT
		and int(channels["CHANNEL_EMOTE"]) == SpeechBubbles.CHANNEL_EMOTE, "the bubbles' channel numbers are the chat window's")
	check(["CHANNEL_OOC", "CHANNEL_TELL", "CHANNEL_GROUP", "CHANNEL_SYSTEM"].all(func(c: String) -> bool: return not SpeechBubbles.bubbled(int(channels[c]))),
		"out of character, tells, group and system lines do not")
	for ch: int in SpeechBubbles.COLORS:
		check(SpeechBubbles.COLORS[ch] == (channels["COLORS"] as Dictionary)[ch], "a bubble's colour is its channel's in the chat window")
	check(SpeechBubbles.bubble_text(SpeechBubbles.CHANNEL_EMOTE, "Aldric", "waves.") == "Aldric waves.", "an emote reads as the whole sentence")
	check(SpeechBubbles.bubble_text(SpeechBubbles.CHANNEL_SAY, "Aldric", "well met") == "well met", "a say line as the words")
	check(SpeechBubbles.tidy("  hello   from\tA\n ") == "hello from A" and SpeechBubbles.tidy("a\u0007b") == "ab", "a line is tidied as the server echoes it")
	check(SpeechBubbles.tidy("x".repeat(300)).length() == 256, "and kept to 256 bytes")
	check(SpeechBubbles.typed_bubble(" hello  from A ", "Ysolde") == "hello from A", "a typed line shows as itself, tidied")
	check(SpeechBubbles.echoes("what the ****", "what the fuck") and SpeechBubbles.echoes("hello from A", "hello from A"), "an echo may have words masked by the filter")
	check(not SpeechBubbles.echoes("hello from B", "hello from A") and not SpeechBubbles.echoes("hello", "hello from A") and not SpeechBubbles.echoes("", ""),
		"but is otherwise the same line")
	var wide: String = "é".repeat(125)  # 250 bytes
	check(SpeechBubbles.typed_bubble(wide + "  hello", "Ysolde") == wide + " hell", "cut to the wire's 256 bytes before the server tidies it")
	check(SpeechBubbles.typed_bubble("/me  waves.", "Ysolde") == "Ysolde waves." and SpeechBubbles.typed_bubble("/sh RUN", "Ysolde") == "RUN"
		and SpeechBubbles.typed_bubble("/s hi", "Ysolde") == "hi", "emotes, shouts and /say lines show as their bubble")
	check(SpeechBubbles.typed_bubble("/ooc hi", "Ysolde") == "" and SpeechBubbles.typed_bubble("/g pull", "Ysolde") == ""
		and SpeechBubbles.typed_bubble("/who all", "Ysolde") == "" and SpeechBubbles.typed_bubble("/me", "Ysolde") == "", "other channels and commands make none")
	check(near(SpeechBubbles.lifetime("hi"), 4.0) and near(SpeechBubbles.lifetime("x".repeat(256)), 10.0), "a line stays 4 to 10 seconds")
	check(SpeechBubbles.lifetime("x".repeat(60)) > SpeechBubbles.lifetime("x".repeat(20)), "longer lines longer")
	var holder: Node3D = Node3D.new()
	root.add_child(holder)
	var cam: Camera3D = Camera3D.new()
	holder.add_child(cam)
	cam.position = Vector3(0.0, 2.0, 10.0)
	cam.current = true
	var layer: CanvasLayer = CanvasLayer.new()
	root.add_child(layer)
	var b: SpeechBubbles = SpeechBubbles.new()
	layer.add_child(b)
	var stand_in: GDScript = GDScript.new()  # a speaker with nothing but a place over its head
	stand_in.source_code = "extends Node3D\nvar seen: bool = true\nfunc bubble_point() -> Vector3:\n\treturn global_position + Vector3.UP * 2.0\nfunc bubble_visible() -> bool:\n\treturn seen\n"
	stand_in.reload()
	var speaker := func(at: Vector3) -> Node3D:
		var n: Node3D = stand_in.new() as Node3D
		holder.add_child(n)
		n.position = at
		return n
	var folk_spawn: Dictionary = {"entity_id": 21, "kind": 1, "name": "an Emberhold townsman", "race": "human", "class_id": "", "level": 5,
		"x": 0.0, "y": 0.0, "z": 0.0, "yaw": 0.0, "hp_pct": 100, "flags": 0, "scale": 1.0, "gender": 1, "flags2": RemoteEntity.FLAG2_CIVILIAN,
		"model": "", "owner_id": 0}
	var folk: RemoteEntity = RemoteEntity.new()
	folk.setup(folk_spawn, 0.0)
	holder.add_child(folk)
	await process_frame
	cam.look_at(Vector3(0.0, 1.5, 0.0))
	var tag: Label3D = folk.get("_tag") as Label3D
	check(folk.bubble_point().y > tag.global_position.y, "a bubble sits over the name tag")
	b.say(folk, SpeechBubbles.CHANNEL_SAY, "an Emberhold townsman", "Fine day for it.")
	b.place(cam)
	check(str(b.lines_of(folk)) == str(["Fine day for it."]), "a line goes up over the speaker: %s" % str(b.lines_of(folk)))
	check(b.showing(folk), "and shows")
	var box: Control = b.get_child(0) as Control
	var over: Vector2 = cam.unproject_position(tag.global_position)
	check(box.position.y + box.size.y < over.y and absf(box.position.x + box.size.x * 0.5 - over.x) < 2.0, "above the name, centred on it")
	b.say(folk, int(channels["CHANNEL_OOC"]), "an Emberhold townsman", "not over a head")
	check(b.lines_of(folk).size() == 1, "an out-of-character line does not go up")
	for line: String in ["Two.", "Three.", "Four."]:
		b.say(folk, SpeechBubbles.CHANNEL_SAY, "an Emberhold townsman", line)
	check(str(b.lines_of(folk)) == str(["Two.", "Three.", "Four."]), "three lines at most, the newest at the bottom: %s" % str(b.lines_of(folk)))
	var long_line: String = "So many words that a single line of them would run right across the screen and past it."
	b.say(folk, SpeechBubbles.CHANNEL_SAY, "an Emberhold townsman", long_line)
	b.place(cam)
	check(box.size.x <= SpeechBubbles.MAX_WIDTH + 40.0, "a long line wraps: %.0f px wide" % box.size.x)
	folk.visible = false
	b.place(cam)
	check(not b.showing(folk), "not drawn while the speaker is not")
	folk.visible = true
	# Too far for a say line; a shout carries.
	var far: Node3D = speaker.call(Vector3(0.0, 0.0, -60.0)) as Node3D
	b.say(far, SpeechBubbles.CHANNEL_SAY, "Brenna", "can you hear me")
	b.place(cam)
	check(not b.showing(far), "a say line 70 m off is not drawn")
	b.say(far, SpeechBubbles.CHANNEL_SHOUT, "Brenna", "CAN YOU HEAR ME")
	b.place(cam)
	check(b.showing(far), "a shout is")
	var aside: SpeechBubbles = SpeechBubbles.new()  # its own layer's clock, so the lines above keep theirs
	layer.add_child(aside)
	var echo: Node3D = speaker.call(Vector3(2.0, 0.0, -60.0)) as Node3D
	aside.say(echo, SpeechBubbles.CHANNEL_SHOUT, "Dara", "WAIT")
	aside.say(echo, SpeechBubbles.CHANNEL_SAY, "Dara", "I said wait for me, the road is long and I am slow")
	aside.place(cam)
	check(aside.showing(echo), "a shout carries the say line under it")
	aside.step(SpeechBubbles.lifetime("WAIT") + 0.01)
	aside.place(cam)
	check(aside.lines_of(echo).size() == 1 and not aside.showing(echo), "once the shout is gone, a say line left 70 m off is not drawn")
	aside.queue_free()
	echo.queue_free()
	var behind: Node3D = speaker.call(Vector3(0.0, 0.0, 20.0)) as Node3D
	b.say(behind, SpeechBubbles.CHANNEL_SAY, "Corvin", "over here")
	b.place(cam)
	check(not b.showing(behind), "nor one behind the camera")
	check(b.get_child(b.get_child_count() - 1) == box, "the nearest speaker's bubbles draw on top")
	# Lines fade, then go; a speaker with nothing left goes too.
	var short_life: float = SpeechBubbles.lifetime("Two.")
	check(str(b.lines_of(folk)) == str(["Three.", "Four.", long_line]), "the fourth line pushed out the oldest")
	b.step(short_life - SpeechBubbles.FADE * 0.5)
	var fading: Control = box.get_child(1) as Control  # after the tail: the oldest line
	check(b.lines_of(folk).size() == 3 and fading.modulate.a < 0.75 and fading.modulate.a > 0.25, "fading out at the end: %.2f" % fading.modulate.a)
	b.step(SpeechBubbles.FADE)
	check(str(b.lines_of(folk)) == str([long_line]), "then gone when their time is up: %s" % str(b.lines_of(folk)))
	b.step(SpeechBubbles.lifetime(long_line))
	check(b.lines_of(folk).is_empty() and b.speaker_count() == 0, "all gone in time")
	# A speaker who leaves takes their bubbles with them.
	b.say(behind, SpeechBubbles.CHANNEL_SAY, "Corvin", "bye")
	behind.free()
	b.step(0.01)
	check(b.speaker_count() == 0, "a speaker gone from the world takes their bubbles")
	# Phase 52: two talking face to face, seen end on: the nearer one's bubble stays over its head, the farther one's
	# goes up above it (no tail), neither covering the other.
	var front: Node3D = speaker.call(Vector3(0.0, 0.0, 0.0)) as Node3D
	var back: Node3D = speaker.call(Vector3(0.3, 0.0, -1.4)) as Node3D
	b.say(front, SpeechBubbles.CHANNEL_SAY, "Townswoman", "Morning! Or near enough.")
	b.say(back, SpeechBubbles.CHANNEL_SAY, "Gardener", "The north oven's baker has taken on a girl from Thornwood. Bread's gone all leafy.")
	b.place(cam)
	var front_box: Control = null
	var back_box: Control = null
	for c: Node in b.get_children():
		var t: String = str(c.find_children("*", "Label", true, false).map(func(l: Node) -> String: return (l as Label).text))
		if t.contains("Morning"):
			front_box = c as Control
		elif t.contains("leafy"):
			back_box = c as Control
	check(front_box != null and back_box != null and front_box.visible and back_box.visible, "both talkers' bubbles show")
	if front_box != null and back_box != null:
		var head: Vector2 = cam.unproject_position(front.call("bubble_point") as Vector3)
		check(absf(front_box.position.y + front_box.size.y + 8.0 - head.y) < 1.5, "the nearer one's stays over its head")
		check(not Rect2(front_box.position, front_box.size).intersects(Rect2(back_box.position, back_box.size)), "the farther one's does not cover it")
		check(back_box.position.y + back_box.size.y <= front_box.position.y, "it goes up above it")
		var back_tail: Polygon2D = back_box.find_children("*", "Polygon2D", true, false)[0] as Polygon2D if not back_box.find_children("*", "Polygon2D", true, false).is_empty() else null
		check(back_tail == null or back_tail.modulate.a == 0.0, "without its tail")
	b.step(SpeechBubbles.lifetime("x".repeat(256)) + 1.0)
	front.queue_free()
	back.queue_free()
	# At the very top of the screen, no room above: beside them, clear of every one, on the screen.
	var screen: Vector2 = Vector2(1280.0, 720.0)
	var placed: Array[Rect2] = [Rect2(500.0, 10.0, 260.0, 40.0)]
	for k: int in 2:
		var want: Rect2 = Rect2(500.0, 10.0, 260.0, 40.0)
		placed.append(SpeechBubbles._clear_place(want, placed, screen) if SpeechBubbles._overlaps(want, placed) else want)
	var clear: bool = true
	for x: int in placed.size():
		for y: int in range(x + 1, placed.size()):
			clear = clear and not placed[x].intersects(placed[y])
	check(clear, "three bubbles at the top of the screen cover none of each other")
	check(placed.all(func(r: Rect2) -> bool: return r.position.x >= 0.0 and r.end.x <= screen.x and r.position.y >= 0.0), "and all are on the screen")
	var below: Rect2 = SpeechBubbles._clear_place(Rect2(500.0, 300.0, 260.0, 40.0), [Rect2(500.0, 310.0, 260.0, 40.0)] as Array[Rect2], screen)
	check(below.end.y <= 310.0, "with room above, it goes up, not aside")
	var low: Rect2 = SpeechBubbles._clear_place(Rect2(500.0, 730.0, 260.0, 40.0), [Rect2(500.0, 750.0, 260.0, 40.0), Rect2(1000.0, 600.0, 260.0, 40.0)] as Array[Rect2], screen)
	check(low.end.y <= screen.y and low.position.y >= 0.0, "a speaker below the screen's edge has its bubble put on the screen")
	var lone: Rect2 = SpeechBubbles._clear_place(Rect2(500.0, 730.0, 260.0, 40.0), [Rect2(500.0, 750.0, 260.0, 40.0)] as Array[Rect2], screen)
	check(lone.end.y <= screen.y and lone.position.y >= 0.0, "even with no other place, it is pulled onto the screen")
	# Many speakers at once: the one who spoke longest ago makes way.
	var crowd: Array[Node3D] = []
	for i: int in SpeechBubbles.MAX_SPEAKERS + 1:
		crowd.append(speaker.call(Vector3(float(i) - 6.0, 0.0, -5.0)) as Node3D)
		b.say(crowd[i], SpeechBubbles.CHANNEL_SAY, "Crowd %d" % i, "line %d" % i)
	check(b.speaker_count() == SpeechBubbles.MAX_SPEAKERS and b.lines_of(crowd[0]).is_empty() and b.lines_of(crowd[SpeechBubbles.MAX_SPEAKERS]).size() == 1,
		"a crowd shows %d speakers, the quietest making way" % SpeechBubbles.MAX_SPEAKERS)
	b.clear()
	check(b.speaker_count() == 0, "cleared at once")
	layer.queue_free()
	holder.queue_free()
	await process_frame


func _test_social_ui() -> void:
	section("social ui")
	var SocialUi: GDScript = load("res://scripts/ui/social_ui.gd")
	var screen: Control = Control.new()
	screen.size = Vector2(1280, 720)
	get_root().add_child(screen)
	var ui: Control = SocialUi.new()
	screen.add_child(ui)
	await process_frame
	ui.set("my_name", "Aldric")
	var members: Array = []
	var names: Array = ["Aldric", "Brenna", "Corvin", "Dorian", "Elsbeth", "Fenwick"]
	for i: int in names.size():
		members.append({"name": names[i], "class_id": "warrior", "level": 10, "zone": "The Emberglade", "entity_id": 100 + i,
			"hp_pct": 100 - i * 10, "mana_pct": 255 if i % 2 == 0 else 50, "endurance_pct": 80, "dead": i == 5})
	ui.call("set_group", {"group_id": 3, "leader": "Aldric", "loot_rule": 1, "members": members})
	await process_frame
	check(bool(ui.call("group_visible")), "joining a group opens the group window")
	check((ui.get("_group_rows") as Control).get_child_count() == 6, "six member rows")
	check(int(ui.call("member_entity", 0)) == 101, "F2 targets the first other member")
	check(int(ui.call("member_entity", 4)) == 105, "F6 the fifth")
	check(int(ui.call("member_entity", 5)) == 0, "no seventh")
	var gb: Dictionary = ui.get("_group_buttons")
	check(not (gb["kick"] as Button).disabled, "the leader can kick")
	ui.call("select_member", "Corvin")
	(gb["kick"] as Button).emit_signal("pressed")
	var sent: Array = ui.get("sent")
	check(sent.size() > 0 and str(sent.back()) == "kick Corvin", "kick names the selected member: %s" % str(sent))
	ui.call("set_group", {"group_id": 3, "leader": "Brenna", "loot_rule": 0, "members": members})
	check((gb["kick"] as Button).disabled, "a member cannot kick")
	# Phase 12: a member who left the world keeps a greyed row without bars.
	var with_offline: Array = members.duplicate(true)
	(with_offline[2] as Dictionary)["online"] = false
	(with_offline[2] as Dictionary)["entity_id"] = 0
	ui.call("set_group", {"group_id": 3, "leader": "Aldric", "loot_rule": 0, "members": with_offline})
	await process_frame
	var offline_row: Control = (ui.get("_group_rows") as Control).get_child(2) as Control
	var head: Label = offline_row.get_child(0).get_child(0) as Label
	check(head.text.contains("(offline)"), "an offline member is marked: %s" % head.text)
	check(offline_row.get_child(0).get_child_count() == 1, "and has no bars")
	check(int(ui.call("member_entity", 1)) == 0, "F3 cannot target someone offline")
	# Guild window: tools follow the rank's permissions.
	var ranks: Array = [{"name": "Leader", "permissions": 127}, {"name": "Officer", "permissions": 63}, {"name": "Member", "permissions": 33},
		{"name": "Recruit", "permissions": 32}]
	var roster: Array = [{"name": "Aldric", "rank": 3, "level": 10, "class_id": "warrior", "zone": "Emberhold", "online": true},
		{"name": "Brenna", "rank": 0, "level": 12, "class_id": "cleric", "zone": "", "online": false}]
	ui.call("set_guild", {"guild_id": 9, "name": "The Iron Vow", "motd": "Raid at dusk", "my_rank": 3, "ranks": ranks, "members": roster})
	ui.call("toggle_guild")
	await process_frame
	var gu: Dictionary = ui.get("_guild_buttons")
	check(str((ui.get("_guild_title") as Label).text).contains("The Iron Vow"), "the guild window names the guild")
	check(str((ui.get("_guild_motd") as Label).text).contains("Raid at dusk"), "...and shows the message of the day")
	check(not (ui.get("_guild_motd_edit") as Control).visible, "a recruit cannot set the message of the day")
	check((gu["invite"] as Button).disabled, "nor invite")
	check(not (gu["disband"] as Button).visible, "nor disband")
	ui.call("set_guild", {"guild_id": 9, "name": "The Iron Vow", "motd": "", "my_rank": 0, "ranks": ranks, "members": roster})
	check((ui.get("_guild_motd_edit") as Control).visible, "the leader can")
	check((gu["disband"] as Button).visible, "the leader can disband")
	check((ui.get("_guild_rows") as Control).get_child_count() == 2, "the roster lists both members")
	ui.call("set_guild", {"guild_id": 0, "name": "", "motd": "", "my_rank": 0, "ranks": ranks, "members": []})
	check((ui.get("_guild_create") as Control).visible, "out of a guild: found one")
	# Friends and who.
	ui.call("set_friends", {"friends": [{"name": "Brenna", "online": true, "level": 12, "class_id": "cleric", "zone": "Emberhold"},
		{"name": "Corvin", "online": false, "level": 0, "class_id": "", "zone": ""}], "ignored": ["Spammer"], "muted_channels": 16})
	check((ui.get("_friend_rows") as Control).get_child_count() == 2, "both friends listed")
	check((ui.get("_ignore_rows") as Control).get_child_count() == 1, "the ignore list")
	var ch: Dictionary = ui.get("_channel_checks")
	check(not (ch["ooc"] as CheckBox).button_pressed, "OOC (bit 4) shows as off")
	check((ch["say"] as CheckBox).button_pressed, "say is on")
	var many: Array = []
	for i: int in 64:
		many.append({"name": "Friend%c" % (65 + i % 26), "online": false, "level": 0, "class_id": "", "zone": ""})
	ui.call("set_friends", {"friends": many, "ignored": [], "muted_channels": 0})
	ui.call("toggle_friends")
	await process_frame
	check(bool(ui.call("windows_on_screen")), "sixty-four friends still fit on screen (the list scrolls)")
	ui.call("toggle_friends")
	ui.call("toggle_friends")
	ui.call("show_who", {"query": "all warrior", "total": 2, "entries": [
		{"name": "Aldric", "level": 10, "class_id": "warrior", "race": "highlander", "zone": "Emberhold", "guild": "The Iron Vow", "gm": false, "group_size": 6},
		{"name": "Dorian", "level": 11, "class_id": "warrior", "race": "deepkin", "zone": "Cragmouth", "guild": "", "gm": true, "group_size": 0}]})
	await process_frame
	check(bool(ui.call("who_visible")), "who results open their window")
	check((ui.get("_who_rows") as Control).get_child_count() == 2, "two who rows")
	# Invitations answer with the right command.
	ui.call("show_invite", {"kind": 1, "from_name": "Brenna", "guild_name": "The Iron Vow", "expires_ms": 60000})
	check(bool(ui.call("invite_visible")), "a guild invitation pops up")
	ui.call("answer_invite", true)
	sent = ui.get("sent")
	check(str(sent.back()) == "guildjoin", "accepting a guild invitation joins")
	ui.call("show_invite", {"kind": 0, "from_name": "Brenna", "guild_name": "", "expires_ms": 60000})
	ui.call("answer_invite", false)
	sent = ui.get("sent")
	check(str(sent.back()) == "decline", "declining a group invitation")
	# Phase 14: the raid window. Aldric leads group 1 and the raid; three groups, one member offline.
	ui.call("set_group", {"group_id": 3, "leader": "Aldric", "loot_rule": 0, "members": members})
	var raiders: Array = []
	var raid_names: Array = ["Aldric", "Brenna", "Garrick", "Hilde", "Ivo", "Juna", "Kestrel"]
	var raid_groups: Array = [1, 1, 2, 2, 3, 3, 3]
	for i: int in raid_names.size():
		raiders.append({"group": raid_groups[i], "name": raid_names[i], "class_id": "cleric", "level": 55, "entity_id": 200 + i,
			"hp_pct": 90, "group_leader": i in [0, 2, 4], "dead": i == 5, "online": i != 6})
	check(not bool(ui.call("raid_visible")), "the raid window waits for a raid")
	ui.call("set_raid", {"raid_id": 4, "leader": "Aldric", "loot_rule": 0, "max_groups": 12, "members": raiders})
	await process_frame
	check(bool(ui.call("raid_visible")), "joining a raid opens the raid window")
	check((ui.get("_raid_grid") as Control).get_child_count() == 3, "one box per group")
	check(str((ui.get("_raid_title") as Label).text).contains("3 groups, 7 members"), "the title counts them: %s" % (ui.get("_raid_title") as Label).text)
	var rb: Dictionary = ui.get("_raid_buttons")
	check(not (rb["invite"] as Button).disabled and not (rb["disband"] as Button).disabled, "the raid leader invites and disbands")
	check((rb["kick"] as Button).disabled, "removing a group needs someone chosen")
	ui.call("select_raider", "Hilde")
	check(not (rb["kick"] as Button).disabled, "...then it is ready")
	(rb["kick"] as Button).emit_signal("pressed")
	sent = ui.get("sent")
	check(str(sent.back()) == "raidkick Hilde", "remove names the chosen raider: %s" % str(sent.back()))
	(rb["leader"] as Button).emit_signal("pressed")
	sent = ui.get("sent")
	check(str(sent.back()) == "raidleader Hilde", "make leader too")
	(ui.get("_raid_loot") as OptionButton).item_selected.emit(1)
	sent = ui.get("sent")
	check(str(sent.back()) == "raidloot ng", "the loot rule")
	var box3: Control = (ui.get("_raid_grid") as Control).get_child(2) as Control
	var offline_label: Label = box3.get_child(0).get_child(3).get_child(0).get_child(0) as Label
	check(offline_label.text.contains("offline"), "an offline raider is marked: %s" % offline_label.text)
	# Another member's view: no leader tools, and only a group leader takes the group out.
	ui.call("set_raid", {"raid_id": 4, "leader": "Garrick", "loot_rule": 1, "max_groups": 12, "members": raiders})
	check((rb["invite"] as Button).disabled and (rb["disband"] as Button).disabled, "a raider who does not lead cannot invite or disband")
	check(not (rb["leave"] as Button).disabled, "Aldric still leads his group, so he can take it out")
	check((ui.get("_raid_loot") as OptionButton).selected == 1, "the loot rule shows")
	# Phase 15: the main assist and marks. Aldric is the main assist here: he marks, but cannot name one.
	ui.call("set_raid", {"raid_id": 4, "leader": "Garrick", "loot_rule": 1, "max_groups": 12, "members": raiders,
		"main_assist": "Aldric", "marks": [{"slot": 1, "entity_id": 900}]})
	check(str((ui.get("_raid_title") as Label).text).contains("main assist Aldric"), "the title names the main assist")
	check((rb["assist"] as Button).disabled, "only the raid leader names the main assist")
	check(not (rb["mark"] as Button).disabled and not (rb["unmark"] as Button).disabled, "the main assist marks targets")
	check((rb["assist_ma"] as Button).disabled, "the main assist has nobody to assist")
	(rb["mark"] as Button).emit_signal("pressed")
	sent = ui.get("sent")
	check(str(sent.back()) == "mark 2", "a new mark takes the next free number: %s" % str(sent.back()))
	ui.call("set_raid", {"raid_id": 4, "leader": "Aldric", "loot_rule": 1, "max_groups": 12, "members": raiders,
		"main_assist": "Hilde", "marks": []})
	ui.call("select_raider", "Hilde")
	check(not (rb["assist"] as Button).disabled and (rb["unmark"] as Button).disabled, "the leader names one; no marks to clear")
	(rb["assist"] as Button).emit_signal("pressed")
	sent = ui.get("sent")
	check(str(sent.back()) == "raidassist =Hilde", "main assist names the chosen raider")
	(rb["assist_ma"] as Button).emit_signal("pressed")
	sent = ui.get("sent")
	check(str(sent.back()) == "assist Hilde", "Assist names the main assist (even with another player targeted): %s" % str(sent.back()))
	# Phase 20: main tanks and the puller. The leader names them; roles show on each row; a main tank marks.
	ui.call("select_raider", "Hilde")
	check(not (rb["tank"] as Button).disabled and not (rb["puller"] as Button).disabled, "the leader names main tanks and the puller")
	check((rb["untank"] as Button).disabled and (rb["tmt"] as Button).disabled, "no main tank yet: nothing to clear or target")
	(rb["tank"] as Button).emit_signal("pressed")
	sent = ui.get("sent")
	check(str(sent.back()) == "maintank =Hilde", "Main tank names the chosen raider: %s" % str(sent.back()))
	(rb["puller"] as Button).emit_signal("pressed")
	sent = ui.get("sent")
	check(str(sent.back()) == "puller =Hilde", "Puller names the chosen raider")
	ui.call("set_raid", {"raid_id": 4, "leader": "Garrick", "loot_rule": 1, "max_groups": 12, "members": raiders,
		"main_assist": "Hilde", "marks": [], "tank1": "", "tank2": "Aldric", "tank3": "", "puller": "Hilde"})
	check(str(ui.call("raid_roles", ui.get("raid"), "Hilde")) == "MA PL", "the main assist who pulls: %s" % str(ui.call("raid_roles", ui.get("raid"), "Hilde")))
	check(str(ui.call("raid_roles", ui.get("raid"), "Aldric")) == "MT2", "main tank 2")
	check(not (rb["mark"] as Button).disabled, "a main tank marks targets")
	check((rb["tank"] as Button).disabled and (rb["untank"] as Button).disabled, "only the raid leader names or clears main tanks")
	check((rb["tmt"] as Button).disabled, "the only main tank has nobody to target")
	var row_text: String = ""
	for g: Node in (ui.get("_raid_grid") as Control).get_children():
		for lbl: Node in g.find_children("*", "Label", true, false):
			if (lbl as Label).text.begins_with("Aldric"):
				row_text = (lbl as Label).text
	check(row_text.contains("[MT2]"), "the main tank's row shows the role: %s" % row_text)
	ui.call("set_raid", {"raid_id": 4, "leader": "Garrick", "loot_rule": 1, "max_groups": 12, "members": raiders,
		"main_assist": "", "marks": [], "tank1": "Garrick", "tank2": "", "tank3": "", "puller": ""})
	check(not (rb["tmt"] as Button).disabled, "a raider targets the main tank")
	(rb["tmt"] as Button).emit_signal("pressed")
	sent = ui.get("sent")
	check(str(sent.back()) == "tmt", "Target tank asks for the first main tank here")
	# The leader may pick their own row to take a role, but cannot remove their own group or hand the lead to
	# themselves.
	ui.call("set_raid", {"raid_id": 4, "leader": "Aldric", "loot_rule": 1, "max_groups": 12, "members": raiders})
	ui.call("select_raider", "Aldric")
	check(not (rb["tank"] as Button).disabled and not (rb["puller"] as Button).disabled, "the leader names themselves main tank or puller")
	check((rb["kick"] as Button).disabled and (rb["leader"] as Button).disabled, "but does not remove or lead-hand to themselves")
	ui.call("set_raid", {"raid_id": 4, "leader": "Garrick", "loot_rule": 1, "max_groups": 12, "members": raiders})
	ui.call("show_invite", {"kind": 3, "from_name": "Brenna", "guild_name": "Rats in the Cellar", "expires_ms": 60000})  # Phase 60
	check((ui.get("_invite_text") as Label).text.contains("Brenna shares a quest with you: Rats in the Cellar"), "a shared quest asks first")
	ui.call("answer_invite", false)
	var answers: Array = []
	ui.connect("ask_answered", func(id: int, yes: bool) -> void: answers.append([id, yes]))
	ui.call("show_invite", {"kind": 4, "from_name": "Brenna", "guild_name": "level 12 Cleric", "expires_ms": 60000, "ask_id": 7})  # Phase 64
	check((ui.get("_invite_text") as Label).text == "Brenna (level 12 Cleric) read your notice and asks to join you.", "someone answers our notice")
	ui.call("answer_invite", true)
	check(answers == [[7, true]], "and is let in")
	ui.call("show_invite", {"kind": 5, "from_name": "Borin", "guild_name": "level 50 Warrior, leading 5", "expires_ms": 60000, "ask_id": 8})
	check((ui.get("_invite_text") as Label).text.contains("asks to join your raid"), "a group's leader asks for the raid")
	ui.call("answer_invite", false)
	check(answers.back() == [8, false], "and is turned away")
	ui.call("show_invite", {"kind": 4, "from_name": "Brenna", "guild_name": "level 12 Cleric", "expires_ms": 60000, "ask_id": 9})
	ui.call("close_ask", 8)
	check(bool(ui.call("invite_visible")), "another's popup stays")
	ui.call("close_ask", 9)
	check(not bool(ui.call("invite_visible")) and answers.size() == 2, "one answered on the board closes")
	# Those who ask to join us wait for whatever else we were asked, and for each other.
	ui.call("show_invite", {"kind": 4, "from_name": "Brenna", "guild_name": "level 12 Cleric", "expires_ms": 60000, "ask_id": 10})
	ui.call("show_invite", {"kind": 0, "from_name": "Garrick", "guild_name": "", "expires_ms": 60000, "ask_id": 0})
	check((ui.get("_invite_text") as Label).text == "Garrick invites you to join a group.", "an invitation goes before one who asks")
	for i: int in [11, 12, 13]:
		ui.call("show_invite", {"kind": 4, "from_name": "Asker%d" % i, "guild_name": "level 9 Monk", "expires_ms": 0 if i == 12 else 60000, "ask_id": i})
	check((ui.get("_invite_text") as Label).text.begins_with("Garrick"), "and is not pushed aside by any")
	ui.call("close_ask", 11)
	ui.call("answer_invite", false)
	check((ui.get("_invite_text") as Label).text.begins_with("Brenna") and bool(ui.call("invite_visible")), "then the first who asked")
	ui.call("answer_invite", true)
	check(answers.back() == [10, true] and (ui.get("_invite_text") as Label).text.begins_with("Asker13"), "and the next who still does")
	ui.call("answer_invite", false)
	check(answers.back() == [13, false] and not bool(ui.call("invite_visible")), "until there is nobody left")
	for i: int in [14, 15]:
		ui.call("show_invite", {"kind": 4, "from_name": "Asker%d" % i, "guild_name": "level 9 Monk", "expires_ms": 60000, "ask_id": i})
	var shut: Button = (ui.get("_invite_win") as Node).find_children("*", "Button", true, false).filter(func(b: Button) -> bool: return b.text == "x")[0]
	shut.pressed.emit()
	check((ui.get("_invite_text") as Label).text.begins_with("Asker15") and bool(ui.call("invite_visible")) and answers.size() == 4, "one closed unanswered makes way too")
	shut.pressed.emit()
	check(not bool(ui.call("invite_visible")), "and so does the last")
	ui.call("show_invite", {"kind": 2, "from_name": "Garrick", "guild_name": "", "expires_ms": 60000})
	check(str((ui.get("_invite_text") as Label).text).contains("invites your group to join a raid"), "a raid invitation pops up")
	ui.call("answer_invite", true)
	sent = ui.get("sent")
	check(str(sent.back()) == "raidaccept", "accepting a raid invitation")
	await process_frame
	check(bool(ui.call("windows_on_screen")), "a raid of three groups fits on screen")
	var twelve: Array = []
	for g: int in 12:
		for k: int in 6:
			twelve.append({"group": g + 1, "name": "R%d_%d" % [g, k], "class_id": "warrior", "level": 60, "entity_id": 0,
				"hp_pct": 100, "group_leader": k == 0, "dead": false, "online": true})
	ui.call("set_raid", {"raid_id": 4, "leader": "R0_0", "loot_rule": 0, "max_groups": 12, "members": twelve})
	await process_frame
	check((ui.get("_raid_grid") as Control).get_child_count() == 12, "a full raid: twelve groups")
	check(bool(ui.call("windows_on_screen")), "a full raid of 72 still fits on screen (the groups scroll)")
	var raid_rect: Rect2 = (ui.get("_raid_win") as Control).get_global_rect()
	check(raid_rect.end.y <= 460.0, "the raid window stays above the chat window (bottom at %.0f)" % raid_rect.end.y)
	ui.call("set_raid", {"raid_id": 0, "leader": "", "loot_rule": 0, "max_groups": 12, "members": []})
	check((ui.get("_raid_grid") as Control).get_child_count() == 1, "out of the raid: a hint how to form one")
	await process_frame
	check(bool(ui.call("windows_on_screen")), "the social windows lie inside a 1280x720 screen")
	ui.call("close_windows")
	check(not bool(ui.call("any_window_open")), "Escape closes them")
	screen.queue_free()
	await _test_master_loot()


## Phase 14: the master looter's loot window has a Give menu of who was at the kill (not themselves).
func _test_master_loot() -> void:
	section("master loot")
	var ItemUiScript: GDScript = load("res://scripts/ui/item_ui.gd")
	var ui: Control = ItemUiScript.new()
	get_root().add_child(ui)
	await process_frame
	ui.set("my_name", "Aldric")
	var given: Array = []
	ui.connect("loot_give", func(i: int, to: String) -> void: given.append([i, to]))
	var w: Dictionary = {"corpse_id": 9, "name": "the Obsidian Tyrant's corpse", "coin": 0, "master": true,
		"party": ["Aldric", "Hilde", "Brenna"],
		"items": [{"index": 0, "item_id": "plate_t1_chest", "count": 1, "owner": "", "mine": true},
			{"index": 1, "item_id": "rat_whisker", "count": 2, "owner": "", "mine": true}]}
	ui.call("show_loot", w)
	await process_frame
	var menus: Array = (ui.get("_loot_list") as Node).find_children("*", "MenuButton", true, false)
	check(menus.size() == 2, "a Give menu on each item")
	var pop: PopupMenu = (menus[0] as MenuButton).get_popup()
	check(pop.item_count == 2 and pop.get_item_text(0) == "Brenna" and pop.get_item_text(1) == "Hilde", "who was there, sorted, without you")
	pop.index_pressed.emit(1)
	check(given.size() == 1 and int(given[0][0]) == 0 and str(given[0][1]) == "Hilde", "giving names the item and the raider: %s" % str(given))
	w["master"] = false
	ui.call("show_loot", w)
	await process_frame
	check((ui.get("_loot_list") as Node).find_children("*", "MenuButton", true, false).is_empty(), "no Give menu for anyone else")
	ui.queue_free()


# ------------------------------------------------------------------ Phase 8: settings, audio, login polish

func _test_keybinds() -> void:
	section("keybinds")
	var d: Dictionary = KeybindsLib.defaults()
	check(d.size() == KeybindsLib.ACTIONS.size(), "every action has default keys")
	var seen: Dictionary = {}
	var clash: bool = false
	for action: String in d.keys():
		for k: int in d[action]:
			clash = clash or seen.has(k)
			seen[k] = action
	check(not clash, "no key is bound to two actions by default")
	check(not seen.has(KEY_ESCAPE) and not seen.has(KEY_ENTER), "reserved keys are not bindable")
	check(Array(d.get("target_main_tank", [])) == [KEY_F7], "Phase 21: F7 targets the raid's main tank (/tmt)")
	var binds: Dictionary = KeybindsLib.defaults()
	var changed: Array[String] = KeybindsLib.rebind(binds, "auto_attack", KEY_W)
	check(changed.has("move_forward") and changed.has("auto_attack"), "rebinding to a taken key reports both actions")
	check(Array(binds["auto_attack"])[0] == KEY_W and not Array(binds["move_forward"]).has(KEY_W), "the key moves; it is never shared")
	check(Array(binds["move_forward"]).has(KEY_UP), "the other action keeps its second key")
	check(KeybindsLib.rebind(binds, "auto_attack", KEY_ESCAPE).is_empty(), "Escape cannot be bound")
	check(KeybindsLib.rebind(binds, "no_such_action", KEY_Z).is_empty(), "unknown actions are refused")
	var saved: Dictionary = KeybindsLib.to_config(binds)
	check(saved.has("auto_attack") and not saved.has("inventory"), "only changed actions are saved")
	var restored: Dictionary = KeybindsLib.from_config(saved)
	check(Array(restored["auto_attack"]) == Array(binds["auto_attack"]), "saved bindings load back")
	var hand_edited: Dictionary = KeybindsLib.from_config({"loot": "%d" % KEY_I, "inventory": "x,%d" % KEY_ESCAPE, "bogus": "5"})
	check(Array(hand_edited["inventory"]).is_empty() or not Array(hand_edited["inventory"]).has(KEY_ESCAPE), "bad keycodes and reserved keys are dropped")
	var holders: int = 0
	for action: String in hand_edited.keys():
		if Array(hand_edited[action]).has(KEY_I):
			holders += 1
	check(holders == 1, "a key claimed twice in a hand-edited file stays with one action")
	# Phase 14: Y became the raid window's default; a player who had already put the guild window on Y keeps it.
	var older: Dictionary = KeybindsLib.from_config({"guild_window": "%d" % KEY_Y})
	check(Array(older["guild_window"]) == [KEY_Y], "a saved key keeps its action over a new default")
	check(not Array(older["raid_window"]).has(KEY_Y), "...and the new action does without it")
	check(Array(KeybindsLib.defaults()["raid_window"]) == [KEY_Y], "Y opens the raid window by default")
	check(KeybindsLib.key_name([]) == "(unbound)", "unbound actions read as unbound")


func _test_server_probe() -> void:
	section("server probe")
	var ok: Dictionary = Probe.parse({"ok": true, "message": "Welcome"}, {"motd": "Hello", "players_online": 3, "max_players": 200, "server_version": "0.1.0"})
	check(bool(ok["online"]) and bool(ok["version_ok"]) and str(ok["motd"]) == "Hello", "a status reply is parsed")
	var line: String = Probe.describe(ok)
	check(line.contains("3 players") and line.contains("200") and line.contains("0.1.0"), "the status line shows players and version: " + line)
	check(Probe.describe(Probe.parse({"ok": true}, {"players_online": 1})).contains("1 player"), "one player is singular")
	var old: Dictionary = Probe.parse({"ok": false, "message": "Please update your client."}, {})
	check(Probe.describe(old) == "Please update your client.", "a version mismatch shows the server's message")
	check(Probe.describe({"online": false, "message": "The server is not answering."}).begins_with("Offline"), "an unreachable server reads offline")
	# Phase 35: an out-of-date client is told where to get the new one; only http(s) links count.
	var told: String = "Your client is out of date (protocol v18, server requires v27). Please update your client. Download the new one at https://example.org/releases/latest"
	check(Probe.download_link(told) == "https://example.org/releases/latest", "the download link is read from the refusal")
	var mark: String = "Please update your client." + Probe.DOWNLOAD_MARK
	check(Probe.download_link(mark + "https://example.org/get?next=https://mirror.example.org/c.zip") == "https://example.org/get?next=https://mirror.example.org/c.zip", "an address named inside the link's query does not replace it")
	check(Probe.download_link(mark + "https://example.org/client_(win)") == "https://example.org/client_(win)", "a closing bracket at the end stays part of the link")
	check(Probe.download_link(mark + "https://a") == "https://a", "a short host still counts")
	check(Probe.download_link("Get it at http://example.org/x") == "", "a link not given by the server's phrase is not offered")
	check(Probe.download_link("Please update your client.") == "", "no link, no button")
	check(Probe.download_link(mark + "file:///etc/passwd") == "" and Probe.download_link(mark + "javascript:alert(1)") == "", "only https links count")
	check(Probe.download_link(mark + "http://example.org/get") == "", "Phase 68: a link anybody on the way could change is not offered")
	check(Probe.download_link(mark + "https://github.com@example.org/get") == "" and Probe.download_link(mark + "https://github.com:x@example.org") == "", "nor one that says where it goes only after a login")
	check(Probe.download_link(mark + "https://example.org/a@b") == "https://example.org/a@b", "an @ in the path is only a letter")
	check(Probe.download_link(mark + "https://") == "" and Probe.download_link(mark + "https:///x") == "", "a link with no host is no link")
	check(Probe.download_link(mark + "https://example.org/a b") == "", "a link with a space is refused")


func _test_sound_events() -> void:
	section("sound events")
	var events: Dictionary = AudioLib.load_events("res://data/sounds.json")
	check(events.size() >= 15, "the sound list loads (%d events)" % events.size())
	for name: String in ["ui_click", "melee_hit", "spell_cast", "level_up", "death", "loot_coin", "tell", "ambience"]:
		check(events.has(name), "event %s is defined" % name)
	var missing: Array[String] = []
	for name: String in events.keys():
		var def: Dictionary = events[name]
		var files: Array = def.get("files", [def.get("file", "")]) as Array
		for f: Variant in files:
			if not ResourceLoader.exists(str(f)):
				missing.append("%s: %s" % [name, str(f)])
		check(["Music", "Ambient", "SFX", "UI"].has(str(def.get("bus", ""))), "%s plays on a known bus" % name)
	check(missing.is_empty(), "every sound file exists (%s)" % ", ".join(missing))
	# Phase 9: zone music and ambience by biome, boss music, footsteps per surface.
	var au: Node = root.get_node_or_null("/root/Audio")
	check(au != null, "the Audio autoload is running")
	if au != null:
		check(str(au.call("zone_event", "music", "emberhold", "town")) == "music_town", "Emberhold plays the town theme")
		check(str(au.call("zone_event", "music", "obsidian_citadel", "citadel")) == "music_choir", "a zone override wins")
		check(str(au.call("zone_event", "ambience", "gloomfen_bog", "bog")) == "amb_dark", "the bog has its own ambience")
		check(int(au.call("boss_kind", "The Emberwyrm")) == 2 and int(au.call("boss_kind", "The Rattle King")) == 1, "raid bosses and bosses are known")
		check(str(au.call("fight_music", "a grey wolf", 5)) == "music_battle" and str(au.call("fight_music", "a grey wolf", 0)) == "", "hard fights get battle music")
		check(str(au.call("step_event", "bog")) == "step_mud" and str(au.call("step_event", "town")) == "step_stone", "footsteps follow the ground")
		au.call("set_channel", "music", "music_town")
		check(str((au.get("channel_event") as Dictionary)["music"]) == "music_town", "music plays on its channel")
		au.call("set_channel", "music", "")
		_test_sound_pass(au, events)


## Phase 28: the login theme, the new ambiences, snow underfoot and creature voices.
func _test_sound_pass(au: Node, events: Dictionary) -> void:
	section("sound pass")
	check(str(au.call("login_music")) == "music_login" and bool((events["music_login"] as Dictionary).get("loop", false)), "the login theme loops")
	var theme: AudioStream = load("res://assets/audio/music_login.wav") as AudioStream
	check(theme != null and theme.get_length() > 50.0, "the theme runs the sixteen bars (%.1f s)" % (theme.get_length() if theme != null else 0.0))
	var amb: Array = [["emberhold", "town", "amb_town"], ["cragmouth", "mountain", "amb_town"], ["duskmere_shore", "shore", "amb_shore"],
		["shattered_steppe", "steppe", "amb_plains"], ["stormcrown_peaks", "peaks", "amb_highland"], ["redrock_badlands", "badlands", "amb_highland"]]
	for a: Array in amb:
		check(str(au.call("zone_event", "ambience", a[0], a[1])) == a[2], "%s sounds like %s" % [a[0], a[2]])
	check(str(au.call("zone_event", "ambience_night", "duskmere_shore", "shore")) == "amb_shore_night", "the shore keeps its waves at night")
	check(str(au.call("step_event", "tundra")) == "step_snow" and str(au.call("step_event", "peaks")) == "step_snow", "snow crunches underfoot")
	check(((events["step_snow"] as Dictionary)["files"] as Array).size() == 3, "three snow steps to vary between")
	# Voices by model: an override (wolves growl), else the body (a tarantula is an insect), people none.
	check(str(au.call("voice_family", "pf_wolf")) == "wolf" and str(au.call("voice_family", "pf_tarantula")) == "insect", "voice families by model and body")
	check(str(au.call("voice_family", "pf_forest_bandit")) == "" and str(au.call("voice_family", "no_such_model")) == "", "people and unknowns are silent")
	var wolf_death: Dictionary = au.call("voice_for", "pf_wolf", "death")
	check(str(wolf_death.get("event", "")) == "voice_wolf_death" and is_equal_approx(float(wolf_death["pitch"]), 1.0), "a wolf yelps as it dies")
	var spider_death: Dictionary = au.call("voice_for", "pf_tarantula", "death")
	check(str(spider_death.get("event", "")) == "voice_insect" and float(spider_death["pitch"]) < 1.0, "a family without a death cry uses its own, lower")
	check((au.call("voice_for", "pf_forest_bandit", "aggro") as Dictionary).is_empty(), "a bandit has no voice")
	# Humanoid by body but drawn as beasts: the model table wins on purpose (docs/DECISIONS.md, Phase 28).
	check(str(au.call("voice_family", "pf_spirit_wolf")) == "wolf" and str(au.call("voice_family", "pf_skeleton_warrior")) == "bone", "summoned pets speak too")
	check(str(au.call("voice_family", "pf_rat_kobold")) == "rat" and str(au.call("voice_family", "pf_bog_fiend")) == "slime", "skulks squeak and mirefolk gurgle, by their look")
	# A mob speaks as its spell lands on us or we resist it, not as it heals or buffs.
	var wconsts: Dictionary = (load("res://scripts/world/world.gd") as GDScript).get_script_constant_map()
	var ev: Dictionary = wconsts["Ev"]
	var strikes: Array = wconsts["VOICE_STRIKES"]
	check(strikes.has(ev["ROOT"]) and strikes.has(ev["RESIST"]) and strikes.has(ev["STUN"]) and strikes.has(ev["HIT"]), "a mob speaks as it strikes or casts at us, landed or resisted")
	check(not strikes.has(ev["HEAL"]) and not strikes.has(ev["BUFF"]) and not strikes.has(ev["DEATH"]), "but not as it heals or buffs")
	var silent: Array[String] = []
	var doc: Dictionary = AudioLib.load_doc("res://data/sounds.json")
	for model: String in (doc.get("voice_models", {}) as Dictionary).keys():
		for what: String in ["aggro", "death"]:
			if (au.call("voice_for", model, what) as Dictionary).is_empty():
				silent.append("%s %s" % [model, what])
	check(silent.is_empty(), "every voiced model has an aggro and a death sound (%s)" % ", ".join(silent))
	check((doc.get("voice_models", {}) as Dictionary).size() >= 50, "most mob models have a voice (%d)" % (doc.get("voice_models", {}) as Dictionary).size())
	var before: int = int(au.get("voices_played"))
	check(bool(au.call("mob_voice", "pf_wolf", "aggro", Vector3(3, 0, 4), 1.0)), "a wolf growls")
	check(not bool(au.call("mob_voice", "pf_forest_bandit", "aggro", Vector3.ZERO, 1.0)), "a bandit does not")
	check(int(au.get("voices_played")) == before + 1, "one voice played")
	var p3: AudioStreamPlayer3D = au.get_node_or_null("Voice0") as AudioStreamPlayer3D
	check(p3 != null and p3.global_position.is_equal_approx(Vector3(3, 0, 4)) and is_equal_approx(p3.max_distance, 45.0), "it sounds from where the mob stands, out to 45 m")
	check(p3 != null and p3.pitch_scale > 0.9 and p3.pitch_scale < 1.1, "a wolf at its own size keeps its pitch")
	au.call("mob_voice", "pf_wolf", "aggro", Vector3.ZERO, 4.0)
	var p4: AudioStreamPlayer3D = au.get_node_or_null("Voice1") as AudioStreamPlayer3D
	check(p4 != null and p4.pitch_scale < 0.8, "a huge one sounds deeper (%.2f)" % (p4.pitch_scale if p4 != null else 0.0))
	for i: int in 8:
		var v: AudioStreamPlayer3D = au.get_node_or_null("Voice%d" % i) as AudioStreamPlayer3D
		if v != null:
			v.stop()


func _test_disconnect_text() -> void:
	section("disconnect text")
	check(UiLib.disconnect_text("") == "", "no dialog without a reason")
	check(UiLib.disconnect_text("Logged out.") == "", "no dialog for a chosen logout")
	check(UiLib.disconnect_text("Connection to the server was lost.").contains("log in again"), "a lost connection explains what to do")
	check(UiLib.disconnect_text("The server is shutting down. Your character has been saved.").contains("shutting down"), "server reasons are shown as sent")


# ------------------------------------------------------------------------------ Phase 10: sealed packets

func _kat_key() -> PackedByteArray:
	var k: PackedByteArray = PackedByteArray()
	for i: int in 32:
		k.append(i)
	return k


## The same vectors as server/tests/test_packet_crypto.cpp, made with the openssl command line.
## Phase 68 (audit): one server, one pin, however its address is written; and what this client calls itself.
func _test_server_address() -> void:
	section("server address")
	var S: GDScript = load("res://scripts/session.gd")
	check(S.call("parse_address", " play.example.org ") == ["play.example.org", 7777], "a name alone gets the usual port")
	check(S.call("parse_address", "play.example.org:7000") == ["play.example.org", 7000], "a name and a port")
	check(S.call("parse_address", "::1") == ["::1", 7777], "a bare IPv6 address is not a host and a port")
	check(S.call("parse_address", "[2001:db8::1]:7000") == ["2001:db8::1", 7000] and S.call("parse_address", "[::1]") == ["::1", 7777], "one in brackets")
	for bad: String in ["", ":7777", "host:", "host:x", "host:0", "host:65536", "[::1", "[::1]x", "[]:7777", "[host]:7777", "a:b:c"]:
		check((S.call("parse_address", bad) as Array).is_empty(), "'%s' is no address" % bad)
	var key: String = str(S.call("server_key", "play.example.org:7777"))
	for same: String in ["play.example.org", "Play.Example.ORG", " play.example.org.:7777 "]:
		check(S.call("server_key", same) == key, "'%s' is the same server" % same)
	check(S.call("server_key", "play.example.org:7000") != key, "another port is another server")
	check(S.call("server_key", "[::1]:7777") == S.call("server_key", "::1"), "nor do brackets matter")
	check(S.call("server_key", "[0:0:0:0:0:0:0:1]:7777") == S.call("server_key", "::1") and S.call("server_key", "2001:DB8:0::1") == S.call("server_key", "2001:db8::0001"), "nor how an IPv6 address is shortened")
	check(S.call("server_key", "::ffff:10.0.0.1") == S.call("server_key", "::ffff:a00:1") and S.call("server_key", "::1") != S.call("server_key", "::2"), "nor how its end is written")
	var pins: ConfigFile = ConfigFile.new()
	pins.set_value("fingerprints", "play.example.org", "AA")
	check(S.call("pin_entries", pins, "play.example.org") == PackedStringArray(["play.example.org"]), "a pin kept before under the bare name is found, and named")
	pins.set_value("fingerprints", "play.example.org_7777", "BB")
	check((S.call("pin_entries", pins, "play.example.org") as PackedStringArray).size() == 2, "both, where there are both")
	check(key == "play.example.org_7777", "pins kept before are still found")
	check(S.call("client_build") == "emberfall-client " + str(ProjectSettings.get_setting("application/config/version")), "it says which version it is")


func _test_packet_crypto() -> void:
	section("packet crypto")
	var key: PackedByteArray = _kat_key()
	check(PacketCrypto.label(true, 0) == "emberfall/1 c2s 0" and PacketCrypto.label(false, 1) == "emberfall/1 s2c 1", "labels")
	check(PacketCrypto.derive_key(key, "emberfall/1 c2s 0 enc").hex_encode() == "0a229cdfd35745c76c8d05bf49a1ce7d13aa36c8316896b0490ff3a7a7168faf", "enc key vector")
	check(PacketCrypto.derive_key(key, "emberfall/1 c2s 0 mac").hex_encode() == "f638384a71d33f2a118fa4c53f24cf652f172fe90236095d1575b59bb52cf872", "mac key vector")
	var client: PacketCrypto = PacketCrypto.new(key, true)
	for i: int in 5:
		client.seal(0, "x".to_utf8_buffer())
	var text: String = "Realms of Emberfall: a sealed packet, three AES blocks."
	var kat: String = "05000000000000000633fef70c7f895ee140f068cf133c6d74845e0362215c85f7bfa3201360183de2a6804d0e84e8d724a819aef9fdcb8645e4dc62788fc688ccbed464cfabad93c310c0a0a34544"
	check(client.seal(0, text.to_utf8_buffer()).hex_encode() == kat, "sealed packet vector")
	var server: PacketCrypto = PacketCrypto.new(key, false)
	check(server.seal(1, PackedByteArray()).hex_encode() == "000000000000000038c8bf9e16be6291a6d68fc442997504", "empty packet vector")
	# The vector opens on a receiver that has had counters 0..4, and not on a fresh one (the reliable
	# channel takes only the next counter).
	var fresh: PacketCrypto = PacketCrypto.new(key, false)
	check(int(fresh.open(0, kat.hex_decode())[0]) == PacketCrypto.Open.REPLAY, "reliable: counter 5 is not the next one")
	var sender: PacketCrypto = PacketCrypto.new(key, true)
	for i: int in 5:
		fresh.open(0, sender.seal(0, "x".to_utf8_buffer()))
	var r: Array = fresh.open(0, kat.hex_decode())
	check(int(r[0]) == PacketCrypto.Open.OK and (r[1] as PackedByteArray).get_string_from_utf8() == text, "the vector opens")

	# Round trips both ways on both channels, every length up to a few blocks (the XOR tail paths).
	key = Crypto.new().generate_random_bytes(32)
	client = PacketCrypto.new(key, true)
	server = PacketCrypto.new(key, false)
	var all_ok: bool = true
	for ch: int in 2:
		for n: int in 70:
			var msg: PackedByteArray = PackedByteArray()
			for i: int in n:
				msg.append((i * 37 + n) & 0xff)
			var sealed: PackedByteArray = client.seal(ch, msg)
			var back: Array = server.open(ch, sealed)
			all_ok = all_ok and sealed.size() == n + PacketCrypto.OVERHEAD and int(back[0]) == PacketCrypto.Open.OK and back[1] == msg
			back = client.open(ch, server.seal(ch, msg))
			all_ok = all_ok and int(back[0]) == PacketCrypto.Open.OK and back[1] == msg
	check(all_ok, "round trips, 0..69 bytes, both ways, both channels")

	var good: PackedByteArray = client.seal(0, "hello world".to_utf8_buffer())
	var tamper_caught: bool = true
	for i: int in good.size():
		var bad: PackedByteArray = good.duplicate()
		bad[i] = bad[i] ^ 1
		tamper_caught = tamper_caught and int(server.open(0, bad)[0]) == PacketCrypto.Open.BAD_TAG
	check(tamper_caught, "any flipped bit is refused")
	check(int(server.open(0, good.slice(0, 23))[0]) == PacketCrypto.Open.MALFORMED, "too short")
	check(int(server.open(1, good)[0]) == PacketCrypto.Open.BAD_TAG, "another channel's keys")
	check(int(client.open(0, good)[0]) == PacketCrypto.Open.BAD_TAG, "reflected at its sender")
	check(int(server.open(0, good)[0]) == PacketCrypto.Open.OK, "the real packet opens")
	check(int(server.open(0, good)[0]) == PacketCrypto.Open.REPLAY, "reliable: each counter once")
	var u1: PackedByteArray = client.seal(1, "u1".to_utf8_buffer())
	var u2: PackedByteArray = client.seal(1, "u2".to_utf8_buffer())
	check(int(server.open(1, u2)[0]) == PacketCrypto.Open.OK, "unreliable: a lost packet is fine")
	check(int(server.open(1, u1)[0]) == PacketCrypto.Open.REPLAY, "unreliable: nothing older than the newest")


## NetClient's receive rule: unsealed only for a refused login before the first sealed packet.
func _test_net_client_sealing() -> void:
	section("net client sealing")
	var key: PackedByteArray = Crypto.new().generate_random_bytes(32)
	var net: Node = NetClient.new()
	net.enable_encryption(key)
	var server: PacketCrypto = PacketCrypto.new(key, false)
	var refused: PackedByteArray = ProtoLib.encode_auth_result({"ok": false, "message": "expired"})
	check(net._unseal(refused, 0) == refused, "a refused AuthResult may come unsealed")
	var status: PackedByteArray = ProtoLib.encode_server_status({"motd": "hi", "players_online": 1, "max_players": 10, "server_version": "x"})
	check(net._unseal(status, 0) == status, "so may a ServerStatus that ENet resent late")
	var fake_ok: PackedByteArray = ProtoLib.encode_auth_result({"ok": true, "message": "welcome"})
	check(net._unseal(fake_ok, 1).is_empty(), "an unsealed success is refused")
	check(int(net.rejected_in) == 1, "and counted")
	check(net._unseal(server.seal(0, fake_ok), 0) == fake_ok, "a sealed AuthResult opens")
	check(net.is_encrypted(), "encrypted from the first sealed packet")
	var kick: PackedByteArray = ProtoLib.encode_kick({"reason": "spoofed"})
	check(net._unseal(kick, 1).is_empty(), "after that, nothing unsealed")
	check(net._unseal(status, 1).is_empty(), "not even a ServerStatus")
	net.free()
	# On the reliable channel a refused packet can only be tampering: the connection closes.
	var net2: Node = NetClient.new()
	var reasons: Array[String] = []
	net2.disconnected.connect(func(r: String) -> void: reasons.append(r))
	net2.enable_encryption(key)
	check(net2._unseal(fake_ok, 0).is_empty(), "an unsealed success on the reliable channel is refused")
	check(net2._crypto == null, "the connection is closed (no cipher left)")
	check(reasons.size() == 1, "and the player is told")
	# Failed unreliable packets are dropped until there are too many, as on the server.
	var net3: Node = NetClient.new()
	var reasons3: Array[String] = []
	net3.disconnected.connect(func(r: String) -> void: reasons3.append(r))
	net3.enable_encryption(key)
	var junk: PackedByteArray = PackedByteArray()
	junk.resize(40)
	for i: int in NetClient.MAX_UNRELIABLE_FAILURES - 1:
		net3._unseal(junk, 1)
	check(net3._crypto != null and reasons3.is_empty(), "a few bad unreliable packets are only dropped")
	net3._unseal(junk, 1)
	check(net3._crypto == null and reasons3.size() == 1, "too many close the connection")
	# A sealed reliable packet that could not be sent used up its counter: the connection closes.
	var net4: Node = NetClient.new()
	var reasons4: Array[String] = []
	net4.disconnected.connect(func(r: String) -> void: reasons4.append(r))
	net4.enable_encryption(key)
	net4._on_send_failed(1)
	check(net4._crypto != null and reasons4.is_empty(), "a lost unreliable send is fine")
	net4._on_send_failed(0)
	check(net4._crypto == null and reasons4.size() == 1, "a lost reliable send closes the connection")
	net2.free()
	net3.free()
	net4.free()


## Phase 18 (audit C1): the pinned fingerprint covers the one certificate the client then trusts; a PEM
## carrying a second certificate (one an interceptor appended) is refused, not half-trusted.
const TEST_CERT: String = """-----BEGIN CERTIFICATE-----
MIIBizCCATGgAwIBAgIUA2gvKKBku0EDIpORCeBtLoCH17IwCgYIKoZIzj0EAwIw
GzEZMBcGA1UEAwwQZW1iZXJmYWxsLXNlcnZlcjAeFw0yNjExMjkwMDM4MDFaFw0z
NjExMjYwMDM4MDFaMBsxGTAXBgNVBAMMEGVtYmVyZmFsbC1zZXJ2ZXIwWTATBgcq
hkjOPQIBBggqhkjOPQMBBwNCAASRNpg7BX4EY9RLrExGJuzBNau3ql/hv2C0n6Ph
Y5itJkEMDPFBgBw8OxJ/POt5gNpyGpIPf3ffI35niqMikPGMo1MwUTAdBgNVHQ4E
FgQU2eUnJXIVOSK5pwK/yYTnPdb86tswHwYDVR0jBBgwFoAU2eUnJXIVOSK5pwK/
yYTnPdb86tswDwYDVR0TAQH/BAUwAwEB/zAKBggqhkjOPQQDAgNIADBFAiEA5cEg
bMA0PMlkEe61wBWo/pteGTCUCluhkCFdB74WycYCIDjtcn5pK2yDkwFwE3I+HrPz
envTT21JefzzcTP8MlI9
-----END CERTIFICATE-----
"""
const TEST_CERT_FP: String = "E1:24:51:1F:FC:10:25:E8:02:2F:47:F9:C1:61:79:46:73:C8:EA:EA:05:A8:94:08:B5:D5:5C:4E:82:F5:F5:69"

func _test_certificate_pinning() -> void:
	section("certificate pinning")
	check(SecureLoginLib.fingerprint(TEST_CERT) == TEST_CERT_FP, "the fingerprint matches openssl's")
	check(SecureLoginLib.fingerprint(TEST_CERT.replace("\n", "\r\n")) == TEST_CERT_FP, "line endings do not matter")
	check(SecureLoginLib.fingerprint(TEST_CERT + TEST_CERT).is_empty(), "a PEM with a second certificate has no fingerprint")
	check(SecureLoginLib.fingerprint(TEST_CERT + "trailing junk\n").is_empty(), "text after the certificate is refused")
	check(SecureLoginLib.fingerprint("-----BEGIN CERTIFICATE-----\n!!!!\n-----END CERTIFICATE-----\n").is_empty(), "a body that is not base64 is refused")
	check(SecureLoginLib.single_certificate(TEST_CERT + TEST_CERT).is_empty(), "nothing is trusted from a two-certificate PEM")
	var cert: X509Certificate = X509Certificate.new()
	check(cert.load_from_string(SecureLoginLib.single_certificate(TEST_CERT)) == OK, "the single certificate still loads")
	var login: RefCounted = SecureLoginLib.new()
	check(login.start("127.0.0.1", 1, TEST_CERT + TEST_CERT, PackedByteArray()) == ERR_INVALID_DATA, "a login refuses a PEM with two certificates")


## Phase 78: the card of the first steps, what to do next, and the tips.
func _test_first_hour() -> void:
	section("first hour")
	var binds: Dictionary = KeybindsLib.defaults()
	check(KeybindsLib.fill("Press {sit}, then {hotbar_10}.", binds) == "Press X, then 0.", "a text names the keys: %s" % KeybindsLib.fill("Press {sit}, then {hotbar_10}.", binds))
	binds["sit"] = [KEY_V, KEY_X]
	check(KeybindsLib.fill("{sit} {nothing} {sit}", binds) == "V {nothing} V", "the player's own, the first of them, and only for actions")
	binds["sit"] = []
	check(KeybindsLib.fill("{sit}", binds) == "(unbound)", "one without a key says so")

	var GuideCard: GDScript = load("res://scripts/ui/guide_card.gd")
	check(is_zero_approx(GuideCard.bearing(Vector2.ZERO, Vector2(0, -5), Vector2(0, -1))), "straight ahead is up")
	check(is_equal_approx(GuideCard.bearing(Vector2.ZERO, Vector2(5, 0), Vector2(0, -1)), PI / 2.0), "to the right is right")
	check(is_equal_approx(GuideCard.bearing(Vector2.ZERO, Vector2(0, -5), Vector2(1, 0)), -PI / 2.0), "whichever way we look")
	check(is_zero_approx(GuideCard.bearing(Vector2.ONE, Vector2.ONE, Vector2(0, -1))), "nowhere, being there")
	var goal: Dictionary = {"quest_id": "emberhold_first", "kind": 1, "x": 0.0, "z": -24.0, "radius": 0.0, "npc_id": 5, "zone": "emberhold", "label": "Drill-Sergeant Osgar Penn"}
	check(GuideCard.way_text(goal, 24.2) == "24 m, Drill-Sergeant Osgar Penn" and GuideCard.way_text(goal, 2.0) == "Here, Drill-Sergeant Osgar Penn", "how far")
	check(GuideCard.way_text({"kind": 2, "radius": 20.0, "label": ""}, 12.0) == "Here" and GuideCard.way_text({"kind": 3, "radius": 5.0, "label": "The Emberglade"}, 80.0) == "80 m, way to The Emberglade", "a hunting ground, and a way out")

	var screen: Control = Control.new()
	screen.size = Vector2(1280, 720)
	root.add_child(screen)
	var hud: Control = (load("res://scripts/ui/hud.gd") as GDScript).new()
	screen.add_child(hud)
	await process_frame
	var ui: Control = hud.get("world_ui") as Control
	var tracker: Control = ui.get("_tracker") as Control
	ui.set("where_source", func() -> Vector3: return Vector3.ZERO)
	var gone: Array = []
	ui.connect("quest_abandoned", func(id: String) -> void: gone.append(id))
	var settings: Node = root.get_node("Settings")
	var kept: Array = [settings.get("suggestions"), settings.get("tips"), (settings.get("tips_seen") as Dictionary).duplicate(), settings.get("binds")]
	settings.set("suggestions", true)
	settings.set("binds", KeybindsLib.defaults())
	var first: Dictionary = {"id": "emberhold_first", "name": "First Steps", "level": 1, "zone": "emberhold", "step": 0, "steps": 4, "text": "Go to Drill-Sergeant Osgar Penn and talk", "have": 0, "need": 0,
		"ready": false, "epic": false, "turn_in": "Drill-Sergeant Osgar Penn", "group": 1, "first_steps": true,
		"how": "Walk with {move_forward}, {move_back}, {turn_left} and {turn_right}. Hold the right mouse button to look about. Click the guide, step close and press {interact}."}
	var other: Dictionary = first.duplicate()
	other.merge({"id": "vermin", "name": "Vermin in the Glade", "first_steps": false, "how": "", "text": "Slay rats"}, true)
	var vermin: Dictionary = {"quest_id": "vermin", "name": "Vermin in the Glade", "level": 2, "who": "Captain Brack", "npc_id": 9, "zone": "emberhold", "zone_name": "Emberhold", "x": 10.0, "z": 4.0}
	ui.call("set_journal", {"quests": [other, first], "completed": 0})
	ui.call("set_goals", [goal], [])
	for i: int in 3:
		await process_frame
	var card: Control = ui.get("guide_card") as Control
	check(card != null and tracker.get_child(0) == card and tracker.get_child_count() == 2, "the first steps head the tracker, once")
	if card == null:
		return
	check((card.get("_how") as Label).text.begins_with("Walk with W, S, A and D."), "how it is done, with the keys: %s" % (card.get("_how") as Label).text)
	check((card.get("_far") as Label).text == "24 m, Drill-Sergeant Osgar Penn" and str((ui.call("guided_goal") as Dictionary)["label"]) == "Drill-Sergeant Osgar Penn", "and where")
	check(Rect2(Vector2.ZERO, screen.size).encloses(card.get_global_rect()) and card.size.y < 240.0, "it fits: %s" % card.get_global_rect())
	check((tracker.get_child(1) as Control).position.y >= card.position.y + card.size.y, "with the rest under it")
	var skip: Button = card.get("_skip") as Button
	skip.pressed.emit()
	check(gone.is_empty() and skip.text == "Really skip?", "one press only asks")
	skip.pressed.emit()
	check(gone == ["emberhold_first"], "a second leaves them")
	first["step"] = 1
	first["text"] = "Knock down a straw dummy"
	ui.call("set_journal", {"quests": [first], "completed": 0})
	await process_frame
	check(ui.get("guide_card") == card and (card.get("_step") as Label).text == "Knock down a straw dummy" and (card.get("_count") as Label).text == "2 of 4", "the same card goes on")
	# Phase 79: a trainer's scrolls lie clear of the card and the minimap, whatever they cost, and the book takes their place.
	var spells: Control = hud.get("spells") as Control
	var entries: Array = []
	for i: int in 14:
		entries.append({"spell_id": "s%d" % i, "item_id": "scroll_s%d" % i, "name": "The Longest Name of Any Spell There Is", "level": 60, "price": 99999, "known": false})
	spells.call("show_trainer", {"npc_id": 5, "name": "Magister Corvane", "greeting": "Ah, an apprentice of the weave. Fire, frost, or pure force? Mind the cost, it is always paid.", "entries": entries})
	for i: int in 3:
		await process_frame
	var scrolls: Rect2 = (spells.get("_trainer_win") as Control).get_global_rect()
	check(scrolls.end.x <= tracker.get_global_rect().position.x and scrolls.end.x <= (ui.get("_minimap") as Control).get_global_rect().position.x, "the scrolls are not under the tracker: %s, %s" % [scrolls, tracker.get_global_rect()])
	check(scrolls.position.y >= 128.0 and scrolls.end.y <= (spells.call("_gem_row") as Control).get_global_rect().position.y, "nor over the target or the gems: %s" % scrolls)
	spells.call("toggle_spellbook")
	check(not bool(spells.call("is_trainer_open")), "the book closes them")
	spells.call("toggle_spellbook")

	# Phase 79: a lesson has the card when no first steps do, keeps it until it is handed in, and nothing on it skips it.
	var lesson: Dictionary = first.duplicate()
	lesson.merge({"id": "lesson_x", "name": "The Virtue of Distance", "first_steps": false, "text": "Begin a fight from afar", "have": 1, "need": 3, "how": "y".repeat(12) + " {inventory} " + "long words ".repeat(19)}, true)
	ui.call("set_journal", {"quests": [other, lesson, first], "completed": 0})
	check(str(card.get("quest_id")) == "emberhold_first" and skip.visible, "first steps go before lessons")
	ui.call("set_journal", {"quests": [other, lesson], "completed": 0})
	for i: int in 3:
		await process_frame
	check(ui.get("guide_card") == card and str(card.get("quest_id")) == "lesson_x" and not skip.visible, "a lesson has the card")
	check(not (card.get("_how") as Label).text.contains("{") and Rect2(Vector2.ZERO, screen.size).encloses(card.get_global_rect()), "however long it is: %s" % card.get_global_rect())
	lesson.merge({"ready": true, "how": ""}, true)
	ui.call("set_journal", {"quests": [other, lesson], "completed": 0})
	await process_frame
	check(ui.get("guide_card") == card and (card.get("_count") as Label).text == "Done" and not (card.get("_how") as Label).visible, "and keeps it to the end")
	var older: Dictionary = lesson.duplicate()
	older.merge({"id": "hire", "name": "Better Company", "ready": false, "how": "Talk to the recruiter."}, true)
	ui.call("set_journal", {"quests": [older, other], "completed": 0})
	check(str(card.get("quest_id")) == "hire" or str((ui.get("guide_card") as Control).get("quest_id")) == "hire", "any quest that says how may have it")
	lesson.merge({"ready": false, "how": "Stand well back."}, true)
	ui.call("set_journal", {"quests": [older, other, lesson], "completed": 0})
	check(str((ui.get("guide_card") as Control).get("quest_id")) == "lesson_x", "but what was taken on last goes first")
	ui.call("set_journal", {"quests": [other], "completed": 0})
	check(ui.get("guide_card") == null, "a plain quest has none")
	ui.call("set_journal", {"quests": [], "completed": 1})
	ui.call("set_goals", [{"quest_id": "", "kind": 4, "x": 1.0, "z": 2.0, "radius": 0.0, "npc_id": 0, "zone": "emberhold", "label": "Your body"}], [vermin])
	for i: int in 2:
		await process_frame
	check(ui.get("guide_card") == null and tracker.get_child_count() == 1, "gone with the quest")
	check((tracker.get_child(0) as Label).text == "What next?\n  Vermin in the Glade (level 2)\n  Talk to Captain Brack in Emberhold" , "and what is next: %s" % (tracker.get_child(0) as Label).text)
	check((load("res://scripts/ui/world_ui.gd") as GDScript).next_text(vermin, "emberhold").ends_with("Talk to Captain Brack"), "(here it needs no place)")
	var on_map: Array = ui.call("shown_goals")
	check(on_map.size() == 2 and str(on_map[0]["quest"]) == "Your body" and str(on_map[1]["quest"]) == "Vermin in the Glade", "both are on the maps: %s" % [on_map])
	settings.set("suggestions", false)
	settings.emit_signal("changed")
	for i: int in 2:
		await process_frame
	check(tracker.get_child_count() == 0 and (ui.call("shown_goals") as Array).size() == 1, "one who would rather not be told is not")
	settings.set("suggestions", kept[0])

	# The tips.
	var TipsUi: GDScript = load("res://scripts/ui/tips_ui.gd")
	check((TipsUi.all() as Dictionary).size() == 15, "every tip is here")
	settings.set("tips", true)
	(settings.get("tips_seen") as Dictionary).clear()
	var tips: Control = TipsUi.new()
	var fighting: Array = [true]
	tips.set("level_source", func() -> int: return 3)
	tips.set("busy_source", func() -> bool: return bool(fighting[0]))
	screen.add_child(tips)
	await process_frame
	tips.call("note", "level")
	tips.call("note", "level")
	tips.call("note", "no such thing")
	check((tips.get("waiting") as Array).size() == 1 and str(tips.call("next_up")) == "", "nothing but what is urgent is said in a fight")
	tips.call("note", "hurt")
	check(str(tips.call("next_up")) == "hurt", "what is urgent goes first")
	fighting[0] = false
	for when: String in (TipsUi.all() as Dictionary):
		tips.call("show_tip", when)
		for i: int in 2:
			await process_frame
		var at: Rect2 = (tips.get("_panel") as Control).get_global_rect()
		check(Rect2(Vector2.ZERO, screen.size).encloses(at) and at.end.y <= 720.0 - 200.0 and at.size.y < 260.0, "%s fits: %s" % [when, at])
		check(not (tips.get("_text") as Label).text.contains("{"), "%s names keys: %s" % [when, (tips.get("_text") as Label).text])
	check(bool(tips.call("is_showing")), "one is up")
	tips.call("dismiss")
	(tips.get("waiting") as Array).clear()
	tips.call("note", "level")
	check(not bool(tips.call("is_showing")) and (tips.get("waiting") as Array).is_empty(), "what has been told is not told again")
	(settings.get("tips_seen") as Dictionary).clear()
	tips.set("level_source", func() -> int: return 40)
	tips.call("note", "level")
	check((tips.get("waiting") as Array).is_empty(), "nor a veteran told anything")
	var cfg: ConfigFile = settings.call("to_config")
	check(cfg.get_value("interface", "tips") == true and str(cfg.get_value("interface", "tips_seen")) == "", "it is saved")
	settings.set("tips", kept[1])
	settings.set("binds", kept[3])
	(settings.get("tips_seen") as Dictionary).clear()
	(settings.get("tips_seen") as Dictionary).merge(kept[2] as Dictionary)

	# When: from the state of things.
	var s: Dictionary = {"level": 2, "class_id": "cleric", "class_armor": "plate", "hp": 100, "max_hp": 100, "mana": 50, "max_mana": 50, "fighting": false, "dead": false, "coin": 5,
		"pack": [], "worn": {}, "full": false, "spells": {}, "kind": "hub", "delve": false, "night": true, "companions": 0, "guided": false}
	var told: Callable = func(more: Dictionary) -> Array: return TipWatch.of_state(more.merged(s))
	check(told.call({}) == [], "all is well")
	check(told.call({"hp": 20, "fighting": true}) == ["hurt"] and told.call({"hp": 20}) == [], "hurt, in a fight")
	check(told.call({"mana": 3}) == ["tired"] and told.call({"mana": 3, "fighting": true}) == [] and told.call({"mana": 0, "max_mana": 0}) == [], "out of mana, out of a fight, for those who have any")
	check(told.call({"hp": 1, "fighting": true, "dead": true}) == [], "the dead have other worries")
	check(told.call({"full": true, "coin": 500}) == ["full_pack", "coin"] and told.call({"coin": 500, "guided": true}) == [], "a full pack, money to spend")
	check(told.call({"pack": ["plate_t1_chest"]}) == ["better_gear"] and told.call({"pack": ["plate_t1_chest"], "guided": true}) == [], "something to wear")
	check(told.call({"pack": ["plate_t1_chest"], "worn": {9: "plate_t1_chest", 5: "plate_t1_chest"}, "class_armor": "cloth"}) == [] and told.call({"pack": ["plate_t3_chest"]}) == [], "but not of another's kind, nor beyond us")
	var scroll: String = ""
	for id: String in (ItemDb.data()["items"] as Dictionary):
		var learn: Dictionary = ItemDb.item(id).get("learn", {})
		if str(learn.get("class", "")) == "cleric" and int(learn["level"]) <= 2:
			scroll = id
	check(scroll != "" and told.call({"pack": [scroll]}) == ["scroll"], "a scroll we can learn (%s)" % scroll)
	check(told.call({"pack": [scroll], "spells": {ItemDb.item(scroll)["spell"]: {}}}) == [] and told.call({"pack": [scroll], "class_id": "wizard"}) == [], "but not one we know, nor another class's")
	check(told.call({"kind": "outdoor"}) == ["dark"] and told.call({"kind": "outdoor", "night": false}) == [] and told.call({"kind": "dungeon"}) == ["dungeon"] and told.call({"kind": "dungeon", "delve": true, "companions": 1}) == ["company", "delve"], "where we are")
	check(TipWatch.too_strong(5, true) and TipWatch.too_strong(4, true) and not TipWatch.too_strong(3, true) and not TipWatch.too_strong(5, false), "what to leave alone")

	var light: Node3D = (load("res://scripts/world/guide_light.gd") as GDScript).new()
	root.add_child(light)
	check(not light.visible, "no light without a goal")
	light.call("point_at", goal)
	check(light.visible and is_equal_approx(light.position.z, -24.0), "it stands where we should go")
	light.call("point_at", {})
	check(not light.visible, "and goes out")
	light.queue_free()
	screen.queue_free()
	await process_frame
