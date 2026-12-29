## Autoload "Session": drives the login -> character select -> world flow over Net and keeps
## the account-level state the UI screens read.
extends Node

signal status_changed(text: String, is_error: bool)
signal auth_succeeded
signal char_list_updated
signal char_create_finished(ok: bool, message: String)
signal char_delete_finished(ok: bool, message: String)
signal entered_world(info: Dictionary)
signal enter_world_failed(message: String)
signal returned_to_select
signal session_ended(reason: String)
signal world_message(msg: Dictionary)
## First connection to a server: the UI must show the fingerprint and call trust_server().
signal trust_requested(server: String, fingerprint: String)
## Phase 8: the server's message of the day and population (after every handshake).
signal server_status_received(msg: Dictionary)
## Phase 8: a world is about to load (entering, or crossing into another zone): show the loading screen.
signal world_loading(zone_name: String)

const UI := preload("res://scripts/ui/ui.gd")
const Proto := preload("res://scripts/net/protocol.gd")
const SecureLogin := preload("res://scripts/net/secure_login.gd")
const SETTINGS_PATH: String = "user://settings.cfg"
const KNOWN_SERVERS_PATH: String = "user://known_servers.cfg"
const DEFAULT_PORT: int = 7777

var server_address: String = "127.0.0.1:7777"
var last_username: String = ""
var username: String = ""
var characters: Array[Dictionary] = []
var max_characters: int = 4
var create_options: Dictionary = {}
var world_info: Dictionary = {}
## Phase 24: the last WorldTime (the clock and the zone's weather) and when it came (ticks msec), kept so a
## world scene that starts after it still knows the time.
var world_time: Dictionary = {}
var world_time_at: int = 0
var in_world: bool = false
## Phase 60: the quests we left off the maps and the tracker (id -> true), from entering the world until leaving it: the
## world's screens are built anew in every zone.
var hidden_quests: Dictionary = {}
var tips_waiting: Array[String] = []  # Phase 78: the tips still to be told (ui/tips_ui.gd)
var entering_char_id: int = -1
var authenticated: bool = false
var server_status: Dictionary = {}
## The last movement input sequence the world sent (carried across zone changes).
var input_seq: int = 0

var _pending_user: String = ""
var _pending_pass: String = ""
var _pending_register: bool = false
## Where certificate pins live (the autotest driver points this at its own file).
var known_servers_path: String = KNOWN_SERVERS_PATH
var _server_ip: String = ""
var _hello: Dictionary = {}
var _login: SecureLogin = null


func _ready() -> void:
	_load_settings()
	Net.connected.connect(_on_connected)
	Net.connection_failed.connect(_on_connection_failed)
	Net.disconnected.connect(_on_disconnected)
	Net.message_received.connect(_on_message)


## Parses "host:port" (port optional). Returns [host, port] or [] if invalid.
static func parse_address(text: String) -> Array:
	var t: String = text.strip_edges()
	var host: String = t
	var port_text: String = str(DEFAULT_PORT)
	if t.begins_with("["):  # Phase 68: an IPv6 address: "[::1]" or "[::1]:7777"
		var close: int = t.find("]")
		if close < 0:
			return []
		host = t.substr(1, close - 1)
		var after: String = t.substr(close + 1)
		if after != "":
			if not after.begins_with(":"):
				return []
			port_text = after.substr(1)
		if not host.is_valid_ip_address():
			return []
	elif t.count(":") > 1:  # ... or bare: "::1"
		if not t.is_valid_ip_address():
			return []
	elif t.contains(":"):
		host = t.get_slice(":", 0)
		port_text = t.get_slice(":", 1)
	if host.is_empty() or not port_text.is_valid_int():
		return []
	var port: int = port_text.to_int()
	return [host, port] if port >= 1 and port <= 65535 else []


## Phase 68: under what a server's pin is kept: the same for every way of writing its address.
static func server_key(address: String) -> String:
	var p: Array = parse_address(address)
	return address.strip_edges().to_lower().replace(":", "_") if p.is_empty() else ("%s_%d" % [_plain_host(str(p[0])), int(p[1])]).replace(":", "_")


