## Command-line driven end-to-end test of the real client UI flow. Enabled with:
##   EmberfallClient.exe -- --autotest --server HOST:PORT --user U --pass P --char Name
##        [--race R --class C --city C] [--walk SECONDS] [--say TEXT] [--expect-peers N]
##        [--screenshot PATH] [--result PATH] [--timeout SECONDS] [--linger SECONDS]
##        [--reset-pins] [--expect-error TEXT]
##        [--fight N] [--camp X,Z] [--die-at X,Z] [--death-screenshot PATH] [--show-windows]
##        [--caster N] [--pet N] [--bard N] [--gender 0|1] [--look N] [--expect-peer-look N] [--expect-anims a,b,c] [--expect-models] [--preview-screenshot PATH]
##        [--expect-voices]
## --fight N: target, chase, and kill N level-appropriate mobs near --camp (auto-attack plus
## hotbar slot 2), looting every corpse. --die-at: then walk there, pick a fight far above our
## level, die, press Respawn, walk back to the corpse, and loot it.
## --caster N (Cleric or Wizard): find the class trainer, buy the level-1 scroll we lack, scribe
## it, buff ourselves, memorize the new spell, then kill and loot N mobs with spells (healing
## ourselves when hurt), standing still while casting.
## --pet N (a pet class, e.g. Magician): summon the pet (gem 1), then kill N mobs by sending the pet in
## and casting gem 2. --bard N: kill N mobs in melee while singing the gem-2 song at them.
## Certificate pins go to user://autotest_known_servers.cfg (--reset-pins clears it first).
## With --expect-error the run passes only if login fails with a message containing TEXT.
## --expect-voices (Phase 28): a --fight run fails unless some mob we fought spoke (use it at a camp of
## voiced mobs: people such as bandits are silent).
## --expect-anims: the run fails unless every listed animation state (idle, run, attack1, cast,
## death, ...) was played by some character. --expect-models: the run fails if our own character
## or every mob fell back to a placeholder. --preview-screenshot: capture the create screen's model preview.
## --camera-distance M: hold the follow camera at M metres (closer screenshots).
## --window WxH: resize the window first (the UI scales with it; test 1080p, 1440p and 4K).
## --quality low|medium|high: graphics quality; the result reports frame rates ("fps"). --no-vsync uncaps them.
## --items: the item economy (kit, vendor buy/equip/sell, food, bank, auction board); see _items_run.
## --zone-walk: Phase 6 zone travel: from Emberhold out of the east gate into the Emberglade, into the
## Rattlebone Warren's cave mouth, and back out of the warren's exit; fails on a layout mismatch.
## --quest: Phase 6 quests through the real UI: walk to Captain Brack in Emberhold, talk (T), take his
## first quest from the dialogue window, see it in the journal and tracker, open the map, abandon it.
## --craft: Phase 13 tradeskills through the real UI: buy a sack of flour from the city's supplier (a new
## character's coin covers one; the starting kit has water), walk to the oven, open it (T), choose bread dough and
## combine; passes when the result comes back.
## --barber: Phase 75: walk to the city's barber, open their window (T), choose another hair and another colour of eyes and
## have it done; passes when we look so. The character needs a free visit or the coin.
## --hall: Phase 77, for a game master's account: found a guild, have a crest sewn at Emberhold's hall-steward, go into the
## lodge, look at each better hall as it is had, the guild's bank in it, and walk out by the door. With --screenshot PATH the
## window, the halls and the crest on our cloak are saved (PATH_steward.png, PATH_lodge.png, ...).
## --lessons: Phase 79: a GM wizard of level 3 takes a lesson from the trainer in Emberhold, buys and learns the scroll it asks
## for, does what it says in the fields, and is told well done.
## --first-steps: Phase 78: a new character through the first steps of their city, led by the guide card alone: the drill yard,
## the gate, a first fight and its spoils; then it skips the rest and is told what to do next. With --screenshot PATH each step and each tip is saved.
## --walkers: Phase 46 through the real UI: find the city's hawker on their rounds, talk (T) and see the tray in the
## merchant window; then the porter, and see their errand in the dialogue window. With --screenshot PATH each window is
## also saved (PATH_hawker.png, PATH_porter.png). At night both are indoors: the run says so and passes.
## Phase 47: the hawker must hold their tray (PATH_tray.png shows them with it), and the run then follows the porter
## until they set off with a load (PATH_load.png). They stand 45 seconds after a talk and may then go empty-handed: the run
## gives that under two minutes, and its `load` then says "none seen" (not a failure).
## Phase 48: `laid` says which loads townsfolk have set down in the city just then. With --screenshot the run waits for one
## (under two minutes) and walks up to it (PATH_laid.png).
## --camp-watch ZONE,X,Z[,HOUR]: Phase 48, for a game master's account: go to the camp whose fire is at X,Z (it is 10 in the
## morning there unless HOUR says otherwise), stand off from it, and watch what its people do with what lies by the fire until each of
## feeding it, working at something and sitting on something has been seen or the time is up. With --screenshot PATH each
## is saved as it is first seen (PATH_feed.png, PATH_high.png, PATH_work.png, PATH_sit.png). Its `camp_uses` lists them.
## --rail ZONE,X,Z: Phase 50, for a game master's account: go to X,Z on the road before the pen of mounts for sale, target the
## nearest of them and interact (T) as a player would; it passes once the stablemaster's goods are open, the mount's own among
## them. With --screenshot PATH it saves PATH_window.png, and PATH_rail.png with the window closed. Its `rail` has the names.
## --tray-buy ZONE,X,Z: Phase 51, for a game master's account: go to X,Z in a city at 10 in the morning, find its hawker and
## keep near them until a townsperson has bought something at the tray and holds it; it passes then. With --screenshot PATH
## it saves PATH_bought.png as the buyer stands at the tray with it. Its `tray_buy` has the buyer, the ware and the hawker.
## --town-talk ZONE,X,Z: Phase 52, for a game master's account: go to X,Z in a city at 10 in the morning and watch its
## townsfolk until two stop for a word: standing face to face, each saying a line over its head, and the one speaking
## gesturing as it does (we go and stand near them when two stop together). It passes then; with --screenshot PATH it
## saves PATH_talking.png. Its `town_talk` has the two names and the lines heard.
## --town-news ZONE,X,Z: Phase 53, for a game master's account: go to X,Z in a city at 10 in the morning, stand by the
## nearest townsperson and summon a road brigand there. The townsperson runs indoors from the fight, and the watch puts the
## brigand down; once it is back out, we hail it until it tells of the brigand. It passes then; with --screenshot PATH it
## saves PATH_news.png. Its `town_news` has the townsperson's name and what it said.
## --stable ZONE,X,Z: Phase 54, for a game master's account: go to X,Z in a city at 10 in the morning (by the stablemaster's
## pen) and watch its groom until we have seen it pour a bucket into a trough and brush a mount (each by a mount at the
## rail), at its work with the thing in its hand. It passes then; with --screenshot PATH it saves PATH_pour.png and PATH_brush.png. Its
## `stable` has the groom's name and the tasks seen.
## --supper ZONE,X,Z: Phase 55, for a game master's account: go to the camp whose fire is at X,Z at 4 in the afternoon, stand
## off from it and wait until something its people eat lies by the fire (game, fish or a sack), then make it 9 at night and
## watch: it passes once we have seen supper cooking over the fire and one of them eating it at its seat. With --screenshot
## PATH it saves PATH_cook.png and PATH_eat.png. Its `supper` has what cooked and who was seen eating what.
## --breakfast: Phase 57, with --supper: stay on until what supper left is put by the fire, make it 6 in the morning, and pass
## once we have seen that warmed over the fire and eaten too (PATH_kept.png, PATH_warm.png, PATH_morning.png; `breakfast`).
## --trades ZONE,X,Z: Phase 58, for a game master's account: go to X,Z in a city at 10 in the morning (between its smithy
## and its wash place) and watch until we have seen its smith at work with the hammer and with the tongs, and its washer
## scrubbing at the board and hanging the washing out (going to stand 4 m off whichever we wait on, toward X,Z). It passes then; with --screenshot PATH it saves PATH_hammer.png,
## PATH_tongs.png, PATH_scrub.png and PATH_hang.png. Its `trades` has who was seen at what.
## --morning ZONE,X,Z: Phase 58, for a game master's account: go to the camp whose fire is at X,Z at 2 in the morning and
## watch: one up by the fire (the watch) sits down and nods off, and wakes with a start; then make it 6 and see one get
## up and stretch. It passes then; with --screenshot PATH it saves PATH_nod.png and PATH_stretch.png. Its `morning` has them.
## --ride-still true: Phase 58, for a game master's account: get a mount, ride it, and stand still; it passes once our mount
## has looked about and shaken itself (PATH_look.png, PATH_shake.png; `ride_still`).
## --bounty ZONE,CLERK,BOARD: Phase 59, for a game master's account: go to the outpost in ZONE, see the board of CLERK (part of
## their name), take a bounty, then trade BOARD's seals for a reward of our choosing (PATH_board.png, PATH_choice.png; `bounty`).
## Without --timeout, --morning has 300 s and --trades and --ride-still 120 s, and --event 200 s, not 60.
## --social lead|join --partner NAME [--guild NAME]: Phase 7 groups, guilds and chat between two clients run
## together (see _social_run).
## --raid NAME --partner NAME: Phase 14. Group with --partner, then invite the leader of another group (NAME) to
## a raid; open the raid window, speak on the raid channel and see the raid of four (see _raid_run). The
## others can be bots (emberfall-bot --accept-invites, the other group's leader with --commands "S:invite X").
## --polish DIR: Phase 8: before logging in, wait for the login screen's server status (players online,
## message of the day), open the settings window and check the key bindings, screenshot both into DIR;
## then note the loading screen, the window title and the sounds played on the way into the world.
## Registers (or logs in), creates the character if needed, enters the world, walks in a
## circle, optionally chats and screenshots, writes a JSON result, camps, and quits.
extends Node

const RailManners := preload("res://scripts/world/rail_manners.gd")
const CharacterVisual := preload("res://scripts/world/character_visual.gd")
const SpeechBubbles := preload("res://scripts/ui/speech_bubbles.gd")
const RemoteEntity := preload("res://scripts/world/remote_entity.gd")
const HeadMesh := preload("res://scripts/world/head_mesh.gd")
const Crest := preload("res://scripts/ui/crest.gd")

var opts: Dictionary = {}
var _state: String = "start"
var _state_time: float = 0.0
var _total_time: float = 0.0
var _tried_login: bool = false
var _result: Dictionary = {"ok": false, "log": []}
var _said: bool = false
var _bubble_seen: bool = false  # Phase 38: our own line was seen over our own head (checked while it was up)
var _done: bool = false
var _world_start_ms: int = 0
var _frame_ms: PackedFloat32Array = PackedFloat32Array()
var _longest_ms: float = 0.0  # of any frame since the start, to tell a client that hung from a network that failed
var _frame_last_us: int = 0  # the previous frame, by the monotonic clock
var _create_submitted: bool = false
var _phase: String = ""
var _target: int = 0
var _fought: Dictionary = {}  # Phase 28: every mob we targeted (id -> true), for --expect-voices
var _loot_corpse: int = 0
var _loot_step: int = 0
var _loot_t: float = 0.0
var _looted_before: int = 0
var _next_kick: float = 0.0
var _next_attack: float = 0.0
var _died_with: int = 0
var _respawn_clicked: bool = false
var _recovered: bool = false
var _kills_needed: int = 0
var _looted_kills: int = 0
# Caster run (--caster N).
var _caster_step_name: String = ""
var _step_t: float = 0.0
var _npcs_tried: Array[int] = []
var _new_spell: String = ""
var _book_before: int = 0
var _max_target_effects: int = 0
var _next_cast: float = 0.0
var _bought_item: String = ""
var _loot_wanted_at: float = -1.0
# Pet and Bard runs (--pet N, --bard N) reuse the caster fight with these modes.
var _mode: String = "caster"
var _next_pet: float = 0.0


func _ready() -> void:
	opts = _parse_args(OS.get_cmdline_user_args())
	Net.disconnected.connect(func(reason: String) -> void: _log("autotest: at %.0f s the connection was lost: %s (longest frame %.1f s)" % [_total_time, reason, _longest_ms / 1000.0]))
	# --no-vsync: uncapped frame rate, for measuring.
	if str(opts.get("no-vsync", "")) == "true" and DisplayServer.get_name() != "headless":
		DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_DISABLED)
	# --quality low|medium|high: the graphics quality to play (and measure frame rates) at.
	if Settings.QUALITIES.has(str(opts.get("quality", ""))):
		Settings.quality = str(opts["quality"])
		Settings.apply_quality()
		_log("autotest: graphics quality %s" % Settings.quality)
	# Phase 38: the run checks its own speech bubble, whatever this machine's saved settings say. A run-only
	# override: the polish pass closes the settings window, which saves, and must not save this.
	Settings.bubbles_forced = true
	# Phase 78: nothing of the run is written to the player's options; tips stay out of its way, but where they are wanted.
	Settings.run_only = true
	Settings.tips = str(opts["first-steps"]) == "true"
	Settings.tips_seen = {}
	Settings.suggestions = true
	# --window WxH: test the UI at another size (it scales with the window: 1080p, 1440p, 4K).
	var wsize: PackedStringArray = str(opts.get("window", "")).split("x")
	if wsize.size() == 2 and wsize[0].is_valid_int() and wsize[1].is_valid_int():
		get_window().mode = Window.MODE_WINDOWED
		get_window().size = Vector2i(int(wsize[0]), int(wsize[1]))
		_log("autotest: window %s (shown %s)" % [str(opts["window"]), str(get_window().size)])
	Session.known_servers_path = "user://autotest_known_servers.cfg"
	if str(opts["reset-pins"]) == "true":
		DirAccess.remove_absolute(ProjectSettings.globalize_path(Session.known_servers_path))
	Session.status_changed.connect(_on_status)
	Session.auth_succeeded.connect(func() -> void: _goto("char_select"))
	# Phase 10: the AuthResult that just arrived came sealed with the TLS session key.
	Session.auth_succeeded.connect(func() -> void: _result["encrypted"] = Net.is_encrypted())
	# Phase 28: what the menus play (the login theme) as the world starts loading, before its own music.
	Session.world_loading.connect(func(_z: String) -> void:
		if not _result.has("menu_music"):
			_result["menu_music"] = str(Audio.channel_event["music"]))
	Session.entered_world.connect(func(_i: Dictionary) -> void: _goto("in_world"))
	Session.returned_to_select.connect(func() -> void: _goto("camped"))
	Session.char_create_finished.connect(_on_created)
	Session.trust_requested.connect(_on_trust_requested)
	_log("autotest: server=%s user=%s char=%s" % [opts["server"], opts["user"], opts["char"]])
	_goto("login")


func _parse_args(args: PackedStringArray) -> Dictionary:
	var o: Dictionary = {
		"server": "127.0.0.1:7777", "user": "tester", "pass": "testpassword", "char": "Tester",
		"race": "highlander", "class": "warrior", "city": "emberhold", "walk": "8", "say": "",
		"expect-peers": "0", "screenshot": "", "result": "", "timeout": "60", "linger": "0",
		"reset-pins": "false", "expect-error": "", "fight": "0", "camp": "50,0", "die-at": "",
		"death-screenshot": "", "show-windows": "false", "caster": "0", "pet": "0", "bard": "0", "gender": "0", "look": "", "expect-peer-look": "", "expect-anims": "",
		"expect-models": "false", "expect-voices": "false", "breakfast": "false", "preview-screenshot": "", "camera-distance": "", "items": "false", "zone-walk": "false", "quest": "false", "craft": "false", "barber": "false", "hall": "false", "home": "false", "first-steps": "false", "lessons": "false", "walkers": "false", "camp-watch": "", "rail": "", "tray-buy": "", "town-talk": "", "town-news": "", "stable": "", "supper": "", "trades": "", "morning": "", "ride-still": "false", "bounty": "", "event": "", "delve": "", "strike": "", "fight-stages": "", "companions": "", "friend": "",
		"social": "", "board": "", "partner": "", "guild": "", "polish": "", "window": "", "quality": "", "raid": "",
	}
	var i: int = 0
	while i < args.size():
		var a: String = args[i]
		if a.begins_with("--") and a != "--autotest":
			var key: String = a.substr(2)
			if i + 1 < args.size() and not args[i + 1].begins_with("--"):
				o[key] = args[i + 1]
				i += 1
			else:
				o[key] = "true"
		i += 1
	# Phase 58: runs that wait on the clock get longer by default than the usual 60 s (a camp's first nod comes 90 s and
	# more into the night; a still mount shakes itself 14 to 30 s apart). An explicit --timeout stands.
	if not args.has("--timeout"):
		if str(o["morning"]) != "" or str(o["companions"]) != "" or str(o["friend"]) != "":
			o["timeout"] = "300"
		elif str(o["trades"]) != "" or str(o["ride-still"]) == "true":
			o["timeout"] = "120"
		elif str(o["event"]) != "" or str(o["delve"]) != "" or str(o["hall"]) == "true" or str(o["home"]) == "true":
			o["timeout"] = "200"
	return o


func _log(line: String) -> void:
	print(line)
	var lines: Array = _result["log"]
	lines.append(line)


func _goto(state: String) -> void:
	_state = state
	_state_time = 0.0
	_log("autotest: -> " + state)
	match state:
		"login":
			if str(opts["polish"]) != "" and not _polish_done:
				_goto("polish")
				return
			_screen().call("autotest_login", str(opts["server"]), str(opts["user"]), str(opts["pass"]), true)
		"polish":
			_screen().call("check_server")
		"in_world":
			_world_start_ms = Time.get_ticks_msec()
			var world: Node = _screen()
			if str(opts["show-windows"]) == "true":
				var hud: Node = world.get("hud")
				# Casters see their spellbook; everyone else their abilities.
				if int(opts["caster"]) > 0:
					(hud.get("spells") as Node).call("toggle_spellbook")
				else:
					hud.call("toggle_abilities")
				hud.call("toggle_inventory")
			_kills_needed = int(opts["fight"])
			if str(opts["social"]) != "":
				_phase = "social"
				_items_goto("settle")
				_log("autotest: social run (%s) with %s" % [opts["social"], opts["partner"]])
				return
			if str(opts["board"]) != "":
				_phase = "board"
				_items_goto("settle")
				_log("autotest: group board run (%s) with %s" % [opts["board"], opts["partner"]])
				return
			if str(opts["raid"]) != "":
				_phase = "raid"
				_items_goto("settle")
				_log("autotest: raid run: group with %s, raid with %s's group" % [opts["partner"], opts["raid"]])
				return
			if str(opts["quest"]) == "true":
				_phase = "quest"
				_items_goto("settle")
				_log("autotest: quest run: talk, accept, journal, map, abandon")
				return
			if str(opts["walkers"]) == "true":
				_phase = "walkers"
				_items_goto("settle")
				_log("autotest: walkers run: the hawker's tray, the porter's errand")
				return
			if str(opts["camp-watch"]) != "":
				_phase = "camp"
				_items_goto("settle")
				return
			if str(opts["rail"]) != "":
				_phase = "rail"
				_items_goto("settle")
				return
			if str(opts["tray-buy"]) != "":
				_phase = "tray_buy"
				_items_goto("settle")
				return
			if str(opts["town-talk"]) != "":
				_phase = "town_talk"
				_items_goto("settle")
				return
			if str(opts["town-news"]) != "":
				_phase = "town_news"
				_items_goto("settle")
				return
			if str(opts["stable"]) != "":
				_phase = "stable"
				_items_goto("settle")
				return
			if str(opts["supper"]) != "":
				_phase = "supper"
				_items_goto("settle")
				return
			if str(opts["trades"]) != "":  # Phase 58
				_phase = "trades"
				_items_goto("settle")
				return
			if str(opts["morning"]) != "":
				_phase = "morning"
				_items_goto("settle")
				return
			if str(opts["event"]) != "":  # Phase 65
				_phase = "event"
				if _items_step != "ride":  # (where the way there took us)
					_items_goto("settle")
				_log("autotest: world event run: " + str(opts["event"]))
				return
			if str(opts["delve"]) != "":  # Phase 66
				_phase = "delve"
				if not _items_step in ["down", "second", "out", "dark", "wards", "ward", "elder", "elder_door", "end"]:  # (where one of its stairs took us)
					_items_goto("settle")
				else:
					_items_t = _state_time  # (the clock starts anew in each world)
				_log("autotest: delve run, level " + str(opts["delve"]))
				return
			if str(opts["lessons"]) == "true":  # Phase 79
				_phase = "lessons"
				if not _items_step in ["field", "home"]:  # (the fields are another world)
					_items_goto("settle")
				else:
					_items_t = _state_time
					_next_key = _state_time + 1.5  # (the clock starts anew in each world)
				return
			if str(opts["first-steps"]) == "true":  # Phase 78
				_phase = "first_steps"
				_items_t = _state_time
				_next_key = 1.0
				return
			if str(opts["hall"]) == "true":  # Phase 77
				_phase = "hall"
				if not _items_step in ["lodge", "great_hall", "keep", "outside"]:  # (where its doors, or a better hall, took us)
					_items_goto("settle")
				else:
					_items_t = _state_time
				return
			if str(opts["home"]) == "true":  # Phase 86
				_phase = "home"
				if not _items_step in ["inside", "outside", "inside_again"]:
					_items_goto("settle")
				else:
					_items_t = _state_time
				return
			if str(opts["bounty"]) != "":  # Phase 59
				_phase = "bounty"
				_items_goto("settle")
				return
			if str(opts["strike"]) != "":  # Phase 60
				_phase = "strike"
				_items_goto("settle")
				return
			if str(opts["friend"]) != "":  # Phase 63
				_phase = "friend"
				_items_goto("settle")
				return
			if str(opts["companions"]) != "":  # Phase 62
				_phase = "companions"
				_items_goto("settle")
				return
			if str(opts["fight-stages"]) != "":  # Phase 61
				_phase = "fight_stages"
				_items_goto("settle")
				return
			if str(opts["ride-still"]) == "true":
				_phase = "ride_still"
				_items_goto("settle")
				return
			if str(opts["barber"]) == "true":
				_phase = "barber"
				_items_goto("settle")
				_log("autotest: barber run: another hair and other eyes")
				return
			if str(opts["craft"]) == "true":
				_phase = "craft"
				_items_goto("settle")
				_log("autotest: craft run: supplier, oven, a combine")
				return
			if str(opts["zone-walk"]) == "true":
				_phase = "zones"
				_zone_leg = 0
				_log("autotest: zone walk: emberhold -> emberglade -> rattlebone_warren -> emberglade")
				return
			if str(opts["items"]) == "true":
				_phase = "items"
				_items_goto("settle")
				_log("autotest: items run: kit, vendor, equip, sell, consume, bank, auction")
				return
			if int(opts["pet"]) > 0 or int(opts["bard"]) > 0:
				_mode = "pet" if int(opts["pet"]) > 0 else "bard"
				_kills_needed = int(opts["pet"]) if _mode == "pet" else int(opts["bard"])
				_phase = "caster"
				_caster_step_name = "settle"
				_log("autotest: %s run: %d kills" % [_mode, _kills_needed])
				return
			if int(opts["caster"]) > 0:
				_kills_needed = int(opts["caster"])
				_phase = "caster"
				_caster_step_name = "settle"
				_log("autotest: caster run: train, buff, memorize, then %d kills with spells" % _kills_needed)
				return
			if _kills_needed > 0 or str(opts["die-at"]) != "":
				_phase = "fight" if _kills_needed > 0 else "die"
				_log("autotest: combat run: fight %d, die-at '%s'" % [_kills_needed, opts["die-at"]])
			else:
				world.get("local_player").set("autopilot", true)


func _screen() -> Node:
	return get_parent().call("current_screen")


func _on_status(text: String, is_error: bool) -> void:
	if not is_error:
		return
	_log("autotest: status error: " + text)
	if text.find("taken") >= 0 and not _tried_login:
		_tried_login = true
		_screen().call_deferred("autotest_login", str(opts["server"]), str(opts["user"]), str(opts["pass"]), false)
	elif _state == "login":
		_finish(false, "login failed: " + text)


func _on_trust_requested(server: String, fingerprint: String) -> void:
	_log("autotest: trusting %s with fingerprint %s" % [server, fingerprint])
	_result["server_fingerprint"] = fingerprint
	Session.call_deferred("trust_server", true)


func _on_created(ok: bool, message: String) -> void:
	_log("autotest: create result ok=%s %s" % [ok, message])
	if not ok:
		_finish(false, "character creation failed: " + message)


func _process(delta: float) -> void:
	if _done:
		return
	_state_time += delta
	_total_time += delta
	# Frame times in the world (after 3 s to settle), for the frame-rate report: measured by the clock,
	# since the engine shortens `delta` after a long stall.
	var now_us: int = Time.get_ticks_usec()
	if _state == "in_world" and _world_start_ms > 0 and Time.get_ticks_msec() - _world_start_ms > 3000 and _frame_last_us > 0:
		_frame_ms.append(float(now_us - _frame_last_us) / 1000.0)
	if _frame_last_us > 0:
		_longest_ms = maxf(_longest_ms, float(now_us - _frame_last_us) / 1000.0)
	_frame_last_us = now_us
	if _state == "in_world" and _total_time >= _next_model_note:
		_next_model_note = _total_time + 1.0
		var w: Node = _screen()
		if w != null and w.name == "World":
			_note_mob_models(w)
	if _total_time > float(opts["timeout"]):
		_finish(false, "timed out in state " + _state)
		return
	match _state:
		"char_select":
			var screen: Node = _screen()
			if screen.name != "CharSelectScreen" or _state_time < 0.3:
				return
			var id: int = int(screen.call("find_character", str(opts["char"])))
			if id >= 0:
				_note_preview("select_preview", screen)
				_log("autotest: entering world as %s (id %d)" % [opts["char"], id])
				Session.enter_world(id)
				_goto("entering")
			elif _state_time > 1.0:
				_log("autotest: creating %s" % opts["char"])
				screen.emit_signal("create_requested")
				_goto("creating")
		"creating":
			var screen: Node = _screen()
			if not _create_submitted and screen.name == "CharCreateScreen" and _state_time > 0.2:
				_create_submitted = true
				screen.call("autotest_create", str(opts["char"]), str(opts["race"]), str(opts["class"]), str(opts["city"]),
					int(opts["gender"]), int(opts["look"]))
				_note_preview("create_preview", screen)
				if str(opts["preview-screenshot"]) != "":
					_screenshot_now(str(opts["preview-screenshot"]))
			elif screen.name == "CharSelectScreen":
				_goto("char_select")
		"polish":
			_polish_step()
		"entering":
			var loading: Node = get_parent().get("_loading") as Node
			if loading != null and bool(loading.get("showing")):
				_result["loading_screen_seen"] = true
		"in_world":
			if str(opts["camera-distance"]) != "":
				var rig: Node = _screen().get("_camera_rig") as Node
				if rig != null:
					rig.set("distance", clampf(float(opts["camera-distance"]), 2.5, 25.0))
			if _phase != "":
				_combat_step()
				return
			var walk: float = float(opts["walk"])
			if not _said and str(opts["say"]) != "" and _state_time > walk * 0.5:
				_said = true
				_screen().get("chat").call("say", str(opts["say"]))
			# Phase 38: look for our line over our head while it is up; one said late in a short walk may still be on
			# its way back, so wait (a while) for it.
			var wants_bubble: bool = _said and SpeechBubbles.typed_bubble(str(opts["say"]), "-") != ""
			if wants_bubble and not _bubble_seen:
				_bubble_seen = _own_bubble()
			if _state_time >= walk and (not wants_bubble or _bubble_seen or _state_time >= walk + 10.0):
				_screen().get("local_player").set("autopilot", false)
				_capture_and_report()
		"camped":
			Session.quit_session("autotest finished")
			_quit()


