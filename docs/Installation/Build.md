# Build and Installation

twonder uses CMake and requires a C++17 compiler, pkg-config, libxml++ 2.6,
JACK, liblo, and yaml-cpp. On Debian or Ubuntu, install the development packages with:

```bash
sudo apt-get install build-essential cmake pkg-config libxml++2.6-dev libjack-jackd2-dev liblo-dev libyaml-cpp-dev
```

On macOS with Homebrew:

```bash
brew install cmake pkg-config jack liblo libxml++@2 yaml-cpp
```

Configure and build from the repository root:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Install with `cmake --install build`; set `-DCMAKE_INSTALL_PREFIX=/usr/local`
at configure time to choose the installation prefix.

Systemd notifications are enabled when libsystemd is available. Set
`-DWONDER_SYSTEMD=OFF` to disable them.

Installed scripts and DTDs are placed under
`<prefix>/share/wonder/{scripts,dtd}`. Configuration files are expected under
`<prefix>/etc/wonder`.

## Versioned installation

`-DWONDER_VERSIONED_INSTALL=ON` installs a version-suffixed binary and data
directory, with unversioned symlinks pointing to them:

```path
/usr/local/bin/
├── twonder -> twonder-<version>
└── twonder-<version>

/usr/local/share/
├── wonder -> wonder-<version>
└── wonder-<version>
```

The systemd service files are not versioned.
