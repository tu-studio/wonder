# Writing a configuration

A twonder instance reads two XML files:

| File | Flag | Describes |
| --- | --- | --- |
| `twonder_config.xml` | `-c` / `--configfile` | rendering parameters of the room |
| `twonder_speakerarray.xml` | `-s` / `--speakerfile` | position and orientation of every loudspeaker this instance renders |

Both are checked against the DTDs in `dtd/` at startup (folder set with
`-d` / `--dtddir`). A file that does not match its DTD is rejected and twonder
exits. You can run the same check yourself:

```bash
xmllint --noout --dtdvalid dtd/twonder_speakerarray.dtd twonder_speakerarray.xml
```

A third piece of geometry, the **render polygon**, is *not* part of these files.
The controller sends it over OSC, see [below](#the-render-polygon).

## Coordinates

- All coordinates and distances are in **metres**.
- twonder has no built-in notion of "front" or of a listener position. Use the
  same coordinate system as your controller. A common choice is the origin in
  the middle of the room, x to the right, y to the front.
- **Height:** a 2D position message (`/WONDER/source/position`) always places
  the source at **z = 2.0**. Put your speakers at z = 2.0 as well, unless you
  only use `/WONDER/source/position3D`. Otherwise every distance contains a
  hidden vertical offset, and sources come out too quiet, or are not rendered
  at all.

## twonder_config.xml

```xml
<?xml version="1.0"?>
<!DOCTYPE twonder_config SYSTEM "twonder_config.dtd">

<twonder_config>
    <focus limit="3.0" margin="0.5" />
    <speakers distance="0.25" reference="4.0" />
</twonder_config>
```

| Attribute | Meaning |
| --- | --- |
| `focus limit` | Maximum distance between a *focused* source and a speaker for that speaker to play it. A focused source is one inside the render polygon, i.e. in the listening area. |
| `focus margin` | Within the last `margin` metres before `limit`, the speaker's contribution fades out (Hann window). Use it to avoid clicks when a focused source moves away from a speaker. |
| `speakers distance` | Distance between neighbouring speakers. Only used to size a small transition zone (1.5 × distance) around each speaker, which makes sources pass smoothly *through* the array. |
| `speakers reference` | Reference distance for the amplitude calculation, in metres. |

Rules that are not enforced by twonder, but must hold:

- **`reference` must be larger than `focus limit`.** A focused source at
  distance d from a speaker gets the gain `sqrt(reference / (reference − d))`.
  For d ≥ `reference` this is infinite or `NaN`, and `NaN` ends up on the
  audio output.
- **`focus limit` should not exceed the pre-delay** (`--negdelay`, default
  20 m). Focused sources are rendered with negative delays taken from this
  pre-delay; beyond it the delay is clamped and the wave front is wrong.
- If sources in the middle of your listening area should be audible as focused
  sources, `focus limit` must be larger than the distance from there to the
  nearest speakers. Check the distance to the farthest speaker too, if every
  speaker should contribute.

## twonder_speakerarray.xml

The speakers are described as straight **segments**, each holding a number of
equally spaced speakers:

```xml
<?xml version="1.0"?>
<!DOCTYPE speakerarray SYSTEM "twonder_speakerarray.dtd">

<speakerarray>
    <segment id="1" numspeak="16" winwidth="0"
             startx="-1.875" starty="2.0" startz="2.0"
             endx="1.875"    endy="2.0"   endz="2.0"
             normalx="0.0" normaly="-1.0" normalz="0.0" />
    <!-- more segments -->
</speakerarray>
```

| Attribute | Meaning |
| --- | --- |
| `startx/y/z` | Position of the **first** speaker of the segment. |
| `endx/y/z` | Position of the **last** speaker. Start and end are both speaker positions; the `numspeak` speakers are spread evenly between them, so the spacing is `length / (numspeak − 1)`. With `numspeak="1"` the single speaker sits at the start. |
| `numspeak` | Number of speakers in the segment. |
| `normalx/y/z` | Direction the speakers face, i.e. **into the listening area**. Must be a **unit vector** (length 1); twonder does not normalise it, and a wrong length scales the gains. |
| `id`, `winwidth` | Required by the DTD, ignored by twonder. |

### Output port numbering

Speakers become JACK output ports in file order: the first segment's start
speaker is `speaker1`, then along that segment to its end, then the next
segment. For the example below, `speaker1…16` is the front row from left to
right, `speaker17…32` the right side from front to back, and so on.

### Splitting a system over several instances

Each twonder renders exactly one speaker array file. A system with more
speakers than one machine or sound card can handle is split into several files,
each rendered by its own twonder (`speaker1` of every instance is the first
speaker of *its* file). All instances receive the same source positions and the
same render polygon from the controller; nothing else needs to be shared.

A speaker array file may also contain no segments at all (an empty
`<speakerarray></speakerarray>`). twonder then starts normally with its input
ports but without any speaker outputs. Use this as a placeholder to keep the
numbering of the files (and so the JACK names and OSC ports of the following
instances) stable when one output of a machine is not in use.

## Complete example: 4 × 4 m square, 64 speakers

A square room with 16 speakers on each wall, 0.25 m apart, all at z = 2.0 and
facing the centre. The corners stay free so that the speakers of neighbouring
walls do not overlap.

```text
                 y
                 ▲   front: speaker1..16  (y = +2.0, facing -y)
         ┌───────┼───────┐
         │       │       │  right: speaker17..32
 left:   │       │       │  (x = +2.0, facing -x)
 49..64  │───────┼───────│──▶ x
         │       │       │
         │       │       │
         └───────────────┘
            back: speaker33..48  (y = -2.0, facing +y)
```

`twonder_speakerarray.xml`:

```xml
<?xml version="1.0"?>
<!DOCTYPE speakerarray SYSTEM "twonder_speakerarray.dtd">

<speakerarray>
    <!-- front, left to right -->
    <segment id="1" numspeak="16" winwidth="0" startx="-1.875" starty="2.0" startz="2.0" endx="1.875" endy="2.0" endz="2.0" normalx="0.0" normaly="-1.0" normalz="0.0" />
    <!-- right, front to back -->
    <segment id="2" numspeak="16" winwidth="0" startx="2.0" starty="1.875" startz="2.0" endx="2.0" endy="-1.875" endz="2.0" normalx="-1.0" normaly="0.0" normalz="0.0" />
    <!-- back, right to left -->
    <segment id="3" numspeak="16" winwidth="0" startx="1.875" starty="-2.0" startz="2.0" endx="-1.875" endy="-2.0" endz="2.0" normalx="0.0" normaly="1.0" normalz="0.0" />
    <!-- left, back to front -->
    <segment id="4" numspeak="16" winwidth="0" startx="-2.0" starty="-1.875" startz="2.0" endx="-2.0" endy="1.875" endz="2.0" normalx="1.0" normaly="0.0" normalz="0.0" />
</speakerarray>
```

`twonder_config.xml`: the centre is 2.0 m from the nearest and about 2.74 m
from the farthest speaker, so a focus limit of 3.0 m lets every speaker
contribute to a source in the middle; `reference` is above the limit.

```xml
<?xml version="1.0"?>
<!DOCTYPE twonder_config SYSTEM "twonder_config.dtd">

<twonder_config>
    <focus limit="3.0" margin="0.5" />
    <speakers distance="0.25" reference="4.0" />
</twonder_config>
```

Render polygon to send from the controller (the square formed by the walls):

```bash
oscsend localhost 58200 /WONDER/global/renderpolygon siffffffffffff \
    square 4  -2 -2 0   2 -2 0   2 2 0   -2 2 0
```

## The render polygon

The render polygon is the outline of the listening area, sent by the controller
with `/WONDER/global/renderpolygon` (see [OSC reference](osc.md)). twonder uses
it for one thing: a source **inside** the polygon is a *focused* source (a
virtual source in front of the speakers, inside the room); a source outside is
rendered as a normal source behind the speakers. Only x and y of the corners
are used.

Make it follow the lines of your speakers. If the speakers do not enclose the
room completely, it matters where you close the polygon across the gaps. See
[Rendering behaviour](rendering.md) for what happens on either side of its
edges.

If no polygon has been received, twonder prints a warning and treats every
source as non-focused.

## Checklist

- [ ] Coordinates in metres; speakers at z = 2.0 (unless you only use `position3D`)
- [ ] Every `normal` is a unit vector pointing into the listening area
- [ ] `start`/`end` are the first and last speaker positions, not segment edges
- [ ] `reference` > `focus limit`
- [ ] `focus limit` ≤ `--negdelay` (default 20 m)
- [ ] Both files pass `xmllint --dtdvalid`
- [ ] The controller sends a render polygon matching the speaker layout
