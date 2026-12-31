Bootloader SERV de l'ULX5M-GS : installation, fonctionnement et récupération
============================================================================

Pour ULX5M-GS V005 uniquement. Le bootloader SERV fourni prend en charge
USB DFU et le démarrage automatique du secondaire. Le runtime à LED
défilantes n'est pas Doom. Avant les essais, voir :doc:`hardware-test-preflight`.

Première utilisation
--------------------

* Sur une carte avec le couple fourni déjà installé, suivre
  :doc:`index` et le démarrage normal ci-dessous. Le fonctionnement
  USB normal ne nécessite ni Tigard ni chaîne de compilation FPGA.
* Si le primaire manque, une installation ou récupération distincte
  autorisée avec Tigard est nécessaire. L'installation guidée sur flash
  vierge n'est pas encore qualifiée de bout en bout.
* Obtenir le dépôt et ses sous-modules épinglés selon
  :doc:`../../getting-started/quick-start`. Les images fournies ne
  nécessitent pas de compilation.
* Pour le développement Hazard3 sans sortie vidéo, voir les
  `scripts de build ULX5M <https://github.com/gojimmypi-test/Hazard3-Doom/blob/f958b26d1672f7715f26b3132e63868e3d0ca43b/scripts/README.md#build-scripts>`_.
  Il s'agit d'une cible applicative distincte du runtime fourni.

Configuration de l'hôte
-----------------------

Installer Python 3, PyUSB et un backend libusb compatible. Sous Ubuntu
natif, installer ``python3-usb``, ``libusb-1.0-0`` et ``usbutils``,
puis configurer les permissions USB. Inspecter les descripteurs :

.. code-block:: bash

   sudo apt install python3-usb libusb-1.0-0 usbutils
   lsusb -v -d 1d50:614b

Sous Windows, installer PyUSB pour Python natif (également utilisé par WSL1) :

.. code-block:: powershell

   py -3 -m pip install pyusb
   py -3 -c "import usb.core"

Conserver ``bin/libusb-1.0.dll`` dans le dépôt. Utiliser un pilote USB
compatible pour l'interface DFU ULX5M et ``bin/usbview.exe`` pour vérifier
le descripteur réel, plutôt que le nom Windows mis en cache. Pour Tigard
sous Windows, l'interface 1 utilise libusbK pour JTAG ; l'interface 0
conserve le pilote FTDI UART. Ne pas modifier les autres interfaces.

Bootloader et runtime fournis
-----------------------------

Les images fournies pour l'ULX5M-GS V005 utilisent le seed 160 et OSS CAD
Suite ``2026-12-05`` :

.. list-table:: Images FPGA fournies
   :header-rows: 1
   :widths: 45 20 35

   * - Fichier
     - Début flash
     - Rôle
   * - ``bin/fpga_ulx5m_gs_bootloader.bit``
     - ``0x000000``
     - Bootloader USB DFU, USB ``0002``, 421539 octets
   * - ``bin/fpga_ulx5m_gs_runtime.bit``
     - ``0x201000``
     - Application runtime USB, révision ``0100``, 340730 octets
   * - ``bin/fpga_ulx5m_gs_FWPM-SRAM-ONLY.bit``
     - SRAM
     - Programme de maintenance en SRAM uniquement, USB ``0003``, 361610 B
   * - ``bin/fpga_ulx5m_gs_blinky.bit``
     - ``0x201000``
     - Diagnostic secondaire minimal, sans USB DETACH

Le primaire et le runtime correspondent aux fichiers de compilation
``bootloader/top_ulx5m_gs_bootloader-PACK-ONLY.bit`` et
``runtime-secondary/top_ulx5m_gs_runtime_secondary-SOURCE-CANDIDATE.bit``
dans ``bootloader-serv/build-ulx5m-gs/``. Voir ``bin/README.md`` et
``bin/INVENTORY.sha256`` pour les empreintes exactes. Ne pas intervertir
les images primaire et secondaire.

Utiliser ``scripts/factory-install-ulx5m-bootloader.py`` pour l'installation
protégée. Par défaut, le script vérifie les empreintes de référence et les
entrées d'inventaire des deux images fournies. L'option ``--from-build``
sélectionne les deux images compilées et qualifiées localement. Les deux
modes exigent les contrôles matériels, les sauvegardes et des autorisations
d'écriture distinctes.

