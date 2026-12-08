# OSC reference

twonder speaks the cwonder protocol over UDP. All addresses start with
`/WONDER`. Type tags: `i` = int32, `f` = float32, `s` = string.

## Startup handshake

1. twonder sends `/WONDER/stream/render/connect s:<name>` to the controller
   (`--cwonderhost` / `--cwonderport`), repeating it every few seconds.
2. The controller answers with the setup, at least:
    - `/WONDER/global/renderpolygon …` (the listening area), then
    - `/WONDER/global/maxNoSources i:<n>`.
3. On `maxNoSources` twonder creates `n` sources, registers its JACK ports and
   starts rendering. Further `maxNoSources` messages are ignored until twonder
   is restarted.

Send the polygon **before** `maxNoSources`, or send it again afterwards;
otherwise twonder starts without one and warns about it.

## Messages twonder receives

### Sources

Source ids run from `0` to `maxNoSources − 1`. Source *k* takes its audio from
the JACK port `input<k+1>`.

| Address | Arguments | Description |
| --- | --- | --- |
| `/WONDER/source/activate` | `i` id | Make the source audible and responsive. |
| `/WONDER/source/deactivate` | `i` id | Mute the source, move it to (0, 0, 0) and switch Doppler back on. |
| `/WONDER/source/position` | `i` id, `f` x, `f` y | Move to (x, y, **2.0**). |
| | `i f f f` … duration | Glide there over *duration* seconds. |
| | `i f f f f` … duration, timestamp | |
| `/WONDER/source/position3D` | `i` id, `f` x, `f` y, `f` z | Move to (x, y, z). |
| | `i f f f f` … duration | |
| | `i f f f f f` … duration, timestamp | |
| `/WONDER/source/type` | `i` id, `i` type | `1` = point source (default), `0` = plane wave. |
| | `i i f` … timestamp | |
| `/WONDER/source/angle` | `i` id, `f` degrees | Direction of a plane wave. |
| | `i f f` … duration | |
| | `i f f f` … duration, timestamp | |
| `/WONDER/source/dopplerEffect` | `i` id, `i` on | `1` (default): moving sources are pitch-shifted like real moving sources. `0`: position changes crossfade instead. |
| | `i i f` … timestamp | |

Notes:

- **Inactive sources ignore everything** except `activate`: position, type,
  angle and Doppler messages sent before `activate` are dropped, not stored.
- **2D positions are at z = 2.0.** Place your speakers at that height, see
  [Writing a configuration](configuration.md#coordinates).
- **Default position** of every source is (0, 1, 2) at startup and
  (0, 0, 0) after a `deactivate`, until the next position message.
- **Plane waves**: the angle is measured in the x-y plane, counter-clockwise
  from the +x axis, and gives the direction the wave travels: 0° travels
  towards +x, 90° towards +y. Only speakers facing roughly that way play it.
  For a plane wave a position message takes effect immediately; there is no
  glide.
- **Duration** is in seconds; `0` or omitted means an immediate jump.
- **Timestamps: use `0` or leave them out.** Commands are scheduled by
  timestamp, but twonder has no running clock to compare against: a command
  with a timestamp of 10 samples or more (about 0.2 ms) is never executed.
  This is a known issue.

### Global

| Address | Arguments | Description |
| --- | --- | --- |
| `/WONDER/global/maxNoSources` | `i` n | Number of sources (input ports). Accepted once per run. |
| `/WONDER/global/renderpolygon` | `s` name, `i` n, then n × (`f` x, `f` y, `f` z) | Outline of the listening area in metres. The name is ignored, z is ignored. Can be re-sent at any time. |

Example, a 4 × 4 m square:

```bash
oscsend localhost 58200 /WONDER/global/renderpolygon siffffffffffff \
    room 4  -2 -2 0   2 -2 0   2 2 0   -2 2 0
```

### Maintenance

| Address | Arguments | Description |
| --- | --- | --- |
| `/WONDER/stream/render/ping` | `i` count | twonder answers `/WONDER/stream/render/pong i:count` to the controller. |
| `/WONDER/reply` | `s` address, `i` state, `s` message | Status reply from the controller; only printed with `--verbose`. |

Any other address is ignored (printed with `--verbose`).

## Messages twonder sends

All are sent to the controller address (`--cwonderhost` / `--cwonderport`).

| Address | Arguments | When |
| --- | --- | --- |
| `/WONDER/stream/render/connect` | `s` name (`--name`) | Repeatedly at startup until `maxNoSources` arrives. |
| `/WONDER/stream/render/pong` | `i` count | In reply to every ping. |

## Multicast

With `--multicastgroup` (or `MULTICAST_GROUP`) twonder additionally joins that
group on `--multicastport` and accepts exactly the same messages there. This
lets one controller update many twonder instances with a single packet.
