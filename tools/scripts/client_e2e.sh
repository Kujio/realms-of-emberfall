#!/usr/bin/env bash
# End-to-end test with the real Godot client: starts a server, runs two headless clients
# (Linux build of the same project) that register, create characters, enter the world,
# walk, chat, and must see each other; a third fights, loots, dies, and recovers its corpse; then a
# Wizard and a Cleric train at their trainers and kill with spells; a Tinkerling Magician sends its
# summoned pet in, and a Bard kills in melee while singing; two shoppers run the item economy; two players
# group, found and join a guild, and talk on both channels; a raid of two groups forms (Phase 14). Usage: tools/scripts/client_e2e.sh <godot> <build-dir> [port]
set -u
GODOT=$1
BUILD=${2:-build/release}
PORT=${3:-17877}
W=$(mktemp -d)
SP=""
# Never leave a server (and its ports) behind if the run is interrupted or fails midway.
cleanup() { [ -n "$SP" ] && kill -TERM "$SP" 2>/dev/null && wait "$SP" 2>/dev/null; SP=""; }
trap cleanup EXIT
trap 'cleanup; exit 130' INT TERM
# The Phase 1-5 runs play in the test zone (their camps, trainers and vendors are there).
EMBERFALL_START_ZONE=proving_flats EMBERFALL_DB_PATH="$W/t.db" EMBERFALL_LOG_DIR="$W/logs" EMBERFALL_PORT=$PORT EMBERFALL_HEALTH_PORT=0 \
  EMBERFALL_LOGIN_PORT=$((PORT + 2)) EMBERFALL_TLS_CERT="$W/tls/server.crt" EMBERFALL_TLS_KEY="$W/tls/server.key" \
  EMBERFALL_CONTENT_PATH=content "$BUILD/server/emberfall-server" > "$W/server.out" 2>&1 &
SP=$!
sleep 1
run_client() {  # user char race class city say result gender look the-other's-look
  timeout 90 "$GODOT" --headless --path client -- --autotest --server "127.0.0.1:$PORT" --user "$1" \
    --pass password123 --char "$2" --race "$3" --class "$4" --city "$5" --gender "$8" --look "$9" --expect-peer-look "${10}" --walk 6 --say "$6" \
    --expect-peers 1 --expect-models --expect-anims idle,run --reset-pins --result "$7" > "$7.log" 2>&1
}
# Both walk (the run animation), see each other, and load real models (one female, one male). Phase 75: each with a face,
# hair and colours of their own, which the other sees.
run_client e2ealice Ysolde highlander warrior emberhold "hello from A" "$W/a.json" 0 54661170 35918611 &
A=$!
run_client e2ebob Torvik deepkin shaman cragmouth "hello from B" "$W/b.json" 1 35918611 54661170 &
B=$!
# Phase 2 through the real UI code: kill and loot three rats, then die to a thornback boar,
# press Respawn, walk back, and recover the corpse with its pack.
timeout 400 "$GODOT" --headless --path client -- --autotest --server "127.0.0.1:$PORT" --user e2efighter   --pass password123 --char Brawna --fight 3 --camp 50,0 --die-at -51.4,191.2 --timeout 380 --reset-pins --expect-models --expect-voices --expect-anims idle,run,attack1,attack2,hit,death   --result "$W/c.json" > "$W/c.json.log" 2>&1 &
C=$!
fail=0
wait $A || fail=1
wait $B || fail=1
wait $C || { echo "FAIL: combat client"; fail=1; }
# Phase 3 through the real UI: a Wizard and then a Cleric buy a scroll from their trainer,
# scribe it, buff themselves, memorize it, and kill with spells.
timeout 300 "$GODOT" --headless --path client -- --autotest --server "127.0.0.1:$PORT" --user e2ewizard --pass password123 --char Pyrelle --class wizard --caster 2 --camp 40,0 --timeout 280 --reset-pins --expect-models --expect-anims idle,run,cast --result "$W/w.json" > "$W/w.json.log" 2>&1 || { echo "FAIL: wizard client"; fail=1; }
timeout 300 "$GODOT" --headless --path client -- --autotest --server "127.0.0.1:$PORT" --user e2ecleric --pass password123 --char Ansel --race deepkin --class cleric --city cragmouth --caster 2 --camp 40,0 --timeout 280 --reset-pins --expect-models --expect-anims idle,run,cast --gender 1 --result "$W/cl.json" > "$W/cl.json.log" 2>&1 || { echo "FAIL: cleric client"; fail=1; }
# Phase 4 through the real UI: a pet class and a Bard (new races, the pet window and the song indicator).
timeout 300 "$GODOT" --headless --path client -- --autotest --server "127.0.0.1:$PORT" --user e2emage --pass password123 --char Fizzwick --race tinkerling --class magician --city cragmouth --pet 2 --camp 40,0 --timeout 280 --reset-pins --expect-models --expect-anims idle,run,cast --result "$W/mg.json" > "$W/mg.json.log" 2>&1 || { echo "FAIL: magician client"; fail=1; }
# One at a time: two killers sharing the rat camp would each find the other's corpses first.
timeout 300 "$GODOT" --headless --path client -- --autotest --server "127.0.0.1:$PORT" --user e2ebard --pass password123 --char Lirael --class bard --bard 2 --camp 40,0 --timeout 280 --reset-pins --expect-models --expect-anims idle,run,attack1 --gender 0 --result "$W/bd.json" > "$W/bd.json.log" 2>&1 || { echo "FAIL: bard client"; fail=1; }
# Phase 5 through the real UI: the starting kit, a vendor (buy, equip, sell), food, the bank (an item
# and coin, in and out) and the auction board (list, then cancel), for a plate class and a cloth class.
timeout 200 "$GODOT" --headless --path client -- --autotest --server "127.0.0.1:$PORT" --user e2eshopper --pass password123 --char Hagglor --class warrior --items --timeout 180 --reset-pins --result "$W/it.json" > "$W/it.json.log" 2>&1 || { echo "FAIL: items client (warrior)"; fail=1; }
timeout 200 "$GODOT" --headless --path client -- --autotest --server "127.0.0.1:$PORT" --user e2eshopwiz --pass password123 --char Tallow --class wizard --items --timeout 180 --reset-pins --result "$W/iw.json" > "$W/iw.json.log" 2>&1 || { echo "FAIL: items client (wizard)"; fail=1; }
kill -TERM $SP
wait $SP || fail=1
SP=""

