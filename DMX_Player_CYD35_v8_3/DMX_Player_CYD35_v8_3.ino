/*
  DMX Player - ESP32 CYD 3.5" (480x320) v8.3
  ==========================================
  mit Player: Play/Pause/Stop, Speed+Fade Slider, Playlist aus Speicherbänken

  Hardware-Verkabelung:
  ESP32 CYD 3.5"  ->  MAX485 Modul
  GPIO 22 (TX2)   ->  DI
  GPIO 27         ->  DE + RE
  3.3V oder 5V    ->  VCC
  GND             ->  GND
*/

#include <TFT_eSPI.h>
#include <SPI.h>
#include <Dmx_ESP32.h>
#include <Preferences.h>

// ── DMX Pins ──────────────────────────────────────────
#define DMX_TX_PIN  22
#define DMX_DE_PIN  21
#define DMX_PORT    &Serial2

// ── Objekte ───────────────────────────────────────────
TFT_eSPI tft = TFT_eSPI();
dmxTx dmx(DMX_PORT, DMX_TX_PIN, DMX_DE_PIN);
Preferences prefs;

// ── DMX State ─────────────────────────────────────────
uint8_t dmxData[513];
uint8_t bankData[10][513];
bool    bankUsed[10];

int selectedChannel = 1;
int channelValue    = 0;
bool dmxRunning     = false;
bool storeMode      = false;

// ── Player State ──────────────────────────────────────
enum PlayerState { PLAYER_STOP, PLAYER_PLAY, PLAYER_PAUSE };
PlayerState playerState   = PLAYER_STOP;
bool        recordMode    = false;      // Record-Modus: Bänke zur Playlist hinzufügen
bool        recordDirty   = false;      // true = erste Bank wurde gewaehlt, Playlist kann geloescht werden
int         playlistOrder[50];         // Reihenfolge der Bänke (max 50 Einträge, Mehrfachnennung moeglich)
int         playlistCount = 0;         // Anzahl Eintraege in Playlist
int         playlistIdx   = 0;         // Aktueller Index im Playback
bool        speedX10      = false;     // Speed 10x Multiplikator
bool        fadeX10       = false;     // Fade 10x Multiplikator
float       speedSec      = 2.0;       // Haltezeit in Sekunden (0-5 oder 0-50)
float       fadeSec       = 1.0;       // Fadezeit in Sekunden (0-5 oder 0-50)

// Slider Rohwerte (0-255)
int speedSliderVal = 100;
int fadeSliderVal  = 50;

// Player Timing
unsigned long playerStepStart = 0;     // Wann hat der aktuelle Step begonnen
unsigned long fadeStart       = 0;     // Wann hat der Fade begonnen
bool          fading          = false; // Gerade am Faden?
uint8_t       fadeFrom[513];           // Startwerte für Fade
uint8_t       fadeTo[513];             // Zielwerte für Fade

// ── Farben ────────────────────────────────────────────
#define COL_BG          TFT_BLACK
#define COL_ACCENT      0x07E0
#define COL_BTN         0x4A49
#define COL_BTN_ACT     0xFD20
#define COL_TEXT        TFT_WHITE
#define COL_VALUE       0xFFE0
#define COL_BANK        0x03E0
#define COL_BANK_EMPTY  0x4A49
#define COL_BANK_PLAYLIST 0x001F   // Blau = in Playlist
#define COL_BANK_ACTIVE 0xFD20    // Orange = gerade spielend
#define COL_STORE       0xF800
#define COL_STORE_ACT   0xFC00
#define COL_RECORD      0x001F //0xF800
#define COL_RECORD_ACT  0xF81F    // Magenta = Record aktiv
#define COL_PLAY        0x03E0
#define COL_PAUSE       0x001F
#define COL_STOP_BTN    0xF800

// ── Button Struct ─────────────────────────────────────
struct Button {
  int x, y, w, h;
  const char* label;
  uint16_t color;
};

// ── Linke Seite: Steuerung ────────────────────────────
Button btnChUp   = {220,  10, 95, 38, "CH +",    COL_BTN};
Button btnChDown = {220,  55, 95, 38, "CH -",    COL_BTN};
Button btnUp10   = {  5,  10, 95, 38, "CH +10",  COL_BTN};
Button btnDn10   = {  5,  55, 95, 38, "CH -10",  COL_BTN};
Button btnV0     = {  5, 145, 55, 38, "0%",      COL_BTN};
Button btnV25    = { 67, 145, 55, 38, "25%",     COL_BTN};
Button btnV50    = {130, 145, 55, 38, "50%",     COL_BTN};
Button btnV75    = {194, 145, 55, 38, "75%",     COL_BTN};
Button btnV100   = {257, 145, 58, 38, "100%",    COL_BTN};
Button btnToggle = {220, 100, 95, 38, "START",   COL_ACCENT};
Button btnAllOn  = {  5, 100, 95, 38, "ALL 100", 0x03E0};
Button btnAllOff = {110, 100, 100, 38, "ALL 0",  0xF800};

