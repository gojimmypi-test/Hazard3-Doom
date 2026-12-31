Notes matérielles ULX5M-GS V005
================================

Ces notes concernent la carte Intergalaktik ULX5M-GS V005 équipée du FPGA
Cologne Chip GateMate CCGM1A1. Elles documentent les contraintes électriques
et les observations matérielles utiles au portage Hazard3-Doom en cours. Elles
ne remplacent ni le schéma de la carte ni la fiche technique du FPGA. Vérifiez
la révision de la carte assemblée avant de les appliquer à une autre unité.

.. warning:: La tension du banc EA dépasse les limites du GateMate

   Le fabricant de la carte ULX5M-GS a confirmé oralement que la carte V005
   examinée, alimentée par USB, utilise **3,3 V sur le banc EA du GateMate**.
   Il s'agit d'une configuration déclarée par le fabricant de la carte, et
   non d'une mesure indépendante de VDD_EA ou d'une validation par le fabricant
   du FPGA.

   La fiche Cologne Chip DS1001 (septembre 2026), tableau 4.5, indique une
   tension VDDIO maximale de fonctionnement de **2,7 V** pour les GPIO à
   terminaison simple. Le tableau 4.1 fixe la limite maximale absolue de
   VDDIO à **2,75 V**. Une alimentation VDD_EA à 3,3 V dépasse donc les deux
   limites. Un fonctionnement apparent des GPIO ou de l'USB ne prouve pas la
   conformité électrique. L'avis du fabricant de la carte selon lequel
   celle-ci devrait fonctionner ne remplace pas les limites du FPGA. La
   fiabilité et la durée de vie à 3,3 V ne sont pas qualifiées ici.

   Ne connectez pas de pilotes 3,3 V supplémentaires en supposant que le FPGA
   accepte 3,3 V. Ne modifiez pas les cavaliers d'alimentation ni les réglages
   des régulateurs sans vérifier le schéma V005 et tous les périphériques
   connectés à EA. Un convertisseur de niveaux sur les signaux ne suffit pas
   à corriger une **alimentation VDD_EA** hors spécification.

Guide rapide des modes de fonctionnement
----------------------------------------

.. figure:: ../../images/sw-settings.png
   :alt: Interrupteurs SW1 du module ULX5M-GS V005

   Interrupteurs SW1 du module ULX5M-GS V005.

Pour le primaire SERV seed 160 et le runtime USB fournis, installés sur V005 :

.. list-table::
   :header-rows: 1

   * - Mode
     - SW1
     - BTN2 au démarrage
     - Résultat attendu
   * - Développement JTAG
     - ON/ON
     - Selon l'application
     - Programmateur externe (p. ex. Tigard), sans démarrage SPI automatique.
   * - Mode utilisateur normal
     - OFF/OFF
     - Relâché
     - Application secondaire ; LED défilantes avec le runtime de référence.
       Révision USB 0100, GETSTATE 0 (appIDLE).
   * - Mode bootloader DFU
     - OFF/OFF
     - Maintenu avant la mise sous tension
     - Le primaire reste actif ; révision USB 0002, GETSTATE 2 (dfuIDLE).

Gardez JP1 (POR_EN) fermé pour la procédure de démarrage validée.
Modifiez SW1 uniquement hors tension. Pour un démarrage normal ou DFU à froid,
débranchez Tigard, Saleae et les autres sondes, attendez dix secondes avec
toutes les LED éteintes et utilisez uniquement l'USB natif du module.
En DFU, relâchez BTN2 lorsque D4 s'allume et D7 clignote.
Ensuite D0/D1/D4/D5/D6 sont allumées, D2/D3 éteintes et D7 clignote.
Les deux modes USB utilisent VID:PID 1D50:614B ; vérifiez la révision et
l'état, pas seulement les LED. Pour revenir au mode normal, redémarrez à
froid sans appuyer sur BTN2.

SW1 choisit la source de configuration matérielle ; BTN2 choisit le
comportement du firmware. La récupération par BTN2 exige un primaire
fonctionnel, mais pas de secondaire fonctionnel. JTAG permet de charger
un primaire DFU temporaire en SRAM ; le programme de maintenance FWPM
est réservé à la SRAM et ne doit jamais être installé en flash.
Le runtime USB permet DETACH vers le primaire ; le secondaire blinky
minimal ne le permet pas. Voir :doc:`serv-bootloader` pour les procédures
de démarrage et de programmation protégées.

Domaines de tension GPIO et éléments de preuve
-----------------------------------------------

Ne supposez pas que tous les bancs GPIO de l'ULX5M ont la même alimentation.
Le README du dépôt matériel annonce une tension GPIO par défaut de 1,8 V,
mais cela ne permet pas de déterminer la tension de chaque banc sur la carte
V005 effectivement testée.

