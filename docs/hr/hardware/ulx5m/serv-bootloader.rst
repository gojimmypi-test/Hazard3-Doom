ULX5M-GS SERV bootloader: instalacija, rad i oporavak
=====================================================

Samo za ULX5M-GS V005. Priloženi SERV bootloader podržava USB DFU i
automatsko pokretanje sekundarne slike. Runtime s pomičnim LED uzorkom
nije Doom. Prije ispitivanja pogledajte :doc:`hardware-test-preflight`.

Prva uporaba
-------------

* Na pločici s već instaliranim priloženim parom slijedite
  :doc:`index` i postupak normalnog pokretanja u nastavku. Za normalni
  USB rad nisu potrebni Tigard ni FPGA razvojni alati.
* Ako primarna slika nedostaje, potrebna je zasebno odobrena instalacija
  ili oporavak putem Tigarda. Vođena instalacija na prazan flash još
  nije cjelovito kvalificirana.
* Preuzmite repozitorij i njegove prikvačene podmodule prema
  :doc:`../../getting-started/quick-start`. Priložene slike ne treba graditi.
* Za razvoj Hazard3 bez videoprikaza pogledajte
  `ULX5M skripte za izgradnju <https://github.com/gojimmypi-test/Hazard3-Doom/blob/f958b26d1672f7715f26b3132e63868e3d0ca43b/scripts/README.md#build-scripts>`_.
  To je aplikacijska ciljna konfiguracija odvojena od priloženog runtimea.

Priprema računala
-----------------

Instalirajte Python 3, PyUSB i kompatibilni libusb. U izvornom Ubuntuu
instalirajte ``python3-usb``, ``libusb-1.0-0`` i ``usbutils``, pa
postavite USB dozvole. Pregledajte deskriptore:

.. code-block:: bash

   sudo apt install python3-usb libusb-1.0-0 usbutils
   lsusb -v -d 1d50:614b

U Windowsu instalirajte PyUSB za izvorni Python (koristi ga i WSL1):

.. code-block:: powershell

   py -3 -m pip install pyusb
   py -3 -c "import usb.core"

Zadržite ``bin/libusb-1.0.dll`` u repozitoriju. Koristite kompatibilni
USB upravljački program za ULX5M DFU sučelje i ``bin/usbview.exe`` za
provjeru stvarnog deskriptora, ne predmemoriranog naziva u Windowsu.
Za Tigard u Windowsu sučelje 1 koristi libusbK za JTAG, a sučelje 0
zadržava FTDI UART upravljački program. Ne mijenjajte druga sučelja.

Priloženi bootloader i runtime
------------------------------

Priložene slike za ULX5M-GS V005 koriste sjeme 160 i OSS CAD Suite
``2026-12-05``:

.. list-table:: Priložene FPGA slike
   :header-rows: 1
   :widths: 45 20 35

   * - Datoteka
     - Početak flasha
     - Namjena
   * - ``bin/fpga_ulx5m_gs_bootloader.bit``
     - ``0x000000``
     - USB DFU bootloader, USB revizija ``0002``, 421539 bajtova
   * - ``bin/fpga_ulx5m_gs_runtime.bit``
     - ``0x201000``
     - USB runtime aplikacija, revizija ``0100``, 340730 bajtova
   * - ``bin/fpga_ulx5m_gs_FWPM-SRAM-ONLY.bit``
     - SRAM
     - Program za održavanje samo u SRAM-u, USB ``0003``, 361610 B
   * - ``bin/fpga_ulx5m_gs_blinky.bit``
     - ``0x201000``
     - Minimalna sekundarna dijagnostika, bez USB DETACH

Primar i runtime odgovaraju izlaznim datotekama kompilacije
``bootloader/top_ulx5m_gs_bootloader-PACK-ONLY.bit`` i
``runtime-secondary/top_ulx5m_gs_runtime_secondary-SOURCE-CANDIDATE.bit``
u direktoriju ``bootloader-serv/build-ulx5m-gs/``. Točne sažetke potražiti u
``bin/README.md`` i ``bin/INVENTORY.sha256``. Ne zamjenjivati primarnu i
sekundarnu sliku.

