"""Phase 74: the peoples of tools/gen_folk.py other than the orc woman: how each is built, their faces, hair and clothes."""
import numpy as np

import gen_folk as g
from folk_mesh import Shape, carry, join
from gen_folk import BRASS, build, bump, fur_collar, limbs, source, step, surface, worn

# How thick the body under the clothes of each source is: chest and waist (side to side, front to back), upper arm, forearm,
# thigh, shin (radii, metres), and the size of hands and feet against a human's. What fits one body is brought to another by these.
GIRTH = {
    "human_knight": ((0.165, 0.135), (0.145, 0.120), 0.050, 0.043, 0.085, 0.050, 1.0, 1.0),
    "human_assassin": ((0.148, 0.116), (0.150, 0.108), 0.040, 0.038, 0.073, 0.045, 0.95, 0.95),
    "elf_mage": ((0.155, 0.125), (0.155, 0.125), 0.045, 0.045, 0.080, 0.042, 1.0, 1.0),
    "human_warrior": ((0.170, 0.130), (0.165, 0.130), 0.060, 0.055, 0.077, 0.052, 1.0, 1.0),
    "human_priest": ((0.185, 0.130), (0.180, 0.135), 0.052, 0.034, 0.085, 0.042, 1.0, 1.0),
    "human_mage": ((0.185, 0.130), (0.180, 0.135), 0.056, 0.034, 0.085, 0.056, 1.0, 1.0),
    "elf_assassin": ((0.178, 0.135), (0.175, 0.135), 0.058, 0.050, 0.080, 0.057, 1.0, 1.0),
    "elf_hunter": ((0.165, 0.130), (0.155, 0.122), 0.055, 0.045, 0.072, 0.055, 1.0, 1.0),
    "dwarf_knight": ((0.210, 0.180), (0.180, 0.155), 0.075, 0.060, 0.105, 0.078, 0.95, 0.95),
    "dwarf_priest": ((0.187, 0.146), (0.170, 0.139), 0.058, 0.031, 0.100, 0.072, 0.90, 0.95),
    "dwarf_berserker": ((0.196, 0.147), (0.182, 0.140), 0.059, 0.052, 0.101, 0.078, 0.95, 0.95),
    "gnome_warrior": ((0.125, 0.115), (0.125, 0.108), 0.042, 0.038, 0.066, 0.055, 0.62, 0.70),
    "gnome_mage": ((0.112, 0.080), (0.115, 0.088), 0.036, 0.020, 0.060, 0.032, 0.60, 0.65),
    "halfling_assassin": ((0.122, 0.087), (0.115, 0.088), 0.028, 0.028, 0.048, 0.026, 0.62, 0.68),
    "halfling_hunter": ((0.121, 0.087), (0.110, 0.085), 0.023, 0.020, 0.048, 0.027, 0.62, 0.68),
    "orc_hunter": ((0.235, 0.170), (0.220, 0.165), 0.076, 0.075, 0.100, 0.080, 1.2, 1.15),
    "orc_warrior": ((0.210, 0.170), (0.215, 0.175), 0.061, 0.062, 0.090, 0.072, 1.15, 1.15),
}


class Folk:
    """One people and gender: bones, girth (as in GIRTH) and a shape for what was cut for the other gender."""

    def __init__(self, at, girth, figure=0.0):
        self.at, self.girth, self.curve = at, girth, figure

    def wide(self, model, **more):
        s, t = GIRTH[model], self.girth
        chest, waist = [t[0][k] / s[0][k] for k in (0, 1)], [t[1][k] / s[1][k] for k in (0, 1)]
        arm, fore, thigh, shin, hand, foot = [t[k] / s[k] for k in range(2, 8)]
        mid = [(c + w) / 2 for c, w in zip(chest, waist)]
        return {"all": chest, "Hips": waist, "Spine": waist, "Spine1": mid, "Spine2": chest, "Neck": chest, "Head": (hand, hand), "Shoulder": ((arm + chest[0]) / 2, (arm + chest[1]) / 2),
                "Arm": (arm, arm), "ForeArm": (fore, fore), "Hand": (hand, hand), "UpLeg": (thigh, thigh), "Leg": (shin, shin), "Foot": (foot, foot), "ToeBase": (foot, foot)} | more

    def wear(self, model, names, dye, shaped=False, **more):
        out = worn(model, names, self.wide(model, **more), dye, False, self.at)
        if shaped and self.curve:
            for m in out.values():
                m.warp(self.shape)
        return out

    def bare(self, model, dye, shaped=False, **more):
        m = limbs(model, self.wide(model, **more), dye, self.at)
        return m.warp(self.shape) if shaped and self.curve else m

    def shape(self, v):
        """A woman's shape for what was cut for a man."""
        a, k = self.at, self.curve
        waist, bust, tall = a["Spine1"][1] - 0.3 * (a["Spine1"][1] - a["Spine"][1]), a["Spine2"][1] + 0.03 * a["Head"][1] / 1.5, a["Head"][1] / 1.5
        x, y, z = v[:, 0].copy(), v[:, 1].copy(), v[:, 2].copy()
        mid = a["Spine1"][2]
        trunk = step(0.32 * tall - np.abs(x), 0, 0.1 * tall)
        pinch = trunk * k * bump(y, waist, 0.085 * tall)
        v[:, 0], v[:, 2] = x * (1 - 0.14 * pinch), mid + (z - mid) * (1 - 0.1 * pinch)
        v[:, 2] += trunk * k * step(z, mid, mid + 0.1 * tall) * 0.036 * tall * bump(y, bust, 0.07 * tall) * bump(np.abs(x), 0.075 * tall, 0.075 * tall)
        return v

    def collar(self, furs, front=0.4, seed=1, drop=0.085, tufts=17, up=0.0):
        k, a = self.at["Head"][1] / 1.59, self.at
        return fur_collar(source("human_knight").joints, a["LeftShoulder"][1] + 0.075 * k + up, self.girth[0][0] * 1.02, self.girth[0][1] * 1.08, a["Spine2"][2] - 0.012,
                          drop * k, tufts, front, seed, furs, k)


# ------------------------------------------------------------------------------------------------ heads

FACE = {"#eccab6": "skin", "#d8c285": "scalp", "#a4804b": "brow", "#c8857d": "lip", "#e2a69b": "lip2", "#95554d": "mouth", "#d8ad98": "dark", "#ece5dd": "white", "#492e22": "iris", "#3d261c": "lash"}


def woman_face(folk, size, tones, **cut):
    """The knight's bare face, recut: `size` is how much larger (across, up, deep); `cut` as below."""
    src = source("human_knight")
    m, o = src.meshes["body"].pick(slice(None)), src.at["Head"]
    c = {"jaw": 0.0, "chin": 0.0, "cheek": 0.0, "nose": 0.0, "snub": 0.0, "eye": 0.0, "brow": 0.0, "round": 0.0, "slant": 0.0, "crown": 0.0} | cut

    def recut(v):
        x, y, z = v[:, 0].copy(), v[:, 1] - o[1], v[:, 2] - o[2]
        head, front = step(y, -0.03, 0.0), step(z, 0.0, 0.09)
        back = step(-z, 0.0, 0.1) * step(y, -0.02, 0.05)
        v[:, 0] = x * (1 + c["jaw"] * bump(y, 0.01, 0.045) * head - c["chin"] * step(0.02 - y, 0, 0.035) * head + c["cheek"] * bump(y, 0.05, 0.03) * front - 0.16 * back)
        v[:, 2] += front * c["brow"] * bump(y, 0.118, 0.012)
        v[:, 1] += 0.02 * back * step(0.05 - y, 0, 0.05) + c["crown"] * bump(x, 0, 0.07) * step(y, 0.11, 0.16)
        nose = front * bump(x, 0, 0.024) * bump(y, 0.055, 0.024)
        v[:, 0] += x * c["nose"] * nose
        v[:, 2] += c["snub"] * nose
        v[:, 1] += 0.35 * abs(c["snub"]) * nose
        for d in (1, -1):  # larger eyes, and their slant
            near = front * bump(x - d * 0.042, 0, 0.03) * bump(y, 0.096, 0.02)
            v[:, 1] += near * ((y - 0.096) * c["eye"] + c["slant"] * (np.abs(x) - 0.042) / 0.03)
            v[:, 0] += near * (x - d * 0.042) * c["eye"] * 0.6
        return v
    m = type(m)(m.v.copy(), m.group.copy(), m.col.copy(), m.jo, m.we).warp(recut)
    m.dye({k: tones[v] for k, v in FACE.items()})
    neck = tones.get("neck", 1.0)
    return carry(m, src.joints, src.at, folk.at, {"Head": (size[0], size[2]), "Head_long": size[1], "Neck": (neck, neck), "Spine2": (neck, neck)})