// ── Player Buttons (untere linke Seite) ───────────────
#define PL_Y      235   // Y-Start Player Buttons
#define PL_H       38
#define PL_Y2     281   // Y-Start zweite Reihe

Button btnStop    = {  5, PL_Y,  95, PL_H, "Stop",  COL_STOP_BTN};
Button btnPlay    = {110, PL_Y, 100, PL_H, "Play",  COL_PLAY};
Button btnPause   = {220, PL_Y,  95, PL_H, "Pause", COL_PAUSE};

// Speed Reihe
Button btnSpeedX10 = {  5, PL_Y2, 38, PL_H, "x10",   COL_BTN};
//Button btnSpeed    = { 35, PL_Y2, 60, PL_H, "Speed", COL_BTN};
Button btnFadeX10  = {160, PL_Y2, 38, PL_H, "x10",   COL_BTN};
//Button btnFade     = {197, PL_Y2, 145, PL_H, "Fade",  COL_BTN};

// ── Rechte Seite: Speicherbänke ───────────────────────
#define BANK_X1     330
#define BANK_X2     408
#define BANK_Y       10
#define BANK_W       70
#define BANK_H       38
#define BANK_GAP      7

#define STORE_X     408
#define STORE_Y     235
#define STORE_W      70
#define STORE_H      38

#define RECORD_X    330
#define RECORD_Y    281
#define RECORD_W    148
#define RECORD_H     38

#define CLR_X       330
#define CLR_Y       235
#define CLR_W        70
#define CLR_H        38

bool clearMode = false;  // true = naechster Bank-Druck loescht

// ── DMX Slider ────────────────────────────────────────
#define SLIDER_X      5
#define SLIDER_Y    190
#define SLIDER_W    310
#define SLIDER_H     38
#define SLIDER_KNOB_W 16

// ── Speed/Fade Slider ─────────────────────────────────
#define SPD_SLIDER_X   47
#define SPD_SLIDER_W  100
#define FAD_SLIDER_X  157
#define FAD_SLIDER_W  100
#define SPD_FAD_Y     PL_Y2
#define SPD_FAD_H     PL_H

// ── Hilfsfunktionen ───────────────────────────────────
int bankBtnX(int bank) { return (bank < 5) ? BANK_X1 : BANK_X2; }
int bankBtnY(int bank) { return BANK_Y + (bank % 5) * (BANK_H + BANK_GAP); }

float speedSeconds() {
  return speedX10 ? (speedSliderVal / 255.0 * 50.0) : (speedSliderVal / 255.0 * 5.0);
}
float fadeSeconds() {
  return fadeX10  ? (fadeSliderVal  / 255.0 * 20.0) : (fadeSliderVal  / 255.0 * 2.0);
}

// ── Button zeichnen ───────────────────────────────────
void drawButton(Button& b, bool pressed = false) {
  uint16_t col = pressed ? COL_BTN_ACT : b.color;
  tft.fillRoundRect(b.x, b.y, b.w, b.h, 8, col);
  tft.drawRoundRect(b.x, b.y, b.w, b.h, 8, TFT_WHITE);
  tft.setTextColor(COL_TEXT, col);
  tft.setTextSize(2);
  int tx = b.x + (b.w - strlen(b.label) * 12) / 2;
  int ty = b.y + (b.h - 16) / 2;
  tft.setCursor(tx, ty);
  tft.print(b.label);
}

bool touchInButton(Button& b, int tx, int ty) {
  return tx >= b.x && tx <= b.x + b.w &&
         ty >= b.y && ty <= b.y + b.h;
}

// Prüft ob eine Bank mindestens einmal in der Playlist vorkommt
bool bankInPlaylist(int bank) {
  for (int i = 0; i < playlistCount; i++) {
    if (playlistOrder[i] == bank) return true;
  }
  return false;
}