Koristiti ``scripts/factory-install-ulx5m-bootloader.py`` za zaštićenu
instalaciju. Skripta prema zadanim postavkama provjerava referentne SHA-256
vrijednosti i zapise inventara obje priložene slike. Opcija ``--from-build``
odabire obje lokalno kompilirane i kvalificirane slike. Oba načina
zahtijevaju provjere hardvera, sigurnosne kopije i zasebna odobrenja pisanja.

Nikada ne upisujte program za održavanje SRAM-a u flash. Ostavite JP1
(POR_EN) zatvoren za provjereni hladni start. Za samostalno SPI
pokretanje isključite napajanje i fizički odspojite Tigard, Saleae i ostale
sonde. Pričekajte deset sekundi dok su sve LED diode ugašene. Koristite
samo izvorni USB priključak modula.

Raspored flasha i USB identifikacija
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

AT25QL321 flash od 4 MiB ima sektore brisanja od 4 KiB i stranice
pisanja od 256 bajtova.

.. list-table::
   :header-rows: 1

   * - Raspon flasha (uključivo)
     - Veličina
     - Namjena
   * - ``0x000000..0x07FFFF``
     - 512 KiB
     - Primarni bootloader
   * - ``0x080000..0x1FFFFF``
     - 1,5 MiB
     - Rezervirani postojeći sadržaj; sačuvati
   * - ``0x200000..0x200FFF``
     - 4 KiB
     - Rezervirani sektor kandidata/metapodataka; sačuvati
   * - ``0x201000..0x3FFFFF``
     - 2 093 056 bajtova
     - Sekundarna aplikacija

To su softverske granice adresa, a ne hardverska zaštita od upisa.
Alat za ažuriranje sekundarne slike ne omogućuje proizvoljne flash
adrese. Primarna slika koristi SERV RV32I jezgru, a ne aplikacijsku
Hazard3 jezgru.

Primar i runtime dijele VID:PID ``1D50:614B``, ali koriste protokole
DFU sučelja 2 odnosno 1. Revizija ``0002`` označava primar, ``0100``
runtime, a ``0003`` FWPM namijenjen samo SRAM-u. STATUS profil trenutnog
primara je ``FWTF``, a ne jedinstvena verzija ili kontrolna vrijednost.

Normalno pokretanje
~~~~~~~~~~~~~~~~~~~

Uz isključeno napajanje odspojite Tigard, Saleae i ostale sonde.
Postavite SW1 na OFF/OFF, pričekajte deset sekundi dok su sve LED diode
ugašene, zatim spojite USB kabel modula bez pritiskanja BTN2.
Uz priloženi runtime očekuje se pomični LED uzorak, USB revizija
``0100`` i GETSTATE 0 (appIDLE).

Nezadržani primar može se nakratko pojaviti kao revizija ``0002``
prije runtimea (prozor za USB zahtjev oko 11 sekundi). Za zadržavanje
enumeriranog primara u DFU-u koristite naredbu ``claim``; ona provjerava
dfuIDLE bez upisa u flash.

.. code-block:: bash

   python3 scripts/factory-install-ulx5m-bootloader.py claim

Ulazak u DFU pomoću BTN2
~~~~~~~~~~~~~~~~~~~~~~~~

Ovaj postupak oporavka zahtijeva instalirani USB DFU bootloader,
ali ne zahtijeva funkcionalni sekundar.

#. Odspojite napajanje i sve ispitne sonde s ULX5M.
#. Postavite oba prekidača SW1 na OFF/OFF uz isključeno napajanje.
#. Pričekajte deset sekundi dok su sve LED diode ugašene.
#. Pritisnite i držite BTN2.
#. Ponovno spojite USB kabel modula dok držite BTN2.
#. Pričekajte da D4 zasvijetli i D7 treperi, zatim otpustite BTN2.