def man_head(folk, model, size, dye, neck=1.0):
    """The head and neck of a source, as they are but for size and colours."""
    src = source(model)
    m = src.meshes["body"]
    ids = [src.joints.index("Head"), src.joints.index("Neck")]
    edge = 0.11 * min(1.0, src.at["Head"][1] / 1.5)
    keep = (np.where(np.isin(m.jo, ids), m.we, 0).sum(axis=2).mean(axis=1) >= 0.3) | ((np.abs(m.v[:, :, 0]).max(axis=1) <= edge) & (m.v[:, :, 1].max(axis=1) >= src.at["Spine2"][1]))
    return carry(m.pick(keep), src.joints, src.at, folk.at, {"Head": (size[0], size[2]), "Head_long": size[1], "Neck": (neck, neck), "Spine2": (neck, neck)}).dye(dye)


class Head:
    """Where things are on a finished head, for ears and hair: x across, y up, z ahead, in parts of the head's size."""

    def __init__(self, folk, *meshes):
        mesh = join(meshes)
        self.o = folk.at["Head"]
        i = source("human_knight").joints.index("Head")
        self.mesh = mesh.pick(np.where(mesh.jo == i, mesh.we, 0).sum(axis=2).min(axis=1) > 0.6)
        v = self.mesh.v.reshape(-1, 3)
        v = v[np.abs(v[:, 0]) < 0.13]
        self.top, self.half = v[:, 1].max(), np.percentile(np.abs(v[:, 0]), 98)
        self.front, self.back = v[:, 2].max(), v[:, 2].min()
        self.k = (self.top - self.o[1]) / 0.2  # (against a human head)
        self.mid = np.array([0, self.o[1] + 0.095 * self.k, (self.front + self.back) / 2 - 0.004 * self.k])
        low = self.o[1] - 0.1 * self.k

        def bones(p):
            t = float(step(p[1], low, low + 0.14 * self.k))
            return {"Head": t, "Neck": (1 - t) * 0.5, "Spine2": (1 - t) * 0.5} if t < 1 else {"Head": 1.0}
        self.bones = bones

    def out(self, way, lift=0.0):
        way = np.asarray(way, float) / np.linalg.norm(way)
        return self.mid + way * (surface(self.mesh, self.mid, [way])[0] + lift * self.k)

    def shape(self):
        return Shape(source("human_knight").joints, self.bones)


def ears(h, skin, dark, long, rise, back, thick=1.0, ring=None, behind=0.004):
    """Pointed ears `long` from the head's side, `rise` up and swept `back` (parts of a human head)."""
    s, k = h.shape(), h.k
    for d in (1, -1):
        root = np.array([d * (h.half - 0.008 * k), h.mid[1] - 0.008 * k, h.mid[2] - behind * k])
        tip = root + np.array([d * long, rise, -back]) * k
        w = 0.034 * thick * k
        low, top, rear = root + [0, -w, 0.01 * k], root + [d * 0.008 * k, w, 0.004 * k], root + [d * 0.014 * k, 0, -0.03 * k]
        bulge, lobe = root + (tip - root) * 0.45 + [0, 0.7 * w, 0.008 * k], root + (tip - root) * 0.38 + [0, -0.55 * w, 0.004 * k]
        pit = root + (tip - root) * 0.28 + [-d * 0.004 * k, 0, -0.006 * k]
        o = 1 if d > 0 else -1
        for a, b, c in ((low, lobe, pit), (lobe, tip, pit), (tip, bulge, pit), (bulge, top, pit), (top, low, pit)):
            s.face([a, b, c][::o], dark)
        for a, b, c in ((lobe, low, rear), (tip, lobe, rear), (bulge, tip, rear), (top, bulge, rear)):
            s.face([a, b, c][::o], skin)
        if ring:
            at = lobe + [0, -0.008 * k, 0]
            s.tube([at + 0.012 * k * np.array([0, np.sin(t), np.cos(t)]) for t in np.arange(9) * 2 * np.pi / 8], [0.0028 * k] * 9, ring, 4, (1, 0, 0), False, False)
    return s


def locks(s, h, cols, spread, hang, thick=0.02, broad=0.034, curl=0.0, part=0.0, front=58, flare=0.0, sweep=1.0, first=52):
    """Hair combed from a parting along the middle: locks laid over the skull and hanging from it. `spread`: how many to a
    side; `hang(a)`: how far below the ears the lock at the angle `a` (from ahead, degrees) reaches; `curl` waves it."""
    k = h.k
    for d in (1, -1):
        for i in range(spread):
            t = i / (spread - 0.5)
            a = front + (180 - front) * t
            beta = np.radians(first - (first + 52) * t ** 0.8)  # where on the parting it begins: over the brow .. the back of the crown
            d0 = np.array([d * 0.06 + part, np.cos(beta), np.sin(beta)])
            end = np.array([d * np.sin(np.radians(a)), -0.12, np.cos(np.radians(a))])
            pts, ups, sizes = [], [], []
            for q in np.linspace(0, 1, 6):
                w = d0 / np.linalg.norm(d0) * np.cos(q * np.pi / 2) + end / np.linalg.norm(end) * np.sin(q * np.pi / 2)
                pts.append(h.out(w, thick * (0.25 + 0.35 * np.sin(q * np.pi / 2) + 0.1 * (i % 2)))), ups.append(w / np.linalg.norm(w))
                sizes.append((broad * k * (0.5 + 0.5 * np.sin(q * np.pi / 2)), thick * k * (0.55 + 0.45 * q)))
            low, n = hang(a), 6
            last, out = pts[-1], np.array([d * np.sin(np.radians(a)), 0, np.cos(np.radians(a)) * sweep])
            for j in range(1, n + 1):
                q = j / n
                wave = curl * np.sin(j * 2.1 + i * 1.7 + d) * (0.4 + q)
                pts.append(last + np.array([0, -low * q * k, 0]) + out * (flare * q * k + 0.6 * wave * k) + np.array([wave * 0.7 * k, 0, 0]) * np.cos(np.radians(a)))
                ups.append(out)
                sizes.append((broad * k * (1.0 - 0.55 * q ** 2 + (0.35 * abs(np.sin(j * 1.6 + i)) if curl else 0)), thick * k * (1.0 - 0.5 * q ** 2 + (0.5 * abs(np.sin(j * 1.6 + i)) if curl else 0))))
            s.tube(pts, sizes, cols[(i + (d > 0)) % len(cols)], 6, np.array(ups), False)