## A host in lower case; an IPv6 address written out ("::1" as "0:0:0:0:0:0:0:1"), as there are many ways to shorten one.
static func _plain_host(host: String) -> String:
	var h: String = host.to_lower().trim_suffix(".")
	if not h.contains(":"):
		return h
	var last: String = h.get_slice(":", h.count(":"))
	if last.contains("."):  # ("::ffff:10.0.0.1": its end as an IPv4 address)
		var b: PackedStringArray = last.split(".")
		if b.size() != 4:
			return h
		h = h.trim_suffix(last) + "%x:%x" % [b[0].to_int() * 256 + b[1].to_int(), b[2].to_int() * 256 + b[3].to_int()]
	var halves: PackedStringArray = h.split("::")
	var parts: PackedStringArray = halves[0].split(":", false)
	if halves.size() > 1:
		var tail: PackedStringArray = halves[1].split(":", false)
		while parts.size() + tail.size() < 8:
			parts.append("0")
		parts.append_array(tail)
	for i: int in parts.size():
		parts[i] = "%x" % parts[i].hex_to_int()
	return ":".join(parts)


## The entries a server's pin is kept under: ours, and as it was written (how they were kept before Phase 68).
static func pin_entries(cfg: ConfigFile, server: String) -> PackedStringArray:
	var out: PackedStringArray = PackedStringArray()
	for key: String in [server_key(server), server.replace(":", "_")]:
		if cfg.has_section_key("fingerprints", key) and not out.has(key):
			out.append(key)
	return out


## What this client calls itself to a server.
static func client_build() -> String:
	return "emberfall-client " + str(ProjectSettings.get_setting("application/config/version", "?"))


func login(address: String, user: String, password: String, register: bool) -> void:
	var parsed: Array = parse_address(address)
	if parsed.is_empty():
		status_changed.emit("Invalid server address. Use host or host:port.", true)
		return
	if user.strip_edges().is_empty() or password.is_empty():
		status_changed.emit("Enter a username and password.", true)
		return
	# Same limits the server enforces (server/src/auth/names.hpp); checked here for a quick answer.
	if user.strip_edges().length() < 3 or user.strip_edges().length() > 16:
		status_changed.emit("Username must be 3-16 characters.", true)
		return
	# Phase 19 (audit, low): counted in UTF-8 bytes, as the server counts it (accented letters take two).
	var pass_bytes: int = password.to_utf8_buffer().size()
	if pass_bytes < 8 or pass_bytes > 64:
		status_changed.emit("Password must be 8 to 64 bytes long (an accented letter counts as two).", true)
		return
	var host: String = str(parsed[0])
	var ip: String = host if host.is_valid_ip_address() else IP.resolve_hostname(host, IP.TYPE_ANY)
	if ip.is_empty():
		status_changed.emit("Could not resolve server address '%s'." % host, true)
		return
	server_address = address.strip_edges()
	last_username = user.strip_edges()
	_save_settings()
	_pending_user = last_username
	_pending_pass = password
	_pending_register = register
	authenticated = false
	in_world = false
	_server_ip = ip
	_cancel_login()
	status_changed.emit("Connecting to %s..." % server_address, false)
	var err: Error = Net.connect_to_server(ip, int(parsed[1]))
	if err != OK:
		status_changed.emit("Could not start connection (%s)." % error_string(err), true)


func request_char_list() -> void:
	Net.send(Proto.encode_char_list_request())


## gender: 0 = female, 1 = male (picks the model; see content/appearance.json).
## look: the face, hair and colours chosen (HeadMesh.pack; Phase 75).
func create_character(char_name: String, race: String, class_id: String, city: String, gender: int = 0, look: int = 0) -> void:
	Net.send(Proto.encode_char_create({"name": char_name, "race": race, "class_id": class_id, "city": city,
		"gender": clampi(gender, 0, 1), "look": look}))


func delete_character(char_id: int) -> void:
	Net.send(Proto.encode_char_delete({"char_id": char_id}))


func enter_world(char_id: int) -> void:
	entering_char_id = char_id
	world_loading.emit("")
	Net.send(Proto.encode_enter_world({"char_id": char_id}))


## In world: return to character select. At character select: disconnect.
func logout() -> void:
	if in_world:
		Net.send(Proto.encode_logout())
	else:
		quit_session("Logged out.")


