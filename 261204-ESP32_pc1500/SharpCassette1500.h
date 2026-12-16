#ifndef SHARP_CASSETTE_1500_H
#define SHARP_CASSETTE_1500_H

#include <stddef.h>
#include <stdint.h>

#if defined(ARDUINO_ARCH_ESP32)
#include <driver/rmt_tx.h>
#include <driver/rmt_encoder.h>
#endif

namespace SharpCassette1500 {

// Formato cassette standard PC-1500, non SuperTape/Quick-Tape.
// Trama compatta: un bit in RAM per ogni bit del protocollo (3200 us).
size_t contaBit(size_t lunghezzaImg);
bool creaTrama(const uint8_t *img, size_t lunghezzaImg, const char *nome,
               uint8_t *trama, size_t capacita, size_t &numeroBit);
uint64_t durataMicrosecondi(size_t lunghezzaImg);

#if defined(ARDUINO_ARCH_ESP32)
// Trasmissione bloccante con RMT: impulsi prodotti a blocchi dal driver,
// senza conservare in RAM l'intera onda quadra.
class Uscita {
 public:
  Uscita() = default;
  ~Uscita();
  Uscita(const Uscita &) = delete;
  Uscita &operator=(const Uscita &) = delete;

  esp_err_t begin(int gpio);
  esp_err_t invia(const uint8_t *img, size_t lunghezzaImg, const char *nome);
  void end();

 private:
  struct Stato {
    size_t numeroBit = 0;
    size_t bit = 0;
    uint8_t periodo = 0;
  } stato;
  rmt_channel_handle_t canale = nullptr;
  rmt_encoder_handle_t encoder = nullptr;
  static size_t codifica(const void *data, size_t dataSize,
                         size_t symbolsWritten, size_t symbolsFree,
                         rmt_symbol_word_t *symbols, bool *done, void *arg);
};
#endif

} // namespace SharpCassette1500
#endif