D0/D1/D4/D5/D6 trebaju svijetliti, D2/D3 biti ugašene, a D7 treperiti,
bez pomičnog LED uzorka. Provjerite USB VID:PID ``1D50:614B``, reviziju
``0002`` i GETSTATE 2 (dfuIDLE).
Samo D7 ne dokazuje USB komunikaciju. Ako očekivano stanje izostane,
zaustavite postupak bez upisa u flash. Za povratak u runtime hladno
pokrenite pločicu bez BTN2.

Dok primar radi, D7 pokazuje aktivnost, D6 zaključavanje PLL-a,
D5 zapamćeni odabir načina rada, D4 DFU, D3 normalni način rada,
D2 trenutačno stanje BTN2, a D0/D1 stanje firmwarea. D3 ne dokazuje
izvođenje sekundarne slike, a D6 ne mjeri frekvenciju PLL-a.
Pritisak BTN2 nakon odabira načina pri pokretanju ne uključuje DFU.

Ulazak u DFU samo putem USB-a
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Uz SW1 OFF/OFF hladno pokrenuti bez BTN2 i pričekati pomični LED uzorak.
To je runtime, a ne DFU. Iz korijena repozitorija u WSL-u:

.. code-block:: bash

   python3 scripts/factory-install-ulx5m-bootloader.py enter-dfu --verbose && \
       sleep 20 && \
       python3 scripts/factory-install-ulx5m-bootloader.py claim

Obje operacije ne programiraju flash. Računalo šalje DETACH samo jednom,
ponovno otkriva reviziju ``0002`` na istom fizičkom USB priključku i zadržava
primar u ``dfuIDLE``. WSL interno koristi izvorni Windows Python. Primar
ostaje u DFU nakon claim; prije novog testa hladno pokrenuti bez BTN2.
Minimalni blinky ne podržava povratak u DFU samo putem USB-a; koristiti BTN2.

U izvornom Windows PowerShellu koristite ``py -3`` umjesto ``python3``:

.. code-block:: powershell

   py -3 .\scripts\factory-install-ulx5m-bootloader.py enter-dfu --verbose
   if ($LASTEXITCODE -ne 0) { throw "DFU entry failed" }
   Start-Sleep -Seconds 20
   py -3 .\scripts\factory-install-ulx5m-bootloader.py claim

Sama naredba ``dfu-util -e`` ne zadržava primar, koji se može vratiti u
runtime. Ne koristite ``dfu-util -D`` niti ULX4M WebUSB postupke
za upis sekundarne ULX5M slike.

Zaštićena instalacija bootloadera i runtimea
--------------------------------------------

.. warning:: Trajno programiranje flash memorije.

   Potpuna kvalifikacija ovog postupka na hardveru još nije dovršena.
   Svako trajno pisanje zahtijeva zasebno odobrenje.

   Samo za ULX5M-GS V005. Podržani su nov ili obrisan flash te postojeći
   GateMate primar sa sekundarom ili bez njega na ``0x201000``. Neprazan
   i neprepoznat primarni sadržaj zahtijeva zasebnu analizu oporavka.
   Prethodna instalacija bootloadera ili blinkyja nije potrebna.

Koristiti Tigard s logikom 1,8 V, zajedničkom masom i odspojenim VTGT
(:doc:`index`). Instalirati Python 3 i PyUSB. Koristiti priloženu kvalificiranu prilagođenu Windows verziju
openFPGALoadera uz PyUSB i libusb DLL iz repozitorija, ili provjereni
openFPGALoader v1.2.0 i USB dozvole na izvornom Linuxu. U WSL-u repozitorij mora biti na Windows
pogonu (npr. ``/mnt/c``); USB i JTAG pristup izvršava Windows. Instalacija
priloženih slika na izvornom Windowsu ne zahtijeva WSL, ali također
zahtijeva provjeru na hardveru.

