"""Phase 75: the faces, hair, beards and markings a player may choose from (tools/gen_looks.py writes them).

A head is put together from a face of one of the Polyfork characters, brought to the size of the people's own, a whole
skull under it (most of the pack's heads are open where their hair sat), and the people's ears. Hair and beards are the
pack's, brought from head to head the same way, or made here. All colours are written as those of the first look; what is
skin, hair or eye is told by the colour itself (`People.tones`), so that the client can change them."""
import numpy as np

import folk_people as p
import gen_folk as g
from folk_mesh import Mesh, Shape, carry, hexa, join, rgb
from gen_folk import bump, source, step, surface

# What each colour of a source's head is.
PARTS = {
    "human_knight": {"#eccab6": "skin", "#d8c285": "scalp", "#a4804b": "brow", "#c8857d": "lip", "#e2a69b": "lip2", "#95554d": "mouth", "#d8ad98": "dark", "#ece5dd": "white", "#492e22": "iris", "#3d261c": "lash"},
    "elf_mage": {"#e0bba3": "skin", "#3b261c": "lash", "#b49b79": "brow", "#d6a991": "dark", "#c08576": "lip", "#e6ddd5": "white"},
    "dwarf_priest": {"#e0ad93": "skin", "#a74b26": "scalp", "#c27c6d": "lip", "#944726": "brow", "#382216": "lash", "#e2d6cb": "white", "#5a321c": "iris", "#c89a81": "dark", "#8f4f47": "mouth"},
    "human_warrior": {"#deb69b": "skin", "#8f7763": "beard", "#b98368": "dark", "#5a402e": "brow", "#e2d8cf": "white", "#261c16": "iris", "#5d382a": "mouth", "#c89279": "lip"},
    "human_priest": {"#dcb495": "skin", "#2a1c16": "lash", "#d3a690": "lip", "#dbd2c8": "white", "#5a402e": "brow", "#c69583": "dark", "#73453b": "mouth"},
    "human_mage": {"#dcb89f": "skin", "#261c16": "lash", "#c0907e": "dark", "#d8cfc6": "white", "#322e2a": "brow", "#5a3832": "mouth", "#cb9c88": "lip"},
    "elf_hunter": {"#e0b99b": "skin", "#cf9f85": "dark", "#32221c": "lash", "#a9854f": "brow", "#d2c3b6": "white", "#cd9f89": "lip", "#794b40": "mouth", "#be8f77": "dark"},
    "elf_assassin": {"#e2c3aa": "skin", "#c8a68f": "dark", "#2a1c16": "lash", "#c89f8b": "lip", "#dcd3ca": "white", "#2a2622": "brow", "#694540": "mouth", "#cfa492": "lip2", "#c49a87": "dark"},
    "dwarf_berserker": {"#d6a282": "skin", "#c27968": "lip", "#af4922": "brow", "#1c1616": "iris", "#bea494": "white"},
    "halfling_monk": {"#d8b49f": "skin", "#553d2e": "brow", "#cf9f8d": "lip", "#e6e0d8": "white", "#3b261c": "iris", "#c39281": "dark", "#69453b": "mouth"},
    "halfling_assassin": {"#cfa386": "skin", "#322216": "iris", "#8d624b": "brow", "#c39480": "lip", "#493222": "brow", "#b4826c": "dark", "#5d3b32": "mouth"},
    "halfling_hunter": {"#e4bd9f": "skin", "#9f5f47": "brow", "#895f53": "lash", "#cb9f87": "dark", "#dcd4cd": "white", "#32221c": "iris", "#c78779": "lip", "#693d35": "mouth", "#d39885": "lip2"},
    "orc_warrior": {"#697a49": "skin", "#8b6955": "lip", "#221c16": "brow", "#55623b": "dark", "#e0d6bc": "tusk", "#4d2e22": "iris"},
    "orc_hunter": {"#6c7670": "skin", "#ddd1b4": "tusk", "#5c635d": "dark", "#555d56": "lip", "#32322a": "brow", "#c6c3b2": "white", "#161616": "iris", "#222622": "mouth", "#535a55": "dark"},
    "orc_berserker": {"#65715a": "skin", "#5c684f": "dark", "#6e7a60": "skin", "#e6e0d0": "tusk", "#5a634d": "dark", "#383b2a": "brow", "#625c40": "dark", "#16160d": "iris", "#422e26": "dark", "#b2a387": "tusk"},
    "gnome_warrior": {"#dab49b": "skin", "#c87940": "scalp", "#2a221c": "lash", "#c8937f": "dark", "#e6dfd6": "white", "#b4652e": "brow", "#734538": "mouth"},
    "gnome_mage": {"#d8ad98": "skin", "#d3907c": "dark", "#2a262e": "lash", "#c38576": "lip", "#e9e5df": "white", "#a98047": "brow", "#794740": "mouth"},
}


class Box:
    """Where a head is: chin and crown (heights), half its width, brow and nape (depths), as tools/armor_fit.py measures it."""

    def __init__(self, chin, crown, half, brow, nape):
        self.chin, self.crown, self.half, self.brow, self.nape = chin, crown, half, brow, nape
        self.high = crown - chin
        self.mid = np.array([0, (chin + crown) / 2, brow - half])

    def norm(self, v):
        """Points in parts of the head: x across (1 is its side), y from the chin (0) to the crown (1), z ahead from the middle."""
        return np.stack([v[..., 0] / self.half, (v[..., 1] - self.chin) / self.high, (v[..., 2] - self.mid[2]) / self.half], axis=-1)

    def back(self, q):
        return np.stack([q[..., 0] * self.half, self.chin + q[..., 1] * self.high, self.mid[2] + q[..., 2] * self.half], axis=-1)


def box_of(mesh, head_y, tall):
    from armor_fit import head_box
    i = source("human_knight").joints.index("Head")
    on = mesh.pick(np.where(mesh.jo == i, mesh.we, 0).sum(axis=2).mean(axis=1) >= 0.6)
    pts = []
    for a, b, c in on.v:
        n = int(np.clip(np.ceil(max(np.linalg.norm(b - a), np.linalg.norm(c - a), np.linalg.norm(c - b)) / 0.006), 1, 60))
        x, y = np.meshgrid(np.arange(n + 1), np.arange(n + 1))
        ok = x + y <= n
        pts.append(a + (b - a) * (x[ok] / n)[:, None] + (c - a) * (y[ok] / n)[:, None])
    return Box(*head_box(np.concatenate(pts), head_y, tall / 1.8))


def share(mesh, *bones):
    ids = [source("human_knight").joints.index(b) for b in bones]
    return np.where(np.isin(mesh.jo, ids), mesh.we, 0).sum(axis=2).mean(axis=1)


def copy(m):
    return Mesh(m.v.copy(), m.group.copy(), m.col.copy(), m.jo.copy(), m.we.copy())


def roles(mesh, table):
    return np.array([table.get(hexa(c), "") for c in mesh.col])


def paint_as(mesh, names, tones):
    """The mesh in the people's colours: each face by the name of what it is."""
    for n in set(names) - {""}:
        mesh.col[names == n] = rgb(tones[n])
    return mesh


def to_box(mesh, a, b, deep=1.0):
    q = a.norm(mesh.v)
    q[..., 2] *= deep
    return Mesh(b.back(q), mesh.group.copy(), mesh.col.copy(), mesh.jo.copy(), mesh.we.copy())


def rigid(mesh):
    """All of it follows the head."""
    mesh.jo[:], mesh.we[:] = 0, 0.0
    mesh.jo[..., 0], mesh.we[..., 0] = source("human_knight").joints.index("Head"), 1.0
    return mesh


def irises(mesh, names, box):
    """Sources whose eyes are one dark colour: what lies in the middle of the white is the iris."""
    if "iris" in names or "white" not in names:
        return names
    q = box.norm(mesh.v).mean(axis=1)
    for s in (1, -1):
        w = (names == "white") & (q[:, 0] * s > 0)
        if not w.any():
            continue
        lo, hi = box.norm(mesh.v[w]).reshape(-1, 3).min(axis=0), box.norm(mesh.v[w]).reshape(-1, 3).max(axis=0)
        mid, half = (lo + hi) / 2, (hi - lo) / 2
        on = (names == "lash") & (np.abs(q[:, 0] - mid[0]) < 0.55 * half[0]) & (np.abs(q[:, 1] - mid[1]) < 0.72 * half[1])
        names[on] = "iris"
    return names


