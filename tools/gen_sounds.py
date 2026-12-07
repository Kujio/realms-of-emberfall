#!/usr/bin/env python3
"""Synthesizes the client's placeholder sound effects and the login ambience (Phase 8), since Phase 23
the cast and impact sound of each resist school and a few signature spell impacts, since Phase 24 the
weather loops, and since Phase 28 the login theme, the ambiences of towns, shores, plains and highlands,
snow footsteps and the creature voices the RPG Sound Pack lacks.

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

import numpy as np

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


# --- Phase 28: the login theme, more ambiences, snow footsteps and creature voices ------------------------
# Made with numpy over whole-loop buffers: a noise bed is shaped in the frequency domain, so it repeats
# without a seam; a sound running past a loop's end wraps round to its start; and the theme's hall is a
# circular convolution, so its tail lands at the start too. Randomness still comes from Python's seeded
# `random`, which is the same on every platform.

def rnoise(n, seed):
    rng = random.Random(seed)
    return np.array([rng.random() * 2 - 1 for _ in range(n)])


def shape_band(x, lo, hi):
    """`x` kept between lo and hi Hz (soft fourth-order edges), circularly; lo 0 keeps the lows."""
    n = len(x)
    f = np.fft.rfftfreq(n, 1.0 / RATE)
    g = 1.0 / (1.0 + (f / hi) ** 4)
    if lo > 0:
        g = g / (1.0 + (lo / np.maximum(f, 1e-3)) ** 4)
    return np.fft.irfft(np.fft.rfft(x) * g, n)


def norm(x, level=1.0):
    return x * (level / max(1e-9, float(np.abs(x).max())))


def band(n, lo, hi, seed):
    """n samples of noise between lo and hi Hz that loop without a seam, peaking at 1."""
    return norm(shape_band(rnoise(n, seed), lo, hi))


def fade(n, attack, release):
    """An envelope over n samples rising over `attack` s and falling over the last `release` s."""
    i = np.arange(n) / RATE
    up = np.minimum(1.0, i / attack) if attack > 0 else np.ones(n)
    down = np.minimum(1.0, (n / RATE - i) / release) if release > 0 else np.ones(n)
    return np.clip(np.minimum(up, down), 0.0, 1.0)


def wrap_add(buf, sig, at, gain=1.0):
    """Mixes `sig` into the loop `buf` from `at` seconds; what runs past the end wraps to the start."""
    n = len(buf)
    i = int(round(at * RATE)) % n
    sig = np.asarray(sig, dtype=np.float64) * gain
    while len(sig):
        k = min(len(sig), n - i)
        buf[i:i + k] += sig[:k]
        sig = sig[k:]
        i = 0
    return buf


def cycles(n, count, phase=0.0):
    """A sine making `count` whole cycles over the n samples of a loop."""
    return np.sin(2 * np.pi * count * np.arange(n) / n + phase)


def swells(n, counts, depth):
    """Slow rises and falls over a loop, `counts` whole cycles each; `depth` 0..1."""
    m = sum(cycles(n, c, k * 1.7) for k, c in enumerate(counts)) / len(counts)
    return 1.0 - depth + depth * (0.5 + 0.5 * m)


def glide(f, harmonics=(1.0,), whole=False):
    """A tone following the frequency curve `f` (Hz, one per sample) with the given harmonic amplitudes.
    `whole` nudges the curve so it makes a whole number of cycles: a loop of it has no seam."""
    f = np.asarray(f, dtype=np.float64)
    if whole:
        turns = float(np.sum(f)) / RATE
        f = f * (max(1, round(turns)) / turns)
    ph = 2 * np.pi * np.cumsum(f) / RATE
    return sum(a * np.sin((k + 1) * ph) for k, a in enumerate(harmonics))


def curve(f0, f1, dur, shape=1.0):
    """f0 to f1 Hz over `dur` s, exponentially (`shape` bends the way)."""
    u = np.linspace(0.0, 1.0, max(2, int(dur * RATE))) ** shape
    return f0 * (f1 / f0) ** u


def ring(f, ratios, dur, tau, amps=None):
    """Struck partials at f * ratios, each dying away (the higher ones sooner): bells, anvils."""
    t = np.arange(int(dur * RATE)) / RATE
    out = np.zeros(len(t))
    for k, r in enumerate(ratios):
        a = amps[k] if amps else 1.0 / (k + 1)
        out += a * np.sin(2 * np.pi * f * r * t) * np.exp(-t / (tau / (1 + k * 0.5)))
    return out


def midi(m):
    return 440.0 * 2 ** ((m - 69) / 12.0)


# The login theme: sixteen bars in D minor at 72 beats a minute, played round. Strings hold the chords, a
# harp walks through them in eighths, a low drum marks each change, a bell rings in the first and ninth
# bars, and from the fifth bar a flute sings the tune.

THEME_BEAT = 60.0 / 72.0
THEME_CHORDS = [  # two bars each: the bass, then the strings
    [38, 50, 57, 62, 65],  # D minor
    [34, 46, 53, 58, 62],  # B flat
    [41, 53, 57, 60, 65],  # F
    [36, 48, 55, 60, 64],  # C
    [38, 50, 57, 62, 65],  # D minor
    [43, 50, 55, 58, 62],  # G minor
    [34, 46, 53, 58, 62],  # B flat
    [33, 45, 52, 57, 61],  # A
]
THEME_TUNE = [  # (beat, beats, MIDI note, an octave below where the flute plays it)
    (16, 2, 69), (18, 1, 72), (19, 1, 69), (20, 1.5, 67), (21.5, 0.5, 65), (22, 2, 69),
    (24, 2, 67), (26, 1, 64), (27, 1, 67), (28, 3, 72),
    (32, 2, 74), (34, 1, 72), (35, 1, 69), (36, 1, 65), (37, 1, 67), (38, 2, 69),
    (40, 2, 70), (42, 1, 69), (43, 1, 67), (44, 3, 74),
    (48, 1.5, 74), (49.5, 0.5, 72), (50, 2, 70), (52, 1, 65), (53, 1, 67), (54, 1, 70), (55, 1, 69),
    (56, 1, 64), (57, 1, 69), (58, 2, 73), (60, 3.5, 69),
]
THEME_ARP = ([0, 1, 2, 3, 4, 5, 4, 3], [1, 2, 3, 4, 5, 4, 3, 2])  # the harp's walk through each bar


def strings_note(m, dur):
    """A bowed note: three slightly detuned voices, swelling in and fading out."""
    n = int(dur * RATE)
    t = np.arange(n) / RATE
    f = midi(m)
    x = np.zeros(n)
    for d, det in enumerate((-0.0019, 0.0, 0.0023)):
        for k, a in ((1, 1.0), (2, 0.4), (3, 0.2), (4, 0.1), (5, 0.05)):
            x += a * np.sin(2 * np.pi * f * k * (1 + det) * t + 1.3 * d + 0.7 * k)
    return x * fade(n, 1.6, 2.0) * (0.9 + 0.1 * np.sin(2 * np.pi * 0.23 * t))


def bass_note(m, dur):
    n = int(dur * RATE)
    t = np.arange(n) / RATE
    f = midi(m)
    return (np.sin(2 * np.pi * f * t) + 0.3 * np.sin(4 * np.pi * f * t) + 0.1 * np.sin(6 * np.pi * f * t)) * fade(n, 0.5, 1.5)


def harp_note(m, dur=2.8):
    """A plucked string: partials dying away, the higher ones sooner, slightly stretched, and a soft pluck."""
    n = int(dur * RATE)
    t = np.arange(n) / RATE
    f = midi(m)
    tau = 1.6 * (220.0 / f) ** 0.35
    x = np.zeros(n)
    for k, a in enumerate((1.0, 0.55, 0.3, 0.18, 0.1, 0.05), 1):
        x += a * np.sin(2 * np.pi * f * k * (1 + 0.0003 * k * k) * t) * np.exp(-t / (tau / k ** 0.7))
    m2 = int(0.006 * RATE)
    x[:m2] += np.diff(rnoise(m2 + 1, 500 + m)) * 0.2 * np.linspace(1.0, 0.0, m2)
    return x * fade(n, 0.002, 0.3)


def flute_note(m, dur, seed):
    """A breathy flute: a near-pure tone with vibrato that comes in as the note settles, and its breath."""
    n = int((dur + 0.25) * RATE)
    t = np.arange(n) / RATE
    vib = 1 + 0.0055 * np.sin(2 * np.pi * 5.0 * t) * np.clip((t - 0.3) / 0.4, 0.0, 1.0)
    x = glide(midi(m) * vib, (1.0, 0.18, 0.06)) + 0.05 * band(n, 1200, 5000, seed)
    return x * fade(n, 0.09, 0.3) * (0.85 + 0.15 * np.clip(t / max(dur, 1e-3), 0.0, 1.0))


def theme_drum():
    n = int(1.6 * RATE)
    t = np.arange(n) / RATE
    x = glide(70.0 * (52.0 / 70.0) ** np.clip(t / 0.4, 0.0, 1.0), (1.0, 0.3)) * np.exp(-t / 0.55)
    return x + 0.4 * band(n, 0, 300, 280) * np.exp(-t / 0.05)


def music_login():
    bar = 4 * THEME_BEAT
    n = int(round(16 * bar * RATE))
    strings, low, harp, tune, drums, bells = (np.zeros(n) for _ in range(6))
    rng = random.Random(281)
    for c, chord in enumerate(THEME_CHORDS):
        at = c * 2 * bar
        wrap_add(low, bass_note(chord[0], 2 * bar + 1.5), at)
        for m in chord[1:]:
            wrap_add(strings, strings_note(m, 2 * bar + 2.0), at - 0.4)
        tones = sorted(set(chord[1:] + [m + 12 for m in chord[1:]]))[:6]
        for b in range(2):
            for e, idx in enumerate(THEME_ARP[b]):
                vel = 1.0 if e == 0 else (0.8 if e % 2 == 0 else 0.65)
                wrap_add(harp, harp_note(tones[idx]), at + b * bar + e * THEME_BEAT / 2 + rng.uniform(-0.008, 0.008), vel)
        wrap_add(drums, theme_drum(), at)
    for at in (0.0, 8 * bar):
        wrap_add(bells, ring(midi(86), [1.0, 2.0, 2.4, 3.0, 4.2], 4.0, 2.2), at)
    for k, (beat, beats, m) in enumerate(THEME_TUNE):
        wrap_add(tune, flute_note(m + 12, beats * THEME_BEAT * 0.95, 290 + k), beat * THEME_BEAT)
    mix = (norm(strings) * 0.30 + norm(low) * 0.22 + norm(harp) * 0.42 + norm(tune) * 0.30 + norm(drums) * 0.25
           + norm(bells) * 0.12)
    # The hall: a decaying burst of noise, convolved round the loop.
    ir_n = int(2.8 * RATE)
    ir = shape_band(rnoise(ir_n, 289), 0, 4000) * np.exp(-np.arange(ir_n) / RATE / 0.6)
    ir[:int(0.012 * RATE)] = 0.0
    irp = np.zeros(n)
    irp[:ir_n] = ir
    wet = np.fft.irfft(np.fft.rfft(mix) * np.fft.rfft(irp), n)
    wet *= math.sqrt(float(np.mean(mix ** 2)) / max(1e-12, float(np.mean(wet ** 2))))
    return norm(mix + 0.45 * wet, 0.6)


# Ambiences: 24-second loops.

AMB_N = int(24.0 * RATE)


def murmur(n, seed):
    """A crowd talking at a distance: speech-band noise whose loudness comes and goes like syllables, in
    phrases with pauses."""
    out = np.zeros(n)
    for v in range(4):
        voice = band(n, 250 + 60 * v, 1100 + 150 * v, seed + v)
        syllables = np.abs(band(n, 2.0, 7.0, seed + 10 + v))
        phrases = np.clip(band(n, 0.1, 0.5, seed + 20 + v) * 1.5 + 0.3, 0.0, 1.0)
        out += voice * syllables * phrases
    return norm(out)


def chirp(f0, f1, dur, harmonics=(1.0, 0.15)):
    x = glide(curve(f0, f1, dur), harmonics)
    return x * fade(len(x), min(0.01, dur / 4), dur / 2)


def amb_town():
    """A town by day: people talking, a smith at the anvil, the temple bell, hooves on cobbles, sparrows."""
    n = AMB_N
    out = murmur(n, 301) * 0.5 + band(n, 40, 220, 302) * 0.25 * swells(n, [2, 3], 0.4)
    rng = random.Random(303)
    for at in (1.5, 6.2, 10.8, 15.1, 19.7):
        for k in range(rng.choice((2, 3, 3))):
            hit = ring(rng.uniform(1050, 1150), [1.0, 2.76, 5.4, 8.93], 0.9, 0.35, [1.0, 0.5, 0.25, 0.1])
            wrap_add(out, hit, at + k * 0.42 + rng.uniform(-0.02, 0.02), 0.2 * rng.uniform(0.7, 1.0))
    wrap_add(out, ring(196.0, [0.5, 1.0, 1.19, 1.5, 2.0, 2.52, 3.0], 6.0, 2.5, [0.6, 1.0, 0.5, 0.4, 0.35, 0.2, 0.15]), 8.0, 0.22)
    for k in range(16):  # a horse walking past
        m = int(0.05 * RATE)
        tap = band(m, 500, 2500, 310 + k) * np.exp(-np.arange(m) / RATE / 0.012)
        wrap_add(out, tap, 12.5 + (k // 2) * 0.55 + (k % 2) * 0.12, 0.16 * math.sin(math.pi * (k + 0.5) / 16))
    for at in (0.7, 4.4, 9.6, 12.2, 17.5, 21.9):
        for j in range(rng.randint(2, 4)):
            f0 = rng.uniform(3200, 4200)
            wrap_add(out, chirp(f0, f0 * rng.uniform(0.75, 1.25), 0.06), at + j * 0.11, 0.07)
    return norm(out, 0.32)


def waves(n, seed, count):
    """`count` waves a loop: each builds up, breaks, and washes back down the shingle."""
    low, high = band(n, 60, 450, seed), band(n, 700, 7000, seed + 1)
    el, eh = np.zeros(n), np.zeros(n)
    rng = random.Random(seed + 2)
    period = n / RATE / count
    m = int(period * 1.3 * RATE)
    t = np.arange(m) / RATE
    build = 2.2
    for k in range(count):
        size = rng.uniform(0.75, 1.0)
        e_low = np.where(t < build, (t / build) ** 2, np.exp(-(t - build) / 1.4))
        e_high = np.where(t < build, 0.15 * (t / build) ** 3, 0.9 * np.exp(-(t - build) / 1.0) + 0.1 * np.exp(-(t - build) / 3.0))
        at = k * period + rng.uniform(-0.5, 0.5)
        wrap_add(el, e_low, at, size)
        wrap_add(eh, e_high, at, size)
    return low * el * 0.8 + high * eh * 0.55


def gull(seed):
    """A gull's cry: two to four falling, rasping calls."""
    rng = random.Random(seed)
    buf = np.zeros(int(1.5 * RATE))
    for k in range(rng.randint(2, 4)):
        d = rng.uniform(0.22, 0.32)
        f = curve(rng.uniform(1500, 1700), rng.uniform(1100, 1250), d, 0.6)
        x = glide(f, (1.0, 0.6, 0.35, 0.15)) * (0.75 + 0.25 * np.sin(2 * np.pi * 38 * np.arange(len(f)) / RATE))
        i = int(k * 0.34 * RATE)
        buf[i:i + len(x)] += x * fade(len(x), 0.03, 0.12)
    return norm(buf)


