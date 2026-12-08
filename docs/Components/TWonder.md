# TWONDER

TWonder is the rendering component of WONDER. It receives raw audio signals for
the virtual sound sources as JACK inputs and positional information over OSC.

On startup twonder repeatedly sends `/WONDER/stream/render/connect` to its
controller (`--cwonderhost`/`--cwonderport`, or `CWONDER_IP`/`CWONDER_PORT`)
until it receives `/WONDER/global/maxNoSources`. The controller is either the
legacy cwonder or the [OSC-Kreuz](https://tu-studio.github.io/osc-kreuz).