Ne jamais installer le programme de maintenance SRAM en flash. Garder
JP1 (POR_EN) fermé pour le démarrage à froid validé.
Pour le démarrage SPI autonome, couper le courant, débrancher physiquement
Tigard, Saleae et les autres sondes, puis attendre dix secondes avec toutes
les LED éteintes. Alimenter uniquement par USB natif.

Organisation de la flash et identification USB
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

La flash AT25QL321 de 4 Mio possède des secteurs d'effacement de 4 Kio
et des pages d'écriture de 256 octets.

.. list-table::
   :header-rows: 1

   * - Plage flash (inclusive)
     - Taille
     - Utilisation
   * - ``0x000000..0x07FFFF``
     - 512 Kio
     - Bootloader primaire
   * - ``0x080000..0x1FFFFF``
     - 1,5 Mio
     - Contenu existant réservé ; conserver
   * - ``0x200000..0x200FFF``
     - 4 Kio
     - Secteur candidat/métadonnées réservé ; conserver
   * - ``0x201000..0x3FFFFF``
     - 2 093 056 octets
     - Application secondaire

Il s'agit de protections d'adresses logicielles, non de protections
matérielles en écriture. L'outil de mise à jour du secondaire ne permet
pas de choisir une adresse flash arbitraire. Le primaire utilise le
processeur SERV RV32I, pas le processeur applicatif Hazard3.

Le primaire et le runtime partagent VID:PID ``1D50:614B``, mais utilisent
respectivement les protocoles d'interface DFU 2 et 1. La révision ``0002``
identifie le primaire, ``0100`` le runtime et ``0003`` l'image FWPM réservée
à la SRAM. Le profil STATUS du primaire actuel est ``FWTF``, et non un
numéro de version ou une empreinte unique.

Démarrage normal
~~~~~~~~~~~~~~~~

Hors tension, débrancher Tigard, Saleae et les autres sondes.
Placer SW1 sur OFF/OFF, attendre dix secondes avec toutes les LED éteintes,
puis connecter le câble USB du module sans appuyer sur BTN2.
Avec le runtime fourni, les LED défilent ; la révision USB est ``0100``
et GETSTATE 0 (appIDLE).