// ── Bank-Button zeichnen ──────────────────────────────
void drawBankButton(int bank, bool highlight = false) {
  int x = bankBtnX(bank);
  int y = bankBtnY(bank);
  uint16_t col;

  if (highlight)
    col = COL_BTN_ACT;
  else if (playerState == PLAYER_PLAY && playlistIdx < playlistCount && playlistOrder[playlistIdx] == bank)
    col = COL_BANK_ACTIVE;          // Orange = gerade aktiv im Player
  else if (bankInPlaylist(bank))
    col = COL_BANK_PLAYLIST;        // Blau = in Playlist
  else if (bankUsed[bank])
    col = COL_BANK;                 // Gruen = hat Inhalt
  else
    col = COL_BANK_EMPTY;           // Grau = leer

  tft.fillRoundRect(x, y, BANK_W, BANK_H, 8, col);
  tft.drawRoundRect(x, y, BANK_W, BANK_H, 8, TFT_WHITE);
  tft.setTextColor(COL_TEXT, col);
  tft.setTextSize(2);
  char label[4];
  sprintf(label, "%02d", bank + 1);
  tft.setCursor(x + (BANK_W - 24) / 2, y + (BANK_H - 16) / 2);
  tft.print(label);
}

void drawAllBankButtons() {
  for (int i = 0; i < 10; i++) drawBankButton(i);
}

// ── STORE Button ──────────────────────────────────────
void drawStoreButton() {
  uint16_t col = storeMode ? COL_STORE_ACT : COL_STORE;
  tft.fillRoundRect(STORE_X, STORE_Y, STORE_W, STORE_H, 8, col);
  tft.drawRoundRect(STORE_X, STORE_Y, STORE_W, STORE_H, 8, TFT_WHITE);
  tft.setTextColor(COL_TEXT, col);
  tft.setTextSize(storeMode ? 1 : 2);
  int lx = storeMode ? STORE_X + 8 : STORE_X + (STORE_W - 5*12)/2;
  int ly = storeMode ? STORE_Y + 14 : STORE_Y + 11;
  tft.setCursor(lx, ly);
  tft.print(storeMode ? "Wohin?" : "Store");
}

// ── CLR Button ────────────────────────────────────────
void drawClearButton() {
  uint16_t col = clearMode ? 0xFD20 : 0x8410; // Orange wenn aktiv, Grau sonst
  tft.fillRoundRect(CLR_X, CLR_Y, CLR_W, CLR_H, 8, col);
  tft.drawRoundRect(CLR_X, CLR_Y, CLR_W, CLR_H, 8, TFT_WHITE);
  tft.setTextColor(COL_TEXT, col);
  tft.setTextSize(clearMode ? 1 : 2);
  int lx = clearMode ? CLR_X + 12 : CLR_X + (CLR_W - 3*12)/2;
  int ly = clearMode ? CLR_Y + 14 : CLR_Y + 11;
  tft.setCursor(lx, ly);
  tft.print(clearMode ? "Wohin?" : "CLR");
}

bool touchInClear(int tx, int ty) {
  return tx >= CLR_X && tx <= CLR_X + CLR_W &&
         ty >= CLR_Y && ty <= CLR_Y + CLR_H;
}

// ── RECORD Button ─────────────────────────────────────
void drawRecordButton() {
  uint16_t col = recordMode ? COL_RECORD_ACT : COL_RECORD;
  tft.fillRoundRect(RECORD_X, RECORD_Y, RECORD_W, RECORD_H, 8, col);
  tft.drawRoundRect(RECORD_X, RECORD_Y, RECORD_W, RECORD_H, 8, TFT_WHITE);
  tft.setTextColor(COL_TEXT, col);
  tft.setTextSize(2);
  int lx = RECORD_X + (RECORD_W - (recordMode ? 7 : 6) * 12) / 2;
  tft.setCursor(lx -10, RECORD_Y + 11);
  tft.print(recordMode ? " Fertig?" : "Playlist");
}

// ── Toggle Button ─────────────────────────────────────
void drawToggleButton() {
  btnToggle.color = dmxRunning ? 0xF800 : COL_ACCENT;
  btnToggle.label = dmxRunning ? "STOP" : "START";
  drawButton(btnToggle);
}

// ── Player Buttons ────────────────────────────────────
void drawPlayerButtons() {
  // Stop
  drawButton(btnStop);

  // Play – grün wenn aktiv
  btnPlay.color = (playerState == PLAYER_PLAY) ? COL_BTN_ACT : COL_PLAY;
  drawButton(btnPlay);

  // Pause – blau wenn aktiv
  btnPause.color = (playerState == PLAYER_PAUSE) ? COL_BTN_ACT : COL_PAUSE;
  drawButton(btnPause);
}

