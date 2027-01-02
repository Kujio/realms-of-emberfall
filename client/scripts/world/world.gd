## In-world scene: environment, entities (players, mobs, corpses, trainers), camera, combat and
## spell HUD, chat with the combat log, targeting, spell effects, and the in-game menu. Everything
## combat-related is an intent sent to the server; this script only presents what the server decides.
extends Node3D

const Proto := preload("res://scripts/net/protocol.gd")
const LocalPlayer := preload("res://scripts/world/local_player.gd")
const VisualLibrary := preload("res://scripts/world/visual_library.gd")
const RemoteEntity := preload("res://scripts/world/remote_entity.gd")
const CharacterVisual := preload("res://scripts/world/character_visual.gd")
const Effects := preload("res://scripts/world/effects.gd")
const ScreenCues := preload("res://scripts/ui/screen_cues.gd")
const CreditsWindow := preload("res://scripts/ui/credits_window.gd")
const CameraRig := preload("res://scripts/world/camera_rig.gd")
const ChatWindow := preload("res://scripts/ui/chat_window.gd")
const Hud := preload("res://scripts/ui/hud.gd")
const UI := preload("res://scripts/ui/ui.gd")
const UIArt := preload("res://scripts/ui/ui_art.gd")
const LoadingScreen := preload("res://scripts/ui/loading_screen.gd")
const GemSlot := preload("res://scripts/ui/gem_slot.gd")
const ItemDb := preload("res://scripts/ui/item_db.gd")
const ZoneData := preload("res://scripts/world/zone_data.gd")
const Routes := preload("res://scripts/world/routes.gd")
const ZoneBuilder := preload("res://scripts/world/zone_builder.gd")
const DungeonArch := preload("res://scripts/world/dungeon_architecture.gd")
const SkyCycle := preload("res://scripts/world/sky_cycle.gd")
const SettingsWindow := preload("res://scripts/ui/settings_window.gd")
const TargetReticle := preload("res://scripts/world/target_reticle.gd")
const SpeechBubbles := preload("res://scripts/ui/speech_bubbles.gd")
const CampStock := preload("res://scripts/world/camp_stock.gd")
const StrikeMarks := preload("res://scripts/world/strike_marks.gd")
const EventMarks := preload("res://scripts/world/event_marks.gd")
const GuideLight := preload("res://scripts/world/guide_light.gd")
const TipsUi := preload("res://scripts/ui/tips_ui.gd")
const EventUi := preload("res://scripts/ui/event_ui.gd")
const StrikeAlert := preload("res://scripts/ui/strike_alert.gd")
const RailManners := preload("res://scripts/world/rail_manners.gd")
const StageBanner := preload("res://scripts/ui/stage_banner.gd")
const RoomView := preload("res://scripts/world/room_view.gd")

## Remote entities are drawn this far behind the newest snapshot so there are always two to blend.
const INTERP_DELAY: float = 0.1
const TAB_RANGE: float = 60.0
const PICK_RADIUS_PX: float = 48.0
const FLAG_DEAD: int = 1
const FLAG_IN_COMBAT: int = 2
const FLAG2_SNEAKING: int = 4  # server zone.hpp kFlag2Sneaking
const FLAG_STUNNED: int = 8
const FLAG_SITTING: int = 4
const FLAG_FLEEING: int = 16
const FLAG_MEZZED: int = 64
const FLAG_ROOTED: int = 128
const GEM_PREFIX: String = "gem:"
const ZONE_CHANGE_SEQ_GAP: int = 200

# CombatEvent kinds (server/src/game/zone.hpp: CombatKind)
enum Ev {
	HIT, MISS, DODGE, PARRY, RIPOSTE, CRIT, ABILITY_HIT, ABILITY_MISS, TAUNT, TAUNT_FAIL, STUN, STUN_FAIL, HEAL, BUFF, BUFF_FADE, DEATH, EVADE,
	SPELL_HIT, RESIST, DOT_TICK, HOT_TICK, MEZ, MEZ_BREAK, ROOT, ROOT_BREAK, SNARE, SLOW, FEAR, DEBUFF, DISPEL, RESURRECT, TELEPORT,
	MANA_RESTORE, IMMUNE,
	DAMAGE_SHIELD, LIFETAP, DRAIN_TICK, CHARM, CHARM_BREAK, FEIGN, FEIGN_FAIL, HIDE, HIDE_FAIL, SUMMON, THREAT_DROP,
	ILLUSION, SONG_PULSE, PET_DEATH, BACKSTAB,
	SHOT, SHOT_MISS,
}
## PetCommand orders (server PetOrder) by /pet keyword.
const PET_ORDERS: Dictionary = {"attack": 0, "follow": 1, "guard": 2, "back": 3, "backoff": 3, "dismiss": 4}
## "/companion ..." (CompanionCommand.command, server companions.hpp).
const COMPANION_ORDERS: Dictionary = {"attack": 0, "follow": 1, "hold": 2, "stay": 2, "stand": 3, "standdown": 3, "dismiss": 4, "renew": 5}
const RESIST_NAMES: Array[String] = ["", "magic", "fire", "cold", "poison", "disease"]

var info: Dictionary = {}
var local_player: LocalPlayer
var remotes: Dictionary = {}  # entity_id -> RemoteEntity
## Phase 56: how often the mounts for sale look who is about their rail, and from how far (metres).
const RAIL_EVERY: float = 0.2
const RAIL_REACH: float = 7.0
var _rail_in: float = 0.0
var chat: ChatWindow
var hud: Hud
var bubbles: SpeechBubbles  # Phase 38: say, shout and emote lines over the speaker
var bubbles_shown: int = 0  # Phase 52: how many have gone up in all (bubbles_seen keeps only the last ones)
var bubbles_seen: Array = []  # [speaker name, bubble text, entity id drawn over] of the last bubbles put up (for the autotest)
## Spell effects (Phase 9; content/effects.json) and the full-screen cues for our character.
var fx: Effects
## Phase 16: the ring under the current target.
var reticle: TargetReticle
var strike_marks: StrikeMarks  # Phase 60: the ground a creature's strike will hit
var strike_alert: StrikeAlert
var stage_banner: StageBanner
var event_marks: EventMarks  # Phase 65: a rift, and the line raiders must not reach
## Phase 78: the light where the first steps lead, and the tips.
var guide_light: GuideLight
var tips: TipsUi
const TIP_EVERY: float = 0.5
var _tip_in: float = TIP_EVERY
const REACH: float = 5.0  # metres: beside us, for talking to and looting what is not our target
var fight_stages: Dictionary = {}  # Phase 61: entity id -> the last FightStage message about it
## Phase 60: who in the zone has a quest for us or waits for us (entity id -> QuestMark.kind), from QuestGuide.
var quest_marks: Dictionary = {}
var camp_stock: CampStock  # Phase 44: what lies by the wild camps' fires
var cues: ScreenCues
var _credits: Control
var snapshots_received: int = 0
var corrections_received: int = 0
var seen_names: Dictionary = {}  # player name -> true, everyone ever spawned
var my_id: int = 0
var my_level: int = 1
var stats: Dictionary = {}
var target_id: int = 0
var target_con: int = 3
var abilities: Array = []
# Counters the autotest reports.
var kills: int = 0
var deaths: int = 0
var corpses_looted: int = 0
var level_ups: int = 0
var combat_events: int = 0
var abilities_used: int = 0
var last_death: Dictionary = {}
var death_position: Vector3 = Vector3.ZERO
var last_loot_closed: String = ""
var spells_landed: int = 0
var resists: int = 0
var heals_received: int = 0
var last_trainer: Dictionary = {}
var pet_status: Dictionary = {}
var companion_state: Dictionary = {}  # Phase 62: the last CompanionState
var companion_ties: Dictionary = {}  # Phase 63: the last CompanionTies, and the last DeedList
var deed_list: Dictionary = {}
var song: Dictionary = {}
var pet_commands_sent: int = 0
var songs_started: int = 0
var strikes_landed: int = 0  # Phase 60
# Phase 5: items. The autotest reads these.
var sheet: Dictionary = {}
var worn_items: Array = []  # the inventory as last sent
var last_vendor: Dictionary = {}
var last_craft_window: Dictionary = {}  # Phase 13
var last_craft_result: Dictionary = {}
var craft_results: int = 0  # CraftResults received (the autotest counts them)
var craft_skills: Array = []
var last_auction_results: Dictionary = {}
var last_trade_closed: Dictionary = {}
var bank_open: bool = false
var auction_npc: int = 0
# Phase 6: the zone.
var zone: ZoneData = null
var layout_mismatch: bool = false
var last_travel: Dictionary = {}
var target_regard: int = 255  # faction regard tier of the target (255 = none)
var target_faction: String = ""
var factions: Array = []  # FactionStandings: your standing with the factions you have dealt with
# Phase 7: the last of each social message (the autotest reads these).
var group_state: Dictionary = {}
var raid_state: Dictionary = {}  # Phase 14: the last RaidState
var guild_info: Dictionary = {}
var friends_list: Dictionary = {}
var who_results: Dictionary = {}
var last_invite: Dictionary = {}
var last_dialog: Dictionary = {}
var quest_journal: Dictionary = {}
var title_list: Dictionary = {}  # Phase 61
## Faction regard tiers (server game/factions.hpp regard_text).
const REGARDS: Array[String] = ["regards you as an ally", "looks upon you warmly", "kindly considers you", "judges you amiably",
	"regards you indifferently", "looks your way apprehensively", "glowers at you dubiously", "glares at you threateningly",
	"scowls at you, ready to attack"]

var _tick_rate: int = 20
var _server_time: float = 0.0
var _has_time: bool = false
var _last_usec: int = 0
var _hud_label: Label
var _menu: PanelContainer
var _settings: Control = null
var _camera_rig: CameraRig
var _tab_index: int = -1
var _last_cast_end: Dictionary = {}  # entity id -> msec of its last CastEnd
var _recent_deaths: Array[Dictionary] = []
## Audio (Phase 9): the zone's own music, how far we walked since the last footstep, when the music
## choice was last checked.
var _zone_music: String = ""
var _step_left: float = 0.0
var _last_step_pos: Vector3 = Vector3.INF
var _music_check: float = 0.0
## Phase 24: the zone's sky through the day and the weather (none in a dungeon), and whether it has been
## told the weather yet.
var sky: SkyCycle = null
var _weather_known: bool = false
var room_view: RoomView = null  # Phase 86: the furniture of the home or hall we are in
var _chest: int = 0  # the chest of our home we look into
var _doors_known: bool = false  # Phase 76: a delve has told us how its doors stand


func _ready() -> void:
	info = Session.world_info
	my_id = int(info["entity_id"])
	_tick_rate = maxi(1, int(info["tick_rate"]))
	_server_time = float(info["server_tick"]) / float(_tick_rate)
	zone = ZoneData.new()
	if str(info.get("delve", "")) != "":  # Phase 66
		zone.load_delve(str(info["delve"]), str(info["zone_id"]), str(info["zone_name"]), int(info["rooms"]), int(info["seed"]), bool(info["dark"]), bool(info["vault"]))
	elif str(info.get("hall", "")) != "":  # Phase 77
		zone.load_hall(str(info["hall"]), str(info["zone_id"]), str(info["zone_name"]))
	elif str(info.get("home", "")) != "":  # Phase 86
		zone.load_home(str(info["home"]), str(info["zone_id"]), str(info["zone_name"]))
	else:
		zone.load_file(str(info["zone_id"]), int(info.get("seed", 0)))
	_start_zone_audio()
	if zone.loaded:
		ZoneBuilder.build(self, zone)
		if int(info.get("layout_hash", 0)) != 0 and zone.layout_hash() != int(info["layout_hash"]):
			layout_mismatch = true
		zone.shut_doors(3)  # Phase 76: (a delve's, until its first word says otherwise)
	else:
		zone.from_doc({"id": str(info["zone_id"]), "name": str(info["zone_name"]), "kind": "test",
			"bounds": {"min_x": info["min_x"], "min_z": info["min_z"], "max_x": info["max_x"], "max_z": info["max_z"]}})
		ZoneBuilder.build(self, zone)
		layout_mismatch = true

	sky = get_node_or_null("SkyCycle") as SkyCycle
	if sky != null:
		sky.night_changed.connect(_on_night_changed)
		if not Session.world_time.is_empty():
			_apply_world_time(Session.world_time)
	CharacterVisual.night = sky != null and sky.is_night  # Phase 58 (afresh in each zone: the last one's is not this one's)

	var me: Dictionary = _my_character()
	my_level = int(me.get("level", 1))
	local_player = LocalPlayer.new()
	local_player.name = "LocalPlayer"
	local_player.setup(info, str(me.get("name", Session.username)), str(me.get("class_id", "")), str(me.get("race", "")),
		int(me.get("gender", 0)), int(me.get("look", 0)))
	local_player.geom = zone.geom
	local_player.roads = Routes.walk_roads(zone)  # Phase 33: faster on them, as the server steps
	# Across a zone line the input counter continues ZONE_CHANGE_SEQ_GAP above the old world's (the server
	# drops anything at or below that, so old in-flight inputs cannot freeze us). server: Zone::kZoneChangeSeqGap.
	if bool(info.get("zone_change", false)):
		local_player.seq = int(Session.input_seq) + ZONE_CHANGE_SEQ_GAP
	else:
		EventUi.forget()
	add_child(local_player)
	if bool(info.get("dark", false)):  # Phase 66: a lamp of our own, where the others have gone out
		var lamp: OmniLight3D = OmniLight3D.new()
		lamp.name = "Lamp"
		lamp.position = Vector3(0.0, 2.2, 0.0)
		lamp.omni_range = 14.0
		lamp.light_specular = 0.0
		lamp.light_color = Color(1.0, 0.84, 0.62)
		lamp.light_energy = 2.6
		local_player.add_child(lamp)
	reticle = TargetReticle.new()
	reticle.name = "TargetReticle"
	add_child(reticle)
	camp_stock = CampStock.new()
	camp_stock.name = "CampStock"
	camp_stock.zone = zone
	add_child(camp_stock)
	strike_marks = StrikeMarks.new()
	strike_marks.name = "StrikeMarks"
	strike_marks.geom = zone.geom
	strike_marks.people = _people_standing
	add_child(strike_marks)
	event_marks = EventMarks.new()
	event_marks.name = "EventMarks"
	event_marks.geom = zone.geom
	add_child(event_marks)
	guide_light = GuideLight.new()
	guide_light.geom = zone.geom
	add_child(guide_light)

	_camera_rig = CameraRig.new()
	_camera_rig.target = local_player
	# Phase 31: in a dungeon the camera keeps inside the rooms and what stands in its way fades.
	if zone.dungeon != null and not zone.dungeon.rooms.is_empty():
		_camera_rig.dungeon = zone.dungeon
		# Phase 32: and below the ceiling.
		_camera_rig.ceiling = DungeonArch.ceiling_low(DungeonArch.settings(zone))
	elif not zone.hall.is_empty():  # Phase 77
		_camera_rig.room = zone.bounds.grow(-1.25)  # (its walls are a metre thick, and the door's frame stands out)
		_camera_rig.ceiling = float(zone.hall["height"])
	add_child(_camera_rig)
	if not zone.hall.is_empty():  # Phase 86 (after the camera: the wheel turns what hangs on the mouse)
		room_view = RoomView.new()
		room_view.name = "RoomView"
		room_view.setup(zone, local_player)
		room_view.people = _bodies
		add_child(room_view)

	_build_hud()
	if room_view != null:
		_connect_room()
	fx.roof = _camera_rig.ceiling  # Phase 32: bolts and meteors start under a dungeon's ceiling
	chat.my_name = local_player.display_name
	hud.my_name = local_player.display_name
	hud.social.set("my_name", local_player.display_name)
	hud.board.set("my_name", local_player.display_name)
	hud.items.set("my_name", local_player.display_name)
	Session.world_message.connect(_on_world_message)
	_show_zone_banner()
	if layout_mismatch:
		chat.add_system("Your copy of %s differs from the server's. Please update your client, or movement will stutter here." % zone.name)