# Where the measure is misled, because a jaw or a crown is missing: chin and crown.
TRUE = {"dwarf_berserker": (1.012, None), "gnome_mage": (0.742, 0.985), "gnome_warrior": (0.742, None), "halfling_hunter": (0.800, None), "human_mage": (1.492, None)}
_raw = {}


def raw(name):
    """A source's bare head in its own place: (mesh, what each face is, box)."""
    if name not in _raw:
        f = p.Folk(source(name).at, None)
        m = copy(p.man_head(f, name, (1, 1, 1), {}))
        tall = max(x.v[..., 1].max() for x in source(name).meshes.values())
        b = box_of(m, f.at["Head"][1], tall)
        chin, crown = TRUE.get(name, (None, None))
        b = Box(chin or b.chin, crown or b.crown, b.half, b.brow, b.nape)
        names = roles(m, PARTS[name])
        _raw[name] = (m, irises(m, names, b), b)
    return _raw[name]


def side_of_head(y, z):
    """How far out the side of a bare head lies there (parts of its half width)."""
    return 0.98 - 0.30 * step(-z, 0.55, 1.65) - 0.10 * step(y, 0.62, 1.0) - 0.05 * step(-y, -0.35, 0.05)


def flatten(q):
    """Lays the ears against the head (all in parts of the head)."""
    x, y, z = q[..., 0], q[..., 1], q[..., 2]
    far = np.where((y > 0.1) & (y < 1.02) & (z < 0.42), side_of_head(y, z), 9.0)
    q[..., 0] = np.clip(x, -far, far)
    return q


def of_ears(q):
    """The faces that belong to an ear, or join one to the head."""
    x, y, z = q[..., 0], q[..., 1], q[..., 2]
    return (np.abs(x).max(axis=1) > 1.02) & ((y > 0.1) & (y < 1.02) & (z < 0.42)).any(axis=1)


def hairline(q):
    """How far above the line where hair begins a place lies (parts of the head; below it: less than nothing)."""
    x, y, z = np.abs(q[..., 0]), q[..., 1], q[..., 2]
    line = np.interp(z, (-2.0, -1.5, -0.75, -0.35, -0.12, 0.0, 0.25, 0.5, 0.75), (0.16, 0.18, 0.26, 0.36, 0.52, 0.60, 0.66, 0.83, 0.87))
    return y - line - 0.03 * bump(x, 0.45, 0.2) * step(z, 0.4, 0.8)


def split(mesh, names, field):
    """Cuts every face that the line field = 0 runs through along it, so that what lies above has an edge of its own.
    Returns the mesh, the names and which faces lie above."""
    v, g, jo, we = [], [], [], []
    col, nam, up, new = [], [], [], {}
    fresh = int(mesh.group.max()) + 1
    for i in range(len(mesh.v)):
        f = field[i]
        above = f > 0
        if above.all() or not above.any():
            v.append(mesh.v[i]), g.append(mesh.group[i]), jo.append(mesh.jo[i]), we.append(mesh.we[i])
            col.append(mesh.col[i]), nam.append(names[i]), up.append(above.all())
            continue
        lone = int(np.argmax(above)) if above.sum() == 1 else int(np.argmin(above))
        a, b, c = lone, (lone + 1) % 3, (lone + 2) % 3
        cut = []
        for k in (b, c):
            t = f[a] / (f[a] - f[k])
            key = (tuple(np.round(np.sort([mesh.v[i, a], mesh.v[i, k]], axis=0).reshape(-1), 5)), int(min(mesh.group[i, a], mesh.group[i, k])), int(max(mesh.group[i, a], mesh.group[i, k])))
            if key not in new:
                new[key] = fresh
                fresh += 1
            near = a if t < 0.5 else k
            cut.append((mesh.v[i, a] * (1 - t) + mesh.v[i, k] * t, new[key], mesh.jo[i, near], mesh.we[i, near]))
        old = [(mesh.v[i, k], mesh.group[i, k], mesh.jo[i, k], mesh.we[i, k]) for k in range(3)]
        for tri, side in (((old[a], cut[0], cut[1]), above[a]), ((cut[0], old[b], old[c]), above[b]), ((cut[0], old[c], cut[1]), above[b])):
            v.append(np.array([x[0] for x in tri])), g.append([x[1] for x in tri]), jo.append(np.array([x[2] for x in tri])), we.append(np.array([x[3] for x in tri]))
            col.append(mesh.col[i]), nam.append(names[i]), up.append(side)
    return Mesh(np.array(v), np.array(g), np.array(col), np.array(jo), np.array(we)), np.array(nam), np.array(up, bool)


def skull(box):
    """A whole bald head a little within the face, to close what the face leaves open."""
    m, names, b = raw("halfling_monk")
    m = rigid(copy(m.pick(share(m, "Head") >= 0.5)))
    m.v = flatten(b.norm(m.v))
    m.v[..., 0] *= 0.965
    m.v[..., 1] = np.maximum(0.5 + (m.v[..., 1] - 0.5) * 0.97, -0.1)
    m.v[..., 2] = np.where(m.v[..., 2] > 0, m.v[..., 2] * np.where(m.v[..., 1] < 0.3, 0.86, 0.60), m.v[..., 2] * 0.985)
    low = np.clip((0.14 - m.v[..., 1]) / 0.24, 0, 1)  # (what lies below the jaw stays within the neck)
    m.v[..., 0] *= 1 - 0.35 * low
    m.v[..., 2] = 0.05 + (m.v[..., 2] - 0.05) * (1 - 0.35 * low)
    m = m.pick((m.v[..., 1] > -0.09).any(axis=1))
    m.v = box.back(m.v)
    return m, np.full(len(m.v), "skin")


def unseen(inner, outer, box):
    """The faces of `inner` that `outer` hides from every side."""
    mid = box.mid + [0, 0.05 * box.high, 0]
    at = inner.v.mean(axis=1)
    out = np.zeros(len(at), bool)
    a, e1, e2 = outer.v[:, 0], outer.v[:, 1] - outer.v[:, 0], outer.v[:, 2] - outer.v[:, 0]
    for i, c in enumerate(at):
        way = (c - mid) / np.linalg.norm(c - mid)
        side = np.cross(way, [0, 1.0, 0.01])
        side /= np.linalg.norm(side)
        up = np.cross(side, way)
        hid = True
        for d in (way, way + 0.9 * side, way - 0.9 * side, way + 0.9 * up, way - 0.9 * up):
            h = np.cross(d, e2)
            det = (e1 * h).sum(1)
            ok = np.abs(det) > 1e-12
            inv = np.where(ok, 1 / np.where(ok, det, 1), 0)
            s = c - a
            u = (s * h).sum(1) * inv
            w = np.cross(s, e1)
            v = (w @ d) * inv
            t = (e2 * w).sum(1) * inv
            if not np.any(ok & (u >= 0) & (v >= 0) & (u + v <= 1) & (t > 0)):
                hid = False
                break
        out[i] = hid
    return out


def features(mesh, names, box):
    """Where the eyes, the mouth and the tip of the nose are, in parts of the head."""
    return features_of(box.norm(mesh.v), names)


def features_of(q, names):
    eye = q[np.isin(names, ("white", "iris"))].reshape(-1, 3)
    eye = eye[eye[:, 0] > 0].mean(axis=0) if len(eye) else np.array([0.42, 0.52, 0.9])
    lips = q[np.isin(names, ("lip", "lip2", "mouth"))].reshape(-1, 3)
    lips = lips[(np.abs(lips[:, 0]) < 0.5) & (lips[:, 2] > 0.5)] if len(lips) else lips
    mouth = float(lips[:, 1].mean()) if len(lips) else 0.34  # (the Orc Berserker's, which has no colour of its own)
    mid = q.reshape(-1, 3)
    mid = mid[(np.abs(mid[:, 0]) < 0.12) & (mid[:, 1] > mouth + 0.03) & (mid[:, 1] < eye[1])]
    nose = mid[np.argmax(mid[:, 2])] if len(mid) else np.array([0, (mouth + eye[1]) / 2, 1.2])
    return eye, mouth, nose


