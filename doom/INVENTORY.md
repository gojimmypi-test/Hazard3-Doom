# Hazard3-Doom Inventory

This manifest identifies every Git-tracked file under `doom/`,
except the generated `INVENTORY.*` manifest files themselves.
Ignored and untracked local files are intentionally not inventoried.

It is intended to support integrity verification, reproducibility, release
auditing, and exact identification of tracked artifacts. A hash identifies
the bytes in a file; it does not by itself establish provenance or intent.

Project version: v0.2.1

Git source: current index (`git ls-files --cached`)

Files inventoried: 41

Total bytes: 218058

## Verification

```bash
(cd doom && sha256sum -c INVENTORY.sha256)
```

The `component` column is an identification aid. Any entry marked `REVIEW`
should be identified before a public release.

| Path | Bytes | SHA-256 | Component | Kind |
|---|---:|---|---|---|
| `.gitignore` | 49 | `b6d4864bf93283cbb57c2389e1048f24c18bf144067d7a857d8a14bf8fe6bb3b` | REVIEW | File |
| `README.md` | 1251 | `19ffcf37e89d0eb8b07e1588969ae85d745ee8543417fc5cace2288151c34bac` | REVIEW | Markdown documentation |
| `build-doom-ab.sh` | 2091 | `c16d91e76bdaf6398402558c2014a957e22f372802893728c543126d1df13177` | REVIEW | Shell script |
| `build-doom-image.sh` | 8124 | `bfadf35b2b243f42fe445c8c88e876ad3c0bbe92d1cafaf134008c78ebe5a6f6` | REVIEW | Shell script |
| `build-size-probe.sh` | 5413 | `096c856bcf1cede429d959de0599a4457bf02578e138ec03daca94ea1d9a94f1` | REVIEW | Shell script |
| `doom_build_flags.sh` | 4944 | `f26f9b568129e63ed29a9b32d5d049fc012d577c3034cdefa364422b47730765` | REVIEW | Shell script |
| `doom_image_entry.S` | 3384 | `8ba744bcd1e570d7543c226851446bc04581d697989a66c0f37bda37b4a2f55f` | REVIEW | File |
| `doom_image_format.h` | 1557 | `2f1cfea6a2094ed962f00b05fb61ce8d5ae9c94103ec3929d5782901d2b8bcbc` | REVIEW | File |
| `doom_image_link.ld` | 2593 | `bc120121ecf2b7dba2013f77e733c805bdfd3d95b8e28b16bc1f65b26e4c6a68` | REVIEW | File |
| `doom_image_loader.c` | 21192 | `cfee296b828c2077adacac94592fec8d0a04d657e0bb9ee6c9ec0d7ff1ea1a4e` | REVIEW | File |
| `doom_image_loader.h` | 1377 | `09bc1565900332dfa4bbc24a09fd9a17f9d418fae8bf07eb8f20551705d7e819` | REVIEW | File |
| `doom_image_main.c` | 12525 | `b49dced2e1907ad01d4ee0514111762d2be6a04875e8edaf8cbac8439c326672` | REVIEW | File |
| `doom_port_smoke.c` | 7171 | `406278360fe9eb40d6503d966e11ddd2b73058ff377f21805c8f94613826c2e0` | REVIEW | File |
| `doom_port_smoke.h` | 1033 | `833bc5c56c5b8a8cbfebfb0c435cbfa26d96fcfbe315f8c54f34a1973a6260b9` | REVIEW | File |
| `doom_sources.sh` | 2056 | `1477bcb6b2e844c182492d79b2d5b4f86b471eec562caeb6593012a183965387` | REVIEW | Shell script |
| `doom_wad_format.h` | 1524 | `3b32036ddda5c10712cf3cce37ab4064ec6b7bdf13f2fc7f6ea32cd2962936c4` | REVIEW | File |
| `doom_wad_loader.c` | 14000 | `7135c94f55f0570cf41d8f8d50f73d6a1ae362d8425ba7822d80bf5e6681da9c` | REVIEW | File |
| `doom_wad_loader.h` | 1370 | `271b2e45d127d9e6565d71198dcc88e412073c46cb0d53da28e037d13a795b53` | REVIEW | File |
| `doomgeneric_hazard3.c` | 25672 | `4ac7d7ae9a89f66b3047ab41747b7e11ee65c6854ee07895fb154352901959e4` | REVIEW | File |
| `doomgeneric_hazard3.h` | 1291 | `2ed23c21a63f3bf0b8190b0d370c88162664064aef860f24067eb27eaf8ca52f` | REVIEW | File |
| `hazard3_memory_map.h` | 3587 | `d76f27ce34c516d1f4fdd6c2ff33fa589fc327ac60957451f5dde5deb6c3d4ab` | REVIEW | File |
| `hazard3_monitor_services.h` | 1654 | `7b61cae693d41d076b8f314022e42f4c3f389e2121b09b24e499dea150960840` | REVIEW | File |
| `hazard3_newlib.c` | 8591 | `7cfd6f0ba6ee5f1b67a0d5b7fd86355db89b5a3bd69aa7301eadf5cade514c6c` | REVIEW | File |
| `hazard3_picolibc.c` | 3931 | `4adb35f79d405ffcf4a7c08feb14e2a3b786da9423557f1b029f3a6192ba40c3` | REVIEW | File |
| `hazard3_platform.h` | 2068 | `99dde782eb62f3c4d7e19cb43553939b797aff2e572da34a3568aa5c666a914d` | REVIEW | File |
| `hazard3_platform_image.c` | 5552 | `32afa9b5f2ad4c92502bff838eb1a3931aaf5169078165cbb41f8bd4818be314` | REVIEW | File |
| `hazard3_sao.c` | 7638 | `1c8600c1dec58c75e1821839ccf2cda802799382914322319fbef826e82a61f7` | REVIEW | File |
| `hazard3_sao.h` | 2433 | `d8c6997eaebdb9621805439083cc0f8167f12cd773ae08d2ddf1fccfb32e38d5` | REVIEW | File |
| `hazard3_video.h` | 11383 | `f687ca9c525d7a038d755b152a800dde0e0469296743a4a475a00a99e3d854f5` | REVIEW | File |
| `package-doom-image.py` | 3815 | `94487a672a5251f1d500138ace09bc228b6f1681c4301b29fa01dc0de84c0b7b` | REVIEW | File |
| `prepare-doomgeneric.sh` | 3713 | `0a6143909717bc6ec4bd426980e958672314e00e12051e175b08f4625c40545f` | REVIEW | Shell script |
| `sdram_exec_payload.S` | 2302 | `2586b6f314cd8563584e78ff839db6b657d3ffcf27a0ca50becca2551eae04f1` | REVIEW | File |
| `sdram_exec_test.c` | 13308 | `6a17089f5607efdd1e6f66cc173e809960acaf08d2668981996f61295edc0053` | REVIEW | File |
| `sdram_exec_test.h` | 1222 | `d6fcbc6ab55c58c0f2df637bd49d10076412ae9fcc41e693eb85356d65bf7a10` | REVIEW | File |
| `serial_payload.py` | 3350 | `0b38f153ea5220b7ae1bf9690b22839134d9cbb61ce9acc5ab5c4e27ffb2b0ba` | REVIEW | Python script |
| `test_serial_payload.py` | 2361 | `ed5f3c3fc9221e52e59a9ed8c50298f0a0f1fa13cee51b7e267f0833cac93831` | REVIEW | Python script |
| `ulx5m-monitor-status.py` | 2880 | `1f8dbad0336aff205e1dd693cbb3dbc428e4b121543b456222ee5e0e3eb5e34f` | REVIEW | File |
| `upload-doom-ab.sh` | 1408 | `f8faae4ce25e1b2090d0571786fe649d67b733fca0f76fedc405ce98ccb21b49` | REVIEW | Shell script |
| `upload-doom-image.py` | 7250 | `c7577ed73fa78c8347d49693eb87f98dbb9c0c00cf89ec672734ff6f7b60dc47` | REVIEW | File |
| `upload-wad.py` | 9063 | `7c360169a82277833bc658e20a0538f74a8606bccd8c4105daedfc9e23834dea` | REVIEW | File |
| `w_file_stdc_hazard3.c` | 1932 | `42b8a6b403af3bbf351bf2a1eb3eb9884e5d4d09f8096127e14ab2e9edfa22a5` | REVIEW | File |