## The zone's music and ambience (content/audio.json: by zone id, then biome); a zone change crossfades.
func _start_zone_audio() -> void:
	var biome: String = str(zone.theme.get("biome", ""))
	_zone_music = Audio.zone_event("music", zone.id, biome)
	Audio.set_channel("music", _zone_music)
	Audio.set_channel("ambience", Audio.zone_event("ambience", zone.id, biome))


## Phase 24: the server's clock and our zone's weather (WorldTime), run on from when it arrived.
func _apply_world_time(msg: Dictionary) -> void:
	if sky == null:
		return
	var per: float = float(msg.get("ms_per_minute", 0))
	var waited: float = float(Time.get_ticks_msec() - Session.world_time_at)
	sky.set_clock(float(msg.get("minute", 720)) + (waited / per if per > 0.0 else 0.0), per)
	var kind: String = str(msg.get("weather", ""))
	if kind == "":
		kind = "clear"  # a zone with no climate
	var amount: int = int(msg.get("strength", 0))
	if not _weather_known or kind != sky.weather or amount != sky.strength:
		sky.set_weather(kind, amount, bool(msg.get("fade", false)) and _weather_known)
		_weather_known = true
	sky.apply()


## Phase 24: some places sound different at night (content/audio.json "ambience_night"); others keep
## their daytime ambience.
func _on_night_changed(night: bool) -> void:
	CharacterVisual.night = night  # Phase 58: those sitting by a camp's fire doze off
	var biome: String = str(zone.theme.get("biome", ""))
	var ev: String = Audio.zone_event("ambience_night", zone.id, biome) if night else ""
	if ev == "":
		ev = Audio.zone_event("ambience", zone.id, biome)
	Audio.set_channel("ambience", ev)


## Boss fights and fights well above our level get their own music; otherwise the zone's plays.
func _update_music(delta: float) -> void:
	_music_check -= delta
	if _music_check > 0.0:
		return
	_music_check = 0.5
	var want: String = _zone_music
	var flags: int = int(stats.get("flags", 0))
	if (flags & FLAG_IN_COMBAT) != 0 and target_id != 0 and remotes.has(target_id):
		var r: RemoteEntity = remotes[target_id] as RemoteEntity
		if r.kind == RemoteEntity.KIND_MOB and (r.flags & FLAG_DEAD) == 0:
			var fight: String = Audio.fight_music(r.display_name, r.level - my_level)
			if fight != "":
				want = fight
	Audio.set_channel("music", want)


## Our own footsteps on the zone's surface, one every step_metres walked on the ground.
func _footsteps() -> void:
	if local_player == null:
		return
	var p: Vector3 = local_player.global_position
	if _last_step_pos == Vector3.INF or (int(stats.get("flags", 0)) & FLAG_DEAD) != 0:
		_last_step_pos = p
		return
	var moved: float = Vector2(p.x - _last_step_pos.x, p.z - _last_step_pos.z).length()
	_last_step_pos = p
	if moved > 5.0:
		return  # a teleport or zone arrival, not a walk
	_step_left -= moved
	if _step_left <= 0.0:
		_step_left = Audio.step_metres()
		Audio.play(Audio.step_event(str(zone.theme.get("biome", ""))), 0.08)


func _exit_tree() -> void:
	if local_player != null:
		Session.input_seq = local_player.seq
	if Session.world_message.is_connected(_on_world_message):
		Session.world_message.disconnect(_on_world_message)


## "Entering The Emberglade" with the zone's level band, fading after a few seconds. Phase 26: the zone's
## name in the display font over a gold ornament, as on the loading screen.
func _show_zone_banner() -> void:
	var layer: CanvasLayer = CanvasLayer.new()
	layer.name = "ZoneBanner"
	layer.layer = 5
	add_child(layer)
	var box: VBoxContainer = VBoxContainer.new()
	box.set_anchors_preset(Control.PRESET_CENTER_TOP)
	box.position = Vector2(-300.0, 90.0)
	box.custom_minimum_size = Vector2(600.0, 0.0)
	box.mouse_filter = Control.MOUSE_FILTER_IGNORE
	layer.add_child(box)
	var title: Label = Label.new()
	title.text = str(info["zone_name"])
	title.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	UIArt.style_title(title, 40)
	box.add_child(title)
	UIArt.ornament(box, 340.0)
	var sub: Label = Label.new()
	sub.text = LoadingScreen.subtitle(info)
	sub.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	UIArt.style_heading(sub, 17, Color("#e6d8b8"))
	box.add_child(sub)
	var tw: Tween = create_tween()
	tw.tween_interval(3.5)
	tw.tween_property(box, "modulate:a", 0.0, 1.5)
	tw.tween_callback(layer.queue_free)


func _my_character() -> Dictionary:
	# EnterWorldResult does not repeat the name/class, so look it up from the character list.
	for c: Dictionary in Session.characters:
		if int(c["id"]) == Session.entering_char_id:
			return c
	return Session.characters[0] if Session.characters.size() > 0 else {}


## Phase 15: the raid's mark (1..3) on an entity in this zone, 0 = unmarked.
func _raid_mark_of(eid: int) -> int:
	for m: Variant in raid_state.get("marks", []):
		var md: Dictionary = m
		if int(md["entity_id"]) == eid:
			return int(md["slot"])
	return 0


func _apply_raid_marks() -> void:
	for eid: Variant in remotes:
		(remotes[eid] as RemoteEntity).set_raid_mark(_raid_mark_of(int(eid)))


## Phase 56: each mount for sale is told who is about the rail: the groom (the townsperson with the bucket or the brush,
## and whether they are at work with it) and the nearest other person it would look at, from where it is
## tied (rail_manners.gd).
func _mind_rails(delta: float) -> void:
	_rail_in -= delta
	if _rail_in > 0.0:
		return
	_rail_in = RAIL_EVERY
	for m: RemoteEntity in remotes.values():
		if m.visual == null or m.visual.manners == null or not m.visual.visible:
			continue
		var groom: Vector3 = RailManners.NOBODY
		var task: RailManners.Task = RailManners.Task.NONE
		var near: Vector3 = _from_rail(m, local_player)
		if not RailManners.would_see(near):
			near = RailManners.NOBODY
		for r: RemoteEntity in remotes.values():
			if r == m or not r.is_alive() or r.kind == RemoteEntity.KIND_NPC:
				continue
			var at: Vector3 = _from_rail(m, r)
			if not at.is_finite():
				continue
			if r.is_civilian() and RailManners.TOOLS.has(r.carry):
				if not groom.is_finite() or at.length() < groom.length():
					groom = at
					task = RailManners.TOOLS[r.carry] as RailManners.Task if r.is_working() else RailManners.Task.NONE
			elif RailManners.would_see(at) and (not near.is_finite() or at.length() < near.length()):
				near = at
		m.visual.manners.see(groom, task, near)


## Where someone stands from a mount at the rail, in its own space; NOBODY past RAIL_REACH.
func _from_rail(m: RemoteEntity, who: Node3D) -> Vector3:
	var at: Vector3 = who.position - m.position
	at.y = 0.0
	return at.rotated(Vector3.UP, -m.rotation.y) if at.length() < RAIL_REACH else RailManners.NOBODY


func _process(delta: float) -> void:
	_update_music(delta)
	_footsteps()
	if bubbles != null and bubbles.visible != Settings.bubbles_on():
		bubbles.visible = Settings.bubbles_on()  # turned off in the settings: the ones up go at once
		if not Settings.bubbles_on():
			bubbles.clear()
	var now: int = Time.get_ticks_usec()
	if _last_usec != 0:
		_server_time += float(now - _last_usec) / 1000000.0
	_last_usec = now
	var render_time: float = _server_time - INTERP_DELAY
	_mind_rails(delta)
	_mind_tips(delta)
	for r: RemoteEntity in remotes.values():
		r.update_render(render_time)
		r.update_visual(delta)
	var flags: int = int(stats.get("flags", 0))
	local_player.set_state_flags((flags & FLAG_DEAD) != 0, (flags & FLAG_SITTING) != 0,
		(flags & (FLAG_STUNNED | FLAG_MEZZED)) != 0, (flags & FLAG_IN_COMBAT) != 0)
	local_player.frozen = (flags & (FLAG_DEAD | FLAG_STUNNED | FLAG_MEZZED | FLAG_ROOTED)) != 0
	# Phase 15: in fear we run where the server steers us (PlayerStats.flee_yaw), whatever is pressed.
	local_player.fleeing = not local_player.frozen and (flags & FLAG_FLEEING) != 0
	local_player.flee_yaw = float(stats.get("flee_yaw", 0.0))
	var states: Dictionary = {"stunned": (flags & FLAG_STUNNED) != 0, "mezzed": (flags & FLAG_MEZZED) != 0,
		"rooted": (flags & FLAG_ROOTED) != 0, "fleeing": (flags & FLAG_FLEEING) != 0}
	if (flags & FLAG_DEAD) != 0:
		states = {}
	fx.set_states(local_player, states)
	var max_hp: int = int(stats.get("max_hp", 0))
	cues.update_state(float(stats.get("hp", 0)) / float(max_hp) if max_hp > 0 and (flags & FLAG_DEAD) == 0 else 1.0, states)
	local_player.set_flags2(int(stats.get("flags2", 0)))
	local_player.input_enabled = not _typing() and not _menu.visible and not _overlay_open()
	if target_id != 0 and remotes.has(target_id):
		hud.set_target_hp((remotes[target_id] as RemoteEntity).hp_pct)
	if _chest != 0 and room_view.chest_near(_chest) == 0:  # Phase 86: walked away from it
		_chest = 0
		hud.homes.call("close_chest")
	reticle.follow(_anchor_of(target_id) if target_id != 0 else null, delta)
	var coming: Dictionary = strike_marks.over(local_player.position.x, local_player.position.z) if (flags & FLAG_DEAD) == 0 else {}
	strike_alert.show_strike(coming if not coming.is_empty() else strike_marks.soonest(), not coming.is_empty())
	_hud_label.text = "%s   pos %.1f, %.1f   nearby: %d   ping: %d ms   fps: %d" % [
		str(info["zone_name"]), local_player.position.x, local_player.position.z, remotes.size(),
		Net.round_trip_ms(), Engine.get_frames_per_second()]


# ------------------------------------------------------------------------------ input

func _unhandled_input(event: InputEvent) -> void:
	var mb: InputEventMouseButton = event as InputEventMouseButton
	if mb != null and mb.pressed and mb.button_index == MOUSE_BUTTON_LEFT and not _menu.visible:
		var picked: int = _pick_at(mb.position)
		if picked != 0:
			set_target(picked)
			get_viewport().set_input_as_handled()
		return
	var k: InputEventKey = event as InputEventKey
	if k == null or not k.pressed or k.echo or _typing():
		return
	if _overlay_open():
		return  # Settings (it may be capturing a new binding) or Credits owns the keyboard
	var handled: bool = true
	if room_view != null and not _menu.visible and room_view.key(k.keycode):  # Phase 86
		get_viewport().set_input_as_handled()
		return
	match k.keycode:
		KEY_ENTER, KEY_KP_ENTER:
			if not _menu.visible:
				chat.focus_input()
		KEY_SLASH:
			if not _menu.visible:
				chat.focus_input()
				handled = false  # let the "/" reach the input
		KEY_ESCAPE:
			if bool(hud.spells.get("casting")):
				stop_cast()
			elif hud.any_window_open():
				hud.close_windows()
			elif target_id != 0:
				set_target(0)
			elif tips.is_showing():
				tips.dismiss()
			else:
				_menu.visible = not _menu.visible
		_:
			handled = not _menu.visible and _run_bound_action(k)
	if handled:
		get_viewport().set_input_as_handled()


## Rebindable actions (Settings, Keys; defaults in keybinds.gd). True when the key meant something.
func _run_bound_action(k: InputEventKey) -> bool:
	for i: int in 10:
		if k.is_action_pressed("hotbar_%d" % (i + 1)):
			use_slot(i)
			return true
	for i: int in 5:
		if k.is_action_pressed("group_%d" % (i + 1)):
			var member: int = int(hud.social.call("member_entity", i))
			if member != 0:
				set_target(member)
			return true
	var actions: Dictionary = {
		"target_next": func() -> void: cycle_target(k.shift_pressed),
		"target_self": func() -> void: set_target(my_id),
		"target_main_tank": func() -> void: send_command("tmt"),
		"auto_attack": toggle_auto_attack,
		"auto_fire": toggle_auto_fire,
		"abilities": hud.toggle_abilities,
		"skills": func() -> void: hud.class_ui.call("toggle_skills"),
		"spellbook": func() -> void: hud.spells.call("toggle_spellbook"),
		"interact": interact,
		"group_window": func() -> void: hud.social.call("toggle_group"),
		"board_window": func() -> void: hud.board.call("toggle"),
		"raid_window": func() -> void: hud.social.call("toggle_raid"),
		"guild_window": func() -> void: hud.social.call("toggle_guild"),
		"friends_window": func() -> void: hud.social.call("toggle_friends"),
		"inventory": hud.toggle_inventory,
		"loot": loot_target,
		"map": func() -> void: hud.world_ui.call("toggle_map"),
		"journal": func() -> void: hud.world_ui.call("toggle_journal"),
		"consider": consider,
		"sit": func() -> void: set_sitting(int(stats.get("flags", 0)) & FLAG_SITTING == 0),
	}
	for action: String in actions.keys():
		if InputMap.has_action(action) and k.is_action_pressed(action):
			(actions[action] as Callable).call()
			return true
	return false


