GateMate secondary configuration
================================

The packaged SERV bootloader loads the secondary application from SPI
flash at ``0x201000``. For startup, USB DFU and recovery, see
:doc:`serv-bootloader`.

The RECFG protocol details, routing comparisons and earlier image
fingerprints are available in the
`archived technical reference <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/docs/hardware/ulx5m/multiboot-v72.rst>`_.
Those images are not required to operate the packaged bootloader.