## Answer to trust_requested: pin the fingerprint and continue, or abort the login.
func trust_server(accept: bool) -> void:
	if _hello.is_empty():
		# Phase 19 (audit M17): the connection went while the prompt was open: say so, don't hang.
		if accept:
			status_changed.emit("The connection to the server was lost. Please log in again.", true)
		return
	if not accept:
		_pending_pass = ""
		Net.close()
		status_changed.emit("Login cancelled: server not trusted.", true)
		return
	_set_known_fingerprint(server_address, SecureLogin.fingerprint(str(_hello["cert_pem"])))
	_start_secure_login()


func quit_session(reason: String) -> void:
	_cancel_login()
	Net.close()
	in_world = false
	authenticated = false
	session_ended.emit(reason)


func race_name(id: String) -> String:
	return _option_name("races", id)


func class_name_for(id: String) -> String:
	return _option_name("classes", id)


func city_name(id: String) -> String:
	return _option_name("cities", id)


func _option_name(kind: String, id: String) -> String:
	var list: Array = create_options.get(kind, [])
	for entry: Dictionary in list:
		if str(entry.get("id", "")) == id:
			return str(entry.get("name", id))
	return id.capitalize()


func _on_connected() -> void:
	_hello = {}  # Phase 19: one greeting per connection
	status_changed.emit("Connected. Checking version...", false)
	Net.send(Proto.encode_hello({"protocol_version": Proto.PROTOCOL_VERSION, "client_build": client_build()}))


func _on_connection_failed(reason: String) -> void:
	status_changed.emit(reason, true)


func _on_disconnected(reason: String) -> void:
	var was_active: bool = authenticated
	# Phase 19 (audit M17): nothing of the lost connection carries over (a trust prompt still open
	# then reports the loss instead of logging in on a dead connection).
	_hello = {}
	_pending_pass = ""
	_cancel_login()
	in_world = false
	authenticated = false
	if was_active:
		session_ended.emit(reason)
	else:
		status_changed.emit(reason, true)


func _on_message(msg: Dictionary) -> void:
	var id: int = msg["_id"]
	# Phase 19 (audit M3): before the connection is sealed only the greeting, the server status, a kick
	# and a refused login may arrive; anything else (a forged "logged in", world data) is ignored.
	if not Net.is_encrypted():
		var plain_ok: bool = id == Proto.HELLO_RESULT or id == Proto.SERVER_STATUS or id == Proto.KICK \
			or (id == Proto.AUTH_RESULT and not bool(msg["ok"]))
		if not plain_ok:
			return
	match id:
		Proto.HELLO_RESULT:
			if not _hello.is_empty():
				return  # Phase 19 (audit M3): one greeting per connection; a second cannot swap the server
			if bool(msg["ok"]):
				_on_hello_ok(msg)
			else:
				status_changed.emit(str(msg["message"]), true)
		Proto.SERVER_STATUS:
			server_status = msg
			server_status_received.emit(msg)
		Proto.AUTH_RESULT:
			_pending_pass = ""
			if bool(msg["ok"]):
				UI.sound("login_ok")
				authenticated = true
				username = _pending_user
				auth_succeeded.emit()
			else:
				# Close before notifying, so a listener that immediately retries gets a fresh connection.
				Net.close()
				status_changed.emit(str(msg["message"]), true)
		Proto.CREATE_OPTIONS:
			create_options = msg
		Proto.CHAR_LIST:
			max_characters = int(msg["max_characters"])
			characters.clear()
			for c: Dictionary in msg["characters"]:
				characters.append(c)
			char_list_updated.emit()
		Proto.CHAR_CREATE_RESULT:
			char_create_finished.emit(bool(msg["ok"]), str(msg["message"]))
		Proto.CHAR_DELETE_RESULT:
			char_delete_finished.emit(bool(msg["ok"]), str(msg["message"]))
		Proto.ENTER_WORLD_RESULT:
			if bool(msg["ok"]):
				if bool(msg.get("zone_change", false)):
					world_loading.emit(str(msg.get("zone_name", "")))
				else:
					hidden_quests = {}
					tips_waiting = []
				world_info = msg
				world_time = {}  # the new zone's WorldTime comes right after
				in_world = true
				entered_world.emit(msg)
			else:
				enter_world_failed.emit(str(msg["message"]))
		Proto.LOGOUT_RESULT:
			if in_world and bool(msg["ok"]):  # refused mid-fight (Phase 18): the server says why in chat
				in_world = false
				returned_to_select.emit()
		Proto.KICK:
			status_changed.emit(str(msg["reason"]), true)
		Proto.WORLD_TIME:
			world_time = msg
			world_time_at = Time.get_ticks_msec()
			if in_world:
				world_message.emit(msg)
		_:
			if in_world:
				world_message.emit(msg)


