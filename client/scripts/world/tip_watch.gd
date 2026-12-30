## Phase 78: what about our character calls for a tip just now (content/tips.json `when`s that are a state of things; world.gd
## notes those that are an event: a death, a level, an invitation). Pure, so that the tests check it directly.
class_name TipWatch
extends RefCounted

const ItemDb := preload("res://scripts/ui/item_db.gd")
const HURT: float = 0.3        # of full health, in a fight
const TIRED: float = 0.15      # of full mana, out of one
const COIN_TO_SPEND: int = 60  # copper
const CON_YELLOW: int = 4


## `s`: level, class_id, class_armor, hp, max_hp, mana, max_mana, fighting, dead, coin, pack (item ids), worn (slot index -> item
## id), full (no room in the pack), spells (id -> anything), kind (of the zone), delve, night, companions (how many), guided.
static func of_state(s: Dictionary) -> Array[String]:
	var out: Array[String] = []
	if bool(s["dead"]) or int(s["max_hp"]) <= 0:
		return out
	var fighting: bool = bool(s["fighting"])
	if fighting and float(s["hp"]) < float(s["max_hp"]) * HURT:
		out.append("hurt")
	if not fighting and int(s["max_mana"]) > 0 and float(s["mana"]) < float(s["max_mana"]) * TIRED:
		out.append("tired")
	if bool(s["full"]):
		out.append("full_pack")
	if (s["pack"] as Array).any(func(id: String) -> bool: return learnable(ItemDb.item(id), s)):
		out.append("scroll")
	if not bool(s["guided"]) and (s["pack"] as Array).any(func(id: String) -> bool: return better(ItemDb.item(id), s)):
		out.append("better_gear")  # (the first steps have their own word for it)
	if int(s["companions"]) > 0:
		out.append("company")
	if bool(s["delve"]):
		out.append("delve")
	elif str(s["kind"]) == "dungeon":
		out.append("dungeon")
	elif str(s["kind"]) == "outdoor" and bool(s["night"]):
		out.append("dark")
	elif str(s["kind"]) == "hub" and not bool(s["guided"]) and int(s["coin"]) >= COIN_TO_SPEND:
		out.append("coin")
	return out


## A scroll of a spell our class learns, at our level, and has not learned.
static func learnable(it: Dictionary, s: Dictionary) -> bool:
	var learn: Dictionary = it.get("learn", {})
	return not learn.is_empty() and str(learn["class"]) == str(s["class_id"]) and int(learn["level"]) <= int(s["level"]) \
		and not (s["spells"] as Dictionary).has(str(it.get("spell", "")))


## Armour of our own kind, or jewelry, that we may put on and that is better than what is there in something and worse in nothing.
static func better(it: Dictionary, s: Dictionary) -> bool:
	if not str(it.get("kind", "")) in ["armor", "jewelry"] or int(it.get("req_level", 1)) > int(s["level"]):
		return false
	if it.has("armor") and str(it["armor"]) != str(s["class_armor"]):
		return false
	if it.has("classes") and not (it["classes"] as Array).has(str(s["class_id"])):
		return false
	var a: Dictionary = ItemDb.numbers(it)
	var b: Dictionary = ItemDb.numbers(ItemDb.comparison_item(it, s["worn"] as Dictionary))
	return a.keys().any(func(k: String) -> bool: return float(a[k]) > float(b.get(k, 0))) \
		and b.keys().all(func(k: String) -> bool: return float(a.get(k, 0)) >= float(b[k]))


## A creature one had better leave alone (what a target's con says, kind 0 being a creature that is nobody's).
static func too_strong(con: int, is_foe: bool) -> bool:
	return is_foe and con >= CON_YELLOW
