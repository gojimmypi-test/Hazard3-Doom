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

Earlier laboratory results are retained in the
`archived test record <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/docs/hardware/ulx5m/bringup.rst>`_.
