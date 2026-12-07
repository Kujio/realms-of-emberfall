## Autoload "Audio" (Phase 8): plays named sound events from res://data/sounds.json on the mixer buses
## the Settings autoload creates. A small pool of players is reused; a missing event or file is silent.
## Phase 9: an event may list several files (one is picked each time) and a pitch; MP3 and Ogg loops;
## a music and an ambience channel that crossfade, chosen per zone (zone id, then biome) from the same
## file (content/audio.json); footsteps per surface; cast and impact sounds per resist school; and the
## boss names, so boss fights get their own music.
## Phase 28: the login theme, and creature voices that sound from where the mob stands (a pool of 3D
## players), chosen by the mob's model.
extends Node

const SOUNDS_PATH: String = "res://data/sounds.json"
const Effects := preload("res://scripts/world/effects.gd")
const POOL_SIZE: int = 12

const FADE_S: float = 2.0
const SCHOOLS: Array[String] = ["none", "magic", "fire", "cold", "poison", "disease"]

var _doc: Dictionary = {}
var _events: Dictionary = {}
## The looping event each channel ("music", "ambience", and since Phase 24 "weather") plays now
## ("" = silent), and its player.
var channel_event: Dictionary = {"music": "", "ambience": "", "weather": ""}
var _channel_player: Dictionary = {}
var _streams: Dictionary = {}
var _pool: Array[AudioStreamPlayer] = []
var _next: int = 0
var _loops: Dictionary = {}  # event -> AudioStreamPlayer
var played: int = 0  # for tests and the autotest driver
## Phase 28: creature voices, from a small pool of 3D players.
const VOICE_POOL_SIZE: int = 8
const VOICE_UNIT_SIZE: float = 8.0
var _voice_pool: Array[AudioStreamPlayer3D] = []
var _voice_next: int = 0
var voices_played: int = 0  # for tests and the autotest driver
## Phase 23: when each (source, spell) last played its impact, in ms (one sound per application).
const IMPACT_WINDOW_MS: int = 300
var _impact_at: Dictionary = {}


func _ready() -> void:
	_doc = load_doc(SOUNDS_PATH)
	_events = _doc.get("events", {}) as Dictionary
	for i: int in POOL_SIZE:
		var p: AudioStreamPlayer = AudioStreamPlayer.new()
		add_child(p)
		_pool.append(p)
	for i: int in VOICE_POOL_SIZE:
		var v: AudioStreamPlayer3D = AudioStreamPlayer3D.new()
		v.name = "Voice%d" % i
		v.unit_size = VOICE_UNIT_SIZE
		v.max_distance = voice_max_distance()
		add_child(v)
		_voice_pool.append(v)


static func load_doc(path: String) -> Dictionary:
	var f: FileAccess = FileAccess.open(path, FileAccess.READ)
	if f == null:
		return {}
	var parsed: Variant = JSON.parse_string(f.get_as_text())
	if parsed is Dictionary and (parsed as Dictionary).get("events") is Dictionary:
		return parsed as Dictionary
	return {}


static func load_events(path: String) -> Dictionary:
	return load_doc(path).get("events", {}) as Dictionary


func has_event(event: String) -> bool:
	return _events.has(event)


## One of the event's files (a random one when it lists several), loaded once and set to loop when the
## event loops.
func _stream(event: String) -> AudioStream:
	var def: Dictionary = _events.get(event, {})
	var files: Array = def.get("files", []) as Array
	var path: String = str(files[randi() % files.size()]) if not files.is_empty() else str(def.get("file", ""))
	var key: String = event + "|" + path
	if _streams.has(key):
		return _streams[key]
	var s: AudioStream = null
	if path != "" and ResourceLoader.exists(path):
		s = load(path) as AudioStream
		if bool(def.get("loop", false)) and s != null:
			s = s.duplicate() as AudioStream
			if s is AudioStreamWAV:
				var wav: AudioStreamWAV = s as AudioStreamWAV
				wav.loop_mode = AudioStreamWAV.LOOP_FORWARD
				wav.loop_begin = 0
				wav.loop_end = int(wav.get_length() * float(wav.mix_rate))
			elif s is AudioStreamMP3:
				(s as AudioStreamMP3).loop = true
			elif s is AudioStreamOggVorbis:
				(s as AudioStreamOggVorbis).loop = true
	_streams[key] = s
	return s


## One-shot sound. `pitch_jitter` varies repeated sounds (hits) slightly; `pitch` shifts it (schools).
func play(event: String, pitch_jitter: float = 0.0, pitch: float = 1.0) -> void:
	var s: AudioStream = _stream(event)
	if s == null or _pool.is_empty():
		return
	var def: Dictionary = _events[event]
	var p: AudioStreamPlayer = _pool[_next]
	_next = (_next + 1) % _pool.size()
	p.stream = s
	p.bus = str(def.get("bus", "SFX"))
	p.volume_db = float(def.get("volume_db", 0.0))
	p.pitch_scale = float(def.get("pitch", 1.0)) * pitch * (1.0 + randf_range(-pitch_jitter, pitch_jitter))
	p.play()
	played += 1