# ------------------------------------------------------------------------------ combat run

static func _parse_point(text: String) -> Vector3:
	var parts: PackedStringArray = text.split(",")
	if parts.size() != 2:
		return Vector3.ZERO
	return Vector3(parts[0].to_float(), 0.0, parts[1].to_float())


func _go(lp: Node3D, point: Vector3, stop: float) -> void:
	lp.set("goto_point", point)
	lp.set("goto_stop", stop)
	lp.set("goto_active", true)


func _combat_step() -> void:
	var world: Node = _screen()
	if world == null or world.name != "World":
		return
	var lp: Node3D = world.get("local_player")
	var stats: Dictionary = world.get("stats")
	var remotes: Dictionary = world.get("remotes")
	var hud: Node = world.get("hud")
	var my_level: int = int(world.get("my_level"))
	var dead: bool = (int(stats.get("flags", 0)) & 1) != 0

	if _phase == "report":
		return
	if _phase == "caster":
		_caster_step(world, lp, stats, remotes, hud)
		return
	if _phase == "items":
		_items_run(world, lp)
		return
	if _phase == "zones":
		_zones_step(world, lp)
		return
	if _phase == "quest":
		_quest_run(world, lp)
		return
	if _phase == "friend":
		_friend_run(world, lp)
		return
	if _phase == "companions":
		_companions_run(world, lp)
		return
	if _phase == "walkers":
		_walkers_run(world, lp)
		return
	if _phase == "camp":
		_camp_watch(world, lp)
		return
	if _phase == "rail":
		_rail_run(world, lp)
		return
	if _phase == "tray_buy":
		_tray_buy_run(world, lp)
		return
	if _phase == "town_talk":
		_town_talk_run(world, lp)
		return
	if _phase == "town_news":
		_town_news_run(world, lp)
		return
	if _phase == "stable":
		_stable_run(world, lp)
		return
	if _phase == "supper":
		_supper_run(world, lp)
		return
	if _phase == "trades":
		_trades_run(world, lp)
		return
	if _phase == "morning":
		_morning_run(world, lp)
		return
	if _phase == "ride_still":
		_ride_still_run(world, lp)
		return
	if _phase == "event":
		_event_run(world, lp)
		return
	if _phase == "hall":
		_hall_run(world, lp)
		return
	if _phase == "home":
		_home_run(world, lp)
		return
	if _phase == "lessons":
		_lessons_run(world, lp)
		return
	if _phase == "first_steps":
		_first_steps_run(world, lp)
		return
	if _phase == "delve":
		_delve_run(world, lp)
		return
	if _phase == "bounty":
		_bounty_run(world, lp)
		return
	if _phase == "strike":
		_strike_run(world, lp)
		return
	if _phase == "fight_stages":
		_fight_stages_run(world, lp)
		return
	if _phase == "barber":
		_barber_run(world, lp)
		return
	if _phase == "craft":
		_craft_run(world, lp)
		return
	if _phase == "social":
		_social_run(world)
		return
	if _phase == "board":
		_board_run(world, lp)
		return
	if _phase == "raid":
		_raid_run(world)
		return
	if dead:
		lp.set("goto_active", false)
		if not _respawn_clicked and bool(hud.call("is_death_shown")):
			_respawn_clicked = true
			_log("autotest: died to %s (lost %d XP); pressing Respawn" % [
				str((world.get("last_death") as Dictionary).get("killer", "?")), int((world.get("last_death") as Dictionary).get("xp_lost", 0))])
			_screenshot_now(str(opts["death-screenshot"]))
			world.call_deferred("respawn")
		return
	if _respawn_clicked and _phase == "die":
		_phase = "recover"
		_log("autotest: respawned; walking back to the corpse at %s" % str(world.get("death_position")))

	# Looting in progress (mob corpses during the fight, our own corpse after dying).
	if _loot_corpse != 0:
		if not remotes.has(_loot_corpse):
			if _phase == "recover":
				_go(lp, world.get("death_position"), 2.0)  # walk until the corpse comes into view
				return
			if _loot_step >= 2:
				_finish_loot(world)  # an emptied mob corpse vanishes as soon as it is looted
			else:
				_loot_corpse = 0
			return
		var c: Node3D = remotes[_loot_corpse]
		var d: float = c.position.distance_to(lp.position)
		if d > 3.0:
			_go(lp, c.position, 2.0)
			return
		lp.set("goto_active", false)
		_loot_step_run(world, hud)
		return

	if _phase == "recover":
		# The exact corpse from PlayerDied: older (emptied) corpses of ours may lie nearby.
		var corpse: int = int((world.get("last_death") as Dictionary).get("corpse_id", 0))
		if corpse != 0 and remotes.has(corpse):
			_loot_corpse = corpse
			_loot_step = 0
		else:
			_go(lp, world.get("death_position"), 2.0)
		return

	var kills: int = int(world.get("kills"))
	if _phase == "fight" and _looted_kills >= _kills_needed:
		_phase = "die" if str(opts["die-at"]) != "" else "done"
		_died_with = (hud.get("inventory_items") as Array).size()
		_log("autotest: %d kills looted; inventory holds %d stacks" % [_looted_kills, _died_with])
	if _phase == "done":
		lp.set("goto_active", false)
		_capture_and_report()
		return

	# Fighting: keep the current target, or pick a fresh one.
	if _target != 0 and (not remotes.has(_target) or not bool((remotes[_target] as Node3D).call("is_alive"))):
		if _phase == "fight" and kills > int(_result.get("kills_seen", 0)):
			_result["kills_seen"] = kills
			var corpse: int = int(world.call("nearest", 2, func(r: Node3D) -> bool: return not str(r.get("display_name")).begins_with(str(lp.get("display_name"))), 12.0))
			if corpse != 0:
				_loot_corpse = corpse
				_loot_step = 0
		_target = 0
		return
	if _target == 0:
		var want_strong: bool = _phase == "die"
		_target = int(world.call("nearest", 1, func(r: Node3D) -> bool:
			var lvl: int = int(r.get("level"))
			var fresh: bool = bool(r.call("is_alive")) and int(r.get("hp_pct")) >= 100
			return fresh and (lvl >= my_level + 5 if want_strong else lvl <= my_level), 70.0))
		if _target != 0:
			_fought[_target] = true
			world.call("set_target", _target)
			_log("autotest: engaging %s (level %d)" % [str((remotes[_target] as Node3D).get("display_name")), int((remotes[_target] as Node3D).get("level"))])
		else:
			_go(lp, _parse_point(str(opts["die-at"] if want_strong else opts["camp"])), 6.0)
		return
	var m: Node3D = remotes[_target]
	var dist: float = m.position.distance_to(lp.position)
	_go(lp, m.position, 2.0)
	if dist < 6.0 and not bool(stats.get("auto_attack", false)) and int(world.get("target_id")) == _target and _state_time >= _next_attack:
		world.call("use_slot", 0)  # slot 1: Attack toggle
		_next_attack = _state_time + 0.75  # wait for PlayerStats to confirm before asking again
	if dist < 4.0 and _state_time >= _next_kick:
		world.call("use_slot", 1)  # slot 2: Rising Kick
		_next_kick = _state_time + 6.5
	if str(opts["screenshot"]) != "" and not _result.has("combat_screenshot") and dist < 4.0 and int(world.get("combat_events")) > 6:
		_result["combat_screenshot"] = true
		_screenshot_now(str(opts["screenshot"]))


func _caster_goto(step: String) -> void:
	_caster_step_name = step
	_step_t = _state_time
	_log("autotest: caster -> " + step)


func _caster_step(world: Node, lp: Node3D, stats: Dictionary, remotes: Dictionary, hud: Node) -> void:
	var spells: Node = hud.get("spells")
	var since: float = _state_time - _step_t
	var gems: Array = spells.get("gem_ids")
	match _caster_step_name:
		"settle":
			if since > 1.5 and bool(spells.call("has_spells")):
				_caster_goto("summon" if _mode == "pet" else ("fight" if _mode == "bard" else "find_trainer"))
		"summon":
			var ps: Dictionary = world.get("pet_status")
			if not ps.is_empty() and int(ps["pet_id"]) != 0:
				_result["pet"] = str(ps["name"])
				_log("autotest: our pet is %s" % str(ps["name"]))
				_caster_goto("fight")
			elif since > 40.0:
				_finish(false, "our pet never answered the call")
			elif not bool(spells.get("casting")) and _state_time >= _next_cast:
				world.call("cast_gem", 0)
				_next_cast = _state_time + 8.0
		"find_trainer":
			var npc: int = int(world.call("nearest", 3, func(r: Node3D) -> bool: return not _npcs_tried.has(int(r.get("entity_id"))), 80.0))
			if npc == 0:
				_finish(false, "no trainer for our class nearby (tried %d)" % _npcs_tried.size())
				return
			var n: Node3D = remotes[npc]
			if n.position.distance_to(lp.position) > 4.0:
				_go(lp, n.position, 3.0)
				return
			lp.set("goto_active", false)
			_npcs_tried.append(npc)
			world.set("last_trainer", {})
			world.call("set_target", npc)
			world.call_deferred("open_trainer")
			_caster_goto("await_trainer")
		"await_trainer":
			var t: Dictionary = world.get("last_trainer")
			if t.is_empty() and _first_option(hud.get("world_ui") as Node, "train") != "":  # Phase 79: a lesson of theirs comes first
				(hud.get("world_ui") as Node).call("choose", "train")
			if not t.is_empty():
				_result["trainer"] = str(t["name"])
				_log("autotest: %s offers %d scrolls" % [str(t["name"]), (t["entries"] as Array).size()])
				_caster_goto("buy")
			elif since > 2.0:
				_caster_goto("find_trainer")  # not our class's trainer; try the next one
		"buy":
			var t: Dictionary = world.get("last_trainer")
			var coin: int = int(hud.get("inventory_coin"))
			for e: Dictionary in t["entries"]:
				if not bool(e["known"]) and int(e["level"]) <= int(world.get("my_level")) and int(e["price"]) <= coin:
					_new_spell = str(e["spell_id"])
					_bought_item = str(e["item_id"])
					_book_before = (spells.get("spell_order") as Array).size()
					_log("autotest: buying %s for %d copper" % [str(e["name"]), int(e["price"])])
					world.call("trainer_buy", int(t["npc_id"]), str(e["item_id"]))
					_caster_goto("scribe")
					return
			_finish(false, "nothing affordable to buy (coin %d)" % coin)
		"scribe":
			for it: Dictionary in hud.get("inventory_items"):
				if str(it.get("item_id", "")) == _bought_item:  # the scroll we bought, not any scroll
					world.call("scribe", int(it["slot"]))
					_caster_goto("await_scribe")
					return
			if since > 3.0:
				_finish(false, "the scroll never reached our pack")
		"await_scribe":
			if (spells.get("spell_order") as Array).has(_new_spell):
				_result["scribed"] = _new_spell
				spells.call("close_trainer")
				_caster_goto("buff")
			elif since > 3.0:
				_finish(false, "scribing %s did not add it to the spellbook" % _new_spell)
		"buff":
			# Gem 2 holds our starter buff: cast it on ourselves, then replace it with the new spell.
			if not bool(spells.get("casting")) and since > 0.3 and _state_time >= _next_cast:
				world.call("set_target", int(world.get("my_id")))
				world.call("cast_gem", 1)
				_next_cast = _state_time + 1.0
			var buff_id: String = str(gems[1])
			if buff_id != "" and bool(spells.call("has_self_buff", buff_id)):
				_result["self_buff"] = buff_id
				_caster_goto("memorize")
			elif since > 12.0:
				_finish(false, "our buff %s never showed in the tray" % buff_id)
		"memorize":
			if since < 0.2:
				return
			if str(gems[1]) != _new_spell:
				if since < 0.5:
					world.call("memorize", 1, _new_spell)
				elif since > 4.0:
					_finish(false, "memorizing %s failed" % _new_spell)
				return
			if float((spells.call("gem_lock", 1) as Array)[0]) <= 0.0:
				_result["memorized"] = _new_spell
				_caster_goto("fight")
		"fight":
			_caster_fight(world, lp, stats, remotes, hud, spells)


func _caster_fight(world: Node, lp: Node3D, stats: Dictionary, remotes: Dictionary, hud: Node, spells: Node) -> void:
	var dead: bool = (int(stats.get("flags", 0)) & 1) != 0
	if dead:
		_finish(false, "died during the caster run")
		return
	_max_target_effects = maxi(_max_target_effects, (spells.get("target_buffs") as Array).size())
	if _loot_corpse != 0:
		if not remotes.has(_loot_corpse):
			if _loot_step >= 2:
				_finish_loot(world)
			else:
				_loot_corpse = 0
			return
		var c: Node3D = remotes[_loot_corpse]
		if c.position.distance_to(lp.position) > 3.0:
			_go(lp, c.position, 2.0)
			return
		lp.set("goto_active", false)
		_loot_step_run(world, hud)
		return
	if _looted_kills >= _kills_needed:
		lp.set("goto_active", false)
		_phase = "report"
		_result["casts_completed"] = spells.get("casts_completed")
		_result["casts_interrupted"] = spells.get("casts_interrupted")
		_result["spells_landed"] = world.get("spells_landed")
		_result["resists"] = world.get("resists")
		_result["self_buffs"] = (spells.get("self_buffs") as Array).map(func(b: Dictionary) -> String: return str(b["spell_id"]))
		_result["max_target_effects"] = _max_target_effects
		_result["gems"] = spells.get("gem_ids")
		_result["pet_status"] = world.get("pet_status")
		_result["pet_commands"] = world.get("pet_commands_sent")
		_result["songs_started"] = world.get("songs_started")
		_capture_and_report()
		return
	var kills: int = int(world.get("kills"))
	if _target != 0 and (not remotes.has(_target) or not bool((remotes[_target] as Node3D).call("is_alive"))):
		if kills > int(_result.get("kills_seen", 0)):
			_result["kills_seen"] = kills
			_loot_wanted_at = _state_time
		_target = 0
		return
	if _loot_wanted_at >= 0.0:
		# Our kill can lie anywhere within casting range; keep looking until its corpse appears.
		var corpse: int = int(world.call("nearest", 2, func(r: Node3D) -> bool: return not str(r.get("display_name")).begins_with(str(lp.get("display_name"))), 75.0))
		if corpse != 0:
			_loot_corpse = corpse
			_loot_step = 0
			_loot_wanted_at = -1.0
		elif _state_time - _loot_wanted_at > 3.0:
			_loot_wanted_at = -1.0
		return
	if _target == 0:
		var my_level: int = int(world.get("my_level"))
		_target = int(world.call("nearest", 1, func(r: Node3D) -> bool:
			return bool(r.call("is_alive")) and int(r.get("hp_pct")) >= 100 and int(r.get("level")) <= my_level, 70.0))
		if _target != 0:
			_fought[_target] = true
			world.call("set_target", _target)
			_log("autotest: casting at %s (level %d)" % [str((remotes[_target] as Node3D).get("display_name")), int((remotes[_target] as Node3D).get("level"))])
		else:
			_go(lp, _parse_point(str(opts["camp"])), 6.0)
		return
	var m: Node3D = remotes[_target]
	var dist: float = m.position.distance_to(lp.position)
	if int(world.get("target_id")) != _target:
		world.call("set_target", _target)
		return
	if _mode == "bard":
		# Bards fight in melee and sing while they move.
		if dist > 3.5:
			_go(lp, m.position, 2.5)
		else:
			lp.set("goto_active", false)
		if dist < 5.0 and not bool(stats.get("auto_attack", false)) and _state_time >= _next_attack:
			world.call("toggle_auto_attack")
			_next_attack = _state_time + 0.75
		var singing: String = str((world.get("song") as Dictionary).get("song_id", ""))
		if dist < 30.0 and singing != str(spells.get("gem_ids")[1]) and _state_time >= _next_cast:
			world.call("cast_gem", 1)
			_next_cast = _state_time + 2.0
		return
	if _mode == "pet":
		var ps: Dictionary = world.get("pet_status")
		if ps.is_empty() or int(ps["pet_id"]) == 0:
			_caster_goto("summon")  # it died: call another
			return
		if int(ps["target_id"]) != _target and _state_time >= _next_pet:
			world.call("send_pet_command", 0)
			_next_pet = _state_time + 2.0
	# Close to casting range, then stand still: moving interrupts a spell.
	if dist > 40.0 and not bool(spells.get("casting")):
		_go(lp, m.position, 30.0)
		return
	lp.set("goto_active", false)
	if dist < 5.0 and not bool(stats.get("auto_attack", false)) and _state_time >= _next_attack:
		world.call("use_slot", 0)
		_next_attack = _state_time + 0.75
	if str(opts["screenshot"]) != "" and not _result.has("combat_screenshot") and bool(spells.get("casting")) and int(world.get("combat_events")) > 4:
		_result["combat_screenshot"] = true
		_screenshot_now(str(opts["screenshot"]))
	if bool(spells.get("casting")) or _state_time < _next_cast:
		return
	var hp: float = float(stats.get("hp", 1)) / maxf(1.0, float(stats.get("max_hp", 1)))
	var healer: bool = str(opts["class"]) == "cleric"
	var gem: int = 1
	if healer and hp < 0.5:
		gem = 0  # Minor Mending: the server lands a heal on us when a mob is targeted
	elif not healer and float((spells.call("gem_lock", 1) as Array)[0]) > 0.0:
		gem = 0
	if float((spells.call("gem_lock", gem) as Array)[0]) <= 0.0:
		world.call("cast_gem", gem)
		_next_cast = _state_time + 0.4


## Target the corpse, open it, take everything (or close an empty one), and wait for the
## server to confirm the window closed.
func _loot_step_run(world: Node, hud: Node) -> void:
	match _loot_step:
		0:
			_looted_before = int(world.get("corpses_looted"))
			world.call("set_target", _loot_corpse)
			_loot_t = _state_time
			_loot_step = 1
		1:
			if _state_time - _loot_t > 0.3:
				world.call("loot_target")
				_loot_t = _state_time
				_loot_step = 2
		2:
			if bool(hud.call("is_loot_open")):
				if (hud.get("loot_items") as Array).is_empty():
					world.call("loot_close")
				else:
					world.call("loot_take", 255)
				_loot_t = _state_time
				_loot_step = 3
			elif _state_time - _loot_t > 3.0:
				_log("autotest: loot window never opened (%s)" % str(world.get("last_loot_closed")))
				_finish_loot(world)
		3:
			if int(world.get("corpses_looted")) > _looted_before:
				_finish_loot(world)
			elif bool(hud.call("is_loot_open")) and (hud.get("loot_items") as Array).is_empty() and _state_time - _loot_t > 0.3:
				world.call("loot_close")  # a player corpse stays open, empty, until we close it
				_loot_t = _state_time
			elif _state_time - _loot_t > 4.0:
				_log("autotest: loot did not complete")
				_finish_loot(world)


func _finish_loot(world: Node) -> void:
	var looted: int = int(world.get("corpses_looted"))
	if _phase == "recover":
		var hud: Node = world.get("hud")
		var now_items: int = (hud.get("inventory_items") as Array).size()
		_recovered = looted > _looted_before
		_log("autotest: corpse recovered=%s; inventory %d stacks (had %d before dying)" % [_recovered, now_items, _died_with])
		_result["recovered_items"] = now_items
		_phase = "done"
	else:
		_looted_kills = looted
		_log("autotest: looted corpse (%d/%d)" % [_looted_kills, _kills_needed])
	_loot_corpse = 0
	_loot_step = 0


# ------------------------------------------------------------------------------ quests (Phase 6)

const QUEST_ID: String = "emberglade_vermin"


func _dialog_has(wui: Node, key: String) -> bool:
	if not bool(wui.call("dialog_visible")):
		return false
	for o: Variant in wui.call("dialog_options"):
		if str((o as Dictionary)["key"]) == key:
			return true
	return false


func _journal_has(world: Node, qid: String) -> bool:
	var j: Dictionary = world.get("quest_journal")
	for q: Variant in j.get("quests", []):
		if str((q as Dictionary)["id"]) == qid:
			return true
	return false


func _quest_run(world: Node, lp: Node3D) -> void:
	var wui: Node = (world.get("hud") as Node).get("world_ui") as Node
	var since: float = _state_time - _items_t
	if since > 40.0 and _items_step != "done":
		_finish(false, "quest run stuck at step '%s'" % _items_step)
		return
	match _items_step:
		"settle":
			if since > 1.5:
				_items_goto("walk")
		"walk":
			_walk_to_npc(world, lp, "questgiver", "Brack", "dialog")
		"dialog":
			if _dialog_has(wui, "offer:" + QUEST_ID):
				# Phase 60: the captain wears a sign for it.
				var brack: RemoteEntity = (world.get("remotes") as Dictionary).get(_items_npc) as RemoteEntity
				if brack == null or brack.quest_mark != 1:
					_finish(false, "the quest giver wears no sign (mark %d)" % (brack.quest_mark if brack != null else -1))
					return
				_result["quest_offered"] = QUEST_ID
				wui.call("choose", "offer:" + QUEST_ID)
				_items_goto("offer")
		"offer":
			if _dialog_has(wui, "accept:" + QUEST_ID):
				wui.call("choose", "accept:" + QUEST_ID)
				_items_goto("accepted")
		"accepted":
			if _journal_has(world, QUEST_ID):
				_result["quest_accepted"] = QUEST_ID
				_log("autotest: quest in the journal: " + QUEST_ID)
				wui.call("close_dialog")
				wui.call("toggle_journal")
				wui.call("toggle_map")
				_items_goto("windows")
		"windows":
			if since > 1.0:
				var goals: Array = wui.call("shown_goals")  # Phase 60: and the way to it is on the maps
				_result["quest_goals"] = goals.size()
				if goals.is_empty():
					_finish(false, "the quest has no goal on the maps")
					return
				_result["journal_shown"] = bool(wui.call("journal_visible"))
				_result["map_shown"] = bool(wui.call("map_visible"))
				_result["minimap"] = (wui.get("_minimap") as Control).visible
				_result["tracker_lines"] = (wui.get("_tracker") as Control).get_child_count()
				# A headless run has a 64x64 dummy display: placement is only meaningful on a real one.
				_result["windows_on_screen"] = DisplayServer.get_name() == "headless" or bool(wui.call("windows_on_screen"))
				if not bool(_result["windows_on_screen"]):
					_log("autotest: off screen: %s" % str(wui.call("offscreen")))
				if str(opts["screenshot"]) != "" and DisplayServer.get_name() != "headless":
					# The last drawn frame, now: the windows have been open for a second.
					# (Its own file: the end-of-run report screenshots to --screenshot itself.)
					var shot: String = str(opts["screenshot"]).get_basename() + "_windows.png"
					var img: Image = get_viewport().get_texture().get_image()
					_log("autotest: screenshot %s (%s)" % [shot, error_string(img.save_png(shot))])
				_items_goto("shot")
		"shot":
			if since > 1.0:  # the screenshot is taken with the windows still open
				wui.emit_signal("quest_abandoned", QUEST_ID)
				_items_goto("abandon")
		"abandon":
			if not _journal_has(world, QUEST_ID):
				_result["quest_abandoned"] = QUEST_ID
				wui.call("close_windows")
				_items_goto("done")
				_phase = "report"
				_capture_and_report()


# ------------------------------------------------------------------------------ the first steps (Phase 78)

var _steps_seen: Array[String] = []
var _next_key: float = 0.0
var _tip_since: float = 0.0
var _falls: int = 0  # fights lost in the first steps
var _pulled: int = 0  # whom the lesson was begun on


## Presses (and lets go of) the key the player has for `action`, as the tips and the guide card name it.
func _press(action: String) -> void:
	if (Settings.binds.get(action, []) as Array).is_empty():
		_finish(false, "no key is set for %s" % action)
		return
	for down: bool in [true, false]:
		var k: InputEventKey = InputEventKey.new()
		k.physical_keycode = int((Settings.binds[action] as Array)[0]) as Key
		k.keycode = k.physical_keycode
		k.pressed = down
		Input.parse_input_event(k)


## Presses the key of the first thing on the hotbar, past the attack, that is not greyed out.
func _press_ability(hud: Node) -> void:
	var slots: Array = hud.get("slots")
	for i: int in range(1, slots.size()):
		if bool(slots[i].get("usable")):
			_press("hotbar_%d" % (i + 1))
			return


