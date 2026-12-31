ULX5M-GS SERV Bootloader: Setup, Operation, and Recovery
========================================================

For ULX5M-GS V005 only. The packaged SERV bootloader supports USB DFU
and autonomous secondary startup. The walking-LED runtime is not Doom.
Before connecting instruments or loading an image, complete the
:doc:`hardware-test-preflight`.

Current packaged bootloader and runtime
---------------------------------------

The packaged ULX5M-GS V005 images use seed 160 and OSS CAD Suite
``2026-12-05``:

.. list-table:: Packaged FPGA images
   :header-rows: 1
   :widths: 45 20 35

   * - File
     - Flash start
     - Role
   * - ``bin/fpga_ulx5m_gs_bootloader.bit``
     - ``0x000000``
     - USB DFU bootloader, USB revision ``0002``, 421539 bytes
   * - ``bin/fpga_ulx5m_gs_runtime.bit``
     - ``0x201000``
     - USB runtime application, revision ``0100``, 340730 bytes
   * - ``bin/fpga_ulx5m_gs_FWPM-SRAM-ONLY.bit``
     - SRAM
     - SRAM-only maintenance programmer, USB ``0003``, 361610 B
   * - ``bin/fpga_ulx5m_gs_blinky.bit``
     - ``0x201000``
     - Minimal secondary diagnostic, without USB DETACH

The primary and runtime correspond to the build outputs
``bootloader/top_ulx5m_gs_bootloader-PACK-ONLY.bit`` and
``runtime-secondary/top_ulx5m_gs_runtime_secondary-SOURCE-CANDIDATE.bit``
under ``bootloader-serv/build-ulx5m-gs/``. See ``bin/README.md`` and
``bin/INVENTORY.sha256`` for the exact image hashes. Do not interchange
primary and secondary images.

Use ``scripts/factory-install-ulx5m-bootloader.py`` for guarded installation.
It selects both packaged images by default and validates their pinned release
hashes and inventory entries. Use ``--from-build`` to select both locally
built, source-qualified images instead. Neither path bypasses the hardware
checks, backups or separate flash-write authorizations.

Never install the SRAM-only maintenance programmer in flash. Keep JP1
(POR_EN) closed for the qualified cold-start procedure. For autonomous SPI
boot, remove power and physically disconnect Tigard, Saleae and other test wiring.
Wait ten seconds with all LEDs dark. Use only native module USB.

Normal power-up
~~~~~~~~~~~~~~~~

With power disconnected, remove Tigard, Saleae and other test wiring.
Set SW1 OFF/OFF, wait ten seconds with all LEDs dark, then connect the
module USB cable without pressing BTN2. With the packaged runtime installed,
expect walking LEDs, USB revision ``0100`` and GETSTATE 0 (appIDLE).

Enter DFU mode using BTN2
~~~~~~~~~~~~~~~~~~~~~~~~~

This recovery procedure requires the installed USB DFU bootloader but
does not require a working secondary.

#. Disconnect all power and test wiring from the ULX5M.
#. Set both SW1 switches OFF/OFF while powered off.
#. Wait ten seconds with all LEDs dark.
#. Press and hold BTN2.
#. Reconnect the module USB cable while holding BTN2.
#. Wait for D4 to illuminate and D7 to blink, then release BTN2.

Expect D0/D1/D4/D5/D6 on, D2/D3 off, D7 blinking and no walking LEDs.
Confirm USB VID:PID ``1D50:614B``, revision ``0002`` and GETSTATE 2
(dfuIDLE), before proceeding.
D7 alone does not prove USB communication. If the expected state is absent,
stop; do not program flash. To return to runtime, cold boot without BTN2.

Enter DFU mode entirely over USB
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

With SW1 OFF/OFF, cold boot without BTN2 and wait for walking LEDs.
This is runtime mode, not DFU. From the repository root in WSL:

.. code-block:: bash

   python3 scripts/factory-install-ulx5m-bootloader.py enter-dfu --verbose && \
       sleep 20 && \
       python3 scripts/factory-install-ulx5m-bootloader.py claim

Both operations issue no flash programming commands. The host sends DETACH
once, rediscovers revision ``0002`` on the same physical USB port and claims
``dfuIDLE``. WSL invokes native Windows Python internally. A claimed primary
stays in DFU; cold boot without BTN2 again before repeating this test.
The minimal blinky image cannot perform USB-only return; use BTN2 recovery.

