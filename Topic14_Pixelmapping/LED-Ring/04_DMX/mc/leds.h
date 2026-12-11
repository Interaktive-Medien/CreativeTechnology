/**********************************************************************************************
 *  leds.h
 *  Ausgabe auf LED-Ring (12 x WS2812B) und optionalem LED-Strip (WS2812B / WS2813 / WS2815).
 *  Ring und Strip hängen parallel an PIN_LEDS (GPIO 2), je über einen eigenen 330-Ohm-Widerstand.
 *  Beide bekommen denselben Datenstrom: Der Ring zeigt Pixel 1-12, der Strip alle Pixel.
 *  WS2813 und WS2815 sprechen dasselbe Protokoll wie WS2812 (NEO_KHZ800).
 *
 *  Library: Adafruit NeoPixel
 **********************************************************************************************/

#ifndef LEDS_H
#define LEDS_H

#include <Adafruit_NeoPixel.h>

Adafruit_NeoPixel strip(MAX_PIXELS, PIN_LEDS, NEO_GRB + NEO_KHZ800);

// aufgerufen in mc.ino -> setup()
void setupLeds() {
  neoPixelType order = (settings.colorOrder == "RGB") ? NEO_RGB : NEO_GRB;
  strip.updateType(order + NEO_KHZ800);
  strip.updateLength(settings.numPixels);
  strip.begin();
  strip.setBrightness(settings.brightness);
  strip.clear();
  strip.show();
}

#define RING_LEDS 12

bool artnetDataReceived = false;  // wird true beim ersten ArtDMX-Paket für diese Box
uint8_t ringValues[RING_LEDS][3];  // zuletzt empfangene DMX-Werte (R, G, B) der Ring-Pixel, fürs Display

// WLAN-Status auf dem Ring: Rot = kein WLAN / Hotspot, Grün = verbunden.
// Nur bis die ersten Art-Net-Daten ankommen, danach zeigen die Pixel nur noch Art-Net.
// aufgerufen in wlan.h -> setStatusLed()
void ledsShowStatus(bool connected) {
  if (artnetDataReceived) return;
  uint32_t color = connected ? strip.Color(0, 255, 0) : strip.Color(255, 0, 0);
  strip.clear();
  strip.fill(color, 0, min(RING_LEDS, settings.numPixels));  // nur die Ring-LEDs, nicht den ganzen Strip
  strip.show();
}

// Schreibt die DMX-Werte eines Universes in die Pixel.
// universeIndex: 0 = erstes Universe der Box (beginnt bei der Startadresse),
//                ab 1 = Folge-Universes (beginnen bei Kanal 1)
// aufgerufen in artnet.h -> handleArtDmx()
void ledsWriteUniverse(int universeIndex, const uint8_t* dmx, int length) {
  if (!artnetDataReceived) {
    artnetDataReceived = true;
    strip.clear();  // Status-Farbe entfernen
  }
  int firstPixel, channel, pixelCount;
  if (universeIndex == 0) {
    firstPixel = 0;
    channel = settings.startAddress - 1;
    pixelCount = pixelsInFirstUniverse();
  } else {
    firstPixel = pixelsInFirstUniverse() + (universeIndex - 1) * PIXELS_PER_UNIVERSE;
    channel = 0;
    pixelCount = PIXELS_PER_UNIVERSE;
  }

  for (int i = 0; i < pixelCount; i++) {
    int pixel = firstPixel + i;
    if (pixel >= settings.numPixels || channel + 2 >= length) break;
    strip.setPixelColor(pixel, dmx[channel], dmx[channel + 1], dmx[channel + 2]);
    if (pixel < RING_LEDS) memcpy(ringValues[pixel], &dmx[channel], 3);
    channel += 3;
  }
}

// aufgerufen in artnet.h, sobald ein vollständiges Bild empfangen wurde
void ledsShow() { strip.show(); }

// aufgerufen in display.h
// Liefert die empfangenen DMX-Werte (vor der Helligkeitsbegrenzung) eines Ring-Pixels
void ledsGetPixel(int index, uint8_t& r, uint8_t& g, uint8_t& b) {
  r = ringValues[index][0];
  g = ringValues[index][1];
  b = ringValues[index][2];
}

#endif