def swept(s, h, cols, lift, to=148, start=48, wides=(40, 46, 50, 54, 56, 54, 48, 38, 26), ridge=0.006):
    """The top combed straight back in ridges; the middle of its end is returned."""
    n, rows = 11, []
    for i in range(9):
        t = i / 8
        polar, wide = np.radians(start + t * (to - start)), np.radians(wides[i])
        row = []
        for j in range(n):
            q = j / (n - 1) * 2 - 1
            edge = 1 - abs(q) ** 4
            way = np.array([np.sin(q * wide), np.cos(q * wide) * np.sin(polar), np.cos(q * wide) * np.cos(polar)])
            row.append(h.out(way, 0.004 + lift * edge * (0.35 + 0.65 * min(1, t * 3)) + (ridge if j % 2 else 0) * edge))
        rows.append(row)
    s.grid(rows, lambda i, j: cols[j % len(cols)], smooth=False)
    s.face(rows[0], cols[0])
    return np.mean(rows[-1], axis=0)


def braid(s, way, thick, cols, end=None, band=BRASS):
    """Two strands that cross, a band and a tuft."""
    for side in (1, -1):
        path, size = [], []
        for k, p in enumerate(way):
            swing = np.sin(k * np.pi / 2 + (0 if side > 0 else np.pi))
            r = thick * (1 - 0.4 * (k / len(way)) ** 2) * (0.6 if k == 0 else 1)
            path.append(np.asarray(p) + np.array([0.43 * side * abs(swing) + 0.13 * side, 0, 0.23 * swing]) * thick)
            size.append((r * (0.82 + 0.25 * abs(swing)), r * (0.8 + 0.3 * (swing > 0))))
        s.tube(path, size, lambda i, j, side=side: cols[(i + (side > 0)) % 2], 6, (0, 0, 1), False)
    e, d = np.asarray(way[-1]), np.asarray(way[-1]) - np.asarray(way[-2])
    d = d / np.linalg.norm(d)
    s.tube([e - d * 0.5 * thick, e + d * 0.6 * thick], [0.95 * thick, 0.95 * thick], band, 7, (0, 0, 1), False)
    s.tube([e + d * 0.5 * thick, e + d * 1.6 * thick, e + d * (end or 3.2) * thick], [0.72 * thick, 0.8 * thick, 0.06 * thick], cols[0], 6, (0, 0, 1), False)


def ball(s, at, r, cols, turn=0.0):
    """A knot of hair: a ball in wound bands."""
    rows = []
    for i in range(6):
        p = np.radians(10 + 160 * i / 5)
        rows.append([at + np.array([np.sin(p) * np.cos(t + i * turn), np.cos(p), np.sin(p) * np.sin(t + i * turn)]) * r * (1 + 0.06 * (j % 2)) for j, t in enumerate(np.arange(8) * 2 * np.pi / 8)])
    s.grid(rows, lambda i, j: cols[(i + j) % 2], True, False)
    s.face(rows[0], cols[0]), s.face(rows[-1][::-1], cols[0])


# ------------------------------------------------------------------------------------------------ the dwarf woman

DWARF = Folk(source("dwarf_priest").at, ((0.187, 0.146), (0.172, 0.139), 0.058, 0.046, 0.100, 0.072, 0.92, 0.95), 0.8)
D_SKIN = {"#d6a282": "#e0ad93", "#c27968": "#c27c6d", "#496687": "#e0ad93"}
D_FUR = ("#7d6a55", "#5f4f40", "#93806a")


def dwarf_look():
    src = source("dwarf_priest")
    return {"body": man_head(DWARF, "dwarf_priest", (1, 1, 1), {}), "hair": src.meshes["hair"]}


def dwarf_cloth():
    out = DWARF.wear("elf_mage", ("robe", "sash"), {"#c49a49": "#c8973a", "#734589": "#3f5a63", "#7e4980": "#4a6a72", "#49265a": "#2a3d45", "#865a8a": "#547780", "#693d72": "#6b3f28"}, Leg=(1.55, 1.5))
    out |= DWARF.wear("dwarf_priest", ("boots", "trousers"), {"#827e6d": "#4a3b30"})
    out["body"] = DWARF.bare("elf_mage", {"#e0bba3": "#e0ad93", "#d6a991": "#e0ad93", "#b49b79": "#c89a81"})
    out["body"] = out["body"].pick(out["body"].v[:, :, 1].mean(axis=1) > 0.6)
    return out


def dwarf_leather():
    out = DWARF.wear("human_assassin", ("trousers", "jerkin", "bracers", "gloves", "pauldrons"), {"#5a5c65": "#5b4a3a", "#66696e": "#86582f", "#45474b": "#4a2f1c", "#6e7177": "#6b4528",
                                                                                                "#7c6c65": "#e0ad93", "#5a4b47": "#5a3a22"})
    out |= DWARF.wear("dwarf_berserker", ("belt", "boots"), {})
    out["pelt"] = DWARF.collar(D_FUR, 0.6, 4)
    return out


def dwarf_plate():
    return DWARF.wear("dwarf_knight", ("armour", "tabard", "belt", "boots", "gloves"), {}, True)


# ------------------------------------------------------------------------------------------------ the gnome woman

GNOME = Folk(build({"Hips": (0, 0.365, 0.008), "Spine": (0, 0.415, 0.008), "Spine1": (0, 0.468, 0.01), "Spine2": (0, 0.522, 0.008), "Neck": (0, 0.632, -0.002), "Head": (0, 0.672, 0.0)},
                   {"Shoulder": (0.03, 0.595, -0.002), "Arm": (0.092, 0.595, -0.004), "ForeArm": (0.235, 0.594, -0.006), "Hand": (0.36, 0.593, -0.008),
                    "UpLeg": (0.055, 0.35, 0.008), "Leg": (0.06, 0.198, 0.006), "Foot": (0.064, 0.055, -0.002), "ToeBase": (0.066, 0.016, 0.07)}),
             ((0.103, 0.080), (0.100, 0.082), 0.032, 0.028, 0.055, 0.037, 0.62, 0.68), 0.7)
G_TONES = {"skin": "#e3b394", "scalp": "#a85a2c", "brow": "#8a4522", "lip": "#c0705f", "lip2": "#cf8a76", "mouth": "#8a4a40", "dark": "#cc9478", "white": "#f0ece4", "iris": "#3f9a86", "lash": "#3a2218", "neck": 0.62}
G_HAIR = ("#c5692f", "#dd8344")


