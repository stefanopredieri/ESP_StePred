/*
 * oled_utils.h — testo, layout ed elementi grafici per display SSD1306
 * Versione 3 — testo, layout, grafica, forme, animazioni
 *
 *   #include "oled_utils.h"
 *   Adafruit_SSD1306 display(128, 64, &Wire, -1);
 *   oled_init(display);
 *
 * Regole generali
 *  - Il testo va a capo da solo (a parole) e non esce mai dallo schermo:
 *    le righe che non entrano in verticale non vengono disegnate.
 *  - Il testo invertito ha un bordo bianco attorno (padding, default 2 px).
 *  - Le coordinate (x, y) indicano sempre l'angolo in alto a sinistra
 *    dell'elemento, bordo compreso.
 *  - Tutto viene disegnato nel buffer: lo schermo cambia solo con oled_aggiorna().
 */
#pragma once
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---------- font di default ----------
#define OLED_LARG_CAR 6   // 5 px carattere + 1 px spazio
#define OLED_ALT_CAR  8   // 7 px carattere + 1 px spazio

enum Allinea { SX, CENTRO, DX };

// ---------- stato interno ----------
static Adafruit_SSD1306 *_oled = nullptr;
static int16_t _oled_y          = 0;   // y della prossima riga
static uint8_t _oled_interlinea = 2;   // px extra tra le righe
static uint8_t _oled_margine    = 0;   // margine sx/dx
static uint8_t _oled_pad        = 2;   // bordo attorno al testo invertito


// =====================================================================
//  FUNZIONI INTERNE
// =====================================================================

// Larghezza VISIBILE di n caratteri (senza lo spazio finale)
inline int16_t _oled_vis(int n, uint8_t size) {
  return n > 0 ? n * OLED_LARG_CAR * size - size : 0;
}

// Spostamento per allineare un oggetto largo w in uno spazio largo spazio
inline int16_t _oled_offset(Allinea a, int16_t spazio, int16_t w) {
  if (a == CENTRO) return (spazio - w) / 2;
  if (a == DX)     return spazio - w;
  return 0;
}

// Estrae la prossima riga (max maxc caratteri) a partire da pos.
// Va a capo sugli spazi; spezza le parole solo se più lunghe di una riga.
// Rispetta anche '\n'.
inline String _oled_prossima_riga(const String &t, int &pos, int maxc) {
  int n = t.length();
  while (pos < n && t[pos] == ' ') pos++;          // salta spazi iniziali

  int fine = pos, spazio = -1;
  while (fine < n && t[fine] != '\n' && (fine - pos) < maxc) {
    if (t[fine] == ' ') spazio = fine;
    fine++;
  }

  String riga;
  if (fine >= n || t[fine] == '\n' || t[fine] == ' ') {
    riga = t.substring(pos, fine);                 // testo finito / a capo / spazio
    pos = fine + 1;
  } else if (spazio > pos) {
    riga = t.substring(pos, spazio);               // spezza all'ultimo spazio
    pos = spazio + 1;
  } else {
    riga = t.substring(pos, fine);                 // parola troppo lunga: taglio
    pos = fine;
  }
  riga.trim();
  return riga;
}

// Taglia un testo a maxc caratteri
inline String _oled_taglia(const String &t, int maxc) {
  if (maxc <= 0) return "";
  return (int)t.length() > maxc ? t.substring(0, maxc) : t;
}

// Imposta size e colore del testo (sfondo trasparente)
inline void _oled_stile(uint8_t size, bool nero) {
  _oled->setTextSize(size);
  _oled->setTextColor(nero ? SSD1306_BLACK : SSD1306_WHITE);
}

// Cuore della libreria: blocco di testo con a capo automatico.
//   x0, larg : area orizzontale disponibile
//   y        : bordo superiore del blocco
//   y_max    : limite inferiore (escluso)
//   disegna  : false = misura soltanto
//   completo : (opzionale) false se qualche riga non è entrata
// Ritorna l'altezza del blocco (0 se non entra nulla).
inline int16_t _oled_blocco(int16_t x0, int16_t larg, int16_t y,
                            const String &testo, uint8_t size, Allinea a,
                            bool inv, int16_t y_max, bool disegna = true,
                            bool *completo = nullptr) {
  int16_t pad   = inv ? _oled_pad : 0;
  int16_t passo = OLED_ALT_CAR * size + _oled_interlinea;
  int16_t h_ult = inv ? 7 * size : OLED_ALT_CAR * size;   // altezza ultima riga
  int     maxc  = (larg - 2 * pad + size) / (OLED_LARG_CAR * size);
  if (completo) *completo = false;
  if (maxc < 1) return 0;

  // 1° passaggio: conta righe e larghezza massima
  int n = 0, pos = 0, len = testo.length();
  int16_t wmax = 0;
  while (pos < len) {
    String r = _oled_prossima_riga(testo, pos, maxc);
    int16_t w = _oled_vis(r.length(), size);
    if (w > wmax) wmax = w;
    n++;
  }
  if (n == 0) return 0;

  // quante righe entrano in verticale
  int ok = 0;
  while (ok < n && y + 2 * pad + ok * passo + h_ult <= y_max) ok++;
  if (completo) *completo = (ok == n);
  if (ok == 0) return 0;

  int16_t box_w = wmax + 2 * pad;
  int16_t box_h = 2 * pad + (ok - 1) * passo + h_ult;
  if (!disegna) return box_h;

  int16_t box_x = x0 + _oled_offset(a, larg, box_w);
  if (inv) {
    if (pad >= 2) _oled->fillRoundRect(box_x, y, box_w, box_h, 2, SSD1306_WHITE);
    else          _oled->fillRect(box_x, y, box_w, box_h, SSD1306_WHITE);
  }
  _oled_stile(size, inv);

  // 2° passaggio: disegna
  pos = 0;
  for (int i = 0; i < ok; i++) {
    String r = _oled_prossima_riga(testo, pos, maxc);
    int16_t lx = box_x + pad + _oled_offset(a, wmax, _oled_vis(r.length(), size));
    _oled->setCursor(lx, y + pad + i * passo);
    _oled->print(r);
  }
  return box_h;
}

inline int16_t _oled_W() { return _oled->width(); }
inline int16_t _oled_H() { return _oled->height(); }
inline int16_t _oled_larg_utile() { return _oled_W() - 2 * _oled_margine; }


