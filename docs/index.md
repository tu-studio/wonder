# twonder

**Wave field synthesis Of New Dimensions of Electronic music in Realtime**

twonder is the Wave Field Synthesis (WFS) renderer of WONDER, originally
developed by the Audio Communication Group at TU Berlin. It takes the audio of
virtual sound sources from JACK, receives their positions over OSC, and
computes the driving signal for every loudspeaker of a speaker array.

## How the pieces fit together

```text
                 OSC (positions, setup)
  controller  ─────────────────────────────▶  twonder  (one per speaker array)
  (OSC-Kreuz /  ◀── /WONDER/stream/render/connect ──┘        │
   cwonder)                                                  │
                                                             │
  audio app ──JACK──▶ twonder:input1..N                       │
                      twonder:speaker1..M ──JACK──▶ sound card outputs
```

- **Controller.** twonder does not decide where sources are. A controller
  speaking the cwonder OSC protocol tells it how many sources exist, the shape
  of the listening area and where each source is. Current installations use
  the [OSC-Kreuz](https://tu-studio.github.io/osc-kreuz); for testing you can
  send the few required messages by hand (see [Local test setup](testing.md)).
- **JACK.** twonder is a JACK client. It registers one input port per source
  (`input1`, `input2`, …) and one output port per loudspeaker (`speaker1`,
  `speaker2`, …). It does not connect any ports itself.
- **One twonder per speaker array file.** A large system is usually split into
  several speaker array files, each rendered by its own twonder process,
  possibly on different machines. All of them listen to the same controller.

## Where to go next

| I want to… | Read |
| --- | --- |
| build and install twonder | [Installation](installation.md) |
| try it on my own machine without installing anything | [Local test setup](testing.md) |
| describe my own loudspeaker setup | [Writing a configuration](configuration.md) |
| look up a command-line flag or environment variable | [Command line](command-line.md) |
| run it permanently on a studio machine | [Deployment](deployment.md) |
| control sources from my own software | [OSC reference](osc.md) |
| understand which speakers play a source, and why | [Rendering behaviour](rendering.md) |
