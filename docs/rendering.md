# Rendering behaviour

This page explains which speakers play a point source, and how loud. It
describes what the code in `src/twonder/source.cpp` does, so you can predict
the result of a configuration and source position.

For every block of audio, twonder computes a delay and a gain for each
combination of source and speaker. Two things decide whether a speaker plays a
source at all:

1. Is the source **behind** the speaker or **in front** of it? This is decided
   by the speaker's normal: in front means on the side the speaker faces.
2. Is the source **focused**, i.e. inside the [render polygon](#the-render-polygon)?

## The cases

| Source position relative to a speaker | Speaker plays the source… |
| --- | --- |
| **Behind** the speaker | always, as a normal point source, at any distance |
| **In front**, source *inside* the polygon (focused) | only if the distance is ≤ `focus limit`, fading out over the last `focus margin` metres |
| **In front**, source *outside* the polygon | **not at all**, except within 1.5 × `speakers distance` of the speaker |
| Within 1.5 × `speakers distance` of the speaker | always, with a gain that blends between the behind and in-front cases |

The last row makes a source pass smoothly *through* a line of speakers.

### Normal (non-focused) sources

A source behind a speaker line is reproduced by all speakers of that line it is
behind. The gain of each speaker is

```text
sqrt(reference / (reference + d)) · cos φ / sqrt(d)
```

with d the speaker–source distance and φ the angle between the speaker normal
and the direction to the source. Speakers looking past the source get less
signal. The delay is d / speed of sound, plus the pre-delay.

### Focused sources

A source inside the polygon is a virtual source in the room, in front of the
speakers. The speakers emit a wave front that converges on the source position
and diverges from there. This needs negative delays, which are taken from the
pre-delay (`--negdelay`).

The gain becomes

```text
sqrt(reference / (reference − d)) · cos φ / sqrt(d)
```

which grows as d approaches `reference` and is undefined beyond it; hence the
rule `reference` > `focus limit`.

**All** speakers within `focus limit` that face the source contribute, on
every side of the room, not only the ones the sound is meant to come from.

## The render polygon

The polygon is sent by the controller, not read from a file (see
[OSC reference](osc.md#global)). twonder only uses its x-y outline, with a
standard point-in-polygon test.

Where to draw it matters most where the speakers do not enclose the room:

- Along a speaker line, put the edge **on the line** (or slightly behind it).
  A source crossing the line then switches between "behind" and "focused"
  exactly where the speakers are, and the transition zone smooths it.
- Across a **gap** without speakers, the edge decides what happens to a source
  leaving the room there. A source just outside the polygon in such a gap is in
  front of the speakers on the other walls but not focused, so per the table
  above **no speaker plays it**. It cuts out at the polygon edge; there is no
  fade. Only speakers whose transition zone it is still in (the ends of a
  speaker line next to the gap) keep playing.

### Example: two facing rows

Two parallel rows of speakers at y = +2 and y = −2, from x = −1.5 to +1.5,
facing each other, nothing at the sides; polygon is the rectangle
x ∈ [−1.6, 1.6], y ∈ [−2, 2].

| Source at | What plays |
| --- | --- |
| y > 2 (behind the front row) | front row, as a normal source; back row silent |
| y < −2 (behind the back row) | back row; front row silent |
| inside the rectangle | both rows, as a focused source, every speaker within `focus limit` |
| \|x\| > 1.6, −2 < y < 2 (side gaps) | nothing, except near the outermost speakers |

## Delays and latency

Every output is delayed by the pre-delay `--negdelay / speed of sound`
(default 20 m / 340 m/s ≈ 59 ms) on top of JACK's own latency. Focused
sources subtract from it. A focused source farther than `--negdelay` from a
speaker would need more negative delay than is available; the delay is clamped
and the wave front is wrong. Keep `--negdelay` ≥ `focus limit`, but not much
larger if latency matters.

## Moving sources

Positions are interpolated over the duration given in the position message.
With the Doppler effect on (the default), the delay changes continuously
during the movement, which shifts the pitch like a real moving source. With it
off, twonder crossfades from the old to the new delay instead.