// ── Speed/Fade Slider zeichnen ────────────────────────
void drawSpeedSlider() {
  // x10 Button
  uint16_t x10col = speedX10 ? COL_BTN_ACT : COL_BTN;
  tft.fillRoundRect(btnSpeedX10.x, btnSpeedX10.y, btnSpeedX10.w, btnSpeedX10.h, 6, x10col);
  tft.drawRoundRect(btnSpeedX10.x, btnSpeedX10.y, btnSpeedX10.w, btnSpeedX10.h, 6, TFT_WHITE);
  tft.setTextColor(COL_TEXT, x10col);
  tft.setTextSize(1);
  tft.setCursor(btnSpeedX10.x + 10, btnSpeedX10.y + 10);
  tft.print("x10");

  // Slider
  int sx = SPD_SLIDER_X, sy = SPD_FAD_Y, sw = SPD_SLIDER_W, sh = SPD_FAD_H;
  tft.fillRoundRect(sx, sy, sw, sh, 6, 0x2104);
  tft.drawRoundRect(sx, sy, sw, sh, 6, TFT_CYAN);
  int fillW = (int)((float)speedSliderVal / 255.0 * (sw - SLIDER_KNOB_W));
  if (fillW > 0) tft.fillRoundRect(sx + 2, sy + 2, fillW, sh - 4, 4, 0x03EF);
  tft.fillRoundRect(sx + fillW, sy, SLIDER_KNOB_W, sh, 5, TFT_WHITE);

  // Wert anzeigen
  //tft.fillRect(sx, sy + sh - 12, 90, 10, 0x2104);
  tft.setTextColor(COL_TEXT, x10col);
  tft.setTextSize(1);
  tft.setCursor(btnSpeedX10.x + 6, btnSpeedX10.y + 22);
  tft.printf("%.1fs", speedSeconds());
  
}

void drawFadeSlider() {
  // x10 Button
  uint16_t x10col = fadeX10 ? COL_BTN_ACT : COL_BTN;
  tft.fillRoundRect(btnFadeX10.x, btnFadeX10.y, btnFadeX10.w, btnFadeX10.h, 6, x10col);
  tft.drawRoundRect(btnFadeX10.x, btnFadeX10.y, btnFadeX10.w, btnFadeX10.h, 6, TFT_WHITE);
  tft.setTextColor(COL_TEXT, x10col);
  tft.setTextSize(1);
  tft.setCursor(btnFadeX10.x + 10, btnFadeX10.y + 10);
  tft.print("x10");


  // Slider
  int sx = FAD_SLIDER_X + btnFadeX10.w + 7;
  int sw = 315 - sx;
  int sy = SPD_FAD_Y, sh = SPD_FAD_H;
  tft.fillRoundRect(sx, sy, sw, sh, 6, 0x2104);
  tft.drawRoundRect(sx, sy, sw, sh, 6, TFT_MAGENTA);
  int fillW = (int)((float)fadeSliderVal / 255.0 * (sw - SLIDER_KNOB_W));
  if (fillW > 0) tft.fillRoundRect(sx + 2, sy + 2, fillW, sh - 4, 4, 0x780F);
  tft.fillRoundRect(sx + fillW, sy, SLIDER_KNOB_W, sh, 5, TFT_WHITE);

  // Wert anzeigen
  //tft.fillRect(sx, sy + sh - 12, 60, 10, 0x2104);
  tft.setTextColor(COL_TEXT, x10col);
  tft.setTextSize(1);
  tft.setCursor(btnFadeX10.x + 6, btnFadeX10.y + 22);
  tft.printf("%.1fs", fadeSeconds());
}

// ── DMX Channel Slider ────────────────────────────────
void drawSlider() {
  tft.fillRoundRect(SLIDER_X, SLIDER_Y, SLIDER_W, SLIDER_H, 6, 0x2104);
  tft.drawRoundRect(SLIDER_X, SLIDER_Y, SLIDER_W, SLIDER_H, 6, COL_ACCENT);
  int fillW = (int)((float)channelValue / 255.0 * (SLIDER_W - SLIDER_KNOB_W));
  if (fillW > 0)
    tft.fillRoundRect(SLIDER_X + 2, SLIDER_Y + 2, fillW, SLIDER_H - 4, 4, 0x0480);
  tft.fillRoundRect(SLIDER_X + fillW, SLIDER_Y, SLIDER_KNOB_W, SLIDER_H, 5, TFT_WHITE);
}

// ── Display aufbauen ──────────────────────────────────
void drawUI() {
  tft.fillScreen(COL_BG);
  tft.drawLine(320, 0, 320, 320, 0x4208);
  tft.drawLine(0, 231, 315, 231, 0x4208);

  // Linke Seite
  drawButton(btnUp10);   drawButton(btnChUp);
  drawButton(btnChDown); drawButton(btnDn10);
  drawButton(btnV0);     drawButton(btnV25);
  drawButton(btnV50);    drawButton(btnV75);
  drawButton(btnV100);
  drawToggleButton();
  drawButton(btnAllOn);  drawButton(btnAllOff);
  drawSlider();

  // Player
  drawPlayerButtons();
  drawSpeedSlider();
  drawFadeSlider();

  // Rechte Seite
  drawAllBankButtons();
  drawStoreButton();
  drawClearButton();
  drawRecordButton();

  updateDisplay();
}