def crickets(n, seed):
    out = np.zeros(n)
    rng = random.Random(seed)
    m = int(0.014 * RATE)
    for f, every in ((4300.0, 0.9), (4700.0, 1.3), (3900.0, 1.7)):
        pulse = np.sin(2 * np.pi * f * np.arange(m) / RATE) * fade(m, 0.003, 0.006)
        t = rng.uniform(0.0, every)
        while t < n / RATE:
            for k in range(3):
                wrap_add(out, pulse, t + k * 0.03, rng.uniform(0.5, 1.0))
            t += every * rng.uniform(0.85, 1.15)
    return norm(out)


def amb_shore():
    """A shore by day: waves breaking, a breeze, gulls."""
    n = AMB_N
    out = waves(n, 320, 4) + band(n, 150, 900, 323) * 0.08 * swells(n, [2, 5], 0.6)
    for at, seed in ((3.1, 324), (11.4, 325), (18.0, 326)):
        wrap_add(out, gull(seed), at, 0.1)
    return norm(out, 0.34)


def amb_shore_night():
    """A shore at night: the waves, and crickets in the dunes."""
    n = AMB_N
    return norm(waves(n, 330, 4) * 0.8 + crickets(n, 331) * 0.1, 0.3)


def amb_plains():
    """Open grassland: wind through the grass, a lark high overhead, grasshoppers."""
    n = AMB_N
    out = band(n, 400, 4500, 340) * swells(n, [3, 5, 8], 0.7) * 0.35 + band(n, 70, 350, 341) * swells(n, [2, 3], 0.6) * 0.4
    rng = random.Random(342)
    for at, length in ((2.0, 3.5), (13.0, 4.0)):
        t = 0.0
        while t < length:
            d = rng.uniform(0.035, 0.08)
            f0 = rng.uniform(2600, 5200)
            wrap_add(out, chirp(f0, f0 * rng.uniform(0.7, 1.4), d), at + t, 0.06 * rng.uniform(0.6, 1.0))
            t += d + rng.uniform(0.0, 0.05)
    for at in (6.5, 10.0, 19.0):
        m = int(rng.uniform(1.2, 2.0) * RATE)
        chirr = band(m, 5000, 9000, int(at * 10)) * (0.5 + 0.5 * np.sign(np.sin(2 * np.pi * 22 * np.arange(m) / RATE)))
        wrap_add(out, chirr * fade(m, 0.1, 0.3), at, 0.05)
    return norm(out, 0.3)


