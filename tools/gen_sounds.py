#!/usr/bin/env python3
"""Synthesizes the client's placeholder sound effects and the login ambience (Phase 8), and since Phase 23
the cast and impact sound of each resist school and a few signature spell impacts.

Every sound is generated here from sine/noise envelopes, so the files are original to the project and
released CC0 (see ASSETS.md). The Phase 9 art pass replaces them; the event names in
client/data/sounds.json stay.

  python3 tools/gen_sounds.py           write client/assets/audio/*.wav
  python3 tools/gen_sounds.py --check   fail if any file differs from what this script makes
"""
import io
import math
import os
import random
import struct
import sys
import wave

RATE = 22050
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "client", "assets", "audio")


def env(t, attack, decay, total):
    if t < attack:
        return t / attack
    return max(0.0, 1.0 - (t - attack) / max(1e-6, decay)) if t < total else 0.0


def tone(freqs, dur, attack=0.005, decay=None, vol=0.5, noise=0.0, slide=0.0, seed=1):
    rng = random.Random(seed)
    decay = dur - attack if decay is None else decay
    out = []
    for i in range(int(dur * RATE)):
        t = i / RATE
        e = env(t, attack, decay, dur)
        s = 0.0
        for k, f in enumerate(freqs):
            f2 = f * (1.0 + slide * t / dur)
            s += math.sin(2 * math.pi * f2 * t) / (k + 1)
        s = s / max(1, len(freqs)) * (1.0 - noise) + (rng.random() * 2 - 1) * noise
        out.append(s * e * vol)
    return out


def concat(*parts):
    out = []
    for p in parts:
        out += p
    return out


def mix(a, b):
    n = max(len(a), len(b))
    return [(a[i] if i < len(a) else 0.0) + (b[i] if i < len(b) else 0.0) for i in range(n)]


def silence(dur):
    return [0.0] * int(dur * RATE)


def pad_loop(dur=8.0):
    # A soft drone on a minor chord with slow tremolo; loops cleanly because every partial completes
    # a whole number of cycles over `dur`.
    chord = [110.0, 130.8125, 164.8125, 220.0]
    chord = [round(f * dur) / dur for f in chord]
    out = []
    for i in range(int(dur * RATE)):
        t = i / RATE
        s = sum(math.sin(2 * math.pi * f * t) * (0.6 if k else 1.0) for k, f in enumerate(chord)) / len(chord)
        trem = 0.75 + 0.25 * math.sin(2 * math.pi * t / dur * 2)
        out.append(s * trem * 0.25)
    return out