// ── Nur WERT aktualisieren (kein Flackern im Playmode) ─
void updateValueOnly() {
  int boxX = 110, boxY = 3, boxW = 100, boxH = 90;
  int mid = boxY + boxH / 2;
  int displayVal = (playerState != PLAYER_STOP) ? dmxData[selectedChannel] : channelValue;
  // Nur den Zahlenbereich überschreiben – kein fillRect des ganzen Feldes
  tft.setTextColor(COL_VALUE, 0x1082);
  tft.setTextSize(3);
  char buf[8];
  sprintf(buf, "%3d", displayVal);
  tft.setCursor(boxX + 20, mid + 18);
  tft.print(buf);
}

// ── Werte anzeigen ────────────────────────────────────
void updateDisplay() {
  int boxX = 110, boxY = 3, boxW = 100, boxH = 90;
  tft.fillRect(boxX, boxY, boxW, boxH, 0x1082);
  tft.drawRoundRect(boxX, boxY, boxW, boxH, 6, COL_ACCENT);
  int mid = boxY + boxH / 2;
  tft.drawLine(boxX, mid, boxX + boxW, mid, 0x4208);

  tft.setTextColor(0xAD55, 0x1082); tft.setTextSize(1);
  tft.setCursor(boxX + 30, boxY + 5); tft.print("KANAL");
  tft.setTextColor(COL_VALUE, 0x1082); tft.setTextSize(3);
  char buf[8];
  sprintf(buf, "%3d", selectedChannel);
  tft.setCursor(boxX + 20, boxY + 18); tft.print(buf);

  tft.setTextColor(0xAD55, 0x1082); tft.setTextSize(1);
  tft.setCursor(boxX + 33, mid + 5); tft.print("WERT");
  tft.setTextColor(COL_VALUE, 0x1082); tft.setTextSize(3);
  // Im Playmode immer den aktuellen DMX-Ausgabewert zeigen
  int displayVal = (playerState != PLAYER_STOP) ? dmxData[selectedChannel] : channelValue;
  sprintf(buf, "%3d", displayVal);
  tft.setCursor(boxX + 20, mid + 18); tft.print(buf);

  uint16_t statusCol = dmxRunning ? 0x0320 : 0x3000;
  uint16_t borderCol = dmxRunning ? COL_ACCENT : 0xF800;
  tft.fillRoundRect(220, 100, 95, 38, 6, statusCol);
  tft.drawRoundRect(220, 100, 95, 38, 6, borderCol);
  tft.setTextColor(COL_TEXT, statusCol); tft.setTextSize(1);
  tft.setCursor(228, 108);
  tft.print(dmxRunning ? "DMX AKTIV" : " GESTOPPT");
  tft.setCursor(233, 122);
  tft.printf("CH: %d  ", selectedChannel);

  drawSlider();
}

// ── Speicherbank Funktionen ───────────────────────────
void deleteBank(int bank) {
  memset(bankData[bank], 0, sizeof(bankData[bank]));
  bankUsed[bank] = false;
  // Aus Preferences loeschen
  prefs.begin("dmx", false);
  char key[12];
  sprintf(key, "bank%d", bank);
  prefs.remove(key);
  prefs.end();
  drawBankButton(bank);
  Serial.printf("Bank %d geloescht.\n", bank + 1);
}

void storeBank(int bank) {
  memcpy(bankData[bank], dmxData, sizeof(dmxData));
  bankUsed[bank] = true;
  drawBankButton(bank);
  saveBank(bank);
}

void recallBank(int bank) {
  memcpy(dmxData, bankData[bank], sizeof(dmxData));
  channelValue = dmxData[selectedChannel];
  updateDisplay();
}

bool touchInBank(int bank, int tx, int ty) {
  int x = bankBtnX(bank); int y = bankBtnY(bank);
  return tx >= x && tx <= x + BANK_W && ty >= y && ty <= y + BANK_H;
}
bool touchInStore(int tx, int ty) {
  return tx >= STORE_X && tx <= STORE_X + STORE_W &&
         ty >= STORE_Y && ty <= STORE_Y + STORE_H;
}
bool touchInRecord(int tx, int ty) {
  return tx >= RECORD_X && tx <= RECORD_X + RECORD_W &&
         ty >= RECORD_Y && ty <= RECORD_Y + RECORD_H;
}