## Sound for a combat event the player is part of (Phase 8 audio hooks).
func _event_sound(kind: int, mine: bool, at_me: bool, school: int = 0, ability: String = "", source: int = 0) -> void:
	match kind:
		Ev.HIT, Ev.CRIT, Ev.ABILITY_HIT, Ev.BACKSTAB:
			if at_me:
				UI.sound("hit_taken", 0.08)
			elif mine:
				UI.sound("melee_crit" if kind == Ev.CRIT or kind == Ev.BACKSTAB else "melee_hit", 0.1)
		Ev.MISS, Ev.ABILITY_MISS, Ev.SHOT_MISS:
			if mine:
				UI.sound("melee_miss", 0.1)
		Ev.SHOT:
			if at_me:
				UI.sound("hit_taken", 0.08)
			elif mine:
				UI.sound("melee_hit", 0.1)
		Ev.SPELL_HIT, Ev.LIFETAP, Ev.DEBUFF, Ev.MEZ, Ev.ROOT, Ev.SNARE, Ev.SLOW, Ev.FEAR, Ev.CHARM, Ev.STUN:
			# Phase 23: a spell taking hold sounds too (a DoT, a swarm, a charm or a stun landing), not each tick;
			# one application (a nuke and its snare, an area spell's targets) sounds once.
			if mine or at_me:
				Audio.play_impact(source, school, ability)
		Ev.HEAL:
			if mine or at_me:
				UI.sound("heal")
		Ev.RESIST:
			if mine:
				UI.sound("spell_fizzle")


## Phase 28: the events in which a mob strikes (or tries to), in melee, with an ability or shot, or with a
## spell (landing or resisted): its first in a fight is when it speaks.
const VOICE_STRIKES: Array[int] = [Ev.HIT, Ev.CRIT, Ev.MISS, Ev.DODGE, Ev.PARRY, Ev.RIPOSTE, Ev.ABILITY_HIT, Ev.ABILITY_MISS,
	Ev.SHOT, Ev.SHOT_MISS, Ev.SPELL_HIT, Ev.BACKSTAB, Ev.RESIST, Ev.STUN, Ev.STUN_FAIL, Ev.ROOT, Ev.SNARE, Ev.SLOW,
	Ev.FEAR, Ev.DEBUFF, Ev.MEZ, Ev.CHARM, Ev.LIFETAP]
var _voice_engaged: Dictionary = {}  # mob id -> when it last struck (s)
var voices_heard: int = 0  # for the autotest driver
var voiced: Dictionary = {}  # the mobs (by id) heard in a fight with us (striking us or our pet, or killed by either), for the autotest driver


## Phase 28: a mob's voice, from where it stands, as it first strikes in a fight and as it dies. Its
## fight ends after the voices' engage_seconds without a strike.
func _mob_voice(kind: int, src: int, tgt: int) -> void:
	var now: float = Time.get_ticks_msec() / 1000.0
	if kind == Ev.DEATH or kind == Ev.PET_DEATH:  # a summoned pet's death is its own event
		_voice_engaged.erase(tgt)
		var dead: RemoteEntity = remotes.get(tgt) as RemoteEntity
		if dead != null and dead.kind == RemoteEntity.KIND_MOB and Audio.mob_voice(dead.model, "death", dead.global_position, dead.scale_factor):
			voices_heard += 1
			if _ours(src):
				voiced[tgt] = true
		return
	if not VOICE_STRIKES.has(kind):
		return
	var r: RemoteEntity = remotes.get(src) as RemoteEntity
	if r == null or r.kind != RemoteEntity.KIND_MOB:
		return
	var last: float = float(_voice_engaged.get(src, -1.0e9))
	_voice_engaged[src] = now
	if now - last >= Audio.voice_engage_seconds() and Audio.mob_voice(r.model, "aggro", r.global_position, r.scale_factor):
		voices_heard += 1
		if _ours(tgt):
			voiced[src] = true


## Phase 28: us or our pet (a fight the autotest driver counts as ours).
func _ours(eid: int) -> bool:
	if eid == my_id:
		return true
	var r: RemoteEntity = remotes.get(eid) as RemoteEntity
	return r != null and r.owner_id == my_id and my_id != 0


func _pick_at(screen_pos: Vector2) -> int:
	var cam: Camera3D = get_viewport().get_camera_3d()
	if cam == null:
		return 0
	# A click within the normal radius of a body wins (the nearest such body). Only when the click
	# misses every body that way does a large body's wider radius (scaled by its collision radius) count.
	var best: int = 0
	var best_d: float = PICK_RADIUS_PX
	var wide: int = 0
	var wide_score: float = 1.0
	for r: RemoteEntity in remotes.values():
		if r.visual != null and not r.visual.visible:
			continue  # not drawn at this distance (the quality setting): not clickable either
		var anchor: Vector3 = r.pick_point()
		if cam.is_position_behind(anchor):
			continue
		var d: float = cam.unproject_position(anchor).distance_to(screen_pos)
		if d < best_d:
			best_d = d
			best = r.entity_id
		var reach_px: float = PICK_RADIUS_PX * clampf(r.radius() / 0.5, 1.0, 4.0)
		if d < reach_px and d / reach_px < wide_score:
			wide_score = d / reach_px
			wide = r.entity_id
	return best if best != 0 else wide


# ------------------------------------------------------------------------------ intents (also used by the autotest)

func set_target(eid: int) -> void:
	if eid != target_id:
		target_regard = 255  # until the new target's TargetInfo says otherwise
		target_faction = ""
	if target_id != 0 and remotes.has(target_id):
		(remotes[target_id] as RemoteEntity).set_selected(false)
	if eid != target_id:
		hud.spells.call("clear_target_buffs")  # the server sends the new target's effects, if it has any
	target_id = eid
	if eid == 0:
		hud.clear_target()
	elif remotes.has(eid):
		(remotes[eid] as RemoteEntity).set_selected(true)
		reticle.set_color(TargetReticle.color_for((remotes[eid] as RemoteEntity).kind, -1, Hud.CON_COLORS))
	elif eid == my_id:
		reticle.set_color(TargetReticle.PLAYER_COLOR)  # yourself
	Net.send(Proto.encode_set_target({"entity_id": eid}))


## Tab cycles living mobs by distance; Shift+Tab goes the other way.
func cycle_target(reverse: bool) -> void:
	var list: Array = []
	for r: RemoteEntity in remotes.values():
		if r.is_prey() and r.is_alive():  # Tab finds foes, not pets or townsfolk
			var d: float = r.position.distance_to(local_player.position)
			if d <= TAB_RANGE:
				list.append([d, r.entity_id])
	if list.is_empty():
		chat.add_system("No targets nearby.")
		return
	list.sort_custom(func(a: Array, b: Array) -> bool: return float(a[0]) < float(b[0]))
	var ids: Array = list.map(func(e: Array) -> int: return int(e[1]))
	var cur: int = ids.find(target_id)
	var next: int = 0 if cur < 0 else (cur + (-1 if reverse else 1) + ids.size()) % ids.size()
	set_target(int(ids[next]))


func toggle_auto_attack() -> void:
	Net.send(Proto.encode_auto_attack({"enabled": not bool(stats.get("auto_attack", false)), "ranged": false}))


## Phase 17: the ranged auto-attack (a bow with arrows, or a stack of thrown weapons); it turns melee off.
func toggle_auto_fire() -> void:
	Net.send(Proto.encode_auto_attack({"enabled": not bool(stats.get("auto_fire", false)), "ranged": true}))


func use_slot(index: int) -> void:
	if index < 0 or index >= hud.hotbar_ids.size():
		return
	var id: String = hud.hotbar_ids[index]
	if id == Hud.ATTACK_ID:
		toggle_auto_attack()
	elif id.begins_with("cmd:"):
		run_hotbar_command(id)
	elif id.begins_with(GEM_PREFIX):
		cast_gem(id.substr(GEM_PREFIX.length()).to_int())
	elif id != "":
		use_ability(id)


func use_ability(id: String) -> void:
	Net.send(Proto.encode_use_ability({"ability_id": id, "target_id": target_id}))


## Casts the spell in a gem (0-based) at the current target; the server picks friend or foe.
func cast_gem(gem: int) -> void:
	if str(hud.spells.call("gem_spell", gem)) == "":
		chat.add_system("Spell gem %d is empty. Open your spellbook (B) and drag a spell onto it." % (gem + 1))
		return
	Net.send(Proto.encode_cast_spell({"gem": gem, "target_id": target_id}))


func stop_cast() -> void:
	Net.send(Proto.encode_stop_cast())


## Orders our pet (attack uses the current target).
func send_pet_command(order: int) -> void:
	pet_commands_sent += 1
	Net.send(Proto.encode_pet_command({"command": order, "target_id": target_id if order == 0 else 0}))


## A command dropped on the hotbar ("cmd:...", see class_ui.gd).
func run_hotbar_command(cmd: String) -> void:
	match cmd:
		"cmd:sit":
			set_sitting(int(stats.get("flags", 0)) & FLAG_SITTING == 0)
		"cmd:consider":
			consider()
		"cmd:loot":
			loot_target()
		"cmd:auto_fire":
			toggle_auto_fire()
		"cmd:pet_attack":
			send_pet_command(0)
		"cmd:pet_follow":
			send_pet_command(1)
		"cmd:pet_guard":
			send_pet_command(2)
		"cmd:pet_back":
			send_pet_command(3)
		"cmd:pet_dismiss":
			send_pet_command(4)
		"cmd:companion_attack":
			order_companions(0)
		"cmd:companion_follow":
			order_companions(1)
		"cmd:companion_hold":
			order_companions(2)
		"cmd:companion_stand":
			order_companions(3)
		"cmd:stop":
			stop_cast()


func memorize(gem: int, spell_id: String) -> void:
	Net.send(Proto.encode_memorize_spell({"gem": gem, "spell_id": spell_id}))


func forget(gem: int) -> void:
	Net.send(Proto.encode_memorize_spell({"gem": gem, "spell_id": ""}))


func scribe(slot: int) -> void:
	Net.send(Proto.encode_scribe_spell({"slot": slot}))


func open_trainer() -> void:
	if target_id != 0 and remotes.has(target_id) and (remotes[target_id] as RemoteEntity).kind == RemoteEntity.KIND_NPC:
		Net.send(Proto.encode_trainer_open({"npc_id": target_id}))
	else:
		chat.add_system("Target a trainer to talk to them (click them, then press T).")


## Talk to the targeted NPC: trainers train, vendors trade, bankers open the bank, auctioneers the board.
## A targeted player is offered a trade instead; townsfolk and guards are hailed (Phase 37).
func interact() -> void:
	# Phase 78: with nobody to talk to as our target, whoever is right beside us will do.
	var t: RemoteEntity = remotes.get(target_id) as RemoteEntity
	if t == null or t.kind == RemoteEntity.KIND_CORPSE or (t.is_prey() and not t.can_hail()):
		var near: int = _beside(func(r: RemoteEntity) -> bool: return r.kind == RemoteEntity.KIND_NPC or (r.can_hail() and r.is_alive() and (r.is_civilian() or r.is_guard())))
		if near != 0:
			set_target(near)
	if room_view != null and target_id == 0 and room_view.chest_near() != 0:  # Phase 86
		open_chest(room_view.chest_near())
		return
	if target_id == 0 or not remotes.has(target_id):
		chat.add_system("Target someone to talk to them (click them, then press T).")
		return
	var r: RemoteEntity = remotes[target_id]
	if r.kind == RemoteEntity.KIND_PLAYER:
		trade_request()
		return
	if r.kind == RemoteEntity.KIND_MOB:
		# The server answers: a line in say chat, or that they have nothing to say; or (Phase 46) a hawker's tray or a
		# porter's errands.
		Net.send(Proto.encode_npc_talk({"npc_id": target_id}))
		return
	if r.kind != RemoteEntity.KIND_NPC:
		chat.add_system("%s has nothing to say." % _cap(r.display_name))
		return
	match r.class_id:
		"recruiter":
			hud.companions.set("wanted", true)
			Net.send(Proto.encode_recruiter_open({"npc_id": target_id}))
		"steward":  # Phase 77
			hud.halls.set("wanted", true)
			Net.send(Proto.encode_hall_open({"npc_id": target_id}))
		"deedkeeper":  # Phase 86
			hud.homes.set("wanted", true)
			Net.send(Proto.encode_home_open({"npc_id": target_id}))
		"barber":  # Phase 75
			hud.barber.set("wanted", true)
			Net.send(Proto.encode_barber_open({"npc_id": target_id}))
		"delver":  # Phase 66
			hud.delves.set("wanted", true)
			Net.send(Proto.encode_delve_open({"npc_id": target_id, "depth": 0}))
		"herald":  # Phase 64: they say their piece, and the board opens
			Net.send(Proto.encode_npc_talk({"npc_id": target_id}))
			_close_other_npc_windows()
			hud.crafts.call("close_windows")
			hud.board.call("open")
		"teleporter", "ferry", "binder":
			Net.send(Proto.encode_travel_open({"npc_id": target_id}))
		"questgiver", "mount":  # (Phase 50: a mount at the rail: the server says what it is, and opens its keeper's goods)
			Net.send(Proto.encode_npc_talk({"npc_id": target_id}))
		"vendor":
			Net.send(Proto.encode_vendor_open({"npc_id": target_id}))
		"banker":
			Net.send(Proto.encode_bank_open({"npc_id": target_id}))
		"station":
			Net.send(Proto.encode_craft_open({"npc_id": target_id}))
		"auctioneer":
			auction_npc = target_id
			Net.send(Proto.encode_auction_open({"npc_id": target_id}))
		_:
			Net.send(Proto.encode_trainer_open({"npc_id": target_id}))


## Phase 76: which of a delve's doors are shut (DelveState): to our feet, and to the eye.
func _delve_doors(mask: int) -> void:
	zone.shut_doors(mask)
	var doors: Node3D = get_node_or_null("DelveDoors") as Node3D
	if doors != null:
		if bool(doors.call("set_shut", mask, not _doors_known)):
			UI.sound("delve_door")
		_doors_known = true


## Phase 64: lets in, or turns away, someone who asks to join us.
func answer_ask(ask_id: int, accept: bool) -> void:
	Net.send(Proto.encode_board_answer({"ask_id": ask_id, "accept": accept}))


func dialog_choose(npc_id: int, key: String) -> void:
	Net.send(Proto.encode_npc_choose({"npc_id": npc_id, "key": key}))


func quest_abandon(quest_id: String) -> void:
	Net.send(Proto.encode_quest_abandon({"quest_id": quest_id}))


## Phase 60: offers a quest we are on to our group mates here.
func quest_share(quest_id: String) -> void:
	Net.send(Proto.encode_quest_share({"quest_id": quest_id}))


## Phase 61: go by this title from now on ("" = none).
func choose_title(title_id: String) -> void:
	Net.send(Proto.encode_title_choose({"id": title_id}))


## An NPC's dot on the maps: quest givers gold, the rest green.
static func npc_dot(role: String) -> Color:
	return Color(1.0, 0.85, 0.3) if role == "questgiver" else Color(0.45, 0.95, 0.45)