// =====================================================================
//  BASE
// =====================================================================

inline void oled_pulisci() {
  _oled->clearDisplay();
  _oled_y = 0;
}

inline void oled_aggiorna() {
  _oled->display();
}

inline bool oled_init(Adafruit_SSD1306 &d,
                      uint8_t indirizzo  = 0x3C,
                      uint8_t interlinea = 2,
                      uint8_t margine    = 0,
                      uint8_t pad        = 2) {
  _oled = &d;
  if (!_oled->begin(SSD1306_SWITCHCAPVCC, indirizzo)) return false;
  _oled->setTextWrap(false);   // il wrap lo gestisce la libreria
  _oled->cp437(true);          // "\xF8" = simbolo °
  _oled_interlinea = interlinea;
  _oled_margine    = margine;
  _oled_pad        = pad;
  oled_pulisci();
  oled_aggiorna();
  return true;
}

inline void oled_imposta_interlinea(uint8_t px) { _oled_interlinea = px; }
inline void oled_imposta_margine(uint8_t px)    { _oled_margine = px; }
inline void oled_imposta_pad(uint8_t px)        { _oled_pad = px; }


// =====================================================================
//  MISURE
// =====================================================================

// Larghezza visibile di un testo su una riga
inline uint16_t oled_larghezza(const String &testo, uint8_t size = 1) {
  return _oled_vis(testo.length(), size);
}

// Altezza di una riga di testo (8 * size)
inline uint8_t oled_altezza(uint8_t size = 1) {
  return OLED_ALT_CAR * size;
}

// Caratteri che stanno in una riga (margini esclusi)
inline uint8_t oled_max_caratteri(uint8_t size = 1) {
  return (_oled_larg_utile() + size) / (OLED_LARG_CAR * size);
}

// Altezza che occuperebbe un testo con l'a capo automatico (senza disegnarlo)
inline int16_t oled_misura(const String &testo, uint8_t size = 1, bool inv = false,
                           int16_t larghezza = -1) {
  if (larghezza < 0) larghezza = _oled_larg_utile();
  return _oled_blocco(0, larghezza, 0, testo, size, SX, inv, 32767, false);
}


// =====================================================================
//  CURSORE DI RIGA
// =====================================================================

inline int16_t oled_y()               { return _oled_y; }
inline void    oled_vai_a(int16_t y)  { _oled_y = y; }
inline void    oled_spazio(int16_t px){ _oled_y += px; }

// Spazio verticale rimasto sotto il cursore
inline int16_t oled_spazio_rimasto()  { return _oled_H() - _oled_y; }


// =====================================================================
//  TESTO
// =====================================================================

// Testo con a capo automatico alla y corrente; poi il cursore scende.
// Ritorna false se il testo non è entrato tutto.
inline bool oled_riga(const String &testo, uint8_t size = 1,
                      Allinea a = SX, bool inv = false) {
  bool completo;
  int16_t h = _oled_blocco(_oled_margine, _oled_larg_utile(), _oled_y,
                           testo, size, a, inv, _oled_H(), true, &completo);
  if (h > 0) _oled_y += h + _oled_interlinea;
  return completo;
}

// Testo in posizione libera (x, y), va a capo entro il bordo destro
// dello schermo (o entro 'larghezza' se indicata). Non sposta il cursore.
// Ritorna l'altezza occupata.
inline int16_t oled_testo(int16_t x, int16_t y, const String &testo,
                          uint8_t size = 1, bool inv = false,
                          int16_t larghezza = -1) {
  if (larghezza < 0) larghezza = _oled_W() - _oled_margine - x;
  return _oled_blocco(x, larghezza, y, testo, size, SX, inv, _oled_H());
}

// Testo allineato alla y indicata. Non sposta il cursore.
inline int16_t oled_testo_allineato(int16_t y, const String &testo, uint8_t size = 1,
                                    Allinea a = SX, bool inv = false) {
  return _oled_blocco(_oled_margine, _oled_larg_utile(), y,
                      testo, size, a, inv, _oled_H());
}

// Etichetta a sinistra, valore a destra (una riga sola).
// Se non c'è spazio l'etichetta viene accorciata.
inline bool oled_valore(const String &etichetta, const String &valore, uint8_t size = 1) {
  int16_t h = OLED_ALT_CAR * size;
  if (_oled_y + h > _oled_H()) return false;

  int16_t larg   = _oled_larg_utile();
  int16_t w_val  = _oled_vis(valore.length(), size);
  int     max_et = (larg - w_val - OLED_LARG_CAR * size) / (OLED_LARG_CAR * size);

  _oled_stile(size, false);
  _oled->setCursor(_oled_margine, _oled_y);
  _oled->print(_oled_taglia(etichetta, max_et));
  _oled->setCursor(_oled_margine + larg - w_val, _oled_y);
  _oled->print(valore);

  _oled_y += h + _oled_interlinea;
  return true;
}

// Fascia piena a tutta larghezza con testo centrato in negativo
inline void oled_titolo(const String &testo, uint8_t size = 1) {
  int16_t h = 7 * size + 2 * _oled_pad;
  if (_oled_y + h > _oled_H()) return;
  _oled->fillRect(0, _oled_y, _oled_W(), h, SSD1306_WHITE);

  int maxc = (_oled_W() - 2 * _oled_pad + size) / (OLED_LARG_CAR * size);
  String t = _oled_taglia(testo, maxc);
  _oled_stile(size, true);
  _oled->setCursor((_oled_W() - _oled_vis(t.length(), size)) / 2, _oled_y + _oled_pad);
  _oled->print(t);

  _oled_y += h + _oled_interlinea;
}


// =====================================================================
//  ELEMENTI DI LAYOUT (usano il cursore di riga)
// =====================================================================

inline void oled_separatore(uint8_t spazio = 2) {
  _oled_y += spazio;
  _oled->drawFastHLine(_oled_margine, _oled_y, _oled_larg_utile(), SSD1306_WHITE);
  _oled_y += 1 + spazio;
}

// Separatore tratteggiato
inline void oled_separatore_tratteggiato(uint8_t spazio = 2, uint8_t passo = 3) {
  _oled_y += spazio;
  for (int16_t x = _oled_margine; x < _oled_W() - _oled_margine; x += passo)
    _oled->drawPixel(x, _oled_y, SSD1306_WHITE);
  _oled_y += 1 + spazio;
}