## --first-steps: a new character begins the first steps of their city unasked, and follows nothing but the guide card and its
## arrow, with the keys it names: to the guide, through the drill yard, into what was given, out of the gate, and to a first
## fight and what it leaves. With --screenshot PATH each step is saved (PATH_1_1.png ...).
func _first_steps_run(world: Node, lp: Node3D) -> void:
	var hud: Node = world.get("hud") as Node
	var ui: Node = hud.get("world_ui") as Node
	var tips: Node = world.get("tips") as Node
	var card: Node = ui.get("guide_card") as Node
	var since: float = _state_time - _items_t
	if bool(tips.call("is_showing")):
		if _tip_since == 0.0:
			_tip_since = _total_time
			(_result.get_or_add("tips", []) as Array).append(str(tips.get("shown")))
			if str(opts["screenshot"]) != "":
				_screenshot_soon("%s_tip_%s.png" % [str(opts["screenshot"]).get_basename(), str(tips.get("shown"))], 0.8)
		elif _total_time - _tip_since > 2.0:
			tips.call("dismiss")
			_tip_since = 0.0
	if bool(hud.call("is_death_shown")):  # (a first fight can be lost: up again, and out of the gate once more)
		if _falls < 3 and _state_time >= _next_key:
			_falls += 1
			_result["falls"] = _falls
			_log("autotest: lost the fight; getting up again")
			lp.set("goto_active", false)
			world.call_deferred("respawn")
			_items_t = _state_time
			_next_key = _state_time + 3.0
			return
		if since < 70.0:
			return
	if since > 70.0:
		_finish(false, "first steps stuck at %s (%s hp), target %s, after %s at '%s' (goal %s)" % [lp.position, (world.get("stats") as Dictionary).get("hp"), world.get("target_id"), _steps_seen, str((card.get("_step") as Label).text) if card != null else "no card", str(card.get("goal")) if card != null else ""])
		return
	if _items_step == "skipped":  # the card is gone, and the list says where to go next instead
		var next: Array = ui.call("suggested")
		if card == null and not next.is_empty() and since > 2.0:
			_result["what_next"] = ui.call("next_text", next[0], str((world.get("info") as Dictionary).get("zone_id", "")))
			_log("autotest: %s" % str(_result["what_next"]).replace("\n", " |"))
			_phase = "report"
			_capture_and_report()
		return
	if card == null:
		if bool(_result.get("first_done", false)) and since > 1.0 and not bool(ui.call("dialog_visible")):  # between two of them: back to the guide
			_walk_to_npc(world, lp, "questgiver", str(_result["guide"]), _items_step)
		elif bool(ui.call("dialog_visible")):
			var accept: String = _first_option(ui, "accept:")
			var offer: String = _first_option(ui, "offer:")
			if accept != "" or offer != "":
				ui.call("choose", accept if accept != "" else offer)
		return
	var row: Dictionary = {}
	for q: Dictionary in (world.get("quest_journal") as Dictionary).get("quests", []):
		if str(q["id"]) == str(card.get("quest_id")):
			row = q
	if row.is_empty():
		return
	var step: String = "%s:%d" % [str(row["id"]).get_slice("_", 1), int(row["step"])]
	if not _steps_seen.has(step):
		_steps_seen.append(step)
		_items_t = _state_time
		_next_key = _state_time + 1.2
		_log("autotest: %s %s | %s" % [step, (card.get("_step") as Label).text, (card.get("_how") as Label).text])
		if (card.get("_how") as Label).text == "" or (card.get("_how") as Label).text.contains("{"):
			_finish(false, "the card does not say how: '%s'" % (card.get("_how") as Label).text)
			return
		if str(opts["screenshot"]) != "":
			_screenshot_soon("%s_%s.png" % [str(opts["screenshot"]).get_basename(), step.replace(":", "_")], 1.0)
	var goal: Dictionary = card.get("goal")
	var at: Vector3 = Vector3(float(goal["x"]), lp.position.y, float(goal["z"])) if not goal.is_empty() else lp.position
	var ready: bool = _state_time >= _next_key
	var beside: Callable = func(kind: int, stop: float) -> bool:  # what the step is about, near its goal: ours to target, and walked up to
		var target: RemoteEntity = (world.get("remotes") as Dictionary).get(int(world.get("target_id"))) as RemoteEntity
		if target == null or target.kind != kind or (kind == RemoteEntity.KIND_MOB and not target.is_prey()) or not (kind == RemoteEntity.KIND_CORPSE or target.is_alive()):
			var id: int = int(world.call("nearest", kind, func(r: RemoteEntity) -> bool: return kind == RemoteEntity.KIND_CORPSE or (r.is_alive() and (not r.is_prey() or r.level <= 1)), 45.0))
			if id != 0 and ready:
				world.call("set_target", id)
				_next_key = _state_time + 0.4
			elif id == 0:
				_go(lp, at, 1.5)
			return false
		if target.position.distance_to(lp.position) > stop:
			_go(lp, target.position, stop - 0.6)
			return false
		lp.set("goto_active", false)
		var to: Vector3 = target.position - lp.position
		if to.length() > 0.1:
			lp.set("yaw", atan2(-to.x, -to.z))
		return true
	if bool(row["ready"]) or step == "first:0":
		if step == "first:0":
			_result["guide"] = str(goal.get("label", ""))
		if bool(ui.call("dialog_visible")):
			var done: String = _first_option(ui, "complete:")
			if done != "":
				ui.call("choose", done)
				_result["first_done"] = true
			return
		if at.distance_to(lp.position) > 3.5 or goal.is_empty():
			_go(lp, at, 2.5)
		elif ready:
			lp.set("goto_active", false)
			_press("interact")  # (nobody is our target: whoever is near)
			_next_key = _state_time + 2.0
		return
	if step.begins_with("gate:") and not goal.is_empty() and int(goal["kind"]) == 3:  # (GuideCard.WAY_OUT: not where it is done yet, or after a fall not any more)
		_go(lp, at, 0.3)
		return
	match step:
		"first:1", "gate:3", "gate:5":
			if beside.call(RemoteEntity.KIND_MOB, 2.6) and ready:
				if not bool((world.get("stats") as Dictionary).get("auto_attack", false)):
					_press("auto_attack")
				else:  # (a staff alone takes a wizard minutes)
					_press_ability(hud)
				_next_key = _state_time + 2.5
		"first:2":
			if beside.call(RemoteEntity.KIND_MOB, 2.6) and ready:
				_press_ability(hud)
				_next_key = _state_time + 2.0
		"first:3":
			lp.set("goto_active", false)
			if ready:
				if bool((world.get("stats") as Dictionary).get("auto_attack", false)):
					_press("auto_attack")
				_press("sit")
				_next_key = _state_time + 6.0
		"gate:0":
			if ready:
				for cut: String in ["plate", "chain", "leather", "cloth"]:  # whichever our class was given
					var held: int = int((hud.get("items") as Node).call("find_item", cut + "_t1_chest", false))
					if held < 0xFFFF:  # (ItemDb.NO_SLOT)
						world.call("use_item", held)
						break
				_next_key = _state_time + 2.0
		"gate:1":
			_go(lp, at, 0.3)
		"gate:2":
			if beside.call(RemoteEntity.KIND_MOB, 6.0) and ready:
				_press("consider")
				_next_key = _state_time + 2.0
		"gate:4":
			if beside.call(RemoteEntity.KIND_CORPSE, 2.6) and ready:
				if int(hud.get("loot_corpse")) == 0:
					_press("loot")
				else:
					world.call("loot_take", 255)
				_next_key = _state_time + 1.0
	if step == "gate:5" and since > 6.0:  # enough: "Skip this", and once more to be sure
		_result["first_steps"] = _steps_seen
		_items_step = "skipped"
		_items_t = _state_time
		lp.set("goto_active", false)
		for i: int in 2:
			(card.get("_skip") as Button).pressed.emit()


const LESSON: String = "lesson_wizard_distance"  # tools/class_lessons.py
const LESSON_SPELL: String = "attune_the_weave"


## --lessons: from the trainer's own words about it to their last ones. With --screenshot PATH the talk, the card and the end
## of it are saved (PATH_talk.png ...).
func _lessons_run(world: Node, lp: Node3D) -> void:
	var hud: Node = world.get("hud") as Node
	var ui: Node = hud.get("world_ui") as Node
	var spells: Node = hud.get("spells") as Node
	var card: Node = ui.get("guide_card") as Node
	var since: float = _state_time - _items_t
	var ready: bool = _state_time >= _next_key
	if since > 60.0:
		_finish(false, "lesson stuck at %s: %s" % [_items_step, str((card.get("_step") as Label).text) if card != null else "no card"])
		return
	if card != null and str(card.get("quest_id")) == LESSON:
		var how: String = (card.get("_how") as Label).text
		if how.contains("{") or (card.get("_skip") as Button).visible:
			_finish(false, "the card is not right: '%s'" % how)
			return
		_result["lesson_card"] = true
	var row: Dictionary = {}
	for q: Dictionary in (world.get("quest_journal") as Dictionary).get("quests", []):
		if str(q["id"]) == LESSON:
			row = q
	match _items_step:
		"settle":
			if _p58_orders(world, ["/gm setlevel 3", "/gm time 11"], "emberhold"):
				if card != null:  # the first steps: the card is for the lesson now
					for i: int in 2:
						(card.get("_skip") as Button).pressed.emit()
				_items_goto("find")
		"find", "return":
			_walk_to_npc(world, lp, "trainer", "Corvane", "talk" if _items_step == "find" else "well_done")
		"talk":
			if _first_option(ui, "train") == "" and since < 8.0:
				return
			var offer: String = _first_option(ui, "offer:" + LESSON)
			if offer == "":
				_finish(false, "the trainer has no lesson for us: %s" % [ui.call("dialog_options")])
				return
			ui.call("choose", offer)
			_shot_as("talk")
			_items_goto("accept")
		"accept":
			var accept: String = _first_option(ui, "accept:" + LESSON)
			if accept != "" and since > 2.0:
				ui.call("choose", accept)
				_items_goto("scrolls")
		"scrolls":
			if not row.is_empty() and _first_option(ui, "train") != "" and since > 2.0:
				world.set("last_trainer", {})
				ui.call("choose", "train")
				_items_goto("buy")
		"buy":
			var t: Dictionary = world.get("last_trainer")
			if t.is_empty() or since < 1.0:
				return
			if bool(ui.call("dialog_visible")):
				_finish(false, "the talk is still open over the scrolls")
				return
			_shot_as("scrolls")
			for e: Dictionary in t["entries"]:
				if str(e["spell_id"]) == LESSON_SPELL:
					world.call("trainer_buy", int(t["npc_id"]), str(e["item_id"]))
			_items_goto("scribe")
		"scribe":
			var held: int = int((hud.get("items") as Node).call("find_item", "scroll_" + LESSON_SPELL, false))
			if held < 0xFFFF and since > 1.5:  # (ItemDb.NO_SLOT)
				spells.call("close_trainer")
				world.call("scribe", held)
				_items_goto("cast")
		"cast":
			if int(row.get("step", 0)) == 0 or not ready:
				return
			if int(row["step"]) >= 2:
				_shot_as("card")
				lp.set("goto_active", false)
				_next_key = _state_time + 2.5
				_items_goto("go")
			elif str((spells.get("gem_ids") as Array)[1]) != LESSON_SPELL:
				world.call("memorize", 1, LESSON_SPELL)
				_next_key = _state_time + 1.5
			elif float((spells.call("gem_lock", 1) as Array)[0]) <= 0.0 and not bool(spells.get("casting")):
				world.call("set_target", int(world.get("my_id")))
				world.call("cast_gem", 1)
				_next_key = _state_time + 1.5
		"go":
			if ready:
				(world.get("chat") as Node).call("say", "/gm tp emberglade -283 108")
				_items_goto("field")
				_next_key = _state_time + 4.0
		"field":
			if str((world.get("info") as Dictionary).get("zone_id", "")) != "emberglade" or not ready or bool(spells.get("casting")):
				return
			if bool(row.get("ready", false)):
				_shot_as("ready")
				_p58_sent = 0
				_items_goto("home")
				return
			var remotes: Dictionary = world.get("remotes")
			var foe: RemoteEntity = remotes.get(int(world.get("target_id"))) as RemoteEntity
			if foe == null or foe.kind != RemoteEntity.KIND_MOB or not foe.is_alive() or not foe.is_prey():
				# Another one, that has not noticed us: from where we stand, or from farther off.
				var id: int = int(world.call("nearest", RemoteEntity.KIND_MOB, func(r: RemoteEntity) -> bool: return r.is_alive() and r.level >= 2, 60.0))
				if id != 0:
					world.call("set_target", id)
				_next_key = _state_time + 0.5
				return
			var to: Vector3 = foe.position - lp.position
			lp.set("yaw", atan2(-to.x, -to.z))
			if _pulled != foe.entity_id and to.length() < 15.0:
				_go(lp, lp.position - to.normalized() * 6.0, 0.5)
				_next_key = _state_time + 0.6
				return
			if _pulled != foe.entity_id and to.length() > 24.0:
				_go(lp, foe.position, 20.0)
				_next_key = _state_time + 0.6
				return
			lp.set("goto_active", false)
			_pulled = foe.entity_id
			world.call("cast_gem", 0)
			_next_key = _state_time + 1.0
		"home":
			if _p58_orders(world, ["/gm tp emberhold -2 0"], "emberhold"):
				_items_goto("return")
		"well_done":
			var done: String = _first_option(ui, "complete:" + LESSON)
			if done != "" and since > 1.0 and ready:
				ui.call("choose", done)
				_shot_as("end")
				_next_key = _state_time + 5.0
			if row.is_empty() and since > 3.0:
				_result["lesson_done"] = true
				_log("autotest: %s" % str((world.get("last_dialog") as Dictionary).get("text", "")))
				_phase = "report"
				_capture_and_report()


func _shot_as(what: String) -> void:
	if str(opts["screenshot"]) != "":
		_screenshot_soon("%s_%s.png" % [str(opts["screenshot"]).get_basename(), what], 0.8)


# ------------------------------------------------------------------------------ hawkers and porters (Phase 46)

## The townsperson of this role (each city has one of each), caught up with and talked to; true once the server has answered.
func _walker_met(world: Node, lp: Node3D, role: String, answer: Dictionary) -> bool:
	var id: int = 0  # (World.nearest looks for prey only, and they are not)
	for r: RemoteEntity in (world.get("remotes") as Dictionary).values():
		if r.service_role() == role:
			id = r.entity_id
	if id == 0:
		_go(lp, Vector3.ZERO, 2.0)
		return false
	var who: RemoteEntity = (world.get("remotes") as Dictionary)[id]
	if int(answer.get("npc_id", 0)) == id:
		lp.set("goto_active", false)
		return true
	if who.position.distance_to(lp.position) > 4.0:
		_go(lp, who.position, 2.5)
	elif _state_time >= _next_kick:
		_next_kick = _state_time + 1.5
		lp.set("goto_active", false)
		world.call("set_target", id)
		world.call_deferred("interact")
	return false


func _walker_carries(world: Node, id: int) -> String:
	var who: RemoteEntity = (world.get("remotes") as Dictionary).get(id) as RemoteEntity
	return who.carry if who != null and who.visual.attached.has("carry") else ""


## Phase 49: the goods drawn on the tray of entity `id` (item visual ids).
func _walker_wares(world: Node, id: int) -> Array:
	var who: RemoteEntity = (world.get("remotes") as Dictionary).get(id) as RemoteEntity
	var out: Array = []
	if who != null and who.visual.attached.has("carry"):
		for n: Node in (who.visual.attached["carry"] as Node).find_children("Ware*", "Node3D", true, false):
			if n.has_meta("ware"):
				out.append(str(n.get_meta("ware")))
	return out


func _walkers_run(world: Node, lp: Node3D) -> void:
	var hud: Node = world.get("hud")
	var since: float = _state_time - _items_t
	var base: String = str(opts["screenshot"]).get_basename()
	if since > 75.0 and _items_step not in ["load", "laid"]:  # (which have their own limits)
		_finish(false, "walkers run stuck at step '%s'" % _items_step)
		return
	# At night, or from dusk on before we have met them both, they are on their way indoors.
	if _items_step in ["hawker", "porter"] and bool((world.get("sky") as Node).get("is_night")):
		_result["walkers"] = "indoors (night)"
		lp.set("goto_active", false)
		_phase = "report"
		_capture_and_report()
		return
	match _items_step:
		"settle":
			if since > 2.0:
				_items_goto("hawker")
		"hawker":
			var tray: Dictionary = world.get("last_vendor")
			if _walker_met(world, lp, "vendor", tray):
				_result["hawker"] = [str(tray["name"]), (tray["entries"] as Array).size()]
				_result["tray"] = _walker_carries(world, int(tray["npc_id"]))
				if _result["tray"] != "carry_tray":
					_finish(false, "the hawker holds no tray")
					return
				if (tray["entries"] as Array).is_empty():
					_finish(false, "the hawker's tray is empty")
					return
				# Phase 49: it has a place for each line of the window, and what the server last said lies on it is drawn.
				# (Someone else may have bought the last of something since the window opened: only the tray is told.)
				var lines: int = 0
				for e: Variant in tray["entries"] as Array:
					if not bool((e as Dictionary).get("buyback", false)):
						lines += 1
				var told: Array = ((world.get("remotes") as Dictionary).get(int(tray["npc_id"])) as RemoteEntity).wares
				_result["wares"] = _walker_wares(world, int(tray["npc_id"]))
				if told.size() != lines or _result["wares"] != told.filter(func(w: String) -> bool: return w != ""):
					_finish(false, "the hawker's tray shows %s, told %s, with %d lines of goods" % [_result["wares"], told, lines])
					return
				_items_goto("tray")
		"tray":
			if since > 1.5:
				if base != "":
					_screenshot_now(base + "_hawker.png")
				_items_goto("tray_close")
		"tray_close":
			if since > 0.5:  # (the picture is taken once the frame is drawn)
				_items_ui(world).call("close_windows")
				_items_goto("tray_held")
		"tray_held":
			if since > 0.5:
				if base != "":
					_screenshot_now(base + "_tray.png")
				_items_goto("porter")
		"porter":
			if since > 0.5:
				_items_ui(world).call("close_windows")
			var said: Dictionary = world.get("last_dialog")
			if _walker_met(world, lp, "questgiver", said):
				var wui: Node = hud.get("world_ui") as Node
				_result["porter"] = [str(said["name"]), (wui.call("dialog_options") as Array).size()]
				if (wui.call("dialog_options") as Array).is_empty() or not bool(wui.call("dialog_visible")):
					_finish(false, "the porter offers nothing")
					return
				_items_goto("errand")
		"errand":
			if since > 1.5:
				if base != "":
					_screenshot_now(base + "_porter.png")
				_items_goto("errand_close")
		"errand_close":
			if since > 0.5:
				(hud.get("world_ui") as Node).call("close_dialog")
				_items_goto("load")
		"load":
			var id: int = int((world.get("last_dialog") as Dictionary).get("npc_id", 0))
			var remotes: Dictionary = world.get("remotes")
			var load_id: String = _walker_carries(world, id)
			# (They may walk a stretch or two empty-handed, or go indoors: said as such, and no failure. The run keeps
			# ten seconds of its own time limit, and its --linger, for the rest.)
			if load_id != "" or not remotes.has(id) or since > 110.0 or _total_time > float(opts["timeout"]) - float(opts["linger"]) - 10.0:
				_result["load"] = load_id if load_id != "" else ("porter out of sight" if not remotes.has(id) else "none seen")
				_log("autotest: the porter's load: %s" % _result["load"])
				lp.set("goto_active", false)
				_items_goto("load_seen")
			elif (remotes[id] as RemoteEntity).position.distance_to(lp.position) > 4.0:
				_go(lp, (remotes[id] as RemoteEntity).position, 3.0)
			else:
				lp.set("goto_active", false)
		"load_seen":
			if since > 1.0:
				if base != "":
					_screenshot_now(base + "_load.png")
				_items_goto("laid")
		"laid":
			var lying: Array = (world.get("camp_stock") as Node).call("laid_loads")
			lying.sort_custom(func(a: Node3D, b: Node3D) -> bool: return a.position.distance_to(lp.position) < b.position.distance_to(lp.position))
			if since < 0.5:
				return
			_result["laid"] = lying.map(func(n: Node3D) -> String: return str(n.get_meta("visual")))
			if base == "" or since > 110.0 or _total_time > float(opts["timeout"]) - float(opts["linger"]) - 10.0:
				lp.set("goto_active", false)
				_items_goto("done")
			elif not lying.is_empty() and (lying[0] as Node3D).position.distance_to(lp.position) > 3.2:
				_go(lp, (lying[0] as Node3D).position, 2.5)
			elif not lying.is_empty():
				lp.set("goto_active", false)
				_log("autotest: set down in the city: %s, the nearest at %s" % [_result["laid"], (lying[0] as Node3D).position])
				var to: Vector3 = (lying[0] as Node3D).position - lp.position
				lp.set("yaw", atan2(-to.x, -to.z) + 0.6)  # (to one side of us in the picture, not behind us)
				_items_goto("laid_seen")
		"laid_seen":
			if since > 1.0:
				_screenshot_now(base + "_laid.png")
				_items_goto("done")
		"done":
			if since > 0.5:
				_phase = "report"
				_capture_and_report()


# ------------------------------------------------------------------------------ mounts for sale (Phase 50)

func _rail_run(world: Node, lp: Node3D) -> void:
	var where: PackedStringArray = str(opts["rail"]).split(",")
	if where.size() != 3:
		_finish(false, "--rail wants ZONE,X,Z")
		return
	var since: float = _state_time - _items_t
	var base: String = str(opts["screenshot"]).get_basename()
	if since > 40.0:
		_finish(false, "rail run stuck at step '%s' (is the account a game master's?)" % _items_step)
		return
	match _items_step:
		"settle":
			if since > 2.0:
				(world.get("chat") as Node).call("say", "/gm time 10")
				(world.get("chat") as Node).call("say", "/gm tp %s %s %s" % [where[0], where[1], where[2]])
				_items_goto("look")
		"look":
			var near: RemoteEntity = null
			for r: RemoteEntity in (world.get("remotes") as Dictionary).values():
				if r.kind == RemoteEntity.KIND_NPC and r.class_id == "mount" and (near == null or r.position.distance_to(lp.position) < near.position.distance_to(lp.position)):
					near = r
			if near == null or since < 4.0:
				return
			var to: Vector3 = near.position - lp.position
			lp.set("yaw", atan2(-to.x, -to.z))
			var goods: Dictionary = world.get("last_vendor")
			if goods.is_empty():
				if _state_time >= _next_kick:
					_next_kick = _state_time + 1.5
					world.call("set_target", near.entity_id)
					world.call_deferred("interact")
				return
			var asked: String = str(near.display_name)
			for e: Variant in goods["entries"] as Array:
				if str((e as Dictionary)["item_id"]).begins_with(asked.to_lower()):
					_result["rail"] = [asked, str(goods["name"]), str((e as Dictionary)["item_id"])]
			if not _result.has("rail"):
				_finish(false, "%s opened %s's goods, and is not among them" % [asked, str(goods["name"])])
				return
			_items_goto("window")
		"window":
			if since > 1.5:
				if base != "":
					_screenshot_now(base + "_window.png")
				_items_goto("close")
		"close":
			if since > 0.5:
				_items_ui(world).call("close_windows")
				_items_goto("closed")
		"closed":
			if since > 1.0:
				if base != "":
					_screenshot_now(base + "_rail.png")
				_items_goto("done")
		"done":
			if since > 0.5:
				_phase = "report"
				_capture_and_report()


# ------------------------------------------------------------------------------ at the tray (Phase 51)

var _tray_sent: int = 0
var _tray_follow_at: float = 0.0


func _tray_buy_run(world: Node, lp: Node3D) -> void:
	var where: PackedStringArray = str(opts["tray-buy"]).split(",")
	if where.size() != 3:
		_finish(false, "--tray-buy wants ZONE,X,Z")
		return
	var since: float = _state_time - _items_t
	var chat: Node = world.get("chat") as Node
	var orders: Array[String] = ["/gm time 10", "/gm tp %s %s %s" % [where[0], where[1], where[2]]]
	if _tray_sent < orders.size():
		if since > 1.5 * float(_tray_sent + 1):
			chat.call("say", orders[_tray_sent])
			_tray_sent += 1
		return
	if _items_step == "done":
		return  # (reporting in a moment)
	if _total_time > float(opts["timeout"]) - float(opts["linger"]) - 10.0:  # (time left to report, and linger)
		_finish(false, "no townsperson bought at the tray in %.0f s (is the account a game master's?)" % _total_time)
		return
	if str((world.get("info") as Dictionary).get("zone_id", "")) != where[0] or since < 4.0:
		return
	var hawker: RemoteEntity = null
	for r: RemoteEntity in (world.get("remotes") as Dictionary).values():
		if r.kind == RemoteEntity.KIND_MOB and r.carry == "carry_tray":
			hawker = r
	if hawker == null:
		return
	var to: Vector3 = hawker.position - lp.position
	lp.set("yaw", atan2(-to.x, -to.z))
	# Keep near them (a few metres off, on the side we stand), wherever their round takes them.
	if Vector2(to.x, to.z).length() > 9.0 and _state_time >= _tray_follow_at:
		_tray_follow_at = _state_time + 6.0
		var off: Vector2 = Vector2(-to.x, -to.z).normalized() * 5.0
		chat.call("say", "/gm tp %s %.1f %.1f" % [where[0], hawker.position.x + off.x, hawker.position.z + off.y])
		return
	for r: RemoteEntity in (world.get("remotes") as Dictionary).values():
		if r == hawker or r.kind != RemoteEntity.KIND_MOB or not r.carry.begins_with("ware_") or r.position.distance_to(hawker.position) > 4.0:
			continue
		if _walker_carries(world, r.entity_id) != r.carry:
			continue  # (told, but not yet in its hands)
		_result["tray_buy"] = [r.display_name, r.carry, hawker.display_name]
		_log("autotest: at %.0f s %s bought %s from %s" % [_total_time, r.display_name, r.carry, hawker.display_name])
		if str(opts["screenshot"]) != "":
			_screenshot_soon(str(opts["screenshot"]).get_basename() + "_bought.png", 0.3)
		_items_goto("done")
		get_tree().create_timer(2.0).timeout.connect(func() -> void:
			_phase = "report"
			_capture_and_report())
		return


# ------------------------------------------------------------------------------ a word in passing (Phase 52)

var _talk_sent: int = 0
var _talk_pair: Array[int] = []  # the two townsfolk standing together we watch (entity ids)
var _talk_follow_at: float = 0.0
var _talk_seen: int = 0  # bubbles looked at so far (world.bubbles_shown)
var _talk_lines: Array[String] = []
var _talk_spoke: Dictionary = {}  # entity id -> lines said since we began watching them
var _talk_faced: bool = false  # seen face to face as one of them gestured


func _town_talk_run(world: Node, lp: Node3D) -> void:
	var where: PackedStringArray = str(opts["town-talk"]).split(",")
	if where.size() != 3:
		_finish(false, "--town-talk wants ZONE,X,Z")
		return
	var since: float = _state_time - _items_t
	var chat: Node = world.get("chat") as Node
	var orders: Array[String] = ["/gm time 10", "/gm tp %s %s %s" % [where[0], where[1], where[2]]]
	if _talk_sent < orders.size():
		if since > 1.5 * float(_talk_sent + 1):
			chat.call("say", orders[_talk_sent])
			_talk_sent += 1
		return
	if _items_step == "done":
		return  # (reporting in a moment)
	if _total_time > float(opts["timeout"]) - float(opts["linger"]) - 10.0:  # (time left to report, and linger)
		_finish(false, "no two townsfolk stopped for a word in %.0f s (is the account a game master's?)" % _total_time)
		return
	if str((world.get("info") as Dictionary).get("zone_id", "")) != where[0] or since < 4.0:
		return
	var remotes: Dictionary = world.get("remotes") as Dictionary
	var folk: Array[RemoteEntity] = []
	for r: RemoteEntity in remotes.values():
		if r.kind == RemoteEntity.KIND_MOB and r.is_civilian() and r.is_alive() and r.carry != "carry_tray":  # (a hawker serving is no talk)
			folk.append(r)
	# The two we watch, while they stand together; else any two townsfolk standing within a stride of each other.
	var a: RemoteEntity = remotes.get(_talk_pair[0], null) as RemoteEntity if _talk_pair.size() == 2 else null
	var b: RemoteEntity = remotes.get(_talk_pair[1], null) as RemoteEntity if _talk_pair.size() == 2 else null
	if a == null or b == null or a.position.distance_to(b.position) > 2.5:
		_talk_pair.clear()
		_talk_spoke.clear()
		_talk_lines.clear()
		_talk_faced = false
		a = null
		b = null
		for i: int in range(folk.size()):
			for j: int in range(i + 1, folk.size()):
				if folk[i].position.distance_to(folk[j].position) < 2.2:
					a = folk[i]
					b = folk[j]
		if a == null:
			return
		_talk_pair = [a.entity_id, b.entity_id]
		_talk_seen = int(world.get("bubbles_shown"))
		_log("autotest: at %.0f s %s and %s stand together" % [_total_time, a.display_name, b.display_name])
	# Stand a few metres off them, to hear them.
	var mid: Vector3 = (a.position + b.position) * 0.5
	var to: Vector3 = mid - lp.position
	lp.set("yaw", atan2(-to.x, -to.z))
	if Vector2(to.x, to.z).length() > 9.0 and _state_time >= _talk_follow_at:
		_talk_follow_at = _state_time + 6.0
		var off: Vector2 = Vector2(-to.x, -to.z).normalized() * 5.0
		chat.call("say", "/gm tp %s %.1f %.1f" % [where[0], mid.x + off.x, mid.z + off.y])
		return
	# What they say (the bubbles over them), whether they face each other, and whether the one speaking gestures.
	var seen: Array = world.get("bubbles_seen") as Array
	var shown: int = int(world.get("bubbles_shown"))
	# The ones gone up since we last looked: the last of the list (which keeps only the last 20).
	for k: int in range(maxi(0, seen.size() - (shown - _talk_seen)), seen.size()):
		var who: int = int((seen[k] as Array)[2])
		if who == a.entity_id or who == b.entity_id:
			_talk_spoke[who] = int(_talk_spoke.get(who, 0)) + 1
			_talk_lines.append(str((seen[k] as Array)[1]))
	_talk_seen = shown
	var facing: Callable = func(x: RemoteEntity, y: RemoteEntity) -> bool:
		var d: Vector3 = y.position - x.position
		return absf(wrapf(x.rotation.y - atan2(-d.x, -d.z), -PI, PI)) < deg_to_rad(25.0)
	# Face to face while one of them talks, its hand up, at the same moment.
	var gesturing: bool = [a, b].any(func(r: RemoteEntity) -> bool: return r.visual != null and r.visual.talk_amount() > 0.9)
	_talk_faced = _talk_faced or (facing.call(a, b) and facing.call(b, a) and gesturing)
	if _talk_spoke.size() == 2 and _talk_lines.size() >= 3 and _talk_faced:
		_result["town_talk"] = [a.display_name, b.display_name, _talk_lines.duplicate()]
		_log("autotest: at %.0f s %s and %s talked: %s" % [_total_time, a.display_name, b.display_name, " / ".join(_talk_lines)])
		if str(opts["screenshot"]) != "":
			_screenshot_soon(str(opts["screenshot"]).get_basename() + "_talking.png", 0.2)
		_items_goto("done")
		get_tree().create_timer(2.0).timeout.connect(func() -> void:
			_phase = "report"
			_capture_and_report())