SOUNDS = {
    "ui_click": lambda: tone([1800, 2400], 0.04, vol=0.3),
    "ui_open": lambda: tone([660, 990], 0.09, vol=0.25, slide=0.3),
    "ui_close": lambda: tone([990, 660], 0.09, vol=0.25, slide=-0.3),
    "ui_error": lambda: concat(tone([220, 233], 0.12, vol=0.35), tone([196, 208], 0.16, vol=0.35)),
    "login_ok": lambda: concat(tone([523.25], 0.1, vol=0.3), tone([659.25], 0.1, vol=0.3), tone([783.99], 0.22, vol=0.3)),
    "enter_world": lambda: mix(tone([261.6, 392.0], 0.9, attack=0.2, vol=0.3), tone([523.25], 0.9, attack=0.4, vol=0.15)),
    "melee_hit": lambda: tone([140, 90], 0.12, attack=0.002, vol=0.5, noise=0.55, seed=3),
    "melee_miss": lambda: tone([900], 0.1, attack=0.01, vol=0.2, noise=0.8, slide=-0.5, seed=4),
    "hit_taken": lambda: tone([110, 70], 0.16, attack=0.002, vol=0.55, noise=0.45, seed=5),
    "spell_cast": lambda: tone([440, 660, 880], 0.5, attack=0.15, vol=0.25, slide=0.6),
    "spell_land": lambda: mix(tone([880, 1320], 0.35, attack=0.005, vol=0.3, slide=-0.4), tone([0], 0.2, vol=0.15, noise=1.0, seed=6)),
    "spell_fizzle": lambda: tone([300], 0.25, vol=0.25, noise=0.6, slide=-0.6, seed=7),
    "heal": lambda: concat(tone([587.3, 880], 0.18, vol=0.25), tone([698.5, 1046.5], 0.3, vol=0.25)),
    "level_up": lambda: concat(*[tone([f, f * 1.5], 0.12, vol=0.3) for f in (392.0, 523.25, 659.25)], tone([783.99, 1174.7], 0.5, vol=0.3)),
    "death": lambda: concat(tone([220, 110], 0.4, vol=0.35, slide=-0.3), tone([164.8, 82.4], 0.8, vol=0.35, slide=-0.3)),
    "loot_coin": lambda: concat(tone([2093, 3136], 0.06, vol=0.25), silence(0.03), tone([2349, 3520], 0.09, vol=0.25)),
    "loot_item": lambda: tone([520, 780], 0.14, vol=0.3, noise=0.15, seed=8),
    "quest_done": lambda: concat(tone([523.25, 784], 0.15, vol=0.3), tone([659.25, 987.8], 0.15, vol=0.3), tone([1046.5, 1568], 0.4, vol=0.3)),
    "tell": lambda: concat(tone([1174.7], 0.07, vol=0.25), tone([1568], 0.12, vol=0.25)),
    "invite": lambda: concat(tone([784], 0.1, vol=0.25), tone([1046.5], 0.1, vol=0.25), tone([784], 0.1, vol=0.25)),
    "zone_ambience": pad_loop,
}


# --- Phase 23: a cast and an impact sound per resist school, and a few signature impacts ------------------
# Built from the same kind of parts: filtered noise, pitch sweeps, struck partials and crackle, placed on
# a timeline and scaled to a common peak. Each takes a seed of its own, so changing one never changes
# another.

def noise(dur, seed):
    rng = random.Random(seed)
    return [rng.random() * 2 - 1 for _ in range(int(dur * RATE))]


def lowpass(xs, cutoff):
    a = 1.0 - math.exp(-2 * math.pi * cutoff / RATE)
    y = 0.0
    out = []
    for x in xs:
        y += a * (x - y)
        out.append(y)
    return out


def highpass(xs, cutoff):
    return [x - y for x, y in zip(xs, lowpass(xs, cutoff))]


def shaped(xs, attack, release, hold=None):
    """`xs` faded in over `attack` s and out over the last `release` s (after `hold` s, if given)."""
    n = len(xs)
    out = []
    for i, x in enumerate(xs):
        t = i / RATE
        left = (n - i) / RATE if hold is None else max(0.0, hold + release - t)
        g = min(1.0, t / attack if attack > 0 else 1.0, left / release if release > 0 else 1.0)
        out.append(x * max(0.0, g))
    return out


def decaying(xs, tau):
    return [x * math.exp(-(i / RATE) / tau) for i, x in enumerate(xs)]


def sweep(f0, f1, dur, vol=1.0, curve=1.0):
    """A sine gliding from f0 to f1 Hz (exponentially when curve is 1)."""
    out = []
    phase = 0.0
    n = int(dur * RATE)
    for i in range(n):
        u = (i / max(1, n - 1)) ** curve
        f = f0 * (f1 / f0) ** u
        phase += 2 * math.pi * f / RATE
        out.append(math.sin(phase) * vol)
    return out


def struck(freqs, dur, tau, vol=1.0):
    """Struck partials (a bell, a chime): each a sine dying away, the higher ones sooner."""
    out = []
    for i in range(int(dur * RATE)):
        t = i / RATE
        out.append(vol * sum(math.sin(2 * math.pi * f * t) * math.exp(-t / (tau / (1 + k * 0.6))) / (k + 1)
                             for k, f in enumerate(freqs)) / len(freqs))
    return out