// =====================================================================
//  ELEMENTI GRAFICI (posizione libera)
// =====================================================================

// ---------- barre ----------

// Barra orizzontale con bordo
inline void oled_barra_xy(int16_t x, int16_t y, int16_t w, int16_t h, float perc) {
  perc = constrain(perc, 0, 100);
  _oled->drawRect(x, y, w, h, SSD1306_WHITE);
  int16_t pieno = (int16_t)((w - 4) * perc / 100.0 + 0.5);
  if (pieno > 0) _oled->fillRect(x + 2, y + 2, pieno, h - 4, SSD1306_WHITE);
}

// Barra verticale (si riempie dal basso)
inline void oled_barra_v(int16_t x, int16_t y, int16_t w, int16_t h, float perc) {
  perc = constrain(perc, 0, 100);
  _oled->drawRect(x, y, w, h, SSD1306_WHITE);
  int16_t pieno = (int16_t)((h - 4) * perc / 100.0 + 0.5);
  if (pieno > 0) _oled->fillRect(x + 2, y + h - 2 - pieno, w - 4, pieno, SSD1306_WHITE);
}

// Barra a tutta larghezza alla y corrente (usa il cursore di riga)
inline void oled_barra(float perc, uint8_t altezza = 7) {
  if (_oled_y + altezza > _oled_H()) return;
  oled_barra_xy(_oled_margine, _oled_y, _oled_larg_utile(), altezza, perc);
  _oled_y += altezza + _oled_interlinea;
}

// ---------- cornice ----------

// Riquadro con angoli arrotondati e, se indicato, un'etichetta
// invertita in alto a sinistra (linguetta).
// Ritorna la y da cui iniziare a scrivere il contenuto.
inline int16_t oled_cornice(int16_t x, int16_t y, int16_t w, int16_t h,
                            const String &titolo = "", uint8_t raggio = 3) {
  _oled->drawRoundRect(x, y, w, h, raggio, SSD1306_WHITE);
  if (titolo.length() == 0) return y + 3;

  int maxc = (w - 2 * _oled_pad - 2 * raggio + 1) / OLED_LARG_CAR;
  String t = _oled_taglia(titolo, maxc);
  int16_t tw = _oled_vis(t.length(), 1) + 2 * _oled_pad;
  int16_t th = 7 + 2 * _oled_pad;
  _oled->fillRoundRect(x, y, tw + raggio, th, raggio, SSD1306_WHITE);
  _oled_stile(1, true);
  _oled->setCursor(x + _oled_pad + 1, y + _oled_pad);
  _oled->print(t);
  return y + th + 2;
}

// ---------- icone di stato ----------

// Batteria 14x7 px. inv = true per disegnarla nera (es. dentro oled_titolo)
inline void oled_batteria(int16_t x, int16_t y, float perc, bool inv = false) {
  uint16_t c = inv ? SSD1306_BLACK : SSD1306_WHITE;
  perc = constrain(perc, 0, 100);
  _oled->drawRect(x, y, 12, 7, c);
  _oled->fillRect(x + 12, y + 2, 2, 3, c);
  int16_t pieno = (int16_t)(8 * perc / 100.0 + 0.5);
  if (pieno > 0) _oled->fillRect(x + 2, y + 2, pieno, 3, c);
}

// Tacche di segnale 11x8 px, livello 0-4. inv = true per disegnarle nere
inline void oled_segnale(int16_t x, int16_t y, uint8_t livello, bool inv = false) {
  uint16_t c = inv ? SSD1306_BLACK : SSD1306_WHITE;
  for (uint8_t i = 0; i < 4; i++) {
    int16_t h  = 2 + 2 * i;
    int16_t bx = x + i * 3;
    if (i < livello) _oled->fillRect(bx, y + 8 - h, 2, h, c);
    else             _oled->drawFastHLine(bx, y + 7, 2, c);
  }
}

// Icone 8x8 (1 byte per riga, bit più a sinistra = pixel a sinistra)
static const uint8_t ICONA_TERMOMETRO[8] PROGMEM = {0x18,0x1A,0x18,0x1A,0x3C,0x7E,0x7E,0x3C};
static const uint8_t ICONA_GOCCIA[8]     PROGMEM = {0x18,0x18,0x3C,0x7E,0x7E,0x7E,0x3C,0x00};
static const uint8_t ICONA_OK[8]         PROGMEM = {0x00,0x01,0x03,0x86,0xCC,0x78,0x30,0x00};
static const uint8_t ICONA_ERRORE[8]     PROGMEM = {0xC3,0xE7,0x7E,0x3C,0x3C,0x7E,0xE7,0xC3};
static const uint8_t ICONA_ATTENZIONE[8] PROGMEM = {0x18,0x3C,0x24,0x66,0x7E,0xE7,0xFF,0x00};
static const uint8_t ICONA_PRESSIONE[8]  PROGMEM = {0x3C,0x42,0x99,0xA5,0xA5,0x81,0x42,0x3C};

inline void oled_icona(int16_t x, int16_t y, const uint8_t *icona, bool inv = false) {
  if (inv) {
    _oled->fillRect(x - 1, y - 1, 10, 10, SSD1306_WHITE);
    _oled->drawBitmap(x, y, icona, 8, 8, SSD1306_BLACK);
  } else {
    _oled->drawBitmap(x, y, icona, 8, 8, SSD1306_WHITE);
  }
}

// Icona + testo sulla stessa riga, alla y corrente
inline bool oled_riga_icona(const uint8_t *icona, const String &testo, uint8_t size = 1) {
  int16_t h = OLED_ALT_CAR * size;
  if (_oled_y + max((int16_t)8, h) > _oled_H()) return false;
  int16_t iy = _oled_y + (h - 8) / 2;
  if (iy < _oled_y) iy = _oled_y;
  oled_icona(_oled_margine, iy, icona);
  int16_t tx = _oled_margine + 11;
  int maxc = (_oled_W() - _oled_margine - tx + size) / (OLED_LARG_CAR * size);
  _oled_stile(size, false);
  _oled->setCursor(tx, _oled_y + (h < 8 ? (8 - h) / 2 : 0));
  _oled->print(_oled_taglia(testo, maxc));
  _oled_y += max((int16_t)8, h) + _oled_interlinea;
  return true;
}