# ------------------------------------------------------------------------------ seeing to the animals (Phase 54)

var _stable_sent: int = 0
var _stable_seen: Dictionary = {}  # "pour" / "brush" -> true, once seen; Phase 56: "drink" / "brushed", a mount's answer
var _stable_at: float = 0.0
var _stable_hold: float = 0.0  # Phase 56: looking at a mount till then, for its screenshot


func _stable_run(world: Node, lp: Node3D) -> void:
	var where: PackedStringArray = str(opts["stable"]).split(",")
	if where.size() != 3:
		_finish(false, "--stable wants ZONE,X,Z")
		return
	var since: float = _state_time - _items_t
	var chat: Node = world.get("chat") as Node
	var orders: Array[String] = ["/gm time 10", "/gm tp %s %s %s" % [where[0], where[1], where[2]]]
	if _stable_sent < orders.size():
		if since > 1.5 * float(_stable_sent + 1):
			chat.call("say", orders[_stable_sent])
			_stable_sent += 1
		return
	if _items_step == "done":
		return  # (reporting in a moment)
	if _total_time > float(opts["timeout"]) - float(opts["linger"]) - 10.0:
		_finish(false, "the groom was not seen at both its tasks, and a mount at both of its own, in %.0f s (seen %s; is the account a game master's?)" % [_total_time, _stable_seen.keys()])
		return
	if str((world.get("info") as Dictionary).get("zone_id", "")) != where[0] or since < 4.0:
		return
	var groom: RemoteEntity = null
	for r: RemoteEntity in (world.get("remotes") as Dictionary).values():
		if r.kind == RemoteEntity.KIND_MOB and r.is_alive() and r.is_civilian() and r.carry in ["carry_bucket", "carry_brush"]:
			groom = r
	if groom == null:
		return
	if _state_time < _stable_hold:
		return
	# Phase 56: a mount drinks once the groom has watered it, and is brushed: look at it till its picture is taken.
	for r: RemoteEntity in (world.get("remotes") as Dictionary).values():
		if r.visual == null or r.visual.manners == null or r.position.distance_to(lp.position) > 12.0:
			continue
		var does: String = "drink" if r.visual.manners.dip() >= 1.0 else "brushed" if r.visual.manners.mode == RailManners.Mode.BRUSHED else ""
		if does == "" or _stable_seen.has(does):
			continue
		_stable_seen[does] = r.display_name
		_stable_hold = _state_time + 1.5
		var at: Vector3 = r.position - lp.position
		lp.set("yaw", atan2(-at.x, -at.z))
		_log("autotest: at %.0f s %s: %s" % [_total_time, r.display_name, does])
		if str(opts["screenshot"]) != "":
			_screenshot_soon(str(opts["screenshot"]).get_basename() + "_%s.png" % does, 1.2)
		_stable_done()
		return
	# Stand off on the road side of it (the pen behind it), looking at it.
	var off: Vector3 = Vector3(float(where[1]), 0.0, float(where[2])) - groom.position
	off.y = 0.0
	off = off.normalized() * 4.5 if off.length() > 0.1 else Vector3(0.0, 0.0, -4.5)
	if lp.position.distance_to(groom.position) > 8.0 and _state_time >= _stable_at:
		_stable_at = _state_time + 4.0
		chat.call("say", "/gm tp %s %.1f %.1f" % [where[0], groom.position.x + off.x, groom.position.z + off.z])
		return
	var to: Vector3 = groom.position - lp.position
	lp.set("yaw", atan2(-to.x, -to.z))
	var cv: CharacterVisual = groom.visual
	if cv == null or not groom.is_working() or not cv.busy or not cv.attached.has("carry"):
		return
	# At a trough or a mount (not the butt, nor the stand): a mount at the rail within 3.5 m.
	var by_mount: bool = false
	for r: RemoteEntity in (world.get("remotes") as Dictionary).values():
		if r.kind == RemoteEntity.KIND_NPC and r.class_id == "mount" and r.position.distance_to(groom.position) < 3.5:
			by_mount = true
	if not by_mount:
		return
	var task: String = "pour" if groom.carry == "carry_bucket" else "brush"
	if _stable_seen.has(task):
		return
	_stable_seen[task] = true
	_log("autotest: at %.0f s %s at work (%s)" % [_total_time, groom.display_name, task])
	if str(opts["screenshot"]) != "":
		_screenshot_soon(str(opts["screenshot"]).get_basename() + "_%s.png" % task, 1.2)
	_stable_done()


func _stable_done() -> void:
	if _stable_seen.size() < 4 or _items_step == "done":
		return
	_result["stable"] = _stable_seen.keys()
	_items_goto("done")
	get_tree().create_timer(3.0).timeout.connect(func() -> void:
		_phase = "report"
		_capture_and_report())


# ------------------------------------------------------------------------------ the city's trades, camp mornings, a mount at rest (Phase 58)

## What each tool in hand at work shows (models.json carry visuals of the smith and washer).
const TRADE_TASKS: Dictionary = {"carry_hammer": "hammer", "carry_tongs": "tongs", "carry_washboard": "scrub", "carry_linen": "hang"}
var _p58_sent: int = 0
var _p58_seen: Dictionary = {}
var _p58_hold: float = 0.0
var _p58_awake: Dictionary = {}  # (the morning) entity id -> true: seen up and about at night
var _p58_nodder: int = 0
var _p58_dawn: bool = false
var _p58_at: float = 0.0


## Sends `orders` one at a time, 1.5 s apart; true once all are sent and we have been in ZONE a moment.
func _p58_orders(world: Node, orders: Array[String], zone: String) -> bool:
	var since: float = _state_time - _items_t
	if _p58_sent < orders.size():
		if since > 1.5 * float(_p58_sent + 1):
			(world.get("chat") as Node).call("say", orders[_p58_sent])
			_p58_sent += 1
		return false
	return str((world.get("info") as Dictionary).get("zone_id", "")) == zone and since > 1.5 * float(orders.size()) + 4.0


func _p58_seen_now(what: String, who: String, lp: Node3D, at: Vector3, shot: String, after: float = 1.2) -> void:
	_p58_seen[what] = who
	_p58_hold = _state_time + 1.5
	var to: Vector3 = at - lp.position
	lp.set("yaw", atan2(-to.x, -to.z))
	_log("autotest: at %.0f s %s: %s" % [_total_time, who, what])
	if str(opts["screenshot"]) != "" and shot != "":
		_screenshot_soon(str(opts["screenshot"]).get_basename() + "_%s.png" % shot, after)


func _p58_done(key: String, need: int) -> void:
	if _p58_seen.size() < need or _items_step == "done":
		return
	_result[key] = _p58_seen
	_items_goto("done")
	get_tree().create_timer(3.0).timeout.connect(func() -> void:
		_phase = "report"
		_capture_and_report())


## Phase 59: a bounty board and its clerk's chest.
const BOARD_SEALS: Dictionary = {"redrock": "copper", "hollowpine": "copper", "gloomfen": "copper", "steppe": "silver", "frostveil": "silver",
	"cinderspire": "silver", "ashen": "gold", "stormcrown": "gold"}
var _bounty_id: String = ""
var _bounty_pick: String = ""
var _bounty_seals: int = 0  # carried before the trade


func _first_option(wui: Node, prefix: String) -> String:
	if bool(wui.call("dialog_visible")):
		for o: Variant in wui.call("dialog_options"):
			if str((o as Dictionary)["key"]).begins_with(prefix):
				return str((o as Dictionary)["key"])
	return ""


func _items_held(world: Node, item: String) -> int:
	var n: int = 0
	for it: Variant in (world.get("hud") as Node).get("inventory_items"):
		if str((it as Dictionary)["item_id"]) == item:
			n += int((it as Dictionary)["count"])
	return n


func _bounty_run(world: Node, lp: Node3D) -> void:
	var want: PackedStringArray = str(opts["bounty"]).split(",")
	if want.size() != 3 or not BOARD_SEALS.has(want[2]):
		_finish(false, "--bounty wants ZONE,CLERK,BOARD")
		return
	var wui: Node = (world.get("hud") as Node).get("world_ui") as Node
	var since: float = _state_time - _items_t
	var trade: String = "seals_" + want[2]
	if since > 40.0 and _items_step != "done":
		_finish(false, "bounty run stuck at step '%s'" % _items_step)
		return
	match _items_step:
		"settle":
			# Beside the outpost's fire (tools/gen_world.py OUTPOSTS).
			var at: String = "-50 4" if want[2] == "hollowpine" else ("-200 154" if want[2] == "ashen" else "0 4")
			if _p58_orders(world, ["/gm setlevel 60", "/gm item bounty_seal_%s 8" % BOARD_SEALS[want[2]], "/gm tp %s %s" % [want[0], at]], want[0]):
				_items_goto("walk")
		"walk":
			_walk_to_npc(world, lp, "questgiver", want[1], "board")
		"board":
			_bounty_id = _first_option(wui, "offer:bounty_").trim_prefix("offer:")
			if _bounty_id != "" and since > 1.0:
				_result["bounties_up"] = (wui.call("dialog_options") as Array).filter(func(o: Variant) -> bool: return str((o as Dictionary)["key"]).begins_with("offer:bounty_")).size()
				_screenshot_soon(str(opts["screenshot"]).get_basename() + "_board.png", 0.1)
				_items_goto("offer")
		"offer":
			if since > 1.0 and not _dialog_has(wui, "accept:" + _bounty_id):
				wui.call("choose", "offer:" + _bounty_id)
				_items_goto("accept")
		"accept":
			if _dialog_has(wui, "accept:" + _bounty_id):
				wui.call("choose", "accept:" + _bounty_id)
				_items_goto("taken")
		"taken":
			if _journal_has(world, _bounty_id):
				_log("autotest: bounty in the journal: " + _bounty_id)
				_bounty_seals = _items_held(world, "bounty_seal_" + str(BOARD_SEALS[want[2]]))
				wui.call("choose", "accept:" + trade)
				_items_goto("trade")
		"trade":
			if _dialog_has(wui, "complete:" + trade):
				wui.call("choose", "complete:" + trade)
				_items_goto("choice")
		"choice":
			# One we do not have yet: there can be only one of each, and holding it already would prove nothing.
			_bounty_pick = ""
			for o: Variant in wui.call("dialog_options") if bool(wui.call("dialog_visible")) else []:
				var k: String = str((o as Dictionary)["key"])
				if _bounty_pick == "" and k.begins_with("choose:" + trade) and _items_held(world, k.get_slice(":", 2)) == 0:
					_bounty_pick = k
			if _bounty_pick != "" and since > 1.0:
				_screenshot_soon(str(opts["screenshot"]).get_basename() + "_choice.png", 0.1)
				_items_goto("pick")
		"pick":
			if since > 1.0:
				wui.call("choose", _bounty_pick)
				_items_goto("paid")
		"paid":
			var item: String = _bounty_pick.get_slice(":", 2)
			if _items_held(world, item) == 1 and _items_held(world, "bounty_seal_" + str(BOARD_SEALS[want[2]])) == _bounty_seals - 8:
				_result["bounty"] = {"taken": _bounty_id, "reward": item}
				_log("autotest: %s taken, %s chosen" % [_bounty_id, item])
				_items_goto("done")
				_phase = "report"
				_capture_and_report()


## Phase 65: --event ID,LEVEL (an admin): has the event called, sees the call, takes the way there, sees people gather and
## the event begin, looks at its first creature or shard, then has it ended and sees that told.
func _event_run(world: Node, lp: Node3D) -> void:
	var want: PackedStringArray = str(opts["event"]).split(",")
	if want.size() != 2:
		_finish(false, "--event wants ID,LEVEL")
		return
	var ui: Node = (world.get("hud") as Node).get("events") as Node
	var here: Dictionary = ui.get("here")
	var elsewhere: Dictionary = ui.get("elsewhere")
	var since: float = _state_time - _items_t
	if since > 60.0 and _items_step != "done":
		_finish(false, "world event run stuck at step '%s'" % _items_step)
		return
	var shot: Callable = func(what: String, after: float) -> void: _screenshot_soon(str(opts["screenshot"]).get_basename() + "_%s.png" % what, after)
	var from: String = "cragmouth" if want[0].contains("emberhold") else "emberhold"  # (called from another city)
	match _items_step:
		"settle":
			if _p58_orders(world, ["/gm tp %s 6 30" % from, "/gm time 11", "/gm setlevel " + want[1], "/gm event stop", "/gm event start " + want[0]], from):
				_items_goto("called")
		"called":
			if str(elsewhere.get("id", "")) == want[0] and bool(ui.call("showing")) and not bool(ui.call("shows_here")):
				_result["call"] = str(ui.call("shown_text"))
				shot.call("call", 0.2)
				_items_goto("go")
		"go":
			if since > 1.0:
				if not (ui.get("_go") as Button).visible:
					_finish(false, "no way to the event from this city")
					return
				(ui.get("_go") as Button).pressed.emit()
				_items_goto("ride")
		"ride":
			if str(here.get("id", "")) == want[0]:
				_result["muster"] = str(ui.call("shown_text"))
				shot.call("muster", 2.5)
				_items_goto("muster")
		"muster":
			if since > 5.0:
				_p58_sent = 0
				_items_goto("again")
		"again":  # (nobody waits three minutes: called off, and started at once)
			if _p58_orders(world, ["/gm event stop", "/gm event start %s now" % want[0]], str(elsewhere.get("zone_id", ""))) and int(here.get("phase", 0)) == 2 and not (here["marks"] as Array).is_empty():
				_items_goto("on")
		"on":
			# Beside what it is about: a shard, whoever leads, or any raider; then a look at it.
			if int(here.get("kind", 0)) == 3 and since < 24.0:  # Phase 69: (they have a way to come to the gate)
				return
			var best: Dictionary = {}
			for m: Variant in here.get("marks", []):
				var md: Dictionary = m
				if best.is_empty() or (int(md["what"]) in [1, 2] and not int(best["what"]) in [1, 2]) or int(best["what"]) in [3, 4]:
					best = md
			if not best.is_empty():
				_event_at = Vector2(float(best["x"]), float(best["z"]))
				(world.get("chat") as Node).call("say", "/gm tp %s %d %d" % [str(elsewhere.get("zone_id", "")), roundi(_event_at.x + 9.0), roundi(_event_at.y + 9.0)])
				_items_goto("look")
		"look":
			var to: Vector3 = Vector3(_event_at.x, lp.position.y, _event_at.y) - lp.position
			lp.set("yaw", atan2(-to.x, -to.z))
			if since > 4.0:
				_result["running"] = str(ui.call("shown_text"))
				_result["marks"] = (here.get("marks", []) as Array).size()
				shot.call("on", 0.1)
				_items_goto("map")
		"map":
			if since > 1.5:
				(world.get("hud") as Node).get("world_ui").call("open_map")
				shot.call("map", 0.6)
				_items_goto("seen")
		"seen":
			if since > 2.0:
				(world.get("hud") as Node).call("close_windows")
				(world.get("chat") as Node).call("say", "/gm event stop")
				_items_goto("end")
		"end":
			if here.is_empty() and elsewhere.is_empty() and since > 0.5:  # (told off, it is gone from everywhere)
				_result["over"] = true
				_items_goto("done")
				_phase = "report"
				_capture_and_report()


var _event_at: Vector2 = Vector2.ZERO
var _delve_depth: int = 0
var _hall_next: String = ""
var _home_mouse: Vector2 = Vector2.ZERO


## Phase 66: --delve LEVEL (an admin): asks Emberhold's warden for the ways down, takes the first, sees the floor and what is
## wanted there, has it won and goes a floor deeper, leaves it, and has a look at one without lights. Phase 76: then one whose
## wards are to be broken, and an elder's: its door, and something out of its hoard.
func _delve_run(world: Node, lp: Node3D) -> void:
	var ui: Node = (world.get("hud") as Node).get("delves") as Node
	var st: Dictionary = ui.get("state")
	var info: Dictionary = world.get("info")
	var since: float = _state_time - _items_t
	if since > 60.0 and _items_step != "done":
		_finish(false, "delve run stuck at step '%s'" % _items_step)
		return
	if str(info.get("delve", "")) != "" and bool(world.get("layout_mismatch")):
		_finish(false, "the floor is not laid out as the server has it")
		return
	var shot: Callable = func(what: String, after: float) -> void:
		if str(opts["screenshot"]) != "":
			_screenshot_soon(str(opts["screenshot"]).get_basename() + "_%s.png" % what, after)
	var tell: Callable = func(text: String) -> void: (world.get("chat") as Node).call("say", text)
	match _items_step:
		"settle":
			if _p58_orders(world, ["/gm tp emberhold -4 32", "/gm setlevel " + str(opts["delve"])], "emberhold"):
				_items_goto("walk")
		"walk":
			_walk_to_npc(world, lp, "delver", "", "ways")
		"ways":
			if bool(ui.call("any_window_open")):
				var o: Dictionary = ui.get("offers")
				_result["ways"] = (o["ways"] as Array).map(func(w: Dictionary) -> String: return "%s (%s)" % [w["name"], ui.call("twist_text", w["twists"])])
				shot.call("warden", 0.4)
				_items_goto("choose")
		"choose":
			if since > 1.5:
				ui.call("choose_way", 0)
				_items_goto("down")
		"down":
			if str(info.get("delve", "")) != "" and int(st.get("phase", 0)) == 1:
				_result["floor"] = str(ui.call("shown_text"))
				_result["place"] = str(info["delve"])
				_delve_depth = int(st["depth"])  # (1, or one past the deepest they have seen)
				shot.call("floor", 3.0)
				_items_goto("map")
		"map":
			if since > 4.5:
				(world.get("hud") as Node).get("world_ui").call("open_map")
				shot.call("map", 0.6)
				_items_goto("win")
		"win":
			if since > 2.0:
				(world.get("hud") as Node).call("close_windows")
				tell.call("/gm delve win")
				_items_goto("won")
		"won":
			if int(st.get("phase", 0)) == 3 and since > 1.0:
				if not (ui.get("_deeper") as Button).visible:
					_finish(false, "no way deeper from a floor seen to its end")
					return
				_result["won"] = str(ui.call("shown_text"))
				shot.call("won", 0.3)
				_items_goto("deeper")
		"deeper":
			if since > 1.5:
				(ui.get("_deeper") as Button).pressed.emit()
				_items_goto("second")
		"second":
			if int(st.get("depth", 0)) == _delve_depth + 1 and since > 2.0:
				_result["second"] = str(ui.call("shown_text"))
				(ui.get("_leave") as Button).pressed.emit()
				_items_goto("out")
		"out":
			if str(info.get("zone_id", "")) == "emberhold" and since > 2.0:
				tell.call("/gm delve open 3 black_stockade lightless bursting")
				_items_goto("dark")
		"dark":
			if bool(info.get("dark", false)) and int(st.get("phase", 0)) == 1:
				shot.call("dark", 3.0)
				_items_goto("up")
		"up":
			if since > 4.5:
				(ui.get("_leave") as Button).pressed.emit()
				_items_goto("wards")
		"wards":
			if str(info.get("zone_id", "")) == "emberhold" and since > 1.0:
				tell.call("/gm delve open 3 whispering_chapel wards")
				_items_goto("ward")
		"ward":
			if int(st.get("goal", 0)) == 1 and int(st.get("phase", 0)) == 1 and since > 2.0:
				var w: Dictionary = (st["marks"] as Array)[0]
				_result["wards"] = str(ui.call("shown_text"))
				tell.call("/gm tp here %.1f %.1f" % [float(w["x"]), float(w["z"]) + 5.0])
				shot.call("ward", 2.0)
				_items_goto("ward_out")
		"ward_out":
			if since > 3.0:
				tell.call("/gm delve win")  # (they are about us: not in the middle of a fight)
				_items_goto("ward_up")
		"ward_up":
			if int(st.get("phase", 0)) == 3 and since > 8.0:
				(ui.get("_leave") as Button).pressed.emit()
				_leave_again = 3.0
				_items_goto("elder")
		"elder":
			if str(info.get("zone_id", "")) == "emberhold" and since > 1.0:
				tell.call("/gm delve open 5 red_muster")
				_items_goto("elder_door")
			elif since > _leave_again:  # (what they were struck with may outlast the fight, and nobody leaves in one: once more in a moment)
				_log("autotest: not let go yet, asking again")
				_leave_again = since + 3.0
				(ui.get("_leave") as Button).pressed.emit()
		"elder_door":
			if bool(st.get("elder", false)) and int(st.get("phase", 0)) == 1 and since > 2.0:
				if int(st["doors"]) != 3:
					_finish(false, "the doors of an elder's floor are not shut")
					return
				var shut: PackedFloat32Array = _elder_door(world)
				tell.call("/gm tp here %.1f %.1f" % [shut[0], shut[1]])
				_result["elder_doors"] = int(st["doors"])
				_items_goto("elder_seen")
		"elder_seen":
			if since > 1.0:
				lp.set("yaw", _elder_door(world)[2])
				shot.call("elder_door", 1.0)
				_items_goto("elder_win")
		"elder_win":
			if since > 2.5:
				tell.call("/gm delve win")
				_items_goto("hoard")
		"hoard":
			if int(st.get("hoard", 0)) == 1 and since > 4.0:
				if int(st["doors"]) != 0:
					_finish(false, "the doors did not open")
					return
				tell.call("/gm tp here %.1f %.1f" % [float(st["hoard_x"]) + 2.0, float(st["hoard_z"])])
				_items_goto("hoard_look")
		"hoard_look":
			if since > 2.0:
				(ui.get("_look") as Button).pressed.emit()
				_items_goto("hoard_take")
		"hoard_take":
			if (ui.get("_hoard_win") as Control).visible and since > 1.0:
				shot.call("hoard", 0.3)
				_result["hoard"] = (ui.get("_hoard_box") as Control).get_child_count()
				_items_goto("hoard_had")
		"hoard_had":
			if since > 1.0 and (ui.get("_hoard_win") as Control).visible:
				(((ui.get("_hoard_box") as Control).get_child(0) as Control).find_children("*", "Button", true, false)[0] as Button).pressed.emit()
				_items_goto("hoard_gone")
		"hoard_gone":
			if int(st.get("hoard", 0)) == 2 and since > 1.0:
				(ui.get("_leave") as Button).pressed.emit()
				_items_goto("end")
		"end":
			if str(info.get("zone_id", "")) == "emberhold" and since > 1.0 and int(lp.get("last_ack")) > 0:  # (the report asks for one)
				_result["delved"] = true
				_items_goto("done")
				_phase = "report"
				_capture_and_report()


## Phase 76: where to stand to see the keeper's door from the corridor, and which way to face: [x, z, yaw].
func _elder_door(world: Node) -> PackedFloat32Array:
	var d: RefCounted = (world.get("zone") as RefCounted).get("dungeon")
	var door: Dictionary = (d.call("doors") as Array)[0]
	var box: PackedFloat32Array = d.call("door_box", door)
	var out: Vector2 = [Vector2(0, -1), Vector2(1, 0), Vector2(0, 1), Vector2(-1, 0)][int(door["side"])]
	return PackedFloat32Array([box[0] + out.x * 6.0, box[1] + out.y * 6.0, atan2(out.x, out.y)])


## Phase 60: a creature's strikes: the first is walked out of, the second stood in.
var _strike_id: int = 0
var _strike_hits: int = 0  # combat lines naming the strike that landed on us, before this one
var _strike_shots: int = 0


func _strike_lines(world: Node, ability: String) -> int:
	var n: int = 0
	for l: Variant in (world.get("chat") as Node).get("combat_lines"):
		var line: String = str(l).to_lower()
		if line.contains(ability.to_lower()) and line.contains("you") and not line.contains("readies"):
			n += 1
	return n


## The nearest spot well clear of every area of `s`, or (`inside`) well within one.
func _clear_of(world: Node, s: Dictionary, from: Vector3, inside: bool = false) -> Vector3:
	var marks: Node = world.get("strike_marks") as Node
	for d: int in range(1, 60):
		for k: int in 24:
			var at: Vector3 = from + Vector3(cos(TAU * k / 24.0), 0.0, sin(TAU * k / 24.0)) * float(d) * 0.5
			var clear: bool = true
			var within: bool = true
			for off: Vector2 in [Vector2.ZERO, Vector2(0.8, 0), Vector2(-0.8, 0), Vector2(0, 0.8), Vector2(0, -0.8)]:
				var hit: bool = false
				for a: Variant in s["areas"]:
					hit = hit or bool(marks.call("contains", a, at.x + off.x, at.z + off.y))
				clear = clear and not hit
				within = within and hit
			if within if inside else clear:
				return at
	return from


func _strike_run(world: Node, lp: Node3D) -> void:
	var want: PackedStringArray = str(opts["strike"]).split(",")
	if want.size() != 4:
		_finish(false, "--strike wants ZONE,X,Z,MOB")
		return
	var since: float = _state_time - _items_t
	if since > 60.0 and _items_step != "done":
		_finish(false, "strike run stuck at step '%s'" % _items_step)
		return
	var marks: Node = world.get("strike_marks") as Node
	var s: Dictionary = {}  # the strike it is winding up, if any (others may be fighting near by)
	var sid: int = 0
	for id: Variant in (marks.get("strikes") as Dictionary):
		var each: Dictionary = (marks.get("strikes") as Dictionary)[id]
		if int(each["entity"]) == _items_npc:
			s = each
			sid = int(id)
	var shot: String = str(opts["screenshot"]).get_basename()
	if _result.has("strikes") and _items_step == "settle":  # (a new zone starts the steps afresh)
		_items_goto("finish")
	match _items_step:
		"settle":
			if _p58_orders(world, ["/gm setlevel 60", "/gm time 11", "/gm tp %s %s %s" % [want[0], want[1], want[2]], "/gm spawn %s" % want[3]], want[0]):
				_items_goto("attack")
		"attack":
			var boss: int = int(world.call("nearest", 1, func(r: Node3D) -> bool:
				return bool(r.call("is_alive")) and str(r.get("display_name")).to_lower() == want[3].replace("_", " "), 40.0))
			if boss != 0 and since > 1.0:
				_items_npc = boss
				world.call("set_target", boss)
				world.call("toggle_auto_attack")
				_items_goto("dodge")
		"finish":  # (nobody may leave the world in the middle of a fight)
			if str((world.get("info") as Dictionary).get("zone_id", "")) == "emberhold" and since > 3.0:
				_items_goto("done")
				_phase = "report"
				_capture_and_report()
		"dodge", "stand":
			var boss: RemoteEntity = (world.get("remotes") as Dictionary).get(_items_npc) as RemoteEntity
			if boss == null:
				_finish(false, "the creature is gone")
				return
			if boss.hp_pct < 100 and bool((world.get("stats") as Dictionary).get("auto_attack", false)) and _state_time >= _next_attack:
				_next_attack = _state_time + 1.0
				world.call("toggle_auto_attack")  # one blow is enough: it is to live through two strikes
			if s.is_empty():
				if _strike_id != 0 and not bool((marks.get("ended") as Dictionary).get(_strike_id, false)):
					_log("autotest: %s was called off: waiting for the next" % str(_result["strike"]))
					_strike_id = 0
				elif _strike_id != 0:  # it has landed
					var hit: bool = _strike_lines(world, str(_result["strike"])) > _strike_hits
					var dodged: bool = _items_step == "dodge"
					if since < 1.0 or (hit == dodged and since < 3.0):
						return
					if hit == dodged:
						_finish(false, "the strike %s" % ("hit us though we were clear of it" if hit else "missed us though we stood in it"))
						return
					_log("autotest: %s: %s" % [str(_result["strike"]), "walked out of" if dodged else "stood in, and hit"])
					_strike_id = 0
					if dodged:
						_items_goto("stand")
					else:
						_result["strikes"] = 2
						(world.get("chat") as Node).call("say", "/gm tp emberhold 0 0")
						_items_goto("finish")
				elif lp.position.distance_to(boss.position) > 4.0:
					_go(lp, boss.position, 3.0)
				else:
					lp.set("goto_active", false)
				return
			if _strike_id != sid:
				_strike_id = sid
				_strike_shots = 0
				_result["strike"] = str(s["ability"])
				_strike_hits = _strike_lines(world, str(s["ability"]))
				_log("autotest: %s readies %s (%.1f s)" % [boss.display_name, str(s["ability"]), float(s["warn"])])
			_items_t = _state_time
			var part: float = 1.0 - float(s["left"]) / float(s["warn"])
			if _strike_shots == 0 and part > 0.25:
				_strike_shots = 1
				if _items_step == "dodge" and str(opts["screenshot"]) != "":
					_screenshot_soon(shot + "_warned.png", 0.0)
			elif _strike_shots == 1 and _items_step == "stand" and part > 0.85:
				_strike_shots = 2
				if str(opts["screenshot"]) != "":
					_screenshot_soon(shot + "_lands.png", 0.05 + float(s["left"]))
			# (The picture first, then away: with a person's second to notice.)
			if _items_step == "dodge" and part > 0.28 and not (marks.call("over", lp.position.x, lp.position.z) as Dictionary).is_empty():
				_go(lp, _clear_of(world, s, lp.position), 0.3)
			elif _items_step == "stand" and (marks.call("over", lp.position.x, lp.position.z) as Dictionary).is_empty():
				_go(lp, _clear_of(world, s, lp.position, true), 0.3)  # (beside it is a ring's safe middle)
			elif part > 0.28:
				lp.set("goto_active", false)