def mould(mesh, names, box, **c):
    """Another face of the same head. All of it in parts of the head: jaw, chin (wider), long (a longer chin), cheek, nose (wider),
    beak (longer), snub (up), brow, eye (larger), slant, lips (fuller), mouth (wider), sunk (hollow cheeks), hook (a bridge)."""
    eye, mouth, nose = features(mesh, names, box)
    k = {n: 0.0 for n in ("jaw", "chin", "long", "cheek", "nose", "beak", "snub", "brow", "eye", "slant", "lips", "mouth", "sunk", "hook")} | c
    assert len(k) == 14, c

    def fn(v):
        q = box.norm(v)
        x, y, z = q[:, 0].copy(), q[:, 1].copy(), q[:, 2].copy()
        ax = np.abs(x)
        ear = step(ax, 1.0, 1.1)
        front = step(z, 0.0, 0.8) * (1 - ear)
        low = 1 - step(y, mouth - 0.02, mouth + 0.22)
        head = step(y, -0.16, -0.02) * (1 - ear)
        q[:, 0] = x * (1 + (k["jaw"] * low * step(ax, 0.35, 0.8) + k["chin"] * bump(y, 0.02, 0.1) * step(z, 0.3, 0.8)
                            + (k["cheek"] - k["sunk"] * 0.5) * bump(y, (mouth + eye[1]) / 2, 0.11) * step(ax, 0.4, 0.8) * front) * head)
        q[:, 2] -= k["sunk"] * 0.16 * front * bump(y, mouth + 0.08, 0.09) * bump(ax, 0.62, 0.22)
        q[:, 1] -= k["long"] * (1 - step(y, 0.0, mouth)) * step(z, 0.0, 0.7) * head
        near = front * bump(x, 0, 0.26) * bump(y, nose[1], 0.12)
        q[:, 0] += x * k["nose"] * near
        q[:, 2] += k["beak"] * near + k["hook"] * front * bump(x, 0, 0.17) * bump(y, (nose[1] + eye[1]) / 2 + 0.03, 0.06)
        q[:, 1] += k["snub"] * near
        q[:, 2] += front * k["brow"] * bump(y, eye[1] + 0.13, 0.06) * (1 - 0.5 * bump(x, 0, 0.15))
        for s in (1, -1):
            e = front * bump(x - s * eye[0], 0, 0.3) * bump(y, eye[1], 0.1)
            q[:, 1] += e * ((y - eye[1]) * k["eye"] + k["slant"] * (ax - eye[0]))
            q[:, 0] += e * (x - s * eye[0]) * k["eye"] * 0.6
        m = front * bump(x, 0, 0.4) * bump(y, mouth, 0.055)
        q[:, 1] += m * (y - mouth) * k["lips"]
        q[:, 2] += m * 0.05 * k["lips"]
        q[:, 0] += m * x * k["mouth"]
        return box.back(q)
    return mesh.warp(fn)


def face_of(name, low=None, cut=0.0, ahead=1.0):
    """A source's face without its ears and neck, in parts of the head, and what each part of it is. `low`: whose jaw it takes from
    the height `cut` (between nose and mouth) down, where its own is missing, and how far `ahead` that is set."""
    m, names, b = raw(name)
    keep = (share(m, "Head") >= 0.5) & ~of_ears(b.norm(m.v))
    keep &= (names != "scalp") & ~((names == "brow") & (b.norm(m.v)[..., 1].mean(axis=1) < 0.6)) & (b.norm(m.v)[..., 1].min(axis=1) > -0.1)
    m, names = rigid(copy(m.pick(keep))), names[keep].copy()
    m.v = b.norm(m.v)
    if low:
        top = (m.v[..., 1].mean(axis=1) > cut) & (m.v[..., 1].min(axis=1) > cut - 0.05) & ~np.isin(names, ("lip", "lip2", "mouth"))
        jaw, jn = face_of(low)
        jaw.v[..., 2] = np.where(jaw.v[..., 2] > 0, jaw.v[..., 2] * ahead, jaw.v[..., 2])
        high = jaw.v[..., 1].mean(axis=1)
        under = high < cut + 0.13
        jaw.v[high >= cut + 0.03] = jaw.v[high >= cut + 0.03] * [0.95, 1, 1] - [0, 0, 0.07]  # a little of it goes on behind the upper half, so that no gap shows between them
        m, names = join([m.pick(top), jaw.pick(under)]), np.concatenate([names[top], jn[under]])
    return m, names


JAWS = {"dwarf_berserker": ("human_warrior", 0.40, 1.1), "gnome_mage": ("halfling_monk", 0.24, 1.0), "human_mage": ("human_priest", 0.36, 1.0)}


# ------------------------------------------------------------------------------------------------ the peoples

CUT = 0.3