.. list-table:: Tensions observées sur l'ULX5M-GS V005 (octobre 2026)
   :header-rows: 1
   :widths: 16 16 38 30

   * - Alimentation ou interface
     - Tension indiquée
     - Élément de preuve
     - Réserve
   * - ``VDD_EA`` (banc est EA)
     - 3,3 V
     - Confirmation orale du fabricant pour la carte alimentée par USB
     - Pas encore mesurée directement sur un point VDD_EA ; dépasse DS1001
   * - ``VDD_EB`` (banc est EB)
     - Environ 1,8 V
     - Mesure au multimètre rapportée sur la carte testée
     - Alimentation distincte de EA ; ne pas généraliser à toutes les cartes
   * - ``VDD_WA`` (banc configuration/JTAG)
     - 1,8 V sur le schéma V005
     - Le schéma JTAG relie ``VDD_WA`` à ``+1V8`` ; les broches de mode JTAG
       ont aussi été observées autour de 1,8 V
     - Tigard JTAG utilisé en logique 1,8 V ; pas de mesure directe à la bille
       d'alimentation du FPGA
   * - Autres bancs GPIO
     - Non déterminé ici
     - Vérifier le schéma de la révision et les régulateurs montés
     - Ne pas déduire 1,8 V ou 3,3 V des seules étiquettes de connecteurs

Pour les entrées asymétriques, DS1001 indique une plage de ``-0,4 V`` à
``VDDIO + 0,4 V`` (tableau 4.5). Sur un banc à 1,8 V, une entrée directe à
3,3 V est hors de cette plage. Vérifiez l'alimentation réelle et utilisez
une interface adaptée avant de connecter une logique externe. Pour les
périphériques 3,3 V, consultez le guide Cologne Chip UG1003 sur l'adaptation
de niveaux ; ses exemples supposent que l'alimentation du GateMate respecte
ses limites.

Connexion USB-C
---------------

Le périphérique USB utilise ces broches EA :

.. list-table:: Broches USB du portage ULX5M-GS
   :header-rows: 1
   :widths: 24 26 50

   * - Fonction
     - Signal GateMate
     - Remarque
   * - USB D+
     - ``IO_EA_A1``
     - Alimentation EA annoncée à 3,3 V ; ne pas en déduire la tension
       exacte sur la ligne D+
   * - USB D-
     - ``IO_EA_B1``
     - Partage le banc EA et sa tension VDDIO
   * - Commande de connexion USB
     - ``IO_EA_A2``
     - Commande la résistance de rappel USB

L'oscillateur de 25 MHz sert de référence à la PLL USB nominale de 48 MHz.
Le timing après routage, la fréquence de la PLL et l'intégrité du signal
sont des exigences distinctes. Un fonctionnement USB réussi ne prouve pas
la conformité électrique et ne qualifie pas l'alimentation EA annoncée
à 3,3 V.

JTAG et configuration
---------------------

Le schéma V005 relie les signaux JTAG du GateMate au connecteur Raspberry Pi
à 40 broches (GPIO12/16/20/21 ; broches physiques 32/36/38/40), avec des
résistances série de 200 ohms. Le banc de configuration/JTAG est ``WA``,
alimenté en 1,8 V sur le schéma. Le Tigard, alimenté séparément, est configuré
pour des E/S à 1,8 V ; laissez ``VTGT`` déconnecté et reliez les masses.

Les schémas V005 ``config.kicad_sch`` et ``cm4-gpio.kicad_sch`` routent le JTAG aux mêmes positions du connecteur Raspberry Pi que sur ULX4M-LD. R147-R150 sont indiquées comme montées. Certains supports CM5 utilisent par défaut une référence GPIO de 3,3 V ; vérifier et régler la signalisation compatible à 1,8 V avant le raccordement. Ne jamais piloter la banque JTAG de 1,8 V à 3,3 V.

La section 3.4.1 de DS1001 explique que la réinitialisation globale rétablit le JTAG et que la réaffectation de la banque de configuration aux E/S utilisateur le désactive. Le primaire fourni et FWPM se décodent avec ``GPIO.BANK_CFG 1``. Un TAP inaccessible après configuration est compatible avec cette réaffectation, mais une lecture de bits tous à un ne permet pas de la distinguer d'un défaut d'alimentation ou de câblage. Une réinitialisation TAP par TMS n'est pas une réinitialisation globale. Arrêter en cas d'échec et exiger une remise sous tension complète avant une nouvelle session autorisée.

Sur le schéma V005 (``docs/ulx5m-gs.pdf``, feuille 5, 2025-06-24), D1 (verte, U6/U7) mémorise CFG_DONE haut et D2 (rouge, U8) mémorise CFG_FAILED_N bas. Les deux bascules NAND partagent RST_N actif à l'état bas. Identifier OD1/OD2 par couleur et circuit, séparément des LED utilisateur. Elles peuvent mémoriser des événements distincts ; le tableau 3.3 de DS1001 écarte les impulsions d'échec courtes et met en garde sur CFG_DONE en mode utilisateur. L'historique des LED ne suffit pas à valider un transfert ni à diagnostiquer l'alimentation, les straps ou une alimentation parasite.