Iz korijena repozitorija zadana naredba provjerava obje slike izvan mreže,
bez pristupa hardveru. Samo izričita naredba ``install`` pokreće instalaciju.

**Ubuntu u WSL-u (Bash)**

.. code-block:: bash

   cd /mnt/c/workspace/Hazard3-Doom
   python3 scripts/factory-install-ulx5m-bootloader.py

Za provjeru flasha bez pisanja (privremeni SRAM i čitanje):

.. code-block:: bash

   python3 scripts/factory-install-ulx5m-bootloader.py test-factory-flash

Za izričito odobrenu instalaciju:

.. code-block:: bash

   python3 scripts/factory-install-ulx5m-bootloader.py install

**Windows PowerShell (priložene slike)**

.. code-block:: powershell

   cd C:\workspace\Hazard3-Doom
   py -3 .\scripts\factory-install-ulx5m-bootloader.py preflight

Windows naredba za vođenu instalaciju je
``py -3 .\scripts\factory-install-ulx5m-bootloader.py install``.
Na izvornom Linuxu koristiti iste Python naredbe kao u WSL-u, iz lokalnog
repozitorija.

Za razvoj koristiti ``build --seed 160`` u WSL-u ili izvornom Linuxu za
kompilaciju i kvalifikaciju obje slike, a zatim ``install --from-build``
za njihov odabir. Opcija vrijedi i za pojedinačne faze koje koriste slike.
Nedostajući ili zastarjeli zapis kompilacije zaustavlja kvalifikaciju.
Ne generirati inventar ponovno radi zaobilaženja nepodudarnosti.

Slijediti upute za napajanje, SW1 i BTN2. Prije učitavanja SRAM-a ne smije
biti prisutan odgovarajući ULX5M USB uređaj. Potvrditi ``PRIMARY-RUNNING``
samo ako D4 svijetli i D7 treperi; inače pritisnuti Enter za prekid.
Konfiguracijske LED-ice i završetak prijenosa ne dokazuju izvršavanje.
Primar se zadržava u DFU načinu i svih 4 MiB čita se izvornim USB SPI
sučeljem. Za hladno JTAG čitanje ostaviti SW1 ON/ON; korisničke LED-ice
mogu ostati ugašene. Prije odobrenja primarnog pisanja provjerava se šest jednakih
JTAG čitanja od 4 KiB i JEDEC AT25QL321 ``1F 42 16``. Dvije potpune JTAG
kopije moraju odgovarati neovisnom izvornom SPI čitanju, čak i za potpuno
obrisan flash. Svaki blok od 128 KiB odmah se uspoređuje; nepodudarnost
ili pogreška programatora prekida postupak. Sačuvati dnevnike ``jtag.log``
za SRAM i flash u direktorijima ``factory-sram-*``, ``factory-jtag-probe-*``
i ``flash-install-*``. Piše se samo primarna particija od 512 KiB, a zatim se
cijeli flash uspoređuje s očekivanim sadržajem. Sekundar se ažurira
izvornim USB DFU na ``0x201000``, uz zasebno odobrenje vezano uz SHA-256
i usporedbu cijelog flasha prije i nakon ažuriranja. Sektori izvan područja
ažuriranja ostaju nepromijenjeni; neiskorišteni bajtovi zadnjeg obrisanog
sektora moraju ostati ``0xFF``.
Ažuriranje nije atomsko. Završni test hladno pokreće runtime i provjerava
USB povratak i zadržavanje DFU načina tijekom 20 sekundi.