## What the minimap and map draw: you, the zone's shapes and exits, and everything nearby.
func map_snapshot() -> Dictionary:
	if zone == null or local_player == null:
		return {}
	var dots: Array = []
	for r: RemoteEntity in remotes.values():
		var c: Color = Color(0.9, 0.3, 0.25)
		match r.kind:
			RemoteEntity.KIND_PLAYER:
				c = Color(0.4, 0.7, 1.0)
			RemoteEntity.KIND_NPC:
				if r.class_id == "mount":
					continue  # (the stablemaster beside it has a dot)
				c = npc_dot(r.class_id)
			RemoteEntity.KIND_CORPSE:
				c = Color(0.55, 0.55, 0.55)
			_:
				if r.is_pet():
					c = Color(0.5, 0.8, 1.0)
				elif r.is_civilian():  # Phase 46: one who trades or gives quests shows as an NPC does
					c = npc_dot(r.class_id) if r.service_role() != "" else RemoteEntity.CIVILIAN_COLOR
		dots.append([r.position, c])
	var signs: Array = []  # Phase 60
	for eid: int in quest_marks:
		if remotes.has(eid):
			signs.append([(remotes[eid] as RemoteEntity).position, RemoteEntity.quest_sign(int(quest_marks[eid])), RemoteEntity.quest_color(int(quest_marks[eid]))])
	var goals: Array = hud.world_ui.call("shown_goals") if hud != null else []
	for g: Variant in goals:  # someone on their rounds is where we see them
		var gd: Dictionary = g
		if remotes.has(int(gd["npc_id"])):
			gd["x"] = (remotes[int(gd["npc_id"])] as RemoteEntity).position.x
			gd["z"] = (remotes[int(gd["npc_id"])] as RemoteEntity).position.z
	var lines: Array = []
	for l: Variant in zone.zone_lines():
		var ld: Dictionary = (l as Dictionary).duplicate()
		ld["label"] = str(ld.get("to", "")).replace("_", " ").capitalize()
		lines.append(ld)
	var m: Dictionary = {"pos": local_player.position, "yaw": local_player.yaw, "dots": dots, "lines": lines, "bounds": zone.bounds,
		"zone": str(info["zone_name"]), "walls": zone.geom.boxes, "circles": zone.geom.circles,
		"signs": signs, "goals": goals, "event": (hud.events.call("marks") as Array) + (hud.delves.call("marks") as Array) if hud != null else []}
	if zone.dungeon != null:
		m["tiles"] = {"cell": zone.dungeon.cell, "origin": zone.dungeon.origin, "w": zone.dungeon.w, "solid": zone.dungeon.solid}
	return m


func hire_companion(npc_id: int, person: String) -> void:
	Net.send(Proto.encode_companion_hire({"npc_id": npc_id, "person": person}))


## Phase 63: gives a companion a keepsake from the pack ("" = asks for theirs back).
func give_keepsake(person: String, item_id: String) -> void:
	Net.send(Proto.encode_companion_gift({"person": person, "item": item_id}))


func ask_deeds() -> void:
	Net.send(Proto.encode_deeds_open({}))


## Orders our companions, or one of them (attack uses the current target).
func order_companions(command: int, person: String = "") -> void:
	Net.send(Proto.encode_companion_command({"command": command, "person": person, "target_id": target_id if command == 0 else 0}))


## "/companion hold", "/companion hold rhona", "/companion renew rhona": a name is any part of one of ours'.
func _companion_command(args: String) -> void:
	var words: PackedStringArray = args.strip_edges().to_lower().split(" ", false)
	var order: int = int(COMPANION_ORDERS.get(words[0], -1)) if not words.is_empty() else -1
	if order < 0:
		chat.add_system("Usage: /companion attack | follow | hold | stand | renew | dismiss [NAME]")
		return
	var from: int = 2 if words[0] == "stand" and words.size() > 1 and words[1] == "down" else 1  # ("stand down")
	var needle: String = " ".join(words.slice(from))
	if needle == "":
		order_companions(order)
		return
	for c: Dictionary in hud.companions.call("mine"):
		if str(c["name"]).to_lower().contains(needle):
			order_companions(order, str(c["id"]))
			return
	chat.add_system("No companion of yours goes by that name.")


func travel_choose(npc_id: int, dest: String) -> void:
	Net.send(Proto.encode_travel_choose({"npc_id": npc_id, "dest": dest}))


# ------------------------------------------------------------------------------ items (Phase 5)

func move_item(from_code: int, to_code: int, count: int = 0) -> void:
	Net.send(Proto.encode_move_item({"from_slot": from_code, "to_slot": to_code, "count": count}))


func destroy_item(code: int, item_id: String) -> void:
	Net.send(Proto.encode_destroy_item({"slot": code, "item_id": item_id}))


func use_item(code: int) -> void:
	Net.send(Proto.encode_use_item({"slot": code, "target_id": target_id}))


func craft_combine(npc_id: int, recipe_id: String, request: int) -> void:
	Net.send(Proto.encode_craft_combine({"npc_id": npc_id, "recipe_id": recipe_id, "request": request}))


func vendor_buy(npc_id: int, item_id: String, count: int = 1, buyback: bool = false) -> void:
	Net.send(Proto.encode_vendor_buy({"npc_id": npc_id, "item_id": item_id, "count": count, "buyback": buyback}))


func vendor_sell(npc_id: int, code: int, count: int = 0) -> void:
	Net.send(Proto.encode_vendor_sell({"npc_id": npc_id, "slot": code, "count": count}))


func bank_coin(deposit: bool, amount: int) -> void:
	if amount > 0:
		Net.send(Proto.encode_bank_coin({"deposit": deposit, "amount": amount}))


## Phase 70: the guild bank (at a banker): look at it or look away, move a stack in or out, and coin.
func guild_bank_look(open: bool) -> void:
	Net.send(Proto.encode_guild_bank_open({"open": open}))


func guild_bank_move(deposit: bool, code: int, item_id: String, count: int = 0) -> void:
	Net.send(Proto.encode_guild_bank_move({"deposit": deposit, "slot": code, "item_id": item_id, "count": count}))


## Phase 71: its leader buys its next size, or sets what a rank may take out in a day.
func guild_bank_room(slots: int) -> void:
	Net.send(Proto.encode_guild_bank_room({"slots": slots}))


func guild_bank_limit(rank: int, stacks: int, coin: int) -> void:
	Net.send(Proto.encode_guild_bank_limit({"rank": rank, "stacks": stacks, "coin": coin}))


func guild_bank_coin(deposit: bool, amount: int) -> void:
	if amount > 0:
		Net.send(Proto.encode_guild_bank_coin({"deposit": deposit, "amount": amount}))


func trade_request() -> void:
	if target_id == 0 or not remotes.has(target_id) or (remotes[target_id] as RemoteEntity).kind != RemoteEntity.KIND_PLAYER:
		chat.add_system("Target another player to trade with them.")
		return
	Net.send(Proto.encode_trade_request({"target_id": target_id}))


func trade_respond(from_id: int, accept: bool) -> void:
	Net.send(Proto.encode_trade_respond({"from_id": from_id, "accept": accept}))


func trade_set_item(index: int, code: int) -> void:
	Net.send(Proto.encode_trade_set_item({"index": index, "slot": code}))


func trade_set_coin(coin: int) -> void:
	Net.send(Proto.encode_trade_set_coin({"coin": coin}))


## trade_id and revision name the offer the player saw: the server ignores an accept for one that changed.
func trade_accept(accept: bool, trade_id: int = 0, revision: int = 0) -> void:
	Net.send(Proto.encode_trade_accept({"accept": accept, "trade_id": trade_id, "revision": revision}))


func trade_cancel() -> void:
	Net.send(Proto.encode_trade_cancel())


func auction_search(npc_id: int, text: String, kind: String, min_level: int, max_level: int, page: int, mine: bool) -> void:
	Net.send(Proto.encode_auction_search({"npc_id": npc_id, "text": text, "kind": kind, "min_level": min_level, "max_level": max_level,
		"page": page, "mine": mine}))


func auction_post(npc_id: int, code: int, item_id: String, price: int) -> void:
	Net.send(Proto.encode_auction_post({"npc_id": npc_id, "slot": code, "item_id": item_id, "price": price}))


func auction_buy(npc_id: int, listing_id: int, price: int) -> void:
	Net.send(Proto.encode_auction_buy({"npc_id": npc_id, "listing_id": listing_id, "price": price}))


func auction_cancel(npc_id: int, listing_id: int) -> void:
	Net.send(Proto.encode_auction_cancel({"npc_id": npc_id, "listing_id": listing_id}))


func roll_choice(roll_id: int, choice: int) -> void:
	Net.send(Proto.encode_loot_roll_choice({"roll_id": roll_id, "choice": choice}))


## Phase 73: our own look follows our inventory, less a helmet we chose to hide.
func _show_own_gear() -> void:
	local_player.set_equipment(ItemDb.gear_shown(worn_items, bool(sheet.get("helmet_hidden", false))))


## Players and NPCs show what they wear: the server sends the worn primary/secondary/ranged items, and the
## armour that is drawn: the chest picks the outfit, the rest are pieces over it (Phase 72). Phase 43: for a mob, what it carries in its arms.
func _on_equipment(msg: Dictionary) -> void:
	var eid: int = int(msg["entity_id"])
	var held: Dictionary = VisualLibrary.gear_shown(msg)
	if eid == my_id:
		local_player.set_equipment(held)
	elif remotes.has(eid):
		var r: RemoteEntity = remotes[eid] as RemoteEntity
		if r.kind == RemoteEntity.KIND_MOB:
			r.set_carry(str(msg.get("carry", "")), msg.get("wares", []) as Array)  # Phase 43: a camp member bringing something home
		else:
			r.set_equipment(held)


## Phase 77: the crest on somebody's cloak, or ours.
func _on_crest(eid: int, crest: int) -> void:
	if eid == my_id:
		local_player.visual.set_crest(crest)
	elif remotes.has(eid):
		(remotes[eid] as RemoteEntity).set_crest(crest)


## Phase 86: the room we are in, and the panel it is furnished with.
func _connect_room() -> void:
	hud.homes.set("at_home", str(info.get("home", "")) != "")
	room_view.furnish.connect(furnish)
	room_view.held_changed.connect(func(item: String) -> void: hud.homes.call("set_holding", item))
	room_view.refused.connect(func(why: String) -> void: chat.add_system(why))
	room_view.chest_clicked.connect(open_chest)
	hud.homes.connect("taken_up", func(act: int, item: String, slot: int) -> void: room_view.take_up(act, item, slot))
	hud.homes.connect("editing", func(on: bool) -> void:
		room_view.editing = on
		if not on:
			room_view.let_go())
	hud.items.connect("place_furniture", func(code: int, item: String) -> void:
		hud.homes.call("open_panel", true)
		room_view.take_up(0, item, code))


func furnish(fields: Dictionary) -> void:
	Net.send(Proto.encode_furnish(fields))


func home_act(act: int, npc_id: int, what: String, value: int) -> void:
	Net.send(Proto.encode_home_act({"act": act, "npc_id": npc_id, "what": what, "value": value}))


func open_chest(uid: int) -> void:
	_chest = uid
	Net.send(Proto.encode_home_store_open({"uid": uid}))


func chest_move(deposit: bool, code: int, item_id: String, count: int) -> void:
	Net.send(Proto.encode_home_store_move({"deposit": deposit, "slot": code, "item_id": item_id, "count": count}))


## Everybody who takes up floor, as (x, z): nothing is set down on them.
func _bodies() -> PackedVector2Array:
	var out: PackedVector2Array = PackedVector2Array()
	for r: RemoteEntity in remotes.values():
		if r.kind == RemoteEntity.KIND_PLAYER or r.kind == RemoteEntity.KIND_NPC:
			out.append(Vector2(r.position.x, r.position.z))
	return out


## Phase 77: what was asked of a hall-steward.
func hall_act(act: int, npc_id: int, what: String, value: int) -> void:
	Net.send(Proto.encode_hall_act({"act": act, "npc_id": npc_id, "what": what, "value": value}))


## Phase 75: somebody, or we, have been to a barber.
func _on_look(eid: int, look: int) -> void:
	if eid == my_id:
		local_player.set_chosen_look(look)
		_my_character()["look"] = look
	elif remotes.has(eid):
		(remotes[eid] as RemoteEntity).set_chosen_look(look)


## Phase 75: how the barber's window shows us.
func _in_the_chair() -> Dictionary:
	return {"race": local_player.race, "gender": local_player.gender, "class_id": local_player.class_id, "equipment": local_player.equipment}


func restyle(npc_id: int, look: int, cost: int) -> void:
	Net.send(Proto.encode_barber_restyle({"npc_id": npc_id, "look": look, "cost": cost}))


func trainer_buy(npc_id: int, item_id: String) -> void:
	Net.send(Proto.encode_trainer_buy({"npc_id": npc_id, "item_id": item_id}))


## Answers the offer the prompt showed (the server ignores replies to an offer it replaced).
func rez_answer(offer_id: int, accept: bool) -> void:
	Net.send(Proto.encode_rez_response({"offer_id": offer_id, "accept": accept}))


## Phase 78: the nearest of those `accept` takes who is right beside us, 0 without one.
func _beside(accept: Callable) -> int:
	var best: int = 0
	var best_d: float = REACH
	for r: RemoteEntity in remotes.values():
		var d: float = r.position.distance_to(local_player.position)
		if d < best_d and accept.call(r):
			best_d = d
			best = r.entity_id
	return best


func loot_target() -> void:
	if target_id == 0 or not remotes.has(target_id) or (remotes[target_id] as RemoteEntity).kind != RemoteEntity.KIND_CORPSE:
		# Phase 78: as for talking. Another player's body (it has a class, or since a restart no
		# model but "humanoid") is theirs alone.
		var near: int = _beside(func(r: RemoteEntity) -> bool: return r.kind == RemoteEntity.KIND_CORPSE and ((r.class_id == "" and r.model != "humanoid") or r.display_name == hud.my_name + "'s corpse"))
		if near != 0:
			set_target(near)
	if target_id != 0 and remotes.has(target_id) and (remotes[target_id] as RemoteEntity).kind == RemoteEntity.KIND_CORPSE:
		Net.send(Proto.encode_loot_open({"corpse_id": target_id}))
	else:
		chat.add_system("There is no corpse beside you to loot.")


func loot_take(slot: int) -> void:
	if hud.loot_corpse != 0:
		Net.send(Proto.encode_loot_take({"corpse_id": hud.loot_corpse, "slot": slot}))


## Phase 14: the master looter hands item `slot` of the open corpse to a raider.
func loot_give(slot: int, to: String) -> void:
	if hud.loot_corpse != 0:
		Net.send(Proto.encode_loot_give({"corpse_id": hud.loot_corpse, "slot": slot, "to": to}))


func loot_close() -> void:
	if hud.loot_corpse != 0:
		Net.send(Proto.encode_loot_close({"corpse_id": hud.loot_corpse}))
	hud.hide_loot()


func respawn() -> void:
	Net.send(Proto.encode_respawn_request())


func set_sitting(sitting: bool) -> void:
	Net.send(Proto.encode_set_sitting({"sitting": sitting}))


