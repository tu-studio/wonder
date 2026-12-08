# Command line

```text
twonder [options]
```

twonder takes no positional arguments. Every setting has a built-in default;
some can also be set through environment variables. **Command-line flags
override environment variables**, which override the defaults.

## Files

| Flag | Default | Description |
| --- | --- | --- |
| `-c`, `--configfile <file>` | `<config dir>/twonder_config.xml` | Rendering parameters, see [Writing a configuration](configuration.md). |
| `-s`, `--speakerfile <file>` | `<config dir>/twonder_speakerarray.xml` | Speaker positions. |
| `-d`, `--dtddir <dir>` | `<data dir>/dtd` | Folder containing `twonder_config.dtd` and `twonder_speakerarray.dtd`. Use the repository's `dtd/` folder when running from the build directory. |

`<config dir>` and `<data dir>` are fixed at build time from the install
prefix (`/usr/local/etc/wonder` and `/usr/local/share/wonder` by default, see
[Installation](installation.md#cmake-options)). `twonder --help` shows the
DTD default of your build.

## Network (OSC)

| Flag | Env variable | Default | Description |
| --- | --- | --- | --- |
| `-o`, `--listeningport <port>` | `LISTEN_PORT` | random free port | UDP port twonder receives OSC on. Set it explicitly whenever you send messages by hand. |
| `-i`, `--cwonderhost <host>` | `CWONDER_IP` | `127.0.0.1` | Host of the controller (OSC-Kreuz or cwonder). |
| `-p`, `--cwonderport <port>` | `CWONDER_PORT` | `58100` | Port of the controller. |
| `-g`, `--multicastgroup <addr>` | `MULTICAST_GROUP` | off | Additionally join this multicast group and accept the same messages from it. |
| `-t`, `--multicastport <port>` | `MULTICAST_PORT` | `58300` | Port for multicast messages. Only used together with a multicast group. |
| `-n`, `--name <name>` | | `twonder` | Name sent to the controller in the connect message. |

## JACK

| Flag | Default | Description |
| --- | --- | --- |
| `-j`, `--jackname <name>` | `twonder` | JACK client name. Must be unique when several instances share one JACK server. |

## Rendering

| Flag | Env variable | Default | Description |
| --- | --- | --- | --- |
| `--negdelay <m>` | `NEG_DELAY` | `20.0` | Pre-delay in metres. Every output is delayed by `negdelay / speed of sound` (20 m ≈ 59 ms), which lets focused sources use negative delays. Must be at least the focus `limit`. Lower it to reduce latency. |
| `--speedofsound <m/s>` | | `340.0` | Speed of sound. |
| `-m`, `--planecomp <0..1>` | | `0.2` | Gain factor for plane waves, which are otherwise louder than point sources. |
| `--alwaysin` | | off | Render every source as focused, ignoring the render polygon. |
| `--alwaysout` | | off | Render every source as non-focused, ignoring the render polygon. |

## Other

| Flag | Description |
| --- | --- |
| `-v`, `--verbose` | Print every received OSC message and more. Recommended while setting up. |
| `-h`, `--help` | Print the option list and exit. |

## Examples

Run from the build directory with a configuration in `my-test/`:

```bash
./build/twonder -c my-test/twonder_config.xml -s my-test/twonder_speakerarray.xml \
    -d dtd -o 58200 --verbose
```

Two instances on one machine, each with its own speaker file, JACK name and
OSC port, connecting to an OSC-Kreuz on another host:

```bash
CWONDER_IP=192.168.1.10 CWONDER_PORT=4999 \
    twonder -s arrays/front.xml -j twonder1 -o 58201 &
CWONDER_IP=192.168.1.10 CWONDER_PORT=4999 \
    twonder -s arrays/back.xml  -j twonder2 -o 58202 &
```