def hawk():
    """A hawk's scream: a long falling cry with a quaver."""
    f = curve(2900, 2100, 0.9, 0.7)
    t = np.arange(len(f)) / RATE
    x = glide(f * (1 + 0.02 * np.sin(2 * np.pi * 18 * t)), (1.0, 0.3, 0.1))
    return norm(x * fade(len(x), 0.05, 0.4))


def amb_highland():
    """High, bare ground: gusting wind with a whistle in it, and a hawk far off."""
    n = AMB_N
    gust = swells(n, [2, 3, 7], 0.85)
    out = band(n, 90, 800, 350) * gust * 0.6 + band(n, 600, 2400, 351) * gust ** 2 * 0.15
    out += glide(640 + 60 * cycles(n, 3), whole=True) * gust ** 3 * 0.05
    for at in (5.0, 16.5):
        wrap_add(out, hawk(), at, 0.08)
    return norm(out, 0.3)


def step_snow(seed):
    """A boot in snow: a quick crunch of tiny cracks over a soft thump."""
    rng = random.Random(seed)
    n = int(0.3 * RATE)
    out = np.zeros(n)
    m = int(0.004 * RATE)
    grain_env = np.exp(-np.arange(m) / RATE / 0.0012)
    for _ in range(rng.randint(34, 46)):
        i = int(rng.triangular(0.0, 0.2, 0.06) * RATE)
        out[i:i + m] += np.diff(rnoise(m + 1, rng.randrange(1 << 30))) * grain_env * rng.uniform(0.2, 1.0)
    m = int(0.12 * RATE)
    out[:m] += band(m, 0, 500, seed + 1) * np.exp(-np.arange(m) / RATE / 0.035) * 0.5
    return norm(out * fade(n, 0.002, 0.08), 0.55)


