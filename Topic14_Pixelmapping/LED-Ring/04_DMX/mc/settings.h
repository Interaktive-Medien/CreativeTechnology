/**********************************************************************************************
 *  settings.h
 *  Persistente Einstellungen der Art-Net Box (Preferences, Namespace "artnetbox").
 *  Lädt die Werte beim Start, prüft Grenzen und berechnet daraus das Kanal-Mapping
 *  (welches Universe / welcher Kanal gehört zu welchem Pixel).
 *  Gespeichert werden die Werte über die Konfigurationsseite (wlan.h -> handlePortalSave()).
 *
 *  Keys:  boxid, net, subnet, universe, startaddr, pixels, brightness, colororder
 **********************************************************************************************/

#ifndef SETTINGS_H
#define SETTINGS_H

#include <Preferences.h>

#define PREFS_NAMESPACE "artnetbox"
#define PIXELS_PER_UNIVERSE 170  // 170 x 3 = 510 von 512 DMX-Kanälen
#define MAX_UNIVERSES 4
#define MAX_PIXELS (PIXELS_PER_UNIVERSE * MAX_UNIVERSES)  // 680

Preferences preferences;  // wird auch in wlan.h benutzt

struct Settings {
  int boxid;          // Nummer der Box -> WLAN-Name "artnetbox<ID>"
  int net;            // Art-Net Net     0..127
  int subnet;         // Art-Net Subnet  0..15
  int universe;       // Art-Net Universe 0..15 (erstes Universe der Box)
  int startAddress;   // DMX-Startadresse im ersten Universe, 1..510
  int numPixels;      // Anzahl Pixel (Ring = 12, mit Strip entsprechend mehr)
  int brightness;     // maximale Helligkeit 0..255
  String colorOrder;  // "GRB" (WS2812B/WS2813/WS2815) oder "RGB"
};
Settings settings;

// Anzahl Pixel, die im ersten Universe ab der Startadresse Platz haben
int pixelsInFirstUniverse() {
  return min(PIXELS_PER_UNIVERSE, (512 - (settings.startAddress - 1)) / 3);
}

// Anzahl Universes, die für alle Pixel nötig sind (aufgerufen in artnet.h, display.h)
int universeCount() {
  int rest = settings.numPixels - pixelsInFirstUniverse();
  if (rest <= 0) return 1;
  return 1 + (rest + PIXELS_PER_UNIVERSE - 1) / PIXELS_PER_UNIVERSE;
}

// 15-Bit Port-Address des ersten Universes: Net (7 Bit) | Subnet (4 Bit) | Universe (4 Bit)
uint16_t startPortAddress() {
  return (settings.net << 8) | (settings.subnet << 4) | settings.universe;
}

// aufgerufen in mc.ino -> setup()
void loadSettings() {
  preferences.begin(PREFS_NAMESPACE, true);
  settings.boxid        = preferences.getInt("boxid", 1);
  settings.net          = constrain(preferences.getInt("net", 0), 0, 127);
  settings.subnet       = constrain(preferences.getInt("subnet", 0), 0, 15);
  settings.universe     = constrain(preferences.getInt("universe", 0), 0, 15);
  settings.startAddress = constrain(preferences.getInt("startaddr", 1), 1, 510);
  settings.numPixels    = preferences.getInt("pixels", 12);
  settings.brightness   = constrain(preferences.getInt("brightness", 150), 0, 255);
  settings.colorOrder   = preferences.getString("colororder", "GRB");
  preferences.end();

  // Pixelanzahl begrenzen: höchstens MAX_UNIVERSES Universes
  int maxPixels = pixelsInFirstUniverse() + (MAX_UNIVERSES - 1) * PIXELS_PER_UNIVERSE;
  settings.numPixels = constrain(settings.numPixels, 1, maxPixels);
}

// Name der Box, z. B. "artnetbox1" (WLAN-Hotspot, Hostname, ArtPollReply)
String boxName() { return "artnetbox" + String(settings.boxid); }

// aufgerufen in mc.ino -> setup()
void printSettings() {
  Serial.println("\n--- Einstellungen (Preferences) ---");
  Serial.printf("Box:          %s\n", boxName().c_str());
  Serial.printf("Net/Sub/Uni:  %d / %d / %d  (Port-Address %d)\n", settings.net,
                settings.subnet, settings.universe, startPortAddress());
  Serial.printf("Startadresse: %d\n", settings.startAddress);
  Serial.printf("Pixel:        %d (%d Universe(s))\n", settings.numPixels, universeCount());
  Serial.printf("Helligkeit:   %d\n", settings.brightness);
  Serial.printf("Farbfolge:    %s\n", settings.colorOrder.c_str());
  Serial.println("-----------------------------------\n");
}

#endif
