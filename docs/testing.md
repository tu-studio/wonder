# Local test setup

This page runs twonder on any machine straight from the build directory: no
installation, no systemd, no controller software. You play the controller
yourself with `oscsend`.

You need: a [built](installation.md) `build/twonder`, a JACK server, the JACK
command-line tools (`jack_lsp`, `jack_connect`) and `oscsend` from liblo.

## 1. Write a configuration

Create a folder anywhere (for example `my-test/`) with two files:

- `twonder_config.xml`: rendering parameters
- `twonder_speakerarray.xml`: positions of your loudspeakers

[Writing a configuration](configuration.md) explains both files and contains a
complete example you can copy. The folders under `examples/config/` contain
configurations of real installations.

Check the files before starting twonder:

```bash
xmllint --noout --dtdvalid dtd/twonder_config.dtd       my-test/twonder_config.xml
xmllint --noout --dtdvalid dtd/twonder_speakerarray.dtd my-test/twonder_speakerarray.xml
```

## 2. Start JACK

twonder never starts a JACK server itself. Start one with as many output
channels as your speaker array has speakers, at the sample rate you want:

```bash
# real sound card (Linux / ALSA)
jackd -d alsa -d hw:0 -r 48000 -p 512

# no audio hardware at all, e.g. to test the OSC side: 32 fake outputs
jackd -d dummy -r 48000 -p 512 -P 32
```

Check that it is running with `jack_lsp`.

## 3. Start twonder

```bash
./build/twonder \
    -c my-test/twonder_config.xml \
    -s my-test/twonder_speakerarray.xml \
    -d dtd \
    -o 58200 \
    -i 127.0.0.1 -p 58100 \
    --verbose
```

- `-d dtd` points to the repository's `dtd/` folder, so nothing has to be
  installed.
- `-o 58200` is the OSC port twonder listens on. Without it a random free port
  is used, which is inconvenient when sending messages by hand.
- `-i` / `-p` say where the controller is. twonder now prints
  `Sending new connect message to cwonder.` every few seconds. This is
  expected: it waits until a controller tells it the number of sources, and
  only then registers with JACK.

All flags are listed in [Command line](command-line.md).

## 4. Act as the controller

In a second terminal, send the listening area (render polygon) and the number
of sources. The polygon is a list of x y z corners in metres; use the outline
of the area enclosed by your speakers (see
[Rendering behaviour](rendering.md#the-render-polygon)). The example is a
4 × 4 m square:

```bash
# /WONDER/global/renderpolygon  <name> <number of corners> (x y z) ...
oscsend localhost 58200 /WONDER/global/renderpolygon siffffffffffff \
    test 4  -2 -2 0   2 -2 0   2 2 0   -2 2 0

# /WONDER/global/maxNoSources <n>
oscsend localhost 58200 /WONDER/global/maxNoSources i 2
```

Send the polygon first: once `maxNoSources` arrives twonder stops waiting, and
it is only accepted once per run. The polygon can be re-sent at any time.

twonder now prints `Connection to cwonder established.` and its ports appear:

```bash
jack_lsp | grep twonder
# twonder:input1  twonder:input2  twonder:speaker1 ... twonder:speakerN
```

## 5. Connect audio

twonder does not connect anything. Connect a sound source to the inputs and
the outputs to your sound card, for example:

```bash
jack_connect my_player:out_1 twonder:input1
for i in $(seq 1 32); do jack_connect twonder:speaker$i system:playback_$i; done
```

The `system:playback_N` names depend on your JACK backend; list them with
`jack_lsp`.

## 6. Activate and move a source

Sources are silent and ignore all commands until they are activated.
Source ids start at 0 and belong to input ports starting at 1
(`input1` = source 0).

```bash
oscsend localhost 58200 /WONDER/source/activate i 0
oscsend localhost 58200 /WONDER/source/position iff 0 0.0 4.0          # jump
oscsend localhost 58200 /WONDER/source/position ifff 0 -3.0 4.0 5.0    # glide for 5 s
```

See the [OSC reference](osc.md) for all messages, and
[Rendering behaviour](rendering.md) for where a source can be placed.

## Putting it into a script

Steps 3–5 are easy to automate. A minimal version:

```bash
#!/usr/bin/env bash
set -eu
CFG=my-test
PORT=58200

jack_lsp >/dev/null 2>&1 || { echo "start JACK first"; exit 1; }

./build/twonder -c $CFG/twonder_config.xml -s $CFG/twonder_speakerarray.xml \
    -d dtd -o $PORT --verbose &
TWONDER=$!
trap 'kill $TWONDER' EXIT

# repeat the setup until twonder has registered with JACK
until jack_lsp | grep -q '^twonder:input1$'; do
    oscsend localhost $PORT /WONDER/global/renderpolygon siffffffffffff \
        test 4  -2 -2 0   2 -2 0   2 2 0   -2 2 0
    oscsend localhost $PORT /WONDER/global/maxNoSources i 1
    sleep 0.5
done

oscsend localhost $PORT /WONDER/source/activate i 0
oscsend localhost $PORT /WONDER/source/position iff 0 0.0 4.0
for i in $(jack_lsp | grep -c '^twonder:speaker' | xargs seq 1); do
    jack_connect twonder:speaker$i system:playback_$i
done
wait $TWONDER
```

## Troubleshooting

| Symptom | Cause |
| --- | --- |
| `dtd file … could not be found` | `--dtddir` is wrong, or not given and twonder is not installed. Pass `-d <repo>/dtd`. |
| `configfile … is not well formed` | `twonder_config.xml` does not match the DTD (missing element or attribute, typo). Run the `xmllint` check above. |
| `could not read speaker configuration file …` | Speaker file missing, malformed, or the speaker DTD is not in the `--dtddir` folder. |
| `Could not create server on port …` | Another process (often a second twonder) already uses that OSC port. |
| `Sending new connect message to cwonder.` forever | No `/WONDER/global/maxNoSources` received. Check port (`-o`) and that the controller sends to it. |
| `WARNING: no render polygon found` | `maxNoSources` arrived before any polygon. Every source is then treated as non-focused. Send the polygon again. |
| `Unable to connect to the JACK server` | JACK is not running, or runs as a different user. |
| Ports exist but no sound | Source not activated; ports not connected; or the source is somewhere no speaker renders it, see [Rendering behaviour](rendering.md). |
| `NaN` on the outputs | `reference` in `twonder_config.xml` is not larger than the focus `limit`, see [Writing a configuration](configuration.md#twonder_configxml). |