class People:
    """One people and gender. `first` gives the head it has had since Phase 74 or before: {"body", "hair"?, "beard"?}."""

    def __init__(self, folk, first, tones, hair, faces, extras=None, base=None):
        self.folk, self.tones, self.hair, self.faces, self.extras = folk, tones, hair, faces, extras
        look = first()
        body = look["body"]
        self.table = {v: k for k, v in reversed(list(tones.items()))}
        for c in hair[::-1]:
            self.table[c] = "hair"
        names = roles(body, self.table)
        # What is no more than a little of the neck (skin in the opening of a shirt) stays with the body it is on: the client
        # cuts heads off by the same rule (head_mesh.gd).
        keep = (names != "paint") & (share(body, "Head", "Neck") >= CUT)
        body, names = body.pick(keep), names[keep]
        self.tall = {"dwarf": 1.4, "gnome": 0.95, "halfling": 1.05}.get((base or "").split("_")[0], folk.at["Head"][1] * 1.14)
        self.box = box_of(body, folk.at["Head"][1], self.tall)
        if base in TRUE:  # (measured better on the source)
            s = raw(base)[2]
            q = folk.at["Head"][1] - source(base).at["Head"][1]
            self.box = Box(s.chin + q, s.crown + q, s.half, s.brow, s.nape)
        self.body, self.names = body, irises(body, names, self.box)
        self.first, self.base = look, base
        self.lean = 0.2 if base == "dwarf_berserker" else 0.0  # how far a long beard lies out over the chest
        # Hair that is painted on the head itself goes with its own hair: under any other there is a plain skull.
        self.names[(self.names == "hair") & (hairline(self.box.norm(self.body.v)).mean(axis=1) > 0)] = "scalp"  # (the Orc women's)
        on = self.names == "scalp"
        above = hairline(self.box.norm(self.body.v)).max(axis=1) > -0.12
        self.painted = self.body.pick(on & above)
        if (on & ~above).any() and "beard" in look:  # (and so with the beard)
            look["beard"] = join([look["beard"], self.body.pick(on & ~above)])
        self.body, self.names = self.body.pick(self.names != "scalp"), self.names[self.names != "scalp"]
        sk, sn = skull(self.box)
        self.skull, self.skull_names = paint_as(sk, sn, tones), sn
        low = self.box.norm(self.body.v)[..., 1]
        self.under = self.body.pick((share(self.body, "Head") < 0.985) & ((low.mean(axis=1) < 0.02) | (share(self.body, "Head") < 0.5)))  # the neck, and what else is bare below it

    def face(self, k):
        """The face `k`, whole: with the skull, ears and all."""
        spec = self.faces[k]
        if spec is None or isinstance(spec, dict):  # its own, or that moulded
            m, names = copy(self.body), self.names.copy()
            if spec:
                mould(m, names, self.box, **spec)
        else:
            name, cut = spec
            m, names = face_of(name, *JAWS.get(name, ()))
            m.v = self.box.back(self.level(m.v, features_of(m.v, names)))
            m = paint_as(m, names, self.tones)
            mould(m, names, self.box, **cut)
            m = join([m, self.under, self.throat()] + ([self.extras(self)] if self.extras else []))
        m = join([m, self.skull.pick(~unseen(self.skull, m, self.box))])
        m = join([m, self.lining(m)])
        # Where hair and a beard would grow, whatever is on it: the client gives it their colour, more or less of it.
        names = roles(m, self.table)
        m, names, up = split(m, names, hairline(self.box.norm(m.v)))
        q = self.box.norm(m.v).mean(axis=1)
        on = np.isin(names, ("skin", "scalp", "beard")) & (share(m, "Head") > 0.5) & (np.abs(q[:, 0]) < 1.02)
        m.col[on & up] = rgb(self.tones["scalp"])
        names[on & up] = "scalp"
        if self.beards:
            _e, mouth, nose = features(m, names, self.box)
            m, names, up = split(m, names, beard_line(self.box.norm(m.v), mouth, nose[1]))
            q = self.box.norm(m.v).mean(axis=1)
            on = np.isin(names, ("skin", "beard")) & (share(m, "Head") > 0.5) & (np.abs(q[:, 0]) < 1.02)
            m.col[on & up], m.col[on & ~up] = rgb(self.tones["beard"]), rgb(self.tones["skin"])
        return m

    def level(self, q, at):
        """Another's face with its mouth where this people's own has it, and its eyes nearly so: beards and masks fit them all."""
        eye, mouth, _n = features(self.body, self.names, self.box)
        q = q.copy()
        q[..., 1] = np.interp(q[..., 1], [-1, 0, at[1], at[0][1], 1, 2], [-1, 0, mouth, at[0][1] + 0.6 * (eye[1] - at[0][1]), 1, 2])
        return q

    def lining(self, m):
        """Skin a little way behind the face, all over: a pack's faces have cracks one could see through."""
        around, up = np.radians(np.arange(-98, 99, 14)), np.radians(np.arange(-56, 57, 14))
        at = self.box.mid
        fine_a, fine_u = np.radians(np.arange(-105, 106, 7)), np.radians(np.arange(-63, 64, 7))
        far = np.array([surface(m, at, [np.array([np.sin(a) * np.cos(u), np.sin(u), np.cos(a) * np.cos(u)]) for a in fine_a]) for u in fine_u])
        far[far == 0.1] = np.inf  # (nothing there)
        pts = np.zeros((len(up), len(around), 3))
        for i, u in enumerate(up):
            for j, a in enumerate(around):
                near = far[2 * i:2 * i + 3, 2 * j:2 * j + 3]
                r = near.min() if np.isfinite(near).any() else far[np.isfinite(far)].min()
                pts[i, j] = at + np.array([np.sin(a) * np.cos(u), np.sin(u), np.cos(a) * np.cos(u)]) * r * 0.965
        tri = []
        for i in range(len(up) - 1):
            for j in range(len(around) - 1):
                a, b, c, d = pts[i, j], pts[i, j + 1], pts[i + 1, j + 1], pts[i + 1, j]
                tri += [(a, b, c), (a, c, d)]
        v = np.array(tri)
        n = len(v)
        return rigid(Mesh(v, np.zeros((n, 3), int), np.tile(rgb(self.tones["skin"]), (n, 1)), np.zeros((n, 3, 4), m.jo.dtype), np.zeros((n, 3, 4), m.we.dtype)))

    def throat(self):
        """The neck carried on up into the head, where another's face leaves it open."""
        q = self.box.norm(self.body.v).reshape(-1, 3)
        for y in (-0.12, -0.2, -0.3):
            ring = q[(np.abs(q[:, 1] - y) < 0.09) & (np.abs(q[:, 0]) < 1.0) & (np.abs(q[:, 2]) < 2.0)]
            if len(ring) > 12:
                break
        lo, hi = ring.min(axis=0), ring.max(axis=0)
        c, s = (lo + hi) / 2, (hi - lo) / 2 * 0.97
        h = self.folk.at["Head"][1]
        shape = Shape(source("human_knight").joints, lambda v: {"Head": 0.75, "Neck": 0.25} if v[1] > h - 0.04 * self.box.high else {"Head": 0.4, "Neck": 0.6})
        path = [self.box.back(np.array([0, y, c[2] + z])) for y, z in ((lo[1] - 0.10, 0.0), (0.0, 0.04), (0.16, 0.10))]
        shape.tube(path, [(s[0] * self.box.half, s[2] * self.box.half)] * 3, self.tones["skin"], 14, (0, 0, 1), True, False)
        return shape.mesh()

    def own_hair(self):
        """What it has had on its head until now."""
        parts = ([self.first["hair"]] if "hair" in self.first else []) + ([self.painted] if len(self.painted.v) else [])
        return join(parts) if parts else None

    def hair_of(self, style):
        """(the mesh or None, how much of the hair's colour the skull shows)"""
        if style == "own":
            return self.own_hair(), 1.0 if len(self.painted.v) or self.name != "deepkin_male" else 0.0
        fn, scalp = HAIR[style]
        return fn(self), scalp

    def beard_of(self, style):
        if style == "own":
            return self.first["beard"], 0.9
        fn, jaw = BEARDS[style]
        return fn(self), jaw

    def bald(self):
        """The head without its ears: they stand out of the hair."""
        return join([self.body.pick(~of_ears(self.box.norm(self.body.v))), self.skull])

    def head(self):
        """The whole head to lay hair on."""
        if not hasattr(self, "_head"):
            self._head = p.Head(self.folk, self.bald())
        return self._head


def bring(people, name, part, tones, wide=1.0, high=1.0, deep=1.0, up=0.0, ahead=0.0):
    """Hair or a beard of the pack on another head. `tones`: which of the people's hair colours each of its own becomes."""
    s = raw(name)[2]
    m = rigid(copy(source(name).meshes[part]))
    q = s.norm(m.v)
    q[..., 0] *= wide
    q[..., 1] = 0.6 + (q[..., 1] - 0.6) * high + up
    q[..., 2] = q[..., 2] * deep + ahead
    m.v = people.box.back(q)
    for k, c in enumerate(m.col):
        n = hexa(c)
        m.col[k] = rgb(tones.get(n, tones["*"]))
    return m


# ------------------------------------------------------------------------------------------------ hair

def pick_tones(people, *names):
    """The people's two or three hair colours for a pack hair's own, from the lightest; what is no hair (a tie, a bead) as given."""
    c = people.hair
    return {n: c[min(k, len(c) - 1)] for k, n in enumerate(names)} | {"*": c[0]}


PACK_HAIR = {
    "short_knot": ("human_knight", ("#d8c285", "#b29a5d"), {"#6e492e": "#6e492e"}, {}),
    "flowing": ("elf_mage", ("#e2d8c0", "#c8bda3"), {}, {}),
    "coiled": ("dwarf_priest", ("#a74b26", "#79351c"), {"#766655": "#766655"}, {}),
    "combed": ("human_warrior", ("#8b7055", "#725a45"), {}, {}),
    "cropped": ("human_priest", ("#624735",), {}, {}),
    "ranger": ("elf_hunter", ("#e3c465", "#c8a64b"), {"#6a492a": "#6a492a"}, {}),
    "fringe": ("elf_assassin", ("#383840",), {}, {}),
    "tousled": ("halfling_assassin", ("#684b3b", "#5a4032"), {}, {}),
    "bound": ("halfling_hunter", ("#b67155", "#8d553b"), {"#9e9690": "#9e9690"}, {}),
    "warband": ("orc_warrior", ("#322e2a", "#22221c"), {"#6d492e": "#6d492e"}, {}),
    "topknot": ("orc_hunter", ("#2e2a26", "#1c1c16"), {"#7a5535": "#7a5535"}, {}),
    "ridge": ("dwarf_berserker", ("#af4922",), {}, {}),
}


def pack_hair(people, style):
    name, own, fixed, more = PACK_HAIR[style]
    return bring(people, name, "hair", pick_tones(people, *own) | fixed, **more)


def outside(mesh, people):
    """Without the undersides that lie on the skull."""
    a = np.cross(mesh.v[:, 1] - mesh.v[:, 0], mesh.v[:, 2] - mesh.v[:, 0])
    a /= np.maximum(np.linalg.norm(a, axis=1), 1e-12)[:, None]
    c = mesh.v.mean(axis=1) - people.box.mid
    far = c / np.linalg.norm(c, axis=1)[:, None]
    q = people.box.norm(mesh.v).mean(axis=1)
    return mesh.pick(~(((a * far).sum(axis=1) < -0.25) & (q[:, 1] > 0.25)))


def long_locks(people, fall=0.3, curl=0.0, thick=0.021, count=8, front=80, flare=0.012, broad=0.034):
    h = people.head()
    s = h.shape()
    p.locks(s, h, people.hair, count, lambda a: 0.03 + fall * step(a, front - 5, front + 40), thick, broad, curl, 0.0, front, flare, first=34)
    return outside(s.mesh(), people)


def bob(people):
    h = people.head()
    s = h.shape()
    p.locks(s, h, people.hair, 8, lambda a: 0.055 + 0.02 * step(a, 90, 140), 0.024, 0.036, 0.0, 0.03, 74, 0.0, first=40)
    return outside(s.mesh(), people)


def curls(people):
    h = people.head()
    s = h.shape()
    p.locks(s, h, people.hair, 8, lambda a: 0.06 + 0.05 * step(a, 60, 110), 0.027, 0.036, 0.03, 0.0, 78, 0.03, first=36)
    return outside(s.mesh(), people)