## A looping sound (ambience) until stop_loop(); starting it again is a no-op.
func play_loop(event: String) -> void:
	if _loops.has(event):
		return
	var s: AudioStream = _stream(event)
	if s == null:
		return
	var def: Dictionary = _events[event]
	var p: AudioStreamPlayer = AudioStreamPlayer.new()
	p.stream = s
	p.bus = str(def.get("bus", "Music"))
	p.volume_db = float(def.get("volume_db", 0.0))
	add_child(p)
	p.play()
	_loops[event] = p


func stop_loop(event: String) -> void:
	var p: AudioStreamPlayer = _loops.get(event)
	if p != null:
		p.queue_free()
	_loops.erase(event)


# ------------------------------------------------------------------------------ music and ambience

## Plays `event` on a channel ("music", "ambience" or "weather"), fading the old one out and the new one
## in; "" fades the channel out. `gain_db` is added to the event's volume (Phase 24: the weather plays
## louder as it is stronger); the same event again only moves to its new gain.
func set_channel(channel: String, event: String, gain_db: float = 0.0) -> void:
	if str(channel_event.get(channel, "")) == event:
		var cur: AudioStreamPlayer = _channel_player.get(channel) as AudioStreamPlayer
		if event != "" and cur != null and is_instance_valid(cur) and not is_equal_approx(float(cur.get_meta("gain", 0.0)), gain_db):
			var was: Tween = cur.get_meta("fade", null) as Tween
			if was != null and was.is_valid():
				was.kill()
			cur.set_meta("gain", gain_db)
			var to: Tween = cur.create_tween()
			to.tween_property(cur, "volume_db", float((_events[event] as Dictionary).get("volume_db", 0.0)) + gain_db, FADE_S)
			cur.set_meta("fade", to)
		return
	channel_event[channel] = event
	var old: AudioStreamPlayer = _channel_player.get(channel) as AudioStreamPlayer
	if old != null and is_instance_valid(old):
		# Phase 19 (audit M18): a fade-in still running would fight the fade-out (volume jumps): stop it.
		var fading_in: Tween = old.get_meta("fade", null) as Tween
		if fading_in != null and fading_in.is_valid():
			fading_in.kill()
		var out: Tween = old.create_tween()
		out.tween_property(old, "volume_db", -60.0, FADE_S)
		out.tween_callback(old.queue_free)
	_channel_player.erase(channel)
	if event == "":
		return
	var s: AudioStream = _stream(event)
	if s == null:
		return
	var def: Dictionary = _events[event]
	var p: AudioStreamPlayer = AudioStreamPlayer.new()
	p.stream = s
	p.bus = str(def.get("bus", "Music"))
	p.volume_db = -60.0
	add_child(p)
	p.play()
	var target: float = float(def.get("volume_db", 0.0)) + gain_db
	p.set_meta("gain", gain_db)
	var fade_in: Tween = p.create_tween()
	fade_in.tween_property(p, "volume_db", target, FADE_S)
	p.set_meta("fade", fade_in)
	_channel_player[channel] = p


## The music or ambience event a zone plays: by zone id, then by biome (a list picks one by the zone's
## id, so neighbouring zones of a biome vary), then the default.
func zone_event(kind: String, zone_id: String, biome: String) -> String:
	var sec: Dictionary = _doc.get(kind, {}) as Dictionary
	var v: Variant = (sec.get("zones", {}) as Dictionary).get(zone_id)
	if v == null:
		v = (sec.get("biomes", {}) as Dictionary).get(biome, sec.get("default", ""))
	if v is Array:
		var a: Array = v as Array
		return str(a[absi(hash(zone_id)) % a.size()]) if not a.is_empty() else ""
	return str(v)


## 0 = not a boss, 1 = a boss, 2 = a raid boss (by mob name).
func boss_kind(mob_name: String) -> int:
	var b: Variant = (_doc.get("bosses", {}) as Dictionary).get(mob_name)
	return 0 if b == null else (2 if bool(b) else 1)


## The music for a fight: a boss's or raid boss's, the combat music for a mob `level_gap` above us,
## or "" (the zone's own music).
func fight_music(mob_name: String, level_gap: int) -> String:
	match boss_kind(mob_name):
		2:
			return str(_doc.get("raid_boss_music", ""))
		1:
			return str(_doc.get("boss_music", ""))
	var cm: Dictionary = _doc.get("combat_music", {}) as Dictionary
	if not cm.is_empty() and level_gap >= int(cm.get("min_level_gap", 99)):
		return str(cm.get("event", ""))
	return ""


## The footstep event for a biome's surface, and the distance between steps.
func step_event(biome: String) -> String:
	var fs: Dictionary = _doc.get("footsteps", {}) as Dictionary
	var surface: String = str((fs.get("biomes", {}) as Dictionary).get(biome, fs.get("default", "stone")))
	return str((fs.get("surfaces", {}) as Dictionary).get(surface, ""))


func step_metres() -> float:
	return float((_doc.get("footsteps", {}) as Dictionary).get("step_metres", 1.7))


