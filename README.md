# **TWONDER**

**Wave field synthesis Of New Dimensions of Electronic music in Realtime**

_twonder_ is the Wave Field Synthesis rendering engine of _WONDER_, originally
developed by the Audio Communication Group at TU Berlin. It receives the audio
signals of virtual sound sources as JACK inputs and their positions over OSC,
and renders the loudspeaker signals for one or more speaker arrays.

Source positions are sent by a controller speaking the cwonder OSC protocol,
such as the [OSC-Kreuz](https://tu-studio.github.io/osc-kreuz).

---

Instructions for building, installing and configuring twonder can be found in
the [project documentation](https://tu-studio.github.io/wonder/).

## Documentation

The documentation in `docs/` is built with [MkDocs](https://www.mkdocs.org) and
the [Material theme](https://squidfunk.github.io/mkdocs-material/).

```bash
# set up environment
uv venv docs/.venv --prompt twonder-docs
source docs/.venv/bin/activate
uv pip install -r docs/requirements.txt

# live-preview
uv run mkdocs serve

# build static site
uv run mkdocs build --strict

# deploy
uv run mkdocs gh-deploy
```
