Développement et qualification GateMate
=======================================

* :doc:`hardware-test-preflight` - branchements, alimentation et contrôles JTAG.
* :doc:`serv-bootloader` - démarrage SPI, USB DFU, installation et récupération.
* :doc:`blank-evidence` - preuves indépendantes pour la flash vierge.
* :doc:`por-probe` - diagnostic POR_EN.
* :doc:`multiboot-v72` - référence technique de reconfiguration secondaire.

Pour reproduire les images fournies, consulter le
`dossier de version SERV <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/bootloader-serv/ulx5m-gs-dfu-runtime.md#qualified-v005-release>`_
et ``bin/INVENTORY.sha256``. Un test réussi pour une image ne qualifie pas
une autre image ; le timing après routage ne prouve pas la conformité USB.

Les relevés de laboratoire antérieurs sont conservés dans le
`dossier d'essais archivé <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/docs/hardware/ulx5m/bringup.rst>`_
(en anglais).
