/******************************************************************************
 *  mc.ino — Art-Net Box Hauptprogramm
 *
 *  Der ESP32-C6 arbeitet als Art-Net-Node (Art-Net -> WS2812B / WS2813 /
 *  WS2815). Er empfängt ArtDMX-Pakete per WLAN (UDP-Port 6454) und gibt die
 *  Werte als Pixel (je 3 Kanäle R, G, B) auf dem LED-Ring (12 LEDs) und
 *  parallel dazu auf einem optionalen LED-Strip aus. Beide hängen an derselben
 *  Datenleitung (GPIO 2): Der Ring zeigt die ersten 12 Pixel, der Strip alle.
 *  Auf ArtPoll antwortet die Box mit einem ArtPollReply, damit TouchDesigner
 *  und andere Art-Net-Software sie automatisch finden.
 *
 *  Ist kein bekanntes WLAN verfügbar oder wird der Taster "Hotspot" gedrückt,
 *  startet ein Captive Portal (offenes WLAN "artnetbox<ID>", z. B.
 *  "artnetbox1"). Darüber lassen sich WLAN-Zugangsdaten (Heimnetz oder
 *  WPA2-Enterprise / eduroam) sowie die Art-Net-Einstellungen (Net, Subnet,
 *  Universe, Startadresse, Pixelanzahl, Helligkeit, Box-ID) festlegen. Auch im
 *  Hotspot-Modus empfängt die Box Art-Net (IP 192.168.4.1).
 *
 *  Taster:  Hotspot (GPIO 20), Display (GPIO 10), Reset (RST <-> GND)
 *  Board:   Waveshare ESP32-C6-N8 (wie Sensorbox)
 *
 *  Die Programmteile sind in .h-Dateien ausgelagert:
 *    settings.h  Einstellungen aus Preferences laden, Kanal-Mapping berechnen
 *    leds.h      LED-Ring / LED-Strip (Adafruit NeoPixel)
 *    artnet.h    Art-Net empfangen (ArtDMX, ArtSync) und ArtPollReply senden
 *    display.h   SSD1306-Display: Statusseiten + Display-Taster
 *    wlan.h      WLAN, Captive Portal, Konfigurations-Webserver, Status-LED
 *  Die Website des Captive Portals liegt in data/ und wird per LittleFS
 *  hochgeladen (siehe README.md).
 *****************************************************************************/

#include "FS.h"
#include "LittleFS.h"
#include <Wire.h>

// ======================== Pin-Definitionen ========================

#define I2C_SDA 6
#define I2C_SCL 7
#define PIN_LEDS 2              // Data In von LED-Ring und LED-Strip (je über 330-Ohm-Widerstand)
#define PIN_BUTTON_PORTAL 20    // Taster "Hotspot" (gegen 3.3V, INPUT_PULLDOWN)
#define PIN_BUTTON_DISPLAY 10   // Taster "Display" (gegen 3.3V, INPUT_PULLDOWN)
#define PIN_LED BUILTIN_LED     // Onboard-RGB-LED (Status WLAN)

#include "settings.h"  // Einstellungen (Preferences)
#include "leds.h"      // LED-Ring + LED-Strip
#include "artnet.h"    // Art-Net-Protokoll
#include "display.h"   // SSD1306 OLED-Display
#include "wlan.h"      // WLAN + Captive Portal + Webserver

////////////////////////// LittleFS Datei-Handler

// aufgerufen in wlan.h: liefert Website-Dateien (html, css, js) aus LittleFS aus
bool handleFileRead(String path) {
  if (path.endsWith("/")) path += "index.html";

  String contentType = "text/plain";
  if (path.endsWith(".html")) contentType = "text/html";
  else if (path.endsWith(".css")) contentType = "text/css";
  else if (path.endsWith(".js")) contentType = "application/javascript";
  else if (path.endsWith(".ico")) contentType = "image/x-icon";
  else if (path.endsWith(".json")) contentType = "application/json";

  if (LittleFS.exists(path)) {
    File file = LittleFS.open(path, "r");
    server.streamFile(file, contentType);
    file.close();
    return true;
  }
  return false;
}

void setup() {
  Serial.begin(115200);

  loadSettings();   // in settings.h
  printSettings();  // in settings.h

  setupLeds();          // in leds.h
  pinMode(PIN_LED, OUTPUT);
  setStatusLed(false);  // in wlan.h: Status-LED und LED-Ring rot (noch kein WLAN)

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(400000);  // schnelleres I2C, damit das Display Art-Net kaum bremst
  setupDisplay();                         // in display.h
  displayText("Starte Art-Net Box...");   // in display.h

  if (!LittleFS.begin(true)) {
    Serial.println("LittleFS Mount fehlgeschlagen!");
    displayText("LittleFS Fehler!");
    delay(1000);
  }

  pinMode(PIN_BUTTON_DISPLAY, INPUT_PULLDOWN);
  setupPortalButton();  // in wlan.h
  setupWLAN();          // in wlan.h (verbindet oder startet Captive Portal)
  setupArtnet();        // in artnet.h

  renderCurrentPage();  // in display.h
  Serial.println("\n-------- Setup abgeschlossen, warte auf Art-Net...");
}

void loop() {
  handleArtnet();            // in artnet.h: Pakete lesen, LEDs aktualisieren
  maintainWiFiConnection();  // in wlan.h: Webserver, DNS, Hotspot-Taster, Reconnect
  checkDisplayButton();      // in display.h
  updateDisplay();           // in display.h: aktuelle Seite regelmässig neu zeichnen
}
