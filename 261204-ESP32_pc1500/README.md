# ESP32 → Sharp PC-1500 / PC-1500A · Versione 5.0

## Installazione e libreria BASIC

L'interfaccia web riprende la pagina originale: scelta del programma, stato, avanzamento e pulsante Upload allo Sharp. Tutti i programmi risiedono esclusivamente nella radice di LittleFS; non esiste un catalogo incorporato. Non ci sono pulsanti web di gestione file o di formattazione, né formattazione automatica.

1. Conserva sul computer i sorgenti BASIC che vuoi mantenere: l'upload dell'immagine LittleFS sostituisce l'intera libreria presente sull'ESP32. Prima di aggiornare un dispositivo V4, salva eventuali programmi personalizzati dal vecchio browser.
2. Estrai lo ZIP e apri `261204-ESP32_pc1500.ino` con Arduino IDE. Seleziona ESP32 Dev Module (ESP32-WROOM-32), core Espressif 3.1 o successivo 3.x, Flash Size 4 MB, Partition Scheme **Huge APP (3MB No OTA/1MB SPIFFS)**, Erase All Flash Before Sketch Upload **Disabled**. Mantieni le altre impostazioni già funzionanti e carica lo sketch.
3. Per Arduino IDE 2.2.1 o successivo, se non hai già installato l'uploader, scarica il file `.vsix` da https://github.com/earlephilhower/arduino-littlefs-upload/releases e copialo in `~/.arduinoIDE/plugins/` sul Mac, con IDE chiuso. Riapri l'IDE.
4. Aggiungi o rimuovi i file `.bas` nella cartella `data/` accanto allo sketch. Chiudi il monitor seriale, premi Cmd+Shift+P e seleziona **Upload LittleFS to Pico/ESP8266/ESP32**. Questo riscrive il filesystem e non lo sketch. Non occorre ricompilare lo sketch per modificare soltanto la libreria.
5. Riavvia l'ESP32, collegati al Wi-Fi aperto **sharp-pc-1500** e apri **http://192.168.4.1/**. Ricarica la pagina dopo ogni aggiornamento. Il menu presenta in ordine alfabetico i file disponibili, senza distinzione.
6. Seleziona un programma. Sullo Sharp in modalità RUN digita `CLOAD` e premi ENTER; poi premi Upload allo Sharp nel browser. Dopo l'invio, verifica che CLOAD sia terminato correttamente e digita `RUN`.

I nomi dei file devono avere estensione minuscola `.bas` e un nome base di 1–16 caratteri ASCII (lettere, cifre, trattino o underscore). Il sorgente deve essere ASCII, massimo 65536 byte e IMG tokenizzata non oltre 16384 byte. Quest'ultimo è un limite del firmware, non una garanzia che lo Sharp abbia RAM sufficiente. La tokenizzazione avviene al momento dell'invio. Se il menu è vuoto o i programmi non sono disponibili, controlla il caricamento da IDE e il monitor seriale a 115200 baud. La rete AP rimane aperta come nel progetto originale.

## Elenco iniziale (tutti file normali)

| File | IMG tokenizzata | Funzione |
| --- | ---: | --- |
| CIAOLUCA.bas | 19 B | Saluto / test trasferimento |
| MICROMUR.bas | 2007 B | Gioco |
| PC-SYNTHE.bas | 1749 B | Sintetizzatore |
| PLOT2R.bas | 1451 B | Grafico cartesiano 2D |
| PLOT2P.bas | 1493 B | Grafico polare 2D |
| PLOT3R.bas | 1693 B | Grafico cartesiano 3D |
| PLOT3C.bas | 1667 B | Grafico cilindrico 3D |
| SPIRO4.bas | 3267 B | Versione con routine macchina del vecchio catalogo |
| SPIRO4-BASIC.bas | 462 B | Versione BASIC pura, già presente come file separato |
| BANNER.bas | 4615 B | Nuovo font originale CE-150 ingrossato, maiuscole |
| BANNER-ESTESO.bas | 6041 B | Nuovo font con minuscole, richiede espansione RAM |
| BANNER-BLOCCHI.bas | 2935 B | Vecchia versione 5×7 conservata |