Koristiti ``--help`` za zasebne faze: ``test-primary``,
``test-jtag-flash`` (postojeći GateMate primar), ``test-factory-flash``,
``install-primary``, ``resume-primary`` s prethodno provjerenim SHA-256
primara u SRAM-u na istoj pločici (ponavlja SRAM test i usporedbe), ``install-secondary``,
``test-return``, ``enter-dfu`` i ``claim``. Sačuvati sesije oporavka
``bootloader-serv/build-ulx5m-gs/flash-install-*``, ``factory-native-*``
i ``factory-secondary-*`` u istom direktoriju kompilacije te ih kopirati
izvan njega prije čišćenja. Kod pogreške stati; instalacijski
program ne ponavlja pisanje niti automatski vraća sadržaj. Oporavak
zahtijeva zasebnu analizu i odobrenje. Ne koristiti Python -O.

Privremeni SRAM test
~~~~~~~~~~~~~~~~~~~~

Za JTAG/USB test primara bez upisa koristite:

.. code-block:: bash

   python3 scripts/factory-install-ulx5m-bootloader.py test-primary

Vođeni test odabire SW1 ON/ON, uključuje ULX5M prije Tigarda, provjerava
JTAG IDCODE ``0x20000001`` i učitava primar samo u SRAM. Držite BTN2
prije učitavanja dok D4 ne zasvijetli i D7 ne treperi. Slijedite upute
skripte; USB zahtjev i zadržavanje potvrđuju izvođenje. Za povratak na
SPI pokretanje uklonite napajanje i sonde te postavite SW1 OFF/OFF.
Učitavanje u SRAM nije trajna instalacija.

Ažuriranje samo sekundarne slike
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Ako je kompatibilni primar već instaliran, ne mijenjajte ga radi
ažuriranja runtimea. Nakon izvanmrežne provjere i s provjerenim
sigurnosnim kopijama koristite zaštićeni korak:

.. code-block:: bash

   python3 scripts/factory-install-ulx5m-bootloader.py install-secondary && \
       python3 scripts/factory-install-ulx5m-bootloader.py test-return

Prva operacija zahtijeva odobrenje vezano uz kontrolnu vrijednost i
provjeru cijelog flasha. Drugu izvršite samo nakon uspješnog upisa;
ostavlja pločicu u primarnom DFU načinu. Za povratak u runtime izvedite
hladno pokretanje bez BTN2. Ažuriranje nije otporno na prekid napajanja.

Hibridno pokretanje s obrisanog flasha
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Ovaj zasebni postupak još nije fizički kvalificiran. Nikada nemojte
brisati ispravnu pločicu radi ispitivanja. Koristite ``install`` ako
učitavanje u SRAM uspije. Na provisioniranoj pločici koristite
``enter-dfu``, ``claim`` i USB postupke održavanja.

#. Pokrenite ``preflight`` izvanmrežno; na određenoj praznoj pločici
   postavite SW1 na ON/ON bez napajanja i koristite Tigard s
   openFPGALoaderom navedenim u ``scripts/openfpgaloader_defaults.py``.
#. Pokrenite ``factory-install-ulx5m-bootloader.py bootstrap-blank``.
   Skripta provjerava sliku, JTAG, JEDEC i geometriju AT25QL321
   (64 sektora, 4 MiB) i čuva dva jednaka potpuna očitanja FF.
   Samo prazna očitanja ne potvrđuju poravnanje bitova. Zadržite istu
   pločicu; neprazan sadržaj ili pogreška zaustavljaju postupak.
#. Odobrite ``WRITE-BLANK-ULX5M-PRIMARY-512K`` samo na namijenjenoj
   pločici. Upisuje se samo 512 KiB primarne slike, bez potpunog
   brisanja ili promjene zaštite. Skripta uspoređuje cijelo JTAG očitanje.
   Svako odstupanje zaustavlja postupak.
#. Pokrenite ``finish-bootstrap --bootstrap-session <session> --verify-only``
   istom skriptom. Postavite SW1 na OFF/OFF bez napajanja, ostavite
   Tigard isključen i pokrenite pločicu s pritisnutim BTN2. Izvorni USB
   SPI čitač provjerava identitet, JEDEC i svih 4 MiB bez upisa runtimea.