var _stages_wanted: int = 0


## Phase 61: --fight-stages ZONE,X,Z,MOB,TITLE: a GM of level 60 fights a boss of a lower level through every stage of its
## fight, earns the title for it, chooses it in the journal and sees it there as theirs.
func _fight_stages_run(world: Node, lp: Node3D) -> void:
	var want: PackedStringArray = str(opts["fight-stages"]).split(",")
	if want.size() != 5:
		_finish(false, "--fight-stages wants ZONE,X,Z,MOB,TITLE")
		return
	var since: float = _state_time - _items_t
	if since > (float(opts["timeout"]) if _items_step == "fight" else 60.0) and _items_step != "done":
		_finish(false, "fight-stages run stuck at step '%s'" % _items_step)
		return
	var shot: String = str(opts["screenshot"]).get_basename() if str(opts["screenshot"]) != "" else ""
	var seen: Array = _result.get_or_add("stages", []) as Array
	var titles: Dictionary = world.get("title_list") as Dictionary
	var ui: Node = (world.get("hud") as Node).get("world_ui") as Node
	if not seen.is_empty() and _items_step == "settle":  # (a new zone starts the steps afresh)
		_items_goto("finish")
	match _items_step:
		"settle":
			if _p58_orders(world, ["/gm setlevel 60", "/gm time 11", "/gm tp %s %s %s" % [want[0], want[1], want[2]], "/gm spawn %s" % want[3]], want[0]):
				_items_goto("attack")
		"attack":
			var boss: int = int(world.call("nearest", 1, func(r: Node3D) -> bool:
				return bool(r.call("is_alive")) and str(r.get("display_name")).to_lower() == want[3].replace("_", " "), 40.0))
			if boss != 0 and since > 1.0:
				_items_npc = boss
				world.call("set_target", boss)
				world.call("toggle_auto_attack")
				_items_goto("fight")
		"fight":
			var st: Dictionary = (world.get("fight_stages") as Dictionary).get(_items_npc, {}) as Dictionary
			if not st.is_empty() and not (str(((world.get("hud") as Node).get("_target_stage") as Label).text) == "" and since < 3.0) and not int(st["stage"]) in seen:
				seen.append(int(st["stage"]))
				var line: String = str(((world.get("hud") as Node).get("_target_stage") as Label).text)
				_log("autotest: %s" % line)
				_result["stage_line"] = line
				var marks: Array = st["marks"] as Array
				_stages_wanted = marks.size() + 1
				var name_now: String = str((marks[int(st["stage"]) - 2] as Dictionary)["name"]) if int(st["stage"]) > 1 else ""
				if (name_now != "" and not line.contains(name_now)) or not line.begins_with("Stage %d of %d" % [int(st["stage"]), _stages_wanted]):
					_finish(false, "stage %d is shown as '%s'" % [int(st["stage"]), line])
					return
				if shot != "":
					_screenshot_soon("%s_stage%d.png" % [shot, int(st["stage"])], 0.6)
			var b: RemoteEntity = (world.get("remotes") as Dictionary).get(_items_npc) as RemoteEntity
			if b == null or not b.is_alive():
				lp.set("goto_active", false)
				if _stages_wanted < 2 or seen.size() != _stages_wanted:
					_finish(false, "saw stages %s of %d before it fell" % [seen, _stages_wanted])
					return
				_items_goto("earned")
			elif lp.position.distance_to(b.position) > 4.0:
				_go(lp, b.position, 3.0)
			else:
				lp.set("goto_active", false)
				var to: Vector3 = b.position - lp.position
				lp.set("yaw", atan2(-to.x, -to.z))
		"earned":
			if (titles.get("titles", []) as Array).any(func(t: Dictionary) -> bool: return str(t["id"]) == want[4] and bool(t["earned"])):
				ui.call("toggle_journal")
				var tabs: TabContainer = ui.get("_journal_tabs") as TabContainer
				tabs.current_tab = tabs.get_node("Titles").get_index()
				if not (tabs.get_node("Titles") as Control).is_visible_in_tree():
					_finish(false, "the journal does not show its titles")
					return
				((ui.get("_title_list") as Node).get_node("Title_" + want[4]) as Button).pressed.emit()
				_items_goto("chosen")
		"chosen":
			if str(titles.get("chosen", "")) == want[4] and since > 1.0:
				_result["title"] = want[4]
				if shot != "":
					_screenshot_soon(shot + "_titles.png", 0.0)
				_items_goto("leave")
		"leave":
			if since > 1.5:
				(world.get("chat") as Node).call("say", "/who")
				(world.get("chat") as Node).call("say", "/gm tp emberhold 0 0")
				_items_goto("finish")
		"finish":  # (nobody may leave the world in the middle of a fight)
			if str((world.get("info") as Dictionary).get("zone_id", "")) == "emberhold" and since > 3.0:
				_items_goto("done")
				_phase = "report"
				_capture_and_report()


## Phase 62: --companions ZONE,X,Z,MOB,LEVEL: a GM of that level with coin hires three companions from Emberhold's recruiter through
## the real window, sends them at MOB in ZONE from their panel, sees it fall, has one wait, and sends them all home.
func _companions_run(world: Node, lp: Node3D) -> void:
	var want: PackedStringArray = str(opts["companions"]).split(",")
	if want.size() != 5:
		_finish(false, "--companions wants ZONE,X,Z,MOB,LEVEL")
		return
	var since: float = _state_time - _items_t
	if since > (150.0 if _items_step == "fight" else 60.0) and _items_step != "done":
		_finish(false, "companions run stuck at step '%s'" % _items_step)
		return
	var shot: String = str(opts["screenshot"]).get_basename() if str(opts["screenshot"]) != "" else ""
	var ui: Node = (world.get("hud") as Node).get("companions") as Node
	var ours: Array = ui.call("mine")
	var here: Array = ours.filter(func(c: Dictionary) -> bool: return int(c["state"]) == 0 and int(c["entity_id"]) != 0)
	var orders: Node = (ui.get("_panel") as Node).find_child("Orders", true, false)
	if _result.has("hired") and _items_step == "settle":  # (a new zone starts the steps afresh)
		_items_goto("finish" if _result.has("fell") else "travelled")
	match _items_step:
		"settle":
			if _p58_orders(world, ["/gm setlevel " + want[4], "/gm time 11", "/gm tp emberhold -2 39"], "emberhold"):
				if not ours.is_empty():  # (left from an earlier run)
					world.call("order_companions", 4, str((ours[0] as Dictionary)["id"]))
					_items_t += 1.0
				else:
					_items_goto("to_recruiter")
		"to_recruiter":
			_walk_to_npc(world, lp, "recruiter", "", "offered")
		"offered":
			if bool(ui.call("offers_visible")) and since > 1.0:
				var rows: Array = (ui.get("_offer_list") as Node).get_children()
				_result["offers"] = rows.size()
				if shot != "" and ours.is_empty():
					_screenshot_soon(shot + "_offers.png", 0.0)
				_items_goto("hire")
		"hire":
			if ours.size() >= 3:
				_items_goto("hired")
			elif since > 1.0 + 1.5 * float(ours.size()):
				var pick: int = [0, 2, 6][ours.size()]  # a shieldbearer, a mender, a bowhand
				var b: Button = ((ui.get("_offer_list") as Node).get_child(pick) as Node).find_children("*", "Button", true, false)[0]
				if not b.disabled:
					b.pressed.emit()
					_items_t = _state_time - 1.0 - 1.5 * float(ours.size())
					_items_t += 1.0
		"hired":
			if here.size() == 3 and since > 1.5:
				_result["hired"] = here.map(func(c: Dictionary) -> String: return str(c["name"]))
				_log("autotest: hired %s" % str(_result["hired"]))
				ui.call("close_windows")
				if shot != "":
					_screenshot_soon(shot + "_hired.png", 1.0)
				_items_goto("go")
		"go":
			if since > 3.0:
				(world.get("chat") as Node).call("say", "/gm tp %s %s %s" % [want[0], want[1], want[2]])
				_items_goto("travelled")
		"travelled":
			if str((world.get("info") as Dictionary).get("zone_id", "")) == want[0] and here.size() == 3 and since > 4.0:
				(world.get("chat") as Node).call("say", "/gm spawn %s" % want[3])
				_items_goto("send")
		"send":
			var foe: int = int(world.call("nearest", 1, func(r: Node3D) -> bool:
				return bool(r.call("is_prey")) and bool(r.call("is_alive")) and str(r.get("display_name")).to_lower().ends_with(want[3].replace("_", " ")), 40.0))
			if foe != 0 and since > 1.0:
				_items_npc = foe
				world.call("set_target", foe)
				(orders.get_child(0) as Button).pressed.emit()
				if shot != "":
					_screenshot_soon(shot + "_fight.png", 2.0)
				_items_goto("fight")
		"fight":
			var foe: RemoteEntity = (world.get("remotes") as Dictionary).get(_items_npc) as RemoteEntity
			var busy: int = ours.filter(func(c: Dictionary) -> bool: return int(c["target_id"]) == _items_npc).size()
			_result["fought"] = maxi(int(_result.get("fought", 0)), busy)
			if foe == null or not foe.is_alive():
				if int(_result["fought"]) < 3:
					_finish(false, "only %d of them went for it" % int(_result["fought"]))
					return
				_result["fell"] = foe == null or not foe.is_alive()
				world.call("_companion_command", "hold hale")
				_items_goto("hold")
			else:
				var to: Vector3 = foe.position - lp.position
				lp.set("yaw", atan2(-to.x, -to.z))
		"hold":
			var held: Array = ours.filter(func(c: Dictionary) -> bool: return int(c["mode"]) == 1).map(func(c: Dictionary) -> String: return str(c["name"]))
			if since > 1.5 and not held.is_empty():
				if held != ["Hale Brannock"]:
					_finish(false, "told Hale to wait, and these did: %s" % str(held))
					return
				_result["held"] = held
				if shot != "":
					_screenshot_soon(shot + "_after.png", 0.0)
				_items_goto("home")
		"home":
			if since > 1.5 and not ours.is_empty():
				world.call("order_companions", 4, str((ours[0] as Dictionary)["id"]))
				_items_t = _state_time - 0.5
			elif ours.is_empty():
				if not bool(ui.call("panel_visible")):
					_result["companions"] = _result["hired"]
				(world.get("chat") as Node).call("say", "/gm tp emberhold 0 0")
				_items_goto("finish")
		"finish":  # (nobody may leave the world in the middle of a fight)
			if str((world.get("info") as Dictionary).get("zone_id", "")) == "emberhold" and since > 14.0:
				_items_goto("done")
				_phase = "report"
				_capture_and_report()


var _friend_look: float = 0.0  # when to look for the next tusker
var _friend_had: int = 0  # keepsakes in the pack before the gift


## Phase 63: --friend ZONE,X,Z: a GM hires Garrick Thorne, sees to his errand with him in ZONE (tuskers, a few at a time), gives him
## a keepsake from the menu on his row, and reads the journal's deeds page. The character needs his fee and room in the pack for two.
func _friend_run(world: Node, lp: Node3D) -> void:
	var where: PackedStringArray = str(opts["friend"]).split(",")
	if where.size() != 3:
		_finish(false, "--friend wants ZONE,X,Z")
		return
	var since: float = _state_time - _items_t
	if since > (200.0 if _items_step == "errand" else 60.0) and _items_step != "done":
		_finish(false, "friend run stuck at step '%s'" % _items_step)
		return
	const WHO: String = "garrick_thorne"
	const GIFT: String = "keepsake_hawk_feather"
	var shot: String = str(opts["screenshot"]).get_basename() if str(opts["screenshot"]) != "" else ""
	var ui: Node = (world.get("hud") as Node).get("companions") as Node
	var journal_ui: Node = (world.get("hud") as Node).get("world_ui") as Node
	var ours: Array = ui.call("mine")
	var tie: Dictionary = (ui.get("ties") as Dictionary).get(WHO, {}) as Dictionary
	if _result.has("tie_at_first") and _items_step == "settle":  # (a new zone starts the steps afresh)
		_items_goto("finish" if _result.has("deeds") else "arrived")
	match _items_step:
		"settle":
			if _p58_orders(world, ["/gm setlevel 40", "/gm time 11", "/gm item " + GIFT, "/gm tp emberhold -2 39"], "emberhold"):
				if not ours.is_empty():  # (left from an earlier run)
					world.call("order_companions", 4, str((ours[0] as Dictionary)["id"]))
					_items_t += 1.0
				else:
					_items_goto("to_recruiter")
		"to_recruiter":
			_walk_to_npc(world, lp, "recruiter", "", "hire")
		"hire":
			if not tie.is_empty() and not ours.is_empty() and since > 1.5:
				_result["tie_at_first"] = "%d of %d" % [int(tie["have"]), int(tie["want"])]
				_log("autotest: hired %s, errand %s" % [WHO, str(_result["tie_at_first"])])
				ui.call("close_windows")
				(world.get("chat") as Node).call("say", "/gm tp %s %s %s" % [where[0], where[1], where[2]])
				_items_goto("arrived")
			elif bool(ui.call("offers_visible")) and ours.is_empty() and since > maxf(1.0, _friend_look):
				_friend_look = since + 5.0
				var people: Array = (ui.get("offers") as Dictionary)["people"] as Array
				for i: int in range(people.size()):
					if str((people[i] as Dictionary)["id"]) == WHO:
						((ui.get("_offer_list") as Node).get_child(i).find_children("*", "Button", true, false)[0] as Button).pressed.emit()
		"arrived":
			if str((world.get("info") as Dictionary).get("zone_id", "")) == where[0] and since > 5.0 and not ours.is_empty() and int((ours[0] as Dictionary)["entity_id"]) != 0:
				_items_npc = 0
				_friend_look = 0.0
				_result["friend_before"] = bool(tie.get("done", false))  # (a character from an earlier run has seen to the errand)
				_items_goto("errand")
		"errand":
			if bool(tie.get("done", false)):
				_result["errand"] = "%d of %d" % [int(tie["have"]), int(tie["want"])]
				_items_goto("friend")
				return
			if int(tie.get("have", 0)) >= 4 and not _result.has("on_the_way"):
				_result["on_the_way"] = "%d of %d" % [int(tie["have"]), int(tie["want"])]
				if shot != "":
					_screenshot_soon(shot + "_errand.png", 0.0)
			if since < _friend_look:
				return
			_friend_look = since + 1.0
			var foe: RemoteEntity = (world.get("remotes") as Dictionary).get(_items_npc) as RemoteEntity
			if _items_npc != 0 and foe != null and foe.is_alive():
				return
			_items_npc = int(world.call("nearest", 1, func(r: Node3D) -> bool: return bool(r.call("is_prey")) and bool(r.call("is_alive")) and str(r.get("display_name")).to_lower().contains("tusker"), 40.0))
			if _items_npc == 0:
				(world.get("chat") as Node).call("say", "/gm spawn tusker 3")
				_friend_look = since + 3.0
			else:
				world.call("set_target", _items_npc)
				world.call("order_companions", 0)
		"friend":
			if since > 14.0 and str(tie.get("keepsake", "")) != "":  # (from an earlier run: asked back first)
				world.call("give_keepsake", WHO, "")
				_items_goto("asked_back")
			elif since > 14.0:  # (the fight is over)
				_friend_had = int((world.get("hud") as Node).get("items").call("count_of", GIFT))
				var pop: PopupMenu = ((ui.get("_rows") as Node).get_child(0).find_child("Menu", true, false) as MenuButton).get_popup()
				(pop.get_parent() as MenuButton).about_to_popup.emit()
				for i: int in range(pop.item_count):
					if str(pop.get_item_metadata(i)) == GIFT:
						pop.id_pressed.emit(pop.get_item_id(i))
				_items_goto("given")
		"asked_back":
			if str(tie.get("keepsake", "")) == "":
				_result["taken_back"] = true
				_items_goto("friend")
		"given":
			if str(tie.get("keepsake", "")) == GIFT and int((world.get("hud") as Node).get("items").call("count_of", GIFT)) == _friend_had - 1:
				_result["friend"] = "%s, asks %d of %d" % [str(tie["keepsake"]), int(tie["fee"]), int(ui.get("fee"))]
				if shot != "":
					_screenshot_soon(shot + "_friend.png", 0.5)
				_items_goto("journal")
		"journal":
			if since > 2.0:
				if not bool(journal_ui.call("journal_visible")):
					journal_ui.call("toggle_journal")
				var tabs: TabContainer = journal_ui.get("_journal_tabs") as TabContainer
				tabs.current_tab = tabs.get_node("Deeds").get_index()
				_items_goto("deeds")
		"deeds":
			var list: Array = (world.get("deed_list") as Dictionary).get("deeds", []) as Array
			if not list.is_empty() and since > 1.5:
				var done: Array = list.filter(func(d: Dictionary) -> bool: return int(d["have"]) >= int(d["want"])).map(func(d: Dictionary) -> String: return str(d["id"]))
				if not (done.has("errands_1") and done.has("hires_1")):
					_finish(false, "an errand seen to and somebody hired, and the deeds say %s" % str(done))
					return
				_result["deeds"] = done
				if shot != "":
					_screenshot_soon(shot + "_deeds.png", 0.0)
				_items_goto("home")
		"home":
			if since > 1.5:
				world.call("order_companions", 4, WHO)
				(world.get("chat") as Node).call("say", "/gm tp emberhold 0 0")
				_items_goto("finish")
		"finish":
			if str((world.get("info") as Dictionary).get("zone_id", "")) == "emberhold" and since > 14.0:
				_items_goto("done")
				_phase = "report"
				_capture_and_report()


func _trades_run(world: Node, lp: Node3D) -> void:
	var where: PackedStringArray = str(opts["trades"]).split(",")
	if where.size() != 3:
		_finish(false, "--trades wants ZONE,X,Z")
		return
	if not _p58_orders(world, ["/gm time 10", "/gm tp %s %s %s" % [where[0], where[1], where[2]]], where[0]) or _items_step == "done":
		return
	if _total_time > float(opts["timeout"]) - float(opts["linger"]) - 10.0:
		_finish(false, "the smith and the washer were not seen at all four of their tasks in %.0f s (seen %s)" % [_total_time, _p58_seen.keys()])
		return
	if _state_time < _p58_hold:
		return
	# The one we still wait on (the smith first): stand off toward X,Z from it, looking at it.
	var smith_left: bool = not (_p58_seen.has("hammer") and _p58_seen.has("tongs"))
	var tools: Array = ["carry_hammer", "carry_tongs"] if smith_left else ["carry_washboard", "carry_linen", "carry_bucket"]
	for r: RemoteEntity in (world.get("remotes") as Dictionary).values():
		if r.kind != RemoteEntity.KIND_MOB or not r.is_alive() or not r.is_civilian() or not r.carry in tools:
			continue
		if r.carry == "carry_bucket" and r.position.distance_to(lp.position) > 30.0:
			continue  # (the groom's, at the stable)
		var off: Vector3 = Vector3(float(where[1]), 0.0, float(where[2])) - r.position
		off.y = 0.0
		off = off.normalized() * 4.0 if off.length() > 0.1 else Vector3(0.0, 0.0, -4.0)
		if lp.position.distance_to(r.position) > 7.0 and _state_time >= _p58_at:
			_p58_at = _state_time + 4.0
			(world.get("chat") as Node).call("say", "/gm tp %s %.1f %.1f" % [where[0], r.position.x + off.x, r.position.z + off.z])
			return
		var to: Vector3 = r.position - lp.position
		lp.set("yaw", atan2(-to.x, -to.z))
		break
	for r: RemoteEntity in (world.get("remotes") as Dictionary).values():
		if r.kind != RemoteEntity.KIND_MOB or not r.is_alive() or not r.is_civilian() or not TRADE_TASKS.has(r.carry) or not r.carry in tools:
			continue
		if r.position.distance_to(lp.position) > 7.5:
			continue  # (seen close up, for its picture)
		var cv: CharacterVisual = r.visual
		var task: String = str(TRADE_TASKS[r.carry])
		if _p58_seen.has(task) or cv == null or not r.is_working() or not cv.busy or not cv.attached.has("carry"):
			continue
		_p58_seen_now(task, r.display_name, lp, r.position, task)
		_p58_done("trades", 4)
		return


func _morning_run(world: Node, lp: Node3D) -> void:
	var where: PackedStringArray = str(opts["morning"]).split(",")
	if where.size() != 3:
		_finish(false, "--morning wants ZONE,X,Z")
		return
	var fire: Vector2 = Vector2(float(where[1]), float(where[2]))
	if not _p58_orders(world, ["/gm setlevel 60", "/gm time 2", "/gm tp %s %.1f %.1f" % [where[0], fire.x, fire.y - 10.0]], where[0]) or _items_step == "done":
		return
	if _total_time > float(opts["timeout"]) - float(opts["linger"]) - 10.0:
		_finish(false, "the camp's morning was not seen in %.0f s (seen %s)" % [_total_time, _p58_seen.keys()])
		return
	lp.set("yaw", PI)  # toward the fire (+Z)
	if _state_time >= _supper_told:  # (now and then, who is about the fire and how, for the log)
		_supper_told = _state_time + 10.0
		var folk: Array[String] = []
		for r: RemoteEntity in (world.get("remotes") as Dictionary).values():
			if r.kind == RemoteEntity.KIND_MOB and r.visual != null and Vector2(r.position.x, r.position.z).distance_to(fire) < 12.0:
				folk.append("%d%s doze %.1f stretch %.1f" % [r.entity_id, " sits" if (r.flags & RemoteEntity.FLAG_SITTING) != 0 else "", r.visual.dozed(), r.visual.stretching()])
		_log("autotest: at %.0f s (night %s) %s" % [_total_time, CharacterVisual.night, folk])
	if _state_time < _p58_hold:
		return
	for r: RemoteEntity in (world.get("remotes") as Dictionary).values():
		if r.kind != RemoteEntity.KIND_MOB or not r.is_alive() or r.visual == null or Vector2(r.position.x, r.position.z).distance_to(fire) > 8.0:
			continue
		var sits: bool = (r.flags & RemoteEntity.FLAG_SITTING) != 0
		if not _p58_dawn:
			if not sits:
				_p58_awake[r.entity_id] = true
			elif _p58_awake.has(r.entity_id) and r.visual.dozed() > 0.9 and not _p58_seen.has("nod"):
				_p58_nodder = r.entity_id
				_p58_seen_now("nod", r.display_name, lp, r.position, "nod")
				return
		if not _p58_dawn and r.entity_id == _p58_nodder and r.visual.started() > 0.0 and _p58_seen.has("nod") and not _p58_seen.has("start"):
			_p58_seen_now("start", r.display_name, lp, r.position, "")
			_p58_dawn = true
			_p58_at = _state_time
			(world.get("chat") as Node).call("say", "/gm time 6")
			return
		if _p58_dawn and _state_time > _p58_at + 2.0 and r.visual.stretching() > 0.8 and not _p58_seen.has("stretch"):
			_p58_seen_now("stretch", r.display_name, lp, r.position, "stretch")
			_p58_done("morning", 3)
			return


func _ride_still_run(world: Node, lp: Node3D) -> void:
	if not _p58_orders(world, ["/gm setlevel 60", "/gm time 10", "/gm item duskrunner_harness"], str((world.get("info") as Dictionary).get("zone_id", ""))):
		return
	if _items_step == "done":
		return
	if _total_time > float(opts["timeout"]) - float(opts["linger"]) - 10.0:
		_finish(false, "our mount was not seen to look about and shake itself in %.0f s (seen %s)" % [_total_time, _p58_seen.keys()])
		return
	var cv: CharacterVisual = lp.get("visual") as CharacterVisual
	var mount: CharacterVisual = cv.mount as CharacterVisual if cv != null else null
	if mount == null:
		if _state_time >= _p58_at:
			_p58_at = _state_time + 6.0
			var at: int = int(_items_ui(world).call("find_item", "duskrunner_harness", false))
			_log("autotest: at %.0f s mounting (the harness at %d)" % [_total_time, at])
			if at >= 0:
				world.call("use_item", at)
		return
	if mount.ridden_manners == null or _state_time < _p58_hold:
		return
	var front: Vector3 = lp.position + Basis(Vector3.UP, float(lp.get("yaw"))) * Vector3(0.0, 0.0, -2.0)
	if mount.ridden_manners.mode == RailManners.Mode.LOOK and not _p58_seen.has("look"):
		_p58_seen_now("look", "our mount", lp, front, "look")
	elif mount.ridden_manners.shaking() and not _p58_seen.has("shake"):
		_p58_seen_now("shake", "our mount", lp, front, "shake", 0.1)  # (a shake is over in under a second)
	_p58_done("ride_still", 2)


# ------------------------------------------------------------------------------ supper by the fire (Phase 55)

## What a camp leaves by its fire that some people make a supper of (social.json finds with a meal; the client has no copy).
const SUPPER_FOOD: Array = ["stock_game", "stock_game_large", "stock_fish", "stock_sack"]
var _supper_sent: int = 0
var _supper_night: bool = false
var _supper_seen: Dictionary = {}  # "cook" -> the cook visual, "eat" -> [name, portion]
var _supper_told: float = 0.0  # when we last logged what lies by the fire
var _breakfast: bool = false  # Phase 57: it is morning, and what we see now is breakfast