# Creature voices the RPG Sound Pack has nothing for (its beasts, giants, ogres, shades, slimes and beetles
# are used as they are: ASSETS.md).

def growl(f0, dur, seed, formant=(180, 1300), rough=32.0, breath=0.35):
    """A throaty growl: a buzz with a ragged pitch, its loudness fluttering, through an open mouth."""
    n = int(dur * RATE)
    t = np.arange(n) / RATE
    f = f0 * (1 + 0.15 * np.sin(np.pi * t / dur)) * (1 + 0.08 * band(n, 0, 8, seed))
    saw = 2 * ((np.cumsum(f) / RATE) % 1.0) - 1
    flutter = 0.55 + 0.45 * np.abs(np.sin(np.pi * rough * t + 3 * band(n, 0, 20, seed + 1)))
    x = shape_band(saw * flutter + breath * rnoise(n, seed + 2), *formant)
    return norm(x * fade(n, 0.06, dur * 0.35))


def yelp(seed):
    """A hurt dog's yelp falling into a whine."""
    rng = random.Random(seed)
    a = curve(rng.uniform(900, 1000), 520, 0.45, 0.6)
    b = curve(640, 430, 0.4)
    out = []
    for f in (a, b):
        t = np.arange(len(f)) / RATE
        out.append(glide(f * (1 + 0.03 * np.sin(2 * np.pi * 9 * t)), (1.0, 0.5, 0.25, 0.12)) * fade(len(f), 0.02, 0.15))
    return norm(np.concatenate([out[0], np.zeros(int(0.05 * RATE)), out[1] * 0.6]), 0.8)