def gnome_look():
    face = woman_face(GNOME, (1.1, 1.14, 1.0), G_TONES, jaw=0.05, chin=0.1, cheek=0.09, nose=0.75, snub=0.012, eye=0.42, crown=0.012, slant=0.002)
    h = Head(GNOME, face)
    k = h.k
    body = join([face, ears(h, "#e3b394", "#cc8f78", 0.085, 0.045, 0.03, 1.15, None, 0.03).mesh()])
    s = h.shape()
    swept(s, h, G_HAIR, 0.024, 222, 40, (48, 60, 70, 78, 84, 86, 84, 78, 70))
    for d in (1, -1):  # a wound knot over each ear, and a lock let down before it
        at = h.out([d * 0.8, 0.72, -0.3], 0.05)
        ball(s, at, 0.066 * k, G_HAIR, 0.35)
        s.tube([at + (h.mid - at) * 0.42, at + (h.mid - at) * 0.3], [0.043 * k, 0.043 * k], "#3f8f8a", 8, (1, 0, 0), False)
        side = [h.out([d * np.sin(np.radians(a)), y, np.cos(np.radians(a))], 0.008) for a, y in ((50, 0.95), (62, 0.62), (68, 0.25), (69, -0.12))]
        side += [side[-1] + np.array([d * 0.004, -0.04, 0.004]) * k, side[-1] + np.array([d * 0.012, -0.075, 0.012]) * k]
        s.tube(side, [(0.012 * k, 0.008 * k), (0.02 * k, 0.012 * k), (0.021 * k, 0.012 * k), (0.018 * k, 0.012 * k), (0.013 * k, 0.01 * k), (0.002 * k, 0.002 * k)], G_HAIR[d > 0], 5, (d, 0, 0.4), False)
    # goggles pushed up on the brow, their strap round the head
    band = [[h.out([np.sin(t), 0.78 - 0.3 * (1 - np.cos(t)) / 2 + e, np.cos(t)], 0.034 + 0.006 * abs(np.sin(t))) for t in np.arange(20) * 2 * np.pi / 20] for e in (-0.07, 0.07)]
    s.grid(band, "#5a3a26", True, False)
    for d in (1, -1):
        way = np.array([d * 0.33, 0.8, 0.88])
        way /= np.linalg.norm(way)
        c = h.out(way, 0.03)
        s.tube([c - way * 0.012 * k, c + way * 0.026 * k], [0.037 * k, 0.034 * k], BRASS, 9, (0, 1, 0), False)
        s.tube([c + way * 0.02 * k, c + way * 0.030 * k], [0.026 * k, 0.025 * k], "#7fd0c8", 9, (0, 1, 0), False)
    return {"body": body, "hair": s.mesh()}


G_SKIN = {"#cfa386": "#e3b394", "#d8ad98": "#e3b394", "#d3907c": "#d59a80", "#c38576": "#d59a80", "#dab49b": "#e3b394", "#c8937f": "#d59a80", "#e0bba3": "#e3b394", "#d6a991": "#e3b394", "#b49b79": "#d59a80",
          "#b4826c": "#d59a80", "#8d624b": "#d59a80", "#c39480": "#d59a80"}


def gnome_cloth():
    out = GNOME.wear("gnome_mage", ("robe", "trousers", "belt", "slippers"), {"#4d8285": "#7d3f6b", "#6a9b9b": "#9b5a86", "#79a79f": "#b57a4a", "#3b6a6c": "#5c2c50", "#163232": "#38182f", "#2a4b4b": "#4a2140", "#494d55": "#4b4452",
                                                                          "#386262": "#5a3a26", "#2e5658": "#6a3459", "#1c383b": "#40203a"}, True)
    out["body"] = GNOME.bare("gnome_mage", G_SKIN)
    return out


def gnome_leather():
    out = GNOME.wear("halfling_assassin", ("trousers", "shirt", "jerkin", "belt", "bracers"), {"#655a3d": "#4f4a57", "#627c47": "#c9b48c", "#7f5a3d": "#8a5230", "#5f402a": "#5e3520", "#a37c51": "#b98a4a"}, True)
    out |= GNOME.wear("elf_assassin", ("pouches",), {})
    out |= GNOME.wear("human_mage", ("boots",), {})
    out["body"] = GNOME.bare("halfling_assassin", G_SKIN, True)
    out["body"] = out["body"].pick(out["body"].v[:, :, 1].mean(axis=1) > 0.25)
    return out


MAIL = ("trousers", "tunic", "chainmail", "belt", "bracers", "boots")


def gnome_chain():
    out = GNOME.wear("human_warrior", MAIL, {"#55625c": "#51495a", "#853526": "#2f7f7a", "#692622": "#246461", "#5d2216": "#1b4d4b", "#b6b4b2": "#c2b48e", "#939290": "#9c8c66"}, True)
    out["body"] = GNOME.bare("human_warrior", {"#deb69b": "#e3b394", "#b98368": "#d59a80"})
    return out


def gnome_plate():
    out = GNOME.wear("gnome_warrior", ("tunic", "armour", "trousers", "boots"), {}, True)
    for m in out.values():  # its patchwork of blues: to a warm red; the metal stays
        c = m.col
        blue = c[:, 2] > c[:, 0] * 1.6
        c[blue] = np.stack([c[blue, 2] * 0.62, c[blue, 0] * 0.9, c[blue, 1] * 0.38], axis=1)
    out["body"] = GNOME.bare("gnome_warrior", G_SKIN)
    return out


# ------------------------------------------------------------------------------------------------ the halfling woman

HALF = Folk(build({"Hips": (0, 0.47, 0.012), "Spine": (0, 0.528, 0.014), "Spine1": (0, 0.59, 0.016), "Spine2": (0, 0.652, 0.012), "Neck": (0, 0.768, -0.002), "Head": (0, 0.81, 0.0)},
                  {"Shoulder": (0.034, 0.732, -0.002), "Arm": (0.108, 0.732, -0.004), "ForeArm": (0.268, 0.731, -0.007), "Hand": (0.405, 0.73, -0.01),
                   "UpLeg": (0.063, 0.452, 0.012), "Leg": (0.068, 0.25, 0.01), "Foot": (0.072, 0.06, 0.0), "ToeBase": (0.075, 0.014, 0.08)}),
            ((0.112, 0.084), (0.114, 0.088), 0.030, 0.026, 0.054, 0.034, 0.62, 0.70), 0.9)
H_TONES = {"skin": "#e6bd9f", "scalp": "#6d4226", "brow": "#5c3820", "lip": "#c4705f", "lip2": "#d28f7c", "mouth": "#8a4a40", "dark": "#cf9c80", "white": "#efe9e0", "iris": "#6a7d34", "lash": "#33211a", "neck": 0.66}
H_HAIR = ("#7c4a2a", "#96603a", "#6b3f24")


def half_look():
    face = woman_face(HALF, (0.99, 0.98, 0.94), H_TONES, jaw=0.03, chin=0.08, cheek=0.08, nose=0.25, snub=0.006, eye=0.25, crown=0.008)
    h = Head(HALF, face)
    k = h.k
    body = join([face, ears(h, "#e6bd9f", "#d09a82", 0.05, 0.04, 0.015, 0.95).mesh()])
    s = h.shape()
    locks(s, h, H_HAIR, 7, lambda a: 0.075 + 0.055 * step(a, 60, 110), 0.024, 0.036, 0.028, 0.0, 84, 0.028, first=30)
    # a kerchief over it, knotted at the nape
    rows = []
    for i, polar in enumerate((52, 74, 98, 122, 146, 168, 188)):
        p = np.radians(polar)
        w = np.radians([76, 84, 86, 80, 66, 44, 14][i])
        rows.append([h.out([np.sin(q * w), np.cos(q * w) * np.sin(p) + 0.05, np.cos(q * w) * np.cos(p)], (0.036 if i == 0 else 0.050) + 0.008 * (1 - q * q)) for q in np.linspace(-1, 1, 9)])
    s.grid(rows, lambda i, j: "#b5482f" if (i + j) % 2 else "#a63f29", smooth=False)
    s.tube([(p + q) / 2 for p, q in zip(rows[0], rows[0])], [0.007 * k] * 9, "#e0c58c", 5, (0, 1, 0), False)
    return {"body": body, "hair": s.mesh()}


H_SKIN = {"#d8b49f": "#e6bd9f", "#c39281": "#d6a288", "#cfa386": "#e6bd9f", "#b4826c": "#d6a288", "#dab49b": "#e6bd9f", "#deb69b": "#e6bd9f", "#b98368": "#d6a288", "#e4bd9f": "#e6bd9f", "#e0bba3": "#e6bd9f", "#d6a991": "#e6bd9f",
          "#b49b79": "#d6a288", "#cf9f8d": "#d6a288", "#553d2e": "#d6a288", "#493222": "#d6a288", "#8d624b": "#d6a288", "#c39480": "#d6a288", "#c8937f": "#d6a288"}


