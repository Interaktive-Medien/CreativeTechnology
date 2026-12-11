/*******************************************************************************
 * Licht Node mit ESP32 C6 für die Übungen 13.2 und 14
 * Minor Creative Technology HS26, Josue Kehl
 *
 * Grundlage ist der Kurs Sketch 02_OSC_video2strip_reduced (Stand 01.11.2026).
 * Erweitert, damit ein einziges Board beide Übungen kann:
 *
 * 1. Eigenes WLAN (Access Point): Der ESP32 baut selbst ein WLAN auf.
 *    So braucht es keinen Router und kein privates WLAN Passwort im Code.
 *      WLAN Name:  Josue_Scheinwerfer
 *      Passwort:   touchdesigner
 *      IP ESP32:   192.168.4.1   (der Mac bekommt automatisch eine 192.168.4.x)
 *
 * 2. Übung 14, Video auf LED Ring:
 *    OSC Nachricht "/colors" mit 36 Werten (Rot, Grün, Blau für 12 LEDs)
 *    auf Port 8000, genau wie im Kurs Sketch.
 *    Als Ersatz gehen die gleichen 36 Bytes auch über das USB Kabel
 *    (Serial, 115200 Baud), wie im Kurs Sketch 03_Serial_video2strip.
 *
 * 3. Übung 13.2, Scheinwerfer über Art Net:
 *    Der ESP32 ist ein Art Net Node. Er empfängt ArtDMX Pakete auf Port 6454
 *    und macht aus dem Ring einen einfachen RGB Scheinwerfer, DMX Startadresse 1:
 *      Kanal 1 Rot, Kanal 2 Grün, Kanal 3 Blau, Kanal 4 Dimmer, Kanal 5 Strobe
 *
 * 4. Kommen 3 Sekunden lang keine Daten, läuft ein Lichtpunkt langsam im Kreis.
 *    Daran sieht man, dass der Ring richtig angeschlossen ist.
 *
 * Verkabelung DFRobot LED Ring (12 x WS2812):
 *   Der schwarze Stecker vom Ringkabel passt direkt auf die drei Pins G, 5V und 3:
 *   schwarzes Kabel (GND) auf G, rotes Kabel (VCC) auf 5V, grünes Kabel (Signal) auf 3.
 *   Das Signal geht deshalb auf GPIO 3 und zusätzlich auf GPIO 2 wie im Kurs
 *   Steckschema. So funktionieren beide Arten zu verkabeln.
 *
 * Libraries: "Adafruit NeoPixel" by Adafruit und "OSC" by Adrian Freed
 * Board: ESP32C6 Dev Module, Einstellung "USB CDC On Boot" auf "Enabled"
 *   Serial  = oberer USB Anschluss "USB" (direkt im Chip)
 *   Serial0 = unterer USB Anschluss "UART" (über den USB Wandler)
 ********************************************************************************/

#include <WiFi.h>
#include <WiFiUdp.h>
#include <OSCMessage.h>
#include <Adafruit_NeoPixel.h>

///////////////////////////////////////////////// WLAN (Access Point)

const char* apName = "Josue_Scheinwerfer";
const char* apPass = "touchdesigner";          // mindestens 8 Zeichen

///////////////////////////////////////////////// OSC (Übung 14)

WiFiUDP Udp;
const unsigned int localPort = 8000;           // wie im Kurs Sketch
uint8_t oscBuf[512];                           // Puffer für ein OSC Paket

///////////////////////////////////////////////// Art Net (Übung 13.2)

WiFiUDP UdpArtnet;
const unsigned int artnetPort = 6454;          // Standard Port von Art Net
const int dmxStart = 1;                        // DMX Startadresse des Scheinwerfers
uint8_t artBuf[600];                           // Puffer für ein Art Net Paket

uint8_t spotRot = 0, spotGruen = 0, spotBlau = 0;
uint8_t spotDimmer = 255, spotStrobe = 0;

///////////////////////////////////////////////// LED Ring