Guarded bootloader and runtime installation
-------------------------------------------

.. warning:: Persistent flash programming.

   End-to-end hardware qualification of this guided installation path is pending.
   Do not perform persistent writes without separate authorization.

   Use only on a ULX5M-GS V005. New or erased flash and an existing GateMate
   primary with or without a secondary at ``0x201000`` are supported.
   Unrecognized nonblank primary contents require separate recovery analysis.
   No preliminary bootloader or blinky installation is required.

Use a Tigard with 1.8 V logic, common ground and VTGT disconnected (see
:doc:`index`). Install Python 3 and PyUSB. Use the bundled Windows openFPGALoader (the qualified custom build)
with PyUSB and the repository libusb DLL, or validated native Linux
openFPGALoader v1.2.0 and USB permissions. Under WSL keep the repository on a Windows
mounted drive (for example, ``/mnt/c``); the script delegates USB and JTAG
access to Windows. Native Windows packaged installation does not need WSL,
but its physical installation sequence also requires qualification.

From the repository root, the default command checks both images offline.
Only the explicit ``install`` command starts the guided installation.

**Ubuntu under WSL (Bash)**

.. code-block:: bash

   cd /mnt/c/workspace/Hazard3-Doom
   python3 scripts/factory-install-ulx5m-bootloader.py

For read-only factory inspection (volatile SRAM and flash reads only):

.. code-block:: bash

   python3 scripts/factory-install-ulx5m-bootloader.py test-factory-flash

For an explicitly authorized installation:

.. code-block:: bash

   python3 scripts/factory-install-ulx5m-bootloader.py install

**Windows PowerShell (packaged images)**

.. code-block:: powershell

   cd C:\workspace\Hazard3-Doom
   py -3 .\scripts\factory-install-ulx5m-bootloader.py preflight

The Windows equivalent of the guided installation is
``py -3 .\scripts\factory-install-ulx5m-bootloader.py install``.
Native Linux uses the same Python commands as WSL, from its own checkout.

For developers, use ``build --seed 160`` to build and qualify both images
under WSL or native Linux, then ``install --from-build`` to select those
outputs. The same option applies to individual image-dependent stages.
A missing or stale receipt stops qualification. Never regenerate an
inventory to bypass a packaged image mismatch.

Follow the power, SW1 and BTN2 prompts. No matching ULX5M USB device may
be present before loading SRAM. Confirm ``PRIMARY-RUNNING`` only after D4
lights and D7 blinks; otherwise press Enter to cancel. Configuration LEDs
and programmer completion alone do not establish execution. The installer
claims DFU and reads all 4 MiB via native USB SPI. For the subsequent
cold JTAG flash-read stage, leave SW1 ON/ON; user LEDs may remain dark. Six
matching 4 KiB JTAG reads and the AT25QL321 JEDEC ID ``1F 42 16`` are
checked against the native SPI sample before primary authorization. Two
full JTAG backups must match the independent native SPI read, including
for completely erased flash. Each 128 KiB chunk is compared immediately;
a mismatch or programmer error stops the operation. Retain the full SRAM
and flash programmer output in ``jtag.log`` within ``factory-sram-*``,
``factory-jtag-probe-*`` and ``flash-install-*``. Only the primary 512 KiB partition is written,
and the entire flash is compared against the expected contents. The
secondary update uses native USB DFU at ``0x201000``, requires separate
hash-bound authorization, and compares full-chip native SPI reads before
and after the update. All sectors outside the updated image are preserved;
unused bytes in its last erased sector must remain ``0xFF``. It is
in-place, not atomic. The final test cold boots runtime and verifies USB
return and DFU retention for 20 seconds.

Use ``--help`` for separate stages, including ``test-primary``,
``test-jtag-flash`` (existing GateMate primary), ``test-factory-flash``,
``install-primary``, ``resume-primary`` with the previously SRAM-tested
SHA-256 on the same board (repeats the SRAM test and cross-checks), ``install-secondary``,
``test-return``, ``enter-dfu`` and ``claim``. Keep the recovery sessions in
``bootloader-serv/build-ulx5m-gs/flash-install-*``, ``factory-native-*``
and ``factory-secondary-*`` under the same build directory and copy them
outside the build tree before cleaning. On failure stop; no automatic retry or rollback
is performed by the factory installer. Recovery requires separate analysis
and authorization. Do not use Python -O.

