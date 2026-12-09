# Deployment

This page describes the permanent setup used on the studio machines: twonder
installed system-wide, configured under `/usr/local/etc/wonder`, and started
by systemd user services at login. For a quick test on your own machine you
need none of this; see [Local test setup](testing.md).

!!! note "Fixed paths"
    The start scripts and systemd units always use `/usr/local/etc/wonder`,
    independent of the install prefix. Install with the default prefix
    `/usr/local` when you use them.

## File layout

```text
/usr/local/etc/wonder/
├── cluster.conf                         # environment for the services
└── twonder/
    ├── twonder_config.xml               # shared by all instances on this machine
    └── speaker-positions/
        ├── twonder_speakerarray_1.xml   # one file per twonder instance
        ├── twonder_speakerarray_2.xml
        └── ...
```

See [Writing a configuration](configuration.md) for the contents of the XML
files. `examples/config/` contains the configurations of real installations,
with one `speaker-positions/` folder per machine.

The start scripts pick up every file matching `speaker-positions/twonder_*`,
**sorted alphabetically**. Zero-pad numbers if you have more than nine files
(`_01`, `_02`, … `_10`), otherwise `_10` sorts before `_2`.

## cluster.conf

A shell-style file of `VARIABLE=value` lines, loaded by systemd as the
environment of the services:

```bash
# controller (OSC-Kreuz or cwonder)
CWONDER_IP=192.168.1.10
CWONDER_PORT=4999

# optional: also receive the controller's multicast messages
MULTICAST_GROUP=239.2.3.11
MULTICAST_PORT=58300

# pre-delay for focused sources, in metres (must be >= focus limit)
NEG_DELAY=7.585

# optional: print every OSC message to the journal
# VERBOSE=1
```

| Variable | Used by | Required |
| --- | --- | --- |
| `CWONDER_IP` | twonder | yes for `twonder.service` |
| `CWONDER_PORT` | twonder | no (default 58100) |
| `MULTICAST_GROUP`, `MULTICAST_PORT` | twonder | no |
| `NEG_DELAY` | twonder | **yes for `twonder.service`**: it passes `--negdelay "$NEG_DELAY"` unconditionally, so a missing value sets the pre-delay to 0 and breaks focused sources |
| `VERBOSE` | start scripts | no; any value enables `--verbose` |
| `JACK_*` (device, sample rate, …) | your JACK service, if it reads this file | not used by twonder |

## Start scripts

Installed to `/usr/local/share/wonder/scripts/`. They build the command line
from the files above and the environment:

| Script | Starts | JACK name | OSC port (`-o`) |
| --- | --- | --- | --- |
| `start_single_twonder.sh <i>` | one twonder for the *i*-th speaker file (*i* counted from 0) | `twonder<i+1>` | `58200 + i` |
| `start_twonder.sh` | one twonder per speaker file, in the background | `twonder1`, `twonder2`, … | `58201`, `58202`, … |

Note the different port numbering: the first instance listens on 58200 with
`start_single_twonder.sh` and on 58201 with `start_twonder.sh`. twonder sends
its connect message from its listening port, so a controller can learn each
instance's address from that message.

## systemd user services

On Linux, when built with libsystemd, two user units are installed to
`/etc/systemd/user/`. They run as your user because twonder must run as the
same user as the JACK server.

| Unit | Description |
| --- | --- |
| `twonder@.service` | One instance per speaker file; `%i` is the index passed to `start_single_twonder.sh`. Restarts automatically. **Recommended.** |
| `twonder.service` | All instances in one service via `start_twonder.sh`. |

Both units `Require` and start `After` a user unit called **`jack.service`**,
which is *not* part of this repository: provide a user service that starts
your JACK server under that name.

### Recommended setup

Group the instances of a machine in a target, e.g. for four speaker files,
`/etc/systemd/user/twonders.target`:

```ini
[Unit]
Description=twonder instances
Requires=twonder@0.service twonder@1.service twonder@2.service twonder@3.service

[Install]
WantedBy=default.target
```

Enable and start it:

```bash
systemctl --user daemon-reload
systemctl --user enable --now twonders.target
```

So that the services start at boot without anybody logging in, enable
lingering for the user once: `sudo loginctl enable-linger <user>`.

### Status and logs

```bash
systemctl --user status 'twonder@*'
journalctl --user -u twonder@0.service -f
```

`twonder@.service` is `Type=notify`: it counts as started only after twonder
received the source count from the controller and registered with JACK. If
the controller is not reachable, the unit stays in "activating".

## Startup order

- JACK must be running before twonder registers with it; the units take care
  of that through `jack.service`.
- Controller and twonder can be started in any order. twonder repeats its
  connect message every few seconds until the controller answers.
- A twonder can be restarted at any time without restarting the controller.
  Restarting the controller, however, does not reset running twonders; they
  keep the source count they received first.