func _supper_run(world: Node, lp: Node3D) -> void:
	var where: PackedStringArray = str(opts["supper"]).split(",")
	if where.size() != 3:
		_finish(false, "--supper wants ZONE,X,Z")
		return
	var since: float = _state_time - _items_t
	var fire: Vector2 = Vector2(float(where[1]), float(where[2]))
	var chat: Node = world.get("chat") as Node
	var orders: Array[String] = ["/gm setlevel 60", "/gm time 16", "/gm tp %s %.1f %.1f" % [where[0], fire.x, fire.y - 10.0]]
	if _supper_sent < orders.size():
		if since > 1.5 * float(_supper_sent + 1):
			chat.call("say", orders[_supper_sent])
			_supper_sent += 1
		return
	if _items_step == "done":
		return  # (reporting in a moment)
	if _total_time > float(opts["timeout"]) - float(opts["linger"]) - 10.0:
		_finish(false, "supper was not seen cooked and eaten in %.0f s (night: %s, seen %s; is the account a game master's?)" % [_total_time, _supper_night, _supper_seen.keys()])
		return
	if str((world.get("info") as Dictionary).get("zone_id", "")) != where[0] or since < 4.0:
		return
	lp.set("yaw", PI)  # toward the fire (+Z)
	var stock: Node = world.get("camp_stock") as Node
	var piles: Array[Node] = stock.find_children("Pile_*", "Node3D", true, false)
	if _state_time >= _supper_told:  # (now and then, what lies there and who is about, for the log)
		_supper_told = _state_time + 30.0
		var by: Array[String] = []
		for n: Node in piles:
			var at: Vector3 = (n as Node3D).global_position
			if Vector2(at.x, at.z).distance_to(fire) < 10.0:
				by.append(str(n.get_meta("visual", "")))
		var folk: Array[String] = []
		for r: RemoteEntity in (world.get("remotes") as Dictionary).values():
			if r.kind == RemoteEntity.KIND_MOB and Vector2(r.position.x, r.position.z).distance_to(fire) < 40.0:
				folk.append("%s%s" % [r.display_name, (" (" + r.carry + ")") if r.carry != "" else ""])
		_log("autotest: at %.0f s by the fire %s; about: %s" % [_total_time, by, folk])
	if not _supper_night:
		for n: Node in piles:
			var at: Vector3 = (n as Node3D).global_position
			if str(n.get_meta("visual", "")) in SUPPER_FOOD and Vector2(at.x, at.z).distance_to(fire) < 7.0:
				_supper_night = true
				_log("autotest: at %.0f s %s lies by the fire: nightfall" % [_total_time, str(n.get_meta("visual", ""))])
				chat.call("say", "/gm time 21")
				return
		return
	for n: Node in piles:
		var at: Vector3 = (n as Node3D).global_position
		var v: String = str(n.get_meta("visual", ""))
		if _result.has("supper") and not _breakfast and v in ["stock_bundle", "stock_bundle_large", "stock_potted"] and Vector2(at.x, at.z).distance_to(fire) < 5.0:
			_log("autotest: at %.0f s supper is over, and %s is kept by the fire: morning" % [_total_time, v])
			_result["kept"] = v
			_breakfast = true
			_supper_seen.clear()
			if str(opts["screenshot"]) != "":
				_screenshot_soon(str(opts["screenshot"]).get_basename() + "_kept.png", 0.5)
			get_tree().create_timer(3.0).timeout.connect(func() -> void: chat.call("say", "/gm time 6"))
			return
		if _result.has("supper") and not _breakfast:
			continue  # (supper goes on)
		if v.begins_with("cook_") and Vector2(at.x, at.z).distance_to(fire) < 1.0 and not _supper_seen.has("cook"):
			_supper_seen["cook"] = v
			_log("autotest: at %.0f s cooking over the fire: %s" % [_total_time, v])
			if str(opts["screenshot"]) != "":
				_screenshot_soon(str(opts["screenshot"]).get_basename() + ("_warm.png" if _breakfast else "_cook.png"), 1.0)
	# (In the morning only once it has been warmed: a moment after supper someone may still have its supper in hand.)
	for r: RemoteEntity in (world.get("remotes") as Dictionary).values():
		if _supper_seen.has("eat") or (_result.has("supper") and not (_breakfast and _supper_seen.has("cook"))) or r.kind != RemoteEntity.KIND_MOB or Vector2(r.position.x, r.position.z).distance_to(fire) > 5.0:
			continue
		var cv: CharacterVisual = r.visual
		if cv == null or not r.carry.begins_with("portion_") or not cv.anim.sitting or not cv.busy or not cv.attached.has("carry"):
			continue
		_supper_seen["eat"] = [r.display_name, r.carry]
		_log("autotest: at %.0f s %s eats at its seat (%s)" % [_total_time, r.display_name, r.carry])
		if str(opts["screenshot"]) != "":
			_screenshot_soon(str(opts["screenshot"]).get_basename() + ("_morning.png" if _breakfast else "_eat.png"), 4.0 if _breakfast else 1.5)
	if _supper_seen.size() < 2:
		return
	_result["breakfast" if _breakfast else "supper"] = [_supper_seen["cook"], _supper_seen["eat"]]
	if str(opts["breakfast"]) == "true" and not _breakfast:
		_supper_seen.clear()
		return
	_items_goto("done")
	get_tree().create_timer(6.0 if _breakfast else 3.5).timeout.connect(func() -> void:
		_phase = "report"
		_capture_and_report())


# ------------------------------------------------------------------------------ talk of the town (Phase 53)

var _news_sent: int = 0
var _news_step: String = "find"  # find, fight, out, hail
var _news_name: String = ""  # the townsperson we stand by (its entity changes when it comes back out of doors)
var _news_at: float = 0.0
var _news_seen: int = 0  # bubbles looked at so far (world.bubbles_shown)


func _town_news_run(world: Node, lp: Node3D) -> void:
	var where: PackedStringArray = str(opts["town-news"]).split(",")
	if where.size() != 3:
		_finish(false, "--town-news wants ZONE,X,Z")
		return
	var since: float = _state_time - _items_t
	var chat: Node = world.get("chat") as Node
	# (Level 6: the brigand, level 5, still sets on us, and we last until the watch comes.)
	var orders: Array[String] = ["/gm setlevel 6", "/gm time 10", "/gm tp %s %s %s" % [where[0], where[1], where[2]]]
	if _news_sent < orders.size():
		if since > 1.5 * float(_news_sent + 1):
			chat.call("say", orders[_news_sent])
			_news_sent += 1
		return
	if _items_step == "done":
		return  # (reporting in a moment)
	if _total_time > float(opts["timeout"]) - float(opts["linger"]) - 10.0:
		_finish(false, "no townsperson told of the brigand in %.0f s (step %s; is the account a game master's?)" % [_total_time, _news_step])
		return
	if str((world.get("info") as Dictionary).get("zone_id", "")) != where[0] or since < 4.0:
		return
	var remotes: Dictionary = world.get("remotes") as Dictionary
	var folk: RemoteEntity = null
	var brigand: RemoteEntity = null
	for r: RemoteEntity in remotes.values():
		if r.kind != RemoteEntity.KIND_MOB or not r.is_alive():
			continue
		if r.display_name.contains("road brigand"):
			brigand = r
		elif r.is_civilian() and r.carry != "carry_tray" and r.service_role() == "" and (_news_name == "" or r.display_name == _news_name):  # (a porter's talk is its errands)
			if folk == null or r.position.distance_to(lp.position) < folk.position.distance_to(lp.position):
				folk = r
	match _news_step:
		"find":
			# The nearest townsperson about its errands: go and stand by it, and summon the brigand there.
			if folk == null or _state_time < _news_at:
				return
			if folk.position.distance_to(lp.position) > 5.0:
				_news_at = _state_time + 4.0
				chat.call("say", "/gm tp %s %.1f %.1f" % [where[0], folk.position.x + 2.0, folk.position.z + 2.0])
				return
			_news_name = folk.display_name
			chat.call("say", "/gm spawn road_brigand")
			_news_step = "fight"
			_news_at = _state_time + 3.0
			_log("autotest: at %.0f s a road brigand summoned by %s" % [_total_time, _news_name])
		"fight":
			# It runs indoors from the fight (out of sight), and the watch puts the brigand down.
			if _state_time < _news_at:
				return
			if folk == null and brigand == null:
				_news_step = "out"
				_log("autotest: at %.0f s %s went indoors and the brigand is down" % [_total_time, _news_name])
		"out":
			# Back out of its door: go to it.
			if folk == null:
				return
			chat.call("say", "/gm tp %s %.1f %.1f" % [where[0], folk.position.x + 2.0, folk.position.z + 2.0])
			_news_step = "hail"
			_news_at = _state_time + 3.0
			_news_seen = int(world.get("bubbles_shown"))
			_log("autotest: at %.0f s %s is back out" % [_total_time, _news_name])
		"hail":
			if folk == null:
				return
			if folk.position.distance_to(lp.position) > 6.0 and _state_time >= _news_at:
				_news_at = _state_time + 3.0
				chat.call("say", "/gm tp %s %.1f %.1f" % [where[0], folk.position.x + 2.0, folk.position.z + 2.0])
				return
			var to: Vector3 = folk.position - lp.position
			lp.set("yaw", atan2(-to.x, -to.z))
			var seen: Array = world.get("bubbles_seen") as Array
			var shown: int = int(world.get("bubbles_shown"))
			for k: int in range(maxi(0, seen.size() - (shown - _news_seen)), seen.size()):
				var line: String = str((seen[k] as Array)[1])
				if int((seen[k] as Array)[2]) == folk.entity_id and line.contains("road brigand"):
					_result["town_news"] = [_news_name, line]
					_log("autotest: at %.0f s %s told of it: %s" % [_total_time, _news_name, line])
					if str(opts["screenshot"]) != "":
						_screenshot_soon(str(opts["screenshot"]).get_basename() + "_news.png", 0.2)
					_items_goto("done")
					get_tree().create_timer(2.0).timeout.connect(func() -> void:
						_phase = "report"
						_capture_and_report())
					return
			_news_seen = shown
			if _state_time >= _news_at:  # (hail it again: it tells its news now and then)
				_news_at = _state_time + 3.5
				world.call("set_target", folk.entity_id)
				world.call("interact")


# ------------------------------------------------------------------------------ a camp's fireside (Phase 48)

var _camp_sent: int = 0
var _camp_uses: Array[String] = []
var _camp_seen_at: float = 0.0


func _camp_watch(world: Node, lp: Node3D) -> void:
	var where: PackedStringArray = str(opts["camp-watch"]).split(",")
	if where.size() < 3:
		_finish(false, "--camp-watch wants ZONE,X,Z[,HOUR]")
		return
	var since: float = _state_time - _items_t
	var fire: Vector2 = Vector2(float(where[1]), float(where[2]))
	var orders: Array[String] = ["/gm setlevel 60", "/gm time %s" % (where[3] if where.size() > 3 else "10"),
		"/gm tp %s %.1f %.1f" % [where[0], fire.x, fire.y - 10.0]]
	if _camp_sent < orders.size():
		if since > 1.5 * float(_camp_sent + 1):
			(world.get("chat") as Node).call("say", orders[_camp_sent])
			_camp_sent += 1
		return
	if str((world.get("info") as Dictionary).get("zone_id", "")) != where[0] or since < 4.0:
		if _total_time > float(opts["timeout"]) - 10.0:
			_finish(false, "never got to %s (is the account a game master's?)" % where[0])
		return
	lp.set("yaw", PI)  # toward the fire (+Z)
	var stock: Node = world.get("camp_stock") as Node
	var now: Dictionary = {}
	for r: RemoteEntity in (world.get("remotes") as Dictionary).values():
		if r.kind != RemoteEntity.KIND_MOB or Vector2(r.position.x, r.position.z).distance_to(fire) > 9.0:
			continue
		if r.carry == "carry_firewood" and Vector2(r.position.x, r.position.z).distance_to(fire) < 3.5:
			now["feed"] = r
		if r.is_working():
			now["work"] = r
		if r.visual.perched("sit") and r.visual.anim.sitting:
			now["sit"] = r
	for n: Node in stock.find_children("Fire_*", "Node3D", false, false):
		if Vector2((n as Node3D).position.x, (n as Node3D).position.z).distance_to(fire) < 2.0:
			now["high"] = n
	for what: String in now:
		if _camp_uses.has(what):
			continue
		_camp_uses.append(what)
		_camp_seen_at = _state_time
		_log("autotest: by the fire at %.0f s: %s (%s)" % [_total_time, what, (now[what] as Node).get("display_name") if what != "high" else "the fire"])
		if str(opts["screenshot"]) != "":
			_screenshot_soon(str(opts["screenshot"]).get_basename() + "_%s.png" % what, 0.8)
	_result["camp_uses"] = _camp_uses
	if _total_time > float(opts["timeout"]) - float(opts["linger"]) - 20.0 or (_camp_uses.size() >= 4 and _state_time - _camp_seen_at > 3.0):  # (its picture is taken by then)
		_phase = "report"
		_capture_and_report()


func _screenshot_soon(path: String, after: float) -> void:
	await get_tree().create_timer(after).timeout
	_screenshot_now(path)


# ------------------------------------------------------------------------------ tradeskills (Phase 13)

## Each city zone's supplier (tools/gen_crafts.py SUPPLIER_NAMES): a word of the name is enough to find them.
const CRAFT_SUPPLIERS: Dictionary = {"emberhold": "Hela", "thornwood": "Wren", "cragmouth": "Grumm"}


## The supplier of the zone the character is in (a returning character may be in another city than --city).
func _craft_supplier(world: Node) -> String:
	var zone_id: String = str((world.get("info") as Dictionary).get("zone_id", ""))
	return str(CRAFT_SUPPLIERS.get(zone_id, CRAFT_SUPPLIERS["emberhold"]))


func _hall_run(world: Node, lp: Node3D) -> void:
	var hud: Node = world.get("hud") as Node
	var ui: Node = hud.get("halls") as Node
	var info: Dictionary = world.get("info")
	var guild: Dictionary = world.get("guild_info")
	var since: float = _state_time - _items_t
	if since > 45.0 and _items_step != "done":
		_finish(false, "hall run stuck at step '%s'" % _items_step)
		return
	if str(info.get("hall", "")) != "" and bool(world.get("layout_mismatch")):
		_finish(false, "the hall is not laid out as the server has it")
		return
	var shot: Callable = func(what: String, after: float) -> void:
		if str(opts["screenshot"]) != "":
			_screenshot_soon(str(opts["screenshot"]).get_basename() + "_%s.png" % what, after)
	var tell: Callable = func(text: String) -> void: (world.get("chat") as Node).call("say", text)
	var crest: int = Crest.pack({"pattern": 8, "symbol": 0, "field": 4, "second": 1, "mark": 2})
	match _items_step:
		"settle":
			if _p58_orders(world, ["/gm tp emberhold 3 34.5", "/gm setlevel 40", "/guildcreate Hall Testers", "/gm item martial_back_t5"], "emberhold"):
				_items_goto("cloak")
		"cloak":
			if since > 1.0 and int(guild.get("guild_id", 0)) != 0:
				if str(guild.get("name", "")).to_lower() != "hall testers":  # (nobody's real guild is to be given halls and a crest)
					_finish(false, "the hall run's character is in a guild of its own: %s" % str(guild.get("name", "")))
					return
				var worn: Dictionary = lp.get("equipment") if lp.get("equipment") is Dictionary else {}
				if str(worn.get("back", "")) == "":
					world.call("use_item", int(_items_ui(world).call("find_item", "martial_back_t5", false)))
				_items_goto("walk")
		"walk":
			_walk_to_npc(world, lp, "steward", "", "steward")
		"steward":
			if bool(ui.call("any_window_open")) and since > 1.0:
				_result["next_hall"] = str((ui.get("state") as Dictionary)["next"])
				shot.call("steward", 0.3)
				_items_goto("sew")
		"sew":
			if since > 1.2:
				(ui.get("_tabs") as TabContainer).current_tab = 1
				for k: String in Crest.unpack(crest):
					ui.call("_design", k, Crest.unpack(crest)[k])
				if not (ui.get("_sew") as Button).disabled:
					(ui.get("_sew") as Button).pressed.emit()
				_items_goto("sewn")
		"sewn":
			if int(guild.get("crest", 0)) == crest and since > 1.0:
				var visual: Node = lp.get("visual")
				_result["crest_worn"] = int(visual.get("crest")) == crest and visual.find_child("Crest", true, false) != null
				shot.call("crest", 0.3)
				_items_goto("had")
		"had":
			if since > 1.0:
				tell.call("/gm hall set 1")
				tell.call("/gm hall trophy all")
				hud.call("close_windows")
				world.call_deferred("interact")
				_items_goto("trophies")
		"trophies":
			if bool(ui.call("any_window_open")) and since > 2.0 and str((ui.get("state") as Dictionary)["hall"]) == "lodge":
				(ui.get("_tabs") as TabContainer).current_tab = 2
				_result["trophies"] = ((ui.get("state") as Dictionary)["trophies"] as Array).size()
				shot.call("trophies", 0.4)
				_items_goto("go_in")
		"go_in":
			if since > 1.2:
				(ui.get("_go") as Button).pressed.emit()
				_items_goto("lodge")
		"lodge", "great_hall", "keep":
			var next: Dictionary = {"lodge": "great_hall", "great_hall": "keep"}
			if str(info.get("hall", "")) == _items_step and since > 2.0:
				var view: Node = world.get_node("HallView")
				var stand: Array = (view.get("state") as Dictionary).get("trophies", []) as Array
				_result["stand_" + _items_step] = stand.size()
				shot.call(_items_step, 0.5)
				_hall_next = str(next.get(_items_step, ""))
				_items_goto("seen")
		"seen":
			if since > 1.5:
				if _hall_next != "":
					tell.call("/gm hall set %d" % (2 if _hall_next == "great_hall" else 3))
					_items_goto(_hall_next)
				else:
					_home_n = 0
					_home_at = -9.0
					_items_goto("furnish")
		"furnish":  # Phase 86: a hall is furnished as a home is
			if _home_furnish(world, HALL_ROOM):
				_result["hall_pieces"] = ((world.get("room_view") as Node).get("pieces") as Array).size()
				shot.call("furnished", 0.3)
				_items_goto("furnished")
		"furnished":
			if since > 1.0:
				tell.call("/gm tp here -10 -27")
				_items_goto("banker")
		"banker":
			if since > 1.5:
				_walk_to_npc(world, lp, "banker", "", "bank")
		"bank":
			if since > 1.0:
				_items_ui(world).call("show_guild_page", true)
				_items_goto("bank_seen")
		"bank_seen":
			var bank: Dictionary = (_items_ui(world).get("guild_page") as Node).get("state")
			if since > 1.5 and int(bank.get("hall_slots", 0)) > 0:
				_result["bank_places"] = [int(bank["slots"]), int(bank["hall_slots"])]
				shot.call("bank", 0.2)
				_items_goto("to_door")
		"to_door":
			if since > 1.0:
				hud.call("close_windows")
				tell.call("/gm tp here 0 26")
				_items_goto("by_door")
		"by_door":
			if since > 1.5:
				_items_goto("outside")
		"outside":
			if str(info.get("hall", "")) != "":
				_go(lp, Vector3(0.0, 0.0, 32.6), 0.3)
			elif str(info.get("zone_id", "")) == "emberhold" and since > 1.0:
				lp.set("goto_active", false)
				_result["hall_out"] = [snappedf(lp.position.x, 0.1), snappedf(lp.position.z, 0.1)]
				_items_goto("done")
				_phase = "report"
				_capture_and_report()


## Phase 86: what the home run puts where: item, x, z, turn (18 looks east, 12 south, 6 west).
const HOME_ROOM: Array = [["plank_bed", -3.9, 0.5, 18], ["round_rug", 1.5, -1.0, 0], ["round_table", 1.5, -1.0, 0], ["kitchen_chair", 1.5, -1.85, 12], ["kitchen_chair", 2.35, -1.0, 6],
	["table_candle", 1.5, -1.0, 0], ["fruit_bowl", 1.15, -0.8, 0], ["bookshelf", 3.5, -5.7, 12], ["forge_painting", 0.2, -5.9, 0], ["reading_armchair", -0.9, -4.6, 12], ["wall_lantern", 4.9, -2.6, 0]]
const HOUSE_ROOM: Array = [["star_carpet", 0.0, 3.0, 0], ["feast_table", 0.0, 3.0, 0], ["high_backed_chair", -0.9, 2.0, 12], ["high_backed_chair", 0.9, 2.0, 12], ["high_backed_chair", -0.9, 4.0, 0],
	["high_backed_chair", 0.9, 4.0, 0], ["oil_lamp", 0.0, 3.0, 0], ["tea_set", -0.8, 3.1, 0], ["game_board", 0.9, 2.9, 0], ["wyrmscale_rug", -7.0, 4.6, 6], ["hearth_settle", -5.4, 4.6, 6],
	["armour_stand", 2.6, -2.2, 12], ["heartwood_harp", 7.6, 0.6, 9], ["star_globe", -2.7, -2.1, 0], ["flagship_wheel_relic", 0.0, -2.7, 0], ["flame_tapestry", -7.8, -2.7, 0], ["stag_tapestry", 8.2, -2.7, 0],
	["little_tree", 5.9, -2.2, 0], ["iron_candelabrum", -3.0, 6.2, 0], ["iron_candelabrum", 3.0, 6.2, 0]]
const HALL_ROOM: Array = [["round_rug", 2.6, 17.0, 0], ["round_table", 2.6, 17.0, 0], ["oil_lamp", 2.6, 17.0, 0]]
var _home_n: int = 0  # which of them is next
var _home_at: float = 0.0


## Puts the next piece of `what` there, out of the pack (a game master's gift). True when all stand.
func _home_furnish(world: Node, what: Array) -> bool:
	var view: Node = world.get("room_view") as Node
	var ui: Node = _items_ui(world)
	if _home_n >= what.size():
		return (view.get("pieces") as Array).size() >= what.size()
	var row: Array = what[_home_n]
	var code: int = int(ui.call("find_item", str(row[0]), false))
	if code == 0xFFFF:
		if _state_time - _home_at > 1.6:
			_home_at = _state_time
			(world.get("chat") as Node).call("say", "/gm item %s" % str(row[0]))
		return false
	if (view.get("pieces") as Array).size() < _home_n or _state_time - _items_t < 0.5:  # (what went out of the pack last is out of it by then)
		return false
	view.call("take_up", 0, str(row[0]), code)
	(view.get("held") as Dictionary)["turn"] = int(row[3])
	view.call("aim", Vector3(float(row[1]), 2.0, float(row[2])), Vector3.DOWN)
	if not bool(view.call("set_down")):
		_finish(false, "%s cannot stand at %s: %s" % [str(row[0]), str(row.slice(1)), str((view.get("_spot") as Dictionary).get("why", ""))])
		return false
	_home_n += 1
	_items_t = _state_time
	return false


func _home_run(world: Node, lp: Node3D) -> void:
	var hud: Node = world.get("hud") as Node
	var ui: Node = hud.get("homes") as Node
	var info: Dictionary = world.get("info")
	var view: Node = world.get("room_view") as Node
	var since: float = _state_time - _items_t
	if since > 45.0 and _items_step != "done":
		_finish(false, "home run stuck at step '%s' (%d)" % [_items_step, _home_n])
		return
	if str(info.get("home", "")) != "" and bool(world.get("layout_mismatch")):
		_finish(false, "the home is not laid out as the server has it")
		return
	var shot: Callable = func(what: String, after: float) -> void:
		if str(opts["screenshot"]) != "":
			_screenshot_soon(str(opts["screenshot"]).get_basename() + "_%s.png" % what, after)
	match _items_step:
		"settle":
			if _p58_orders(world, ["/gm tp emberhold 0 37", "/gm setlevel 40", "/gm home 0", "/gm item flagship_wheel_relic 5"], "emberhold"):
				_items_goto("to_shop")
		"to_shop":
			_walk_to_npc(world, lp, "vendor", "Plumley", "shop")
		"shop":
			if since > 1.5 and not (world.get("last_vendor") as Dictionary).is_empty():
				shot.call("shop", 0.3)
				_items_goto("sell")
		"sell":
			if since > 1.5:
				world.call("vendor_sell", _items_npc, int(_items_ui(world).call("find_item", "flagship_wheel_relic", false)), 0)
				_items_goto("sold")
		"sold":
			if since > 1.0 and int(_items_ui(world).get("coin")) >= 5000:
				hud.call("close_windows")
				_items_goto("walk")
		"walk":
			_walk_to_npc(world, lp, "deedkeeper", "", "deeds")
		"deeds":
			if bool(ui.call("any_window_open")) and since > 1.0:
				shot.call("deeds", 0.3)
				_items_goto("buy")
		"buy":
			if since > 1.5:
				var buy: Button = (ui.get("_homes") as Node).get_child(0).get_child(1) as Button
				buy.pressed.emit()
				ui.set("_sure_ms", int(ui.get("_sure_ms")) - 1000)
				buy.pressed.emit()
				_items_goto("bought")
		"bought":
			if str((ui.get("state") as Dictionary).get("home", "")) != "":
				_result["home_bought"] = str((ui.get("state") as Dictionary)["home"])
				(ui.get("_go") as Button).pressed.emit()
				_items_goto("inside")
		"inside":
			if str(info.get("home", "")) == "garret" and since > 2.0 and not (view.get("state") as Dictionary).is_empty():
				(ui.get("_open") as Button).pressed.emit()
				_home_n = 0
				_home_at = -9.0  # (the clock begins anew in every zone)
				_items_goto("furnish")
		"furnish":
			if _home_furnish(world, HOME_ROOM):
				(world.get("chat") as Node).call("say", "/gm item small_chest")
				_items_goto("click")
		"click":  # the chest, with the mouse as a player does it
			var code: int = int(_items_ui(world).call("find_item", "small_chest", false))
			if code != 0xFFFF and since > 1.0:
				_items_ui(world).emit_signal("place_furniture", code, "small_chest")
				(view.get("held") as Dictionary)["turn"] = 12
				var cam: Camera3D = get_viewport().get_camera_3d()
				var at: Vector2 = cam.unproject_position(Vector3(-1.6, 0.0, 1.2))
				var move: InputEventMouseMotion = InputEventMouseMotion.new()
				move.position = at
				get_viewport().push_input(move, true)
				shot.call("ghost", 0.5)
				_home_mouse = at
				_items_goto("clicked")
		"clicked":
			if since > 1.5:
				for b: MouseButton in [MOUSE_BUTTON_WHEEL_UP, MOUSE_BUTTON_LEFT]:
					for down: bool in [true, false]:
						var e: InputEventMouseButton = InputEventMouseButton.new()
						e.button_index = b
						e.pressed = down
						e.position = _home_mouse
						get_viewport().push_input(e, true)
				_items_goto("stands")
		"stands":
			var pieces: Array = view.get("pieces")
			if pieces.size() > HOME_ROOM.size():
				var last: Dictionary = pieces[-1]
				_result["home_pieces"] = pieces.size()
				_result["home_clicked"] = str(last["item"]) == "small_chest" and int(last["turn"]) == 13 and absf(float(last["x"]) + 1.6) < 0.1 and absf(float(last["z"]) - 1.2) < 0.1
				_log("autotest: the chest stands at %s" % last)
				_items_goto("seen")
		"seen":
			if since > 1.0:
				shot.call("panel", 0.1)
				_items_goto("tidy")
		"tidy":
			if since > 0.6:
				hud.call("close_windows")
				shot.call("garret", 0.4)
				_items_goto("into_it")
		"into_it":  # straight at the table: we walk into it, not through it
			if since > 1.0:
				_go(lp, Vector3(1.5, 0.0, -1.0), 0.2)
				if since > 4.0:
					lp.set("goto_active", false)
					var gap: float = Vector2(lp.position.x - 1.5, lp.position.z + 1.0).length()
					_result["home_blocked"] = gap > 0.8 and gap < 1.6
					_log("autotest: stopped %.2f m from the middle of the table" % gap)
					_items_goto("to_chest")
		"to_chest":
			_go(lp, Vector3(-1.2, 0.0, 2.4), 0.3)
			if since > 2.5:
				lp.set("goto_active", false)
				world.call("set_target", 0)
				world.call("interact")
				_items_goto("chest")
		"chest":
			if bool(ui.call("is_chest_open")):
				world.call("chest_move", true, int(_items_ui(world).call("find_item", "trail_rations", false)), "trail_rations", 0)
				_items_goto("stored")
		"stored":
			if str(((ui.get("_grid") as Node).get_child(0) as Control).get("item_id")) == "trail_rations" and since > 0.5:
				_result["home_stored"] = int(((ui.get("_grid") as Node).get_child(0) as Control).get("count"))
				shot.call("chest", 0.3)
				_items_goto("leave")
		"leave":
			if since > 1.2:
				hud.call("close_windows")
				(world.get("chat") as Node).call("say", "/gm home 3")  # (moving house takes us along)
				_items_goto("inside_again")
		"outside":
			if str(info.get("home", "")) != "":
				if since > 1.0:
					_go(lp, Vector3(0.0, 0.0, 12.6), 0.2)
			elif since > 2.0:
				lp.set("goto_active", false)
				_result["home_out"] = [snappedf(lp.position.x, 0.1), snappedf(lp.position.z, 0.1)]
				_items_goto("again")
		"again":
			_walk_to_npc(world, lp, "deedkeeper", "", "larger")
		"larger":
			if bool(ui.call("any_window_open")) and since > 1.0:
				shot.call("deeds_again", 0.1)
				_items_goto("last")
		"inside_again":
			if str(info.get("home", "")) == "townhouse" and since > 2.0 and not (view.get("state") as Dictionary).is_empty():
				_home_n = 0
				_home_at = -9.0
				_items_goto("furnish_again")
		"furnish_again":
			if _home_furnish(world, HOUSE_ROOM):
				_result["house_pieces"] = (view.get("pieces") as Array).size()
				_go(lp, Vector3(0.0, 0.0, 8.6), 0.2)
				shot.call("house", 2.0)
				_items_goto("other_way")
		"other_way":
			if since > 2.8:
				lp.set("goto_active", false)
				lp.set("yaw", 1.2)
				shot.call("house_west", 1.2)
				_items_goto("house_seen")
		"house_seen":
			if since > 2.0:
				_items_goto("outside")
		"last":
			if since > 2.0:
				_items_goto("done")
				_phase = "report"
				_capture_and_report()