def place(dst, src, at, gain=1.0):
    """Mixes `src` into `dst` starting `at` seconds in, growing `dst` as needed."""
    i0 = int(at * RATE)
    if len(dst) < i0 + len(src):
        dst.extend([0.0] * (i0 + len(src) - len(dst)))
    for i, s in enumerate(src):
        dst[i0 + i] += s * gain
    return dst


def crackle(dur, rate, seed, tone=2500.0):
    """Sparse pops at about `rate` a second: burning wood, sizzling."""
    rng = random.Random(seed)
    out = [0.0] * int(dur * RATE)
    t = 0.0
    while True:
        t += rng.expovariate(rate)
        if t >= dur:
            break
        pop = decaying(highpass(noise(0.012, rng.randrange(1 << 30)), tone), 0.003)
        place(out, pop, t, rng.uniform(0.3, 1.0))
    return out


def pings(dur, count, lo, hi, tau, seed, start=0.0):
    """`count` chimes at random times and pitches between lo and hi Hz (ice, glass)."""
    rng = random.Random(seed)
    out = []
    for _ in range(count):
        f = rng.uniform(lo, hi)
        place(out, struck([f, f * 2.4], min(dur, tau * 5), tau), rng.uniform(start, dur * 0.8), rng.uniform(0.4, 1.0))
    return out


def bloops(dur, count, lo, hi, seed):
    """Bubbles: short sines sliding up, at random times."""
    rng = random.Random(seed)
    out = []
    for _ in range(count):
        f = rng.uniform(lo, hi)
        b = shaped(sweep(f, f * rng.uniform(1.6, 2.4), rng.uniform(0.04, 0.09)), 0.005, 0.03)
        place(out, b, rng.uniform(0.0, dur * 0.85), rng.uniform(0.4, 1.0))
    return out


def peak(xs, level):
    top = max(1e-9, max(abs(x) for x in xs))
    return [x * level / top for x in xs]


def tremolo(xs, rate, depth):
    return [x * (1 - depth + depth * (0.5 + 0.5 * math.sin(2 * math.pi * rate * i / RATE))) for i, x in enumerate(xs)]


def cast_none():
    """A warm chord swelling, with a shimmer on top (healing, warding, the unschooled)."""
    out = []
    for k, f in enumerate((392.0, 493.9, 587.3, 784.0)):
        place(out, shaped(tremolo(sweep(f * 0.995, f * 1.005, 1.1), 5.0 + k, 0.25), 0.35, 0.45), 0.0, 1.0 / (k + 1.2))
    place(out, shaped(highpass(noise(1.0, 101), 5000), 0.4, 0.5), 0.1, 0.12)
    return peak(out, 0.32)


def cast_magic():
    """A rising arcane hum with sparkles (the magic school)."""
    out = shaped(tremolo(sweep(260.0, 620.0, 1.0), 9.0, 0.4), 0.2, 0.35)
    place(out, shaped(sweep(520.0, 1240.0, 1.0, 0.4), 0.3, 0.35), 0.0)
    place(out, pings(1.0, 9, 2200, 4200, 0.04, 102), 0.1, 0.5)
    return peak(out, 0.3)


def cast_fire():
    """A roar of flame catching and growing, crackling (the fire school)."""
    roar = shaped(lowpass(noise(1.0, 103), 700), 0.45, 0.3)
    out = [r * 3.0 for r in roar]
    place(out, shaped(sweep(70.0, 110.0, 1.0, 0.5), 0.4, 0.3), 0.0)
    place(out, crackle(1.0, 28, 104), 0.0, 0.6)
    return peak(out, 0.34)


def cast_cold():
    """A thin wind with glassy chimes gathering (the cold school)."""
    out = shaped(lowpass(highpass(noise(1.1, 105), 2500), 7000), 0.4, 0.4)
    out = [x * 0.5 for x in out]
    place(out, pings(1.1, 14, 1800, 4400, 0.12, 106), 0.0, 0.9)
    return peak(out, 0.28)