I quattro PLOT sono i listati Tandy e modificano in memoria parte del proprio BASIC per impostare la funzione. MICROMUR e PC-SYNTHE scrivono ed eseguono routine macchina rispettivamente a &7050 e &7150: usare solo con memoria scrivibile configurata correttamente. SPIRO4 contiene le routine macchina dell'ultima versione incorporata: prima del CLOAD, solo per questo programma, può essere necessario riservare memoria con `NEW &4600` in modalità PRO, come richiesto dal suo controllo iniziale. Questo cancella il programma BASIC presente: salvare prima ciò che serve. Non usare indiscriminatamente questo comando per gli altri programmi. SPIRO4-BASIC è la versione precedente senza POKE/CALL e non richiede quella preparazione.

## Materiale e collegamenti

- ESP32 DevKit con modulo **ESP32-WROOM-32 classico**.
- R1 da 1 kΩ, potenziometro/trimmer lineare P1 da 10 kΩ, condensatore C1
  non polarizzato da 1 µF, jack mono da 3,5 mm. Nessun pulsante fisico.
- Alimentazione USB dell'ESP32 e alimentazione ordinaria di Sharp/CE-150.

| Da | A |
| --- | --- |
| GPIO 25 | Resistenza R1 da 1 kΩ |
| Altro capo di R1 | Un terminale esterno di P1 |
| Altro terminale esterno di P1 | GND ESP32 |
| Cursore centrale di P1 | Condensatore C1 da 1 µF non polarizzato |
| Altro capo di C1 | Punta del jack mono |
| Corpo del jack mono | GND ESP32 |
| Jack mono | Presa EAR della CE-150 |

Usare il circuito di regolazione e accoppiamento dello schema; il GPIO non
si collega direttamente al jack. Iniziare con P1 a metà corsa e regolare
durante le prove. GPIO 27 non è più usato. REM0/REM1 restano liberi.
Pin e memoria RMT sono configurati per il WROOM-32: altre varianti richiedono
di adattarli. Il livello elettrico ottimale richiede la prova sulla CE-150 reale.


## Fonti dei programmi

- Micromur, Jean-Marc Verniajou, Hebdogiciel.
- PC-synthe, adattamento da Mini-synthe e Piano, L'Ordinateur de Poche.
- PC-2 Math Plotter, Tandy Corporation (1982).
- Protocollo cassette e token della libreria basati su Pocket Tools 2.1.
  Vedi ATTRIBUZIONE.md.

## BANNER: font vettoriale CE-150

Il nuovo BANNER parte dalle coordinate del font effettivo della stampante CE-150, decodificate dalla tabella a partire da A000 della ROM, non dal font a matrice del display. Le polilinee originali sono state ingrossate in sagome con contorni esterni e fori, giunzioni a spigolo e una griglia virtuale di 1/8 di unità font. Non è una copia esatta dell'aspetto del tratto sottile: l'ingrossamento è una scelta grafica. Vedi `BANNER_anteprima.png`, simulazione della geometria utilizzata, non fotografia della stampa.

- TESTO: fino a 80 caratteri ASCII nella stringa. BANNER usa maiuscole, cifre e simboli ASCII 32–90 con glifi presenti nella ROM; converte a maiuscolo. Il carattere apostrofo 27H non è disegnato nella ROM. I caratteri fuori intervallo vengono sostituiti da ?. BANNER-ESTESO conserva anche le minuscole e il resto dei codici 32–126, comprese le particolarità Sharp (ad es. 5B = radice, 5C = yen, 5D = pi e alcuni glifi assenti).
- ALTEZZA MM: 5–40, altezza nominale delle maiuscole. Il programma calcola una scala comune al testo estendendo l'ingombro nominale per caratteri che salgono/scendono oltre tale altezza, per rimanere entro la carta. Singoli glifi possono essere più bassi, ad es. i simboli e le minuscole. I passi reali sono arrotondati a 0,2 mm.
- LARGHEZZA %: 50–150, scala longitudinale rispetto al font originale.
- STILE 1: bordo sottile, interno vuoto; 2: bordo spesso, interno vuoto; 3: bordo sottile, riempimento; 4: bordo spesso, riempimento.
- PASSO 1–10: solo 3/4; distanza tra righe verticali di 0,2–2 mm.
- PENNA INTERNO: solo 3/4, da 0 a 3. PENNA BORDO: 0–3. I numeri sono le posizioni del portapenne: i colori effettivi dipendono dai pennini montati.
- STAMPA 1=SI: conferma; altri numeri terminano.