def swept(people, lift=0.022, to=205):
    """The whole head combed back: returns the shape and where the hair comes together."""
    h = people.head()
    s = h.shape()
    end = p.swept(s, h, people.hair, lift, to, 44, (46, 58, 68, 76, 82, 84, 80, 70, 52))
    return h, s, end


def bun(people):
    h, s, end = swept(people)
    at = h.out([0, 0.55, -1.0], 0.045)
    p.ball(s, at, 0.052 * h.k, people.hair, 0.35)
    s.tube([h.out([0, 0.5, -1.0], -0.004), h.out([0, 0.52, -1.0], 0.014)], [0.036 * h.k, 0.034 * h.k], "#7a5a3a", 8, (1, 0, 0), False)
    return s.mesh()


def tail(people, long=0.3):
    h, s, end = swept(people)
    a = h.out([0, 0.42, -1.0], 0.004)
    out = np.array([0, 0.25, -1.0])
    out /= np.linalg.norm(out)
    k = h.k
    s.tube([a - out * 0.01 * k, a + out * 0.022 * k], [0.03 * k, 0.027 * k], "#7a5a3a", 8, (1, 0, 0), False)
    way = [a + out * 0.018 * k, a + out * 0.05 * k + [0, 0.004 * k, 0]]
    for q in (0.12, 0.3, 0.5, 0.7, 0.88, 1.0):
        way.append(way[1] + np.array([0.012 * np.sin(q * 5), -long * q, -0.014 * np.sin(np.pi * q) + 0.02 * q]) * k)
    size = [(0.02, 0.02), (0.032, 0.027), (0.041, 0.032), (0.045, 0.034), (0.042, 0.032), (0.034, 0.027), (0.021, 0.018), (0.003, 0.003)]
    s.tube(way, [(x * k, y * k) for x, y in size], lambda i, j: people.hair[j % len(people.hair)], 8, (1, 0, 0), False)
    return s.mesh()


def plaits(people, long=0.27, band="#8a6a42"):
    """Parted in the middle, two plaits before the shoulders."""
    h = people.head()
    s, k = h.shape(), h.k
    p.locks(s, h, people.hair, 7, lambda a: 0.02 + 0.03 * step(a, 95, 130), 0.021, 0.036, 0.0, 0.0, 80, 0.0, first=34)
    for d in (1, -1):
        a = h.out([d * 0.97, -0.1, -0.02], 0.016)
        way = [a, a + np.array([d * 0.004, -0.045, 0.01]) * k]
        for j in range(1, 9):
            q = j / 8
            way.append(way[1] + np.array([d * (0.014 * np.sin(q * np.pi) + 0.003 * q), -long * q, 0.12 * step(q, 0.0, 0.55) + 0.01 * q]) * k)
        p.braid(s, way, 0.023 * k, people.hair[:2], None, band)
    return outside(s.mesh(), people)


def crown_braid(people):
    """Drawn back, with a plait laid round the head."""
    h, s, end = swept(people, 0.018)
    k = h.k
    for side in (0, np.pi):
        ring, size = [], []
        for j in range(33):
            t = j / 32 * 2 * np.pi
            w = np.sin(j * np.pi / 2 + side)
            ring.append(h.out([np.sin(t), 0.72 + 0.10 * np.cos(t) + 0.055 * w, np.cos(t)], 0.030 + 0.006 * np.cos(j * np.pi / 2 + side)))
            size.append((0.0135 * k, 0.0125 * k))
        s.tube(ring, size, lambda i, j, side=side: people.hair[(i + (side > 0)) % 2], 5, (0, 1, 0), False, False)
    p.ball(s, h.out([0, 0.1, -1.0], 0.02), 0.036 * k, people.hair, 0.35)
    return s.mesh()


def crest(people, high=0.05, long=0.0):
    """Shaven at the sides, a ridge along the middle."""
    h = people.head()
    s = h.shape()
    n, rows = 7, []
    for i in range(12):
        t = i / 11
        polar, wide = np.radians(44 + t * 168), np.radians([13, 16, 18, 19, 20, 20, 19, 18, 17, 15, 12, 8][i])
        row = []
        for j in range(n):
            q = j / (n - 1) * 2 - 1
            up = high * (1 - abs(q) ** 1.5) * (0.45 + 0.55 * np.sin(np.pi * min(1, t * 1.15 + 0.08))) * (1 + 0.13 * (i % 2))
            row.append(h.out([np.sin(q * wide), np.cos(q * wide) * np.sin(polar), np.cos(q * wide) * np.cos(polar)], 0.003 + up))
        rows.append(row)
    s.grid(rows, lambda i, j: people.hair[(i + j) % 2], smooth=False)
    s.face(rows[0], people.hair[0])
    s.face(rows[-1][::-1], people.hair[0])
    return s.mesh()


def loose(people, long=0.2):
    """Combed back from the brow, falling loose to the shoulders."""
    h, s, end = swept(people, 0.018, 190)
    whole = p.Head(people.folk, join([people.bald(), s.mesh()]))
    p.locks_low(s, whole, people.hair, long, 6)
    return s.mesh()


def shorn(people):
    return None


# style: (how it is made, how much of the hair's colour the bare scalp has)
HAIR = {n: (lambda q, n=n: pack_hair(q, n), 1.0) for n in PACK_HAIR} | {
    "long": (long_locks, 1.0), "waist": (lambda q: long_locks(q, 0.42, thick=0.023), 1.0), "waves": (lambda q: long_locks(q, 0.24, 0.018, 0.023, 8, 78, 0.02), 1.0), "bob": (bob, 1.0), "curls": (curls, 1.0),
    "bun": (bun, 1.0), "tail": (tail, 1.0), "plaits": (plaits, 1.0), "crown_braid": (crown_braid, 1.0), "crest": (crest, 0.32), "loose": (loose, 1.0),
    "swept": (lambda q: swept(q, 0.026)[1].mesh(), 1.0), "shorn": (shorn, 0.45), "bald": (shorn, 0.0)}
HAIR["ridge"] = (HAIR["ridge"][0], 0.25)
HAIR["topknot"] = (HAIR["topknot"][0], 0.35)


# ------------------------------------------------------------------------------------------------ beards

def beard_line(q, mouth, nose):
    """How far within the beard a place of the face lies (parts of the head; outside: less than nothing)."""
    x, y, z = np.abs(q[..., 0]), q[..., 1], q[..., 2]
    top = np.interp(x, (0.0, 0.18, 0.34, 0.48, 0.70, 0.86, 1.0), (mouth - 0.045, mouth - 0.04, mouth + 0.02, mouth + 0.05, mouth + 0.10, mouth + 0.26, mouth + 0.45))
    jaw = np.minimum(np.minimum(top - y, y + 0.02), (z + 0.02) * 0.8)
    lip = np.minimum(np.minimum(0.45 * (nose - mouth) + mouth - y - 0.10 * x, y - mouth - 0.012), (0.47 - x) * 0.6)
    return np.maximum(jaw, np.minimum(lip, z - 0.4))


def shell_beard(people, thick, down, wide=9.0, sides=True):
    """The skin of the jaw itself, grown outwards and down."""
    m, names = people.face(0), None
    names = roles(m, people.table)
    q = people.box.norm(m.v)
    _e, mouth, _n = features(m, names, people.box)
    c = q.mean(axis=1)
    on = (names == "beard") & (np.abs(c[:, 0]) < wide)
    if not sides:
        on &= (c[:, 1] < mouth - 0.02) & (q[..., 1].max(axis=1) < mouth + 0.05)
    b = rigid(copy(m.pick(on)))
    v = people.box.norm(b.v)
    x, y, z = v[..., 0].copy(), v[..., 1].copy(), v[..., 2].copy()
    low = 1 - step(y, -0.02, mouth)
    v[..., 0] = x * (1 + thick * 0.7 * step(np.abs(x), 0.2, 0.7) - 0.25 * low * min(1.0, down * 2))
    v[..., 2] = z + thick * step(z, -0.1, 0.6)
    v[..., 1] = y - down * low * step(z, 0.0, 0.8) * (1 - 0.55 * np.minimum(1, np.abs(x)) ** 2) - thick * 0.3 * low
    b.v = people.box.back(v)
    c = people.hair
    b.col = np.array([rgb(c[k % 2]) for k in np.floor(x.mean(axis=1) * 4.5 + 40.5).astype(int)])
    return b