def cast_poison():
    """Bubbling and a wet hiss (the poison school)."""
    out = [x * 0.35 for x in shaped(lowpass(noise(1.0, 107), 1200), 0.3, 0.3)]
    place(out, bloops(1.0, 16, 180, 420, 108), 0.0, 0.9)
    return peak(out, 0.3)


def cast_disease():
    """A low beating drone and a buzz (the disease school)."""
    out = []
    for f in (98.0, 103.5):
        place(out, shaped(sweep(f, f * 0.97, 1.1), 0.35, 0.4), 0.0, 0.8)
    buzz = shaped(tremolo([sum(math.sin(2 * math.pi * 55.0 * h * i / RATE) / h for h in range(1, 9)) for i in range(int(1.1 * RATE))], 13.0, 0.6), 0.4, 0.4)
    place(out, lowpass(buzz, 1400), 0.0, 0.35)
    return peak(out, 0.3)


def impact_none():
    """A bright struck bell."""
    out = struck([880.0, 880.0 * 2.76, 880.0 * 5.4], 0.7, 0.25)
    place(out, decaying(highpass(noise(0.03, 111), 3000), 0.006), 0.0, 0.3)
    return peak(out, 0.32)


def impact_magic():
    """A zap: a sweep down, a fizz and a ring."""
    out = shaped(sweep(1600.0, 260.0, 0.18), 0.002, 0.06)
    place(out, decaying(highpass(noise(0.2, 112), 1500), 0.05), 0.0, 0.4)
    place(out, struck([660.0, 990.0], 0.45, 0.15), 0.05, 0.6)
    return peak(out, 0.32)


def impact_fire():
    """A whoomp of flame: a thump falling in pitch, a burst of roar and a crackling tail."""
    out = decaying(sweep(150.0, 45.0, 0.35), 0.12)
    place(out, decaying(lowpass(noise(0.6, 113), 900), 0.16), 0.0, 2.2)
    place(out, crackle(0.6, 22, 114), 0.08, 0.5)
    return peak(out, 0.4)


def impact_cold():
    """Ice shattering: a sharp crack and falling shards."""
    out = decaying(highpass(noise(0.25, 115), 3500), 0.03)
    place(out, pings(0.6, 22, 2500, 6000, 0.05, 116), 0.0, 1.2)
    return peak(out, 0.34)


def impact_poison():
    """A splash and hiss with a gurgle."""
    out = decaying(lowpass(highpass(noise(0.5, 117), 500), 3000), 0.12)
    place(out, bloops(0.45, 6, 150, 320, 118), 0.03, 0.8)
    return peak(out, 0.32)


def impact_disease():
    """A wet, heavy squelch."""
    out = decaying(sweep(110.0, 38.0, 0.4), 0.14)
    place(out, decaying(lowpass(noise(0.4, 119), 500), 0.1), 0.0, 2.0)
    place(out, bloops(0.3, 3, 90, 160, 120), 0.02, 0.5)
    return peak(out, 0.36)


def thunder():
    """A crack of lightning and its rumble rolling away (Call Lightning and its kin)."""
    out = decaying(highpass(noise(0.08, 121), 1200), 0.02)
    rumble = lowpass(lowpass(noise(1.8, 122), 160), 220)
    rumble = tremolo(shaped(rumble, 0.05, 1.2), 3.5, 0.5)
    place(out, [r * 9.0 for r in rumble], 0.03)
    return peak(out, 0.45)


def holy_strike():
    """A bell and a bright chord together (smites, sun strikes)."""
    out = struck([1046.5, 1318.5, 1568.0, 1046.5 * 2.76], 0.9, 0.35)
    place(out, shaped(highpass(noise(0.5, 123), 6000), 0.005, 0.4), 0.0, 0.15)
    place(out, decaying(sweep(300.0, 120.0, 0.2), 0.06), 0.0, 0.5)
    return peak(out, 0.34)


