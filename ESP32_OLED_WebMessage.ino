/*
 * ============================================================================
 *  ESP32 OLED Web Message Display
 * ============================================================================
 *  Board:   ESP-WROOM-32 (ESP32 Dev Module)
 *  Display: SSD1306 128x64 OLED via I2C
 *  Wiring:  SDA → GPIO21, SCL → GPIO22, VCC → 3V3, GND → GND
 *
 *  Dependencies (Arduino Library Manager):
 *    - Adafruit SSD1306
 *    - Adafruit GFX Library
 *    - ESP32 Board Package (esp32 by Espressif)
 *
 *  Description:
 *    Creates a Wi-Fi connected web server. Users access the ESP32's IP
 *    in a browser, type a message, and it appears on the OLED in real time.
 * ============================================================================
 */

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WebServer.h>
#include <WiFi.h>
#include <Wire.h>

// ─── Wi-Fi Credentials ──────────────────────────────────────────────────────
// Credentials are stored in credentials.h (gitignored).
// Copy credentials_example.h → credentials.h and fill in your values.
#include "credentials.h"

#if !defined(WIFI_SSID) || !defined(WIFI_PASSWORD)
#error                                                                         \
    "Missing credentials! Copy credentials_example.h to credentials.h and set your Wi-Fi SSID/password."
#endif

// ─── OLED Configuration ─────────────────────────────────────────────────────
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1      // No hardware reset pin
#define OLED_I2C_ADDR 0x3C // Typical SSD1306 address (try 0x3D if needed)
#define SDA_PIN 21
#define SCL_PIN 22

// ─── Web Server ─────────────────────────────────────────────────────────────
#define WEB_PORT 80

// ─── Global Objects ─────────────────────────────────────────────────────────
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
WebServer server(WEB_PORT);

// Current message shown on the OLED
String currentMessage = "Aguardando mensagem..."; // ASCII only for OLED
int currentIcon = 0;                              // 0 = none

// ─── OLED Bitmap Icons (16x16, monochrome, PROGMEM) ────────────────────────
#define ICON_SIZE 16
#define NUM_ICONS 8 // including "none"

// Icon names (must match HTML dropdown order)
const char *ICON_NAMES[] = {"none",  "heart", "star",  "sun",
                            "music", "bell",  "check", "wifi"};

// 1 = Heart
const uint8_t ICON_HEART[] PROGMEM = {
    0x00, 0x00, 0x1E, 0x78, 0x3F, 0xFC, 0x7F, 0xFE, 0x7F, 0xFE, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x7F, 0xFE, 0x3F, 0xFC,
    0x1F, 0xF8, 0x0F, 0xF0, 0x07, 0xE0, 0x03, 0xC0, 0x01, 0x80};

// 2 = Star
const uint8_t ICON_STAR[] PROGMEM = {
    0x01, 0x80, 0x01, 0x80, 0x03, 0xC0, 0x03, 0xC0, 0xFF, 0xFF, 0x7F,
    0xFE, 0x3F, 0xFC, 0x0F, 0xF0, 0x0F, 0xF0, 0x1F, 0xF8, 0x3F, 0xFC,
    0x39, 0x9C, 0x71, 0x8E, 0x61, 0x86, 0x01, 0x80, 0x01, 0x80};

// 3 = Sun
const uint8_t ICON_SUN[] PROGMEM = {
    0x01, 0x80, 0x21, 0x84, 0x11, 0x88, 0x09, 0x90, 0x07, 0xE0, 0x0F,
    0xF0, 0x0F, 0xF0, 0xCF, 0xF3, 0xCF, 0xF3, 0x0F, 0xF0, 0x0F, 0xF0,
    0x07, 0xE0, 0x09, 0x90, 0x11, 0x88, 0x21, 0x84, 0x01, 0x80};

// 4 = Music Note
const uint8_t ICON_MUSIC[] PROGMEM = {
    0x00, 0x7C, 0x00, 0x7F, 0x00, 0x63, 0x00, 0x60, 0x00, 0x60, 0x00,
    0x60, 0x00, 0x60, 0x00, 0x60, 0x00, 0x60, 0x00, 0x60, 0x1E, 0x60,
    0x3F, 0x60, 0x3F, 0x60, 0x3F, 0x60, 0x1E, 0x00, 0x00, 0x00};

// 5 = Bell
const uint8_t ICON_BELL[] PROGMEM = {
    0x01, 0x80, 0x01, 0x80, 0x07, 0xE0, 0x0F, 0xF0, 0x0F, 0xF0, 0x1F,
    0xF8, 0x1F, 0xF8, 0x1F, 0xF8, 0x1F, 0xF8, 0x3F, 0xFC, 0x3F, 0xFC,
    0x7F, 0xFE, 0xFF, 0xFF, 0x00, 0x00, 0x03, 0xC0, 0x03, 0xC0};