// ---------- indicatore a lancetta ----------

// Semicerchio con lancetta. (cx, cy) = centro della base, r = raggio
inline void oled_indicatore(int16_t cx, int16_t cy, int16_t r, float perc) {
  perc = constrain(perc, 0, 100);
  int16_t px = cx - r, py = cy;
  for (int a = 180; a >= 0; a -= 6) {                    // arco
    float rad = a * PI / 180.0;
    int16_t nx = cx + (int16_t)round(r * cos(rad));
    int16_t ny = cy - (int16_t)round(r * sin(rad));
    _oled->drawLine(px, py, nx, ny, SSD1306_WHITE);
    px = nx; py = ny;
  }
  for (int i = 0; i <= 4; i++) {                         // tacche 0-25-50-75-100
    float rad = (180 - i * 45) * PI / 180.0;
    _oled->drawLine(cx + (int16_t)round((r - 3) * cos(rad)), cy - (int16_t)round((r - 3) * sin(rad)),
                    cx + (int16_t)round(r * cos(rad)),       cy - (int16_t)round(r * sin(rad)),
                    SSD1306_WHITE);
  }
  float rad = (180 - perc * 1.8) * PI / 180.0;           // lancetta
  _oled->drawLine(cx, cy, cx + (int16_t)round((r - 5) * cos(rad)),
                  cy - (int16_t)round((r - 5) * sin(rad)), SSD1306_WHITE);
  _oled->fillCircle(cx, cy, 2, SSD1306_WHITE);
}

// ---------- grafico storico ----------

// Grafico a linea dentro un riquadro.
// Se vmin == vmax la scala si calcola da sola sui dati.
inline void oled_grafico(int16_t x, int16_t y, int16_t w, int16_t h,
                         const float *valori, int n,
                         float vmin = 0, float vmax = 0) {
  _oled->drawRect(x, y, w, h, SSD1306_WHITE);
  if (n < 2) return;
  if (vmin == vmax) {
    vmin = vmax = valori[0];
    for (int i = 1; i < n; i++) {
      if (valori[i] < vmin) vmin = valori[i];
      if (valori[i] > vmax) vmax = valori[i];
    }
    if (vmin == vmax) { vmin -= 1; vmax += 1; }
  }
  int16_t ix = x + 2, iy = y + 2, iw = w - 4, ih = h - 4;
  int16_t px = 0, py = 0;
  for (int i = 0; i < n; i++) {
    float v = constrain(valori[i], vmin, vmax);
    int16_t gx = ix + (int32_t)i * (iw - 1) / (n - 1);
    int16_t gy = iy + ih - 1 - (int16_t)((v - vmin) * (ih - 1) / (vmax - vmin) + 0.5);
    if (i > 0) _oled->drawLine(px, py, gx, gy, SSD1306_WHITE);
    px = gx; py = gy;
  }
}

// Aggiunge un valore in fondo allo storico (scorre a sinistra)
inline void oled_storico_aggiungi(float *storico, int n, float valore) {
  for (int i = 0; i < n - 1; i++) storico[i] = storico[i + 1];
  storico[n - 1] = valore;
}

// ---------- menu ----------

// Lista di voci a partire dalla y corrente; la voce selezionata è invertita.
// Se le voci non entrano, scorre e mostra una barra di scorrimento.
inline void oled_menu(const char *voci[], uint8_t n, uint8_t sel, uint8_t size = 1) {
  int16_t passo    = 7 * size + 2 * _oled_pad;
  int16_t visibili = (_oled_H() - _oled_y) / passo;
  if (visibili < 1 || n == 0) return;
  if (sel >= n) sel = n - 1;

  uint8_t primo = (sel >= visibili) ? sel - visibili + 1 : 0;
  bool    scroll = n > visibili;
  int16_t larg   = _oled_larg_utile() - (scroll ? 4 : 0);
  int     maxc   = (larg - 2 * _oled_pad + size) / (OLED_LARG_CAR * size);
  uint8_t mostrate = min((int)visibili, (int)(n - primo));

  for (uint8_t i = 0; i < mostrate; i++) {
    uint8_t idx = primo + i;
    int16_t y   = _oled_y + i * passo;
    bool    s   = (idx == sel);
    if (s) _oled->fillRoundRect(_oled_margine, y, larg, passo, 2, SSD1306_WHITE);
    _oled_stile(size, s);
    _oled->setCursor(_oled_margine + _oled_pad, y + _oled_pad);
    _oled->print(_oled_taglia(voci[idx], maxc));
  }

  if (scroll) {
    int16_t bx = _oled_W() - _oled_margine - 2;
    int16_t th = mostrate * passo;
    for (int16_t yy = _oled_y; yy < _oled_y + th; yy += 2)
      _oled->drawPixel(bx, yy, SSD1306_WHITE);           // binario tratteggiato
    int16_t ch = max((int16_t)3, (int16_t)(th * visibili / n));
    int16_t cy = _oled_y + (int32_t)(th - ch) * primo / (n - visibili);
    _oled->fillRect(bx - 1, cy, 3, ch, SSD1306_WHITE);
  }
  _oled_y += mostrate * passo + _oled_interlinea;
}

// ---------- popup ----------

// Finestra centrata sopra a quello che c'è già sullo schermo
inline void oled_popup(const String &testo, const String &titolo = "") {
  int16_t W = _oled_W(), H = _oled_H();
  int16_t bw = W - 16, bx = 8, in = 4;
  int16_t tb = titolo.length() ? 7 + 2 * _oled_pad : 0;
  int16_t th = _oled_blocco(0, bw - 2 * in, 0, testo, 1, CENTRO, false, 32767, false);
  int16_t bh = tb + 2 * in + th - 1;
  if (bh > H) bh = H;
  int16_t by = (H - bh) / 2;

  _oled->fillRect(bx - 2, by - 2, bw + 4, bh + 4, SSD1306_BLACK);  // pulisce dietro
  _oled->drawRect(bx, by, bw, bh, SSD1306_WHITE);
  if (tb) {
    _oled->fillRect(bx, by, bw, tb, SSD1306_WHITE);
    int maxc = (bw - 2 * _oled_pad + 1) / OLED_LARG_CAR;
    String t = _oled_taglia(titolo, maxc);
    _oled_stile(1, true);
    _oled->setCursor(bx + (bw - _oled_vis(t.length(), 1)) / 2, by + _oled_pad);
    _oled->print(t);
  }
  _oled_blocco(bx + in, bw - 2 * in, by + tb + in, testo, 1, CENTRO, false, by + bh - 1);
}