def impact_meteor():
    """A heavy fiery crash (meteors falling)."""
    out = decaying(sweep(120.0, 32.0, 0.6), 0.22)
    place(out, decaying(lowpass(noise(1.0, 124), 600), 0.3), 0.0, 3.0)
    place(out, crackle(1.0, 30, 125), 0.1, 0.6)
    return peak(out, 0.46)


def swarm_buzz():
    """A cloud of insects whining in and out."""
    out = []
    rng = random.Random(126)
    for _ in range(5):
        f = rng.uniform(190.0, 280.0)
        wing = [math.sin(2 * math.pi * f * i / RATE + 3 * math.sin(2 * math.pi * rng.uniform(6, 11) * i / RATE)) for i in range(int(1.4 * RATE))]
        place(out, shaped(tremolo(wing, rng.uniform(2.0, 4.0), 0.7), 0.2, 0.5), rng.uniform(0.0, 0.2), 0.5)
    return peak(lowpass(out, 2500), 0.26)


SOUNDS.update({
    "cast_none": cast_none, "cast_magic": cast_magic, "cast_fire": cast_fire,
    "cast_cold": cast_cold, "cast_poison": cast_poison, "cast_disease": cast_disease,
    "impact_none": impact_none, "impact_magic": impact_magic, "impact_fire": impact_fire,
    "impact_cold": impact_cold, "impact_poison": impact_poison, "impact_disease": impact_disease,
    "thunder": thunder, "holy_strike": holy_strike, "impact_meteor": impact_meteor, "swarm_buzz": swarm_buzz,
})


# --- Phase 24: weather and night ------------------------------------------------------------------------
# Loops are made a little longer than they play and their tails crossfaded into their heads, and every
# slow swell repeats a whole number of times in the loop's length, so they repeat without a seam.

LOOP_S = 8.0
XFADE_S = 0.6


def seamless(xs, xfade=XFADE_S, length=LOOP_S):
    """`xs` made into a `length`-second loop: cut to length + xfade, then its last `xfade` seconds
    crossfaded into its start."""
    n = int(xfade * RATE)
    xs = xs[:int(length * RATE) + n]
    body = xs[:len(xs) - n]
    tail = xs[len(xs) - n:]
    for i in range(n):
        w = i / n
        body[i] = body[i] * w + tail[i] * (1 - w)
    return body


def swell(xs, rates, depth):
    """Slow rises and falls in loudness: the sum of sines at `rates` Hz (each a whole number of cycles per loop)."""
    out = []
    for i, x in enumerate(xs):
        t = i / RATE
        m = sum(math.sin(2 * math.pi * r * t + k * 1.7) for k, r in enumerate(rates)) / len(rates)
        out.append(x * (1 - depth + depth * (0.5 + 0.5 * m)))
    return out


def rain_loop():
    """Steady rain: a soft hiss and the patter of drops."""
    dur = LOOP_S + XFADE_S
    hiss = lowpass(highpass(noise(dur, 131), 500), 4500)
    out = [h * 0.5 for h in hiss]
    place(out, crackle(dur, 160, 132, tone=2800), 0.0, 0.55)
    place(out, crackle(dur, 40, 133, tone=1200), 0.0, 0.35)
    return peak(seamless(swell(out, [0.25, 0.5], 0.25)), 0.34)


def storm_loop():
    """A downpour with wind and a low rumble under it."""
    dur = LOOP_S + XFADE_S
    out = [h * 0.7 for h in lowpass(highpass(noise(dur, 134), 300), 5000)]
    place(out, crackle(dur, 320, 135, tone=2400), 0.0, 0.6)
    wind = swell(lowpass(highpass(noise(dur, 136), 120), 600), [0.125, 0.375], 0.7)
    place(out, [w * 2.5 for w in wind], 0.0)
    rumble = swell(lowpass(lowpass(noise(dur, 137), 70), 90), [0.25], 0.6)
    place(out, [r * 14.0 for r in rumble], 0.0)
    return peak(seamless(out), 0.4)


