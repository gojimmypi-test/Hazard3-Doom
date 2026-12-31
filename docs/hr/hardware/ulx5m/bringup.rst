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

JTAG detekcija i SRAM dijagnostika
----------------------------------

Slijedite :doc:`hardware-test-preflight` i raspored pinova u :doc:`index`.
SW1 ON/ON, JP1 prema odobrenoj konfiguraciji, Tigard na 1,8 V,
VTGT odspojen, zajednički GND. Isključite oba uređaja prije promjene spoja.

Samo detekcija, iz korijena repozitorija u Windows PowerShellu:

.. code-block:: powershell

   .\bin\openFPGALoader.exe -c tigard --freq 1000k --detect

U WSL-u koristite ``./bin/openFPGALoader.exe``; u izvornom Linuxu
koristite potvrđeni ``openFPGALoader``. Očekujte IDCODE ``0x20000001``,
IR duljine 6. Stanite kod pogreške ili neočekivanog identiteta.

Nakon uspješne detekcije, za odobreni SRAM test:

.. code-block:: powershell

   .\bin\openFPGALoader.exe -c tigard --freq 100k -m .\bin\fpga_ulx5m_gs_bringup.bit

LED/PLL dijagnostika treba prikazati D0-D5 uključene, D6 treperi i D7
ugašena. JEDEC dijagnostika prikazuje ``1f 42 16`` putem BTN1. Te slike
nisu USB DFU bootloader.

Za SRAM dijagnostičke slike, naredbe i očekivane LED uzorke pogledajte
`katalog priloženih slika <https://github.com/gojimmypi-test/Hazard3-Doom/blob/f958b26d1672f7715f26b3132e63868e3d0ca43b/bin/README.md>`_.
Za učitavanje u SRAM koristite ``-m``, nikada ``-f`` za dijagnostiku.
Provjerite izvođenje, ne samo završetak prijenosa.
Za SERV primar koristite ``test-primary`` u :doc:`serv-bootloader`.

Raniji laboratorijski zapisi sačuvani su u
`arhivi ispitivanja <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/docs/hardware/ulx5m/bringup.rst>`_
(na engleskom).