// #####################################################################
//
//  FORME
//
// #####################################################################

// ---------- posizioni comode ----------
// Si possono usare al posto delle coordinate, anche con uno spostamento:
//   oled_cerchio(X_CENTRO, Y_CENTRO, 20);
//   oled_rettangolo(X_DX - 4, Y_ALTO + 4, 30, 12);
#define X_SX      (-20000)
#define X_CENTRO  (-15000)
#define X_DX      (-10000)
#define Y_ALTO    X_SX
#define Y_CENTRO  X_CENTRO
#define Y_BASSO   X_DX
#define _OLED_POS_RANGE 1000

// v      = coordinata (numero o posizione comoda)
// lato   = larghezza o altezza dello schermo
// dim    = dimensione della forma lungo quell'asse
// centro = true se la coordinata indica il centro della forma
inline int16_t _oled_pos(int16_t v, int16_t lato, int16_t dim, int16_t m, bool centro) {
  int16_t base, off;
  if (abs(v - X_SX) <= _OLED_POS_RANGE) {
    off = v - X_SX;     base = m + (centro ? dim / 2 : 0);
  } else if (abs(v - X_CENTRO) <= _OLED_POS_RANGE) {
    off = v - X_CENTRO; base = centro ? lato / 2 : (lato - dim) / 2;
  } else if (abs(v - X_DX) <= _OLED_POS_RANGE) {
    off = v - X_DX;     base = lato - m - dim + (centro ? dim / 2 : 0);
  } else {
    return v;                                   // coordinata normale
  }
  return base + off;
}
inline int16_t _oled_px(int16_t x, int16_t dim, bool centro) {
  return _oled_pos(x, _oled_W(), dim, _oled_margine, centro);
}
inline int16_t _oled_py(int16_t y, int16_t dim, bool centro) {
  return _oled_pos(y, _oled_H(), dim, 0, centro);
}

// ---------- misure in cm / mm ----------
static float _oled_mm_px = 0.17f;   // lato di un pixel in mm (OLED 0,96" 128x64)

inline void    oled_imposta_mm_pixel(float mm) { if (mm > 0) _oled_mm_px = mm; }
inline int16_t oled_mm(float mm) { return (int16_t)(mm / _oled_mm_px + 0.5f); }
inline int16_t oled_cm(float cm) { return oled_mm(cm * 10.0f); }

// ---------- spessore ----------
#define OLED_SPESSORE_MAX 3
inline uint8_t _oled_s(uint8_t s) {
  return s < 1 ? 1 : (s > OLED_SPESSORE_MAX ? OLED_SPESSORE_MAX : s);
}

// Anello di raggio esterno r e spessore s.
// sx, sy = -1 / +1 per disegnare solo un quarto (0 = entrambi i lati)
inline void _oled_anello(int16_t cx, int16_t cy, int16_t r, uint8_t s,
                         int8_t sx = 0, int8_t sy = 0) {
  int32_t est = (int32_t)r * r + r;
  int16_t ri  = r - s;
  int32_t inn = ri >= 0 ? (int32_t)ri * ri + ri : -1;
  for (int16_t dy = -r; dy <= r; dy++) {
    if (sy && dy * sy < 0) continue;
    for (int16_t dx = -r; dx <= r; dx++) {
      if (sx && dx * sx < 0) continue;
      int32_t d = (int32_t)dx * dx + (int32_t)dy * dy;
      if (d <= est && d > inn) _oled->drawPixel(cx + dx, cy + dy, SSD1306_WHITE);
    }
  }
}

// Linea con coordinate già risolte
inline void _oled_linea_r(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t s) {
  if (s <= 1) { _oled->drawLine(x0, y0, x1, y1, SSD1306_WHITE); return; }
  int16_t o  = (s - 1) / 2;                       // pennello quadrato s x s
  int16_t dx = abs(x1 - x0), dy = -abs(y1 - y0);
  int16_t stx = x0 < x1 ? 1 : -1, sty = y0 < y1 ? 1 : -1;
  int16_t err = dx + dy;
  while (true) {
    _oled->fillRect(x0 - o, y0 - o, s, s, SSD1306_WHITE);
    if (x0 == x1 && y0 == y1) break;
    int16_t e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += stx; }
    if (e2 <= dx) { err += dx; y0 += sty; }
  }
}

// Vertice a distanza r dal centro. 0° = in alto, senso orario
inline void _oled_vertice(int16_t cx, int16_t cy, float r, float gradi,
                          int16_t &vx, int16_t &vy) {
  float a = gradi * PI / 180.0;
  vx = cx + (int16_t)round(r * sin(a));
  vy = cy - (int16_t)round(r * cos(a));
}

// Forma chiusa con vertici attorno a un centro (poligoni e stelle)
inline void _oled_radiale(int16_t cx, int16_t cy, const int16_t *vx, const int16_t *vy,
                          uint8_t n, bool pieno, uint8_t s) {
  for (uint8_t i = 0; i < n; i++) {
    uint8_t j = (i + 1) % n;
    if (pieno) _oled->fillTriangle(cx, cy, vx[i], vy[i], vx[j], vy[j], SSD1306_WHITE);
    else       _oled_linea_r(vx[i], vy[i], vx[j], vy[j], s);
  }
}


// =====================================================================
//  FORME — funzioni pubbliche
//  x, y: numero in pixel oppure posizione comoda (X_CENTRO, Y_BASSO...)
//  misure: pixel, oppure oled_cm(...) / oled_mm(...)
// =====================================================================

// Cerchio. (x, y) = centro
inline void oled_cerchio(int16_t x, int16_t y, int16_t r,
                         bool pieno = false, uint8_t spessore = 1) {
  if (r < 0) return;
  x = _oled_px(x, 2 * r + 1, true);
  y = _oled_py(y, 2 * r + 1, true);
  spessore = _oled_s(spessore);
  if (pieno)              _oled->fillCircle(x, y, r, SSD1306_WHITE);
  else if (spessore == 1) _oled->drawCircle(x, y, r, SSD1306_WHITE);
  else                    _oled_anello(x, y, r, spessore);
}