// ── Player Funktionen ─────────────────────────────────
void playerPlay() {
  if (playlistCount == 0) return;
  playerState   = PLAYER_PLAY;
  playlistIdx   = 0;
  fading        = false;
  dmxRunning    = true;
  drawToggleButton();
  updateDisplay();  // Status-Box gruen

  // Erste Bank laden und Fade starten
  memcpy(fadeFrom, dmxData, sizeof(dmxData));
  memcpy(fadeTo,   bankData[playlistOrder[0]], sizeof(bankData[0]));
  fadeStart       = millis();
  fading          = fadeSec > 0.01;
  if (!fading) memcpy(dmxData, fadeTo, sizeof(dmxData));
  playerStepStart = millis();

  drawPlayerButtons();
  drawAllBankButtons();
  savePlaylist();  // Play-Status speichern
  Serial.println("Player: Play");
}

void playerPause() {
  if (playerState == PLAYER_PLAY) {
    playerState = PLAYER_PAUSE;
  } else if (playerState == PLAYER_PAUSE) {
    // Resume – Restzeit neu setzen
    playerStepStart = millis();
    playerState     = PLAYER_PLAY;
  }
  drawPlayerButtons();
}

void playerStop() {
  playerState = PLAYER_STOP;
  fading      = false;
  // Alle Kanäle auf 0
  memset(dmxData, 0, sizeof(dmxData));
  for (int i = 1; i <= 512; i++) dmx.write(0, i);
  dmx.transmit();
  dmxRunning = false;
  drawPlayerButtons();
  drawAllBankButtons();
  drawToggleButton();
  updateDisplay();
  // Play-Status loeschen
  prefs.begin("dmx", false);
  prefs.putBool("plPlay", false);
  prefs.end();
  Serial.println("Player: Stop");
}

// ── Player Tick (im Loop aufrufen) ────────────────────
void playerTick() {
  if (playerState != PLAYER_PLAY || playlistCount == 0) return;

  unsigned long now = millis();

  // Fade berechnen
  if (fading) {
    float elapsed = (now - fadeStart) / 1000.0;
    float fs = fadeSeconds();
    float t  = constrain(elapsed / (fs > 0.01 ? fs : 0.01), 0.0, 1.0);
    for (int i = 1; i <= 512; i++) {
      dmxData[i] = (uint8_t)(fadeFrom[i] + t * ((int)fadeTo[i] - fadeFrom[i]));
    }
    if (t >= 1.0) {
      fading = false;
      memcpy(dmxData, fadeTo, sizeof(dmxData));
    }
    // Nur WERT live aktualisieren – kein Flackern
    updateValueOnly();
  }

  // Step-Zeit prüfen
  float elapsed = (now - playerStepStart) / 1000.0;
  float ss = speedSeconds();
  if (elapsed >= ss) {
    // Nächste Bank
    int prevIdx = playlistIdx;
    playlistIdx = (playlistIdx + 1) % playlistCount;
    playerStepStart = now;

    // Fade vorbereiten
    memcpy(fadeFrom, dmxData, sizeof(dmxData));
    memcpy(fadeTo, bankData[playlistOrder[playlistIdx]], sizeof(bankData[0]));
    fadeStart = now;
    fading    = fadeSec > 0.01;
    if (!fading) memcpy(dmxData, fadeTo, sizeof(dmxData));

    // Bank-Buttons und WERT aktualisieren
    drawAllBankButtons();
    updateValueOnly();
  }
}


// ── Preferences Speicherung ───────────────────────────
void saveBank(int bank) {
  prefs.begin("dmx", false);
  char key[12];
  sprintf(key, "bank%d", bank);
  prefs.putBytes(key, bankData[bank], 513);
  prefs.end();
  Serial.printf("Bank %d gespeichert.\n", bank + 1);
}

void loadBank(int bank) {
  prefs.begin("dmx", true);
  char key[12];
  sprintf(key, "bank%d", bank);
  if (prefs.isKey(key)) {
    prefs.getBytes(key, bankData[bank], 513);
    bankUsed[bank] = true;
    Serial.printf("Bank %d geladen.\n", bank + 1);
  }
  prefs.end();
}

void loadAllBanks() {
  for (int i = 0; i < 10; i++) loadBank(i);
}

void savePlaylist() {
  prefs.begin("dmx", false);
  prefs.putInt("plCount", playlistCount);
  prefs.putBytes("plOrder", playlistOrder, sizeof(int) * playlistCount);
  prefs.putBool("plPlay", playerState == PLAYER_PLAY);
  prefs.putInt("speedVal", speedSliderVal);
  prefs.putInt("fadeVal",  fadeSliderVal);
  prefs.putBool("speedX10", speedX10);
  prefs.putBool("fadeX10",  fadeX10);
  prefs.end();
  Serial.printf("Playlist gespeichert (%d Eintraege).\n", playlistCount);
}