func _process(_delta: float) -> void:
	if _login != null:
		_login.poll()


# Checks the server certificate against the pin for this address (trust on first use, like SSH).
func _on_hello_ok(msg: Dictionary) -> void:
	_hello = msg
	var fp: String = SecureLogin.fingerprint(str(msg["cert_pem"]))
	if fp.is_empty():
		_abort_login("The server did not provide a valid certificate.")
		return
	var known: PackedStringArray = _known_fingerprints(server_address)
	if known.is_empty():
		status_changed.emit("New server: confirm its fingerprint to continue.", false)
		trust_requested.emit(server_address, fp)
	elif known.count(fp) != known.size():  # (two that do not agree: neither is taken on trust)
		var cfg: ConfigFile = ConfigFile.new()
		cfg.load(known_servers_path)
		_abort_login("WARNING: this server's identity has changed since you last connected (fingerprint %s). "
			% fp + "This can mean someone is intercepting your connection. If the server admin regenerated "
			+ "the certificate, remove %s from %s and try again." % [" and ".join(pin_entries(cfg, server_address)), ProjectSettings.globalize_path(known_servers_path)])
	else:
		_start_secure_login()


func _start_secure_login() -> void:
	status_changed.emit("Signing in securely...", false)
	var request: PackedByteArray = Proto.encode_tls_login({
		"username": _pending_user, "password": _pending_pass, "is_register": _pending_register,
		"session_nonce": str(_hello["session_nonce"]),
	})
	_pending_pass = ""
	_cancel_login()
	_login = SecureLogin.new()
	_login.finished.connect(_on_secure_login_finished)
	var err: Error = _login.start(_server_ip, int(_hello["login_port"]), str(_hello["cert_pem"]), request)
	if err != OK:
		_abort_login("Secure login could not start (%s)." % error_string(err))


func _on_secure_login_finished(ok: bool, response: PackedByteArray, error: String) -> void:
	_login = null
	if not ok:
		_abort_login(error)
		return
	var r: Dictionary = Proto.decode(response)
	if r.is_empty() or int(r["_id"]) != Proto.TLS_LOGIN_RESULT:
		_abort_login("The login server sent an invalid response.")
		return
	if not bool(r["ok"]):
		_abort_login(str(r["message"]))
		return
	var key: PackedByteArray = str(r["session_key"]).hex_decode()
	if key.size() != 32:
		_abort_login("The login server sent no valid session key.")
		return
	# The ticket goes unsealed; the server answers, and everything after, sealed with this key.
	Net.send(Proto.encode_ticket_login({"ticket": str(r["ticket"])}))
	Net.enable_encryption(key)


# Close before notifying, so a listener that immediately retries gets a fresh connection.
func _abort_login(message: String) -> void:
	_pending_pass = ""
	_cancel_login()
	Net.close()
	status_changed.emit(message, true)


func _cancel_login() -> void:
	if _login != null:
		_login.cancel()
		_login = null


## Every fingerprint kept for a server (there can be two from before Phase 68, under two ways of writing its address).
func _known_fingerprints(server: String) -> PackedStringArray:
	var out: PackedStringArray = PackedStringArray()
	var cfg: ConfigFile = ConfigFile.new()
	if cfg.load(known_servers_path) != OK:
		return out
	for key: String in pin_entries(cfg, server):
		out.append(str(cfg.get_value("fingerprints", key, "")))
	return out


func _set_known_fingerprint(server: String, fp: String) -> void:
	var cfg: ConfigFile = ConfigFile.new()
	cfg.load(known_servers_path)
	for key: String in pin_entries(cfg, server):
		cfg.erase_section_key("fingerprints", key)
	cfg.set_value("fingerprints", server_key(server), fp)
	cfg.save(known_servers_path)


func _load_settings() -> void:
	var cfg: ConfigFile = ConfigFile.new()
	if cfg.load(SETTINGS_PATH) == OK:
		server_address = str(cfg.get_value("login", "server", server_address))
		last_username = str(cfg.get_value("login", "username", ""))


func _save_settings() -> void:
	var cfg: ConfigFile = ConfigFile.new()
	cfg.set_value("login", "server", server_address)
	cfg.set_value("login", "username", last_username)
	cfg.save(SETTINGS_PATH)