# Phase 6 through the real UI: a new Emberhold citizen starts in the city, walks out of the east gate
# into the Emberglade, into the Rattlebone Warren, and back out (four zone changes' worth of worlds).
EMBERFALL_DB_PATH="$W/t3.db" EMBERFALL_LOG_DIR="" EMBERFALL_PORT=$PORT EMBERFALL_HEALTH_PORT=0 \
  EMBERFALL_LOGIN_PORT=$((PORT + 2)) EMBERFALL_TLS_CERT="$W/tls/server.crt" EMBERFALL_TLS_KEY="$W/tls/server.key" \
  EMBERFALL_CONTENT_PATH=content "$BUILD/server/emberfall-server" > "$W/server3.out" 2>&1 &
SP=$!
sleep 1
timeout 300 "$GODOT" --headless --path client -- --autotest --server "127.0.0.1:$PORT" --user e2ewalker --pass password123 --char Wendolin --class warrior --zone-walk --timeout 280 --reset-pins --result "$W/zw.json" > "$W/zw.json.log" 2>&1 || { echo "FAIL: zone walk client"; fail=1; }
# ... and a quest through the dialogue window, the journal and the map.
timeout 120 "$GODOT" --headless --path client -- --autotest --server "127.0.0.1:$PORT" --user e2equester --pass password123 --char Questra --class paladin --quest --timeout 100 --reset-pins --result "$W/qs.json" > "$W/qs.json.log" 2>&1 || { echo "FAIL: quest client"; fail=1; }
# Phase 46: ... and the city's hawker and porter, met on their rounds (by day; at night the run says they are indoors).
timeout 200 "$GODOT" --headless --path client -- --autotest --server "127.0.0.1:$PORT" --user e2eerrand --pass password123 --char Errandra --class warrior --walkers --timeout 180 --reset-pins --result "$W/wk.json" > "$W/wk.json.log" 2>&1 || { echo "FAIL: walkers client"; fail=1; }
# Phase 7 through the real UI: two players find each other with /who, group (the invitation popup), found
# a guild and join it, and hear each other on the group and guild channels; then the guild is disbanded.
timeout 150 "$GODOT" --headless --path client -- --autotest --server "127.0.0.1:$PORT" --user e2elead --pass password123 --char Leora --class cleric --social lead --partner Joryn --guild "Emberfall Testers" --timeout 130 --reset-pins --result "$W/sl.json" > "$W/sl.json.log" 2>&1 &
SL=$!
timeout 150 "$GODOT" --headless --path client -- --autotest --server "127.0.0.1:$PORT" --user e2ejoin --pass password123 --char Joryn --class warrior --social join --partner Leora --timeout 130 --reset-pins --result "$W/sj.json" > "$W/sj.json.log" 2>&1 &
SJ=$!
wait $SL || { echo "FAIL: social client (leader)"; fail=1; }
wait $SJ || { echo "FAIL: social client (member)"; fail=1; }
# Phase 64 through the real UI: one puts up a notice on the group board, the other finds it, asks, and is let in.
timeout 150 "$GODOT" --headless --path client -- --autotest --server "127.0.0.1:$PORT" --user e2eposter --pass password123 --char Aldwin --class warrior --board lead --partner Brisela --timeout 130 --reset-pins --result "$W/bl.json" > "$W/bl.json.log" 2>&1 &
BL=$!
timeout 150 "$GODOT" --headless --path client -- --autotest --server "127.0.0.1:$PORT" --user e2easker --pass password123 --char Brisela --class cleric --board join --partner Aldwin --timeout 130 --reset-pins --result "$W/bj.json" > "$W/bj.json.log" 2>&1 &
BJ=$!
wait $BL || { echo "FAIL: group board client (poster)"; fail=1; }
wait $BJ || { echo "FAIL: group board client (asker)"; fail=1; }
# Phase 14 through the real UI: the client groups with a bot, then raids with a second bot group (whose
# leader forms it on a timer); it speaks on the raid channel, opens the raid window and disbands. Every
# bot must see the raid of four, and one must hear the client on the raid channel.
"$BUILD/tools/bot/emberfall-bot" --port "$PORT" --user e2erpart --name Rinna --class cleric --duration 110 --accept-invites --expect-raid 4 > "$W/rb1.out" 2>&1 &
RB1=$!
"$BUILD/tools/bot/emberfall-bot" --port "$PORT" --user e2erother --name Rollo --duration 110 --accept-invites --expect-raid 4 --commands "3:invite Rosa|8:invite Rosa|13:invite Rosa" > "$W/rb2.out" 2>&1 &
RB2=$!
"$BUILD/tools/bot/emberfall-bot" --port "$PORT" --user e2erfour --name Rosa --class wizard --duration 110 --accept-invites --expect-raid 4 --expect-raid-chat "raid check from the autotest" > "$W/rb3.out" 2>&1 &
RB3=$!
timeout 100 "$GODOT" --headless --path client -- --autotest --server "127.0.0.1:$PORT" --user e2eraider --pass password123 --char Ravena --class warrior --raid Rollo --partner Rinna --timeout 80 --reset-pins --result "$W/rd.json" > "$W/rd.json.log" 2>&1 || { echo "FAIL: raid client"; fail=1; }
for p in $RB1 $RB2 $RB3; do wait $p || { echo "FAIL: raid bot"; fail=1; }; done
kill -TERM $SP
wait $SP || fail=1
SP=""

