GateMate razvoj i kvalifikacija
===============================

* :doc:`hardware-test-preflight` - spoj, napajanje i JTAG provjere.
* :doc:`serv-bootloader` - SPI pokretanje, USB DFU, instalacija i oporavak.
* :doc:`blank-evidence` - neovisni dokazi o praznom flashu.
* :doc:`por-probe` - POR_EN dijagnostika.
* :doc:`multiboot-v72` - tehnička referenca sekundarne rekonfiguracije.

Za reprodukciju priloženih slika pogledajte
`zapis SERV izdanja <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/bootloader-serv/ulx5m-gs-dfu-runtime.md#qualified-v005-release>`_
i ``bin/INVENTORY.sha256``. Uspješan test jedne slike ne kvalificira drugu;
vremenska analiza nakon usmjeravanja ne dokazuje USB usklađenost.

Raniji laboratorijski zapisi sačuvani su u
`arhivi ispitivanja <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/docs/hardware/ulx5m/bringup.rst>`_
(na engleskom).
