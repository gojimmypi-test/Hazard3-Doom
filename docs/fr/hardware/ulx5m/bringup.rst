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

Détection JTAG et diagnostic SRAM
---------------------------------

Suivre :doc:`hardware-test-preflight` et le brochage de :doc:`index`.
SW1 ON/ON, JP1 selon la configuration approuvée, Tigard à 1,8 V,
VTGT déconnecté, masse commune. Éteindre les deux appareils avant toute
modification des branchements.

Détection seule, depuis la racine du dépôt sous Windows PowerShell :

.. code-block:: powershell

   .\bin\openFPGALoader.exe -c tigard --freq 1000k --detect

Sous WSL utiliser ``./bin/openFPGALoader.exe`` ; sous Linux natif utiliser
``openFPGALoader`` validé. Attendre l'IDCODE ``0x20000001``, IR de 6 bits.
Arrêter sur toute erreur ou identité inattendue.

Après une détection réussie, pour un essai SRAM autorisé :

.. code-block:: powershell

   .\bin\openFPGALoader.exe -c tigard --freq 100k -m .\bin\fpga_ulx5m_gs_bringup.bit

Le diagnostic LED/PLL doit afficher D0-D5 allumées, D6 clignotante et
D7 éteinte. Le diagnostic JEDEC affiche ``1f 42 16`` via BTN1. Ces images
ne sont pas le bootloader USB DFU.

Pour les images de diagnostic SRAM, les commandes et les motifs LED
attendus, voir le `catalogue des images fournies <https://github.com/gojimmypi-test/Hazard3-Doom/blob/f958b26d1672f7715f26b3132e63868e3d0ca43b/bin/README.md>`_.
Utiliser ``-m`` pour charger en SRAM, jamais ``-f`` pour les diagnostics.
Vérifier l'exécution, pas seulement la fin du transfert.
Pour le primaire SERV, utiliser ``test-primary`` dans :doc:`serv-bootloader`.

Les relevés de laboratoire antérieurs sont conservés dans le
`dossier d'essais archivé <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/docs/hardware/ulx5m/bringup.rst>`_
(en anglais).
