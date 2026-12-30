# ASAP

This directory contains the plugin’s copy of ASAP.

The plugin builds the C decoder and stdio loader as the static `asap_lib`
library and links it through the `ASAP::ASAP` CMake alias. The stdio loader
reads companion sample banks for MD1 and MD2 modules.

When updating ASAP, copy only the following files from the upstream release
without modification. The release includes the generated C code, so no code
generator is needed.

- `asap.c`
- `asap.h`
- `asap-stdio.c`
- `asap-stdio.h`
