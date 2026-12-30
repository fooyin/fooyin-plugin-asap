# fooyin ASAP input plugin

An input plugin for [fooyin](https://www.fooyin.org/) that uses
[ASAP (Another Slight Atari Player)](https://github.com/pfusik/asap) to play
Atari 8-bit music.

## Installation

Check the project’s [GitHub releases](https://github.com/fooyin/fooyin-plugin-asap/releases)
for a `.fyplugin` bundle for your platform. Install it from the `Plugins`
settings page, then restart fooyin.

For MD1 and MD2 playback, keep the matching D8 or D15 sample bank in the same
directory as the module.

## Building from source

You’ll need the following to build the plugin.

- A C99 compiler and a C++23 compiler
- CMake 3.19 or later
- Ninja for the commands below
- Qt 6 development files
- fooyin, including its CMake development files

The repository includes [ASAP 8.0.1](3rdparty/asap) and links it statically.
Clone the repository, configure and build the plugin.

```sh
git clone https://github.com/fooyin/fooyin-plugin-asap.git
cd fooyin-plugin-asap
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

On Linux, the built plugin is `build/fyplugin_asap.so`. Install it with
CMake using the following command.

```sh
cmake --install build
```

## Licence

fooyin-plugin-asap is licensed under the [GNU General Public License, version 3 or later](COPYING).
[ASAP 8.0.1](https://github.com/pfusik/asap/tree/asap-8.0.1) by Piotr Fusik and
contributors is licensed under the [GNU General Public License, version 2 or later](3rdparty/asap/COPYING).
