Rolle: du bist IoT-Entwickler
Anliegen: Erstelle mir ein Arduino-Programm für den ESP32-C6 oder (oder Alternativ ESP32-S3), das den Microcontroller in eine Art-Net-to DMX Node verwandelt.
Per Computer / Smartphone kann ich Art-Net Signale an den ESP schicken und dieser gibt die DMX signale auf einem LED Ring aus (12 LEDs) und parallel dazo auf einem LED Strip, der optional angeschlossen werden kann (5V, GND, Data In), beide ws2812b. dazu wird das gehäuse durch 3 schraubanschlüsse ergänzt. Pin 1-12 laufen bei beiden parallel. Es gibt noch 2 weitere Pins, um optional noch ein externes Netzteil anzuschliessen (zb. 5V für ws2812 oder 12v für ws2815). also 5 schraubpins insgesamt.
Der ESP soll also empfangene Art-Net Signale auf den LED strips ausgeben können und sich auch sonst wie eine reguläre Art-Net-Node verhalten.

folgende Eigenschaften:

- Art-Net-Logik: Der Code prüft korrekt auf den Header "Art-Net\0", den OpCode 0x5000 (ArtDMX) und liest ab Byte 18 die DMX-Werte aus.
- ArtPollReply, damit die Node autmatisch erkannt wird -> TouchDesigner oder andere App findet die Node automatisch
- WS2813/ws2815-Kompatibilität: sie das gleiche Protokoll wie WS2812 (NEO_GRB + NEO_KHZ800), die Adafruit_NeoPixel-Library funktioniert dafür problemlos.
- Programmstruktur mit mc.ino sowie .h Dateien für klar abgrenzbare Programmteile,
- Captive Portal Hotspot: Orientiere dich technisch (Programmaufbau) an dieser Applikation: https://github.com/Interaktive-Medien/sensorbox/tree/main
  ( LittleFS mit Website aus HTML, JS, CSS für eine Konfigurationsseite, über die z. B. das WLAN Netzwerk daheim oder in der Schule festgelegt werden kann ( SSID und PW bzw. SSID, Accountname und PW bei WPA2 Enterprise - einfach genauso machen wie im Repository oben) und die ID der Box. Captive Portal + eigenes Netzwerk des ESP lässt sich aktivieren via Taster "Display", wie im GitHub Repository oben.
  WLAN Netzwerk der Box nennt sich "artnetbox" + ID, z.B. artnetbox1.
- 3 Taster:
  - Hotspot (siehe oben)
  - Reset (Taster zwischen RST und GND)
  - Display(zwischen einzelnen Seiten auf dem Display wechseln).
- Display: SSD1306-Display. Es zeigt an:
  - IP Adresse (wird zugewiesen vom Router, falls mit anderem Router verbunden), Info, ob mit WLAN verbunden, Name des verbundenen Netzwerks,
  - Universe Number (Standard 0), Subnet Number, Net Number (lässt sich alles mit der Konfigurationsseite via Smartphone einstellen.
  - fehlt noch was?
    Perstistente Werte werden auf dem ESP in Preferences gespeicht und von dort abgerufen),
- Ziel: Von TouchDesigner oder einer anderen App aus mit DMX Chop oder DMX Pop Arrt-Net SIgnale an dieses Gerät schicken.
- wenn WLAN verbunden ist, soll, wie im Beispiel auf Github auch, die LED greün leuchten, ansonsten Rot.
- Beachte den Steckplan in mc/Steckplan.png. Passt das so?
- Erstelle auch eine Readme.md (Dokumentation). Wie auch beim Beispiel oben aauf GitHub soll es nach einer knappen Einführung (About) zwei Abschnitte haben: einen, den nur die ANwender betrifft. (Usage / Getting started). Weite Teile wirst du übernehmen können. Aich hier wird ein Gehäuse entstehen.
- Jede Datei hat einen Header, in der die Datei knapp erklärt wird, zb. welche Funktion die jeweilige Datei hat.
  Bei Funktionen erwähnen, wo sie aufgerufen werden.
  Der Code soll lesbar sein. Kommentare sind willkommen, aber zu viel ist auch nichts.
- Ordnerstruktur kannst du auch übernehmen aus dem Muster-Repository oben.
- Ich lade das Programm mit der Arduino-IDE auch den ESP.

Unten ist ein Code eines Studenten, der sich an einer ähnlichen Aufgabe probiert hat, wenn auch abgespeckter.
Vielleicht ist das brauchbar.

#include <WiFi.h>
#include <WiFiUdp.h>
#include <Adafruit_NeoPixel.h>

// WLAN (Access Point)
const char* apName = "Josue_Scheinwerfer";
const char* apPass = "touchdesigner"; // mindestens 8 Zeichen

// Art-Net
WiFiUDP UdpArtnet;
const unsigned int artnetPort = 6454;
const int dmxStart = 1; // DMX Startadresse (1-basiert)
uint8_t artBuf[600];

uint8_t spotRot = 0, spotGruen = 0, spotBlau = 0;
uint8_t spotDimmer = 255, spotStrobe = 0;

// LED Ring (GPIO 2 gemäss Steckschema)
const int stripPin = 2;
const int num_leds = 12;
const int helligkeit = 200; // 0 bis 255
Adafruit_NeoPixel strip(num_leds, stripPin, NEO_GRB + NEO_KHZ800);

void setup() {
Serial.begin(115200);

strip.begin();
strip.setBrightness(helligkeit);
strip.show();

WiFi.mode(WIFI_AP);
WiFi.softAP(apName, apPass);
Serial.println("AP gestartet, IP: " + WiFi.softAPIP().toString());

UdpArtnet.begin(artnetPort);
Serial.println("Art-Net bereit auf Port 6454");
}

void loop() {
receiveArtnet();
zeigeScheinwerfer();
delay(1);
}

void receiveArtnet() {
int size;
while ((size = UdpArtnet.parsePacket()) > 0) {
if (size > (int)sizeof(artBuf)) continue;
UdpArtnet.read(artBuf, size);
leseArtDmx(artBuf, size);
}
}

void leseArtDmx(const uint8_t\* p, int size) {
if (size < 18) return;
if (memcmp(p, "Art-Net", 8) != 0) return; // Kennung inkl. Nullbyte
uint16_t opcode = p[8] | (p[9] << 8); // Little Endian
if (opcode != 0x5000) return; // nur ArtDMX

int anzahl = (p[16] << 8) | p[17]; // Big Endian
if (anzahl > size - 18) anzahl = size - 18;
const uint8_t\* dmx = p + 18;
int k = dmxStart - 1;

if (anzahl > k) spotRot = dmx[k];
if (anzahl > k + 1) spotGruen = dmx[k + 1];
if (anzahl > k + 2) spotBlau = dmx[k + 2];
spotDimmer = (anzahl > k + 3) ? dmx[k + 3] : 255;
spotStrobe = (anzahl > k + 4) ? dmx[k + 4] : 0;
}

void zeigeScheinwerfer() {
static unsigned long letzteAusgabe = 0;
if (millis() - letzteAusgabe < 10) return;
letzteAusgabe = millis();

bool an = true;
if (spotStrobe > 10) {
float blitzeProSekunde = 1.0 + (spotStrobe - 11) \* 19.0 / 244.0;
unsigned long periode = (unsigned long)(1000.0 / blitzeProSekunde);
an = (millis() % periode) < periode / 3;
}

uint8*t r = an ? spotRot * spotDimmer / 255 : 0;
uint8*t g = an ? spotGruen * spotDimmer / 255 : 0;
uint8_t b = an ? spotBlau \* spotDimmer / 255 : 0;

for (int i = 0; i < num_leds; i++) {
strip.setPixelColor(i, r, g, b);
}
strip.show();
}