.. list-table:: Brochage JTAG sur le connecteur 40 broches
   :header-rows: 1

   * - Signal JTAG
     - GPIO Raspberry Pi
     - Broche physique
     - Résistance série
   * - TDI
     - GPIO12
     - 32
     - R147, 200 ohm
   * - TDO
     - GPIO16
     - 36
     - R148, 200 ohm
   * - TCK
     - GPIO20
     - 38
     - R149, 200 ohm
   * - TMS
     - GPIO21
     - 40
     - R150, 200 ohm
   * - GND
     - -
     - 34 / 39
     - -

Vérifiez la continuité et la tension réelle de la carte avant de brancher
Tigard. Ne branchez ni TRST ni un fil de reset non vérifié.

.. figure:: ../../images/ulx5m-gs-jtag.png
   :alt: Schéma de configuration et JTAG ULX5M-GS V005 indiquant 1,8 V

   Extrait du schéma configuration/JTAG V005. ``VDD_WA`` est relié à
   ``+1V8`` ; ``JTAG_TCK``, ``JTAG_TMS``, ``JTAG_TDI`` et ``JTAG_TDO``
   sont distincts des broches USB du banc EA.

La carte comporte également six pastilles JTAG sur la face avant. Leur
connecteur correspondant n'a pas été identifié avec certitude ; ne supposez
pas un pas standard de 0,1 pouce ni une empreinte SOP/SC70 à partir des
photographies. Vérifiez les dimensions exactes, l'ordre des broches, la
fixation mécanique et la masse avant de souder un adaptateur. Consultez
:doc:`hardware-test-preflight` pour les contrôles Tigard et
:doc:`../../troubleshooting` pour la récupération après démarrage à froid.

.. figure:: ../../images/ULX5M-GS-SW1-ON-ON.png
   :alt: SW1 en position ON/ON.

   SW1 en position ON/ON.

.. figure:: ../../images/ULX5M-GS-SW1-schematic-detail.png
   :alt: Détail du schéma de configuration SW1.

   Détail du schéma de configuration SW1.

.. figure:: ../../images/ULX5M-GS-config-set1.png
   :alt: Table de référence des modes de configuration GateMate.

   Table de référence des modes de configuration GateMate.

Flash de configuration et qualification
---------------------------------------

La V005 utilise une flash SPI AT25QL321 (JEDEC ``1f 42 16``, 4 Mio).
Le primaire SERV fourni commence à ``0x000000`` et le runtime USB à
``0x201000``. N'appliquez pas les dispositions de flash ou les commandes
de récupération ULX4M à l'ULX5M.

Le démarrage SPI persistant, le DFU par BTN2 et USB DETACH depuis le runtime
sont vérifiés sur une carte V005. L'installation guidée sur flash vierge
et la récupération après interruption d'écriture restent non qualifiées ;
ce n'est pas une qualification pour la production.
Voir :doc:`serv-bootloader` pour les procédures et le
`rapport de qualification USB <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/bootloader-serv/ULX5M-USB-RELIABILITY-20261230.md>`_ pour le périmètre et les limites des essais.

Sources et vérification des révisions
-------------------------------------

* `Dépôt matériel Intergalaktik ULX5M-GS
  <https://github.com/intergalaktik/ulx5m-gs>`_ - sources V005, schéma et
  indication de tension par défaut.
* `Cologne Chip DS1001, fiche technique GateMate FPGA
  <https://colognechip.com/docs/ds1001-gatemate1-datasheet-latest.pdf>`_ -
  septembre 2026 ; tableaux 4.1 et 4.5 (limites d'alimentation et des GPIO).
* `Guide de démarrage de la chaîne GateMate
  <https://colognechip.com/programmable-logic/gatemate/gatemate-toolchain-quickstart/>`_
* `Cologne Chip UG1001, section 7.6
  <https://www.colognechip.com/docs/ug1001-gatemate1-primitives-library-latest.pdf>`_
* `Recherche sur la surtension GPIO (ne définit pas les limites de fonctionnement sûres)
  <https://github.com/pu-cc/gm_gpio_ringosc>`_
* `Cologne Chip UG1003, guide d'interface avec les périphériques 3,3 V
  <https://www.colognechip.com/docs/ug1003-gatemate1-level-shifting-latest.pdf>`_
  - août 2025 ; section 1 et exemples d'interface.

Le fichier ``docs/ds1001-gatemate1-datasheet-latest.pdf`` présent dans le
dépôt est une copie de **janvier 2023**, malgré son nom. Les limites indiquées
ici ont été revérifiées dans la DS1001 du fabricant de **septembre 2026**.
Pour les limites en vigueur, consultez le lien du fabricant plutôt que de
supposer que la copie incluse est la dernière version.

Références techniques
---------------------

.. toctree::
   :maxdepth: 1

   serv-bootloader
   blank-evidence
   hardware-test-preflight
   por-probe

   bringup
   multiboot-v72