const int stripPin = 2;                        // wie im Kurs Steckschema
const int stripPin2 = 3;                       // Stecker vom Ring direkt auf G, 5V und 3
const int num_leds = 12;
const int helligkeit = 200;                    // 0 bis 255, 200 schont den USB Anschluss
Adafruit_NeoPixel strip(num_leds, stripPin, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel strip2(num_leds, stripPin2, NEO_GRB + NEO_KHZ800);

///////////////////////////////////////////////// Serial (USB Kabel)

struct SerialEmpfang {
  uint8_t buf[num_leds * 3];
  int index = 0;
  unsigned long letztesByte = 0;
};
SerialEmpfang empfangUART;                     // unterer USB Anschluss "UART"
SerialEmpfang empfangUSB;                      // oberer USB Anschluss "USB"

///////////////////////////////////////////////// Status

enum Quelle { KEINE, OSC_WLAN, SERIAL_KABEL, ARTNET };
Quelle quelle = KEINE;
unsigned long letzteDaten = 0;


void setup() {
  Serial.begin(115200);                        // oberer Anschluss "USB"
  Serial.setTxTimeoutMs(0);                    // nie warten, falls am Mac niemand mitliest
  Serial0.begin(115200);                       // unterer Anschluss "UART"
  setupStrip();
  startAccessPoint();
  Udp.begin(localPort);
  UdpArtnet.begin(artnetPort);
  meldung("Bereit: OSC Port 8000, Art Net Port 6454, Serial 115200 Baud");
}


void loop() {
  receiveOSC_StripData();                      // Übung 14 über WLAN
  receiveSerial(Serial, empfangUSB);           // Übung 14 über USB Kabel
  receiveSerial(Serial0, empfangUART);
  receiveArtnet();                             // Übung 13.2

  if (quelle == ARTNET) zeigeScheinwerfer();

  if (millis() - letzteDaten > 3000) {         // seit 3 Sekunden keine Daten
    quelle = KEINE;
    warteAnimation();
  }

  delay(1);
}

///////////////////////////////////////////////// WLAN

void startAccessPoint() {
  WiFi.mode(WIFI_AP);
  if (WiFi.softAP(apName, apPass)) {
    meldung("WLAN " + String(apName) + " gestartet, IP Adresse: " + WiFi.softAPIP().toString());
  } else {
    meldung("WLAN konnte nicht gestartet werden");
  }
}

// Textmeldung an beide USB Anschlüsse (für den Seriellen Monitor)
void meldung(String text) {
  Serial.println(text);
  Serial0.println(text);
}

///////////////////////////////////////////////// OSC (Übung 14)

void receiveOSC_StripData() {
  int size;
  int lastSize = 0;

  // Alle wartenden Pakete lesen, nur das neueste behalten (wie im Kurs Sketch)
  while ((size = Udp.parsePacket()) > 0) {
    if (size > (int)sizeof(oscBuf)) continue;  // zu gross, verwerfen
    Udp.read(oscBuf, size);
    lastSize = size;
  }
  if (lastSize == 0) return;                   // nichts Neues angekommen

  OSCMessage msg;
  msg.fill(oscBuf, lastSize);

  if (!msg.hasError() && strcmp(msg.getAddress(), "/colors") == 0 && msg.size() >= num_leds * 3) {
    for (int i = 0; i < num_leds; i++) {
      strip.setPixelColor(i, oscWert(msg, i * 3), oscWert(msg, i * 3 + 1), oscWert(msg, i * 3 + 2));
    }
    ringZeigen();
    datenEmpfangen(OSC_WLAN);
  }
}

// Ganzzahlen wie im Kurs, Kommazahlen werden auch akzeptiert
uint8_t oscWert(OSCMessage& msg, int i) {
  int wert = 0;
  if (msg.isInt(i)) wert = msg.getInt(i);
  else if (msg.isFloat(i)) wert = (int)msg.getFloat(i);
  return constrain(wert, 0, 255);
}

///////////////////////////////////////////////// Serial (Übung 14 über USB Kabel)

// TouchDesigner schickt pro Bild 36 Bytes (R, G, B für jede LED) und macht dann eine Pause.
// Ein Bild gilt erst, wenn genau 36 Bytes kamen und danach Ruhe ist. So bleibt der
// Empfang synchron, auch wenn das Board erst später angesteckt wird.
void receiveSerial(Stream& port, SerialEmpfang& e) {
  while (port.available() > 0) {
    unsigned long jetzt = millis();
    if (jetzt - e.letztesByte > 8) e.index = 0;  // nach einer Pause beginnt ein neues Bild
    e.letztesByte = jetzt;
    uint8_t wert = port.read();
    if (e.index < num_leds * 3) e.buf[e.index] = wert;
    e.index++;                                   // zählt auch zu lange Pakete mit
  }

  if (e.index == num_leds * 3 && millis() - e.letztesByte > 4) {
    for (int i = 0; i < num_leds; i++) {
      strip.setPixelColor(i, e.buf[i * 3], e.buf[i * 3 + 1], e.buf[i * 3 + 2]);
    }
    ringZeigen();
    e.index = 0;
    datenEmpfangen(SERIAL_KABEL);
  }
}

///////////////////////////////////////////////// Art Net (Übung 13.2)

void receiveArtnet() {
  int size;
  while ((size = UdpArtnet.parsePacket()) > 0) {
    if (size > (int)sizeof(artBuf)) continue;
    UdpArtnet.read(artBuf, size);
    leseArtDmx(artBuf, size);
  }
}

// Aufbau eines ArtDMX Pakets:
// Byte 0 bis 7 Kennung "Art-Net" mit Nullbyte, Byte 8 und 9 OpCode 0x5000,
// Byte 14 und 15 Universe, Byte 16 und 17 Anzahl Kanäle, ab Byte 18 die DMX Werte
void leseArtDmx(const uint8_t* p, int size) {
  if (size < 18) return;
  if (memcmp(p, "Art-Net", 8) != 0) return;     // vergleicht auch das Nullbyte
  uint16_t opcode = p[8] | (p[9] << 8);          // Little Endian
  if (opcode != 0x5000) return;                  // nur ArtDMX (Lichtwerte)

  int anzahl = (p[16] << 8) | p[17];             // Big Endian
  if (anzahl > size - 18) anzahl = size - 18;
  const uint8_t* dmx = p + 18;
  int k = dmxStart - 1;

  if (anzahl > k)     spotRot   = dmx[k];
  if (anzahl > k + 1) spotGruen = dmx[k + 1];
  if (anzahl > k + 2) spotBlau  = dmx[k + 2];
  spotDimmer = (anzahl > k + 3) ? dmx[k + 3] : 255;
  spotStrobe = (anzahl > k + 4) ? dmx[k + 4] : 0;
  datenEmpfangen(ARTNET);
}

// Alle 12 LEDs zeigen die gleiche Farbe, wie ein Scheinwerfer
void zeigeScheinwerfer() {
  static unsigned long letzteAusgabe = 0;
  if (millis() - letzteAusgabe < 10) return;     // 100 Mal pro Sekunde reicht
  letzteAusgabe = millis();

  bool an = true;
  if (spotStrobe > 10) {                         // Kanal 5: 0 bis 10 = kein Strobe
    float blitzeProSekunde = 1.0 + (spotStrobe - 11) * 19.0 / 244.0;  // 1 bis 20
    unsigned long periode = (unsigned long)(1000.0 / blitzeProSekunde);
    an = (millis() % periode) < periode / 3;
  }

  uint8_t r = an ? spotRot   * spotDimmer / 255 : 0;
  uint8_t g = an ? spotGruen * spotDimmer / 255 : 0;
  uint8_t b = an ? spotBlau  * spotDimmer / 255 : 0;
  for (int i = 0; i < num_leds; i++) {
    strip.setPixelColor(i, r, g, b);
  }
  ringZeigen();
}

///////////////////////////////////////////////// LED Ring

void setupStrip() {
  strip.begin();
  strip2.begin();
  strip.setBrightness(helligkeit);
  strip2.setBrightness(helligkeit);
  ringZeigen();
}

// Gibt die Farben aus, auf GPIO 2 und GPIO 3 gleichzeitig
void ringZeigen() {
  memcpy(strip2.getPixels(), strip.getPixels(), num_leds * 3);
  strip.show();
  strip2.show();
}

// Ein türkiser Lichtpunkt mit Schweif läuft langsam im Kreis
void warteAnimation() {
  static unsigned long letzteAusgabe = 0;
  if (millis() - letzteAusgabe < 30) return;
  letzteAusgabe = millis();

  float kopf = fmod(millis() / 250.0, num_leds);   // alle 0.25 Sekunden eine LED weiter
  for (int i = 0; i < num_leds; i++) {
    float abstand = kopf - i;
    if (abstand < 0) abstand += num_leds;
    float h = abstand < 4 ? 1.0 - abstand / 4.0 : 0.0;   // Schweif über 4 LEDs
    strip.setPixelColor(i, 0, (uint8_t)(70 * h), (uint8_t)(110 * h));
  }
  ringZeigen();
}

///////////////////////////////////////////////// Status

void datenEmpfangen(Quelle q) {
  quelle = q;
  letzteDaten = millis();
}