def half_cloth():
    out = HALF.wear("elf_mage", ("robe", "sash"), {"#c49a49": "#e2d3ac", "#734589": "#5f7d46", "#7e4980": "#6f8d52", "#49265a": "#405a30", "#865a8a": "#7d9a5e", "#693d72": "#9c5a34"})
    bare = HALF.bare("halfling_hunter", H_SKIN)  # (barefoot, as halflings go)
    mid = np.abs(bare.v).mean(axis=1)
    out["body"] = bare.pick((mid[:, 0] > 0.3) | (mid[:, 1] < 0.17))  # only what the robe leaves bare
    return out


def half_leather():
    out = HALF.wear("halfling_assassin", ("trousers", "shirt", "jerkin", "belt", "bracers"), {"#655a3d": "#6a5a44", "#627c47": "#d8c79a", "#7f5a3d": "#7c5a34", "#5f402a": "#553a22", "#a37c51": "#b08a50"}, True)
    out["body"] = HALF.bare("halfling_assassin", H_SKIN, True)
    return out


def half_chain():
    out = HALF.wear("human_warrior", ("tunic", "chainmail", "belt", "bracers"), {"#853526": "#b0843a", "#692622": "#946c2e", "#5d2216": "#735222"}, True)
    out |= HALF.wear("halfling_assassin", ("trousers",), {"#655a3d": "#6a5a44"})
    out["body"] = HALF.bare("halfling_assassin", H_SKIN, True)
    return out


def half_plate():
    out = HALF.wear("gnome_warrior", ("tunic", "armour"), {}, True)
    for m in out.values():
        c = m.col
        blue = c[:, 2] > c[:, 0] * 1.6
        c[blue] = np.stack([c[blue, 0] * 1.3, c[blue, 1] * 0.75, c[blue, 2] * 0.22], axis=1)
    out |= HALF.wear("halfling_assassin", ("trousers", "bracers"), {"#655a3d": "#6a5a44"})
    out["body"] = HALF.bare("halfling_assassin", H_SKIN, True)
    return out


# ------------------------------------------------------------------------------------------------ the Frostmane

FROST_W = Folk(build({"Hips": (0, 0.955, 0.018), "Spine": (0, 1.07, 0.02), "Spine1": (0, 1.195, 0.022), "Spine2": (0, 1.322, 0.014), "Neck": (0, 1.545, -0.006), "Head": (0, 1.64, 0.0)},
                     {"Shoulder": (0.066, 1.485, -0.008), "Arm": (0.198, 1.485, -0.014), "ForeArm": (0.52, 1.48, -0.026), "Hand": (0.785, 1.474, -0.036),
                      "UpLeg": (0.122, 0.925, 0.018), "Leg": (0.13, 0.522, 0.006), "Foot": (0.134, 0.12, -0.004), "ToeBase": (0.138, 0.026, 0.155)}),
               ((0.182, 0.142), (0.166, 0.130), 0.054, 0.047, 0.090, 0.056, 1.08, 1.1), 1.0)
FROST_M = Folk(build({"Hips": (0, 0.985, 0.02), "Spine": (0, 1.11, 0.022), "Spine1": (0, 1.25, 0.024), "Spine2": (0, 1.395, 0.012), "Neck": (0, 1.64, -0.014), "Head": (0, 1.725, -0.006)},
                     {"Shoulder": (0.076, 1.58, -0.012), "Arm": (0.238, 1.58, -0.018), "ForeArm": (0.585, 1.574, -0.03), "Hand": (0.875, 1.568, -0.04),
                      "UpLeg": (0.132, 0.955, 0.02), "Leg": (0.142, 0.545, 0.01), "Foot": (0.152, 0.12, 0.0), "ToeBase": (0.156, 0.026, 0.17)}),
               ((0.222, 0.162), (0.196, 0.154), 0.074, 0.063, 0.100, 0.066, 1.16, 1.15))
F_SKIN, F_DARK, F_HAIR, F_PAINT = "#f0dccf", "#d9b9a8", ("#dccb9c", "#c4ae79"), "#3f7fa8"
F_FUR = ("#c9c6bf", "#a3a29e", "#dedbd3")
F_TONES = {"skin": F_SKIN, "scalp": "#b09c6c", "brow": "#a08a5a", "lip": "#b9796f", "lip2": "#cc958a", "mouth": "#82504a", "dark": "#dcb8a8", "white": "#f2efe9", "iris": "#5b9cc4", "lash": "#4a3a2c", "neck": 1.08}
F_SKINS = {n: F_SKIN for n in ("#e0bba3", "#d6a991", "#deb69b", "#dcb495", "#566a62", "#5b706c")} | {"#b49b79": F_DARK, "#b98368": F_DARK, "#c69583": F_DARK, "#d3a690": F_DARK}


def paint(h, marks, col):
    """War paint: quads laid just over the skin; each mark is corners as ways out from the head's middle."""
    s = h.shape()
    for m in marks:
        a, b, c, d = (np.asarray(w, float) for w in m)
        s.grid([[h.out((a + (b - a) * u) * (1 - t) + (d + (c - d) * u) * t, 0.0045) for u in (1, 0.5, 0)] for t in np.linspace(0, 1, 5)], col, smooth=False)
    return s.mesh()