def squeak(seed):
    rng = random.Random(seed)
    parts = []
    for _ in range(rng.randint(2, 3)):
        f0 = rng.uniform(2600, 3400)
        parts += [chirp(f0, f0 * rng.uniform(1.1, 1.35), rng.uniform(0.05, 0.09), (1.0, 0.3)), np.zeros(int(rng.uniform(0.03, 0.07) * RATE))]
    return norm(np.concatenate(parts), 0.7)


def caw(seed, calls=2, length=0.24, fall=0.9):
    """A crow's caw: a harsh, nasal buzz."""
    rng = random.Random(seed)
    parts = []
    for _ in range(calls):
        f = curve(rng.uniform(460, 520), rng.uniform(460, 520) * fall, length)
        n = len(f)
        saw = 2 * ((np.cumsum(f) / RATE) % 1.0) - 1
        x = shape_band(saw * (0.6 + 0.4 * np.sin(2 * np.pi * 62 * np.arange(n) / RATE)), 700, 2600)
        parts += [norm(x) * fade(n, 0.02, length * 0.4), np.zeros(int(0.12 * RATE))]
    return norm(np.concatenate(parts), 0.75)


def hiss(seed, dur=0.8):
    n = int(dur * RATE)
    x = band(n, 2500, 9000, seed) * (0.8 + 0.2 * np.sin(2 * np.pi * 7 * np.arange(n) / RATE))
    return norm(x * fade(n, 0.06, dur * 0.5), 0.6)