void loadPlaylist() {
  prefs.begin("dmx", true);
  // Speed/Fade immer laden
  speedSliderVal = prefs.getInt("speedVal", 100);
  fadeSliderVal  = prefs.getInt("fadeVal",  50);
  speedX10       = prefs.getBool("speedX10", false);
  fadeX10        = prefs.getBool("fadeX10",  false);
  if (prefs.isKey("plCount")) {
    playlistCount = prefs.getInt("plCount", 0);
    if (playlistCount > 0 && playlistCount <= 50) {
      prefs.getBytes("plOrder", playlistOrder, sizeof(int) * playlistCount);
      Serial.printf("Playlist geladen (%d Eintraege).\n", playlistCount);
    }
    if (prefs.getBool("plPlay", false) && playlistCount > 0) {
      playerState = PLAYER_PLAY;
      Serial.println("Player wird automatisch gestartet.");
    }
  }
  prefs.end();
}

// ── DMX Init ──────────────────────────────────────────
void initDMX() {
  dmx.configure();
  memset(dmxData,   0,     sizeof(dmxData));
  memset(bankData,  0,     sizeof(bankData));
  memset(bankUsed,  false, sizeof(bankUsed));
  memset(playlistOrder, 0, sizeof(playlistOrder));
  playlistCount = 0;
}

void startDMX() {
  dmxRunning = true;
  drawToggleButton();
  updateDisplay();
}

void stopDMX() {
  memset(dmxData, 0, sizeof(dmxData));
  for (int i = 1; i <= 512; i++) dmx.write(0, i);
  dmx.transmit();
  dmxRunning = false;
  drawToggleButton();
  updateDisplay();
}

// ── Setup ─────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(COL_BG);
  initDMX();
  loadAllBanks();
  loadPlaylist();
  dmxRunning = true;  // DMX beim Start einschalten
  drawUI();
  if (playerState == PLAYER_PLAY) {
    playerPlay();  // Autostart wenn zuletzt Play aktiv war
  }
  Serial.println("DMX Player CYD 3.5 Zoll v8.3 bereit.");
}

