# SystemD Services

The startup of twonder is handled by systemd user services. Because of JACK,
twonder must run as the same user as the JACK server.

Two units are installed to `/etc/systemd/user`:

- `twonder@.service`: one twonder instance per speaker array file, `%i` being
  the zero-based index into `/usr/local/etc/wonder/twonder/speaker-positions/twonder_*`
  (started via `start_single_twonder.sh`).
- `twonder.service`: starts one twonder per speaker array file in a single
  forking service (via `start_twonder.sh`).

## Templated User Services (Recommended)

The recommended setup uses the [OSC-Kreuz](https://tu-studio.github.io/osc-kreuz)
as controller and starts one `twonder@` service per speaker array, grouped
by a target:

`/etc/systemd/user/twonders.target`:
```ini
[Unit]
Description=Twonders
# add all required twonders here
Requires=twonder@0.service twonder@1.service twonder@2.service twonder@3.service
[Install]
WantedBy=default.target
```

then enable and start it using

```bash
systemctl --user enable --now twonders.target
```

## Status and Logs

The current status of a systemd service can be obtained by:

```bash
systemctl --user status twonder@0.service
```

If more log history is wanted, journalctl can be used:

```bash
journalctl --user -xeu twonder@0.service
```

## Startup order

twonder needs a running JACK server. After starting, it keeps sending connect
messages to its controller until it receives the number of sources, so the
controller may be started before or after twonder. twonder can be restarted
without restarting the controller.
