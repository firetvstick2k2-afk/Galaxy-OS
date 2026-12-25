<div align="center">

[🇩🇪 Deutsch](README.md) | [🇬🇧 English](README.en.md) | [🇮🇹 Italiano](README.it.md) | [🇷🇺 Русский](README.ru.md)

<img src="firmware/galaxy-os/assets/splash.png" alt="Schermata di avvio Galaxy OS" width="360">

# Galaxy OS 1.0

**Tutto il mondo della ricezione radio in un piccolo dispositivo.**

**Firmware indipendente sviluppato da zero** per ATS Mini V4 con ESP32-S3 e SI4732/4735.

[![Versione](https://img.shields.io/badge/Versione-1.0-269C5B)](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/tag/v1.0)
[![Piattaforma](https://img.shields.io/badge/Piattaforma-ESP32--S3-202A44)](docs/HARDWARE_INVENTORY.md)
[![Build](https://img.shields.io/badge/Build-169%20superata-269C5B)](https://github.com/firetvstick2k2-afk/Galaxy-OS/actions/runs/51497714318)

[**Download firmware**](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases) · [**Funzionalità**](#cosa-può-fare-galaxy-os) · [**Sviluppo**](#dietro-le-quinte) · [**Ringraziamenti**](#ringraziamenti)

</div>

---

> **Edizioni linguistiche (sviluppo):** tedesco, inglese, italiano e russo sono disponibili come BIN separati con le stesse funzionalità e i caratteri necessari. Build #203: tutte e quattro compilate e verificate con SHA256; controllate 965 chiavi di testo del dispositivo e 416 del web. [Quattro BIN e checksum](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/tag/galaxy-os-build-203). Restano da effettuare le prove sul dispositivo; l'immagine ufficiale v1.0 descritta sotto è indipendente da questo lavoro. [Piano di localizzazione](docs/LOCALIZATION_PLAN.md).

## Benvenuti in Galaxy OS

Che si tratti di musica in FM, emittenti lontane sulle onde corte, dei primi caratteri Morse oppure di immagini meteo fax ricevute via radio, Galaxy OS trasforma il compatto ATS Mini in un versatile **ricevitore radio** portatile.

Il nostro obiettivo è un'interfaccia elegante e intuitiva, con cifre grandi, molti design selezionabili e potenti strumenti di ricezione. Tutto si può controllare direttamente dalla radio. Per altre funzioni è disponibile un'interfaccia web fornita dal dispositivo stesso.

### Dalla prima riga a un sistema completo

**Galaxy OS è stato sviluppato da zero come progetto firmware indipendente.** Invece di partire da un fork di firmware esistente, abbiamo creato un nuovo repository, una nostra architettura e una struttura modulare con un obiettivo chiaro: costruire un ricevitore radio stabile ed estensibile.

Prima sono nate le fondamenta: collegamento all'hardware, logica di ricezione, comandi, display, gestione delle impostazioni e uso controllato della memoria e dei processi in background. Dopo aver costruito la base e superato le prime prove di stabilità su un vero ATS Mini, abbiamo ampliato il sistema passo dopo passo.

Nella seconda fase sono stati aggiunti decoder digitali, altri programmi di ricezione, l'interfaccia web e nuovi layout. Una parte è stata sviluppata appositamente per Galaxy OS; altre componenti sono state selezionate e adattate da progetti consolidati della comunità e integrate nella nostra architettura. In ogni estensione la stabilità del sistema è rimasta la priorità.

Galaxy OS unisce quindi una base di sistema sviluppata in proprio al prezioso lavoro e alle idee delle comunità radioamatoriale e open source.

## Cosa può fare Galaxy OS?

### 📻 Ricezione radio

- **FM (VHF):** intervalli di ricezione selezionabili per Europa, USA, Giappone e Full VHF (64–108 MHz come predefinito). La regione selezionata vale anche per tastiera e spettro.
- **Onde lunghe, medie e corte:** copertura AM complessiva da 100 kHz a 30 MHz, numerose bande di radiodiffusione e radioamatoriali predefinite, CB e USB/LSB (SSB) entro i limiti di frequenza supportati.
- **Controlli precisi:** sintonia tramite encoder, selezione delle cifre o tastiera; passo di sintonia, larghezza di banda, BFO, squelch, AGC/attenuazione, soft mute e stereo/mono FM.
- **Ricerca stazioni e memorie:** ricerca, scansione e gestione di fino a 99 stazioni con nome. Due stati di sintonia salvati indipendentemente (VFO A/B) facilitano il passaggio tra frequenze.
- **Dual RX:** monitoraggio alternato di due frequenze nello stesso modo di ricezione. ATS Mini usa un solo tuner, non due ricevitori simultanei.
- **RDS:** nome stazione, radiotesto, informazioni sul programma, PI e ora RDS quando forniti dall'emittente. Nei layout compatibili si possono mostrare anche i loghi disponibili.

### 🌊 Robo Rocky Waterfall

Un punto di forza sviluppato appositamente per Galaxy OS: il layout **Robo Rocky Waterfall** unisce una grande indicazione della frequenza, il nome della stazione FM e un waterfall audio fluido.

Il waterfall rappresenta le componenti di frequenza reali dell'audio ricevuto come tracce colorate che scorrono verso il basso. Per esempio, permette di vedere un tono Morse durante la sintonia. I colori passano dal blu scuro al ciano fino al giallo e al bianco per le componenti più forti.

- FFT a 512 punti (analisi dello spettro) con 256 colonne di misura da 0 a 2 kHz audio.
- Sintonia immediata con l'encoder anche quando il display è in funzione.
- Opzione dedicata nel menu rapido per il clock CPU di **80, 160 o 240 MHz**. La scelta viene salvata e vale solo per questo layout.
- Frequenza di aggiornamento delle righe misurata realmente invece di un valore fisso.

Nelle prove sul dispositivo sono state raggiunte circa 23–24 righe al secondo a 160 MHz e 31–32 a 240 MHz. La velocità dipende dal carico; la frequenza di campionamento audio resta invariata.

### 🎨 Dodici layout radio

Dalle familiari visualizzazioni analogiche e digitali fino alle cifre di frequenza particolarmente leggibili e alle rappresentazioni dello spettro, scegli il display che preferisci.

| Layout | Caratteristica |
| --- | --- |
| Original | Classico display ATS con frequenza e dati di ricezione |
| S-Meter | Grande indicatore di intensità del segnale |
| NewUI | Display digitale intuitivo |
| Waterfall | Visualizzazione compatta del segnale in movimento |
| Clean | Design pulito con indicazioni del piano di banda |
| TEF6686 | Display ispirato ai ricevitori radio classici |
| TinyRadio | Design compatto ispirato a TinyRadio |
| HJB | Storico del segnale e numerosi dati di ricezione |
| DAB Style | Display FM con logo e radiotesto |
| Neon Bars | Barre colorate ricavate dalla FFT audio misurata |
| Phys1cs | Caratteri grandi, sette aree di controllo; predefinito nelle nuove installazioni |
| Robo Rocky Waterfall | Waterfall audio in tempo reale, frequenza grande e RDS |

Undici temi cromatici selezionabili offrono ulteriori possibilità di personalizzazione. Phys1cs conserva la sua caratteristica palette. DAB Style è un **design di visualizzazione per FM**, non ricezione DAB+; anche TEF6686 è il nome di un design, non un tuner diverso integrato.

### 🔎 Scoprire i segnali

- **Spettro VHF e spettro All-Band:** scandire intervalli di frequenza, visualizzare l'intensità reale e sintonizzarsi direttamente sui picchi selezionati.
- **RF Waterfall e monitor bande RF:** osservare l'evoluzione di misurazioni reali nell'intervallo scelto.
- **Storico del segnale:** seguire intensità (RSSI) e rapporto segnale/rumore (SNR) nel tempo.
- **FM-DX:** larghezza del filtro adattiva per facilitare la ricezione di stazioni FM deboli o adiacenti.

Uno spettro RF misura in sequenza le frequenze radio; Robo Rocky Waterfall analizza invece l'audio della stazione attualmente sintonizzata. Le due funzioni si completano.

### 🔤 Decoder digitali

Molti segnali radio interessanti non sono voce, ma toni che trasportano messaggi, nominativi o immagini. Galaxy OS può decodificarli direttamente sul dispositivo.

| Decoder | Cosa visualizza |
| --- | --- |
| **CW** | Caratteri Morse come testo leggibile, con velocità e aiuti di frequenza |
| **RTTY** | Messaggi radiotelex |
| **FT8 ORIGINAL** | Brevi messaggi FT8 radioamatoriali ricevuti |
| **FT8 FFT** | Secondo decoder FT8 con vista FFT e presentazione propria |
| **FT4** | Modo digitale più veloce con sincronizzazione temporale |
| **NAVTEX** | Messaggi marittimi e avvisi di navigazione |
| **WEFAX** | Righe delle immagini meteo fax ricevute via radio |
| **JS8 CALL – NORMAL (sviluppo)** | Messaggi digitali, nominativi e heartbeat; finestre di 15 secondi |
| **JS8 CALL – SLOW (sviluppo)** | Stessi tipi di messaggi; 30 secondi per segnali più deboli |
| **JS8 CALL – FAST (sviluppo)** | Finestre più brevi di 10 secondi |
| **JS8 CALL – TURBO / JS8 40 (sviluppo)** | Finestre di 6 secondi con ricezione sufficientemente forte |
| **JS8 CALL – ULTRA / JS8 60 (sviluppo, sperimentale)** | Finestre di 4 secondi secondo la geometria JS8I documentata |
| **JS8 CALL – AUTO (sviluppo, nuova fase di test)** | Riconoscimento automatico basato su segnali ricevuti verificati |
| **PSK31/63/125 (sviluppo, sperimentale)** | Messaggi di testo a banda stretta, BPSK 31,25/62,5/125 baud, senza slot UTC |

Entrambe le varianti FT8 offrono una modalità offline con sincronizzazione basata sul segnale. La Raccolta frequenze sotto Programmi contiene anche radiodiffusione, beacon e altre frequenze di ricezione. Menu Actions dedicati con anteprima audio e registri di ricezione facilitano l'avvio. FT4 richiede un'ora UTC valida. La decodifica effettiva dipende dalla ricezione, dall'antenna, dalla sincronizzazione e dalla qualità del segnale.

**JS8 sul ramo di sviluppo:** NORMAL è la modalità predefinita. In MODE si possono scegliere NORMAL, SLOW, FAST, TURBO, ULTRA sperimentale e AUTO. Tutti usano lo stesso dizionario locale con licenza MIT (`/js8.jsc`) e lo stesso worker RX. NORMAL e SLOW sono stati verificati in CI con riferimenti WAV ufficiali; NORMAL è stato aperto sul dispositivo. FAST è stato verificato in CI con un riferimento accelerato e traslato in frequenza derivato dal file SLOW ufficiale. TURBO è stato verificato nello stesso modo. Anche ULTRA usa un riferimento convertito nel tempo e in frequenza e rimane esplicitamente sperimentale; mancano registrazioni native FAST/TURBO/ULTRA. AUTO verifica lo stesso audio ricevuto in sequenza rispetto alle cinque forme di segnale. Una trama valida determina la modalità mostrata nel registro. Finestre di 30 secondi e un budget di 18 secondi, deliberatamente limitati, proteggono il piccolo ATS: messaggi rapidi o inviati una sola volta per breve tempo possono sfuggire, non è un sostituto completo del desktop MULTI simultaneo. Le singole modalità rimangono disponibili per la ricezione mirata. Tutte le cinque modalità manuali e il riconoscimento AUTO hanno superato le verifiche CI; la ricezione JS8 reale sull'ATS Mini deve ancora essere provata. JS8 non è incluso nell'immagine v1.0 pubblicata. [Dettagli di sviluppo](docs/JS8_RX_IMPLEMENTATION.md).

**PSK sul ramo di sviluppo:** PSK31 è integrato nella [build di prova #207](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/tag/galaxy-os-build-207) e ha superato la CI per tutte e quattro le lingue. L'estensione offre in Actions la scelta manuale PSK31, PSK63 o PSK125 sullo stesso servizio esclusivo di ricezione a 4 kHz e ingresso GPIO11 esistente. I modi offrono rispettivamente dodici, nove e nove frequenze USB di attività/ricerca con ascolto dopo due secondi, scelta del tono (300–1700 Hz, passi di 5 Hz), volume, cancellazione del testo, reset e indietro. Le categorie separate nella Raccolta frequenze avviano il modo corrispondente. Selezionare frequenza e tono PSK adatto; la prima versione richiede il preambolo. Non servono WLAN o UTC; niente FEC/QPSK né ricezione multicanale simultanea. Tutti e tre i modi hanno superato i test host e le quattro compilazioni nella [build #208](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/tag/galaxy-os-build-208); è fallito soltanto il caricamento del manifest SHA256 separato. I quattro digest BIN sono documentati nel [piano decoder](docs/DECODER_ROADMAP.md). Restano da verificare la ricezione reale e la stabilità su ATS Mini V4 non modificato.

**Galaxy OS è solo ricevitore. Non trasmette messaggi radioamatoriali né altri messaggi radio.** HF-APRS e SSTV Martin M1 sono integrati in forma sperimentale; qui segue Olivia/Contestia. WSPR e Feld-Hell sono pianificati. [Piano decoder](docs/DECODER_ROADMAP.md).

### 🌍 Oltre la radio

- **EiBi ON AIR:** mostra le trasmissioni sulle onde corte previste in corso per ora, banda e lingua, con sintonia diretta. Se il programma manca, può essere scaricato via Wi-Fi. La corrispondenza con un orario non conferma la ricezione reale.
- **Monitor bande HF:** previsioni di propagazione e dati di attività per facilitare la ricerca delle bande.
- **Trainer CW:** imparare il Morse con l'encoder e una vista browser locale complementare.
- **Meteo:** condizioni attuali e previsioni per la località impostata via Wi-Fi. Località in tutto il mondo selezionabili con codice paese e CAP/nome (es. `DE:48143`, `IT:Roma`) o coordinate; resta da provare in rete la nuova ricerca mondiale.
- **Calendario lunare:** fase, illuminazione e prossime lune piene e nuove.
- **File manager, orario e impostazioni:** gestire file locali, impostare UTC e fuso orario locale indipendente, salvare luminosità, volume, design e profilo CPU.

### 🌐 La tua radio nel browser

L'interfaccia web **GALAXY OS Controller** funziona direttamente sul ricevitore. È sufficiente uno smartphone, tablet o PC nella stessa rete locale. Non serve un account cloud.

Dopo aver configurato il Wi-Fi, apri l'interfaccia su [http://galaxy-os.local](http://galaxy-os.local) (se mDNS è disponibile) oppure tramite l'indirizzo IP della radio. La rete di configurazione si chiama **GALAXY-OS-WEB**.

- Sintonizzare la radio, controllare modo e volume, osservare RDS e valori di ricezione in tempo reale.
- Visualizzare spettro VHF e All-Band e selezionare i picchi senza tornare a inizio pagina ad ogni clic.
- Modificare, ordinare, esportare e reimportare 99 memorie in JSON.
- Consultare i registri di ricezione e scaricare i log FT8/FT4 disponibili.
- Configurare Wi-Fi (fino a tre reti), tema, opzioni orarie e profili patch DSP integrati.
- Visualizzare informazioni sullo stato del firmware.

Sono integrati anche controllo remoto locale via USB, TCP e Bluetooth Low Energy (ad hoc) e supporto per alcuni telecomandi BLE-HID. Audio Bluetooth, dispositivi HID arbitrari e aggiornamento firmware interno non sono al momento supportati. L'interfaccia locale usa HTTP; non esporla a Internet senza protezione.

## Dietro le quinte

Galaxy OS è sviluppato in C++ modulare per Arduino-ESP32. Dietro l'interfaccia collaborano componenti specializzati:

| Area del codice | Funzione |
| --- | --- |
| [Radio e tuner](firmware/galaxy-os/src/radio/) | Stato ricezione, banda, memorie e scansione |
| [Display e layout](firmware/galaxy-os/src/display/ats/) | Percorsi di rendering separati, font scalabili, temi e stato |
| [Visualizzazione audio](firmware/galaxy-os/src/audio/) | Audio misurato, FFT e storico waterfall a basso uso di memoria |
| [Decoder](firmware/galaxy-os/src/digital/) e [CW](firmware/galaxy-os/src/cw/) | Elaborazione dei segnali digitali ricevuti |
| [Rete](firmware/galaxy-os/src/network/) | Wi-Fi, interfaccia web locale e controllo remoto |
| [Programmi](firmware/galaxy-os/src/programmes/) | Strumenti di ricezione e monitoraggio |
| [Impostazioni](firmware/galaxy-os/src/settings/) e [sistema](firmware/galaxy-os/src/system/) | Preferenze salvate, diagnostica e gestione CPU |
| [Test host](firmware/galaxy-os/tests/) | Verifiche automatiche di menu, segnali, decoder e altro |

La stabilità è un obiettivo di sviluppo: le funzioni impegnative allocano la memoria solo quando necessario, dove possibile. I buffer più grandi usano preferibilmente la PSRAM. Attività di rete, scanner e decoder sono coordinati per non sottrarsi risorse di ricezione. All'uscita dalle funzioni, le risorse vengono liberate in modo controllato.

Per maggiori dettagli: [architettura](docs/ARCHITECTURE.md), [documentazione layout](docs/ATS_LAYOUT_PORT_2026-12-23.md), [documentazione web](docs/ATS_WEB_PORT_2026-12-23.md) e [stato dello sviluppo](docs/GALAXY_OS_NEXT_FEATURES.md).

## Download, hardware e stato della release

**Galaxy OS 1.0 è stato pubblicato ufficialmente.** Il file `Galaxy-OS_v1.0.bin` è identico bit per bit alla build #169 riuscita del 24 dicembre 2026 ed è stato pubblicato senza nuova compilazione come [release v1.0](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/tag/v1.0) sullo stato Main verificato. Compilazione firmware, controlli obbligatori menu/waterfall e vettori di test FT8 sono riusciti. La diagnostica FT4 presenta ancora errori noti; ulteriori prove reali di ricezione e hardware (in particolare i tre clock del waterfall) fanno parte dello sviluppo in corso.

[![Scarica firmware](https://img.shields.io/badge/Download-Galaxy%20OS%20v1.0-1479D6?style=for-the-badge)](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/download/v1.0/Galaxy-OS_v1.0.bin)

| | |
| --- | --- |
| Dispositivo di riferimento | ATS Mini V4, ESP32-S3 con PSRAM OSPI |
| Immagine ufficiale attuale | `Galaxy-OS_v1.0.bin`, 2.514.352 byte (BIN app) |
| Profilo di build | OSPI-DE con impostazione flash da 8 MB |
| Dual boot | Specifico per GNBD DBFM (DualBoot Firmware Manager), riferimento v4.2.2 (DES) |

### ⚠️ Installazione con DBFM (DualBoot Firmware Manager)

> **Importante:** Galaxy OS v1.0 è ottimizzato per [GNBD DualBoot Firmware Manager (DBFM)](https://github.com/GNBD/ats-mini-dualboot/tree/v4.2.2-dualboot). Il dispositivo di riferimento è ATS Mini V4 con ESP32-S3 N16R8 (16 MB flash e 8 MB PSRAM OPI). Altri metodi di flash, bootloader e varianti hardware non sono stati sufficientemente verificati e sono esplicitamente **senza garanzia**.

**Perché la dimensione delle partizioni è importante:** Galaxy OS ha molte funzioni aggiuntive; con **2.514.352 byte (circa 2,51 MB / 2,40 MiB)** il file è più grande di alcune immagini firmware standard. Gli slot app di DBFM v4.2.2 (DES) sono di **3,5 MiB (3.670.016 byte)** ciascuno. La nostra release rientra in tale limite, come verificato. Una build riuscita non garantisce che il BIN entri negli slot diversi o più piccoli di altri metodi di flash. L'impostazione flash da 8 MB del profilo non rappresenta la capacità fisica né la dimensione degli slot DBFM.

**Installazione consigliata (DBFM già configurato):**

1. Verifica dispositivo, variante PSRAM e versione DBFM installata. Se DBFM non è configurato, segui prima esclusivamente la [documentazione ufficiale DBFM](https://github.com/GNBD/ats-mini-dualboot/tree/v4.2.2-dualboot). Il BIN Galaxy OS non installa il boot manager.
2. Esegui un backup dell'intera flash e delle impostazioni importanti. Mantieni intatto uno slot con firmware funzionante come ripiego.
3. Scarica [Galaxy-OS_v1.0.bin](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/download/v1.0/Galaxy-OS_v1.0.bin). Apri DBFM tenendo premuto l'encoder all'accensione. Con DBFM v4.2.2 puoi caricare l'immagine dal menu OTA o dall'interfaccia web sulla rete Wi-Fi locale.
4. Nell'interfaccia web apri **Firmware → Upload**, seleziona il BIN e lo slot app libero (App0 o App1) oppure quello che hai scelto consapevolmente di sovrascrivere. Prima di iniziare verifica destinazione e dimensione dello slot mostrate.
5. Attendi il completamento corretto del flash senza spegnere il dispositivo. Avvia Galaxy OS dal nuovo slot. In caso di mancato avvio usa lo slot funzionante conservato tramite DBFM.

**Non è un'immagine flash completa:** il BIN pubblicato è soltanto un'immagine app; non usarlo come merged/full-flash. Non sovrascrivere tabelle delle partizioni, bootloader, dati recovery o indirizzi flash sconosciuti. Mantieni in particolare il layout DBFM/DES esistente e l'altro slot app.

Altre informazioni: [progetto DBFM originale e istruzioni di installazione](https://github.com/GNBD/ats-mini-dualboot/tree/v4.2.2-dualboot), [verifica tecnica di compatibilità](docs/DBFM_4_2_2_COMPATIBILITY_CHECK.md).

## Ringraziamenti

Galaxy OS beneficia dell'ottimo lavoro di tanti appassionati radio e sviluppatori. Un sincero grazie a:

- **[Phys1csGamez](https://github.com/phys1csgamez/phys1cs-radio)** ([phys1cs.com RADIO](https://www.phys1cs.com/radio.html)) per l'espressivo design Phys1cs e la base grafica di r0.13. Il layout è stato adattato per Galaxy OS e rimane riconoscibile come design distinto.
- **[lsongdev / TinyRadio](https://github.com/lsongdev/tinyradio)** per l'ispirazione del layout TinyRadio. La nostra visualizzazione si ispira a questo progetto ed è implementata come layout ATS indipendente.
- **Max Arnold (R9UCL)**, Marat Fayzullin e tutti i collaboratori del progetto originale [ESP32-SI4732 / ATS Mini](https://github.com/esp32-si4732/ats-mini) per il fondamentale lavoro sul firmware ATS Mini e lo sviluppo della ricezione radio su questa piattaforma.
- **[GNBD / DBFM](https://github.com/GNBD/ats-mini-dualboot)** per il DualBoot Firmware Manager che permette più slot firmware e il ritorno a un'immagine già presente.
- **[hoanb1 / Amberwave](https://github.com/hoanb1/amberwave)** per l'ispirazione e il riferimento all'interfaccia FT8 orientata alla FFT.
- **[JS8Call / Jordan Sherer (KN4CRD)](https://js8call.com/)** e collaboratori per il protocollo JS8 documentato, i riferimenti WAV ufficiali e la nuova licenza MIT del [dizionario JSC](https://github.com/js8call/jsc). L'elaborazione RX JS8 è un'implementazione indipendente. [Licenza MIT JSC](firmware/galaxy-os/src/digital/js8/JSC-MIT.LICENSE.txt).
- **[Kārlis Goba / ft8_lib](https://github.com/kgoba/ft8_lib)**, Mark Borgerding (KISS FFT), joaquimorg e autori dei decoder per il loro lavoro di elaborazione del segnale.
- **[PU2CLR SI4735](https://github.com/pu2clr/SI4735)**, **[LovyanGFX](https://github.com/lovyan03/LovyanGFX)**, **[ArduinoJson](https://github.com/bblanchon/ArduinoJson)** e autori di Roboto per librerie, driver e font.
- **EiBi**, Radio-Browser, fornitori dei loghi stazione, Bright Sky/DWD, Open-Meteo (geocodifica), OpenPLZ, MapForHAM, WSPR.live e Skeds per le fonti dati accessibili.

I rispettivi avvisi di copyright e licenza vengono conservati, per esempio [licenza ATS MIT](firmware/galaxy-os/src/display/ats/ATS-MiniDev.LICENSE.txt), [Roboto OFL](firmware/galaxy-os/src/display/ats/Phys1csFont.LICENSE.txt), [ft8_lib MIT](firmware/galaxy-os/src/digital/ftx/ft8_lib/LICENSE), [KISS FFT BSD-3-Clause](firmware/galaxy-os/src/digital/ftx/ft8_lib/fft/LICENSE-BSD-3-Clause.txt) e [RTTY MIT](firmware/galaxy-os/src/digital/rtty/LICENSE.md). Alle componenti di terzi si applicano le loro licenze.

Galaxy OS è un progetto hobbistico indipendente, non un firmware ufficiale del produttore.

---

<div align="center">

**Dagli appassionati di radio, per gli appassionati di radio.**

Sviluppo, idee e prove dispositivo: [firetvstick2k2-afk](https://github.com/firetvstick2k2-afk) · Supporto IA: Robo Rocky 🤖

Buona esplorazione dell'etere!

</div>

### Ricevitore HF APRS sperimentale (ramo di sviluppo)
HF APRS / AX.25 riceve esclusivamente pacchetti SSB/USB a 300 baud tramite l'ingresso audio esistente dell'ATS Mini V4. Indirizzi AX.25 e testo APRS validati tramite CRC, ultimo pacchetto a pagine, centro audio e BFO regolabili; 10,1476 MHz USB e le frequenze australiane 7,0452 e 14,103 MHz nel menu Azioni (anteprima audio di 2 s) e nella raccolta frequenze. Nessuna decodifica della posizione, trasmissione o inoltro in rete. Test del nucleo #209 superati; integrazione #210 in attesa della CI automatica e della prova sul dispositivo.

### SSTV (nucleo di ricezione sperimentale)
Martin M1 (320×256 a colori) è in preparazione in un nucleo isolato a 6 kHz per ATS Mini V4 senza modifiche. Interfaccia e ricezione reale non ancora verificate; nessuna modifica hardware o trasmissione prevista. Verifica automatica #211 in attesa.

### Integrazione SSTV Martin M1 sperimentale
SSTV riceve immagini analogiche Martin M1 a colori (320×256 RGB565) tramite l'ingresso audio esistente a 6 kHz. Immagine e nucleo in PSRAM solo durante la sessione, stato parziale/completo, avanzamento, BFO e pausa. Sette frequenze HF DARC/ARRL: 3735/3845/7165/7171 kHz LSB, 14230/21340/28680 kHz USB con anteprima audio e raccolta frequenze. Nessuna trasmissione o modifica hardware prevista. Vettori #211 superati; integrazione #212 verificata dalla CI, prova reale V4 in attesa.

### Olivia / Contestia 8/250 (nucleo di ricezione sperimentale)
Nucleo RX isolato a 4 kHz per i due protocolli distinti a 8 toni/250 Hz con correzione Walsh e centro audio manuale. Olivia ASCII a 7 bit, Contestia alfabeto ridotto a 6 bit; nessun CRC o trasmissione. #213 e #214 superati (nucleo 30.608 byte, coda 2.120 byte su host). Interfaccia con modalità, centro audio 400–1700 Hz (5 Hz), BFO (10 Hz), testo, qualità Walsh Q e contatore perdite; solo USB. Dodici punti di chiamata Olivia e nove punti di ricerca Contestia in bande digitali strette condivise, non canali esclusivi. Anteprima audio 2 s in Azioni e raccolta frequenze. Centro audio predefinito 1500 Hz. Due task solo attivi, nucleo in PSRAM, ripristino Wi-Fi/volume. CI #215 e prove reali V4 ancora da verificare.

### WSPR tipo 1 (RX sperimentale)
Riceve nominativo standard, locator a quattro caratteri e potenza di trasmissione dichiarata (dBm), al massimo un messaggio per finestra UTC di 120 s. Serve UTC precisa: offline con ora valida, altrimenti sincronizzazione Wi-Fi o impostazione UTC manuale prima dell'avvio. USB con centro audio nominale 1500 Hz e BFO a passi di 10 Hz. Dieci frequenze HF USB pubblicate (160–10 m, 60 m regionale) in Azioni con anteprima audio di 2 s e raccolta frequenze. Conto alla rovescia, avanzamento, ultima ricezione UTC, qualità Q (non SNR in dB), perdite audio e salti dell'orologio. Nucleo in PSRAM solo durante la sessione; nessuna trasmissione o invio spot. CI host ed ESP32 #216/#218 superata; CI interfaccia #219 e prove reali V4 in attesa. Nessuna ricezione multisegnale o tipo 2/3 e nessuna garanzia di sensibilità WSJT-X.

### Feld-Hell (RX sperimentale)
Ricezione OOK Hellschreiber classica a 245 mezzi pixel/s con doppio raster in scala di grigi, senza riconoscimento artificiale dei caratteri. Cronologia di 144 colonne, separatore giallo per le interruzioni. USB, tono 400–1700 Hz (5 Hz), BFO (10 Hz), 14 punti di ricerca HF pubblicati o condivisi e frequenze delle reti europee in Azioni (anteprima audio di 2 s) e raccolta frequenze. Nucleo/raster in PSRAM e un task esclusivo solo durante la sessione; nessuna trasmissione o modifica hardware prevista. CI host ed ESP32 #220 superata (nucleo 360 byte); CI dispositivo #221 e ricezione reale V4 in attesa. FSK-Hell non supportato.

### SSTV Robot 36 (modalità RX sperimentale aggiuntiva)
Martin M1 rimane la modalità predefinita nel menu SSTV. Seleziona Robot 36 in Azioni → Modalità (VIS 8, 320×240 a colori, circa 36 s; visualizzazione 200×150). Task e immagine precedenti vengono liberati prima del cambio; solo il ricevitore scelto e il buffer immagine (Martin 163.840 byte, Robot 153.600 byte) in PSRAM. Sette frequenze HF condivise con anteprima audio di 2 s e raccolta frequenze; BFO, volume e pausa come prima. Nessuna ricezione VHF ISS sull'ATS Mini V4 senza modifiche, nessuna trasmissione. CI #223 superata per entrambi i nuclei e quattro immagini Robot36 (nucleo isolato 6.192 byte); CI dispositivo #224 e prove reali V4 in attesa.

### Salvataggio immagini SSTV (sperimentale)
Dopo una ricezione completa Martin M1 o Robot36: Azioni → Salva immagine. L'immagine RGB565 originale viene salvata in BMP 320×256 o 320×240 direttamente nella radice / di LittleFS con nome SSTV_ (163.906 o 153.666 byte). Un nome univoco con secondi UTC o tempo di attività identificato evita sovrascritture. Ricezione arrestata durante scrittura riga per riga e rilettura con verifica CRC32; ripresa automatica della modalità scelta. L'annullamento elimina solo il relativo file temporaneo. StorageBudget protegge 3,5 MiB di riserva DBFM più 128 KiB di margine; niente salvataggio se manca spazio. Nessun salvataggio/cancellazione automatici, formattazione o modifica delle partizioni. CI #224 per entrambe le modalità superata; CI #225 e prove reali V4 in attesa.

### JS8 nella raccolta frequenze
Tutte le undici frequenze USB JS8 esistenti in Azioni (incluse CB 24/25) sono anche nella categoria JS8 della raccolta condivisa, con anteprima audio e accesso diretto al ricevitore JS8 invariato. CI automatica #226 e verifica reale JS8 in attesa.