func consider() -> void:
	if target_id == 0 or not remotes.has(target_id):
		chat.add_system("You must have a target to consider.")
		return
	var r: RemoteEntity = remotes[target_id]
	var verdicts: Array[String] = [
		"looks like it would not be worth your time.", "looks like an easy fight.", "looks like a fair fight, in your favor.",
		"looks like an even fight.", "looks like quite a gamble.", "looks like it would wipe the floor with you!",
	]
	if target_regard < REGARDS.size():
		chat.add_system("%s %s -- %s (level %d)" % [_cap(r.display_name), REGARDS[target_regard], verdicts[clampi(target_con, 0, 5)], r.level])
	else:
		chat.add_system("%s (level %d) %s" % [_cap(r.display_name), r.level, verdicts[clampi(target_con, 0, 5)]])
	Net.send(Proto.encode_consider({}))  # Phase 78


func _on_command(cmd: String, args: String) -> void:
	match cmd:
		"sit":
			set_sitting(true)
		"stand":
			set_sitting(false)
		"loc":
			chat.add_system("Your location is %.1f, %.1f." % [local_player.position.x, local_player.position.z])
		"con", "consider":
			consider()
		"attack":
			toggle_auto_attack()
		"autofire", "ranged", "shoot":
			toggle_auto_fire()
		"target":
			_target_by_name(args)
		"cast":
			var n: int = args.strip_edges().to_int()
			if n >= 1 and n <= 8:
				cast_gem(n - 1)
			else:
				chat.add_system("Usage: /cast 1-8 (the spell gem to cast).")
		"stopcast":
			stop_cast()
		"book", "spellbook":
			hud.spells.call("toggle_spellbook")
		"group":
			hud.social.call("toggle_group")
		"board":
			hud.board.call("toggle")
		"raidwindow":
			hud.social.call("toggle_raid")
		"friends":
			hud.social.call("toggle_friends")
		"pet":
			var word: String = args.strip_edges().to_lower().replace(" ", "")
			if PET_ORDERS.has(word):
				send_pet_command(int(PET_ORDERS[word]))
			else:
				chat.add_system("Usage: /pet attack | follow | guard | back | dismiss")
		"companion", "companions":
			_companion_command(args)
		"stopsong":
			stop_cast()
		"skills":
			hud.class_ui.call("toggle_skills")
		"trade":
			# A name that is not here must not fall back to whoever is targeted already.
			if args.strip_edges() == "" or _target_by_name(args):
				trade_request()
		"lootrule":
			match args.strip_edges().to_lower():
				"rr", "roundrobin", "round robin":
					Net.send(Proto.encode_set_loot_rule({"rule": 1}))
				"ng", "needgreed", "need", "greed":
					Net.send(Proto.encode_set_loot_rule({"rule": 0}))
				_:
					chat.add_system("Usage: /lootrule ng (need before greed) | rr (round robin)")
		"inventory", "inv":
			hud.toggle_inventory()
		"help":
			chat.add_system("Here: /sit /stand /loc /con /attack /autofire /target NAME /cast N /stopcast /stopsong /pet ORDER /companion ORDER [NAME] /book /skills /trade [NAME] /inv /group /board /friends.")
			send_command("help")
		_:
			# Everything else (groups, guilds, friends, /who, /assist, /gm, ...) is the server's.
			send_command((cmd + " " + args).strip_edges())


## Targets the nearest entity whose name contains `text`; false (with a message) when there is none.
## A slash command for the server to parse (without the slash).
func send_command(text: String) -> void:
	if text.strip_edges() != "":
		Net.send(Proto.encode_slash_command({"text": text.strip_edges()}))


func _target_by_name(text: String) -> bool:
	var needle: String = text.strip_edges().to_lower()
	if needle == "":
		return false
	var best: int = 0
	var best_d: float = INF
	for r: RemoteEntity in remotes.values():
		if r.display_name.to_lower().contains(needle):
			var d: float = r.position.distance_to(local_player.position)
			if d < best_d:
				best_d = d
				best = r.entity_id
	if best != 0:
		set_target(best)
		return true
	chat.add_system("No '%s' nearby." % text)
	return false


## Phase 38: a say, shout or emote line floats over who said it, if they are here to be seen (a speaker we
## are not shown, hidden or sneaking, gets none) and bubbles are on in the settings.
func speech_bubble(channel: int, from_name: String, text: String, speaker: int) -> void:
	if speaker == 0:
		return
	var who: Node3D = local_player if speaker == my_id else remotes.get(speaker, null) as Node3D
	# Phase 52: whoever says or shouts a line nods and gestures as it does (bubbles on or off).
	if who != null and channel != SpeechBubbles.CHANNEL_EMOTE and SpeechBubbles.bubbled(channel) and who.has_method("on_speak"):
		who.call("on_speak", text)
	if bubbles == null or not Settings.bubbles_on() or not SpeechBubbles.bubbled(channel):
		return
	if who != null:
		bubbles.say(who, channel, from_name, text)
		bubbles_seen.append([from_name, SpeechBubbles.bubble_text(channel, from_name, text), speaker])
		bubbles_shown += 1
		if bubbles_seen.size() > 20:
			bubbles_seen.pop_front()


# ------------------------------------------------------------------------------ server messages

## Phase 85: the living players (and hired companions) in sight, as (x, z): who stands in a mark.
func _people_standing() -> PackedVector2Array:
	var out: PackedVector2Array = PackedVector2Array()
	if (int(stats.get("flags", 0)) & FLAG_DEAD) == 0:
		out.append(Vector2(local_player.position.x, local_player.position.z))
	for r: RemoteEntity in remotes.values():
		if (r.kind == RemoteEntity.KIND_PLAYER or r.is_companion()) and (r.flags & FLAG_DEAD) == 0:
			out.append(Vector2(r.position.x, r.position.z))
	return out


## Phase 60: a creature winds up a strike: the ground it will hit is marked, and it is named in the combat log.
func _on_strike(msg: Dictionary) -> void:
	strike_marks.apply(msg)
	var eid: int = int(msg["entity_id"])
	if eid == 0:  # Phase 66: nobody's doing: a body about to burst
		chat.add_combat("A body swells. Stand clear of it!", Color(1.0, 0.7, 0.35))
		return
	var asks: String = ""  # Phase 85
	match int(msg["kind"]):
		1:
			asks = " Stand in the blue mark together, and share it out!"
		2:
			asks = " Hold every blue mark, %d in each!" % int(msg["need"])
	chat.add_combat("%s readies %s.%s" % [_cap(_name_of(eid, true)), str(msg["ability"]), asks], Color(1.0, 0.7, 0.35))
	Audio.play_school("cast", int(msg["school"]))
	var who: Node3D = _anchor_of(eid)
	fx.cast(who, int(msg["school"]), str(msg["ability"]), true)
	if who != null:
		who.call("on_cast_start", null)


func _on_strike_end(msg: Dictionary) -> void:
	var landed: bool = bool(msg["landed"])
	var s: Dictionary = strike_marks.finish(int(msg["strike_id"]), landed)
	if s.is_empty():
		return
	var who: Node3D = _anchor_of(int(s["entity"]))
	fx.cast(who, 0, "", false)
	fx.cast_ended(who, false)  # Phase 68: (the marks burst; there is no ring round the caster)
	_note_cast_end(int(s["entity"]))
	if who != null:
		who.call("on_cast_end", landed, true)
	if not landed:
		return
	strikes_landed += 1
	Audio.play_school("impact", int(s["school"]))
	var burst: String = Effects.impact_for("spell_hit", str(s["ability"]))
	for p: Vector3 in strike_marks.points(s, 10):
		fx.burst(burst, p, int(s["school"]))