// Ellisse. (x, y) = centro, rx / ry = raggi orizzontale e verticale
inline void oled_ellisse(int16_t x, int16_t y, int16_t rx, int16_t ry,
                         bool pieno = false, uint8_t spessore = 1) {
  if (rx < 0 || ry < 0) return;
  x = _oled_px(x, 2 * rx + 1, true);
  y = _oled_py(y, 2 * ry + 1, true);
  uint8_t s = _oled_s(spessore);
  float ax = rx + 0.5f, ay = ry + 0.5f;
  float bx = rx - s + 0.5f, by = ry - s + 0.5f;
  bool  buco = !pieno && bx > 0 && by > 0;
  for (int16_t dy = -ry; dy <= ry; dy++) {
    for (int16_t dx = -rx; dx <= rx; dx++) {
      float e = (dx / ax) * (dx / ax) + (dy / ay) * (dy / ay);
      if (e > 1.0f) continue;
      if (buco && (dx / bx) * (dx / bx) + (dy / by) * (dy / by) <= 1.0f) continue;
      _oled->drawPixel(x + dx, y + dy, SSD1306_WHITE);
    }
  }
}

// Rettangolo. (x, y) = angolo in alto a sinistra. raggio = angoli arrotondati
inline void oled_rettangolo(int16_t x, int16_t y, int16_t w, int16_t h,
                            bool pieno = false, uint8_t spessore = 1, uint8_t raggio = 0) {
  if (w <= 0 || h <= 0) return;
  x = _oled_px(x, w, false);
  y = _oled_py(y, h, false);
  uint8_t s = _oled_s(spessore);
  int16_t r = min((int16_t)raggio, (int16_t)(min(w, h) / 2));

  if (pieno) {
    if (r) _oled->fillRoundRect(x, y, w, h, r, SSD1306_WHITE);
    else   _oled->fillRect(x, y, w, h, SSD1306_WHITE);
    return;
  }
  if (s == 1) {
    if (r) _oled->drawRoundRect(x, y, w, h, r, SSD1306_WHITE);
    else   _oled->drawRect(x, y, w, h, SSD1306_WHITE);
    return;
  }
  if (r == 0) {
    _oled->fillRect(x, y, w, s, SSD1306_WHITE);                 // sopra
    _oled->fillRect(x, y + h - s, w, s, SSD1306_WHITE);         // sotto
    _oled->fillRect(x, y + s, s, h - 2 * s, SSD1306_WHITE);     // sinistra
    _oled->fillRect(x + w - s, y + s, s, h - 2 * s, SSD1306_WHITE); // destra
    return;
  }
  if (r < s) r = s;
  int16_t lw = w - 2 * r - 2, lh = h - 2 * r - 2;
  if (lw > 0) {
    _oled->fillRect(x + r + 1, y, lw, s, SSD1306_WHITE);
    _oled->fillRect(x + r + 1, y + h - s, lw, s, SSD1306_WHITE);
  }
  if (lh > 0) {
    _oled->fillRect(x, y + r + 1, s, lh, SSD1306_WHITE);
    _oled->fillRect(x + w - s, y + r + 1, s, lh, SSD1306_WHITE);
  }
  _oled_anello(x + r,         y + r,         r, s, -1, -1);
  _oled_anello(x + w - 1 - r, y + r,         r, s,  1, -1);
  _oled_anello(x + r,         y + h - 1 - r, r, s, -1,  1);
  _oled_anello(x + w - 1 - r, y + h - 1 - r, r, s,  1,  1);
}

// Triangolo dai tre vertici
inline void oled_triangolo(int16_t x0, int16_t y0, int16_t x1, int16_t y1,
                           int16_t x2, int16_t y2,
                           bool pieno = false, uint8_t spessore = 1) {
  x0 = _oled_px(x0, 1, true); y0 = _oled_py(y0, 1, true);
  x1 = _oled_px(x1, 1, true); y1 = _oled_py(y1, 1, true);
  x2 = _oled_px(x2, 1, true); y2 = _oled_py(y2, 1, true);
  uint8_t s = _oled_s(spessore);
  if (pieno) { _oled->fillTriangle(x0, y0, x1, y1, x2, y2, SSD1306_WHITE); return; }
  _oled_linea_r(x0, y0, x1, y1, s);
  _oled_linea_r(x1, y1, x2, y2, s);
  _oled_linea_r(x2, y2, x0, y0, s);
}

// Poligono regolare (3-12 lati). (x, y) = centro, r = distanza dei vertici.
// angolo = rotazione in gradi (0 = primo vertice in alto, senso orario)
inline void oled_poligono(int16_t x, int16_t y, int16_t r, uint8_t lati,
                          float angolo = 0, bool pieno = false, uint8_t spessore = 1) {
  lati = constrain(lati, 3, 12);
  x = _oled_px(x, 2 * r + 1, true);
  y = _oled_py(y, 2 * r + 1, true);
  int16_t vx[12], vy[12];
  for (uint8_t i = 0; i < lati; i++)
    _oled_vertice(x, y, r, angolo + 360.0f * i / lati, vx[i], vy[i]);
  _oled_radiale(x, y, vx, vy, lati, pieno, _oled_s(spessore));
}

// Stella (3-10 punte). interno = raggio interno rispetto a r (0.2 - 0.9)
inline void oled_stella(int16_t x, int16_t y, int16_t r, uint8_t punte = 5,
                        float angolo = 0, bool pieno = false, uint8_t spessore = 1,
                        float interno = 0.45f) {
  punte   = constrain(punte, 3, 10);
  interno = constrain(interno, 0.2f, 0.9f);
  x = _oled_px(x, 2 * r + 1, true);
  y = _oled_py(y, 2 * r + 1, true);
  int16_t vx[20], vy[20];
  uint8_t n = punte * 2;
  for (uint8_t i = 0; i < n; i++)
    _oled_vertice(x, y, (i % 2) ? r * interno : r, angolo + 180.0f * i / punte, vx[i], vy[i]);
  _oled_radiale(x, y, vx, vy, n, pieno, _oled_s(spessore));
}

