## A cooldown's shade over a hotbar slot or spell gem (Phase 27): a dark wedge that unwinds clockwise
## from twelve o'clock as the time runs out, clipped to the slot's square (or, `circle`, to its circle),
## with a bright line along its edge. `fraction` is the part of the cooldown still to run (1 = all of it).
extends Control

const SHADE: Color = Color(0.0, 0.0, 0.0, 0.62)
const EDGE: Color = Color(1.0, 0.82, 0.45, 0.75)
const ARC_STEPS: int = 48  # points around a whole turn
## A round shade stays this far inside the gem's edge, within its bronze ring.
const CIRCLE_INSET: float = 3.0

var fraction: float = 0.0:
	set(v):
		var c: float = clampf(v, 0.0, 1.0)
		if c != fraction:  # exact: a tiny last value before 0 must still redraw (is_equal_approx would skip it)
			fraction = c
			queue_redraw()
## A circle (a spell gem) rather than a square (a hotbar slot).
var circle: bool = false


func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)


## The angle (radians, clockwise from twelve o'clock) where the shade begins: it covers from here to a
## whole turn, so it shrinks towards twelve o'clock as the fraction falls.
static func start_angle(frac: float) -> float:
	return (1.0 - clampf(frac, 0.0, 1.0)) * TAU


## The shade's outline over a box of `box_size`: the wedge from start_angle(frac) round to twelve o'clock,
## clipped to the box (or to the circle inside it when `is_circle`). Empty when nothing is left to run.
static func shade_polygons(box_size: Vector2, frac: float, is_circle: bool) -> Array[PackedVector2Array]:
	var out: Array[PackedVector2Array] = []
	var f: float = clampf(frac, 0.0, 1.0)
	if f <= 0.0 or box_size.x <= 0.0 or box_size.y <= 0.0:
		return out
	var centre: Vector2 = box_size * 0.5
	var radius: float = maxf(0.0, minf(box_size.x, box_size.y) * 0.5 - CIRCLE_INSET) if is_circle else box_size.length()
	var a0: float = start_angle(f)
	var steps: int = maxi(2, ceili(float(ARC_STEPS) * f))
	var wedge: PackedVector2Array = PackedVector2Array([centre])
	for i: int in range(steps + 1):
		var a: float = lerpf(a0, TAU, float(i) / float(steps))
		wedge.append(centre + Vector2(sin(a), -cos(a)) * radius)
	if is_circle:
		out.append(wedge)
		return out
	var box: PackedVector2Array = PackedVector2Array([Vector2.ZERO, Vector2(box_size.x, 0.0), box_size, Vector2(0.0, box_size.y)])
	for poly: PackedVector2Array in Geometry2D.intersect_polygons(wedge, box):  # a wedge and a box: no holes
		out.append(poly)
	return out


## The area of shade_polygons (tests).
static func shade_area(box_size: Vector2, frac: float, is_circle: bool) -> float:
	var total: float = 0.0
	for poly: PackedVector2Array in shade_polygons(box_size, frac, is_circle):
		var a: float = 0.0
		for i: int in range(poly.size()):
			var p: Vector2 = poly[i]
			var q: Vector2 = poly[(i + 1) % poly.size()]
			a += p.x * q.y - q.x * p.y
		total += absf(a) * 0.5
	return total


func _draw() -> void:
	if fraction <= 0.0:
		return
	for poly: PackedVector2Array in shade_polygons(size, fraction, circle):
		draw_colored_polygon(poly, SHADE)
	if fraction < 1.0:
		# The edge the shade unwinds along: from the centre out to the box's edge.
		var a: float = start_angle(fraction)
		var dir: Vector2 = Vector2(sin(a), -cos(a))
		var reach: float = maxf(0.0, minf(size.x, size.y) * 0.5 - CIRCLE_INSET) if circle else _to_edge(size, dir)
		draw_line(size * 0.5, size * 0.5 + dir * reach, EDGE, 1.0, true)


## How far from the centre of a box of `box_size` the ray along `dir` meets its edge.
static func _to_edge(box_size: Vector2, dir: Vector2) -> float:
	var half: Vector2 = box_size * 0.5
	var tx: float = half.x / absf(dir.x) if absf(dir.x) > 0.0001 else INF
	var ty: float = half.y / absf(dir.y) if absf(dir.y) > 0.0001 else INF
	return minf(tx, ty)