def rattle(seed, dur=0.6):
    """Bones knocking together: a burst of dry clicks."""
    rng = random.Random(seed)
    out = np.zeros(int(dur * RATE))
    for _ in range(rng.randint(26, 34)):
        f = rng.uniform(1400, 2600)
        click = ring(f, [1.0, 1.6, 2.3], 0.03, 0.006)
        i = int(rng.triangular(0.0, dur - 0.04, 0.15) * RATE)
        out[i:i + len(click)] += click * rng.uniform(0.3, 1.0)
    return norm(out, 0.7)


def grind(seed, dur=1.0):
    """Stone grinding on stone: a low rumble with grit in it."""
    rng = random.Random(seed)
    n = int(dur * RATE)
    t = np.arange(n) / RATE
    x = band(n, 50, 500, seed) * (0.7 + 0.3 * np.sin(2 * np.pi * 9 * t)) + 0.5 * np.sin(2 * np.pi * 46 * t)
    for _ in range(rng.randint(18, 26)):
        g = band(int(0.01 * RATE), 1500, 5000, rng.randrange(1 << 30)) * np.exp(-np.arange(int(0.01 * RATE)) / RATE / 0.003)
        i = int(rng.uniform(0.05, dur - 0.05) * RATE)
        x[i:i + len(g)] += g * rng.uniform(0.2, 0.6)
    return norm(x * fade(n, 0.15, 0.4), 0.75)


def roar(seed, dur=1.4):
    """A drake's roar: a deep growl with a scream over it."""
    n = int(dur * RATE)
    t = np.arange(n) / RATE
    low = growl(58.0, dur, seed, formant=(120, 900), rough=24.0, breath=0.6)
    scream = band(n, 700, 2600, seed + 5) * (0.6 + 0.4 * np.abs(np.sin(np.pi * 30 * t))) * np.sin(np.pi * np.clip(t / dur, 0, 1)) ** 2
    return norm(low + 0.35 * scream, 0.8)


def whoosh(seed, dur=0.9):
    """Flames flaring up: a roar of air with crackle."""
    rng = random.Random(seed)
    n = int(dur * RATE)
    t = np.arange(n) / RATE
    x = band(n, 150, 2500, seed) * np.minimum(1.0, t / 0.15) * np.exp(-np.maximum(0.0, t - 0.15) / 0.3)
    for _ in range(rng.randint(10, 16)):
        m = int(0.01 * RATE)
        pop = band(m, 2500, 8000, rng.randrange(1 << 30)) * np.exp(-np.arange(m) / RATE / 0.002)
        i = int(rng.uniform(0.05, dur - 0.05) * RATE)
        x[i:i + m] += pop * rng.uniform(0.3, 0.8)
    return norm(x * fade(n, 0.01, 0.2), 0.75)