// Arco da 'da' ad 'a' gradi (0 = in alto, senso orario).
// pieno = true disegna lo spicchio (come una fetta di torta)
inline void oled_arco(int16_t x, int16_t y, int16_t r, int16_t da, int16_t a,
                      bool pieno = false, uint8_t spessore = 1) {
  if (r < 0) return;
  x = _oled_px(x, 2 * r + 1, true);
  y = _oled_py(y, 2 * r + 1, true);
  int16_t ampiezza = a - da;
  if (ampiezza == 0) return;
  bool tutto = ampiezza >= 360 || ampiezza <= -360;
  if (ampiezza < 0) {                 // arco al contrario: scambia gli estremi
    int16_t t = da; da = a; a = t;
    ampiezza = -ampiezza;
  }
  ampiezza %= 360;
  int16_t inizio = ((da % 360) + 360) % 360;

  uint8_t s   = _oled_s(spessore);
  int32_t est = (int32_t)r * r + r;
  int16_t ri  = r - s;
  int32_t inn = (pieno || ri < 0) ? -1 : (int32_t)ri * ri + ri;

  for (int16_t dy = -r; dy <= r; dy++) {
    for (int16_t dx = -r; dx <= r; dx++) {
      int32_t d = (int32_t)dx * dx + (int32_t)dy * dy;
      if (d > est || d <= inn) continue;
      if (!tutto && d > 0) {
        float ang = atan2((float)dx, (float)-dy) * 180.0f / PI;
        if (ang < 0) ang += 360;
        float rel = ang - inizio;
        if (rel < 0) rel += 360;
        if (rel > ampiezza) continue;
      }
      _oled->drawPixel(x + dx, y + dy, SSD1306_WHITE);
    }
  }
}

// Linea (spessore 1-3)
inline void oled_linea(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t spessore = 1) {
  x0 = _oled_px(x0, 1, true); y0 = _oled_py(y0, 1, true);
  x1 = _oled_px(x1, 1, true); y1 = _oled_py(y1, 1, true);
  _oled_linea_r(x0, y0, x1, y1, _oled_s(spessore));
}


// #####################################################################
//
//  ANIMAZIONI
//
// #####################################################################

enum Ripeti { UNA_VOLTA, LOOP, PINGPONG };
enum Easing { LINEARE, ACCELERA, RALLENTA, MORBIDO, RIMBALZO };

// Trasforma un avanzamento lineare 0..1 in uno con accelerazione
inline float oled_easing(Easing e, float p) {
  p = constrain(p, 0.0f, 1.0f);
  switch (e) {
    case ACCELERA: return p * p;
    case RALLENTA: return 1 - (1 - p) * (1 - p);
    case MORBIDO:  return p < 0.5f ? 2 * p * p : 1 - (-2 * p + 2) * (-2 * p + 2) / 2;
    case RIMBALZO: {
      const float n1 = 7.5625f, d1 = 2.75f;
      if (p < 1 / d1)   return n1 * p * p;
      if (p < 2 / d1)   { p -= 1.5f / d1;   return n1 * p * p + 0.75f; }
      if (p < 2.5 / d1) { p -= 2.25f / d1;  return n1 * p * p + 0.9375f; }
      p -= 2.625f / d1; return n1 * p * p + 0.984375f;
    }
    default: return p;
  }
}

// ---------- il componente Animazione ----------
//
//   Animazione a(12, 80, PINGPONG, MORBIDO);
//                │   │     │         └ easing
//                │   │     └ ripetizione
//                │   └ ms per frame
//                └ numero di frame
//
// Non usa delay(): il frame corrente si calcola dal tempo (millis),
// quindi puoi averne quante vuoi, ognuna con i suoi tempi.
struct Animazione {
  uint16_t frame_tot;
  uint16_t ms_frame;
  Ripeti   ripeti;
  Easing   easing;

  uint32_t _t0;
  int32_t  _forzato = -1;   // usato da oled_anima (modalità bloccante)
  int32_t  _fermo   = -1;   // passo a cui è stata messa in pausa

  Animazione(uint16_t n = 10, uint16_t ms = 80,
             Ripeti r = PINGPONG, Easing e = LINEARE)
    : frame_tot(n < 1 ? 1 : n), ms_frame(ms ? ms : 1),
      ripeti(r), easing(e), _t0(millis()) {}

  // passi trascorsi dall'avvio
  int32_t passi() const {
    if (_forzato >= 0) return _forzato;
    if (_fermo   >= 0) return _fermo;
    return (int32_t)((millis() - _t0) / ms_frame);
  }

  // frame in un ciclo completo (PINGPONG: andata + ritorno)
  uint16_t frame_ciclo() const {
    if (ripeti == PINGPONG && frame_tot > 1) return 2 * frame_tot - 2;
    return frame_tot;
  }

  // frame attuale: 0 .. frame_tot-1
  uint16_t frame() const {
    uint32_t k = passi();
    uint16_t n = frame_tot;
    switch (ripeti) {
      case UNA_VOLTA: return k >= n ? n - 1 : k;
      case LOOP:      return k % n;
      default: {
        if (n < 2) return 0;
        uint32_t c = 2 * n - 2;
        k %= c;
        return k < n ? k : c - k;
      }
    }
  }

  // avanzamento 0..1 senza easing.
  // In LOOP l'ultimo frame non ripete il primo (giro continuo senza scatti)
  float lineare() const {
    if (ripeti == LOOP) return (float)frame() / frame_tot;
    return frame_tot > 1 ? (float)frame() / (frame_tot - 1) : 1.0f;
  }

  // avanzamento 0..1 con easing
  float progresso() const { return oled_easing(easing, lineare()); }

  // valore tra 'da' e 'a' al frame attuale
  float val(float da, float a) const { return da + (a - da) * progresso(); }

  // per far lampeggiare: true nella prima metà del ciclo
  bool acceso() const { return frame() * 2 < frame_tot; }

  bool finita()   const { return ripeti == UNA_VOLTA && passi() >= frame_tot - 1; }
  bool in_pausa() const { return _fermo >= 0; }

  void avvia()    { _t0 = millis(); _fermo = -1; }
  void ferma()    { if (_fermo < 0) _fermo = passi(); }
  void riprendi() {
    if (_fermo < 0) return;
    _t0 = millis() - (uint32_t)_fermo * ms_frame;
    _fermo = -1;
  }
};