Hybrid bootstrap for an erased board
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Use this separate qualification path on a designated blank board if
the SRAM-primary route is unavailable. This path is not yet physically
qualified. Keep the existing ``install``
workflow where SRAM configuration succeeds. On a provisioned board,
use ``enter-dfu``, ``claim`` and the USB maintenance stages. Never erase
a provisioned board to qualify this path.

#. Run the packaged ``preflight`` offline. With the designated blank
   board attached, set SW1 ON/ON before power-up. Use Tigard and
   the platform-specific openFPGALoader identity pinned in
   ``scripts/openfpgaloader_defaults.py``.
#. Run ``factory-install-ulx5m-bootloader.py bootstrap-blank``. It checks
   the pinned primary, JTAG identity and AT25QL321 JEDEC/geometry
   (64 sectors, 4 MiB) and retains two complete matching all-FF dumps.
   Blank reads alone do not establish bit alignment. The operator must
   keep the same designated board attached; these checks cannot uniquely
   identify the physical board. Nonblank flash or
   a failed preflight stops the installer before authorization.
#. Authorize the primary with ``WRITE-BLANK-ULX5M-PRIMARY-512K`` only on
   the intended board. The JTAG command is
   ``openFPGALoader -c tigard --freq 1000k -f -o 0 <session>/primary-new.bin``.
   The installer stages exactly 512 KiB, requests no bulk erase or
   protection change (the programmer may erase primary sectors as needed), then retains and compares the complete JTAG
   readback. Any discrepancy stops the workflow without rollback.
#. Run ``factory-install-ulx5m-bootloader.py finish-bootstrap --bootstrap-session <session> --verify-only``.
   Set SW1 OFF/OFF with power off, leave Tigard off, and hold BTN2 during
   ULX5M startup to enter DFU from the flash primary. The existing native
   USB SPI reader checks the bootloader identity and JEDEC and compares all
   4 MiB, including the erased tail. This is the primary-only acceptance
   gate and performs no runtime write.
#. Once the primary bootstrap is accepted, run ``finish-bootstrap`` with
   the same session and without ``--verify-only``. It repeats the native
   check before requesting separate ``REPLACE-SECONDARY-0x201000``
   authorization. The existing USB updater and full-chip verification
   install the runtime. Run ``test-return`` to validate runtime boot and
   USB-only return to DFU.

If a write or readback fails, retain its session and stop without
restarting the bootstrap. Both new modes use packaged release images.

Maintenance and troubleshooting
-------------------------------

* With the primary claimed in DFU, use the read-only
  `native USB maintenance procedures <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/scripts/README.md#ulx5m-native-usb-maintenance-read-only>`_
  to check JEDEC and back up flash. For a primary replacement, use the
  `guarded native USB primary installation <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/scripts/README.md#guarded-native-usb-primary-installation>`_
  workflow; never install FWPM in flash.
* If USB enumeration fails, check SW1, BTN2, JP1, the LED pattern and
  the physical USB port. Verify the actual USB revision and state instead
  of relying on Windows friendly names. WSL1 requires native Windows USB
  access; use Windows Python or the script's native delegation.
* If JTAG detection fails, follow :doc:`hardware-test-preflight`.
  The configured FPGA can take ownership of the configuration bank,
  disabling JTAG. Remove all power before another authorized session;
  do not retry a failed scan or load.
* If a write fails, retain the backups and attempt logs. Do not assume
  automatic rollback or start another write. BTN2 can enter DFU only if
  the primary is functional.

Qualification and technical references
---------------------------------------

Persistent runtime boot, BTN2 DFU, USB DETACH and USB read-only stress
passed on one V005 board. This does not establish production reliability,
independent PLL/reset qualification, blank-board installation or
interrupted-write recovery. See the
`release record <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/bootloader-serv/ulx5m-gs-dfu-runtime.md#qualified-v005-release>`_ and
`USB qualification report <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/bootloader-serv/ULX5M-USB-RELIABILITY-20261230.md>`_ for exact image hashes,
conditions and results.

* :doc:`index` - hardware, operating modes and electrical limits.
* :doc:`blank-evidence` - independent blank-flash evidence requirements.
* `Archived technical reference <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/docs/hardware/ulx5m/serv-bootloader.rst>`_ - superseded
  firmware procedures and detailed developer diagnostics; not instructions
  for the packaged images.