// 6 = Checkmark
const uint8_t ICON_CHECK[] PROGMEM = {
    0x00, 0x00, 0x00, 0x02, 0x00, 0x06, 0x00, 0x0E, 0x00, 0x1C, 0x00,
    0x38, 0x00, 0x70, 0x00, 0xE0, 0xC1, 0xC0, 0xE3, 0x80, 0x77, 0x00,
    0x3E, 0x00, 0x1C, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00};

// 7 = WiFi
const uint8_t ICON_WIFI[] PROGMEM = {
    0x00, 0x00, 0x0F, 0xF0, 0x3F, 0xFC, 0x70, 0x0E, 0xE0, 0x07, 0xC0,
    0x03, 0x0F, 0xF0, 0x1F, 0xF8, 0x38, 0x1C, 0x10, 0x08, 0x03, 0xC0,
    0x07, 0xE0, 0x06, 0x60, 0x00, 0x00, 0x01, 0x80, 0x01, 0x80};

// Lookup table for icon bitmaps (index 0 = null/none)
const uint8_t *const ICON_BITMAPS[] = {nullptr,    ICON_HEART, ICON_STAR,
                                       ICON_SUN,   ICON_MUSIC, ICON_BELL,
                                       ICON_CHECK, ICON_WIFI};

// ─── HTML Page ──────────────────────────────────────────────────────────────
const char HTML_PAGE[] PROGMEM = R"rawhtml(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP32 OLED Message</title>
  <style>
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body {
      font-family: 'Segoe UI', system-ui, -apple-system, sans-serif;
      background: linear-gradient(135deg, #0f0c29, #302b63, #24243e);
      color: #e0e0e0;
      min-height: 100vh;
      display: flex;
      justify-content: center;
      align-items: center;
    }
    .card {
      background: rgba(255,255,255,0.05);
      backdrop-filter: blur(12px);
      border: 1px solid rgba(255,255,255,0.1);
      border-radius: 20px;
      padding: 40px 32px;
      width: 90%;
      max-width: 420px;
      box-shadow: 0 8px 32px rgba(0,0,0,0.4);
    }
    h1 {
      font-size: 1.5rem;
      text-align: center;
      margin-bottom: 8px;
      background: linear-gradient(90deg, #00d2ff, #3a7bd5);
      -webkit-background-clip: text;
      -webkit-text-fill-color: transparent;
    }
    .subtitle {
      text-align: center;
      font-size: 0.85rem;
      color: #888;
      margin-bottom: 28px;
    }
    label {
      display: block;
      font-size: 0.9rem;
      margin-bottom: 8px;
      color: #aaa;
    }
    textarea {
      width: 100%;
      height: 100px;
      padding: 12px;
      border: 1px solid rgba(255,255,255,0.15);
      border-radius: 12px;
      background: rgba(0,0,0,0.3);
      color: #fff;
      font-size: 1rem;
      resize: vertical;
      outline: none;
      transition: border 0.3s;
    }
    textarea:focus { border-color: #3a7bd5; }
    button {
      margin-top: 16px;
      width: 100%;
      padding: 14px;
      border: none;
      border-radius: 12px;
      background: linear-gradient(90deg, #00d2ff, #3a7bd5);
      color: #fff;
      font-size: 1rem;
      font-weight: 600;
      cursor: pointer;
      transition: transform 0.15s, box-shadow 0.3s;
    }
    button:hover {
      transform: translateY(-2px);
      box-shadow: 0 6px 20px rgba(58,123,213,0.4);
    }
    button:active { transform: translateY(0); }
    .status {
      margin-top: 20px;
      text-align: center;
      font-size: 0.85rem;
      color: #6c6;
      min-height: 1.2em;
    }
    .current {
      margin-top: 24px;
      padding: 12px 16px;
      background: rgba(0,0,0,0.25);
      border-radius: 10px;
      border-left: 3px solid #3a7bd5;
    }
    .current-label {
      font-size: 0.75rem;
      color: #666;
      text-transform: uppercase;
      letter-spacing: 1px;
      margin-bottom: 6px;
    }
    .current-text {
      font-size: 0.95rem;
      word-break: break-word;
    }
    select {
      width: 100%;
      padding: 12px;
      border: 1px solid rgba(255,255,255,0.15);
      border-radius: 12px;
      background: rgba(0,0,0,0.3);
      color: #fff;
      font-size: 1rem;
      outline: none;
      margin-bottom: 14px;
      cursor: pointer;
      transition: border 0.3s;
      appearance: none;
      -webkit-appearance: none;
      background-image: url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='12' height='12' viewBox='0 0 12 12'%3E%3Cpath fill='%23888' d='M6 8L1 3h10z'/%3E%3C/svg%3E");
      background-repeat: no-repeat;
      background-position: right 12px center;
    }
    select:focus { border-color: #3a7bd5; }
    select option { background: #1a1a2e; color: #fff; }
    .form-row {
      display: flex;
      gap: 10px;
      align-items: flex-end;
    }
    .form-row > div { flex: 1; }
  </style>
</head>
<body>
  <div class="card">
    <h1>📺 OLED Message</h1>
    <p class="subtitle">ESP32 Web Display Controller</p>
    <form id="msgForm">
      <label for="icon">Icone (exibido no display):</label>
      <select id="icon" name="icon">
        <option value="0">Nenhum</option>
        <option value="1">❤️ Coracao</option>
        <option value="2">⭐ Estrela</option>
        <option value="3">☀️ Sol</option>
        <option value="4">🎵 Musica</option>
        <option value="5">🔔 Sino</option>
        <option value="6">✅ Check</option>
        <option value="7">📶 WiFi</option>
      </select>
      <label for="msg">Mensagem (opcional se icone selecionado):</label>
      <textarea id="msg" name="msg" maxlength="140"
                placeholder="Sua mensagem aparecerá no display..."></textarea>
      <button type="submit">🚀 Enviar para o Display</button>
    </form>
    <div class="status" id="status"></div>
    <div class="current">
      <div class="current-label">Mensagem atual</div>
      <div class="current-text" id="currentMsg">---</div>
    </div>
  </div>
  <script>
    // Fetch current message on load
    fetch('/current').then(r => r.text()).then(t => {
      document.getElementById('currentMsg').textContent = t;
    });

    document.getElementById('msgForm').addEventListener('submit', function(e) {
      e.preventDefault();
      const msg = document.getElementById('msg').value;
      const icon = document.getElementById('icon').value;
      const status = document.getElementById('status');
      if (!msg.trim() && icon === '0') { status.textContent = '⚠️ Escolha um icone ou digite uma mensagem!'; return; }

      fetch('/message', {
        method: 'POST',
        headers: {'Content-Type': 'application/x-www-form-urlencoded'},
        body: 'msg=' + encodeURIComponent(msg) + '&icon=' + icon
      }).then(r => {
        if (r.ok) {
          const iconText = document.getElementById('icon').selectedOptions[0].text;
          status.textContent = '✅ Mensagem enviada!';
          document.getElementById('currentMsg').textContent = (icon !== '0' ? iconText + ' ' : '') + msg;
          document.getElementById('msg').value = '';
          setTimeout(() => status.textContent = '', 3000);
        } else {
          status.textContent = '❌ Erro ao enviar.';
        }
      }).catch(() => status.textContent = '❌ Sem conexão.');
    });
  </script>
</body>
</html>
)rawhtml";

// ─── UTF-8 Accent Removal ───────────────────────────────────────────────────

/**
 * Converts UTF-8 accented characters to ASCII equivalents.
 * The Adafruit GFX default font only supports ASCII (0-127).
 * Portuguese accents (á,é,ã,ç,ê,etc.) are 2-byte UTF-8 sequences:
 *   0xC3 followed by a second byte that identifies the character.
 */
String removeAccents(const String &input) {
  String output;
  output.reserve(input.length());

  for (int i = 0; i < (int)input.length(); i++) {
    uint8_t c = (uint8_t)input.charAt(i);

    // 2-byte UTF-8 sequence starting with 0xC3 (Latin-1 Supplement)
    if (c == 0xC3 && (i + 1) < (int)input.length()) {
      uint8_t next = (uint8_t)input.charAt(i + 1);
      i++; // consume second byte

      switch (next) {
      // Uppercase
      case 0x80:
      case 0x81:
      case 0x82:
      case 0x83:
      case 0x84:
      case 0x85:
        output += 'A';
        break; // À Á Â Ã Ä Å
      case 0x87:
        output += 'C';
        break; // Ç
      case 0x88:
      case 0x89:
      case 0x8A:
      case 0x8B:
        output += 'E';
        break; // È É Ê Ë
      case 0x8C:
      case 0x8D:
      case 0x8E:
      case 0x8F:
        output += 'I';
        break; // Ì Í Î Ï
      case 0x91:
        output += 'N';
        break; // Ñ
      case 0x92:
      case 0x93:
      case 0x94:
      case 0x95:
      case 0x96:
        output += 'O';
        break; // Ò Ó Ô Õ Ö
      case 0x99:
      case 0x9A:
      case 0x9B:
      case 0x9C:
        output += 'U';
        break; // Ù Ú Û Ü

      // Lowercase
      case 0xA0:
      case 0xA1:
      case 0xA2:
      case 0xA3:
      case 0xA4:
      case 0xA5:
        output += 'a';
        break; // à á â ã ä å
      case 0xA7:
        output += 'c';
        break; // ç
      case 0xA8:
      case 0xA9:
      case 0xAA:
      case 0xAB:
        output += 'e';
        break; // è é ê ë
      case 0xAC:
      case 0xAD:
      case 0xAE:
      case 0xAF:
        output += 'i';
        break; // ì í î ï
      case 0xB1:
        output += 'n';
        break; // ñ
      case 0xB2:
      case 0xB3:
      case 0xB4:
      case 0xB5:
      case 0xB6:
        output += 'o';
        break; // ò ó ô õ ö
      case 0xB9:
      case 0xBA:
      case 0xBB:
      case 0xBC:
        output += 'u';
        break; // ù ú û ü

      default:
        output += '?';
        break; // Unknown accented char
      }
    }
    // 2-byte UTF-8 starting with 0xC2 (common symbols)
    else if (c == 0xC2 && (i + 1) < (int)input.length()) {
      i++; // skip second byte (non-printable in ASCII)
      output += '?';
    }
    // Multi-byte UTF-8 (3+ bytes, e.g. emojis) — skip all continuation bytes
    else if (c >= 0xE0) {
      int skip = (c >= 0xF0) ? 3 : 2;
      i += skip;
      output += '*'; // Placeholder for emoji/symbol
    }
    // Normal ASCII
    else {
      output += (char)c;
    }
  }

  return output;
}

// ─── OLED Display Functions ─────────────────────────────────────────────────

/**
 * Displays a message on the OLED with word-boundary wrap (no hyphenation).
 * Font size 1 = 6x8 px → 21 chars/line, 8 lines on 128x64.
 */
void displayMessage(const String &msg) {
  String safeMsg = removeAccents(msg); // Strip accents for OLED font

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // Draw icon at top-left if selected
  int textX = 0;
  if (currentIcon > 0 && currentIcon < NUM_ICONS && ICON_BITMAPS[currentIcon]) {
    display.drawBitmap(0, 0, ICON_BITMAPS[currentIcon], ICON_SIZE, ICON_SIZE,
                       SSD1306_WHITE);
    textX = ICON_SIZE + 4; // Shift text to the right of icon
  }

  display.setCursor(textX, 0);

  // maxRows = 8 lines on 128x64 display at font size 1
  const int maxRows = SCREEN_HEIGHT / 8;
  int lineCount = 0;
  int idx = 0;
  int len = safeMsg.length();

  while (idx < len && lineCount < maxRows) {
    // Lines beside the icon (0-1) are narrower; lines below use full width
    int lineX = (lineCount < 2 && currentIcon > 0) ? textX : 0;
    int lineCols = (SCREEN_WIDTH - lineX) / 6;

    // Skip leading spaces at line start
    while (idx < len && safeMsg.charAt(idx) == ' ')
      idx++;
    if (idx >= len)
      break;

    // Handle explicit newlines
    if (safeMsg.charAt(idx) == '\n') {
      lineCount++;
      idx++;
      continue;
    }

    // Build one line respecting word boundaries
    String line = "";
    int col = 0;

    while (idx < len && col < lineCols) {
      char c = safeMsg.charAt(idx);
      if (c == '\n') {
        idx++;
        break;
      }

      // Extract next word
      String word = "";
      int wordStart = idx;
      while (idx < len && safeMsg.charAt(idx) != ' ' &&
             safeMsg.charAt(idx) != '\n') {
        word += safeMsg.charAt(idx);
        idx++;
      }

      // Skip trailing space after word
      int spaceAfter = 0;
      if (idx < len && safeMsg.charAt(idx) == ' ') {
        spaceAfter = 1;
      }

      int neededLen = (col > 0) ? (1 + word.length())
                                : word.length(); // +1 for space separator

      if (neededLen <= (lineCols - col)) {
        // Word fits on current line
        if (col > 0) {
          line += ' ';
          col++;
        }
        line += word;
        col += word.length();
        if (spaceAfter)
          idx++; // consume the space
      } else if (col == 0 && (int)word.length() > lineCols) {
        // Single word longer than line → force character wrap
        line = word.substring(0, lineCols);
        col = lineCols;
        idx = wordStart + lineCols; // rewind to remaining chars
      } else {
        // Word doesn't fit → push it to next line
        idx = wordStart; // rewind so this word is picked up next iteration
        break;
      }
    }

    if (line.length() > 0) {
      display.setCursor(lineX, lineCount * 8);
      display.println(line);
      lineCount++;
    }
  }

  // If message was truncated, show indicator
  if (idx < (int)safeMsg.length()) {
    display.setCursor(SCREEN_WIDTH - 18, SCREEN_HEIGHT - 8);
    display.print("...");
  }

  display.display();
}

/**
 * Shows a centered single-line status on the OLED (for boot messages).
 */
void displayStatus(const char *line1, const char *line2 = nullptr) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // Center line 1
  int16_t x1 = (SCREEN_WIDTH - strlen(line1) * 6) / 2;
  display.setCursor(x1 > 0 ? x1 : 0, 20);
  display.println(line1);

  if (line2) {
    int16_t x2 = (SCREEN_WIDTH - strlen(line2) * 6) / 2;
    display.setCursor(x2 > 0 ? x2 : 0, 36);
    display.println(line2);
  }

  display.display();
}

// ─── Web Server Handlers ────────────────────────────────────────────────────

void handleRoot() { server.send(200, "text/html", HTML_PAGE); }

void handleMessage() {
  // Parse icon selection
  if (server.hasArg("icon")) {
    currentIcon = server.arg("icon").toInt();
    if (currentIcon < 0 || currentIcon >= NUM_ICONS)
      currentIcon = 0;
  } else {
    currentIcon = 0;
  }

  // Parse message (optional if icon is selected)
  if (server.hasArg("msg")) {
    currentMessage = server.arg("msg");
    currentMessage.trim();
    // Enforce 140 char limit server-side
    if (currentMessage.length() > 140) {
      currentMessage = currentMessage.substring(0, 140);
    }
  } else {
    currentMessage = "";
  }

  // Must have at least an icon or a message
  if (currentMessage.length() == 0 && currentIcon == 0) {
    server.send(400, "text/plain", "Send an icon or a message");
    return;
  }

  Serial.printf("[WEB] Icon: %s | Msg: %s\n", ICON_NAMES[currentIcon],
                currentMessage.c_str());

  displayMessage(currentMessage);
  server.send(200, "text/plain", "OK");
}

void handleCurrent() { server.send(200, "text/plain", currentMessage); }

void handleNotFound() { server.send(404, "text/plain", "404 - Not Found"); }

// ─── Setup ──────────────────────────────────────────────────────────────────

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("\n================================");
  Serial.println(" ESP32 OLED Web Message Display");
  Serial.println("================================");

  // ── Initialize I2C and OLED ──
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000); // 400 kHz Fast Mode

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR)) {
    Serial.println("[ERROR] SSD1306 not found! Check wiring.");
    // Blink built-in LED as error indicator
    pinMode(2, OUTPUT);
    while (true) {
      digitalWrite(2, !digitalRead(2));
      delay(200);
    }
  }
  Serial.println("[OK] OLED initialized.");
  displayStatus("Inicializando...");

  // ── Connect to Wi-Fi ──
  Serial.printf("[WIFI] Connecting to: %s\n", WIFI_SSID);
  displayStatus("Conectando WiFi...", WIFI_SSID);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    attempts++;

    if (attempts > 40) { // 20 second timeout
      Serial.println("\n[ERROR] Wi-Fi connection failed!");
      displayStatus("WiFi FALHOU!", "Verifique credenciais");
      delay(5000);
      ESP.restart();
    }
  }

  Serial.println();
  Serial.print("[WIFI] Connected! IP: ");
  Serial.println(WiFi.localIP());

  // Show IP on OLED
  String ipStr = WiFi.localIP().toString();
  char ipLine[32];
  snprintf(ipLine, sizeof(ipLine), "IP: %s", ipStr.c_str());
  displayStatus("WiFi Conectado!", ipLine);
  delay(2000);

  // ── Configure Web Server Routes ──
  server.on("/", HTTP_GET, handleRoot);
  server.on("/message", HTTP_POST, handleMessage);
  server.on("/current", HTTP_GET, handleCurrent);
  server.onNotFound(handleNotFound);

  server.begin();
  Serial.printf("[WEB] Server started on port %d\n", WEB_PORT);
  Serial.printf("[WEB] Open: http://%s/\n", ipStr.c_str());

  // Show initial message
  displayMessage(currentMessage);
}

// ─── Main Loop ──────────────────────────────────────────────────────────────

void loop() {
  server.handleClient();
  yield(); // Prevent Task Watchdog Timer reset (rst:0xc)
}