## A spell's cast or impact sound for its resist school (index 0..5), pitched per school. Phase 23: the
## impact of `ability` whose look is one of audio.json's `effects` (lightning, a smite, a meteor) plays
## that effect's own sound instead.
func play_school(which: String, school: int, ability: String = "") -> void:
	var sc: Dictionary = (_doc.get("schools", {}) as Dictionary).get(SCHOOLS[clampi(school, 0, SCHOOLS.size() - 1)], {}) as Dictionary
	var ev: String = str(sc.get(which, "spell_cast" if which == "cast" else "spell_land"))
	var own: String = signature_sound(ability) if which == "impact" else ""
	if own != "":
		play(own, 0.05)
		return
	play(ev, 0.05, float(sc.get("pitch", 1.0)))


## Phase 23: the impact of `ability` cast by `source`, once per application: a spell's events within
## IMPACT_WINDOW_MS of each other (a nuke and the snare it carries, an area spell's targets) sound once.
## Returns whether it played.
func play_impact(source: int, school: int, ability: String) -> bool:
	var key: String = "%d|%s" % [source, ability]
	var now: int = Time.get_ticks_msec()
	if now - int(_impact_at.get(key, -100000)) < IMPACT_WINDOW_MS:
		return false
	for k: Variant in _impact_at.keys():  # forget old applications so the table stays small
		if now - int(_impact_at[k]) >= IMPACT_WINDOW_MS:
			_impact_at.erase(k)
	_impact_at[key] = now
	play_school("impact", school, ability)
	return true


## Phase 23: the sound audio.json's `effects` gives `ability`'s look, or "": first how it travels (its
## projectile, beam or strike), then how it lands (its own impact override, else what its projectile
## lands as).
func signature_sound(ability: String) -> String:
	if ability == "":
		return ""
	var by_fx: Dictionary = _doc.get("effects", {}) as Dictionary
	var proj: String = Effects.projectile_for(ability)
	var lands: String = Effects.impact_override(ability)
	if lands == "" and proj != "":
		lands = str(Effects.effect(proj).get("impact", ""))
	for fx_id: String in [proj, lands]:
		var ev: String = str(by_fx.get(fx_id, "")) if fx_id != "" else ""
		if ev != "" and _events.has(ev):
			return ev
	return ""


# ------------------------------------------------------------------------------ Phase 28

## The music of the login, character select and create screens ("" = none).
func login_music() -> String:
	return str(_doc.get("login_music", ""))


func _voices() -> Dictionary:
	return _doc.get("voices", {}) as Dictionary


## The voice family of a mob drawn by `model` ("" = it makes no sound of its own).
func voice_family(model: String) -> String:
	return str((_doc.get("voice_models", {}) as Dictionary).get(model, ""))


## The event a mob drawn by `model` sounds for `what` ("aggro" or "death") and its pitch, or {} when it
## has none. A family without a death cry uses its aggro event, pitched down.
func voice_for(model: String, what: String) -> Dictionary:
	var family: String = voice_family(model)
	if family == "":
		return {}
	var fdef: Dictionary = (_voices().get("families", {}) as Dictionary).get(family, {}) as Dictionary
	var ev: String = str(fdef.get(what, ""))
	var pitch: float = 1.0
	if ev == "" and what == "death":
		ev = str(fdef.get("aggro", ""))
		pitch = float(_voices().get("death_pitch", 0.85))
	if ev == "" or not _events.has(ev):
		return {}
	return {"event": ev, "pitch": pitch}


func voice_max_distance() -> float:
	return float(_voices().get("max_distance", 45.0))


## How long a mob goes without striking before its next strike starts a new fight (and speaks again).
func voice_engage_seconds() -> float:
	return float(_voices().get("engage_seconds", 20.0))


## A one-shot sound from `pos` in the world, fading with distance. Returns whether it played.
func play_at(event: String, pos: Vector3, pitch: float = 1.0, pitch_jitter: float = 0.0) -> bool:
	var s: AudioStream = _stream(event)
	if s == null or _voice_pool.is_empty():
		return false
	var def: Dictionary = _events[event]
	var p: AudioStreamPlayer3D = _voice_pool[_voice_next]
	_voice_next = (_voice_next + 1) % _voice_pool.size()
	p.stream = s
	p.bus = str(def.get("bus", "SFX"))
	p.volume_db = float(def.get("volume_db", 0.0))
	p.pitch_scale = float(def.get("pitch", 1.0)) * pitch * (1.0 + randf_range(-pitch_jitter, pitch_jitter))
	p.global_position = pos
	p.play()
	voices_played += 1
	return true


## A mob's voice ("aggro" as it first strikes, "death" as it dies) from where it stands; a bigger
## creature (its `scale`) sounds deeper. Returns whether it played.
func mob_voice(model: String, what: String, pos: Vector3, scale: float = 1.0) -> bool:
	var v: Dictionary = voice_for(model, what)
	if v.is_empty():
		return false
	var size_pitch: float = clampf(1.0 / sqrt(maxf(scale, 0.05)), 0.7, 1.4)
	return play_at(str(v["event"]), pos, float(v["pitch"]) * size_pitch, 0.06)