Il riempimento è calcolato tramite intersezioni con le sagome (regola pari/dispari), perpendicolarmente al rotolo, con direzione alternata; non vengono stampati punti separati lungo la linea. Il contorno è disegnato dopo il riempimento e richiede alcuni movimenti locali avanti/indietro. Il bordo spesso è realizzato con la passata centrale e quattro passate spostate di un passo meccanico: lo spessore effettivo dipende dal pennino, indicativamente intorno a 0,6 mm. Non tirare la carta durante la stampa. La scelta del colore del bordo è indipendente da quella interna.

Prima prova: testo `CIAO`, altezza 15 mm, larghezza 100, stile 3, passo 5, penna interno 1, penna bordo 0; poi prova `O B A 0` per i fori e i quattro stili. BANNER usa solo BASIC, non POKE o CALL. Il PC-1500A standard offre 5946 byte per programmi e dati secondo il manuale: la versione compatta occupa 4615 byte di IMG più memoria per variabili e array. È stata ridotta per questa configurazione ma lo spazio residuo va verificato con STATUS 0 sulla tua macchina; BANNER-ESTESO (6041 byte prima delle variabili) richiede espansione. Se hai riservato memoria per programmi macchina, potrebbe essere necessario ripristinare la configurazione BASIC ordinaria secondo il manuale prima di caricare BANNER; prima salva il programma e qualsiasi routine importante.

## Controlli e manutenzione

Le librerie `SharpBasic1500` e `SharpCassette1500` sono conservate senza modifiche rispetto allo ZIP precedente. Il tokenizer C++ è stato compilato sul computer e tutti i dodici sorgenti sono stati convertiti con successo. La geometria font è stata verificata per chiusura dei contorni, dimensione massima degli array, numero pari di intersezioni verticali e massimo 8 intersezioni per scansione. Il JavaScript della pagina originale ripristinata è stato controllato sintatticamente; sono state rimosse anche le route di modifica/formattazione del filesystem. La compilazione Arduino, il montaggio LittleFS, l'esecuzione BASIC e la stampa vera non sono stati collaudati sull'hardware in questa revisione. Il tokenizer non è un interprete BASIC e non verifica la correttezza semantica dei comandi.

Il generatore Python in `tools/genera_banner.py` ricostruisce le sagome dai dati vettoriali trascritti dalla ROM e produce il sorgente BASIC e l'anteprima. Per usarlo: `python -m pip install shapely matplotlib` e `python tools/genera_banner.py`; aggiungere `--full` per la variante estesa. Non è necessario per usare l'ESP32. Le fonti dei programmi originari sono riportate anche in ATTRIBUZIONE.md.

### Riferimenti specifici

- tinue, GitHub, *Sharp PC-1500 ROM images*: https://github.com/tinue/PC-1500-ROM
- tinue, *CE-150.asm*, tabella CHR_STROKES_TBL / CHR_VEC_TBL a A000–A28A, formato dei tratti: https://github.com/tinue/PC-1500-ROM/blob/main/disasm/ce150/CE-150.asm
- Sharp, *PC-1500A Instruction Manual*, memoria, STATUS e capitolo stampante: https://pockemul.com/wp-content/uploads/2020/05/PC1500A_OM_EN.pdf
