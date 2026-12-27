## Phase 71: the modelled dungeon pieces, a kit for each kind of place (assets/dungeon/<kit>.glb, made by
## tools/blender/build_dungeon.py). A biome names its kit in environments.json ('architecture' 'kit'); dungeon_architecture.gd
## asks for a piece by name and puts its own generated shape there when there is none. Pieces are modelled for cells of
## CELL metres, so a layout with any other cell gets none.
extends RefCounted

const DIR: String = "res://assets/dungeon"
const CELL: float = 4.0

static var _kits: Dictionary = {}


## Every piece of a kit by its name; {} for an unknown one.
static func pieces(kit: String) -> Dictionary:
	if kit == "":
		return {}
	if _kits.has(kit):
		return _kits[kit]
	var out: Dictionary = {}
	var path: String = DIR.path_join(kit + ".glb")
	var ps: PackedScene = load(path) as PackedScene if ResourceLoader.exists(path) else null
	if ps == null:
		push_warning("dungeon kit: no %s" % path)
	else:
		var root: Node = ps.instantiate()
		for n: Node in root.find_children("*", "MeshInstance3D", true, false):
			out[str(n.name)] = (n as MeshInstance3D).mesh
		root.free()
	_kits[kit] = out
	return out


## The piece `name` of the biome's kit, or null: no kit, no such piece in it, or cells it was not made for.
static func piece(a: Dictionary, cell: float, name: String) -> Mesh:
	if not is_equal_approx(cell, CELL):
		return null
	return pieces(str(a.get("kit", ""))).get(name) as Mesh
