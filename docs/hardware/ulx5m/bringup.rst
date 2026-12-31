GateMate development and qualification
======================================

* :doc:`hardware-test-preflight` - connections, power and JTAG checks.
* :doc:`serv-bootloader` - SPI startup, USB DFU, installation and recovery.
* :doc:`blank-evidence` - independent blank-flash evidence requirements.
* :doc:`por-probe` - POR_EN diagnostic.
* :doc:`multiboot-v72` - secondary configuration reference.

To reproduce the packaged images, use the
`SERV release record <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/bootloader-serv/ulx5m-gs-dfu-runtime.md#qualified-v005-release>`_
and ``bin/INVENTORY.sha256``. A test of one image does not qualify a
different image; routed timing does not prove USB compliance.

JTAG detection and SRAM diagnostics
-----------------------------------

Follow :doc:`hardware-test-preflight` and the pinout in :doc:`index`.
Use SW1 ON/ON, the approved JP1 setting, Tigard at 1.8 V, VTGT
disconnected and common ground. Remove all power before changing wiring.

Read-only detection from the repository root in Windows PowerShell:

.. code-block:: powershell

   .\bin\openFPGALoader.exe -c tigard --freq 1000k --detect

In WSL use ``./bin/openFPGALoader.exe``; on native Linux use the
validated ``openFPGALoader``. Expect IDCODE ``0x20000001``, IR length 6.
Stop on any error or unexpected identity.

After successful detection, for an approved SRAM diagnostic:

.. code-block:: powershell

   .\bin\openFPGALoader.exe -c tigard --freq 100k -m .\bin\fpga_ulx5m_gs_bringup.bit

The LED/PLL diagnostic should show D0-D5 on, D6 blinking and D7 off.
The JEDEC diagnostic shows ``1f 42 16`` using BTN1. Neither image is
the USB DFU bootloader.

For packaged SRAM diagnostics, commands and expected LED patterns, see
the `packaged image reference <https://github.com/gojimmypi-test/Hazard3-Doom/blob/f958b26d1672f7715f26b3132e63868e3d0ca43b/bin/README.md>`_. Use ``-m`` for
SRAM loading, never ``-f`` for these diagnostics. Verify execution, not
just transfer completion. For the SERV primary use ``test-primary``
in :doc:`serv-bootloader`.

Earlier laboratory results are retained in the
`archived test record <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/docs/hardware/ulx5m/bringup.rst>`_.