def frost_woman_look():
    face = woman_face(FROST_W, (1.08, 1.13, 1.06), F_TONES, jaw=0.05, chin=0.06, cheek=0.03, brow=0.003, slant=0.002, crown=0.006)
    h = Head(FROST_W, face)
    k, o = h.k, h.o
    marks = []
    for d in (1, -1):  # three strokes down each cheek
        for x in (0.40, 0.56, 0.72):
            m = [(d * (x - 0.05), -0.10, 0.9), (d * (x + 0.05), -0.10, 0.9), (d * (x + 0.02), -0.52, 0.9), (d * (x - 0.03), -0.52, 0.9)]
            marks.append(m if d < 0 else m[::-1])
    body = join([face, paint(h, marks, F_PAINT)])
    s = h.shape()
    locks(s, h, F_HAIR, 7, lambda a: 0.02 + 0.2 * step(a, 95, 130), 0.022, 0.036, 0.0, 0.0, 82, 0.012, first=32)
    for d in (1, -1):  # two heavy plaits before the shoulders
        a = h.out([d * 0.97, -0.05, 0.12], 0.018)
        way = [a, a + np.array([d * 0.004, -0.045, 0.006]) * k]
        for j in range(1, 10):
            q = j / 9
            way.append(way[1] + np.array([d * (0.016 * np.sin(q * np.pi) + 0.004 * q), -0.31 * q, 0.105 * step(q, 0.0, 0.55) + 0.012 * q]) * k)
        braid(s, way, 0.027 * k, F_HAIR, None, "#8a9aa6")
    ring = [h.out([np.sin(t), 0.52 + 0.12 * np.cos(t), np.cos(t)], 0.026 - 0.018 * max(0.0, np.cos(t))) for t in np.arange(21) * 2 * np.pi / 20]  # a braided band round the brow
    s.tube(ring, [(0.012 * k, 0.010 * k)] * 21, lambda i, j: F_HAIR[(i + j // 3) % 2], 6, (0, 1, 0), False, False)
    return {"body": body, "hair": s.mesh()}


def frost_man_look():
    face = man_head(FROST_M, "human_warrior", (1.16, 1.14, 1.14), {"#deb69b": F_SKIN, "#8f7763": "#b09c6c", "#b98368": F_DARK, "#5a402e": "#a08a5a", "#e2d8cf": "#f2efe9", "#261c16": "#4b83a8", "#5d382a": "#82504a", "#c89279": "#cc958a"}, 1.2)
    src = source("human_warrior")
    top = carry(src.meshes["hair"], src.joints, src.at, FROST_M.at, {"Head": (1.18, 1.16), "Head_long": 1.16}).dye({"#8b7055": F_HAIR[0], "#725a45": F_HAIR[1]})
    s = Head(FROST_M, face, top).shape()
    locks_low(s, Head(FROST_M, face, top), F_HAIR)
    b = source("dwarf_berserker")
    beard = carry(b.meshes["beard"], b.joints, b.at, FROST_M.at, {"Head": (0.93, 1.0), "Head_long": 0.95}).dye({"#af4922": F_HAIR[1], "#8d8b88": "#8a9aa6"})
    return {"body": face, "hair": join([top, s.mesh()]), "beard": beard}


def locks_low(s, h, cols, long=0.2, spread=5):
    """Loose hair from the back of the head to the shoulders."""
    k = h.k
    for i in range(-spread, spread + 1):
        a = np.radians(180 - i * 84 / spread)
        out = np.array([np.sin(a), 0, np.cos(a)])
        top = h.out([out[0], 0.5, out[2]], -0.022)
        mid = h.out([out[0], -0.25, out[2]], 0.004)
        fall = long * (1 - 0.35 * abs(i / spread) ** 2)
        way = [top, h.out([out[0], 0.12, out[2]], -0.001), mid] + [mid + (np.array([0, -fall * q, 0]) + out * (0.02 * q + 0.004 * (i % 2))) * k for q in (0.3, 0.6, 0.85, 1.0)]
        s.tube(way, [(0.02 * k, 0.012 * k), (0.03 * k, 0.016 * k), (0.032 * k, 0.018 * k), (0.031 * k, 0.018 * k), (0.028 * k, 0.016 * k), (0.02 * k, 0.012 * k), (0.004 * k, 0.004 * k)],
               cols[i % 2], 6, np.array([out] * 7), False)


F_ROBE = {"#c49a49": "#d9d3c2", "#734589": "#4d6f8f", "#7e4980": "#5b7f9e", "#49265a": "#2f4a63", "#865a8a": "#6f92ae", "#693d72": "#6b4a30", "#9b8580": "#6b4a30", "#554947": "#3f2b1c"}
F_HIDE = {"#5a5c65": "#4c4640", "#66696e": "#7b5c40", "#45474b": "#4a3626", "#5c5351": "#4a3626", "#a7a39c": "#b9c2c8", "#6e7177": "#93735a", "#7c6c65": F_SKIN, "#5a4b47": "#5b4130", "#4f515a": "#57412f", "#222226": "#2b2019"}
F_MAIL = {"#55625c": "#4b4a4c", "#853526": "#3c5f80", "#692622": "#2f4b67", "#5d2216": "#243a52"}
F_STEEL = {"#9fa3aa": "#a9b7c4", "#6e492e": "#6b4a30", "#5c402e": "#4a3222", "#55769f": "#dcd8cc", "#324f79": "#4d6f8f", "#d8aa47": "#4d6f8f"}


def fur_boots(folk):
    return folk.wear("orc_hunter", ("boots",), {})


def frost_woman_cloth():
    out = FROST_W.wear("elf_mage", ("robe", "sash"), F_ROBE, Leg=(1.75, 1.7)) | fur_boots(FROST_W)
    boots = out["boots"]
    out["boots"] = boots.pick(boots.v[:, :, 1].max(axis=1) < 0.33)  # (no higher than the hem hides)
    out["body"] = FROST_W.bare("elf_mage", F_SKINS)
    out["pelt"] = FROST_W.collar(F_FUR, 0.35, 11)
    return out


def frost_woman_leather():
    out = FROST_W.wear("human_assassin", ("trousers", "jerkin", "harness", "bracers", "gloves"), F_HIDE) | fur_boots(FROST_W)
    out |= FROST_W.wear("orc_hunter", ("belt", "loincloth"), {"#624935": "#8a98a4", "#836249": "#a9b4bd"}, UpLeg=(1.0, 1.0), Hips=(0.8, 0.84))
    out["pelt"] = FROST_W.collar(F_FUR, 0.55, 12, 0.11)
    return out


def frost_woman_chain():
    out = FROST_W.wear("human_warrior", ("trousers", "tunic", "chainmail", "belt", "bracers"), F_MAIL, True) | fur_boots(FROST_W)
    out["body"] = FROST_W.bare("human_warrior", F_SKINS)
    out["pelt"] = FROST_W.collar(F_FUR, 0.45, 13)
    return out


def frost_woman_plate():
    out = FROST_W.wear("human_knight", ("armour", "tabard", "belt", "gauntlets", "boots"), F_STEEL)
    out["pelt"] = FROST_W.collar(F_FUR, 0.45, 14)
    return out


def frost_man_cloth():
    out = FROST_M.wear("human_priest", ("robe", "belt", "stole"), {"#d6c8a7": "#4d6f8f", "#a7997a": "#2f4a63", "#e3dccd": "#6f92ae", "#9c8768": "#6b4a30", "#7c6649": "#4a3222", "#cf9c45": "#3c4a56", "#a73b2a": "#d9d3c2"}) | fur_boots(FROST_M)
    out["body"] = FROST_M.bare("human_priest", F_SKINS)
    out["body"] = out["body"].pick(out["body"].v[:, :, 1].mean(axis=1) > 0.4)  # (the boots hold the feet)
    out["pelt"] = FROST_M.collar(F_FUR, 0.4, 21, 0.1)
    return out


def frost_man_leather():
    out = FROST_M.wear("orc_hunter", ("tunic", "trousers", "straps", "belt", "loincloth", "arm-wraps", "boots", "pelt"), {})
    for n, t in (("pelt", 1.45), ("tunic", 1.0)):
        c = out[n].col
        gray = c.mean(axis=1, keepdims=True)
        out[n].col = np.clip((gray * t + 0.02) * np.array([0.98, 1.0, 1.04]), 0, 1) if n == "pelt" else gray * np.array([1.5, 1.05, 0.72])
    src = source("orc_hunter").meshes["body"]
    skins = {n: F_SKIN for n in {g.f.hexa(c) for c in src.col}}
    out["body"] = FROST_M.bare("orc_hunter", skins)
    return out


def frost_man_chain():
    out = FROST_M.wear("human_warrior", ("trousers", "tunic", "chainmail", "belt", "baldric", "bracers"), F_MAIL) | fur_boots(FROST_M)
    out["body"] = FROST_M.bare("human_warrior", F_SKINS)
    out["pelt"] = FROST_M.collar(F_FUR, 0.45, 22, 0.1)
    return out


def frost_man_plate():
    out = FROST_M.wear("human_knight", ("armour", "tabard", "belt", "gauntlets", "boots"), F_STEEL)
    out["pelt"] = FROST_M.collar(F_FUR, 0.45, 23, 0.1)
    return out


# ------------------------------------------------------------------------------------------------ the Duskborn

DUSK_W = Folk(build({"Hips": (0, 0.868, 0.016), "Spine": (0, 0.968, 0.018), "Spine1": (0, 1.082, 0.021), "Spine2": (0, 1.195, 0.014), "Neck": (0, 1.405, -0.003), "Head": (0, 1.505, 0.0)},
                    {"Shoulder": (0.056, 1.352, -0.008), "Arm": (0.158, 1.352, -0.014), "ForeArm": (0.452, 1.346, -0.028), "Hand": (0.69, 1.34, -0.038),
                     "UpLeg": (0.1, 0.842, 0.016), "Leg": (0.106, 0.475, 0.004), "Foot": (0.108, 0.105, -0.006), "ToeBase": (0.111, 0.024, 0.125)}),
              ((0.146, 0.114), (0.140, 0.108), 0.040, 0.037, 0.074, 0.045, 0.94, 0.94), 1.0)
DUSK_M = Folk(source("elf_assassin").at, ((0.166, 0.126), (0.158, 0.124), 0.053, 0.046, 0.076, 0.054, 1.0, 1.0))
K_SKIN, K_DARK, K_HAIR = "#aaa8b8", "#8d8a9c", ("#eeecf2", "#cfccda")
K_TONES = {"skin": K_SKIN, "scalp": "#b9b5c6", "brow": "#d8d5e0", "lip": "#6e4a68", "lip2": "#7d5a78", "mouth": "#3f2a40", "dark": "#928fa2", "white": "#e8e2ea", "iris": "#c23a4c", "lash": "#1c1622", "neck": 0.95}
K_SKINS = {n: K_SKIN for n in ("#e0bba3", "#d6a991", "#deb69b", "#dcb495", "#e2c3aa", "#dcb89f")} | {n: K_DARK for n in ("#b49b79", "#b98368", "#c69583", "#d3a690", "#c49a87", "#c8a68f", "#c89f8b", "#c0907e")}


def dusk_woman_look():
    face = woman_face(DUSK_W, (0.96, 1.05, 0.98), K_TONES, jaw=-0.03, chin=0.16, cheek=0.02, nose=-0.1, slant=0.005, eye=0.08, crown=0.004)
    h = Head(DUSK_W, face)
    k = h.k
    body = join([face, ears(h, K_SKIN, K_DARK, 0.125, 0.062, 0.05, 0.85, "#b9bcc8").mesh()])
    s = h.shape()
    locks(s, h, K_HAIR, 8, lambda a: 0.03 + 0.36 * step(a, 80, 125), 0.020, 0.032, 0.0, 0.02, 82, 0.014, first=34)
    # a silver circlet with a dark stone
    ring = [h.out([np.sin(t), 0.42 + 0.02 * np.cos(t), np.cos(t)], 0.006 if np.cos(t) > 0.3 else 0.028) for t in np.arange(25) * 2 * np.pi / 24]
    s.tube(ring, [0.0045 * k] * 25, "#c4c8d2", 5, (0, 1, 0), False, False)
    c = h.out([0, 0.40, 1.0], 0.004)
    s.tube([c - [0, 0.018 * k, 0], c, c + [0, 0.014 * k, 0]], [0.001, 0.010 * k, 0.002], "#8e2438", 6, (0, 0, 1), False)
    return {"body": body, "hair": s.mesh()}


def dusk_man_look():
    src = source("elf_assassin")
    face = man_head(DUSK_M, "elf_assassin", (0.97, 1.03, 1.0), {"#e2c3aa": K_SKIN, "#c49a87": K_DARK, "#c8a68f": K_SKIN, "#2a1c16": "#c23a4c", "#c89f8b": K_DARK, "#dcd3ca": "#e8e2ea", "#2a2622": "#d8d5e0", "#694540": "#3f2a40", "#cfa492": K_DARK})
    hair = carry(src.meshes["hair"], src.joints, src.at, DUSK_M.at, {"Head": (0.98, 1.01), "Head_long": 1.03}).dye({"#383840": K_HAIR[0]})
    h = Head(DUSK_M, face, hair)
    s = h.shape()
    locks_low(s, h, K_HAIR, 0.15, 5)
    return {"body": face, "hair": join([hair, s.mesh()])}


K_ROBE = {"#c49a49": "#9aa0b0", "#734589": "#4c455f", "#7e4980": "#735c8f", "#49265a": "#332d3f", "#865a8a": "#896dab", "#693d72": "#a63d56", "#9b8580": "#4b4251", "#554947": "#312c36"}
K_HIDE = {"#5a5c65": "#484452", "#66696e": "#60586d", "#45474b": "#3b3744", "#5c5351": "#a63d56", "#a7a39c": "#aeb3c0", "#6e7177": "#746984", "#7c6c65": K_SKIN, "#5a4b47": "#453d4e", "#4f515a": "#4c4556", "#222226": "#2c2731",
          "#6c6c75": "#4c4559", "#a35365": "#b73d59", "#76777c": "#746984", "#56565c": "#453f4f"}
K_MAIL = {"#55625c": "#484452", "#853526": "#735c8f", "#692622": "#5c4973", "#5d2216": "#483859", "#b6b4b2": "#a3a0b4", "#939290": "#777486", "#795535": "#5c4e59", "#5c3d26": "#453a44", "#7f5a3b": "#5c4e59", "#8b8985": "#aeb3c0",
          "#8c6542": "#5c4e59", "#7e5a3d": "#524752", "#85603d": "#5c4e59", "#3d2e26": "#312c36"}
K_STEEL = {"#9fa3aa": "#817e90", "#6e492e": "#5c4553", "#5c402e": "#453642", "#22262a": "#2e2c34", "#3b3835": "#3f3d48", "#55769f": "#733d64", "#324f79": "#482942", "#d8aa47": "#aeb3c0"}


def dusk_woman_cloth():
    out = DUSK_W.wear("elf_mage", ("robe", "sash", "shoes"), K_ROBE)
    out["body"] = DUSK_W.bare("elf_mage", K_SKINS)
    return out


def dusk_woman_leather():
    return DUSK_W.wear("human_assassin", ("trousers", "jerkin", "harness", "collar", "capelet", "back-panel", "bracers", "pauldrons", "gloves", "knee-pads", "boots"), K_HIDE)


def dusk_woman_chain():
    out = DUSK_W.wear("human_warrior", MAIL, K_MAIL, True)
    out["body"] = DUSK_W.bare("human_warrior", K_SKINS)
    return out


def dusk_woman_plate():
    return DUSK_W.wear("human_knight", ("armour", "tabard", "belt", "gauntlets", "boots"), K_STEEL)


def dusk_man_cloth():
    out = DUSK_M.wear("human_priest", ("robe", "belt", "stole", "sandals"), {"#d6c8a7": "#4c455f", "#a7997a": "#332d3f", "#e3dccd": "#735c8f", "#9c8768": "#a63d56", "#7c6649": "#732c3f", "#cf9c45": "#aeb3c0", "#a73b2a": "#896dab",
                                                                             "#72533b": "#4b4251", "#4d3826": "#312c36"})
    out["body"] = DUSK_M.bare("human_priest", K_SKINS)
    return out


def dusk_man_leather():
    out = DUSK_M.wear("elf_assassin", ("trousers", "coat", "belt", "pouches", "hood", "bracers", "boots"), {"#222635": "#3f3b48", "#3d4965": "#5c536a", "#1c2232": "#b73d59", "#495677": "#746984", "#222a40": "#312d3a", "#c8a68f": K_SKIN,
                                                                                                        "#80695c": "#746984", "#65513d": "#735c67", "#6c5340": "#524752"})
    out["body"] = DUSK_M.bare("elf_assassin", K_SKINS)
    return out


def dusk_man_chain():
    out = DUSK_M.wear("human_warrior", MAIL + ("baldric",), K_MAIL)
    out["body"] = DUSK_M.bare("human_warrior", K_SKINS)
    return out


def dusk_man_plate():
    return DUSK_M.wear("human_knight", ("armour", "tabard", "belt", "gauntlets", "boots"), K_STEEL)


# ------------------------------------------------------------------------------------------------ the pack's own people, in what they had no outfit for

def kept(folk, model, *names):
    """The head of a source as it is, with its hair and beard."""
    def look():
        return {"body": man_head(folk, model, (1, 1, 1), {})} | {n: source(model).meshes[n] for n in names}
    return look


def own(model, girth=None, figure=0.0):
    return Folk(source(model).at, girth or GIRTH[model], figure)


ELF_W = own("elf_mage", ((0.142, 0.112), (0.140, 0.108), 0.041, 0.038, 0.074, 0.044, 0.95, 0.95), 0.9)
ELF_M, MAN, WOMAN = own("elf_hunter"), own("human_warrior"), own("human_knight", GIRTH["human_knight"], 0.8)
DWARF_M, HALF_M = own("dwarf_berserker"), own("halfling_assassin")
E_SKIN = {n: "#e0bba3" for n in ("#deb69b", "#dcb495", "#e2c3aa")} | {"#b98368": "#d6a991", "#c69583": "#d6a991", "#d3a690": "#d6a991"}


def elf_woman_leather():
    return ELF_W.wear("human_assassin", ("trousers", "jerkin", "harness", "collar", "capelet", "back-panel", "bracers", "gloves", "knee-pads", "boots"),
                      {"#5a5c65": "#4a4a38", "#66696e": "#4f6b3e", "#45474b": "#3a4a2c", "#5c5351": "#6b4a2c", "#a7a39c": "#c9b26a", "#6e7177": "#7a5a38", "#7c6c65": "#e0bba3", "#5a4b47": "#5a3f28", "#4f515a": "#5f4329",
                       "#222226": "#2b2016", "#6c6c75": "#3f5a34", "#a35365": "#c9b26a", "#76777c": "#6b4a2c", "#56565c": "#4a3620"})


def elf_woman_chain():
    out = ELF_W.wear("human_warrior", MAIL, {"#55625c": "#4a4552", "#853526": "#734589", "#692622": "#5a356c", "#5d2216": "#49265a", "#b6b4b2": "#c9ccd0", "#939290": "#a4a8b0"}, True)
    out["body"] = ELF_W.bare("human_warrior", E_SKIN)
    return out


def elf_woman_plate():
    return ELF_W.wear("human_knight", ("armour", "tabard", "belt", "gauntlets", "boots"), {"#9fa3aa": "#b4bcc2", "#55769f": "#4f7a4a", "#324f79": "#3c5f38"})


def elf_man_cloth():
    out = ELF_M.wear("human_priest", ("robe", "belt", "stole", "sandals"), {"#d6c8a7": "#4c6f3a", "#a7997a": "#35502a", "#e3dccd": "#6a8f4e", "#cf9c45": "#d8c07a", "#a73b2a": "#e2dcc4"})
    out["body"] = ELF_M.bare("human_priest", {"#dcb495": "#e0b99b", "#c69583": "#cf9f85"})
    return out


def man_leather():
    return MAN.wear("human_assassin", ("trousers", "harness", "collar", "bracers", "pauldrons", "gloves", "knee-pads", "boots"), H_LEATHER) | man_jerkin()


H_LEATHER = {"#5a5c65": "#4f4639", "#66696e": "#7d5532", "#45474b": "#4a3220", "#5c5351": "#4a3220", "#6e7177": "#8a6238", "#7c6c65": "#deb69b", "#5a4b47": "#5a3f28", "#4f515a": "#5c3d26", "#222226": "#2b2016", "#6c6c75": "#5c3d26",
             "#a35365": "#a8803e", "#76777c": "#6b4a2c", "#56565c": "#4a3620"}


def man_jerkin():
    return MAN.wear("halfling_assassin", ("shirt", "jerkin", "belt"), {"#627c47": "#8a3a2a", "#7f5a3d": "#7d5532", "#5f402a": "#5a3a22"})


def man_plate():
    return MAN.wear("human_knight", ("armour", "tabard", "belt", "gauntlets", "boots"), {"#55769f": "#8a3326", "#324f79": "#5f2018"})


def woman_cloth():
    out = WOMAN.wear("elf_mage", ("robe", "sash", "shoes"), {"#734589": "#a8483a", "#7e4980": "#b85a46", "#49265a": "#6e2a22", "#865a8a": "#c06a52", "#c49a49": "#d8c79a", "#693d72": "#5c402e"})
    out["body"] = WOMAN.bare("elf_mage", {"#e0bba3": "#eccab6", "#d6a991": "#e2a69b", "#b49b79": "#d8ad98"})
    return out


def dwarf_man_cloth():
    out = DWARF_M.wear("human_priest", ("robe", "belt", "stole"), {"#d6c8a7": "#6a4a35", "#a7997a": "#4a3222", "#e3dccd": "#8a6a48", "#a73b2a": "#2f5560"}) | DWARF_M.wear("dwarf_berserker", ("boots",), {})
    out["body"] = DWARF_M.bare("human_priest", {"#dcb495": "#d6a282", "#c69583": "#c27968"})
    out["body"] = out["body"].pick(out["body"].v[:, :, 1].mean(axis=1) > 0.4)  # (the boots hold the feet)
    return out


def half_man_plate():
    out = HALF_M.wear("gnome_warrior", ("tunic", "armour"), {}) | HALF_M.wear("halfling_assassin", ("trousers", "bracers"), {})
    for m in out.values():
        c = m.col
        blue = c[:, 2] > c[:, 0] * 1.6
        c[blue] = np.stack([c[blue, 2] * 0.42, c[blue, 2] * 0.5, c[blue, 1] * 0.3], axis=1)
    out["body"] = HALF_M.bare("halfling_assassin", {})
    return out


PEOPLE = {}
for _who, _folk, _look, _kinds in (
        ("dwarf_woman", DWARF, dwarf_look, {"cloth": dwarf_cloth, "leather": dwarf_leather, "plate": dwarf_plate}),
        ("gnome_woman", GNOME, gnome_look, {"cloth": gnome_cloth, "leather": gnome_leather, "chain": gnome_chain, "plate": gnome_plate}),
        ("halfling_woman", HALF, half_look, {"cloth": half_cloth, "leather": half_leather, "chain": half_chain, "plate": half_plate}),
        ("frostmane_woman", FROST_W, frost_woman_look, {"cloth": frost_woman_cloth, "leather": frost_woman_leather, "chain": frost_woman_chain, "plate": frost_woman_plate}),
        ("frostmane_man", FROST_M, frost_man_look, {"cloth": frost_man_cloth, "leather": frost_man_leather, "chain": frost_man_chain, "plate": frost_man_plate}),
        ("duskborn_woman", DUSK_W, dusk_woman_look, {"cloth": dusk_woman_cloth, "leather": dusk_woman_leather, "chain": dusk_woman_chain, "plate": dusk_woman_plate}),
        ("duskborn_man", DUSK_M, dusk_man_look, {"cloth": dusk_man_cloth, "leather": dusk_man_leather, "chain": dusk_man_chain, "plate": dusk_man_plate}),
        ("elf_woman", ELF_W, kept(ELF_W, "elf_mage", "hair"), {"leather": elf_woman_leather, "chain": elf_woman_chain, "plate": elf_woman_plate}),
        ("elf_man", ELF_M, kept(ELF_M, "elf_hunter", "hair"), {"cloth": elf_man_cloth}),
        ("human_woman", WOMAN, kept(WOMAN, "human_knight", "hair"), {"cloth": woman_cloth}),
        ("human_man", MAN, kept(MAN, "human_warrior", "hair"), {"leather": man_leather, "plate": man_plate}),
        ("dwarf_man", DWARF_M, kept(DWARF_M, "dwarf_berserker", "hair", "beard"), {"cloth": dwarf_man_cloth}),
        ("halfling_man", HALF_M, kept(HALF_M, "halfling_assassin", "hair"), {"plate": half_man_plate})):
    for _kind, _fn in _kinds.items():
        PEOPLE[f"{_who}_{_kind}"] = (_folk.at, _look, _fn)