def moustache(people, droop=0.10, long=0.55):
    m = people.face(0)
    names = roles(m, people.table)
    _e, mouth, nose = features(m, names, people.box)
    on = p.Head(people.folk, m)
    s, box = on.shape(), people.box
    for d in (1, -1):
        way, size = [], []
        for k, (x, y) in enumerate(((0.015, 0.085), (0.14, 0.085), (0.28, 0.055), (0.40, 0.055 - droop * 0.6), (long, 0.05 - droop * 1.6))):
            at = box.back(np.array([d * x, mouth + y, 0.0]))
            z = surface(m, at, [np.array([0, 0, 1.0])])[0]
            way.append(at + [0, 0, z + 0.004 * on.k])
            size.append([(0.012, 0.010), (0.016, 0.013), (0.014, 0.011), (0.010, 0.009), (0.002, 0.002)][k])
        s.tube(way, [(a * on.k, b * on.k) for a, b in size], people.hair[d > 0], 6, (0, 0, 1), False)
    return s.mesh()


def strands(people, s, long, spread=62, count=4):
    """Locks that hang from the jaw."""
    m = people.face(0)
    box, k = people.box, people.head().k
    for i in range(-count, count + 1):
        a = np.radians(i * spread / count)
        way0 = np.array([np.sin(a), -0.35, np.cos(a)])
        at = box.back(np.array([0, 0.16, 0.0]))
        way0 /= np.linalg.norm(way0)
        top = at + way0 * (surface(m, at, [way0])[0] + 0.004 * k)
        fall = long * (1 - 0.5 * abs(i / count) ** 1.5)
        out = np.array([np.sin(a), 0, np.cos(a)])
        way = [top + [0, 0.022 * k, 0]] + [top + (np.array([-0.35 * np.sin(a) * q * fall, -fall * q, 0]) + out * 0.022 * np.sin(q * 2.2) + np.array([0, 0, people.lean * q])) * k for q in (0.05, 0.3, 0.6, 0.85, 1.0)]
        s.tube(way, [(x * k, y * k) for x, y in ((0.012, 0.008), (0.024, 0.015), (0.027, 0.018), (0.022, 0.015), (0.013, 0.010), (0.002, 0.002))], people.hair[i % 2], 6, np.array([out] * 6), False)


def full(people):
    return shell_beard(people, 0.13, 0.10)


def long_beard(people):
    s = people.head().shape()
    strands(people, s, 0.17)
    return join([full(people), s.mesh(), moustache(people)])


def braided_beard(people):
    h = people.head()
    s, k = h.shape(), h.k
    strands(people, s, 0.055, 58, 4)
    box = people.box
    for d in (1, -1):
        a = box.back(np.array([d * 0.24, -0.03, 0.98]))
        way = [a, a + np.array([d * 0.004, -0.035, 0.006]) * k] + [a + np.array([d * (0.006 + 0.01 * q), -0.035 - 0.15 * q, 0.012 * np.sin(q * 3) + people.lean * q]) * k for q in (0.2, 0.4, 0.6, 0.8, 1.0)]
        p.braid(s, way, 0.018 * k, people.hair[:2], None, "#a07a3c")
    return join([full(people), s.mesh(), moustache(people)])


def goatee(people):
    b = shell_beard(people, 0.11, 0.17, 0.42, False)
    b = b.pick(people.box.norm(b.v)[..., 2].min(axis=1) > 0.35)
    return b if "tusk" in PARTS.get(people.base or "", {}).values() else join([b, moustache(people, 0.02, 0.44)])  # (tusks stand where a moustache would)


def pack_beard(people, name, own, fixed=None, **more):
    return bring(people, name, "beard", pick_tones(people, *own) | (fixed or {}), **more)


# style: (how it is made, how much of the hair's colour the jaw has)
BEARDS = {"none": (shorn, 0.0), "stubble": (shorn, 0.34), "short": (shorn, 0.92), "moustache": (moustache, 0.0), "goatee": (goatee, 0.12), "full": (full, 0.9), "long": (long_beard, 0.9), "braided": (braided_beard, 0.9),
          "clan": (lambda q: pack_beard(q, "dwarf_berserker", ("#af4922",), {"#8d8b88": "#8d8b88"}), 0.9),
          "elder": (lambda q: pack_beard(q, "gnome_mage", ("#c39f62",)), 0.3), "forked": (lambda q: pack_beard(q, "orc_hunter", ("#22221c", "#1c1c16"), {"#7a5535": "#7a5535"}), 0.3)}


# ------------------------------------------------------------------------------------------------ markings: paint, tattoos, scars

def quad(x0, x1, y0, y1, lean=0.0, z=0.9):
    """A stroke down the left cheek: from y0 to y1, x0..x1 wide; its foot moved by `lean`."""
    return [(x0, y0, z), (x1, y0, z), (x1 + lean, y1, z), (x0 + lean, y1, z)]


def both(marks):
    return marks + [[(-x, y, z) for x, y, z in m][::-1] for m in marks]


MARKS = {
    "none": ([], None),
    "strokes": (both([quad(x - 0.05, x + 0.05, -0.10, -0.52, -0.01) for x in (0.40, 0.56, 0.72)]), "paint"),
    "stroke": (both([quad(0.40, 0.54, 0.02, -0.70, -0.06)]), "paint"),
    "mask": (both([quad(0.12, 0.42, 0.26, -0.14), quad(0.42, 0.85, 0.28, -0.14)]), "paint"),
    "brow": ([quad(-0.05, 0.05, 0.74, 0.30), quad(0.12, 0.20, 0.68, 0.38), [(-x, y, z) for x, y, z in quad(0.12, 0.20, 0.68, 0.38)][::-1]], "paint"),
    "chin": ([quad(-0.04, 0.04, -0.66, -0.86), quad(0.10, 0.17, -0.66, -0.83), [(-x, y, z) for x, y, z in quad(0.10, 0.17, -0.66, -0.83)][::-1]], "paint"),
    "tears": (both([quad(0.36, 0.46, -0.10, -0.28, 0.0), quad(0.375, 0.445, -0.34, -0.46, 0.0), quad(0.39, 0.43, -0.52, -0.60, 0.0)]), "paint"),
    "scar": ([quad(0.28, 0.33, 0.52, -0.02, 0.10), quad(0.42, 0.47, -0.12, -0.62, 0.12)], "dark"),
    "scar_cheek": ([[(-0.30, -0.22, 0.9), (-0.30, -0.27, 0.9), (-0.85, -0.52, 0.9), (-0.85, -0.47, 0.9)][::-1], [(-0.50, -0.20, 0.9), (-0.46, -0.20, 0.9), (-0.60, -0.56, 0.9), (-0.64, -0.56, 0.9)][::-1]], "dark"),
    "freckles": (both([quad(x, x + 0.045, y, y - 0.045) for x, y in ((0.20, -0.17), (0.31, -0.13), (0.42, -0.20), (0.52, -0.12), (0.26, -0.27), (0.38, -0.30), (0.50, -0.27), (0.62, -0.20), (0.12, -0.12))]), "dark"),
}


LEVEL = (0.13, -0.52)


def marking(people, face, kind):
    """The marking laid on that face (a whole one, from People.face)."""
    quads, tone = MARKS[kind]
    if not quads:
        return None
    names = roles(face, people.table)
    on = p.Head(people.folk, face.pick(~np.isin(names, ("tusk",)) & (np.abs(people.box.norm(face.v)[..., 0]).max(axis=1) < 1.02)))
    # The strokes are drawn for a face whose eyes and mouth lie at LEVEL: they move with this one's.
    eye, mouth, _n = features(face, names, people.box)
    level = []
    for x, y in ((eye[0], eye[1]), (0.0, mouth)):
        at = people.box.back(np.array([x, y, 0.0]))
        way = at + [0, 0, surface(on.mesh, at, [np.array([0, 0, 1.0])])[0]] - on.mid
        level.append(way[1] / way[2] * 0.9)
    a = (level[0] - level[1]) / (LEVEL[0] - LEVEL[1])
    quads = [[(x, level[0] + (y - LEVEL[0]) * a, z) for x, y, z in m] for m in quads]
    m = rigid(p.paint(on, quads, people.tones[tone]))
    if kind in ("mask", "stroke", "scar"):  # it runs over the eyes: they come up through it
        e = copy(face.pick(np.isin(names, ("white", "iris", "lash", "brow"))))
        e.v[..., 2] += 0.0075 * on.k
        m = join([m, rigid(e)])
    return m


# ------------------------------------------------------------------------------------------------ the table

