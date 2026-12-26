## Phase 69: the mark a player's deeds have earned (EntitySpawn.mark, TitleList.mark), over their name for all to see: a
## flame, brighter for each, and from the fourth on in a ring, the last with rays. Drawn here, once for each.
extends RefCounted

const MOST: int = 5
const SIZE: int = 64
## The flame's edge and its heart, by mark.
const COLORS: Array = [
	[Color("#a8542c"), Color("#e89a58")],
	[Color("#8f9fb0"), Color("#eef4fa")],
	[Color("#e08a1c"), Color("#fff0a0")],
	[Color("#e2571e"), Color("#ffe27a")],
	[Color("#3f9be8"), Color("#ffffff")],
]
const RING_FROM: int = 4
const RAYS_FROM: int = 5

static var _made: Dictionary = {}  # mark -> ImageTexture


## The picture for a mark; null for none (0, or one this client has never heard of is the highest it knows).
static func texture(mark: int) -> Texture2D:
	if mark <= 0:
		return null
	var m: int = mini(mark, MOST)
	if not _made.has(m):
		var img: Image = picture(m)
		img.generate_mipmaps()  # (small, from far off)
		_made[m] = ImageTexture.create_from_image(img)
	return _made[m] as Texture2D


## How far inside the flame a point is (0 on its edge, 1 at its heart; below 0 outside). x: -1..1, y: 0 foot .. 1 tip.
static func flame(x: float, y: float) -> float:
	if y <= 0.0 or y >= 1.0:
		return -1.0
	var lean: float = 0.16 * sin(y * PI * 1.35) * y           # its tip bends over
	var wide: float = 0.62 * pow(sin(PI * pow(y, 0.62)), 0.85) * (1.0 - 0.35 * y)
	return 1.0 - absf(x - lean) / maxf(0.001, wide)


static func picture(mark: int) -> Image:
	var img: Image = Image.create_empty(SIZE, SIZE, false, Image.FORMAT_RGBA8)
	var edge: Color = COLORS[clampi(mark, 1, MOST) - 1][0]
	var heart: Color = COLORS[clampi(mark, 1, MOST) - 1][1]
	var ringed: bool = mark >= RING_FROM
	var tall: float = 0.62 if ringed else 0.9
	for py: int in SIZE:
		for px: int in SIZE:
			var x: float = (float(px) + 0.5) / float(SIZE) * 2.0 - 1.0
			var y: float = 1.0 - (float(py) + 0.5) / float(SIZE) * 2.0
			var c: Color = Color(0, 0, 0, 0)
			var r: float = Vector2(x, y).length()
			if ringed:
				var near: float = 1.0 - absf(r - 0.74) / 0.075
				if near > -0.9:
					c = Color(0.08, 0.05, 0.03, 1.0) if near <= 0.0 else edge.lerp(heart, near * 0.7)
				if mark >= RAYS_FROM and r > 0.8 and r < 1.0 and absf(sin(atan2(y, x) * 4.0)) < 0.34 * (1.0 - r) / 0.2 + 0.06:
					c = heart
			var into: float = flame(x / tall, (y / tall + 1.0) * 0.5)
			if into > 0.0:
				# A smaller, paler flame burns at the foot of it.
				var inner: float = flame(x / (tall * 0.6), (y / tall + 0.86) * 0.5 / 0.58)
				c = Color(0.08, 0.05, 0.03, 1.0) if into < 0.2 else edge.lerp(heart, clampf(inner * 4.0, 0.0, 1.0) if inner > 0.0 else 0.0)
			img.set_pixel(px, py, c)
	return img


## Puts the mark over the name on `tag`, or takes it off. Returns whether there is one now.
static func show_on(tag: Label3D, mark: int) -> bool:
	var sign: Sprite3D = tag.get_node_or_null("DeedMark") as Sprite3D
	var tex: Texture2D = texture(mark)
	if tex == null:
		if sign != null:
			tag.remove_child(sign)
			sign.queue_free()
		return false
	if sign == null:
		sign = Sprite3D.new()
		sign.name = "DeedMark"
		sign.billboard = BaseMaterial3D.BILLBOARD_ENABLED
		sign.pixel_size = 0.0048
		sign.no_depth_test = true
		sign.shaded = false
		sign.texture_filter = BaseMaterial3D.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
		tag.add_child(sign)  # it grows and shrinks with the name it stands over
	sign.texture = tex
	# (A name plate is set about its middle, a line being some 0.19 m high.)
	sign.position = Vector3(0.0, 0.17 + 0.1 * float(tag.text.count("\n") + 1), 0.0)
	return true