# Phase 75 through the real UI: a character from before there were looks to choose has one free visit to a barber (as the
# upgrade of the database leaves them); what is chosen there is kept, and the visit used up.
python3 - "$W/t3.db" <<'PY' || { echo "FAIL: no Questra in the database"; fail=1; }
import sqlite3, sys
db = sqlite3.connect(sys.argv[1])
n = db.execute("UPDATE characters SET free_restyles = 1 WHERE name = 'Questra' AND look = 0").rowcount
db.execute("UPDATE accounts SET is_admin = 1 WHERE username = 'e2equester'")
db.commit()
sys.exit(n != 1)
PY
EMBERFALL_DB_PATH="$W/t3.db" EMBERFALL_LOG_DIR="" EMBERFALL_PORT=$PORT EMBERFALL_HEALTH_PORT=0 \
  EMBERFALL_LOGIN_PORT=$((PORT + 2)) EMBERFALL_TLS_CERT="$W/tls/server.crt" EMBERFALL_TLS_KEY="$W/tls/server.key" \
  EMBERFALL_CONTENT_PATH=content "$BUILD/server/emberfall-server" > "$W/server4.out" 2>&1 &
SP=$!
sleep 1
timeout 120 "$GODOT" --headless --path client -- --autotest --server "127.0.0.1:$PORT" --user e2equester --pass password123 --char Questra --class paladin --barber --timeout 100 --reset-pins --result "$W/bb.json" > "$W/bb.json.log" 2>&1 || { echo "FAIL: barber client"; fail=1; }
# Phase 76 through the real UI: down into a delve and deeper, a floor held shut by wards, then an elder's floor: its doors,
# and one thing taken out of the hoard behind it. (With admin commands, which Questra may give since just now.)
timeout 240 "$GODOT" --headless --path client -- --autotest --server "127.0.0.1:$PORT" --user e2equester --pass password123 --char Questra --class paladin --delve 20 --timeout 220 --reset-pins --result "$W/dv.json" > "$W/dv.json.log" 2>&1 || { echo "FAIL: delve client"; fail=1; }
# Phase 78: somebody new, led by the guide card alone from their first minute to their first fight, in a city of their own.
timeout 260 "$GODOT" --headless --path client -- --autotest --server "127.0.0.1:$PORT" --user e2enewcomer --pass password123 --char Silwen --race vaelith --class wizard --city thornwood --first-steps --timeout 240 --reset-pins --result "$W/fs.json" > "$W/fs.json.log" 2>&1 || { echo "FAIL: first steps client"; fail=1; }
# Phase 79: a lesson, from the trainer who offers it, by the scroll it asks for and two fights begun from afar, to the end.
timeout 220 "$GODOT" --headless --path client -- --autotest --server "127.0.0.1:$PORT" --user e2equester --pass password123 --char Quillan --class wizard --lessons --timeout 200 --reset-pins --result "$W/ls.json" > "$W/ls.json.log" 2>&1 || { echo "FAIL: lessons client"; fail=1; }
# Phase 77: a guild, its crest on a cloak, and each of the three halls, in by the steward and out by the door.
timeout 180 "$GODOT" --headless --path client -- --autotest --server "127.0.0.1:$PORT" --user e2equester --pass password123 --char Questra --class paladin --hall --timeout 160 --reset-pins --result "$W/gh.json" > "$W/gh.json.log" 2>&1 || { echo "FAIL: guild hall client"; fail=1; }
# Phase 86: a home bought, furnished (once with the mouse), walked about in, its chest filled; then the largest, and out of its door.
timeout 220 "$GODOT" --headless --path client -- --autotest --server "127.0.0.1:$PORT" --user e2equester --pass password123 --char Questra --class paladin --home --timeout 200 --reset-pins --result "$W/hm.json" > "$W/hm.json.log" 2>&1 || { echo "FAIL: home client"; fail=1; }
kill -TERM $SP
wait $SP || fail=1
SP=""
python3 - "$W/t3.db" "$W/bb.json" <<'PY' || { echo "FAIL: the new look was not saved"; fail=1; }
import json, sqlite3, sys
look, free = sqlite3.connect(sys.argv[1]).execute("SELECT look, free_restyles FROM characters WHERE name = 'Questra'").fetchone()
print(f"the barber's customer: look {look:#x}, {free} free visits left")
sys.exit(look != int(json.load(open(sys.argv[2]))["restyled"]["look"]) or free != 0)
PY