#. Nakon provjere ponovite ``finish-bootstrap`` s istom sesijom bez
   ``--verify-only``. Ponovna provjera prethodi zasebnom odobrenju
   ``REPLACE-SECONDARY-0x201000``. Pokrenite ``test-return`` za provjeru
   pokretanja runtimea i USB povratka u DFU.

Kod pogreške sačuvajte sesiju i stanite, bez ponavljanja.
Oba koraka koriste priložene slike.

USB provjera u Windowsima
-------------------------

U Windows PowerShellu provjerite uređaj i opis koji prijavljuje sabirnica:

.. code-block:: powershell

   $dev = Get-PnpDevice -PresentOnly |
       Where-Object { $_.InstanceId -match 'VID_1D50&PID_614B' }
   $dev | Format-List Status, Class, FriendlyName, InstanceId
   $dev | ForEach-Object {
       Get-PnpDeviceProperty -InstanceId $_.InstanceId |
           Where-Object { $_.KeyName -match 'BusReportedDeviceDesc|DeviceDesc' } |
           Format-Table KeyName, Data -AutoSize
   }

USBView može prikazati ``No open pipes`` jer DFU koristi EP0 bez dodatnih krajnjih točaka. Može i pogrešno protumačiti funkcijski DFU deskriptor (tip ``0x21``) kao HID te prikazati nepovezane bajtove kao HID stavke. Te poruke same ne dokazuju oštećen deskriptor; nemojte mijenjati firmware ili upravljačke programe samo radi njihova uklanjanja. Provjerite stvarnu USB reviziju i GETSTATE. Ako više uređaja dijeli VID:PID, prvo identificirajte fizički uređaj.

Održavanje i rješavanje problema
--------------------------------

* S aktivnim primarnim DFU-om koristite
  `USB postupke održavanja samo čitanjem <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/scripts/README.md#ulx5m-native-usb-maintenance-read-only>`_
  za provjeru JEDEC-a i spremanje kopije flasha. Za zamjenu primarne slike
  koristite `zaštićenu USB instalaciju primarne slike <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/scripts/README.md#guarded-native-usb-primary-installation>`_;
  nikada ne upisujte FWPM u flash.
* Ako USB enumeracija ne uspije, provjerite SW1, BTN2, JP1, LED diode
  i fizički priključak. Provjerite USB reviziju i stanje, ne samo naziv
  uređaja u Windowsu. WSL1 zahtijeva izvorni Windows USB pristup.
* Ako JTAG detekcija ne uspije, slijedite :doc:`hardware-test-preflight`.
  Konfigurirani FPGA može preuzeti konfiguracijsku banku i onemogućiti JTAG.
  Uklonite sva napajanja prije druge odobrene sesije; ne ponavljajte
  neuspjelu detekciju ili učitavanje.
* Kod neuspjela upisa sačuvajte kopije i dnevnike. Ne pretpostavljajte
  automatski oporavak i ne započinjite drugi upis. BTN2 zahtijeva
  ispravnu primarnu sliku.

Referenca protokola za razvoj
-----------------------------

Projektni proizvođački STATUS zahtjev (``0x5D``, IN) vraća 24 bajta: četiri ASCII bajta profila i pet 32-bitnih vrijednosti u little-endian redoslijedu (faza, očekivana duljina, očekivani CRC32, broj primljenih bajtova, greška). ``FWTF`` označava profil pune slike, a ne jedinstvenu izgradnju ili sadržaj sekundarnog flasha. ``FWTN`` je ograničen; ``FWPM`` je alat za održavanje samo u SRAM-u.

Za FWTF zaštićeni alat računala koristi ARM (``0x5C``), uređene DNLOAD blokove klase od 64 bajta i FINISH (``0x5E``). Faze: 0 neaktivno, 1 aktivirano, 4 provjera, 2 provjereno, 3 neuspjeh. Prihvaćanje FINISH nije dokaz provjere: zahtijevati fazu 2 bez greške i neovisno ponovno čitanje. SHA-256 potvrđuje jednakost bajtova, ne autentičnost. ``dfu-util -D`` nije zamjena za zaštićeni postupak.