def creak(seed, dur=0.9):
    """Old wood straining: knocks that quicken and slow, ringing in the timber."""
    rng = random.Random(seed)
    out = np.zeros(int(dur * RATE))
    f = rng.uniform(650, 800)
    t = 0.0
    while t < dur - 0.03:
        rate = 25 + 45 * math.sin(math.pi * t / dur)
        knock = ring(f, [1.0, 1.62, 2.4], 0.03, 0.012)
        i = int(t * RATE)
        out[i:i + len(knock)] += knock * (0.5 + 0.5 * math.sin(math.pi * t / dur))
        t += 1.0 / rate
    return norm(out * fade(len(out), 0.05, 0.2), 0.7)


def chitter(seed, dur=0.5):
    """An insect's chitter: a fast, dry clicking."""
    rng = random.Random(seed)
    out = np.zeros(int(dur * RATE))
    t = 0.0
    while t < dur - 0.02:
        click = ring(rng.uniform(3000, 4500), [1.0, 1.4], 0.01, 0.002)
        i = int(t * RATE)
        out[i:i + len(click)] += click * rng.uniform(0.4, 1.0)
        t += rng.uniform(0.018, 0.035)
    return norm(out * fade(len(out), 0.02, 0.1), 0.7)


def as_voice(x):
    """A creature voice at the loudness of the RPG Sound Pack's (about -19 dB RMS), never clipping."""
    rms = math.sqrt(float(np.mean(np.asarray(x) ** 2)))
    return np.asarray(x) * min(10 ** (-19.0 / 20) / max(1e-9, rms), 0.95 / max(1e-9, float(np.abs(x).max())))


GENERATED_VOICES = {
    "wolf_growl1": lambda: growl(95.0, 0.9, 430), "wolf_growl2": lambda: growl(110.0, 0.7, 435),
    "wolf_yelp1": lambda: yelp(440), "wolf_yelp2": lambda: yelp(445),
    "rat1": lambda: squeak(450), "rat2": lambda: squeak(451), "rat3": lambda: squeak(452),
    "caw1": lambda: caw(460), "caw2": lambda: caw(461, calls=3, length=0.18), "bird_cry": lambda: caw(462, calls=1, length=0.6, fall=0.55),
    "hiss1": lambda: hiss(470), "hiss2": lambda: hiss(471, 1.1),
    "bones1": lambda: rattle(480), "bones2": lambda: rattle(481, 0.8),
    "stone1": lambda: grind(490), "stone2": lambda: grind(491, 1.3),
    "dragon1": lambda: roar(500), "dragon2": lambda: roar(505, 1.8),
    "fire1": lambda: whoosh(510), "fire2": lambda: whoosh(511, 1.2),
    "wood1": lambda: creak(520), "wood2": lambda: creak(521, 1.2),
    "chitter1": lambda: chitter(530), "chitter2": lambda: chitter(531, 0.7),
}

SOUNDS.update({"voices/" + k: (lambda make=make: as_voice(make())) for k, make in GENERATED_VOICES.items()})
SOUNDS.update({
    "music_login": music_login,
    "amb_town": amb_town, "amb_shore": amb_shore, "amb_shore_night": amb_shore_night, "amb_plains": amb_plains,
    "amb_highland": amb_highland,
    "step_snow1": lambda: step_snow(400), "step_snow2": lambda: step_snow(410), "step_snow3": lambda: step_snow(420),
})


def encode(samples):
    buf = io.BytesIO()
    with wave.open(buf, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        # Truncated toward zero, as int() does.
        w.writeframes((np.clip(np.asarray(samples, dtype=np.float64), -1.0, 1.0) * 32767).astype("<i2").tobytes())
    return buf.getvalue()


def same_audio(a, b):
    if len(a) != len(b):
        return False
    if a == b:
        return True
    if a[:44] != b[:44]:
        return False
    n = (len(a) - 44) // 2
    sa = np.frombuffer(a[44:44 + 2 * n], dtype="<i2").astype(np.int32)
    sb = np.frombuffer(b[44:44 + 2 * n], dtype="<i2").astype(np.int32)
    return bool(np.all(np.abs(sa - sb) <= 2))


def main():
    check = "--check" in sys.argv
    os.makedirs(OUT, exist_ok=True)
    stale = []
    for name, make in sorted(SOUNDS.items()):
        data = encode(make())
        path = os.path.join(OUT, *name.split("/")) + ".wav"
        if check:
            # Within a couple of LSBs: libm's sin() may round differently on another platform.
            if not os.path.exists(path) or not same_audio(open(path, "rb").read(), data):
                stale.append(name)
            continue
        os.makedirs(os.path.dirname(path), exist_ok=True)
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