func _barber_run(world: Node, lp: Node3D) -> void:
	var barber: Node = (world.get("hud") as Node).get("barber") as Node
	var since: float = _state_time - _items_t
	if since > 40.0 and _items_step != "done":
		_finish(false, "barber run stuck at step '%s'" % _items_step)
		return
	match _items_step:
		"settle":
			if since > 1.5:
				_items_goto("to_barber")
		"to_barber":
			_walk_to_npc(world, lp, "barber", "", "await_window")
		"await_window":
			if bool(barber.call("any_window_open")):
				var chooser: Node = barber.get("chooser") as Node
				chooser.call("turn", HeadMesh.HAIR, 1)
				chooser.call("turn", HeadMesh.EYES, -1)
				_items_mark = {"was": int(lp.get("chosen_look")), "look": int(chooser.get("look"))}
				if str(opts["screenshot"]) != "":
					_screenshot_soon(str(opts["screenshot"]).get_basename() + "_barber.png", 0.8)
				_items_goto("choose")
		"choose":
			if since > 1.5:
				(barber.get("_pay") as Button).pressed.emit()
				_items_goto("await_look")
		"await_look":
			if _look_shown(lp.get("visual")) == int(_items_mark["look"]):
				_result["restyled"] = _items_mark
				_log("autotest: the barber changed our look from %x to %x" % [int(_items_mark["was"]), int(_items_mark["look"])])
				barber.call("close_windows")
				_items_goto("done")
				_phase = "report"
				_capture_and_report()


func _craft_run(world: Node, lp: Node3D) -> void:
	var ui: Node = _items_ui(world)
	var crafts: Node = (world.get("hud") as Node).get("crafts") as Node
	var since: float = _state_time - _items_t
	if since > 40.0 and _items_step != "done":
		_finish(false, "craft run stuck at step '%s'" % _items_step)
		return
	match _items_step:
		"settle":
			if since > 1.5:
				_items_goto("to_supplier")
		"to_supplier":
			_walk_to_npc(world, lp, "vendor", _craft_supplier(world), "await_supplier")
		"await_supplier":
			if str((world.get("last_vendor") as Dictionary).get("name", "")).contains(_craft_supplier(world)):
				_result["supplier"] = str((world.get("last_vendor") as Dictionary)["name"])
				_items_mark = {"coin": int(ui.get("coin")), "flour": int(ui.call("count_of", "flour_sack"))}
				world.call("vendor_buy", _items_npc, "flour_sack", 1, false)
				_items_goto("await_buy")
		"await_buy":
			# The purchase itself, not flour a returning character already had.
			if int(ui.call("count_of", "flour_sack")) == int(_items_mark["flour"]) + 1 and int(ui.get("coin")) < int(_items_mark["coin"]) \
					and int(ui.call("count_of", "water_flask")) >= 1:
				_result["bought"] = {"flour_sack": 1, "paid": int(_items_mark["coin"]) - int(ui.get("coin"))}
				_log("autotest: bought a sack of flour for %d copper" % (int(_items_mark["coin"]) - int(ui.get("coin"))))
				_items_goto("to_oven")
		"to_oven":
			_walk_to_npc(world, lp, "station", "Oven", "await_station")
		"await_station":
			var w: Dictionary = world.get("last_craft_window")
			if int(w.get("npc_id", 0)) != 0:
				_result["station"] = str(w["tradeskill"])
				_items_mark = {"results": int(world.get("craft_results")), "skill": int(crafts.call("skill_in", "cooking"))}
				crafts.call("select", "bread_dough")
				crafts.call("start_combine", 1)
				_items_goto("await_combines")
		"await_combines":
			var done: int = int(world.get("craft_results")) - int(_items_mark["results"])
			if done >= 1 and since > 1.0:
				_result["combines"] = done
				_result["made"] = int(ui.call("count_of", "bread_dough"))
				_result["success"] = bool((world.get("last_craft_result") as Dictionary).get("success", false))
				_result["cooking"] = {"before": int(_items_mark["skill"]), "after": int(crafts.call("skill_in", "cooking"))}
				_log("autotest: bread dough %s: %d made, cooking %d -> %d" % ["made" if bool(_result["success"]) else "failed",
					int(_result["made"]), int(_items_mark["skill"]), int(crafts.call("skill_in", "cooking"))])
				if str(opts["screenshot"]) != "" and DisplayServer.get_name() != "headless":
					var shot: String = str(opts["screenshot"]).get_basename() + "_station.png"
					var img: Image = get_viewport().get_texture().get_image()
					_log("autotest: screenshot %s (%s)" % [shot, error_string(img.save_png(shot))])
				crafts.call("close_windows")
				_items_goto("done")
				_phase = "report"
				_capture_and_report()


# ------------------------------------------------------------------------------ zone walk (Phase 6)

var _zone_leg: int = 0
var _zones_seen: Array[String] = []
var _layout_bad: bool = false
var _leg_started: float = 0.0
var _zone_world: Node = null
var _zone_corrections: Dictionary = {}  # zone visit index -> corrections seen there
var _shot_done: Dictionary = {}


## Legs: [zone, point or "" (the zone's exit line)]. Walking onto a line moves us; each new World is a
## new zone, which must be the next one expected.
const ZONE_LEGS: Array = [
	["emberhold", Vector3(150.0, 0.0, 0.0)], ["emberhold", Vector3(197.0, 0.0, 0.0)],
	["emberglade", Vector3(0.0, 0.0, 0.0)], ["emberglade", Vector3(250.0, 0.0, -178.0)], ["emberglade", Vector3(250.0, 0.0, -204.0)],
	["rattlebone_warren", null],
]


func _zones_step(world: Node, lp: Node3D) -> void:
	var zone: Variant = world.get("zone")
	if zone == null:
		return
	var zid: String = str((zone as RefCounted).get("id"))
	if world != _zone_world:
		_zone_world = world
		_zones_seen.append(zid)
		_leg_started = _total_time
		if bool(world.get("layout_mismatch")):
			_layout_bad = true
			_log("autotest: layout mismatch in " + zid)
		_log("autotest: now in %s (zones so far: %s)" % [zid, ", ".join(_zones_seen)])
		# Skip legs for zones we have left.
		while _zone_leg < ZONE_LEGS.size() and str(ZONE_LEGS[_zone_leg][0]) != zid:
			_zone_leg += 1
		if _zones_seen.size() >= 4:
			# Walk a few steps in the last zone so its inputs are acknowledged, then report.
			_go(lp, lp.position + Vector3(0.0, 0.0, 12.0), 0.0)
	_zone_corrections[_zones_seen.size() - 1] = int(world.get("corrections_received"))
	# --shots DIR: a screenshot in each zone, a moment after arriving (Windows visual checks).
	if str(opts.get("shots", "")) != "" and not _shot_done.has(_zones_seen.size()) and _total_time - _leg_started > 2.5:
		_shot_done[_zones_seen.size()] = true
		_screenshot_now(str(opts["shots"]).path_join("%d_%s.png" % [_zones_seen.size(), zid]))
	if _zones_seen.size() >= 4:
		if _total_time - _leg_started > 3.0:
			lp.set("goto_active", false)
			_phase = "report"
			var total: int = 0
			for c: int in _zone_corrections.values():
				total += c
			_result["zone_corrections"] = total
			_capture_and_report()
		return
	if _total_time - _leg_started > 150.0:
		_finish(false, "zone walk stuck in %s at leg %d" % [zid, _zone_leg])
		return
	if _zone_leg >= ZONE_LEGS.size():
		# Back the way we came: the warren's way out sends us to the Emberglade.
		if zid == "emberglade" and _zones_seen.size() >= 3:
			return
		return
	var leg: Array = ZONE_LEGS[_zone_leg]
	if str(leg[0]) != zid:
		return
	var point: Vector3
	if leg[1] == null and _total_time - _leg_started < 3.5:
		lp.set("goto_active", false)  # a moment in the dungeon (and its screenshot) before leaving
		return
	if leg[1] == null:
		var lines: Array = (zone as RefCounted).call("zone_lines")
		if lines.is_empty():
			_finish(false, zid + " has no zone line")
			return
		var ld: Dictionary = lines[0]
		point = Vector3(float(ld["x"]), 0.0, float(ld["z"]))
	else:
		point = leg[1]
	var to: Vector3 = point - lp.position
	to.y = 0.0
	if to.length() < 1.0 and leg[1] != null:
		_zone_leg += 1
		_leg_started = _total_time
		return
	_go(lp, point, 0.0)


## Average frame rate, the frame rate of the slowest 1% of frames, and the frame count, over the time
## in the world (Phase 9 performance numbers); with the quality level and window size.
func _fps_report() -> Dictionary:
	if _frame_ms.is_empty():
		return {}
	var sorted: PackedFloat32Array = _frame_ms.duplicate()
	sorted.sort()
	var total: float = 0.0
	for v: float in sorted:
		total += v
	var p99: float = sorted[mini(sorted.size() - 1, int(float(sorted.size()) * 0.99))]
	return {"avg": snappedf(1000.0 * float(sorted.size()) / maxf(total, 0.001), 0.1), "low1pct": snappedf(1000.0 / maxf(p99, 0.001), 0.1),
		"frames": sorted.size(), "quality": Settings.quality, "window": str(get_window().size)}


## The guild the items run founds: a name of at most 24 characters, however long the character's is.
func _test_guild() -> String:
	return ("Coffers " + str(opts["char"])).left(24)


func _screenshot_now(path: String) -> void:
	if path == "" or DisplayServer.get_name() == "headless":
		return
	await RenderingServer.frame_post_draw
	var img: Image = get_viewport().get_texture().get_image()
	var err: Error = img.save_png(path)
	_log("autotest: screenshot %s (%s)" % [path, error_string(err)])


## Phase 38: whether the line --say typed is up over our own head: the server named us as its speaker, the
## bubble layer holds that echo over our own character, on screen, and the echo is the typed line as the server
## sends it back (SpeechBubbles.typed_bubble: cut to the wire and tidied; SpeechBubbles.echoes: words its filter
## masked allowed).
func _own_bubble() -> bool:
	var world: Node = _screen()
	var layer: Node = world.get("bubbles") as Node if world != null else null
	if layer == null:
		return false
	var me: Node3D = world.get("local_player") as Node3D
	var want: String = SpeechBubbles.typed_bubble(str(opts["say"]), str(me.get("display_name")))
	if want == "" or not bool(layer.call("showing", me)):
		return false
	var up: Array = layer.call("lines_of", me) as Array
	var my_id: int = int(world.get("my_id"))
	return (world.get("bubbles_seen") as Array).any(func(b: Variant) -> bool:
		var echo: String = str((b as Array)[1])
		return int((b as Array)[2]) == my_id and SpeechBubbles.echoes(echo, want) and up.has(echo))


func _capture_and_report() -> void:
	_state = "reporting"
	_polish_report()
	var world: Node = _screen()
	var lp: Node3D = world.get("local_player")
	var seen: Dictionary = world.get("seen_names")
	var chat_lines: Array = world.get("chat").get("lines")
	_result["seen_players"] = seen.keys()
	_result["fps"] = _fps_report()
	_result["audio"] = {"channels": (Audio.channel_event as Dictionary).duplicate(), "played": Audio.played,
		"voices": world.get("voices_heard")}
	_result["visible_now"] = (world.get("remotes") as Dictionary).size()
	_result["snapshots"] = world.get("snapshots_received")
	_result["corrections"] = world.get("corrections_received")
	_result["chat"] = chat_lines
	_result["bubbles"] = world.get("bubbles_seen")
	_result["own_bubble"] = _bubble_seen
	_result["position"] = [lp.position.x, lp.position.z]
	_result["inputs_sent"] = lp.get("seq")
	_result["last_ack"] = lp.get("last_ack")
	_result["net_malformed_in"] = Net.malformed_in
	_result["in_world_seconds"] = float(Time.get_ticks_msec() - _world_start_ms) / 1000.0
	_result["inputs_per_second"] = float(lp.get("seq")) / maxf(0.001, float(_result["in_world_seconds"]))
	_result["kills"] = world.get("kills")
	_result["deaths"] = world.get("deaths")
	_result["corpses_looted"] = world.get("corpses_looted")
	_result["level"] = world.get("my_level")
	_result["level_ups"] = world.get("level_ups")
	_result["combat_events"] = world.get("combat_events")
	_result["abilities_used"] = world.get("abilities_used")
	var stats: Dictionary = world.get("stats")
	_result["xp_into_level"] = stats.get("xp", 0)
	_result["hp"] = [stats.get("hp", 0), stats.get("max_hp", 0)]
	var hud: Node = world.get("hud")
	_result["inventory_stacks"] = (hud.get("inventory_items") as Array).size()
	_result["coin"] = hud.get("inventory_coin")
	var combat_lines: Array = world.get("chat").get("combat_lines")
	_result["combat_log_sample"] = combat_lines.slice(maxi(0, combat_lines.size() - 12))
	var expected: int = int(opts["expect-peers"])
	var ok: bool = seen.size() >= expected and int(_result["snapshots"]) > 0 and int(_result["last_ack"]) > 0
	if _said and SpeechBubbles.typed_bubble(str(opts["say"]), "-") != "":
		ok = ok and _bubble_seen  # Phase 38: what we said floated over our own head too
	if _kills_needed > 0:
		ok = ok and int(_result["kills"]) >= _kills_needed and _looted_kills >= _kills_needed and int(_result["abilities_used"]) > 0
		# Phase 28: the menus played the login theme, and with --expect-voices the mobs we fought spoke.
		ok = ok and str(_result.get("menu_music", "")) == Audio.login_music()
		if str(opts["expect-voices"]) == "true":
			# A mob we fought spoke as it struck us (or our pet) or as we killed it (world.voiced records only those, so a
			# voice from someone else's fight, even with a mob we had selected, does not count).
			var heard: Dictionary = world.get("voiced")
			var ours: int = _fought.keys().filter(func(id: Variant) -> bool: return heard.has(id)).size()
			_result["voiced_foes"] = ours
			ok = ok and ours > 0
	if int(opts["caster"]) > 0:
		ok = ok and _result.has("scribed") and _result.has("memorized") and _result.has("self_buff") \
			and int(_result.get("casts_completed", 0)) >= _kills_needed
	if int(opts["pet"]) > 0:
		ok = ok and _result.has("pet") and int(_result.get("pet_commands", 0)) > 0 and _looted_kills >= _kills_needed
	if int(opts["bard"]) > 0:
		ok = ok and int(_result.get("songs_started", 0)) > 0 and _looted_kills >= _kills_needed
	if str(opts["quest"]) == "true":
		ok = ok and _result.has("quest_offered") and _result.has("quest_accepted") and bool(_result.get("journal_shown", false)) \
			and bool(_result.get("map_shown", false)) and bool(_result.get("minimap", false)) and int(_result.get("tracker_lines", 0)) >= 1 \
			and bool(_result.get("windows_on_screen", false)) and _result.has("quest_abandoned")
	if str(opts["walkers"]) == "true":
		ok = ok and (_result.has("walkers") or (_result.has("hawker") and _result.has("porter")))
	if str(opts["rail"]) != "":
		ok = ok and _result.has("rail")
	if str(opts["friend"]) != "":
		ok = ok and _result.has("friend") and _result.has("deeds")
	if str(opts["companions"]) != "":
		ok = ok and _result.has("companions")
	if str(opts["tray-buy"]) != "":
		ok = ok and _result.has("tray_buy")
	if str(opts["town-talk"]) != "":
		ok = ok and _result.has("town_talk")
	if str(opts["barber"]) == "true":
		ok = ok and _result.has("restyled")
	if str(opts["craft"]) == "true":
		ok = ok and _result.has("supplier") and _result.has("bought") and str(_result.get("station", "")) == "cooking" \
			and int(_result.get("combines", 0)) >= 1
	if str(opts["social"]) != "":
		ok = ok and int(_result.get("group_members_max", 0)) >= 2 and int(_result.get("guild_members_max", 0)) >= 2 \
			and bool(_result.get("heard_group", false)) and bool(_result.get("heard_guild", false)) \
			and bool(_result.get("windows_on_screen", false)) and bool(_result.get("windows_open", false))
		if str(opts["social"]) == "lead":
			ok = ok and bool(_result.get("who_saw_partner", false))
	if str(opts["event"]) != "":
		ok = ok and _result.has("over")
	if str(opts["delve"]) != "":
		ok = ok and _result.has("delved")
	if str(opts["lessons"]) == "true":
		ok = ok and bool(_result.get("lesson_done", false)) and bool(_result.get("lesson_card", false))
	if str(opts["first-steps"]) == "true":
		ok = ok and _result.has("what_next") and (_result["first_steps"] as Array).size() >= 10
	if str(opts["hall"]) == "true":
		ok = ok and _result.has("hall_out") and int(_result.get("hall_pieces", 0)) >= HALL_ROOM.size() and bool(_result.get("crest_worn", false)) and int(_result.get("trophies", 0)) == (Crest.doc()["trophies"] as Array).size()
		for h: Dictionary in Crest.doc()["halls"]:  # (more are won than any hall but the last has plinths for)
			ok = ok and int(_result.get("stand_" + str(h["id"]), 0)) == mini((h["plinths"] as Array).size(), int(_result.get("trophies", 0)))
	if str(opts["home"]) == "true":
		ok = ok and _result.get("home_bought", "") == "garret" and _result.has("home_out") and bool(_result.get("home_clicked", false)) and bool(_result.get("home_blocked", false)) \
			and int(_result.get("home_pieces", 0)) == HOME_ROOM.size() + 1 and int(_result.get("home_stored", 0)) > 0 and int(_result.get("house_pieces", 0)) == HOUSE_ROOM.size()
	if str(opts["board"]) != "":
		ok = ok and bool(_result.get("board_grouped", false)) and bool(_result.get("board_seen", false)) and bool(_result.get("board_on_screen", false))
	if str(opts["raid"]) != "":
		ok = ok and int(_result.get("raid_members_max", 0)) >= 4 and int(_result.get("raid_groups_max", 0)) >= 2 \
			and bool(_result.get("raid_window_open", false)) and bool(_result.get("heard_raid", false)) \
			and bool(_result.get("windows_on_screen", false)) and bool(_result.get("raid_disbanded", false))
	if str(opts["zone-walk"]) == "true":
		ok = ok and _zones_seen == ["emberhold", "emberglade", "rattlebone_warren", "emberglade"] and not _layout_bad \
			and int(_result.get("zone_corrections", 99)) <= 2
		_result["zones_seen"] = _zones_seen
		_result["layout_mismatch"] = _layout_bad
	if str(opts["items"]) == "true":
		ok = ok and _result.has("equipped") and _result.has("sold") and _result.has("banked") and _result.has("withdrew")
		ok = ok and _result.has("listed") and _result.has("auction_cancelled") and _result.has("consumed")
	if str(opts["die-at"]) != "":
		ok = ok and int(_result["deaths"]) >= 1 and _recovered and (_died_with == 0 or int(_result["recovered_items"]) >= _died_with)
	_result["visuals"] = _visual_report()
	var visual_problem: String = _visual_problems()
	if visual_problem != "":
		ok = false
		_result["error"] = visual_problem
		_log("autotest: " + visual_problem)
	if str(opts["expect-error"]) != "":
		# A negative test must not pass just because the happy path worked.
		ok = false
		_result["error"] = "expected login to fail with '%s', but it succeeded" % opts["expect-error"]
	_result["ok"] = ok
	_log("autotest: saw %s; snapshots=%d corrections=%d acked=%d/%d" % [
		str(seen.keys()), int(_result["snapshots"]), int(_result["corrections"]), int(_result["last_ack"]), int(_result["inputs_sent"])])
	if str(opts["screenshot"]) != "" and DisplayServer.get_name() != "headless" and not _result.has("combat_screenshot"):
		await RenderingServer.frame_post_draw
		var img: Image = get_viewport().get_texture().get_image()
		var err: Error = img.save_png(str(opts["screenshot"]))
		_log("autotest: screenshot %s (%s)" % [opts["screenshot"], error_string(err)])
	if not _write_result():
		_result["ok"] = false
	var linger: float = float(opts["linger"])
	if linger > 0.0:
		await get_tree().create_timer(linger).timeout
	_state = "camping"
	# Phase 18: camping is refused mid-fight (combat lasts a few seconds after the last blow), so ask again
	# until the server lets the character go, as a player would.
	var tries: int = 0
	while _state == "camping" and Session.in_world and tries < 30:
		Session.logout()
		tries += 1
		await get_tree().create_timer(2.0).timeout


## What a character screen's model preview shows (race/gender/class, and whether a real model loaded).
func _note_preview(key: String, screen: Node) -> void:
	var preview: Node = screen.get("preview") as Node
	if preview == null:
		return
	var v: Node = preview.get("visual") as Node
	_result[key] = {"shown": str(preview.get("shown_key")), "model": v != null and not bool(v.get("is_placeholder"))}


## Every mob model seen during the run -> whether it loaded a real model (a camp emptied by earlier
## runs must not make the report look as if mobs never had models).
var _mob_models_seen: Dictionary = {}
var _peer_looks: Array[int] = []  # Phase 75: the looks of the players we met, as their heads show them
var _next_model_note: float = 0.0


## The look a character's head was made to (not only the one it was told of); -1 when it wears the head of its model.
func _look_shown(visual: Variant) -> int:
	if visual == null or (visual as Node).find_child("ChosenHead", true, false) == null:
		return -1
	return int(((visual as Node).get("_on_head") as Dictionary).get("look", -1))


func _note_mob_models(world: Node) -> void:
	for r: Node in (world.get("remotes") as Dictionary).values():
		var rv: Node = r.get("visual") as Node
		if rv != null and int(r.get("kind")) == RemoteEntity.KIND_PLAYER and _look_shown(rv) >= 0 and not _peer_looks.has(_look_shown(rv)):
			_peer_looks.append(_look_shown(rv))
		if rv != null and int(r.get("kind")) == 1:
			_mob_models_seen[str(r.get("model"))] = bool(_mob_models_seen.get(str(r.get("model")), false)) or not bool(rv.get("is_placeholder"))


## Models and animation states seen during the run (every character, ours included).
func _visual_report() -> Dictionary:
	var report: Dictionary = {"stats": CharacterVisual.stats.duplicate(), "states": CharacterVisual.states_seen.keys()}
	var world: Node = _screen()
	if world != null and world.name == "World":
		var lp: Node = world.get("local_player") as Node
		var v: Node = lp.get("visual") as Node if lp != null else null
		if v != null:
			report["me"] = {"model": str((v.get("model_def") as Dictionary).get("id", "")), "placeholder": bool(v.get("is_placeholder")),
				"look": _look_shown(v), "held": (v.get("attached") as Dictionary).keys(), "playing": str(v.get("playing"))}
		_note_mob_models(world)
		report["mob_models"] = _mob_models_seen
		report["peer_looks"] = _peer_looks
	return report


## The model/animation expectations from --expect-anims and --expect-models ("" when met).
func _visual_problems() -> String:
	var v: Dictionary = _result.get("visuals", {})
	var missing: Array[String] = []
	for s: String in str(opts["expect-anims"]).split(",", false):
		if not (v.get("states", []) as Array).has(s.strip_edges()):
			missing.append(s.strip_edges())
	if not missing.is_empty():
		return "animation states never played: " + ", ".join(missing)
	# Phase 75: the face we made is on us, and on whoever we met is the one they made.
	var ours: int = int((_result["restyled"] as Dictionary)["look"]) if _result.has("restyled") else int(opts["look"]) if str(opts["look"]) != "" else -1
	if ours >= 0 and v.has("me") and int((v["me"] as Dictionary)["look"]) != ours:
		return "we do not look as we chose to"
	if str(opts["expect-peer-look"]) != "" and not (v.get("peer_looks", []) as Array).has(int(opts["expect-peer-look"])):
		return "nobody we met has the look %s (seen: %s)" % [opts["expect-peer-look"], v.get("peer_looks", [])]
	if str(opts["expect-models"]) == "true":
		if int((v.get("stats", {}) as Dictionary).get("models", 0)) == 0:
			return "no character loaded a real model"
		if bool((v.get("me", {}) as Dictionary).get("placeholder", true)) and v.has("me"):
			return "our own character is a placeholder"
		var mobs: Dictionary = v.get("mob_models", {})
		if not mobs.is_empty() and not mobs.values().has(true):
			return "every mob in view is a placeholder"
	return ""


## Returns false if a requested result file could not be written (which fails the run).
func _write_result() -> bool:
	_result["sealed_packets_refused"] = Net.rejected_in  # Phase 10: none, unless something tampered
	_result["visuals"] = _visual_report()
	var path: String = str(opts["result"])
	if path == "":
		return true
	var f: FileAccess = FileAccess.open(path, FileAccess.WRITE)
	if f == null:
		push_error("autotest: cannot write %s (%s)" % [path, error_string(FileAccess.get_open_error())])
		return false
	f.store_string(JSON.stringify(_result, "  "))
	f.close()
	return true


func _finish(ok: bool, reason: String) -> void:
	var expected: String = str(opts["expect-error"])
	if not ok and expected != "" and reason.find(expected) >= 0:
		ok = true
		reason = "failed as expected: " + reason
	_result["ok"] = ok
	_result["error"] = reason
	_log("autotest: FINISHED ok=%s %s" % [ok, reason])
	if not _write_result():
		_result["ok"] = false
	Session.quit_session(reason)
	_quit()