Un primaire non réclamé peut apparaître brièvement en révision
``0002`` avant le runtime (fenêtre de réclamation d'environ 11 secondes).
Pour maintenir le primaire détecté en DFU, utiliser la commande
``claim`` du script ; elle vérifie dfuIDLE sans écrire la flash.

.. code-block:: bash

   python3 scripts/factory-install-ulx5m-bootloader.py claim

Entrer en mode DFU avec BTN2
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Cette récupération nécessite le bootloader USB DFU installé, mais
pas un secondaire fonctionnel.

#. Couper toute alimentation et débrancher les sondes de l'ULX5M.
#. Placer les deux interrupteurs SW1 sur OFF/OFF hors tension.
#. Attendre dix secondes avec toutes les LED éteintes.
#. Maintenir BTN2 enfoncé.
#. Reconnecter le câble USB du module en maintenant BTN2.
#. Attendre que D4 s'allume et que D7 clignote, puis relâcher BTN2.

D0/D1/D4/D5/D6 doivent être allumées, D2/D3 éteintes et D7 clignotante,
sans LED défilantes. Vérifier le VID:PID USB ``1D50:614B``, révision
``0002`` et GETSTATE 2 (dfuIDLE).
D7 seule ne prouve pas la communication USB. Si l'état attendu est absent,
arrêter sans programmer la flash. Pour revenir au runtime, redémarrer
à froid sans BTN2.

Pendant l'exécution du primaire, D7 indique l'activité, D6 le
verrouillage PLL, D5 la sélection mémorisée, D4 le mode DFU, D3 le mode
normal, D2 l'état instantané de BTN2 et D0/D1 l'état du firmware.
D3 ne prouve pas l'exécution du secondaire et D6 ne mesure pas la fréquence
PLL. Appuyer sur BTN2 après la sélection au démarrage n'active pas DFU.

Entrer en mode DFU uniquement par USB
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Avec SW1 OFF/OFF, démarrer à froid sans BTN2 et attendre les LED défilantes.
Il s'agit du mode runtime, pas du mode DFU. Depuis la racine du dépôt sous WSL :

.. code-block:: bash

   python3 scripts/factory-install-ulx5m-bootloader.py enter-dfu --verbose && \
       sleep 20 && \
       python3 scripts/factory-install-ulx5m-bootloader.py claim

Ces deux opérations ne programment pas la flash. L'hôte envoie DETACH une
seule fois, redétecte la révision ``0002`` sur le même port USB physique et
maintient le primaire en ``dfuIDLE``. WSL appelle Python natif Windows.
Le primaire reste en DFU après claim ; redémarrer à froid sans BTN2 avant
chaque nouvel essai. Le blinky minimal exige la récupération par BTN2,
car il ne permet pas le retour DFU par USB seul.

Sous Windows PowerShell natif, utiliser ``py -3`` au lieu de ``python3`` :

.. code-block:: powershell

   py -3 .\scripts\factory-install-ulx5m-bootloader.py enter-dfu --verbose
   if ($LASTEXITCODE -ne 0) { throw "DFU entry failed" }
   Start-Sleep -Seconds 20
   py -3 .\scripts\factory-install-ulx5m-bootloader.py claim

Un simple ``dfu-util -e`` ne réclame pas le primaire, qui peut revenir
au runtime. Ne pas utiliser ``dfu-util -D`` ni les procédures de téléchargement
WebUSB ULX4M pour programmer le secondaire ULX5M.

Installation protégée du bootloader et du runtime
-------------------------------------------------

.. warning:: Programmation persistante de la mémoire flash.

   La qualification matérielle de bout en bout de cette procédure reste à faire.
   Toute écriture persistante exige une autorisation distincte.

   Réservée à une ULX5M-GS V005. Une flash neuve ou effacée et un primaire
   GateMate existant, avec ou sans secondaire à ``0x201000``, sont pris en
   charge. Un contenu primaire non vide et non reconnu nécessite une
   analyse de récupération distincte. Aucun bootloader ni blinky préalable
   n'est nécessaire.

Utiliser Tigard en logique 1,8 V, masse commune, VTGT déconnecté
(:doc:`index`). Installer Python 3 et PyUSB. Utiliser la version Windows personnalisée et qualifiée d’openFPGALoader
avec PyUSB et la DLL libusb du dépôt, ou openFPGALoader v1.2.0 validé et
les permissions USB sous Linux natif. Sous WSL, conserver le dépôt sur un
lecteur Windows (par exemple ``/mnt/c``) ; les accès USB et JTAG sont
confiés à Windows. L'installation des images fournies sous Windows natif
ne nécessite pas WSL, mais exige également une qualification matérielle.

Depuis la racine du dépôt, la commande par défaut vérifie les deux images
hors ligne. Seule la commande explicite ``install`` lance l'installation.

**Ubuntu sous WSL (Bash)**

.. code-block:: bash

   cd /mnt/c/workspace/Hazard3-Doom
   python3 scripts/factory-install-ulx5m-bootloader.py

Pour inspecter la flash sans écriture (SRAM volatile et lectures seules) :

.. code-block:: bash

   python3 scripts/factory-install-ulx5m-bootloader.py test-factory-flash

Pour une installation explicitement autorisée :

.. code-block:: bash

   python3 scripts/factory-install-ulx5m-bootloader.py install

**Windows PowerShell (images fournies)**

.. code-block:: powershell

   cd C:\workspace\Hazard3-Doom
   py -3 .\scripts\factory-install-ulx5m-bootloader.py preflight

L'équivalent Windows de l'installation guidée est
``py -3 .\scripts\factory-install-ulx5m-bootloader.py install``.
Sous Linux natif, utiliser les mêmes commandes Python que sous WSL,
depuis le dépôt local.

Pour les développeurs, utiliser ``build --seed 160`` sous WSL ou Linux
natif pour compiler et qualifier les deux images, puis
``install --from-build`` pour les sélectionner. Cette option s'applique
également aux étapes individuelles qui utilisent les images. Un reçu
manquant ou périmé arrête la qualification. Ne pas régénérer l'inventaire
pour contourner une différence d'empreinte.

Suivre les instructions d'alimentation, SW1 et BTN2. Aucun périphérique
USB ULX5M correspondant ne doit être présent avant le chargement SRAM.
Confirmer ``PRIMARY-RUNNING`` uniquement si D4 s'allume et D7 clignote ;
sinon appuyer sur Entrée pour annuler. Les voyants de configuration et la
fin du transfert ne prouvent pas l'exécution. Le primaire est maintenu en
DFU et les 4 Mio sont lus par SPI via USB natif. Pour la lecture JTAG à
froid, laisser SW1 ON/ON ; les LED utilisateur peuvent rester éteintes.
Six lectures JTAG identiques de 4 Kio et l'identifiant JEDEC
AT25QL321 ``1F 42 16`` sont contrôlés avant l'autorisation du primaire.
Deux sauvegardes JTAG intégrales doivent correspondre à la lecture SPI
native indépendante, même pour une flash entièrement effacée. Chaque bloc
de 128 Kio est comparé immédiatement ; toute différence ou erreur du
programmeur arrête l'opération. Conserver les journaux ``jtag.log`` des
transferts SRAM et flash dans ``factory-sram-*``, ``factory-jtag-probe-*``
et ``flash-install-*``. Seule la
partition primaire de 512 Kio est écrite, puis toute la flash est comparée
au contenu attendu. Le secondaire est mis à jour par USB DFU natif à
``0x201000``, avec une autorisation distincte liée au SHA-256 et une
comparaison intégrale de la flash avant et après la mise à jour. Les
secteurs non concernés restent inchangés ; les octets inutilisés du dernier
secteur effacé doivent rester à ``0xFF``. La mise à jour n'est pas atomique.
Le test final démarre le runtime à froid, vérifie le retour par USB et le
maintien en DFU pendant 20 secondes.

Utiliser ``--help`` pour les étapes séparées : ``test-primary``,
``test-jtag-flash`` (primaire GateMate existant), ``test-factory-flash``,
``install-primary``, ``resume-primary`` avec le SHA-256 précédemment testé
en SRAM sur la même carte (répète les tests SRAM et les comparaisons), ``install-secondary``,
``test-return``, ``enter-dfu`` et ``claim``. Conserver les sessions de
récupération ``bootloader-serv/build-ulx5m-gs/flash-install-*``,
``factory-native-*`` et ``factory-secondary-*`` dans le même dossier de
compilation et les copier hors de ce dossier avant tout nettoyage. En cas
d'échec, arrêter : aucune nouvelle tentative ni restauration automatique
n'est effectuée par l'installateur. La récupération exige une analyse et
une autorisation séparées. Ne pas utiliser Python -O.

Essai SRAM volatile
~~~~~~~~~~~~~~~~~~~

Pour un essai du primaire JTAG/USB sans écriture, utiliser :

.. code-block:: bash

   python3 scripts/factory-install-ulx5m-bootloader.py test-primary

L'essai guidé sélectionne SW1 ON/ON, alimente ULX5M avant Tigard, vérifie
l'IDCODE JTAG ``0x20000001`` et charge le primaire uniquement en SRAM.
Maintenir BTN2 avant le chargement jusqu'à D4 allumée et D7 clignotante.
Suivre les invites ; la réclamation USB et son maintien vérifient
l'exécution. Revenir au démarrage SPI hors tension, sondes débranchées et
SW1 OFF/OFF. Le chargement SRAM n'est pas une installation persistante.

Mise à jour du secondaire uniquement
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Si un primaire compatible est déjà installé, ne pas le remplacer pour
mettre à jour le runtime. Après le contrôle hors ligne et avec des
sauvegardes vérifiées, utiliser l'étape protégée :

.. code-block:: bash

   python3 scripts/factory-install-ulx5m-bootloader.py install-secondary && \
       python3 scripts/factory-install-ulx5m-bootloader.py test-return

La première opération exige une autorisation liée à l'empreinte et une
vérification intégrale de la flash. Exécuter la seconde uniquement après
une mise à jour réussie ; elle laisse la carte en DFU primaire.
Pour revenir au runtime, démarrer à froid sans BTN2. La mise à jour
ne résiste pas à une interruption d'alimentation.

Amorçage hybride sur flash effacée
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Cette procédure distincte n'est pas encore qualifiée sur matériel.
Ne jamais effacer une carte fonctionnelle pour la tester. Utiliser
``install`` si le chargement SRAM fonctionne. Sur une carte provisionnée,
utiliser ``enter-dfu``, ``claim`` et les étapes de maintenance USB.

#. Exécuter ``preflight`` hors ligne ; sur la carte vierge désignée, régler
   SW1 sur ON/ON hors tension et utiliser Tigard avec le programmeur
   openFPGALoader indiqué dans ``scripts/openfpgaloader_defaults.py``.
#. Exécuter ``factory-install-ulx5m-bootloader.py bootstrap-blank``.
   Le script vérifie l'image, le JTAG, le JEDEC et la géométrie AT25QL321
   (64 secteurs, 4 Mio), et conserve deux lectures intégrales identiques
   à FF. Ces lectures seules ne prouvent pas l'alignement des bits.
   Garder la même carte ; tout contenu non vierge ou échec arrête l'opération.
#. Autoriser ``WRITE-BLANK-ULX5M-PRIMARY-512K`` uniquement sur la carte
   désignée. Seuls 512 Kio du primaire sont écrits ; pas d'effacement
   global ni de changement de protection. Le script compare toute la
   relecture JTAG. Toute différence arrête le processus.
#. Exécuter ``finish-bootstrap --bootstrap-session <session> --verify-only``
   avec le même script. Régler SW1 OFF/OFF hors tension, laisser Tigard
   hors tension et démarrer avec BTN2 maintenu. Le lecteur USB SPI natif
   vérifie l'identité, le JEDEC et les 4 Mio, sans écrire le runtime.
#. Après validation, répéter ``finish-bootstrap`` avec la même session
   sans ``--verify-only``. Une nouvelle vérification précède l'autorisation
   distincte ``REPLACE-SECONDARY-0x201000``. Exécuter ``test-return``
   pour vérifier le démarrage du runtime et le retour USB en DFU.

En cas d'échec, conserver la session et arrêter sans recommencer.
Les deux étapes utilisent les images fournies.

Inspection USB sous Windows
---------------------------

Dans Windows PowerShell, inspecter le périphérique et la description signalée par le bus :

.. code-block:: powershell

   $dev = Get-PnpDevice -PresentOnly |
       Where-Object { $_.InstanceId -match 'VID_1D50&PID_614B' }
   $dev | Format-List Status, Class, FriendlyName, InstanceId
   $dev | ForEach-Object {
       Get-PnpDeviceProperty -InstanceId $_.InstanceId |
           Where-Object { $_.KeyName -match 'BusReportedDeviceDesc|DeviceDesc' } |
           Format-Table KeyName, Data -AutoSize
   }

USBView peut afficher ``No open pipes`` car DFU utilise EP0 sans autres points de terminaison. Il peut aussi confondre le descripteur fonctionnel DFU (type ``0x21``) avec un descripteur HID et afficher des octets étrangers comme entrées HID. Ces messages seuls ne prouvent pas un descripteur corrompu ; ne pas modifier le firmware ou les pilotes uniquement pour les supprimer. Vérifier la révision USB réelle et GETSTATE. Si plusieurs périphériques partagent VID:PID, identifier d'abord le périphérique physique.

Maintenance et dépannage
-------------------------

* Avec le primaire maintenu en DFU, utiliser les
  `procédures de maintenance USB en lecture seule <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/scripts/README.md#ulx5m-native-usb-maintenance-read-only>`_
  pour vérifier le JEDEC et sauvegarder la flash.
  Pour remplacer le primaire, utiliser l'
  `installation primaire USB protégée <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/scripts/README.md#guarded-native-usb-primary-installation>`_ ;
  ne jamais installer FWPM en flash.
* Si l'USB ne s'énumère pas, vérifier SW1, BTN2, JP1, les LED et le port
  physique. Vérifier la révision et l'état USB plutôt que le nom Windows.
  WSL1 exige l'accès USB natif Windows.
* Si la détection JTAG échoue, suivre :doc:`hardware-test-preflight`.
  Le FPGA configuré peut prendre possession du banc de configuration,
  désactivant JTAG. Couper toute alimentation avant une autre session
  autorisée ; ne pas répéter une détection ou un chargement échoué.
* En cas d'échec d'écriture, conserver les sauvegardes et journaux.
  Ne pas supposer de restauration automatique ni recommencer une écriture.
  BTN2 exige un primaire fonctionnel.

Référence du protocole pour développeurs
----------------------------------------

La requête fournisseur STATUS (``0x5D``, IN), propre au projet, renvoie 24 octets : un profil ASCII de quatre octets, puis cinq valeurs 32 bits en petit-boutiste (phase, longueur attendue, CRC32 attendu, nombre d'octets reçus, erreur). ``FWTF`` identifie le profil d'image complète, non une compilation unique ni le contenu de la flash secondaire. ``FWTN`` est restreint ; ``FWPM`` est l'outil de maintenance réservé à la SRAM.

Pour FWTF, l'outil hôte protégé utilise ARM (``0x5C``), des blocs DNLOAD de classe ordonnés de 64 octets et FINISH (``0x5E``). Phases : 0 désarmé, 1 armé, 4 vérification, 2 vérifié, 3 échec. L'acceptation de FINISH ne suffit pas : exiger la phase 2 sans erreur et une relecture indépendante. SHA-256 établit l'égalité des octets, non l'authenticité. ``dfu-util -D`` ne remplace pas le processus protégé.

Le descripteur fonctionnel DFU de FWTF annonce ``bmAttributes = 0x09``, ``wDetachTimeOut = 0``, ``wTransferSize = 64`` et ``bcdDFUVersion = 0x0110``. Ces valeurs ne s'appliquent pas à tous les profils. Consulter les sources ci-dessous plutôt que d'envoyer des requêtes d'écriture brutes.

* `Diagnostic JEDEC en lecture seule <https://github.com/gojimmypi-test/Hazard3-Doom/blob/75116fb6bc0b251402b62b6e0c70d1b6653994d3/bootloader/README_ULX5M_FLASH_JEDEC.md>`_
* `Diagnostic de lecture du contenu SPI <https://github.com/gojimmypi-test/Hazard3-Doom/blob/75116fb6bc0b251402b62b6e0c70d1b6653994d3/bootloader/README_ULX5M_FLASH_DATA.md>`_
* `Sauvegarde flash JTAG et diagnostics SRAM <https://github.com/gojimmypi-test/Hazard3-Doom/blob/75116fb6bc0b251402b62b6e0c70d1b6653994d3/bootloader/README_ULX5M_FLASH_BACKUP.md>`_
* `Implémentation hôte du protocole DFU protégé <https://github.com/gojimmypi-test/Hazard3-Doom/blob/75116fb6bc0b251402b62b6e0c70d1b6653994d3/bootloader-serv/tests/ulx5m_dfu_update.py>`_
* `Descripteurs USB du primaire <https://github.com/gojimmypi-test/Hazard3-Doom/blob/75116fb6bc0b251402b62b6e0c70d1b6653994d3/bootloader-serv/fw/usb_desc_ulx5m.c>`_
* `Génération et qualification de la ROM de retour du runtime <https://github.com/gojimmypi-test/Hazard3-Doom/blob/75116fb6bc0b251402b62b6e0c70d1b6653994d3/bootloader-serv/tests/ulx5m_runtime.py>`_

Qualification et références techniques
--------------------------------------

Le démarrage persistant du runtime, le DFU par BTN2, USB DETACH et les
essais USB en lecture seule ont réussi sur une carte V005. Cela ne qualifie
pas la fiabilité en production, la PLL et le reset indépendamment,
l'installation sur flash vierge ou la récupération après interruption
d'écriture. Voir le `dossier de version <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/bootloader-serv/ulx5m-gs-dfu-runtime.md#qualified-v005-release>`_ et le
`rapport de qualification USB <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/bootloader-serv/ULX5M-USB-RELIABILITY-20261230.md>`_ pour les empreintes,
conditions et résultats.

* `Source TinyDFU ULX5M (référence amont, pas une procédure d'installation SERV)
  <https://github.com/pu-cc/tinydfu-bootloader/tree/master/boards/ulx5m>`_
* `Source Microsoft USBView (DisplayHidDescriptor ; diagnostic des descripteurs côté hôte)
  <https://github.com/microsoft/Windows-driver-samples/blob/main/usb/usbview/display.c>`_
* :doc:`index` - matériel, modes de fonctionnement et limites électriques.
* :doc:`blank-evidence` - preuves requises pour la flash vierge.
* `Référence technique archivée <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/docs/fr/hardware/ulx5m/serv-bootloader.rst>`_ - procédures
  des anciennes images et diagnostics de développement, non applicables
  aux images fournies.
