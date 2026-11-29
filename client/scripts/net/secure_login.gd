## One TLS round trip to the server's login service: connect over TCP, verify the server presents
## exactly the pinned certificate, send one framed request, read one framed response.
## Passwords only ever travel through here, never over the ENet game connection.
extends RefCounted

signal finished(ok: bool, response: PackedByteArray, error: String)

## Must match the CN/SAN of the server's certificate (server/src/net/tls.hpp kTlsServerName).
const TLS_SERVER_NAME: String = "emberfall-server"
const TIMEOUT_MS: int = 20000
const MAX_FRAME: int = 4096

enum Phase { IDLE, CONNECTING, HANDSHAKING, AWAITING, DONE }

var _phase: Phase = Phase.IDLE
var _tcp: StreamPeerTCP = null
var _tls: StreamPeerTLS = null
var _cert: X509Certificate = null
var _deadline: int = 0
var _request: PackedByteArray = PackedByteArray()
var _buffer: PackedByteArray = PackedByteArray()


## The base64 body of the one certificate in `cert_pem`, or "" unless it holds exactly one certificate and
## nothing else (Phase 18: a second certificate appended after the pinned one would otherwise be trusted
## too, since loading a PEM loads every certificate in it).
static func certificate_body(cert_pem: String) -> String:
	var body: String = ""
	var state: int = 0  # 0 before the block, 1 inside it, 2 after it
	for line: String in cert_pem.split("\n"):
		var l: String = line.strip_edges()
		if l.is_empty():
			continue
		if state == 0 and l == "-----BEGIN CERTIFICATE-----":
			state = 1
		elif state == 1 and l == "-----END CERTIFICATE-----":
			state = 2
		elif state == 1 and not l.begins_with("-----"):
			body += l
		else:
			return ""  # text outside the block, a second block, or a broken one
	if state != 2 or body.is_empty():
		return ""
	return body


## The certificate as a PEM holding only that one block (what the TLS connection is told to trust).
static func single_certificate(cert_pem: String) -> String:
	var body: String = certificate_body(cert_pem)
	if body.is_empty():
		return ""
	var lines: PackedStringArray = PackedStringArray(["-----BEGIN CERTIFICATE-----"])
	for i: int in range(0, body.length(), 64):
		lines.append(body.substr(i, 64))
	lines.append("-----END CERTIFICATE-----")
	return "\n".join(lines) + "\n"


## SHA-256 over the certificate's DER, formatted like `openssl x509 -fingerprint -sha256`; "" when the PEM
## is not exactly one valid certificate.
static func fingerprint(cert_pem: String) -> String:
	var body: String = certificate_body(cert_pem)
	if body.is_empty():
		return ""
	var der: PackedByteArray = Marshalls.base64_to_raw(body)
	if der.is_empty():
		return ""  # not base64
	var ctx: HashingContext = HashingContext.new()
	ctx.start(HashingContext.HASH_SHA256)
	ctx.update(der)
	var digest: PackedByteArray = ctx.finish()
	var parts: PackedStringArray = PackedStringArray()
	for b: int in digest:
		parts.append("%02X" % b)
	return ":".join(parts)


func start(ip: String, port: int, cert_pem: String, request_packet: PackedByteArray) -> Error:
	# Only the one pinned certificate is trusted, never anything sent along with it.
	var single: String = single_certificate(cert_pem)
	if single.is_empty():
		return ERR_INVALID_DATA
	_cert = X509Certificate.new()
	var err: Error = _cert.load_from_string(single)
	if err != OK:
		return err
	_tcp = StreamPeerTCP.new()
	err = _tcp.connect_to_host(ip, port)
	if err != OK:
		return err
	_request = PackedByteArray()
	_request.resize(2)
	_request.encode_u16(0, request_packet.size())
	_request.append_array(request_packet)
	_buffer = PackedByteArray()
	_deadline = Time.get_ticks_msec() + TIMEOUT_MS
	_phase = Phase.CONNECTING
	return OK


func is_active() -> bool:
	return _phase != Phase.IDLE and _phase != Phase.DONE


func cancel() -> void:
	_close()
	_phase = Phase.DONE


## Drive the exchange; call once per frame while active.
func poll() -> void:
	if not is_active():
		return
	if Time.get_ticks_msec() > _deadline:
		_fail("The login server did not respond in time.")
		return
	match _phase:
		Phase.CONNECTING:
			_tcp.poll()
			var st: StreamPeerTCP.Status = _tcp.get_status()
			if st == StreamPeerTCP.STATUS_CONNECTED:
				_tls = StreamPeerTLS.new()
				var err: Error = _tls.connect_to_stream(_tcp, TLS_SERVER_NAME, TLSOptions.client(_cert))
				if err != OK:
					_fail("Secure login could not start (%s)." % error_string(err))
					return
				_phase = Phase.HANDSHAKING
			elif st == StreamPeerTCP.STATUS_ERROR or st == StreamPeerTCP.STATUS_NONE:
				_fail("Could not reach the login service on the server.")
		Phase.HANDSHAKING:
			_tls.poll()
			var st: StreamPeerTLS.Status = _tls.get_status()
			if st == StreamPeerTLS.STATUS_CONNECTED:
				if _tls.put_data(_request) != OK:
					_fail("Could not send the login request.")
					return
				_phase = Phase.AWAITING
			elif st != StreamPeerTLS.STATUS_HANDSHAKING:
				_fail("Secure login failed: the server's certificate did not match the one you trusted.")
		Phase.AWAITING:
			_tls.poll()
			var avail: int = _tls.get_available_bytes()
			if avail > 0:
				var res: Array = _tls.get_partial_data(avail)
				if int(res[0]) == OK:
					var chunk: PackedByteArray = res[1]
					_buffer.append_array(chunk)
			if _buffer.size() >= 2:
				var n: int = _buffer.decode_u16(0)
				if n == 0 or n > MAX_FRAME:
					_fail("The login server sent an invalid response.")
					return
				if _buffer.size() >= 2 + n:
					var payload: PackedByteArray = _buffer.slice(2, 2 + n)
					_close()
					_phase = Phase.DONE
					finished.emit(true, payload, "")
					return
			if _tls.get_status() != StreamPeerTLS.STATUS_CONNECTED:
				_fail("The login server closed the connection.")


func _fail(message: String) -> void:
	_close()
	_phase = Phase.DONE
	finished.emit(false, PackedByteArray(), message)


func _close() -> void:
	if _tls != null:
		_tls.disconnect_from_stream()
	elif _tcp != null:
		_tcp.disconnect_from_host()
	_tls = null
	_tcp = null
