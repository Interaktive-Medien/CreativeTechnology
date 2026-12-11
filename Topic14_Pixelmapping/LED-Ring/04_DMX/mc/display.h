/**********************************************************************************************
 *  display.h
 *  SSD1306 OLED-Display (128x64 Pixel) via I2C + Display-Taster.
 *  Der Taster "Display" (GPIO 10) schaltet zwischen fünf Seiten um:
 *    1  Netzwerk     WLAN-Status, Netzwerkname, IP-Adresse (bzw. Hotspot-Infos),
 *                    "Receiving / Waiting for Art-Net data..."
 *    2  Art-Net      Net / Subnet / Universe, Startadresse, Pixel, Helligkeit
 *    3  Live         empfangene Pakete pro Sekunde, Absender, Farbe von Pixel 1
 *    4  Pixel 2-7    empfangene Farbwerte R G B
 *    5  Pixel 8-12   empfangene Farbwerte R G B
 *  Library: Adafruit SSD1306 + Adafruit GFX + Adafruit BusIO
 *
 *  Anschluss:
 *  Display: VDD  <->  ESP32-C6: 3.3V
 *  Display: GND  <->  ESP32-C6: GND
 *  Display: SDA  <->  ESP32-C6: GPIO6
 *  Display: SCL  <->  ESP32-C6: GPIO7
 **********************************************************************************************/

#ifndef DISPLAY_H
#define DISPLAY_H

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_I2C_ADDRESS 0x3C
#define NUM_PAGES 5
#define DISPLAY_REFRESH_MS 1000
#define ARTNET_IDLE_MS 5000  // so lange ohne Daten gilt: "Waiting for Art-Net data..."

extern bool apMode;         // definiert in wlan.h
extern bool wlanConnected;  // definiert in wlan.h

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
int currentPage = 1;
bool pagesActive = false;  // false, solange beim Start Statusmeldungen angezeigt werden

// aufgerufen in mc.ino -> setup()
void setupDisplay() {
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDRESS)) {
    Serial.println("SSD1306 nicht gefunden!");
    return;
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.display();
  Serial.println("Display initialisiert.");
}

// Einfache Statusmeldung (mehrzeilig mit \n)
// aufgerufen in mc.ino und wlan.h
void displayText(String text) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(text);
  display.display();
}

// Kopfzeile mit Titel und Seitennummer, darunter eine Linie
void drawHeader(const char* title) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(title);
  display.setCursor(SCREEN_WIDTH - 18, 0);
  display.printf("%d/%d", currentPage, NUM_PAGES);
  display.drawFastHLine(0, 10, SCREEN_WIDTH, SSD1306_WHITE);
  display.setCursor(0, 14);
}

void renderPageNetwork() {
  drawHeader("Netzwerk");
  if (apMode) {
    display.println("Hotspot aktiv");
    display.printf("WLAN: %s\n", boxName().c_str());
    display.printf("IP:   %s\n", WiFi.softAPIP().toString().c_str());
    display.println("Konfig. im Browser");   // Umlaute kann die Standardschrift nicht
  } else {
    display.printf("WLAN: %s\n", wlanConnected ? "verbunden" : "getrennt");
    display.println(WiFi.SSID());
    display.printf("IP:   %s\n", wlanConnected ? WiFi.localIP().toString().c_str() : "-");
    display.printf("Name: %s\n", boxName().c_str());
  }
  // Art-Net-Status (2 Zeilen)
  bool receiving = lastDmxMillis > 0 && millis() - lastDmxMillis < ARTNET_IDLE_MS;
  display.println(receiving ? "Receiving" : "Waiting for");
  display.print("Art-Net data...");
  display.display();
}

void renderPageArtnet() {
  drawHeader("Art-Net");
  display.printf("Net/Sub/Uni: %d/%d/%d\n", settings.net, settings.subnet, settings.universe);
  int count = universeCount();
  if (count == 1) {
    display.printf("Universe: %d\n", startPortAddress());
  } else {
    display.printf("Universes: %d-%d\n", startPortAddress(), startPortAddress() + count - 1);
  }
  display.printf("Startadresse: %d\n", settings.startAddress);
  display.printf("Pixel: %d (%s)\n", settings.numPixels, settings.colorOrder.c_str());
  display.printf("Helligkeit: %d\n", settings.brightness);
  display.display();
}

void renderPageLive() {
  drawHeader("Live");
  if (lastDmxMillis == 0) {
    display.println("Noch keine Art-Net");
    display.println("Daten empfangen.");
    display.println();
    display.printf("Port %d (UDP)\n", ARTNET_PORT);
  } else {
    display.printf("Pakete/s: %d\n", packetsPerSecond);
    display.printf("Vor:  %.1f s\n", (millis() - lastDmxMillis) / 1000.0);
    display.printf("Von:  %s\n", lastSenderIP.toString().c_str());
    uint8_t r, g, b;
    ledsGetPixel(0, r, g, b);  // in leds.h
    display.printf("Pixel 1: %d %d %d\n", r, g, b);
  }
  display.display();
}

// Farbwerte der Ring-Pixel first..last (1-basiert), eine Zeile pro Pixel
void renderPagePixels(int first, int last) {
  char title[16];
  snprintf(title, sizeof(title), "Pixel %d-%d", first, last);
  drawHeader(title);
  for (int p = first; p <= last; p++) {
    if (p > settings.numPixels) {
      display.printf("P%-2d   -\n", p);  // Pixel nicht konfiguriert
      continue;
    }
    uint8_t r, g, b;
    ledsGetPixel(p - 1, r, g, b);  // in leds.h
    display.printf("P%-2d %3d %3d %3d\n", p, r, g, b);
  }
  display.display();
}

// aufgerufen in mc.ino, wlan.h und nextDisplayPage()
void renderCurrentPage() {
  pagesActive = true;
  switch (currentPage) {
    case 1: renderPageNetwork(); break;
    case 2: renderPageArtnet(); break;
    case 3: renderPageLive(); break;
    case 4: renderPagePixels(2, 7); break;
    case 5: renderPagePixels(8, 12); break;
  }
}

void nextDisplayPage() {
  currentPage++;
  if (currentPage > NUM_PAGES) currentPage = 1;
  renderCurrentPage();
}

// Zeichnet die aktuelle Seite einmal pro Sekunde neu (z. B. Live-Werte)
// aufgerufen in mc.ino -> loop()
void updateDisplay() {
  static unsigned long lastRefresh = 0;
  if (!pagesActive || millis() - lastRefresh < DISPLAY_REFRESH_MS) return;
  lastRefresh = millis();
  renderCurrentPage();
}

// Taster entprellt abfragen, bei Druck nächste Seite
// aufgerufen in mc.ino -> loop()
void checkDisplayButton() {
  static int buttonState = LOW;
  static int lastButtonState = LOW;
  static unsigned long lastDebounceTime = 0;

  int reading = digitalRead(PIN_BUTTON_DISPLAY);
  if (reading != lastButtonState) lastDebounceTime = millis();

  if (millis() - lastDebounceTime > 50 && reading != buttonState) {
    buttonState = reading;
    if (buttonState == HIGH) nextDisplayPage();
  }
  lastButtonState = reading;
}

#endif