def of_pack(name, scalp, **more):
    """The colours of a pack character's own head."""
    out = {}
    for c, n in PARTS[name].items():
        out.setdefault(n, c)
    out.setdefault("lip", "#c4806c")
    out.setdefault("lip2", out["lip"])
    out.setdefault("lash", out.get("iris", "#241a14"))
    out.setdefault("dark", out["lip"])
    out.setdefault("mouth", "#5a3228")
    out.setdefault("white", "#e4ddd4")
    return {"scalp": scalp, "beard": scalp, "tusk": "#e0d6bc"} | out | more


def distinct(tones):
    """No two parts in quite the same colour, so that each can be told by it."""
    seen, out = set(), {}
    for n, c in tones.items():
        while c in seen:
            c = "#%02x%02x%02x" % tuple(min(255, int(c[i:i + 2], 16) + (k == 0)) for k, i in enumerate((1, 3, 5)))
        seen.add(c)
        out[n] = c
    return out


def ears_of(name, size=1.0):
    """The ears of a pack character, on another people's head."""
    def fn(people):
        m, names, b = raw(name)
        on = of_ears(b.norm(m.v)) & (share(m, "Head") > 0.5)
        e, names = rigid(copy(m.pick(on))), np.where(np.isin(names[on], ("dark", "lip", "lip2")), "dark", "skin")
        e.v = b.norm(e.v)
        if size != 1.0:
            root = np.array([0.94, 0.45, -0.3])
            s = np.sign(e.v[..., :1].mean(axis=1, keepdims=True))
            e.v = (e.v * np.concatenate([s, np.ones_like(s), np.ones_like(s)], axis=-1) - root) * size + root
            e.v[..., 0] *= s[..., 0]
        e.v = people.box.back(e.v)
        return paint_as(e, names, people.tones)
    return fn


def trimmings(look):
    """What was added to the knight's bare face: ears, tusks, rings."""
    def fn(people):
        return people.first["body"].pick(slice(846, None)) if len(people.first["body"].v) > 846 else None
    return fn


