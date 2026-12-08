# Build and Installation

Wonder uses CMake and requires a C++17 compiler, pkg-config, libxml++,
JACK, and liblo. JFWonder also requires fmt. On Debian or Ubuntu, install the
development packages with:

```bash
sudo apt-get install build-essential cmake pkg-config libxml++3.0-dev libjack-jackd2-dev liblo-dev
```

Configure and build from the repository root:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

TWonder is enabled by default. CWonder and JFWonder can be enabled with
`-DWONDER_BUILD_CWONDER=ON` and `-DWONDER_BUILD_JFWONDER=ON`. Install with
`cmake --install build`; set `-DCMAKE_INSTALL_PREFIX=/usr/local` at configure
time to choose the installation prefix. `-DWONDER_VERSIONED_INSTALL=ON`
installs version-suffixed binaries and data, with unversioned symlinks.

Systemd notifications are enabled when libsystemd is available. Set
`-DWONDER_SYSTEMD=OFF` to disable them.

Installed scripts and DTDs are placed under
`<prefix>/share/wonder/{scripts,dtd}`. Configuration files are expected under
`<prefix>/etc/wonder`.
