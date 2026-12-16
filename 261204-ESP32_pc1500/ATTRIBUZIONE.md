# Attribuzione

Le tabelle di token e le regole di conversione provengono da **Pocket Tools
for SHARP Pocket Computers 2.1**, sorgenti `bas2img_609c2d.c` e
`bin2wav_209c2d.c` forniti dall'utente. Per la decodifica di controllo è stato
usato `wav2bin_209c2d.c` dello stesso pacchetto.

Autori originali indicati nei sorgenti:

- Pocket / www.pocketmuseum.com.
- 2001–2005 Joachim Bohs.
- 2010–2013 Norbert Roll, Manfred Nosswitz, Olivier De Smet.
- 2013–2020 Torsten Muecker.

La nuova implementazione separa tokenizer, protocollo cassette e controllo
ESP32. Le abbreviazioni sono state ricavate e verificate con la funzione
`istoken` originale configurata per il PC-1500.

Avviso originale conservato nel codice, insieme alla funzione PrintVersion
adattata alla libreria C++:

> You may not use any code from the "Pocket Tools for SHARP Pocket Computers"
> project if you do not name the original authors in the code and documentation
> or if you remove this notice or the following function.

This is free software. There is NO warranty; not even for MERCHANTABILITY
or FITNESS FOR A PARTICULAR PURPOSE.