def make():
    """Every people and gender: how its heads are made and what one can choose."""
    k = g.source("human_knight")
    knight = of_pack("human_knight", "#d8c285")
    orc = {"skin": g.SKIN, "scalp": g.STUBBLE, "brow": "#1e1815", "lip": "#5d4433", "lip2": "#6d5038", "mouth": "#2b1a14", "dark": g.SKIN_DARK, "white": "#ddd6bd", "iris": "#dba63a", "lash": "#1a1310", "tusk": g.BONE, "beard": g.STUBBLE, "paint": "#7a2a22"}
    fro = {n: c for n, c in p.F_TONES.items() if n != "neck"} | {"paint": p.F_PAINT, "beard": "#b09c6c", "tusk": g.BONE}
    dus = {n: c for n, c in p.K_TONES.items() if n != "neck"} | {"paint": "#8e2438", "beard": "#b9b5c6", "tusk": g.BONE}
    gno = {n: c for n, c in p.G_TONES.items() if n != "neck"} | {"paint": "#3f8f8a", "beard": "#a85a2c", "tusk": g.BONE}
    hal = {n: c for n, c in p.H_TONES.items() if n != "neck"} | {"paint": "#5f7d46", "beard": "#6d4226", "tusk": g.BONE}
    dwa = of_pack("dwarf_priest", "#a74b26", paint="#2f5560")
    P = p
    knightly = lambda: {"body": copy(k.meshes["body"]), "hair": k.meshes["hair"]}  # noqa: E731
    kept = lambda folk, name, *what: lambda: {"body": copy(p.man_head(folk, name, (1, 1, 1), {}))} | {n: source(name).meshes[n] for n in what}  # noqa: E731
    women = [None, {"jaw": 0.10, "chin": 0.22, "nose": 0.38, "lips": 0.9, "cheek": 0.07, "eye": -0.12, "snub": 0.02}, ("elf_mage", {"lips": 0.5, "nose": -0.05}), ("dwarf_priest", {"eye": 0.06}),
             {"long": 0.09, "sunk": 0.6, "beak": 0.12, "hook": 0.09, "slant": 0.18, "chin": -0.22, "lips": -0.3, "eye": -0.15, "brow": 0.04}]
    out = {}

    def add(name, folk, first, tones, hair, faces, styles, beards, marks, extras=None, base=None):
        people = People(folk, first, distinct(tones), hair, faces, extras, base)
        people.beards = beards
        assert not set(hair) & set(people.tones.values()), name
        people.name, people.styles, people.beards, people.kinds = name, styles, beards, marks
        out[name] = people

    all_w = ["long", "waves", "bob", "curls", "bun", "tail", "plaits", "crown_braid", "crest", "shorn"]
    all_m = ["cropped", "swept", "combed", "loose", "tail", "tousled", "crest", "shorn", "bald"]
    beards = ["none", "stubble", "short", "moustache", "goatee", "full", "long", "braided"]
    add("highlander_female", P.WOMAN, knightly, knight | {"paint": "#5a2a22"}, ("#d8c286", "#b29a5d"), women, ["own"] + all_w, [], ["none", "freckles", "scar", "scar_cheek", "chin"], ears_of("human_warrior", 0.8))
    man = of_pack("human_warrior", "#7a614b", paint="#33506b") | {"beard": "#8f7763"}
    add("highlander_male", P.MAN, kept(P.MAN, "human_warrior", "hair"), man, ("#8b7055", "#725a45"),
        [None, ("human_priest", {"jaw": 0.03}), ("elf_assassin", {"jaw": 0.10, "chin": 0.12, "slant": -0.12, "brow": 0.03}), ("halfling_monk", {"jaw": 0.06, "brow": 0.03}), {"sunk": 0.6, "hook": 0.10, "long": 0.10, "slant": -0.16, "beak": 0.08, "brow": 0.05, "chin": -0.12}],
        ["own"] + all_m, ["short"] + [b for b in beards if b != "short"], ["none", "scar", "scar_cheek", "freckles", "brow"], ears_of("human_warrior"), "human_warrior")
    elf = of_pack("elf_mage", "#cfc4a8", iris="#3b261d", paint="#4f7a4a")
    add("vaelith_female", P.ELF_W, kept(P.ELF_W, "elf_mage", "hair"), elf, ("#e2d8c0", "#c8bda3"),
        [None, ("human_knight", {"chin": -0.12, "slant": 0.14, "nose": -0.08}), ("dwarf_priest", {"jaw": -0.06, "chin": -0.14, "slant": 0.12}), {"eye": 0.28, "lips": 1.1, "cheek": 0.08, "jaw": 0.06, "chin": 0.12, "snub": 0.03}, {"sunk": 0.6, "hook": 0.09, "slant": 0.2, "long": 0.09, "beak": 0.08, "chin": -0.15}],
        ["own"] + all_w, [], ["none", "tears", "brow", "stroke", "freckles"], ears_of("elf_mage"), "elf_mage")
    add("vaelith_male", P.ELF_M, kept(P.ELF_M, "elf_hunter", "hair"), of_pack("elf_hunter", "#cdae58", iris="#32221d", paint="#4f7a4a"), ("#e3c465", "#c8a64b"),
        [None, ("elf_assassin", {}), ("human_priest", {"jaw": -0.08, "chin": -0.1, "slant": 0.12}), ("halfling_monk", {"chin": -0.12, "slant": 0.14, "long": 0.04}), {"sunk": 0.6, "hook": 0.10, "slant": 0.18, "long": 0.09, "beak": 0.08}],
        ["own", "fringe"] + all_m, ["none", "stubble", "moustache", "goatee"], ["none", "tears", "brow", "stroke", "scar"], ears_of("elf_hunter"), "elf_hunter")
    add("deepkin_female", P.DWARF, P.dwarf_look, dwa, ("#a74b27", "#79351c"),
        [None, ("human_knight", {"jaw": 0.08, "chin": 0.1, "nose": 0.25}), {"nose": 0.6, "beak": 0.10, "cheek": 0.09, "lips": 0.6, "chin": 0.15}, ("elf_mage", {"jaw": 0.08, "nose": 0.3, "chin": 0.1}), {"sunk": 0.5, "brow": 0.07, "jaw": 0.10, "lips": -0.3, "hook": 0.08, "long": 0.06, "slant": 0.2}],
        ["own"] + all_w, [], ["none", "freckles", "chin", "stroke", "scar"], ears_of("human_warrior", 0.8), "dwarf_priest")
    add("deepkin_male", P.DWARF_M, lambda: {"body": dwarf_whole(P.DWARF_M), "hair": source("dwarf_berserker").meshes["hair"], "beard": source("dwarf_berserker").meshes["beard"]},
        of_pack("dwarf_berserker", "#8f3c1c", dark="#c27967", beard="#a8461f", paint="#2f5560"), ("#af4923", "#94391a"),
        [None, ("human_warrior", {"jaw": 0.08, "nose": 0.3, "brow": 0.04}), ("human_priest", {"jaw": 0.08, "nose": 0.35}), ("halfling_monk", {"nose": 0.45, "beak": 0.06, "jaw": 0.08}), {"brow": 0.10, "nose": 0.6, "hook": 0.09, "beak": 0.12, "eye": 0.3}],
        ["own"] + all_m, ["own", "none", "stubble", "short", "moustache", "goatee", "full", "long", "braided"], ["none", "scar", "brow", "stroke", "scar_cheek"], ears_of("human_warrior"), "dwarf_berserker")
    add("duskborn_female", P.DUSK_W, P.dusk_woman_look, dus, p.K_HAIR, women[:2] + [("elf_mage", {"slant": 0.12, "chin": -0.08}), ("dwarf_priest", {"chin": -0.14, "jaw": -0.06, "slant": 0.14}), women[4]],
        ["own"] + all_w, [], ["none", "tears", "brow", "stroke", "mask"], trimmings(None))
    add("duskborn_male", P.DUSK_M, P.dusk_man_look, dus | {"dark": p.K_DARK}, p.K_HAIR,
        [None, ("elf_hunter", {"slant": 0.1}), ("human_priest", {"jaw": -0.08, "chin": -0.1, "slant": 0.14}), ("human_warrior", {"jaw": -0.06, "slant": 0.12}), {"sunk": 0.6, "hook": 0.10, "long": 0.09, "beak": 0.08, "slant": 0.15}],
        ["own", "fringe"] + all_m, ["none", "stubble", "moustache", "goatee", "short"], ["none", "tears", "brow", "stroke", "mask"], ears_of("elf_assassin"), "elf_assassin")
    add("hollowfolk_female", P.HALF, P.half_look, hal, p.H_HAIR, [None, {"nose": 0.6, "cheek": 0.10, "lips": 0.8, "eye": -0.18, "jaw": 0.08}, ("elf_mage", {"cheek": 0.05, "eye": 0.12}), ("dwarf_priest", {"eye": 0.12, "snub": 0.03}), {"eye": 0.18, "chin": -0.25, "snub": 0.06, "nose": -0.25, "jaw": -0.09, "slant": 0.15}],
        ["own"] + all_w, [], ["none", "freckles", "scar_cheek", "tears", "stroke"], trimmings(None))
    add("hollowfolk_male", P.own("halfling_hunter"), kept(P.own("halfling_hunter"), "halfling_hunter", "hair"), of_pack("halfling_hunter", "#93543e", paint="#5f7d46"), ("#b67155", "#8d553b"),
        [None, ("halfling_assassin", {}), ("halfling_monk", {"cheek": 0.05}), ("human_priest", {"eye": 0.12, "nose": 0.2, "snub": 0.02}), {"nose": 0.7, "beak": 0.10, "cheek": 0.10, "jaw": 0.07, "eye": -0.1}],
        ["own"] + all_m, ["none", "stubble", "short", "moustache", "goatee", "full"], ["none", "freckles", "scar", "scar_cheek", "stroke"], ears_of("halfling_hunter"), "halfling_hunter")
    add("frostmane_female", P.FROST_W, P.frost_woman_look, fro, p.F_HAIR, women, ["own"] + all_w, [], ["strokes", "none", "mask", "stroke", "freckles", "scar"], ears_of("human_warrior", 0.8))
    add("frostmane_male", P.FROST_M, P.frost_man_look, fro | {"dark": p.F_DARK, "iris": "#4b83a8"}, p.F_HAIR,
        [None, ("human_priest", {"jaw": 0.06, "brow": 0.04}), ("halfling_monk", {"jaw": 0.08, "brow": 0.05, "nose": 0.15}), ("halfling_assassin", {"jaw": 0.08, "brow": 0.06, "chin": 0.08}), {"sunk": 0.6, "hook": 0.10, "brow": 0.08, "beak": 0.08, "long": 0.06}],
        ["own"] + all_m, ["own", "none", "stubble", "short", "moustache", "goatee", "full", "long", "braided", "elder"], ["none", "strokes", "mask", "stroke", "scar"], ears_of("human_warrior"), "human_warrior_f")
    add("morrok_female", g_orc(), g.orc_look, orc, (g.HAIR, g.HAIR_LIGHT), [None, {"nose": 0.35, "jaw": 0.12, "brow": 0.07, "chin": 0.18, "eye": -0.15}, {"eye": 0.22, "nose": -0.32, "lips": 0.5, "chin": -0.18, "jaw": -0.08, "slant": 0.15}, {"sunk": 0.6, "slant": 0.2, "hook": 0.09, "long": 0.07}, {"cheek": 0.12, "snub": 0.07, "chin": 0.2, "beak": 0.05}],
        ["own"] + all_w, [], ["none", "strokes", "stroke", "mask", "chin", "scar"], trimmings(None))
    add("morrok_male", P.own("orc_warrior"), kept(P.own("orc_warrior"), "orc_warrior", "hair"), of_pack("orc_warrior", "#3d3f2c", white="#e0d6bd", paint="#7a2a22"), ("#322e2a", "#22221c"),
        [None, ("orc_hunter", {}), ("orc_berserker", {}), {"jaw": 0.14, "brow": 0.11, "nose": 0.4, "chin": 0.15}, {"sunk": 0.6, "hook": 0.12, "slant": 0.18, "beak": 0.08, "jaw": -0.06}],
        ["own", "topknot"] + all_m, ["none", "stubble", "goatee", "forked"], ["none", "strokes", "stroke", "mask", "scar"], ears_of("orc_warrior"), "orc_warrior")
    add("tinkerling_female", P.GNOME, P.gnome_look, gno, p.G_HAIR, [None, {"nose": 0.6, "beak": 0.16, "cheek": 0.10, "eye": -0.15}, ("elf_mage", {"eye": 0.25, "nose": 0.5, "snub": 0.03, "cheek": 0.06}), ("dwarf_priest", {"eye": 0.2, "nose": 0.5, "snub": 0.03}), {"eye": -0.22, "chin": -0.25, "long": 0.09, "nose": -0.45, "sunk": 0.8, "slant": 0.25}],
        ["own"] + all_w, [], ["none", "freckles", "tears", "brow", "scar_cheek"], trimmings(None))
    add("tinkerling_male", P.own("gnome_warrior"), kept(P.own("gnome_warrior"), "gnome_warrior"), of_pack("gnome_warrior", "#c87940", iris="#2a221d", paint="#3f8f8a", beard="#c37440"), ("#c87a40", "#b0632f"),
        [None, ("gnome_mage", {}), ("halfling_monk", {"nose": 0.6, "beak": 0.08, "eye": 0.2}), ("human_priest", {"nose": 0.5, "beak": 0.1, "eye": 0.2}), {"nose": 0.8, "beak": 0.2, "sunk": 0.7, "brow": 0.06}],
        ["shorn", "swept", "tousled", "combed", "cropped", "tail", "crest", "loose", "bald"], ["none", "stubble", "short", "moustache", "goatee", "full", "long", "elder"], ["none", "freckles", "scar", "scar_cheek", "brow"], ears_of("halfling_monk"), "gnome_warrior")
    return out


def g_orc():
    return p.Folk(g.ORC, ((0.19, 0.15), (0.17, 0.14), 0.055, 0.05, 0.09, 0.06, 1.1, 1.1))


def dwarf_whole(folk):
    """The berserker's head, with the jaw that his beard hides."""
    m, names, b = raw("dwarf_berserker")
    f, fn = face_of("dwarf_berserker", *JAWS["dwarf_berserker"])
    tones = distinct(of_pack("dwarf_berserker", "#8f3c1c", dark="#c27967", beard="#a8461f", paint="#2f5560"))
    f = paint_as(f, fn, tones)
    f.v = b.back(f.v)
    ears = of_ears(b.norm(m.v)) & (share(m, "Head") > 0.5) & (names != "brow")
    return join([f, copy(m.pick(ears)), copy(m.pick((share(m, "Head") < 0.5) & (names == "skin")))])