func _on_world_message(msg: Dictionary) -> void:
	var id: int = msg["_id"]
	match id:
		Proto.ENTITY_SPAWN:
			var eid: int = int(msg["entity_id"])
			if eid == my_id:  # our own look changed (an illusion)
				local_player.apply_spawn_look(msg)
				return
			if remotes.has(eid):
				(remotes[eid] as RemoteEntity).refresh(msg)
				return
			var r: RemoteEntity = RemoteEntity.new()
			r.setup(msg, _server_time)
			if r.kind == RemoteEntity.KIND_CORPSE:
				r.fresh_death = _consume_recent_death(r.position)
			r.name = "Entity_%d" % eid
			add_child(r)
			remotes[eid] = r
			r.set_raid_mark(_raid_mark_of(eid))
			r.set_quest_mark(int(quest_marks.get(eid, 0)))
			if r.kind == RemoteEntity.KIND_PLAYER:
				seen_names[str(msg["name"])] = true
			if eid == target_id:
				r.set_selected(true)
		Proto.ENTITY_DESPAWN:
			var eid: int = int(msg["entity_id"])
			if remotes.has(eid):
				var r: RemoteEntity = remotes[eid]
				r.queue_free()
				remotes.erase(eid)
			_voice_engaged.erase(eid)
			strike_marks.forget(eid)
			fight_stages.erase(eid)
			if eid == target_id:
				target_id = 0
				hud.clear_target()
				hud.spells.call("clear_target_buffs")
		Proto.SNAPSHOT:
			snapshots_received += 1
			var t: float = float(msg["server_tick"]) / float(_tick_rate)
			if not _has_time or absf(_server_time - t) > 0.25:
				_server_time = t
				_has_time = true
			else:
				_server_time = lerpf(_server_time, t, 0.05)
			local_player.reconcile(int(msg["ack_seq"]), Vector3(float(msg["self_x"]), float(msg["self_y"]), float(msg["self_z"])), false)
			for e: Dictionary in msg["entities"]:
				var eid: int = int(e["entity_id"])
				if remotes.has(eid):
					var r: RemoteEntity = remotes[eid]
					r.push_state(t, Vector3(float(e["x"]), float(e["y"]), float(e["z"])), float(e["yaw"]), int(e["hp_pct"]), int(e["flags"]),
						int(e.get("flags2", 0)))
		Proto.MOVE_CORRECTION:
			corrections_received += 1
			local_player.reconcile(int(msg["ack_seq"]), Vector3(float(msg["x"]), float(msg["y"]), float(msg["z"])), true)
		Proto.CHAT_MESSAGE:
			chat.add_message(int(msg["channel"]), str(msg["from_name"]), str(msg["text"]))
			speech_bubble(int(msg["channel"]), str(msg["from_name"]), str(msg["text"]), int(msg["speaker"]))
			if int(msg["channel"]) == ChatWindow.CHANNEL_TELL:
				UI.sound("tell")
		Proto.PLAYER_STATS:
			var old_level: int = my_level
			# Phase 18: the first stats after entering only set the level (the character list it started from
			# can be older than a level gained since): only a rise seen in this world is a level-up.
			var first: bool = stats.is_empty()
			stats = msg
			my_level = int(msg["level"])
			if my_level != old_level:
				hud.world_ui.call("refresh_level")  # an open world map recolours its bands
			if float(msg["run_speed"]) > 0.0:
				local_player.run_speed = float(msg["run_speed"])
			# Phase 33: with the speed, before a snapshot can replay inputs with a stale road rule.
			local_player.road_blocked = (int(msg["flags"]) & FLAG_IN_COMBAT) != 0 or (int(msg["flags2"]) & FLAG2_SNEAKING) != 0
			if my_level > old_level and not first:
				level_ups += 1
				UI.sound("level_up")
				fx.spawn(Effects.impact_for("level_up", ""), local_player, 0)
				cues.level_up()
				tips.note("level")
			hud.set_stats(msg)
		Proto.TARGET_INFO:
			_on_target_info(msg)
		Proto.COMBAT_EVENT:
			_on_combat_event(msg)
		Proto.ABILITY_LIST:
			abilities = msg["abilities"]
			hud.set_abilities(abilities, local_player.display_name)
		Proto.ABILITY_RESULT:
			hud.note_ability_result(msg)
			hud.spells.call("note_ability_result", msg)
			if bool(msg["ok"]):
				abilities_used += 1
			elif str(msg["message"]) != "":
				chat.add_combat(str(msg["message"]), Color(1.0, 0.55, 0.45))
		Proto.PLAYER_DIED:
			UI.sound("death")
			deaths += 1
			last_death = msg
			death_position = local_player.position
			tips.note("death")
			hud.show_death(str(msg["killer"]), int(msg["xp_lost"]))
			set_target(0)
		Proto.LOOT_WINDOW:
			UI.sound("loot_coin")
			hud.show_loot(msg)
		Proto.LOOT_CLOSED:
			hud.hide_loot()
			last_loot_closed = str(msg["message"])
			if last_loot_closed != "":
				chat.add_system(last_loot_closed)
			else:
				corpses_looted += 1  # closed normally: everything we wanted is in the pack
		Proto.INVENTORY:
			hud.set_inventory(msg)
			hud.crafts.call("set_inventory", msg)
			worn_items = msg["items"] as Array
			_show_own_gear()
		Proto.CRAFT_WINDOW:
			last_craft_window = msg
			if int(msg["npc_id"]) != 0:
				UI.sound("ui_open")
				_close_other_npc_windows()  # one NPC window at a time: the station's
			hud.crafts.call("show_station", msg)
		Proto.CRAFT_STARTED:
			hud.crafts.call("on_started", msg)
		Proto.CRAFT_RESULT:
			if not bool(msg["refused"]):  # a refusal combined nothing: the chat already says why
				last_craft_result = msg
				craft_results += 1
				UI.sound("loot_item" if bool(msg["success"]) else "spell_fizzle")
			hud.crafts.call("on_result", msg)
		Proto.CRAFT_SKILLS:
			craft_skills = msg["skills"] as Array if not bool(msg["announce"]) else craft_skills
			hud.crafts.call("set_craft_skills", msg)
			hud.class_ui.call("set_craft_skills", msg)
			if bool(msg["announce"]):
				for s: Dictionary in msg["skills"]:
					chat.add_system("You have become better at %s! (%d)" % [str(s["name"]), int(s["value"])])
		Proto.SKILL_VALUES:
			hud.class_ui.call("set_skills", msg)
			if bool(msg["announce"]):
				for s: Dictionary in msg["skills"]:
					chat.add_system("You have become better at %s! (%d)" % [str(s["name"]), int(s["value"])])
		Proto.SPELL_BOOK:
			hud.spells.call("set_spellbook", msg)
			hud.refresh_hotbar()
		Proto.GEM_BAR:
			hud.spells.call("set_gems", msg)
			hud.refresh_hotbar()
		Proto.CAST_START:
			var caster: int = int(msg["caster_id"])
			if caster == my_id:
				Audio.play_school("cast", int(msg["school"]))
				hud.spells.call("cast_started", msg)
			else:
				chat.add_combat("%s begins to cast %s." % [_cap(_name_of(caster, true)), str(msg["spell_name"])], Color(0.7, 0.65, 0.9))
			fx.cast(_anchor_of(caster), int(msg["school"]), str(msg["spell_name"]), true)
			var who: Node3D = _anchor_of(caster)
			if who != null:
				who.call("on_cast_start", _anchor_of(int(msg["target_id"])))
		Proto.CAST_END:
			var caster: int = int(msg["caster_id"])
			fx.cast(_anchor_of(caster), 0, "", false)
			fx.cast_ended(_anchor_of(caster), int(msg["result"]) == 0)
			_note_cast_end(caster)
			var who: Node3D = _anchor_of(caster)
			if who != null:
				who.call("on_cast_end", int(msg["result"]) == 0, true)
			if caster == my_id:
				hud.spells.call("cast_ended", msg)
				var why: String = str(msg["message"])
				if why.ends_with("you moved."):
					tips.note("moved_casting")
				if int(msg["result"]) != 0 and why != "":
					chat.add_combat(why, Color(1.0, 0.55, 0.45))
		Proto.BUFF_LIST:
			var who: int = int(msg["entity_id"])
			if who == my_id:
				hud.spells.call("set_buffs", who, msg["buffs"], true)
			if who == target_id:
				hud.spells.call("set_buffs", who, msg["buffs"], false)
		Proto.TRAINER_WINDOW:
			last_trainer = msg
			_close_offers()
			hud.world_ui.call("close_dialog")  # Phase 79: they may have spoken of lessons first
			hud.spells.call("show_trainer", msg)
		Proto.REZ_OFFER:
			hud.spells.call("show_rez", msg)
			chat.add_system("%s is trying to resurrect you." % str(msg["caster"]))
		Proto.PET_STATUS:
			pet_status = msg
			hud.class_ui.call("set_pet", msg)
		Proto.COMPANION_OFFERS:
			if bool(hud.companions.call("offers_wanted")):
				if not bool(hud.companions.call("offers_visible")):
					_close_other_npc_windows()
					hud.crafts.call("close_windows")
				hud.companions.call("show_offers", msg)
		Proto.COMPANION_STATE:
			companion_state = msg
			hud.companions.call("set_companions", msg)
		Proto.COMPANION_TIES:  # Phase 63
			companion_ties = msg
			hud.companions.call("set_ties", msg)
		Proto.DEED_LIST:
			deed_list = msg
			hud.world_ui.call("set_deeds", msg)
		Proto.SONG_UPDATE:
			song = msg
			if str(msg["song_id"]) != "":
				songs_started += 1
			hud.class_ui.call("set_song", msg)
		Proto.CHARACTER_SHEET:
			var hid: bool = bool(sheet.get("helmet_hidden", false))
			sheet = msg
			hud.items.call("set_sheet", msg)
			if bool(msg["helmet_hidden"]) != hid:
				_show_own_gear()
		Proto.ENTITY_EQUIPMENT:
			_on_equipment(msg)
		Proto.FACTION_STANDINGS:
			factions = msg["factions"] as Array
			hud.world_ui.call("set_factions", factions)
		Proto.NPC_DIALOG:
			last_dialog = msg
			_close_offers()
			hud.spells.call("close_trainer")
			hud.world_ui.call("show_dialog", msg)
		Proto.QUEST_JOURNAL:
			quest_journal = msg
			hud.world_ui.call("set_journal", msg)
			guide_light.point_at(hud.world_ui.call("guided_goal") as Dictionary)
		Proto.QUEST_GUIDE:
			quest_marks.clear()
			for q: Dictionary in msg["marks"]:
				quest_marks[int(q["npc_id"])] = int(q["kind"])
			for eid: int in remotes:
				(remotes[eid] as RemoteEntity).set_quest_mark(int(quest_marks.get(eid, 0)))
			hud.world_ui.call("set_goals", msg["goals"], msg["next"])
			guide_light.point_at(hud.world_ui.call("guided_goal") as Dictionary)
		Proto.AREA_WARNING:
			_on_strike(msg)
		Proto.AREA_WARNING_END:
			_on_strike_end(msg)
		Proto.FIGHT_STAGE:
			_on_fight_stage(msg)
		Proto.TITLE_LIST:
			title_list = msg
			local_player.call("wear_mark", int(msg["mark"]))
			for t: Dictionary in [{"id": "", "text": ""}] + (msg["titles"] as Array):
				if str(t["id"]) == str(msg["chosen"]):
					local_player.call("go_by", str(t["text"]))
			hud.world_ui.call("set_titles", msg)
		Proto.TRAVEL_OPTIONS:
			last_travel = msg
			_close_offers()
			hud.world_ui.call("show_travel", msg)
		Proto.VENDOR_WINDOW:
			last_vendor = msg
			if int(msg["npc_id"]) != 0:
				_close_offers()
			hud.items.call("show_vendor", msg)
		Proto.BANK_WINDOW:
			bank_open = int(msg["npc_id"]) != 0
			if bank_open:
				_close_offers()
			hud.items.call("show_bank", msg)
		Proto.GUILD_BANK_WINDOW:
			hud.items.call("set_guild_bank", msg)
		Proto.TRADE_INVITE:
			hud.items.call("show_invite", msg)
			chat.add_system("%s would like to trade with you." % str(msg["from_name"]))
		Proto.TRADE_STATE:
			hud.items.call("show_trade", msg)
		Proto.TRADE_CLOSED:
			last_trade_closed = msg
			hud.items.call("close_trade", msg)
		Proto.AUCTION_WINDOW:
			auction_npc = int(msg["npc_id"])
			if auction_npc != 0:
				_close_offers()
			hud.items.call("show_auction", msg)
		Proto.AUCTION_RESULTS:
			last_auction_results = msg
			hud.items.call("show_auction_results", msg)
		Proto.WORLD_TIME:
			_apply_world_time(msg)
		Proto.CAMP_STOCK:
			camp_stock.apply(msg)
		Proto.RAID_STATE:
			raid_state = msg
			hud.social.call("set_raid", msg)
			_apply_raid_marks()
		Proto.GROUP_STATE:
			group_state = msg
			hud.social.call("set_group", msg)
			hud.world_ui.call("refresh_sharing")
			hud.board.call("refresh")
		Proto.BOARD_STATE:
			hud.board.call("show_board", msg)
		Proto.WORLD_EVENTS:
			hud.events.call("set_events", msg)
			hud.world_ui.call("set_events", hud.events.call("by_zone"))
		Proto.EVENT_STATE:
			hud.events.call("set_state", msg)
			event_marks.apply(msg)
		Proto.BARBER_WINDOW:
			if bool(hud.barber.call("window_wanted")):
				if not bool(hud.barber.call("any_window_open")):
					_close_other_npc_windows()
					hud.crafts.call("close_windows")
				hud.barber.call("show_window", msg)
		Proto.HALL_WINDOW:
			if bool(hud.halls.call("window_wanted")):
				if not bool(hud.halls.call("any_window_open")):
					_close_other_npc_windows()
					hud.crafts.call("close_windows")
				hud.halls.call("show_window", msg)
		Proto.HOME_WINDOW:  # Phase 86
			if bool(hud.homes.call("window_wanted")):
				if not bool(hud.homes.call("any_window_open")):
					_close_other_npc_windows()
					hud.crafts.call("close_windows")
				hud.homes.call("show_window", msg)
		Proto.ROOM_STATE:
			if room_view != null:
				room_view.show_state(msg)
				hud.homes.call("show_room", msg)
		Proto.HOME_STORE:
			if int(msg["places"]) > 0 and not bool(hud.homes.call("is_chest_open")) and not hud.items.call("is_inventory_open"):
				hud.items.call("toggle_inventory")
			hud.homes.call("show_store", msg)
		Proto.HALL_STATE:
			var hall: Node = get_node_or_null("HallView")
			if hall != null:
				hall.call("show_state", msg)
		Proto.ENTITY_CREST:
			_on_crest(int(msg["entity_id"]), int(msg["crest"]))
		Proto.ENTITY_LOOK:
			_on_look(int(msg["entity_id"]), int(msg["look"]))
		Proto.DELVE_OFFERS:
			if bool(hud.delves.call("offers_wanted")):
				if not bool(hud.delves.call("any_window_open")):
					_close_other_npc_windows()
					hud.crafts.call("close_windows")
				hud.delves.call("show_offers", msg)
		Proto.DELVE_STATE:
			var on: bool = int(msg["phase"]) != 0
			hud.events.set("out_of_the_way", on)
			if on:  # (whichever panel is there says last how much room the tracker leaves)
				hud.events.call("refresh")
			if on:
				_delve_doors(int(msg["doors"]))
			hud.delves.call("set_state", msg)
			if not on:
				hud.events.call("refresh")
		Proto.DELVE_HOARD:  # Phase 76
			if not (msg["items"] as Array).is_empty() and not bool(hud.delves.call("any_window_open")):
				_close_other_npc_windows()
			hud.delves.call("show_hoard", msg)
		Proto.SOCIAL_INVITE:
			if int(msg["ask_id"]) != 0 and int(msg["expires_ms"]) == 0:  # an ask that was shown us no longer stands
				hud.social.call("close_ask", int(msg["ask_id"]))
			else:
				UI.sound("invite")
				last_invite = msg
				hud.social.call("show_invite", msg)
				if int(msg["kind"]) == 0:
					tips.note("invited")
		Proto.GUILD_INFO:
			guild_info = msg
			_on_crest(my_id, int(msg["crest"]))
			hud.social.call("set_guild", msg)
		Proto.FRIENDS_LIST:
			friends_list = msg
			hud.social.call("set_friends", msg)
		Proto.WHO_RESULTS:
			who_results = msg
			hud.social.call("show_who", msg)
		Proto.LOOT_ROLL:
			hud.items.call("show_roll", msg)
			chat.add_system("Roll for %s: Need, Greed or Pass." % ItemDb.name_of(str(msg["item_id"])))


## Phase 61: how a creature's fight goes. The first word of one is only where it stands; a later one that is further on
## is news.
func _on_fight_stage(msg: Dictionary) -> void:
	var eid: int = int(msg["entity_id"])
	var stage: int = int(msg["stage"])
	var marks: Array = msg["marks"] as Array
	var before: Dictionary = fight_stages.get(eid, {}) as Dictionary
	fight_stages[eid] = msg
	if eid == target_id:
		hud.set_fight_stage(msg)
	if not before.is_empty() and stage >= 2 and stage > int(before["stage"]) and stage - 2 < marks.size():
		stage_banner.announce(_name_of(eid, true), str((marks[stage - 2] as Dictionary)["name"]))


func _on_target_info(msg: Dictionary) -> void:
	var eid: int = int(msg["entity_id"])
	if eid == 0:
		if target_id != 0 and remotes.has(target_id):
			(remotes[target_id] as RemoteEntity).set_selected(false)
		target_id = 0
		hud.clear_target()
		hud.spells.call("clear_target_buffs")
		return
	if eid != target_id:
		hud.spells.call("clear_target_buffs")
		# Phase 19 (audit M18): a target the server switched (/assist, a new target after a death) moves
		# the nameplate highlight too, not only one the player clicked.
		if target_id != 0 and remotes.has(target_id):
			(remotes[target_id] as RemoteEntity).set_selected(false)
		if remotes.has(eid):
			(remotes[eid] as RemoteEntity).set_selected(true)
	target_id = eid
	target_con = int(msg["con"])
	target_regard = int(msg.get("regard", 255))
	target_faction = str(msg.get("faction", ""))
	var kind: int = 0
	var talker: bool = false
	var for_sale: bool = false
	if remotes.has(eid):
		kind = (remotes[eid] as RemoteEntity).kind
		for_sale = kind == RemoteEntity.KIND_NPC and (remotes[eid] as RemoteEntity).class_id == "mount"
		talker = (remotes[eid] as RemoteEntity).can_hail()
	hud.set_target(_cap(str(msg["name"])), int(msg["level"]), target_con, int(msg["hp_pct"]), kind, talker, for_sale)
	hud.set_fight_stage(fight_stages.get(eid, {}) as Dictionary)
	reticle.set_color(TargetReticle.color_for(kind, target_con, Hud.CON_COLORS))
	if remotes.has(eid) and TipWatch.too_strong(target_con, _is_foe(remotes[eid] as RemoteEntity)):
		tips.note("too_strong")


## A living creature that is nobody's pet, guard or townsperson.
static func _is_foe(r: RemoteEntity) -> bool:
	return r.kind == RemoteEntity.KIND_MOB and not r.is_pet() and not r.is_civilian() and not r.is_guard() and (r.flags & FLAG_DEAD) == 0


## Phase 78: what our character's state calls for a tip about, twice a second.
func _mind_tips(delta: float) -> void:
	_tip_in -= delta
	if _tip_in > 0.0:
		return
	_tip_in = TIP_EVERY
	if stats.is_empty() or my_level > TipsUi.TOP_LEVEL or not Settings.tips:
		return
	var flags: int = int(stats["flags"])
	var ui: Control = hud.items
	for when: String in TipWatch.of_state({"level": my_level, "class_id": local_player.class_id, "class_armor": str((VisualLibrary.data()["class_armor"] as Dictionary).get(local_player.class_id, "")),
			"hp": stats["hp"], "max_hp": stats["max_hp"], "mana": stats["mana"], "max_mana": stats["max_mana"],
			"fighting": (flags & FLAG_IN_COMBAT) != 0, "dead": (flags & FLAG_DEAD) != 0, "coin": ui.get("coin"), "pack": ui.call("pack_ids"),
			"worn": ui.call("worn_by_index"), "full": not worn_items.is_empty() and int(ui.call("free_pack_slot", "")) == ItemDb.NO_SLOT,
			"spells": hud.spells.get("spells"), "kind": str(info.get("zone_kind", "")), "delve": str(info.get("delve", "")) != "",
			"night": sky != null and sky.is_night, "companions": (hud.companions.call("mine") as Array).size(),
			"guided": hud.world_ui.get("guide_card") != null}):
		tips.note(when)


func _name_of(eid: int, subject: bool) -> String:
	if eid == my_id:
		return "You" if subject else "YOU"
	if remotes.has(eid):
		return (remotes[eid] as RemoteEntity).display_name
	return "something"


static func _cap(s: String) -> String:
	return s if s.is_empty() else s.substr(0, 1).to_upper() + s.substr(1)


