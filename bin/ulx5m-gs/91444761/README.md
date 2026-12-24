# ULX5M-GS V005 production pair tested on 2026-12-24

These are the exact seed 160 images installed on one V005 with JP1 closed.
The older files at the root of bin remain pinned by the existing installer.
Do not rename these files over those defaults or use these images as
substitutes for build receipts. No maintenance image belongs in flash.

| File | Profile | Bytes | Flash extent including erased padding |
| --- | --- | ---: | --- |
| top_ulx5m_gs_bootloader-PACK-ONLY.bit | FWTF-RUNTIME | 421539 | 0x000000-0x07FFFF |
| top_ulx5m_gs_runtime_secondary-SOURCE-CANDIDATE.bit | runtime secondary | 340730 | 0x201000-0x254FFF |

Run `sha256sum -c SHA256SUMS` here. The receipt and input inventory for
each image were copied from the corresponding build. Input paths are
relative to bootloader-serv in that build, including generated files and
the pinned SERV checkout. Filenames reflect the build targets.

## Build provenance

[Source 91444761](https://github.com/gojimmypi-test/Hazard3-Doom/commit/914447610b705d12c2132ba6f2cfd25785708761)
and [hosted qualification](https://github.com/gojimmypi-test/Hazard3-Doom/actions/runs/51503196202).
The bench binaries were built from local changes over 2ee6a269 before
publication. All 98 primary and 103 runtime repository inputs match
91444761. Each manifest also covers 17 files at SERV commit
7d9cde4e6ca4f4c84d7512a752a4c187537dd373 and three generated inputs.
Both CI hashes, saved binaries and installed image bytes agree.

OSS CAD Suite 2026-12-05, Yosys 0.71+207 (1813f7b2b), nextpnr-himbaechel
router2, heap beta 0.6 and xPack RISC-V GCC 12.2.0-1. The build commands
from the repository root were:

```sh
make -C bootloader-serv -f Makefile.ulx5m-gs build qualify DFU_FULL_IMAGE=1 RUNTIME_WINDOW=1 SEED=160
make -C bootloader-serv -f Makefile.ulx5m-gs runtime-secondary-build runtime-secondary-qualify SEED=160 NEXTPNR_EXTRA_ARGS=--tmg-ripup
```

See [hardware results](../../../bootloader-serv/ULX5M-PLL-QUALIFICATION.md)
for the scope and limitations of this single-board qualification.