def wind_loop():
    """Wind over open ground, rising and falling, with a faint whistle."""
    dur = LOOP_S + XFADE_S
    out = swell(lowpass(highpass(noise(dur, 138), 150), 700), [0.125, 0.25], 0.75)
    whistle = swell([math.sin(2 * math.pi * (520 + 40 * math.sin(2 * math.pi * 0.25 * i / RATE)) * i / RATE) for i in range(int(dur * RATE))],
                    [0.375], 0.9)
    place(out, whistle, 0.0, 0.025)
    return peak(seamless(out), 0.3)


def blizzard_loop():
    """A howling gale full of driven snow."""
    dur = LOOP_S + XFADE_S
    out = swell(lowpass(highpass(noise(dur, 139), 250), 1600), [0.25, 0.5, 0.75], 0.6)
    place(out, [h * 0.35 for h in highpass(noise(dur, 140), 3000)], 0.0)
    howl = swell([math.sin(2 * math.pi * (380 + 90 * math.sin(2 * math.pi * 0.125 * i / RATE)) * i / RATE) for i in range(int(dur * RATE))],
                 [0.25, 0.625], 0.95)
    place(out, howl, 0.0, 0.05)
    return peak(seamless(out), 0.38)


def thunder_far():
    """Distant thunder: no crack, a long rumble rolling away."""
    rumble = lowpass(lowpass(noise(3.2, 141), 110), 140)
    rumble = tremolo(shaped(rumble, 0.25, 2.4), 2.2, 0.45)
    return peak(rumble, 0.5)


def amb_night():
    """A warm night: crickets chirping in a soft breeze."""
    out = [b * 0.25 for b in seamless(swell(lowpass(highpass(noise(LOOP_S + XFADE_S, 142), 200), 900), [0.125], 0.5))]
    rng = random.Random(143)
    for f, every in ((4300.0, 0.9), (4700.0, 1.3), (3900.0, 1.7)):
        pulse = shaped([math.sin(2 * math.pi * f * i / RATE) for i in range(int(0.014 * RATE))], 0.003, 0.006)
        t = rng.uniform(0.0, every)
        while t < LOOP_S - 0.2:  # no chirp across the seam
            for k in range(3):
                place(out, pulse, t + k * 0.03, rng.uniform(0.5, 1.0))
            t += every * rng.uniform(0.85, 1.15)
    return peak(out[:int(LOOP_S * RATE)], 0.22)


SOUNDS.update({
    "rain_loop": rain_loop, "storm_loop": storm_loop, "wind_loop": wind_loop, "blizzard_loop": blizzard_loop,
    "thunder_far": thunder_far, "amb_night": amb_night,
})


def encode(samples):
    buf = io.BytesIO()
    with wave.open(buf, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(b"".join(struct.pack("<h", int(max(-1.0, min(1.0, s)) * 32767)) for s in samples))
    return buf.getvalue()


def same_audio(a, b):
    if len(a) != len(b):
        return False
    if a == b:
        return True
    if a[:44] != b[:44]:
        return False
    n = (len(a) - 44) // 2
    sa = struct.unpack("<%dh" % n, a[44:44 + 2 * n])
    sb = struct.unpack("<%dh" % n, b[44:44 + 2 * n])
    return all(abs(x - y) <= 2 for x, y in zip(sa, sb))


def main():
    check = "--check" in sys.argv
    os.makedirs(OUT, exist_ok=True)
    stale = []
    for name, make in sorted(SOUNDS.items()):
        data = encode(make())
        path = os.path.join(OUT, name + ".wav")
        if check:
            # Within a couple of LSBs: libm's sin() may round differently on another platform.
            if not os.path.exists(path) or not same_audio(open(path, "rb").read(), data):
                stale.append(name)
            continue
        with open(path, "wb") as f:
            f.write(data)
    if check:
        if stale:
            print("stale or missing sounds (run tools/gen_sounds.py): " + ", ".join(stale))
            return 1
        print("sounds are up to date")
        return 0
    print("wrote %d sounds to %s" % (len(SOUNDS), os.path.normpath(OUT)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