func _on_combat_event(e: Dictionary) -> void:
	combat_events += 1
	var src: int = int(e["source_id"])
	var tgt: int = int(e["target_id"])
	var kind: int = int(e["kind"])
	var amount: int = int(e["amount"])
	_animate_event(kind, src, tgt, amount)
	var ability: String = str(e["ability"])
	var mine: bool = src == my_id
	var at_me: bool = tgt == my_id
	_event_sound(kind, mine, at_me, int(e["school"]), ability, src)
	_mob_voice(kind, src, tgt)
	var s: String = _name_of(src, true)
	var t: String = _name_of(tgt, false)
	var line: String = ""
	var color: Color = Color(0.8, 0.8, 0.8)
	match kind:
		Ev.HIT, Ev.CRIT:
			var verb: String = "hit" if mine else "hits"
			line = "%s %s %s for %d points of damage." % [s, verb, t, amount]
			if kind == Ev.CRIT:
				line = ("You score a critical hit! " if mine else "%s scores a critical hit! " % _cap(s)) + line
			color = Color(1.0, 1.0, 1.0) if mine else (Color(1.0, 0.45, 0.4) if at_me else Color(0.75, 0.75, 0.75))
			_float(tgt, str(amount) + ("!" if kind == Ev.CRIT else ""), Color(1.0, 0.95, 0.5) if kind == Ev.CRIT else (Color(1, 0.4, 0.35) if at_me else Color.WHITE), mine or at_me)
		Ev.MISS:
			line = ("You try to hit %s, but miss!" % t) if mine else ("%s tries to hit %s, but misses!" % [s, t])
			_float(tgt, "miss", Color(0.7, 0.7, 0.7), mine or at_me)
		Ev.DODGE, Ev.PARRY, Ev.RIPOSTE:
			var what: String = ["dodges", "parries", "ripostes"][kind - Ev.DODGE]
			var me_what: String = ["dodge", "parry", "riposte"][kind - Ev.DODGE]
			line = ("You %s %s's attack!" % [me_what, s]) if at_me else ("%s %s %s attack!" % [_cap(t), what, "your" if mine else s + "'s"])
			_float(tgt, me_what, Color(0.6, 0.85, 1.0), mine or at_me)
		Ev.ABILITY_HIT:
			line = "%s %s hits %s for %d points of damage." % ["Your" if mine else s + "'s", ability, t, amount]
			color = Color(1.0, 0.85, 0.4) if mine else Color(1.0, 0.45, 0.4)
			_float(tgt, str(amount), Color(1.0, 0.75, 0.3), mine or at_me)
		Ev.ABILITY_MISS:
			line = "%s %s misses %s." % ["Your" if mine else s + "'s", ability, t]
		Ev.SHOT:  # Phase 17: a ranged auto-attack (ability: the bow or thrown weapon)
			line = "%s shot hits %s for %d points of damage." % ["Your" if mine else s + "'s", t, amount]
			color = Color(1.0, 1.0, 1.0) if mine else (Color(1.0, 0.45, 0.4) if at_me else Color(0.75, 0.75, 0.75))
			_float(tgt, str(amount), Color(1, 0.4, 0.35) if at_me else Color.WHITE, mine or at_me)
		Ev.SHOT_MISS:
			line = "%s shot misses %s." % ["Your" if mine else s + "'s", t]
			_float(tgt, "miss", Color(0.7, 0.7, 0.7), mine or at_me)
		Ev.TAUNT:
			line = ("You goad %s into attacking you with %s." % [t, ability]) if mine else ("%s taunts %s." % [s, t])
			color = Color(1.0, 0.7, 0.3)
		Ev.TAUNT_FAIL:
			line = "%s ignores %s %s." % [_cap(t), "your" if mine else s + "'s", ability]
		Ev.STUN:
			line = "%s is stunned!" % _cap(t)
			color = Color(1.0, 0.9, 0.5)
		Ev.STUN_FAIL:
			line = "%s shrugs off %s %s." % [_cap(t), "your" if mine else s + "'s", ability]
		Ev.HEAL:
			line = ("Your %s heals you for %d." % [ability, amount]) if mine else ("%s is healed for %d." % [s, amount])
			if not mine and src != tgt and t != "":
				line = "%s's %s heals %s for %d." % [_cap(s), ability, t, amount]  # a mob mending an ally (Phase 15)
			color = Color(0.5, 1.0, 0.5)
			_float(tgt, "+%d" % amount, Color(0.45, 1.0, 0.45), mine or at_me)
		Ev.BUFF:
			line = ("You feel the power of %s." % ability) if mine else ("%s uses %s." % [s, ability])
			if not mine and src != tgt and t != "":
				line = "%s casts %s on %s." % [_cap(s), ability, t]
			color = Color(0.6, 0.8, 1.0)
		Ev.BUFF_FADE:
			line = "Your %s fades." % ability
			color = Color(0.6, 0.8, 1.0)
		Ev.DEATH:
			if at_me:
				line = "You have been slain by %s!" % s.to_lower() if not mine else "You died."
				color = Color(1.0, 0.3, 0.3)
			elif mine:
				line = "You have slain %s!" % t
				color = Color(1.0, 0.9, 0.4)
				kills += 1
			else:
				line = "%s has been slain by %s!" % [_cap(t), s]
		Ev.EVADE:
			line = "%s evades %s attack." % [_cap(t), "your" if mine else s + "'s"]
		Ev.SPELL_HIT:
			var school: String = RESIST_NAMES[clampi(int(e["school"]), 0, 5)]
			line = "%s %s hits %s for %d points of %sdamage." % ["Your" if mine else s + "'s", ability, t, amount, (school + " ") if school != "" else ""]
			color = Color(0.85, 0.75, 1.0) if mine else (Color(1.0, 0.45, 0.4) if at_me else Color(0.75, 0.75, 0.8))
			if mine:
				spells_landed += 1
			_float(tgt, str(amount), _school_color(int(e["school"])), mine or at_me)
		Ev.RESIST:
			line = ("%s resisted your %s!" % [_cap(t), ability]) if mine else ("You resist %s's %s!" % [s, ability] if at_me else "%s resisted %s." % [_cap(t), ability])
			color = Color(0.8, 0.8, 0.6)
			if mine:
				resists += 1
			_float(tgt, "resist", Color(0.8, 0.8, 0.6), mine or at_me)
		Ev.DOT_TICK:
			line = "%s %s from %s %s." % [_cap(t), "take" if at_me else "takes", "%d damage" % amount, ("your " + ability) if mine else ability]
			color = Color(0.9, 0.7, 0.4) if mine else Color(0.75, 0.6, 0.5)
			_float(tgt, str(amount), _school_color(int(e["school"])).darkened(0.1), mine or at_me)
		Ev.HOT_TICK:
			line = ("%s %s healed for %d by %s." % [_cap(t), "are" if at_me else "is", amount, ability])
			color = Color(0.5, 1.0, 0.6)
			if at_me:
				heals_received += 1
			_float(tgt, "+%d" % amount, Color(0.45, 1.0, 0.55), mine or at_me)
		Ev.MEZ:
			line = "%s is mesmerized by %s." % [_cap(t), ability]
			color = Color(0.9, 0.7, 1.0)
		Ev.MEZ_BREAK:
			line = "%s is no longer mesmerized." % _cap(t)
		Ev.ROOT:
			line = "%s is rooted to the ground by %s." % [_cap(t), ability]
			color = Color(0.6, 0.9, 1.0)
		Ev.ROOT_BREAK:
			line = "%s breaks free." % _cap(t)
		Ev.SNARE:
			line = "%s slows to a crawl." % _cap(t)
			color = Color(0.6, 0.85, 1.0)
		Ev.SLOW:
			# Phase 19 (audit, low): "Your attacks slow down." / "A gnoll's attacks slow down." (not "YOU Your ...").
			line = "Your attacks slow down." if at_me else "%s's attacks slow down." % _cap(t)
		Ev.FEAR:
			line = "%s flees in terror!" % _cap(t)
			color = Color(1.0, 0.85, 0.5)
		Ev.DEBUFF:
			line = ("Your %s takes hold on %s." % [ability, t]) if mine else ("%s is afflicted by %s." % [_cap(t), ability])
			color = Color(0.9, 0.7, 0.5)
			if mine:
				spells_landed += 1
		Ev.DISPEL:
			line = "%s %s %d effect%s from %s." % ["Your" if mine else s + "'s", ability, amount, "" if amount == 1 else "s", t if not at_me else "you"]
			color = Color(0.85, 0.95, 1.0)
		Ev.RESURRECT:
			line = ("%s calls on the spirit within %s." % [_cap(s), t]) if ability != "" else ("%s has been resurrected!" % _cap(t))
			color = Color(1.0, 0.95, 0.6)
		Ev.TELEPORT:
			line = "%s vanish%s in a swirl of light." % [_cap(t), "" if at_me else "es"]
			color = Color(0.7, 0.8, 1.0)
		Ev.MANA_RESTORE:
			line = "%s gather%s %d mana." % [_cap(t), "" if at_me else "s", amount]
			color = Color(0.5, 0.65, 1.0)
		Ev.IMMUNE:
			line = "%s is unaffected by %s %s." % [_cap(t), "your" if mine else s + "'s", ability]
		Ev.DAMAGE_SHIELD:
			line = "%s %s burned for %d points of damage." % [_cap(t), "are" if at_me else "is", amount]
			color = Color(1.0, 0.7, 0.4) if mine else Color(0.8, 0.6, 0.5)
			_float(tgt, str(amount), Color(1.0, 0.6, 0.3), mine or at_me)
		Ev.LIFETAP:
			line = "%s %s drains %s for %d points of life." % ["Your" if mine else s + "'s", ability, t, amount]
			color = Color(0.8, 0.5, 0.9) if mine else Color(0.7, 0.55, 0.75)
			if mine:
				spells_landed += 1
			_float(tgt, str(amount), Color(0.8, 0.45, 0.9), mine or at_me)
		Ev.DRAIN_TICK:
			line = "%s %s %d life to %s %s." % [_cap(t), "lose" if at_me else "loses", amount, "your" if mine else s + "'s", ability]
			color = Color(0.75, 0.5, 0.85)
			_float(tgt, str(amount), Color(0.75, 0.45, 0.85), mine or at_me)
		Ev.CHARM:
			line = ("%s falls under your control." % _cap(t)) if mine else ("%s falls under %s's control." % [_cap(t), s])
			color = Color(0.95, 0.7, 1.0)
		Ev.CHARM_BREAK:
			line = "%s breaks free of %s control!" % [_cap(t), "your" if mine else s + "'s"]
			color = Color(1.0, 0.5, 0.5)
		Ev.FEIGN:
			line = "%s %s to the ground, still as death." % [_cap(s), "fall" if mine else "falls"]
			color = Color(0.7, 0.7, 0.75)
		Ev.FEIGN_FAIL:
			line = "%s %s to the ground, but fool%s nobody." % [_cap(s), "fall" if mine else "falls", "" if mine else "s"]
		Ev.HIDE:
			if mine:
				line = "You melt into the shadows."
		Ev.HIDE_FAIL:
			if mine:
				line = "You fail to hide."
		Ev.SUMMON:
			line = ("You call forth %s." % _name_of(tgt, false)) if mine else ("%s summons a companion." % _cap(s))
			color = Color(0.7, 0.9, 1.0)
		Ev.THREAT_DROP:
			if mine:
				line = "%s loses interest in you." % _cap(t)
				color = Color(0.7, 0.8, 0.7)
		Ev.ILLUSION:
			line = ("You take on a new shape." if at_me else "%s takes on a new shape." % _cap(t))
			color = Color(0.9, 0.8, 1.0)
		Ev.SONG_PULSE:
			pass
		Ev.PET_DEATH:
			line = "%s is destroyed." % _cap(t)
	if kind == Ev.HEAL and at_me:
		heals_received += 1
	_event_effect(kind, src, tgt, int(e["school"]), ability)
	if line != "":
		chat.add_combat(_cap(line), color)


## Combat events drive animation: swings for the attacker, flinches for whoever takes damage,
## a release gesture for instant spells (cast spells already animated through CastStart/CastEnd).
func _animate_event(kind: int, src: int, tgt: int, amount: int) -> void:
	var s: Node3D = _anchor_of(src) if src != 0 else null
	var t: Node3D = _anchor_of(tgt) if tgt != 0 else null
	match kind:
		Ev.HIT, Ev.CRIT, Ev.MISS, Ev.DODGE, Ev.PARRY, Ev.RIPOSTE:
			if s != null:
				s.call("on_attack", t, false)
				if fx != null:  # Phase 22: the weapon leaves a ribbon through the swing
					fx.weapon_trail(s, kind == Ev.CRIT)
		Ev.ABILITY_HIT, Ev.ABILITY_MISS, Ev.TAUNT, Ev.TAUNT_FAIL, Ev.SHOT, Ev.SHOT_MISS:
			if s != null:
				s.call("on_attack", t, true)
				if fx != null and kind in [Ev.ABILITY_HIT, Ev.ABILITY_MISS]:
					fx.weapon_trail(s, false)
		Ev.SPELL_HIT, Ev.RESIST, Ev.HEAL, Ev.MEZ, Ev.ROOT, Ev.SNARE, Ev.SLOW, Ev.FEAR, Ev.DEBUFF, Ev.DISPEL, Ev.IMMUNE:
			# Spells with a cast time ended a moment ago (CastEnd); anything else from this source is instant.
			if s != null and Time.get_ticks_msec() - int(_last_cast_end.get(src, -100000)) > 500:
				s.call("on_cast_start", t)
				s.call("on_cast_end", true, true)
				_note_cast_end(src)
		Ev.DEATH:
			if t != null:
				_recent_deaths.append({"pos": t.global_position, "ms": Time.get_ticks_msec()})
	if t != null and amount > 0 and kind in [Ev.HIT, Ev.CRIT, Ev.ABILITY_HIT, Ev.SPELL_HIT, Ev.SHOT]:
		t.call("on_hit")


## The combat event's effect (effects.json "events"; a song pulses on its singer).
const FX_EVENTS: Dictionary = {
	Ev.SPELL_HIT: "spell_hit", Ev.ABILITY_HIT: "ability_hit", Ev.DOT_TICK: "dot_tick", Ev.DEBUFF: "debuff", Ev.RESIST: "resist",
	Ev.HEAL: "heal", Ev.HOT_TICK: "hot_tick", Ev.BUFF: "buff", Ev.MANA_RESTORE: "mana_restore", Ev.LIFETAP: "lifetap",
	Ev.DRAIN_TICK: "drain_tick", Ev.MEZ: "mez", Ev.ROOT: "root", Ev.SNARE: "snare", Ev.SLOW: "slow", Ev.FEAR: "fear",
	Ev.CHARM: "charm", Ev.STUN: "stun", Ev.RESURRECT: "resurrect", Ev.TELEPORT: "teleport", Ev.SUMMON: "summon",
	Ev.ILLUSION: "illusion", Ev.SONG_PULSE: "song_pulse", Ev.DISPEL: "dispel",
}


func _event_effect(kind: int, src: int, tgt: int, school: int, ability: String) -> void:
	var ev: String = str(FX_EVENTS.get(kind, ""))
	if kind == Ev.EVADE and fx != null and src != 0 and tgt != 0:  # an evading centre target still centres the ring
		fx.area_ring(_anchor_of(src), _anchor_of(tgt), school, ability)
	if ev == "" or fx == null:
		return
	var s: Node3D = _anchor_of(src) if src != 0 else null
	var t: Node3D = _anchor_of(tgt) if tgt != 0 else null
	if kind == Ev.SONG_PULSE:
		t = s
	fx.play_event(ev, s, t, school, ability)


## Remember when `caster` last finished a cast, forgetting entries older than the 500 ms window so
## the table never grows with casters that have since left.
func _note_cast_end(caster: int) -> void:
	var now: int = Time.get_ticks_msec()
	for k: Variant in _last_cast_end.keys():
		if now - int(_last_cast_end[k]) > 500:
			_last_cast_end.erase(k)
	_last_cast_end[caster] = now


