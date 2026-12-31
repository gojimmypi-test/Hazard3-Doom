Reconfiguration secondaire GateMate
===================================

Le bootloader SERV fourni charge l'application secondaire depuis la flash
SPI à l'adresse ``0x201000``. Pour le démarrage, le mode USB DFU et la
récupération, voir :doc:`serv-bootloader`.

Les détails du protocole RECFG, les comparaisons de routage et les
empreintes des anciennes images sont disponibles dans la
`référence technique archivée <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/docs/fr/hardware/ulx5m/multiboot-v72.rst>`_.
Ces images ne sont pas nécessaires au fonctionnement du bootloader fourni.