FWTF funkcijski DFU deskriptor navodi ``bmAttributes = 0x09``, ``wDetachTimeOut = 0``, ``wTransferSize = 64`` i ``bcdDFUVersion = 0x0110``. Vrijednosti ne vrijede za sve profile. Pogledajte izvore ispod umjesto slanja sirovih zahtjeva za upis.

* `JEDEC dijagnostika samo čitanjem <https://github.com/gojimmypi-test/Hazard3-Doom/blob/75116fb6bc0b251402b62b6e0c70d1b6653994d3/bootloader/README_ULX5M_FLASH_JEDEC.md>`_
* `Dijagnostika čitanja SPI flash sadržaja <https://github.com/gojimmypi-test/Hazard3-Doom/blob/75116fb6bc0b251402b62b6e0c70d1b6653994d3/bootloader/README_ULX5M_FLASH_DATA.md>`_
* `JTAG sigurnosna kopija flasha i SRAM dijagnostika <https://github.com/gojimmypi-test/Hazard3-Doom/blob/75116fb6bc0b251402b62b6e0c70d1b6653994d3/bootloader/README_ULX5M_FLASH_BACKUP.md>`_
* `Implementacija zaštićenog DFU protokola na računalu <https://github.com/gojimmypi-test/Hazard3-Doom/blob/75116fb6bc0b251402b62b6e0c70d1b6653994d3/bootloader-serv/tests/ulx5m_dfu_update.py>`_
* `USB deskriptori primara <https://github.com/gojimmypi-test/Hazard3-Doom/blob/75116fb6bc0b251402b62b6e0c70d1b6653994d3/bootloader-serv/fw/usb_desc_ulx5m.c>`_
* `Generiranje i kvalifikacija povratnog ROM-a runtimea <https://github.com/gojimmypi-test/Hazard3-Doom/blob/75116fb6bc0b251402b62b6e0c70d1b6653994d3/bootloader-serv/tests/ulx5m_runtime.py>`_

Kvalifikacija i tehničke reference
----------------------------------

Trajno pokretanje runtimea, DFU putem BTN2, USB DETACH i USB ispitivanja
samo čitanjem prošli su na jednoj pločici V005. To ne potvrđuje pouzdanost
za proizvodnju, neovisnu kvalifikaciju PLL-a i reseta, instalaciju na
prazan flash ili oporavak nakon prekinutog upisa. Pogledajte
`zapis izdanja <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/bootloader-serv/ulx5m-gs-dfu-runtime.md#qualified-v005-release>`_ i
`izvješće o kvalifikaciji USB-a <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/bootloader-serv/ULX5M-USB-RELIABILITY-20261230.md>`_ za točne kontrolne vrijednosti,
uvjete i rezultate.

* `Izvorni kod TinyDFU ULX5M (uzvodna referenca, ne upute za instalaciju SERV-a)
  <https://github.com/pu-cc/tinydfu-bootloader/tree/master/boards/ulx5m>`_
* `Izvorni kod Microsoft USBView (DisplayHidDescriptor; dijagnostika deskriptora na računalu)
  <https://github.com/microsoft/Windows-driver-samples/blob/main/usb/usbview/display.c>`_
* :doc:`index` - hardver, načini rada i električna ograničenja.
* :doc:`blank-evidence` - zahtjevi za dokaze o praznom flashu.
* `Arhivirana tehnička referenca <https://github.com/gojimmypi-test/Hazard3-Doom/blob/3795fae3f24e29ff2ca8818082dff576e1792148/docs/hr/hardware/ulx5m/serv-bootloader.rst>`_ - postupci
  starijih slika i razvojna dijagnostika, a ne upute za priložene slike.