## True (and forgotten) if something died near `pos` in the last two seconds: its corpse should
## play the death animation instead of appearing already dead.
func _consume_recent_death(pos: Vector3) -> bool:
	var now: int = Time.get_ticks_msec()
	var found: bool = false
	var keep: Array[Dictionary] = []
	for d: Dictionary in _recent_deaths:
		if now - int(d["ms"]) > 2000:
			continue
		if not found and (d["pos"] as Vector3).distance_to(pos) < 2.0:
			found = true
			continue
		keep.append(d)
	_recent_deaths = keep
	return found


func _school_color(school: int) -> Color:
	return GemSlot.SCHOOL_COLORS[clampi(school, 0, GemSlot.SCHOOL_COLORS.size() - 1)]


func _anchor_of(eid: int) -> Node3D:
	return local_player if eid == my_id else (remotes.get(eid) as Node3D)


## Floating combat text above an entity, only for hits that involve us.
func _float(eid: int, text: String, color: Color, involves_me: bool) -> void:
	if not involves_me:
		return
	var anchor: Node3D = local_player if eid == my_id else (remotes.get(eid) as Node3D)
	if anchor == null:
		return
	var label: Label3D = Label3D.new()
	label.text = text
	label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	label.no_depth_test = true
	label.font_size = 56
	label.outline_size = 12
	label.modulate = color
	label.position = anchor.global_position + Vector3(randf_range(-0.4, 0.4), 2.6, 0.0)
	add_child(label)
	var tw: Tween = create_tween()
	tw.set_parallel(true)
	tw.tween_property(label, "position:y", label.position.y + 1.6, 1.1)
	tw.tween_property(label, "modulate:a", 0.0, 1.1).set_delay(0.3)
	tw.chain().tween_callback(label.queue_free)


# ------------------------------------------------------------------------------ queries for the autotest

## Nearest entity of `kind` that passes `accept` (a Callable taking the RemoteEntity), or 0.
func nearest(kind: int, accept: Callable, max_distance: float = 80.0) -> int:
	var best: int = 0
	var best_d: float = max_distance
	for r: RemoteEntity in remotes.values():
		if r.kind != kind or not accept.call(r):
			continue
		if kind == RemoteEntity.KIND_MOB and not r.is_prey():  # pets and townsfolk are never prey
			continue
		var d: float = r.position.distance_to(local_player.position)
		if d < best_d:
			best_d = d
			best = r.entity_id
	return best


# ------------------------------------------------------------------------------ construction

func _build_hud() -> void:
	fx = Effects.new()
	fx.name = "Effects"
	fx.add_to_group("fx")
	add_child(fx)
	var layer: CanvasLayer = CanvasLayer.new()
	add_child(layer)
	var root: Control = Control.new()
	root.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	root.mouse_filter = Control.MOUSE_FILTER_IGNORE
	layer.add_child(root)
	bubbles = SpeechBubbles.new()  # first, so every window draws over them
	bubbles.name = "SpeechBubbles"
	root.add_child(bubbles)

	_hud_label = Label.new()
	_hud_label.position = Vector2(12, 6)
	_hud_label.add_theme_color_override("font_outline_color", Color.BLACK)
	_hud_label.add_theme_constant_override("outline_size", 6)
	_hud_label.add_theme_font_size_override("font_size", 13)
	root.add_child(_hud_label)

	var help: Label = Label.new()
	# Short enough for a 1280-wide window (the full list is under Settings, Keys).
	help.text = "WASD move  Q/E strafe  Right-drag look  Tab target  F2-F6 group  R attack  1-0 hotbar  K abilities  J skills  B book  I pack  L loot  T talk  C con  X sit  P group  N board  Y raid  G guild  O friends  Enter chat  Esc menu"
	help.set_anchors_and_offsets_preset(Control.PRESET_BOTTOM_RIGHT)
	help.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT
	help.grow_horizontal = Control.GROW_DIRECTION_BEGIN
	help.grow_vertical = Control.GROW_DIRECTION_BEGIN
	help.offset_right = -12
	help.offset_bottom = -4
	help.add_theme_font_size_override("font_size", 12)
	help.add_theme_color_override("font_outline_color", Color.BLACK)
	help.add_theme_constant_override("outline_size", 6)
	root.add_child(help)

	cues = ScreenCues.new()
	cues.name = "ScreenCues"
	root.add_child(cues)  # under the HUD's windows and bars
	strike_alert = StrikeAlert.new()
	root.add_child(strike_alert)
	stage_banner = StageBanner.new()
	root.add_child(stage_banner)
	hud = Hud.new()
	root.add_child(hud)
	hud.slot_used.connect(use_slot)
	hud.ability_used.connect(use_ability)
	hud.loot_requested.connect(loot_target)
	hud.loot_take.connect(loot_take)
	hud.items.connect("loot_give", loot_give)
	hud.loot_close.connect(loot_close)
	hud.respawn_requested.connect(respawn)
	hud.trainer_requested.connect(interact)  # the Talk button does what T does, by the NPC's role
	hud.scribe_requested.connect(scribe)
	hud.spells.connect("cast_gem", cast_gem)
	hud.spells.connect("memorize", memorize)
	hud.spells.connect("forget", forget)
	hud.spells.connect("trainer_buy", trainer_buy)
	hud.spells.connect("rez_answer", rez_answer)
	hud.class_ui.connect("pet_command", send_pet_command)
	hud.class_ui.connect("hotbar_command", run_hotbar_command)
	hud.barber.connect("restyle_chosen", restyle)
	hud.halls.connect("acted", hall_act)
	hud.homes.connect("acted", home_act)
	hud.homes.connect("furnish", furnish)
	hud.homes.connect("chest_shut", func() -> void: open_chest(0))
	hud.items.connect("chest_move", chest_move)
	hud.barber.set("self_source", _in_the_chair)
	hud.companions.connect("hire_chosen", hire_companion)
	hud.companions.connect("ordered", order_companions)
	hud.companions.connect("gift_chosen", give_keepsake)  # Phase 63
	hud.companions.connect("offers_stale", func(npc_id: int) -> void: Net.send(Proto.encode_recruiter_open({"npc_id": npc_id})))
	hud.companions.set("keepsakes_source", Callable(hud.items, "keepsakes"))
	hud.world_ui.connect("deeds_wanted", ask_deeds)
	hud.companions.connect("target_requested", set_target)
	hud.world_ui.connect("travel_chosen", travel_choose)
	hud.world_ui.connect("dialog_chosen", dialog_choose)
	hud.world_ui.connect("quest_abandoned", quest_abandon)
	hud.world_ui.connect("tracking_changed", func() -> void: guide_light.point_at(hud.world_ui.call("guided_goal") as Dictionary))
	hud.world_ui.connect("quest_shared", quest_share)
	hud.world_ui.connect("title_chosen", choose_title)
	hud.world_ui.set("hidden_quests", Session.hidden_quests)
	hud.world_ui.set("where_source", func() -> Vector3: return local_player.position)
	hud.world_ui.set("grouped", func() -> bool: return (group_state.get("members", []) as Array).size() > 1)
	hud.world_ui.set("level_source", func() -> int: return my_level)
	hud.world_ui.call("set_map_source", map_snapshot, str(info["zone_id"]))
	hud.events.set("out_of_the_way", str(info.get("delve", "")) != "")  # Phase 68: (before the floor's first word)
	hud.events.connect("go_requested", func(id: String) -> void: Net.send(Proto.encode_event_go({"id": id})))
	hud.events.connect("announced", func(over: String, title: String) -> void:
		UI.sound("invite")
		stage_banner.announce(over, title))
	hud.delves.connect("depth_wanted", func(npc_id: int, depth: int) -> void: Net.send(Proto.encode_delve_open({"npc_id": npc_id, "depth": depth})))
	hud.delves.connect("way_chosen", func(npc_id: int, depth: int, way: int) -> void: Net.send(Proto.encode_delve_begin({"npc_id": npc_id, "depth": depth, "way": way})))
	hud.delves.connect("acted", func(act: int) -> void: Net.send(Proto.encode_delve_act({"act": act, "run": int(hud.delves.call("run_of", act)), "item": ""})))
	hud.delves.connect("taken", func(item: String) -> void: Net.send(Proto.encode_delve_act({"act": 4, "run": 0, "item": item})))
	hud.delves.set("worn_source", hud.world_ui.get("worn_source"))
	hud.delves.connect("trades_wanted", func(npc_id: int) -> void:
		hud.delves.call("close_windows")
		Net.send(Proto.encode_npc_talk({"npc_id": npc_id})))
	hud.delves.connect("announced", func(over: String, title: String) -> void:
		UI.sound("invite")
		stage_banner.announce(over, title))
	hud.board.set("level_source", func() -> int: return my_level)
	hud.board.set("group_source", func() -> Dictionary: return group_state)
	hud.board.connect("opened", func(on: bool) -> void: Net.send(Proto.encode_board_open({"open": on})))
	hud.board.connect("posted", func(notice: Dictionary) -> void: Net.send(Proto.encode_board_post(notice)))
	hud.board.connect("taken_down", func() -> void: Net.send(Proto.encode_board_take_down({})))
	hud.board.connect("joined", func(id: int, rev: int, ask: bool, group_id: int) -> void: Net.send(Proto.encode_board_join({"notice_id": id, "rev": rev, "ask": ask, "group_id": group_id})))
	hud.board.connect("answered", func(ask_id: int, accept: bool) -> void:
		answer_ask(ask_id, accept)
		hud.social.call("close_ask", ask_id))
	hud.social.connect("ask_answered", answer_ask)
	hud.board.connect("command", send_command)
	hud.board.connect("tell_requested", func(who: String) -> void: chat.focus_input("/tell %s " % who))
	hud.social.connect("command", send_command)
	hud.social.connect("target_requested", set_target)
	hud.social.connect("tell_requested", func(who: String) -> void: chat.focus_input("/tell %s " % who))
	var it: Control = hud.items
	it.connect("move_item", move_item)
	it.connect("destroy_item", destroy_item)
	it.connect("use_item", use_item)
	it.connect("show_helmet", func(on: bool) -> void: Net.send(Proto.encode_helmet_show({"show": on})))
	it.connect("vendor_buy", vendor_buy)
	it.connect("vendor_sell", vendor_sell)
	it.connect("bank_coin", bank_coin)
	it.connect("guild_bank_look", guild_bank_look)
	it.connect("guild_bank_move", guild_bank_move)
	it.connect("guild_bank_coin", guild_bank_coin)
	it.connect("guild_bank_room", guild_bank_room)
	it.connect("guild_bank_limit", guild_bank_limit)
	it.connect("trade_respond", trade_respond)
	it.connect("trade_set_item", trade_set_item)
	it.connect("trade_set_coin", trade_set_coin)
	it.connect("trade_accept", trade_accept)
	it.connect("trade_cancel", trade_cancel)
	it.connect("auction_search", auction_search)
	it.connect("auction_post", auction_post)
	it.connect("auction_buy", auction_buy)
	it.connect("auction_cancel", auction_cancel)
	it.connect("roll_choice", roll_choice)
	hud.crafts.connect("combine", craft_combine)
	hud.crafts.connect("working", func(on: bool) -> void: local_player.set_working(on))

	chat = ChatWindow.new()
	chat.anchor_left = 0.0
	chat.anchor_right = 0.0
	chat.anchor_top = 1.0
	chat.anchor_bottom = 1.0
	chat.offset_left = 12
	chat.offset_right = 392
	chat.offset_top = -262
	chat.offset_bottom = -22
	root.add_child(chat)
	chat.command.connect(_on_command)
	hud.notice.connect(chat.add_system)
	hud.world_ui.set("chat_rect", Callable(chat, "get_global_rect"))  # Phase 59

	tips = TipsUi.new()  # over the HUD's windows: a tip is about what they show
	tips.waiting = Session.tips_waiting
	tips.level_source = func() -> int: return my_level
	tips.busy_source = func() -> bool: return (int(stats.get("flags", 0)) & (FLAG_IN_COMBAT | FLAG_DEAD)) != 0
	root.add_child(tips)

	_menu = PanelContainer.new()
	_menu.visible = false
	_menu.set_anchors_preset(Control.PRESET_CENTER)
	_menu.grow_horizontal = Control.GROW_DIRECTION_BOTH
	_menu.grow_vertical = Control.GROW_DIRECTION_BOTH
	root.add_child(_menu)
	var box: VBoxContainer = VBoxContainer.new()
	box.custom_minimum_size = Vector2(280, 0)
	box.add_theme_constant_override("separation", 8)
	_menu.add_child(box)
	UI.title(box, "Menu", 22)
	UI.button(box, "Resume", func() -> void: _menu.visible = false)
	UI.button(box, "Settings", _open_settings)
	UI.button(box, "Credits", _open_credits)
	UI.button(box, "Camp (character select)", func() -> void: Session.logout())
	UI.button(box, "Log out", func() -> void: Session.quit_session("Logged out."))
	UI.button(box, "Exit game", _exit_game)


func _open_settings() -> void:
	_menu.visible = false
	UI.sound("ui_open")
	if _settings == null:
		_settings = SettingsWindow.new()
		_settings.name = "Settings"
		_menu.get_parent().add_child(_settings)
	_settings.visible = true


## Whether a full-screen window (Settings, Credits) is open over the world: no walking or hotkeys then.
## A text field has the keyboard: the chat line or the station window's recipe search.
func _typing() -> bool:
	# Phase 18: any text field with the focus (bank and trade coin, auction search, guild message,
	# friend names, craft counts), not only the chat line and the recipe search.
	var focus: Control = get_viewport().gui_get_focus_owner()
	if focus is LineEdit or focus is TextEdit:
		return true
	return chat.is_typing() or bool(hud.crafts.call("is_typing"))


## Phase 68: what a recruiter, a warden or a crafting station has open goes when somebody else answers.
func _close_offers() -> void:
	hud.crafts.call("close_windows")
	hud.companions.call("close_windows")
	hud.delves.call("close_windows")
	hud.barber.call("close_windows")
	hud.halls.call("close_windows")
	hud.homes.call("close_npc_window")


## Opening a station closes every other NPC window: the vendor, bank and auction (items), the trainer,
## the travel list and a conversation.
func _close_other_npc_windows() -> void:
	hud.items.call("close_npc_windows")
	hud.spells.call("close_trainer")
	hud.world_ui.call("close_travel")
	hud.world_ui.call("close_dialog")
	hud.companions.call("close_windows")
	hud.delves.call("close_windows")
	hud.barber.call("close_windows")
	hud.halls.call("close_windows")
	hud.homes.call("close_npc_window")


func _overlay_open() -> bool:
	return (_settings != null and _settings.visible) or (_credits != null and _credits.visible)


func _open_credits() -> void:
	_menu.visible = false
	UI.sound("ui_open")
	if _credits == null:
		_credits = CreditsWindow.new()
		_credits.name = "Credits"
		_menu.get_parent().add_child(_credits)
	_credits.visible = true


func _exit_game() -> void:
	Session.quit_session("")
	get_tree().quit()