// ── Touch verarbeiten ─────────────────────────────────
void handleTouch() {
  uint16_t tx, ty;
  if (!tft.getTouch(&tx, &ty)) return;

  // ── STORE Button ────────────────────────────────────
  if (touchInStore(tx, ty)) {
    recordMode = false;
    clearMode  = false;
    storeMode  = !storeMode;
    drawStoreButton();
    drawClearButton();
    drawRecordButton();
    delay(150); return;
  }

  if (touchInClear(tx, ty)) {
    if (recordMode) {
      // Im Playlist-Modus: Playlist loeschen
      memset(playlistOrder, 0, sizeof(playlistOrder));
      playlistCount = 0;
      savePlaylist();
      drawAllBankButtons();
      Serial.println("Playlist geloescht.");
    } else {
      storeMode  = false;
      clearMode  = !clearMode;
      drawClearButton();
      drawStoreButton();
    }
    delay(150); return;
  }

  // ── RECORD Button ────────────────────────────────────
  if (touchInRecord(tx, ty)) {
    storeMode  = false;
    clearMode  = false;
    drawClearButton();
    if (recordMode) {
      // Record beenden
      recordMode  = false;
      recordDirty = false;
      savePlaylist();
    } else {
      // Record starten – Playlist erweitern oder per CLR loeschen
      recordMode  = true;
      drawAllBankButtons();
    }
    drawRecordButton();
    drawStoreButton();
    delay(150); return;
  }

  // ── Bank Buttons ────────────────────────────────────
  for (int i = 0; i < 10; i++) {
    if (touchInBank(i, tx, ty)) {
      if (clearMode) {
        // Loeschen
        drawBankButton(i, true); delay(100);
        deleteBank(i);
        clearMode = false;
        drawClearButton();
      } else if (storeMode) {
        // Speichern
        drawBankButton(i, true); delay(100);
        storeBank(i);
        storeMode = false;
        drawStoreButton();
      } else if (recordMode) {
        // Bank zur Playlist hinzufuegen (auch mehrfach moeglich)
        if (bankUsed[i] && playlistCount < 50) {
          playlistOrder[playlistCount++] = i;
          drawBankButton(i);
          // Playlist im Serial Monitor anzeigen
          Serial.print("Playlist: ");
          for (int j = 0; j < playlistCount; j++) Serial.printf("%d ", playlistOrder[j] + 1);
          Serial.println();
        }
      } else {
        // Abrufen
        drawBankButton(i, true); delay(100);
        if (bankUsed[i]) recallBank(i);
        drawBankButton(i);
      }
      delay(150); return;
    }
  }

  // ── Player Buttons ──────────────────────────────────
  if (touchInButton(btnStop,  tx, ty)) { playerStop();  delay(150); return; }
  if (touchInButton(btnPlay,  tx, ty)) { playerPlay();  delay(150); return; }
  if (touchInButton(btnPause, tx, ty)) { playerPause(); delay(150); return; }

  // ── Speed x10 ───────────────────────────────────────
  if (touchInButton(btnSpeedX10, tx, ty)) {
    speedX10 = !speedX10;
    drawSpeedSlider();
    savePlaylist();
    delay(150); return;
  }
  // ── Fade x10 ────────────────────────────────────────
  if (touchInButton(btnFadeX10, tx, ty)) {
    fadeX10 = !fadeX10;
    drawFadeSlider();
    savePlaylist();
    delay(150); return;
  }

  // ── Speed Slider Touch ──────────────────────────────
  if (ty >= SPD_FAD_Y && ty <= SPD_FAD_Y + SPD_FAD_H &&
      tx >= SPD_SLIDER_X && tx <= SPD_SLIDER_X + SPD_SLIDER_W) {
    speedSliderVal = constrain(
      (int)((float)(tx - SPD_SLIDER_X) / SPD_SLIDER_W * 255), 0, 255);
    drawSpeedSlider();
    savePlaylist();
    delay(50); return;
  }

  // ── Fade Slider Touch ───────────────────────────────
  {
    int sx = FAD_SLIDER_X + btnFadeX10.w + 7;
    int sw = 315 - sx;
    if (ty >= SPD_FAD_Y && ty <= SPD_FAD_Y + SPD_FAD_H &&
        tx >= (uint16_t)sx && tx <= (uint16_t)(sx + sw)) {
      fadeSliderVal = constrain(
        (int)((float)(tx - sx) / sw * 255), 0, 255);
      drawFadeSlider();
      savePlaylist();
      delay(50); return;
    }
  }

  // ── Linke Steuerung ─────────────────────────────────
  bool changed = false;
  if      (touchInButton(btnChUp,   tx, ty)) { selectedChannel = min(512, selectedChannel + 1);  changed = true; }
  else if (touchInButton(btnChDown, tx, ty)) { selectedChannel = max(1,   selectedChannel - 1);  changed = true; }
  else if (touchInButton(btnUp10,   tx, ty)) { selectedChannel = min(512, selectedChannel + 10); changed = true; }
  else if (touchInButton(btnDn10,   tx, ty)) { selectedChannel = max(1,   selectedChannel - 10); changed = true; }
  else if (touchInButton(btnV0,     tx, ty)) { channelValue = 0;   dmxData[selectedChannel] = channelValue; changed = true; }
  else if (touchInButton(btnV25,    tx, ty)) { channelValue = 64;  dmxData[selectedChannel] = channelValue; changed = true; }
  else if (touchInButton(btnV50,    tx, ty)) { channelValue = 128; dmxData[selectedChannel] = channelValue; changed = true; }
  else if (touchInButton(btnV75,    tx, ty)) { channelValue = 192; dmxData[selectedChannel] = channelValue; changed = true; }
  else if (touchInButton(btnV100,   tx, ty)) { channelValue = 255; dmxData[selectedChannel] = channelValue; changed = true; }
  else if (touchInButton(btnToggle, tx, ty)) { dmxRunning ? stopDMX() : startDMX(); }
  else if (touchInButton(btnAllOn,  tx, ty)) { memset(dmxData + 1, 255, 512); channelValue = dmxData[selectedChannel]; changed = true; }
  else if (touchInButton(btnAllOff, tx, ty)) { memset(dmxData + 1, 0,   512); channelValue = dmxData[selectedChannel]; changed = true; }

  if (changed && (
      touchInButton(btnChUp,  tx, ty) || touchInButton(btnChDown, tx, ty) ||
      touchInButton(btnUp10,  tx, ty) || touchInButton(btnDn10,   tx, ty))) {
    channelValue = dmxData[selectedChannel];
  }
  if (changed) updateDisplay();

  // ── DMX Slider ──────────────────────────────────────
  if (ty >= SLIDER_Y && ty <= SLIDER_Y + SLIDER_H &&
      tx >= SLIDER_X && tx <= SLIDER_X + SLIDER_W) {
    channelValue = constrain(
      (int)((float)(tx - SLIDER_X) / SLIDER_W * 255), 0, 255);
    dmxData[selectedChannel] = channelValue;
    drawSlider();
    updateDisplay();
  }

  delay(150);
}

// ── Loop ──────────────────────────────────────────────
void loop() {
  handleTouch();
  playerTick();

  if (dmxRunning) {
    for (int i = 1; i <= 512; i++) dmx.write(dmxData[i], i);
    dmx.transmit();
  }
}