# Same address, new certificate: a client that pinned the old one must refuse to send its password.
EMBERFALL_DB_PATH="$W/t2.db" EMBERFALL_LOG_DIR="" EMBERFALL_PORT=$PORT EMBERFALL_HEALTH_PORT=0 \
  EMBERFALL_LOGIN_PORT=$((PORT + 2)) EMBERFALL_TLS_CERT="$W/tls2/server.crt" EMBERFALL_TLS_KEY="$W/tls2/server.key" \
  EMBERFALL_CONTENT_PATH=content "$BUILD/server/emberfall-server" > "$W/server2.out" 2>&1 &
SP=$!
sleep 1
timeout 60 "$GODOT" --headless --path client -- --autotest --server "127.0.0.1:$PORT" --user e2ealice \
  --pass password123 --char Ysolde --expect-error "identity has changed" --result "$W/pin.json" > "$W/pin.json.log" 2>&1 \
  || { echo "FAIL: client did not refuse a changed server certificate"; fail=1; }
# "TLS login: " (with the colon) is only logged for actual login attempts.
grep -q "TLS login: " "$W/server2.out" && { echo "FAIL: password reached the impostor server"; fail=1; }
kill -TERM $SP
wait $SP || fail=1
SP=""

for f in "$W/a.json" "$W/b.json" "$W/c.json" "$W/w.json" "$W/cl.json" "$W/mg.json" "$W/bd.json" "$W/it.json" "$W/iw.json" "$W/zw.json" "$W/qs.json" "$W/wk.json" "$W/sl.json" "$W/sj.json" "$W/bl.json" "$W/bj.json" "$W/bb.json" "$W/fs.json" "$W/pin.json" "$W/rd.json"; do
  echo "== $f"; cat "$f" 2>/dev/null || { echo "(missing)"; fail=1; }; echo
done
grep -h "SCRIPT ERROR" "$W"/*.log && fail=1
[ $fail -eq 0 ] && echo "CLIENT E2E PASSED" || { echo "CLIENT E2E FAILED (see $W)"; tail -20 "$W"/*.log; }
exit $fail
