# Installation

twonder is built with CMake. You need a C++17 compiler, CMake ≥ 3.16,
pkg-config and the development files of:

- [JACK](https://jackaudio.org) (jack2)
- [libxml++ 3.0](https://libxmlplusplus.github.io/libxmlplusplus/)
- [liblo](https://liblo.sourceforge.net)
- libsystemd (optional, Linux only, for systemd readiness notification)

## 1. Install the dependencies

=== "Debian / Ubuntu"

    ```bash
    sudo apt-get install build-essential cmake pkg-config \
        libjack-jackd2-dev libxml++3.0-dev liblo-dev libsystemd-dev
    ```

    You also need a JACK server (`jackd2`) and, for testing by hand, the
    command-line tools `jack_lsp` / `jack_connect` (package `jackd2`) and
    `oscsend` (package `liblo-tools`).

=== "Homebrew"

    ```bash
    brew install cmake pkg-config jack libxml++3 liblo
    ```

    `oscsend` is part of the `liblo` formula, the JACK tools are part of `jack`.

## 2. Build

From the repository root:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

The binary is `build/twonder`. You can run it straight from the build
directory, without installing; see [Local test setup](testing.md).

### CMake options

| Option | Default | Effect |
| --- | --- | --- |
| `CMAKE_BUILD_TYPE` | *(empty)* | Use `Release` for real use, `Debug` for development. |
| `CMAKE_INSTALL_PREFIX` | `/usr/local` | Where `cmake --install` puts files. **Also compiled into the binary**, see below. |
| `WONDER_SYSTEMD` | `ON` | Link libsystemd (if found) for `sd_notify`, and install the systemd user units (Linux only). |
| `WONDER_VERSIONED_INSTALL` | `OFF` | Install version-suffixed files plus unversioned symlinks, see below. |

The install prefix decides two directories that are compiled into twonder as
defaults:

| Compiled-in default | Value for prefix `/usr/local` | Used for |
| --- | --- | --- |
| config directory `<sysconfdir>/wonder` | `/usr/local/etc/wonder` | default `--configfile` and `--speakerfile` |
| data directory `<datadir>/wonder` | `/usr/local/share/wonder` | default `--dtddir` (`…/dtd`) |

All three can be overridden on the command line, so the prefix only matters if
you rely on the defaults. `twonder --help` prints the DTD default of your build.

## 3. Install (optional)

```bash
sudo cmake --install build
```

With the default prefix this installs:

```text
/usr/local/bin/twonder
/usr/local/share/wonder/dtd/twonder_config.dtd
/usr/local/share/wonder/dtd/twonder_speakerarray.dtd
/usr/local/share/wonder/scripts/start_twonder.sh
/usr/local/share/wonder/scripts/start_single_twonder.sh
/etc/systemd/user/twonder.service          # Linux with libsystemd only
/etc/systemd/user/twonder@.service         # Linux with libsystemd only
```

No configuration files are installed. Put your own into
`/usr/local/etc/wonder` as described in [Deployment](deployment.md).

### Versioned installation

With `-DWONDER_VERSIONED_INSTALL=ON` the binary and the data directory get the
`git describe` version as suffix, and unversioned symlinks point to the latest
install. This lets several versions live side by side:

```text
/usr/local/bin/
├── twonder -> twonder-<version>
└── twonder-<version>

/usr/local/share/
├── wonder -> wonder-<version>
└── wonder-<version>/
```

The systemd units are not versioned; they always start whatever the
`share/wonder` symlink points to.

## Verifying the build

```bash
./build/twonder --help
```

prints all options. Continue with the [Local test setup](testing.md) to see it
produce sound.