func _quit() -> void:
	if _done:
		return
	_done = true
	var ok: bool = bool(_result.get("ok", false))
	_log("autotest: exiting with %s" % ("PASS" if ok else "FAIL"))
	get_tree().quit(0 if ok else 1)


# ------------------------------------------------------------------------------ items run (--items)

## --items: the Phase 5 economy through the real UI code. Check the starting kit is worn, walk to the
## novice outfitter, buy a chest piece our class can wear, equip it (AC must rise), sell food back,
## eat and drink, bank an item and some coin and take them back, then list an item on the auction
## board and cancel the listing.
const ARMOR_OF: Dictionary = {"warrior": "plate", "paladin": "plate", "shadow_knight": "plate", "cleric": "plate", "ranger": "chain",
	"bard": "chain", "rogue": "chain", "shaman": "chain", "monk": "leather", "druid": "leather", "wizard": "cloth", "magician": "cloth",
	"necromancer": "cloth", "enchanter": "cloth"}
var _items_step: String = ""
var _items_t: float = 0.0
var _leave_again: float = 3.0  # Phase 84: how far into the step to ask once more to be let out of a delve
var _items_npc: int = 0
var _items_mark: Dictionary = {}


func _items_goto(step: String) -> void:
	_items_step = step
	_items_t = _state_time
	_log("autotest: items -> " + step)


func _items_ui(world: Node) -> Node:
	return (world.get("hud") as Node).get("items") as Node


func _walk_to_npc(world: Node, lp: Node3D, role: String, name_part: String, next: String) -> void:
	var remotes: Dictionary = world.get("remotes")
	var npc: int = int(world.call("nearest", 3, func(r: Node3D) -> bool:
		return str(r.get("class_id")) == role and (name_part == "" or str(r.get("display_name")).contains(name_part)), 120.0))
	if npc == 0:
		if _state_time - _items_t > 8.0:
			var seen: Array[String] = []
			for r: Node3D in remotes.values():
				if int(r.get("kind")) == 3:
					seen.append("%s<%s>" % [str(r.get("display_name")), str(r.get("class_id"))])
			_finish(false, "no %s '%s' in view (npcs: %s)" % [role, name_part, ", ".join(seen)])
		_go(lp, Vector3(0, 0, 0), 2.0)
		return
	var n: Node3D = remotes[npc]
	if n.position.distance_to(lp.position) > 6.0:
		_go(lp, n.position, 4.0)
		return
	lp.set("goto_active", false)
	_items_npc = npc
	world.call("set_target", npc)
	world.call_deferred("interact")
	_items_goto(next)


func _items_run(world: Node, lp: Node3D) -> void:
	var ui: Node = _items_ui(world)
	var since: float = _state_time - _items_t
	var coin: int = int(ui.get("coin"))
	if since > 25.0 and _items_step != "done":
		_finish(false, "items run stuck at step '%s'" % _items_step)
		return
	match _items_step:
		"settle":
			if since > 1.5 and not (world.get("sheet") as Dictionary).is_empty():
				var worn: Dictionary = ui.call("worn_by_index")
				_result["kit_worn"] = worn.values()
				_log("autotest: starting kit worn: %s" % str(worn.values()))
				if worn.is_empty() and str(opts["class"]) != "monk":
					_finish(false, "the starting kit is not worn")
					return
				_items_goto("to_vendor")
		"to_vendor":
			_walk_to_npc(world, lp, "vendor", "Tamsin", "await_vendor")
		"await_vendor":
			if not (world.get("last_vendor") as Dictionary).is_empty():
				_result["vendor"] = str((world.get("last_vendor") as Dictionary)["name"])
				_items_goto("buy")
		"buy":
			var want: String = "%s_t1_chest" % str(ARMOR_OF.get(str(opts["class"]), "cloth"))
			_items_mark = {"item": want, "coin": coin, "ac": int((world.get("sheet") as Dictionary).get("ac", 0))}
			world.call("vendor_buy", _items_npc, want, 1, false)
			_items_goto("await_buy")
		"await_buy":
			if int(ui.call("count_of", str(_items_mark["item"]))) > 0:
				_result["bought"] = {"item": _items_mark["item"], "paid": int(_items_mark["coin"]) - coin}
				_log("autotest: bought %s for %d copper" % [str(_items_mark["item"]), int(_items_mark["coin"]) - coin])
				world.call("use_item", int(ui.call("find_item", str(_items_mark["item"]), false)))
				_items_goto("await_equip")
		"await_equip":
			var ac: int = int((world.get("sheet") as Dictionary).get("ac", 0))
			if (ui.call("worn_by_index") as Dictionary).get(5, "") == str(_items_mark["item"]) and ac > int(_items_mark["ac"]):
				_result["equipped"] = {"item": _items_mark["item"], "ac_before": _items_mark["ac"], "ac_after": ac}
				_log("autotest: equipped %s: AC %d -> %d" % [str(_items_mark["item"]), int(_items_mark["ac"]), ac])
				_items_mark = {"coin": coin, "food": int(ui.call("count_of", "trail_rations"))}
				world.call("vendor_sell", _items_npc, int(ui.call("find_item", "trail_rations", false)), 2)
				_items_goto("await_sell")
		"await_sell":
			if int(ui.call("count_of", "trail_rations")) == int(_items_mark["food"]) - 2 and coin > int(_items_mark["coin"]):
				_result["sold"] = {"item": "trail_rations", "count": 2, "earned": coin - int(_items_mark["coin"])}
				_log("autotest: sold 2 trail rations for %d copper" % (coin - int(_items_mark["coin"])))
				_items_mark = {"water": int(ui.call("count_of", "water_flask"))}
				world.call("use_item", int(ui.call("find_item", "water_flask", false)))
				_items_goto("await_drink")
		"await_drink":
			if int(ui.call("count_of", "water_flask")) == int(_items_mark["water"]) - 1 and bool((world.get("hud") as Node).get("spells").call("has_self_buff", "fx_water_flask")):
				_result["consumed"] = "water_flask"
				_items_goto("to_bank")
		"to_bank":
			_walk_to_npc(world, lp, "banker", "", "await_bank")
		"await_bank":
			if bool(world.get("bank_open")):
				_items_mark = {"code": int(ui.call("find_item", "trail_rations", false)), "coin": coin}
				world.call("move_item", int(_items_mark["code"]), 0x0200, 0)
				world.call("bank_coin", true, 5)
				_items_goto("await_deposit")
		"await_deposit":
			var items: Dictionary = ui.get("items")
			if items.has(0x0200) and str((items[0x0200] as Dictionary)["item_id"]) == "trail_rations" and int(ui.get("bank_coin_amount")) == 5:
				_result["banked"] = {"item": "trail_rations", "coin": 5}
				_log("autotest: banked trail rations and 5 copper")
				world.call("move_item", 0x0200, int(_items_mark["code"]), 0)
				world.call("bank_coin", false, 5)
				_items_goto("await_withdraw")
		"await_withdraw":
			var items2: Dictionary = ui.get("items")
			if not items2.has(0x0200) and int(ui.get("bank_coin_amount")) == 0 and coin == int(_items_mark["coin"]):
				_result["withdrew"] = true
				(world.get("chat") as Node).call("say", "/guildcreate " + _test_guild())
				_items_goto("await_guild")
		"await_guild":  # Phase 70: the guild bank, through its page of the bank window
			# (this test's own guild, by its name: another the character is in is not to be emptied and ended)
			var mine: Dictionary = ((world.get("hud") as Node).get("social") as Node).get("guild") as Dictionary
			if int(mine.get("guild_id", 0)) != 0 and str(mine.get("name", "")).to_lower() == _test_guild().to_lower():
				ui.call("show_guild_page", true)
				_items_goto("await_guild_bank")
		"await_guild_bank":
			var page: Node = ui.get("guild_page")
			if bool(page.call("may", true)) and bool(page.call("may", false)):
				_items_mark = {"coin": coin, "food": int(ui.call("count_of", "trail_rations"))}
				world.call("guild_bank_move", true, int(ui.call("find_item", "trail_rations", false)), "trail_rations", 1)
				world.call("guild_bank_coin", true, 7)
				world.call("guild_bank_limit", 1, 3, -1)  # Phase 71: officers three stacks a day, and any amount of coin
				world.call("guild_bank_room", int(((ui.get("guild_page") as Node).get("state") as Dictionary)["next_slots"]))  # refused: 7 copper do not buy it
				_items_goto("await_guild_put")
		"await_guild_put":
			var held: Dictionary = (ui.get("guild_page") as Node).get("state")
			var caps: Array = held.get("limits", [])
			if int(held.get("coin", 0)) == 7 and not caps.is_empty() and int(caps[0]["stacks"]) == 3 and int(caps[0]["coin"]) == -1 and (held["items"] as Array).size() == 1 and (held["log"] as Array).size() == 2 \
					and int(ui.call("count_of", "trail_rations")) == int(_items_mark["food"]) - 1 and coin == int(_items_mark["coin"]) - 7:
				if since < 1.0:
					return  # (long enough to be seen)
				if str(opts["screenshot"]) != "" and DisplayServer.get_name() != "headless":
					get_viewport().get_texture().get_image().save_png(str(opts["screenshot"]).get_basename() + "_guild_bank.png")
				(world.get("chat") as Node).call("say", "/guilddisband")  # refused: it is not empty
				world.call("guild_bank_move", false, int((held["items"] as Array)[0]["slot"]), "trail_rations", 0)
				world.call("guild_bank_coin", false, 7)
				_items_goto("await_guild_take")
		"await_guild_take":
			var left: Dictionary = (ui.get("guild_page") as Node).get("state")
			if int(left.get("guild_id", 0)) != 0 and int(left["coin"]) == 0 and (left["items"] as Array).is_empty() \
					and int(ui.call("count_of", "trail_rations")) == int(_items_mark["food"]) and coin == int(_items_mark["coin"]):
				_result["guild_bank"] = {"item": "trail_rations", "coin": 7, "moves": (left["log"] as Array).size()}
				_log("autotest: the guild bank held a trail ration and 7 copper, and gave them back")
				(world.get("chat") as Node).call("say", "/guilddisband")
				_items_goto("await_guild_end")
		"await_guild_end":
			if not bool((ui.get("guild_page") as Node).call("in_guild")):
				_items_goto("to_auction")
		"to_auction":
			_walk_to_npc(world, lp, "auctioneer", "", "await_auction")
		"await_auction":
			if int(world.get("auction_npc")) != 0 and not (world.get("last_auction_results") as Dictionary).is_empty():
				_items_mark = {"coin": coin, "food": int(ui.call("count_of", "trail_rations"))}
				world.call("auction_post", int(world.get("auction_npc")), int(ui.call("find_item", "trail_rations", false)), "trail_rations", 40)
				_items_goto("await_post")
		"await_post":
			var r: Dictionary = world.get("last_auction_results")
			if bool(r.get("mine", false)) and (r["entries"] as Array).size() == 1 and int(ui.call("count_of", "trail_rations")) == 0:
				var e: Dictionary = (r["entries"] as Array)[0]
				_result["listed"] = {"item": str(e["item_id"]), "price": int(e["price"]), "fee": int(_items_mark["coin"]) - coin}
				_log("autotest: listed %s for %d (fee %d)" % [str(e["item_id"]), int(e["price"]), int(_items_mark["coin"]) - coin])
				if not bool(ui.call("is_inventory_open")):
					(world.get("hud") as Node).call("toggle_inventory")
				world.call("auction_cancel", int(world.get("auction_npc")), int(e["id"]))
				_items_goto("await_cancel")
		"await_cancel":
			if int(ui.call("count_of", "trail_rations")) == int(_items_mark["food"]):
				_result["auction_cancelled"] = true
				_log("autotest: listing cancelled, the rations are back")
				_items_goto("done")
		"done":
			if since > 0.5:
				_phase = "report"
				_capture_and_report()


# ------------------------------------------------------------------------------ social run (Phase 7)

## --social lead|join --partner NAME [--guild "Guild Name"]: two clients, run together. The leader finds the
## partner with /who, invites them into a group, founds a guild and invites them into it; both speak on the
## group and guild channels and must hear each other; each opens the group, guild and friends windows (and
## the leader the /who window) for a screenshot. The leader disbands the guild at the end, so the run repeats.
var _social_heard: Dictionary = {}
var _social_next: float = 0.0


func _chat_has(world: Node, needle: String) -> bool:
	for l: Variant in world.get("chat").get("lines"):
		if str(l).contains(needle):
			return true
	return false


func _social_run(world: Node) -> void:
	var hud: Node = world.get("hud") as Node
	var social: Node = hud.get("social") as Node
	var chat: Node = world.get("chat") as Node
	var role: String = str(opts["social"])
	var partner: String = str(opts["partner"])
	var guild_name: String = str(opts["guild"]) if str(opts["guild"]) != "" else "Autotest Fellows"
	var since: float = _state_time - _items_t
	var group: Dictionary = world.get("group_state")
	var guild: Dictionary = world.get("guild_info")
	var group_size: int = (group.get("members", []) as Array).size() if int(group.get("group_id", 0)) != 0 else 0
	var guild_size: int = (guild.get("members", []) as Array).size() if int(guild.get("guild_id", 0)) != 0 else 0
	_result["group_members_max"] = maxi(int(_result.get("group_members_max", 0)), group_size)
	_result["guild_members_max"] = maxi(int(_result.get("guild_members_max", 0)), guild_size)
	if since > 60.0 and _items_step != "done":
		_finish(false, "social run (%s) stuck at step '%s'" % [role, _items_step])
		return
	match _items_step:
		"settle":
			if since > 1.5:
				chat.call("say", "/ooc Hello from %s" % str(world.get("local_player").get("display_name")))
				_items_goto("who" if role == "lead" else "wait_group")
		# ---- leader
		"who":
			if _state_time >= _social_next:
				_social_next = _state_time + 2.0
				chat.call("say", "/who all")
			var who: Dictionary = world.get("who_results")
			for e: Variant in who.get("entries", []):
				if str((e as Dictionary)["name"]) == partner:
					_result["who_saw_partner"] = true
					chat.call("say", "/invite " + partner)
					_social_next = _state_time + 10.0
					_items_goto("grouping")
		"grouping":
			if group_size >= 2:
				_log("autotest: grouped with %s" % partner)
				chat.call("say", "/guildcreate " + guild_name)
				_items_goto("founding")
			elif _state_time >= _social_next:
				_social_next = _state_time + 10.0
				chat.call("say", "/invite " + partner)  # the partner may not have been in the world yet
		"founding":
			if str(guild.get("name", "")) != "":
				_result["guild_name"] = str(guild["name"])
				chat.call("say", "/guildinvite " + partner)
				_social_next = _state_time + 10.0
				_items_goto("recruiting")
		"recruiting":
			if guild_size >= 2:
				chat.call("say", "/g group check from the leader")
				chat.call("say", "/gu guild check from the leader")
				chat.call("say", "/friend " + partner)
				_items_goto("listening")
			elif _state_time >= _social_next:
				_social_next = _state_time + 10.0
				chat.call("say", "/guildinvite " + partner)
		# ---- joiner
		"wait_group":
			var inv: Dictionary = world.get("last_invite")
			if group_size >= 2:
				_items_goto("wait_guild")
			elif not inv.is_empty() and int(inv["kind"]) == 0 and bool(social.call("invite_visible")):
				_result["group_invite_from"] = str(inv["from_name"])
				social.call("answer_invite", true)  # the popup's Accept button
		"wait_guild":
			var inv: Dictionary = world.get("last_invite")
			if guild_size >= 2:
				_result["guild_name"] = str(guild["name"])
				chat.call("say", "/g ready from the member")
				chat.call("say", "/gu ready from the member")
				_items_goto("listening")
			elif not inv.is_empty() and int(inv["kind"]) == 1 and bool(social.call("invite_visible")):
				_result["guild_invite_from"] = str(inv["from_name"])
				social.call("answer_invite", true)
		# ---- both
		"listening":
			var want_group: String = "%s tells the group" % partner
			var want_guild: String = "%s tells the guild" % partner
			_result["heard_group"] = _chat_has(world, want_group)
			_result["heard_guild"] = _chat_has(world, want_guild)
			if bool(_result["heard_group"]) and bool(_result["heard_guild"]):
				if not bool(social.call("group_visible")):
					social.call("toggle_group")
				social.call("toggle_guild")
				social.call("toggle_friends")
				chat.call("show_tab_named", "Group")
				_items_goto("windows")
		"windows":
			if since > 1.5:
				var view_ok: bool = DisplayServer.get_name() == "headless" or bool(social.call("windows_on_screen"))
				_result["windows_on_screen"] = view_ok
				_result["windows_open"] = bool(social.call("group_visible")) and bool(social.call("guild_visible")) and bool(social.call("friends_visible"))
				if str(opts["screenshot"]) != "" and DisplayServer.get_name() != "headless":
					var shot: String = str(opts["screenshot"]).get_basename() + "_social.png"
					var img: Image = get_viewport().get_texture().get_image()
					_log("autotest: screenshot %s (%s)" % [shot, error_string(img.save_png(shot))])
				_items_goto("cleanup")
		"cleanup":
			# The leader waits for the member's screenshot before taking the guild down.
			if role == "lead" and since > 4.0:
				chat.call("say", "/guilddisband")
				chat.call("say", "/disband")
				_items_goto("done")
			elif role != "lead" and since > 0.5:
				_items_goto("done")
		"done":
			if since > 1.0:
				social.call("close_windows")
				_phase = "report"
				_capture_and_report()


# ------------------------------------------------------------------------------ group board run (Phase 64)

## --board lead|join --partner NAME: two clients, run together. Both walk to the city's herald and talk to them. The leader puts a notice on the group board and lets the
## partner in when they ask; the partner finds the notice and asks. Both must end in one group, and see the notice
## say so.
func _board_run(world: Node, lp: Node3D) -> void:
	var ui: Node = (world.get("hud") as Node).get("board") as Node
	var social: Node = (world.get("hud") as Node).get("social") as Node
	var lead: bool = str(opts["board"]) == "lead"
	var partner: String = str(opts["partner"])
	var since: float = _state_time - _items_t
	var group: Dictionary = world.get("group_state")
	var together: bool = int(group.get("group_id", 0)) != 0 and (group.get("members", []) as Array).any(func(m: Dictionary) -> bool: return str(m["name"]) == partner)
	var notices: Array = (ui.get("board") as Dictionary).get("notices", [])
	if since > 60.0 and _items_step != "done":
		_finish(false, "group board run (%s) stuck at step '%s'" % [opts["board"], _items_step])
		return
	match _items_step:
		"settle":
			if since > 1.5:
				_items_goto("to_herald")
		"to_herald":
			_walk_to_npc(world, lp, "herald", "", "post" if lead else "find")
		"post":
			if since > 1.0 and bool(ui.call("board_visible")):
				(ui.get("_text") as LineEdit).text = "Autotest seeks a friend"
				ui.call("post")
				_items_goto("wait_ask")
		"wait_ask":
			var asks: Array = (ui.get("board") as Dictionary).get("asks", [])
			if together:
				_items_goto("grouped")
			elif not asks.is_empty() and bool(social.call("invite_visible")) and since > 1.0:
				_board_shot("ask")
				_result["board_asked_by"] = str((asks[0] as Dictionary)["name"])
				social.call("answer_invite", true)  # the popup's Accept button
				_items_goto("wait_group")
		"find":
			for n: Dictionary in notices:
				if str(n["name"]) == partner and since > 1.5:
					_board_shot("find")
					_result["board_notice"] = str(n["text"])
					ui.emit_signal("joined", int(n["id"]), int(n["rev"]), true, 0)
					_items_goto("wait_group")
					break
		"wait_group":
			if together:
				_items_goto("grouped")
		"grouped":
			_result["board_grouped"] = true
			for n: Dictionary in notices:
				if (bool(n["mine"]) if lead else bool(n["ours"])) and int(n["size"]) == 2:
					_result["board_seen"] = true
			if since > 1.5 and bool(_result.get("board_seen", false)) and bool(ui.call("board_visible")):
				var view: Rect2 = get_viewport().get_visible_rect()
				_result["board_on_screen"] = DisplayServer.get_name() == "headless" or view.encloses((ui.get("_win") as Control).get_global_rect())
				_board_shot("grouped")
				_items_goto("done")
		"done":
			if since > 4.0:
				if lead:
					(world.get("chat") as Node).call("say", "/disband")
				ui.call("close_windows")
				_phase = "report"
				_capture_and_report()


func _board_shot(what: String) -> void:
	if str(opts["screenshot"]) == "" or DisplayServer.get_name() == "headless":
		return
	var shot: String = "%s_board_%s.png" % [str(opts["screenshot"]).get_basename(), what]
	_log("autotest: screenshot %s (%s)" % [shot, error_string(get_viewport().get_texture().get_image().save_png(shot))])


# ------------------------------------------------------------------------------ raid run (Phase 14)

## --raid NAME --partner NAME: invite the partner into a group, then NAME's group into a raid (retrying until
## each answer comes), speak on the raid channel, open the raid window for a screenshot, and disband.
func _raid_run(world: Node) -> void:
	var hud: Node = world.get("hud") as Node
	var social: Node = hud.get("social") as Node
	var chat: Node = world.get("chat") as Node
	var partner: String = str(opts["partner"])
	var other: String = str(opts["raid"])
	var since: float = _state_time - _items_t
	var group: Dictionary = world.get("group_state")
	var raid: Dictionary = world.get("raid_state")
	var group_size: int = (group.get("members", []) as Array).size() if int(group.get("group_id", 0)) != 0 else 0
	var raid_members: Array = raid.get("members", []) as Array if int(raid.get("raid_id", 0)) != 0 else []
	var groups_seen: Dictionary = {}
	for m: Variant in raid_members:
		groups_seen[int((m as Dictionary)["group"])] = true
	_result["raid_members_max"] = maxi(int(_result.get("raid_members_max", 0)), raid_members.size())
	_result["raid_groups_max"] = maxi(int(_result.get("raid_groups_max", 0)), groups_seen.size())
	if since > 60.0 and _items_step != "done":
		_finish(false, "raid run stuck at step '%s'" % _items_step)
		return
	match _items_step:
		"settle":
			if since > 1.5:
				_social_next = 0.0
				_items_goto("grouping")
		"grouping":
			if group_size >= 2:
				_log("autotest: grouped with %s" % partner)
				_social_next = 0.0
				_items_goto("raiding")
			elif _state_time >= _social_next:
				_social_next = _state_time + 5.0
				chat.call("say", "/invite " + partner)  # retried: the partner may not be in the world yet
		"raiding":
			if raid_members.size() >= 4:
				_result["raid_leader"] = str(raid["leader"])
				_log("autotest: raid of %d in %d groups, led by %s" % [raid_members.size(), groups_seen.size(), str(raid["leader"])])
				chat.call("say", "/rs raid check from the autotest")
				if not bool(social.call("raid_visible")):
					social.call("toggle_raid")
				chat.call("show_tab_named", "Raid")
				_items_goto("raid_window")
			elif _state_time >= _social_next:
				_social_next = _state_time + 5.0
				chat.call("say", "/raidinvite " + other)  # retried until their group is formed and they answer
		"raid_window":
			if since > 2.0:
				_result["heard_raid"] = _chat_has(world, "You tell your raid, 'raid check from the autotest'")
				_result["raid_window_open"] = bool(social.call("raid_visible"))
				_result["windows_on_screen"] = DisplayServer.get_name() == "headless" or bool(social.call("windows_on_screen"))
				if str(opts["screenshot"]) != "" and DisplayServer.get_name() != "headless":
					var shot: String = str(opts["screenshot"]).get_basename() + "_raid.png"
					var img: Image = get_viewport().get_texture().get_image()
					_log("autotest: screenshot %s (%s)" % [shot, error_string(img.save_png(shot))])
				chat.call("say", "/raiddisband")
				_items_goto("disbanding")
		"disbanding":
			if int(raid.get("raid_id", 0)) == 0:
				_result["raid_disbanded"] = true
				chat.call("say", "/disband")
				_items_goto("done")
		"done":
			if since > 1.0:
				social.call("close_windows")
				_phase = "report"
				_capture_and_report()


# ------------------------------------------------------------------------------ Phase 8: polish run

var _polish_done: bool = false
var _polish_stage: int = 0
var _polish_at: float = 0.0


func _polish_step() -> void:
	var screen: Node = _screen()
	if screen == null or screen.name != "LoginScreen":
		return
	var dir: String = str(opts["polish"])
	match _polish_stage:
		0:  # the server status line, once the probe answers
			var line: String = str(screen.call("server_line"))
			if line.begins_with("Online") or _state_time > 10.0:
				_result["login_server_line"] = line
				_result["login_motd"] = str(screen.call("motd"))
				_log("autotest: login screen: '%s' / motd '%s'" % [line, _result["login_motd"]])
				_polish_stage = 1
				_polish_at = _state_time + 0.4
		1:
			if _state_time >= _polish_at:
				DirAccess.make_dir_recursive_absolute(dir)
				_screenshot_now(dir.path_join("login.png"))
				_polish_stage = 4
				_polish_at = _state_time + 0.3
		4:
			if _state_time >= _polish_at:
				screen.call("_open_settings")
				_polish_stage = 2
				_polish_at = _state_time + 0.6
		2:
			if _state_time >= _polish_at:
				_screenshot_now(dir.path_join("settings.png"))  # waits a frame: close the window later
				_polish_stage = 5
				_polish_at = _state_time + 0.3
		5:
			if _state_time >= _polish_at:
				var settings: Node = get_tree().root.get_node_or_null("Settings")
				var binds: Dictionary = settings.get("binds") if settings != null else {}
				_result["key_actions"] = binds.size()
				_result["inputmap_auto_attack"] = InputMap.has_action("auto_attack") and not InputMap.action_get_events("auto_attack").is_empty()
				# Rebind and restore through the real autoload: the key moves, then defaults come back.
				var moved: bool = settings != null and bool(settings.call("rebind", "auto_attack", KEY_Z))
				var after: Array = (settings.get("binds") as Dictionary).get("auto_attack", []) if settings != null else []
				_result["rebind_ok"] = moved and after.has(KEY_Z)
				if settings != null:
					settings.call("reset_binds")
				var win: Node = screen.get("_settings") as Node
				if win != null:
					win.call("close")
				_log("autotest: settings: %d key actions, rebind ok=%s" % [int(_result["key_actions"]), str(_result["rebind_ok"])])
				if int(_result["key_actions"]) < 30 or not bool(_result["rebind_ok"]) or not bool(_result["inputmap_auto_attack"]):
					_finish(false, "key bindings: %d actions, rebind ok=%s, auto_attack mapped=%s" % [
						int(_result["key_actions"]), str(_result["rebind_ok"]), str(_result["inputmap_auto_attack"])])
					return
				# Phase 9: the Credits screen, from ASSETS.md.
				screen.call("_open_credits")
				_polish_stage = 6
				_polish_at = _state_time + 0.6
		6:
			if _state_time >= _polish_at:
				_screenshot_now(dir.path_join("credits.png"))
				_polish_stage = 7
				_polish_at = _state_time + 0.3
		7:
			if _state_time >= _polish_at:
				var cw: Control = screen.get("_credits") as Control
				_result["credits_shown"] = cw != null and cw.visible
				if cw != null:
					cw.visible = false
				_polish_done = true
				_goto("login")


func _polish_report() -> void:
	if str(opts["polish"]) == "":
		return
	_result["window_title"] = get_window().title
	var audio: Node = get_tree().root.get_node_or_null("Audio")
	_result["sounds_played"] = int(audio.get("played")) if audio != null else 0