// ---------- modalità NON bloccante ----------
// Ritorna true quando è ora di disegnare un nuovo frame.
//   if (oled_nuovo_frame()) { oled_pulisci(); ...; oled_aggiorna(); }
static uint32_t _oled_t_frame = 0;
inline bool oled_nuovo_frame(uint16_t ms = 40) {
  uint32_t ora = millis();
  if (ora - _oled_t_frame < ms) return false;
  _oled_t_frame = ora;
  return true;
}

// ---------- modalità bloccante ----------
// Esegue tutti i frame dell'animazione e poi ritorna.
// 'disegna' è una tua funzione che disegna UN frame.
//   void disegna_cerchi(Animazione &a) { oled_cerchio(X_CENTRO, Y_CENTRO, a.val(2, 30)); }
//   oled_anima(mia_anim, disegna_cerchi);
typedef void (*OledDisegno)(Animazione &a);

inline void oled_anima(Animazione &a, OledDisegno disegna,
                       uint16_t cicli = 1, bool pulisci = true) {
  uint32_t tot = (uint32_t)a.frame_ciclo() * (cicli ? cicli : 1);
  if (a.ripeti == UNA_VOLTA) tot = a.frame_tot;
  if (a.ripeti == PINGPONG && a.frame_tot > 1) tot += 1;   // torna al frame 0
  for (uint32_t k = 0; k < tot; k++) {
    uint32_t t = millis();
    a._forzato = k;
    if (pulisci) oled_pulisci();
    disegna(a);
    oled_aggiorna();
    uint32_t dt = millis() - t;
    if (dt < a.ms_frame) delay(a.ms_frame - dt);
  }
  a._forzato = -1;
}


// =====================================================================
//  EFFETTI PRONTI (componenti animati)
//  Si disegnano come gli altri componenti: passi l'Animazione che li muove.
// =====================================================================

// Arco che gira. Consigliata: Animazione(12, 60, LOOP)
inline void oled_spinner(int16_t x, int16_t y, int16_t r, const Animazione &a,
                         uint8_t spessore = 2, int16_t ampiezza = 90) {
  int16_t ang = (int16_t)(a.progresso() * 360);
  oled_arco(x, y, r, ang, ang + ampiezza, false, spessore);
}

// Puntini che saltano ("caricamento..."). (x, y) = centro del gruppo
// Consigliata: Animazione(16, 50, LOOP)
inline void oled_puntini(int16_t x, int16_t y, const Animazione &a,
                         uint8_t n = 3, uint8_t distanza = 8) {
  int16_t w  = (n - 1) * distanza + 5;
  int16_t x0 = _oled_px(x, w, true) - (n - 1) * distanza / 2;
  int16_t yc = _oled_py(y, 9, true) + 2;
  float p = a.lineare();
  for (uint8_t i = 0; i < n; i++) {
    float s  = sin(2 * PI * (p - (float)i / (2 * n)));
    int16_t salto = s > 0 ? (int16_t)round(3 * s) : 0;
    _oled->fillCircle(x0 + i * distanza, yc - salto, 2, SSD1306_WHITE);
  }
}

// Cerchi che si allargano dal centro (radar / onda d'urto)
// Consigliata: Animazione(20, 50, LOOP)
inline void oled_impulso(int16_t x, int16_t y, int16_t r_max, const Animazione &a,
                         uint8_t n = 2) {
  x = _oled_px(x, 2 * r_max + 1, true);
  y = _oled_py(y, 2 * r_max + 1, true);
  float p = a.progresso();
  for (uint8_t k = 0; k < n; k++) {
    float q = p + (float)k / n;
    q -= floor(q);
    int16_t r = (int16_t)(q * r_max);
    if (r >= 3) _oled->drawCircle(x, y, r, SSD1306_WHITE);
  }
  _oled->fillCircle(x, y, 2, SSD1306_WHITE);
}

// Onda sinusoidale che scorre dentro un'area. lunghezza = px di un'onda
// Consigliata: Animazione(16, 50, LOOP)
inline void oled_onda(int16_t x, int16_t y, int16_t w, int16_t h, const Animazione &a,
                      int16_t lunghezza = 32, uint8_t spessore = 1) {
  x = _oled_px(x, w, false);
  y = _oled_py(y, h, false);
  uint8_t s = _oled_s(spessore);
  float amp  = (h - s) / 2.0f;
  float mid  = y + (h - 1) / 2.0f;
  float fase = a.lineare() * 2 * PI;
  int16_t px = 0, py = 0;
  for (int16_t i = 0; i < w; i++) {
    int16_t gy = (int16_t)round(mid + amp * sin(2 * PI * i / lunghezza - fase));
    if (i) _oled_linea_r(px, py, x + i, gy, s);
    px = x + i; py = gy;
  }
}

// Barra di attesa: un segmento che va avanti e indietro
// Consigliata: Animazione(20, 40, PINGPONG, MORBIDO)
inline void oled_barra_attesa(int16_t x, int16_t y, int16_t w, int16_t h,
                              const Animazione &a) {
  x = _oled_px(x, w, false);
  y = _oled_py(y, h, false);
  _oled->drawRoundRect(x, y, w, h, 2, SSD1306_WHITE);
  int16_t seg = (w - 4) / 3;
  int16_t pos = (int16_t)(a.progresso() * (w - 4 - seg));
  _oled->fillRect(x + 2 + pos, y + 2, seg, h - 4, SSD1306_WHITE);
}

// Testo che scorre da destra a sinistra su tutta la larghezza.
// Se il testo ci sta, resta fermo e centrato.
// Consigliata: Animazione(100, 30, LOOP) — più frame = più lento e fluido
inline void oled_testo_scorrevole(int16_t y, const String &testo, const Animazione &a,
                                  uint8_t size = 1, bool inv = false) {
  int16_t pad = inv ? _oled_pad : 0;
  int16_t h   = 7 * size + 2 * pad;
  y = _oled_py(y, h, false);
  int16_t W  = _oled_W();
  int16_t tw = _oled_vis(testo.length(), size);
  if (inv) _oled->fillRect(0, y, W, h, SSD1306_WHITE);
  _oled_stile(size, inv);
  int16_t tx;
  if (tw <= W - 2 * pad) tx = (W - tw) / 2;
  else                   tx = W - (int16_t)(a.lineare() * (tw + W));
  _oled->setCursor(tx, y + pad);
  _oled->print(testo);
}
