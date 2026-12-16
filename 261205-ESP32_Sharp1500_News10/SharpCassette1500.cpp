/*
  Protocollo da bin2wav_209c2d.c, Pocket Tools 2.1.
  Autori originali: Pocket / www.pocketmuseum.com; Torsten Muecker.
  Vedere anche attribuzione e avviso in SharpBasic1500.cpp e ATTRIBUZIONE.md.
*/
#include "SharpCassette1500.h"
#include <string.h>

#if defined(ARDUINO_ARCH_ESP32)
#include <esp_attr.h>
#include <esp_heap_caps.h>
#include <esp_idf_version.h>
#include <driver/gpio.h>
#if ESP_IDF_VERSION < ESP_IDF_VERSION_VAL(5, 3, 0)
#error "Richiesto Arduino-ESP32 3.1 o successivo (ESP-IDF >= 5.3)."
#endif
#endif

namespace SharpCassette1500 {
namespace {

constexpr uint32_t RMT_HZ = 20000000;
constexpr uint16_t SEMIPERIODO_ALTO = 3937; // 196,85 µs: 2540,005 Hz.
constexpr uint16_t SEMIPERIODO_BASSO = 2 * SEMIPERIODO_ALTO;
constexpr uint32_t TICK_PER_BIT = 16 * SEMIPERIODO_ALTO;

class Scrittore {
 public:
  explicit Scrittore(uint8_t *dati) : dati(dati) {}
  size_t posizione = 0;
  void bit(bool uno) {
    if (uno) dati[posizione >> 3] |= uint8_t(1u << (posizione & 7));
    ++posizione;
  }
  void sync(size_t n) { for (size_t i = 0; i < n; ++i) bit(true); }
  void nibble(uint8_t v) {
    bit(false);
    for (uint8_t i = 0; i < 4; ++i) bit((v >> i) & 1);
    sync(6);
  }
  void byte(uint8_t v) { nibble(v & 15); nibble(v >> 4); }
  void checksum(uint16_t somma) { byte(uint8_t(somma >> 8)); byte(uint8_t(somma)); }
 private:
  uint8_t *dati;
};

} // namespace

size_t contaBit(size_t n) {
  if (n == 0 || n > 65535) return 0;
  const size_t blocchi = (n + 1 + 79) / 80;
  // Sync iniziale, identificatore, sync intermedi e byte incorniciati.
  return 1167 + 22 * (44 + n + 2 * blocchi);
}

uint64_t durataMicrosecondi(size_t n) { return (uint64_t(contaBit(n)) * TICK_PER_BIT + (RMT_HZ / 1000000 - 1)) / (RMT_HZ / 1000000); }

bool creaTrama(const uint8_t *img, size_t n, const char *nome,
               uint8_t *trama, size_t capacita, size_t &numeroBit) {
  numeroBit = 0;
  const size_t bit = contaBit(n);
  const size_t byte = (bit + 7) / 8;
  if (!img || !nome || !trama || !bit || capacita < byte) return false;
  for (size_t i = 0; nome[i]; ++i)
    if (i >= 16 || uint8_t(nome[i]) < 32 || uint8_t(nome[i]) > 126) return false;
  memset(trama, 0, byte);
  uint8_t intestazione[40] = {};
  for (uint8_t i = 0; i < 8; ++i) intestazione[i] = 0x10 + i;
  intestazione[8] = 0x01;
  for (size_t i = 0; i < 16 && nome[i]; ++i) intestazione[9 + i] = nome[i];
  intestazione[35] = 0xC5;
  intestazione[36] = uint8_t(n >> 8);
  intestazione[37] = uint8_t(n);

  Scrittore w(trama);
  w.sync(939);
  w.nibble(0x0A);
  uint16_t somma = 0;
  for (uint8_t v : intestazione) { w.byte(v); somma += v; }
  w.checksum(somma);
  w.sync(75);

  somma = 0;
  uint8_t nelBlocco = 0;
  for (size_t i = 0; i <= n; ++i) {
    const uint8_t v = i < n ? img[i] : 0xFF;
    w.byte(v);
    somma += v;
    if (++nelBlocco == 80) {
      w.checksum(somma);
      nelBlocco = 0;
      somma = 0;
    }
  }
  if (nelBlocco) w.checksum(somma);
  w.sync(72);
  w.byte(0x55);
  w.sync(70);
  numeroBit = w.posizione;
  return numeroBit == bit;
}

#if defined(ARDUINO_ARCH_ESP32)
// Richiamata dal driver RMT anche in interrupt: niente allocazioni o stampe.
size_t IRAM_ATTR Uscita::codifica(const void *data, size_t dataSize,
                                 size_t symbolsWritten, size_t symbolsFree,
                                 rmt_symbol_word_t *symbols, bool *done, void *arg) {
  auto &s = *static_cast<Stato *>(arg);
  if (symbolsWritten == 0) { s.bit = 0; s.periodo = 0; }
  const auto *bit = static_cast<const uint8_t *>(data);
  size_t scritti = 0;
  while (scritti < symbolsFree && s.bit < s.numeroBit && (s.bit >> 3) < dataSize) {
    const bool uno = (bit[s.bit >> 3] >> (s.bit & 7)) & 1;
    rmt_symbol_word_t &v = symbols[scritti++];
    v.val = 0;
    v.duration0 = v.duration1 = uno ? SEMIPERIODO_ALTO : SEMIPERIODO_BASSO;
    v.level0 = 1;
    v.level1 = 0;
    if (++s.periodo == (uno ? 8 : 4)) { s.periodo = 0; ++s.bit; }
  }
  *done = s.bit >= s.numeroBit;
  return scritti;
}

Uscita::~Uscita() { end(); }

esp_err_t Uscita::begin(int gpio) {
  if (canale) return ESP_ERR_INVALID_STATE;
  rmt_tx_channel_config_t configurazione = {};
  configurazione.gpio_num = gpio_num_t(gpio);
  configurazione.clk_src = RMT_CLK_SRC_APB;
  configurazione.resolution_hz = RMT_HZ;
  configurazione.mem_block_symbols = 256; // ESP32-WROOM-32 classico.
  configurazione.trans_queue_depth = 1;
  esp_err_t e = rmt_new_tx_channel(&configurazione, &canale);
  if (e != ESP_OK) return e;
  rmt_simple_encoder_config_t cfgEncoder = {};
  cfgEncoder.callback = codifica;
  cfgEncoder.arg = &stato;
  cfgEncoder.min_chunk_size = 1;
  e = rmt_new_simple_encoder(&cfgEncoder, &encoder);
  if (e == ESP_OK) e = rmt_enable(canale);
  if (e != ESP_OK) end();
  return e;
}

esp_err_t Uscita::invia(const uint8_t *img, size_t n, const char *nome) {
  if (!canale || !encoder) return ESP_ERR_INVALID_STATE;
  const size_t numeroBit = contaBit(n);
  if (!numeroBit || !img || !nome) return ESP_ERR_INVALID_ARG;
  const size_t byte = (numeroBit + 7) / 8;
  // Trama in RAM interna: lettura affidabile anche dal callback in interrupt.
  auto *trama = static_cast<uint8_t *>(heap_caps_malloc(byte, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  if (!trama) return ESP_ERR_NO_MEM;
  size_t scritti = 0;
  if (!creaTrama(img, n, nome, trama, byte, scritti)) {
    heap_caps_free(trama);
    return ESP_ERR_INVALID_ARG;
  }
  stato.numeroBit = scritti;
  rmt_transmit_config_t cfg = {};
  cfg.flags.eot_level = 0;
  esp_err_t e = rmt_encoder_reset(encoder);
  if (e == ESP_OK) e = rmt_transmit(canale, encoder, trama, byte, &cfg);
  if (e == ESP_OK) {
    e = rmt_tx_wait_all_done(canale, -1); // Attende l'ultimo impulso, senza timeout.
    if (e != ESP_OK) end(); // Ferma RMT prima di liberare un buffer ancora in uso.
  }
  heap_caps_free(trama);
  return e;
}

void Uscita::end() {
  if (canale) rmt_disable(canale);
  if (encoder) { rmt_del_encoder(encoder); encoder = nullptr; }
  if (canale) { rmt_del_channel(canale); canale = nullptr; }
}
#endif

} // namespace SharpCassette1500
