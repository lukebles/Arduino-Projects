/*
  Conversione BASIC testuale -> IMG Sharp PC-1500 / PC-1500A.
  C++11, senza dipendenze da Arduino e senza allocazioni dinamiche.

  Tabella e regole ricavate da Pocket Tools 2.1, bas2img_609c2d.c.
  Autori originali: Joachim Bohs; Norbert Roll; Manfred Nosswitz;
  Olivier De Smet; Torsten Muecker. Vedere ATTRIBUZIONE.md.
*/
#ifndef SHARP_BASIC_1500_H
#define SHARP_BASIC_1500_H

#include <stddef.h>
#include <stdint.h>

namespace SharpBasic1500 {

enum class Errore : uint8_t {
  Nessuno,
  ArgomentoNonValido,
  ProgrammaVuoto,
  NumeroRigaMancante,
  NumeroRigaNonValido,
  RigheNonCrescenti,
  IstruzioneMancante,
  CarattereNonSupportato,
  StringaNonChiusa,
  RigaTroppoLunga,
  BufferInsufficiente,
  ProgrammaTroppoGrande
};

struct Opzioni {
  bool abbreviazioni = true; // P., G., F. e le altre abbreviazioni Pocket Tools.
  bool estensioni = false;  // Token di ROM aggiuntive, per esempio Tramsoft.
};

struct Risultato {
  Errore errore = Errore::Nessuno;
  size_t lunghezza = 0;  // Byte prodotti o necessari; zero in caso di errore.
  size_t righe = 0;      // Righe BASIC convertite prima dell'eventuale errore.
  size_t rigaTesto = 0;  // Riga fisica del sorgente, a partire da 1.
  uint16_t numeroRiga = 0; // Numero BASIC della riga corrente, se disponibile.
  size_t colonna = 0;    // Posizione nel sorgente, a partire da 1.
  bool ok() const { return errore == Errore::Nessuno; }
};

// bas: testo terminato da NUL, anche in flash memory-mapped dell'ESP32.
// img: buffer del chiamante; capacita indica il suo numero di byte.
// L'IMG non include l'EOF 0xFF: sara' aggiunto dal trasmettitore cassette.
// Con img == nullptr e capacita == 0 esegue solo il conteggio/verifica.
// Se fallisce, il buffer puo' essere parziale: non trasmetterlo.
Risultato creaImmagine(const char *bas, uint8_t *img, size_t capacita,
                      const Opzioni &opzioni = Opzioni());

// Prima passata facoltativa per sapere quanta RAM occorre allocare.
Risultato misuraImmagine(const char *bas,
                        const Opzioni &opzioni = Opzioni());

const char *descriviErrore(Errore errore);
const char *attribuzione();
void PrintVersion(); // Versione e autori sullo standard output.

} // namespace SharpBasic1500
#endif
