/**********************************************************************************************
 *  artnet.h
 *  Art-Net-Node: empfängt UDP-Pakete auf Port 6454 und wertet drei OpCodes aus:
 *    - ArtDMX  (0x5000): DMX-Werte eines Universes -> leds.h
 *    - ArtSync (0x5200): alle empfangenen Universes sofort gleichzeitig anzeigen
 *    - ArtPoll (0x2000): Suche nach Nodes -> Antwort mit ArtPollReply (0x2100),
 *                        damit TouchDesigner & Co. die Box automatisch finden
 *
 *  Aufbau eines ArtDMX-Pakets:
 *    Byte 0-7   "Art-Net\0"         Byte 8-9   OpCode (Little Endian)
 *    Byte 10-11 Protokollversion    Byte 12    Sequence     Byte 13  Physical
 *    Byte 14    SubUni (Subnet << 4 | Universe)            Byte 15  Net
 *    Byte 16-17 Anzahl Kanäle (Big Endian)                 ab Byte 18: DMX-Werte
 **********************************************************************************************/

#ifndef ARTNET_H
#define ARTNET_H

#include <WiFi.h>
#include <WiFiUdp.h>

#define ARTNET_PORT 6454
#define OP_POLL 0x2000
#define OP_POLL_REPLY 0x2100
#define OP_DMX 0x5000
#define OP_SYNC 0x5200
#define FRAME_TIMEOUT_MS 40  // fehlen Universes eines Bildes, wird nach 40 ms trotzdem angezeigt

extern bool apMode;  // definiert in wlan.h

WiFiUDP artnetUdp;
uint8_t artnetBuffer[600];

// Statistik für das Display (display.h)
unsigned long lastDmxMillis = 0;  // Zeitpunkt des letzten ArtDMX-Pakets (0 = noch keins)
IPAddress lastSenderIP;
int packetsPerSecond = 0;
int packetCounter = 0;
unsigned long lastStatsMillis = 0;
int pollReplyCounter = 0;

// Bild-Synchronisation über mehrere Universes
uint32_t receivedUniverses = 0;   // Bitmaske: welche Universes des aktuellen Bildes sind da
unsigned long frameStartMillis = 0;

// aufgerufen in mc.ino -> setup() und in wlan.h, nachdem der WLAN-Modus gewechselt hat
void setupArtnet() {
  artnetUdp.stop();
  artnetUdp.begin(ARTNET_PORT);
  Serial.printf("Art-Net hört auf UDP-Port %d\n", ARTNET_PORT);
}

void showFrame() {
  ledsShow();  // in leds.h
  receivedUniverses = 0;
}

// Antwort auf ArtPoll: ein ArtPollReply pro Universe (BindIndex 1, 2, ...)
// aufgerufen in handleArtnet() und in wlan.h nach erfolgreicher WLAN-Verbindung
void sendArtPollReply(IPAddress destination) {
  IPAddress ip = apMode ? WiFi.softAPIP() : WiFi.localIP();
  uint8_t mac[6];
  if (apMode) WiFi.softAPmacAddress(mac);
  else WiFi.macAddress(mac);

  pollReplyCounter++;
  bool receiving = lastDmxMillis > 0 && millis() - lastDmxMillis < 3000;

  for (int i = 0; i < universeCount(); i++) {
    uint16_t portAddress = startPortAddress() + i;
    uint8_t r[239];
    memset(r, 0, sizeof(r));

    memcpy(r, "Art-Net", 8);
    r[8] = OP_POLL_REPLY & 0xFF;
    r[9] = OP_POLL_REPLY >> 8;
    for (int k = 0; k < 4; k++) r[10 + k] = ip[k];
    r[14] = ARTNET_PORT & 0xFF;  // Port, Little Endian
    r[15] = ARTNET_PORT >> 8;
    r[16] = 0;  // Firmware-Version
    r[17] = 1;
    r[18] = (portAddress >> 8) & 0x7F;  // NetSwitch
    r[19] = (portAddress >> 4) & 0x0F;  // SubSwitch
    r[20] = 0x00;                       // OEM: unbekannt (0x00FF)
    r[21] = 0xFF;
    r[23] = 0xD0;  // Status1: Anzeige normal, Adresse per Web-Oberfläche gesetzt
    r[24] = 0xF0;  // ESTA-Code 0x7FF0 = Prototyp / Eigenbau
    r[25] = 0x7F;
    snprintf((char*)&r[26], 18, "%s", boxName().c_str());  // ShortName
    snprintf((char*)&r[44], 64, "Art-Net Box %d (ESP32-C6, %d Pixel)", settings.boxid,
             settings.numPixels);  // LongName
    snprintf((char*)&r[108], 64, "#0001 [%04d] OK", pollReplyCounter % 10000);  // NodeReport
    r[173] = 1;                        // NumPorts (pro Reply ein Port)
    r[174] = 0x80;                     // PortType: Ausgang, DMX512
    r[182] = receiving ? 0x80 : 0x00;  // GoodOutput: Daten werden ausgegeben
    r[190] = portAddress & 0x0F;       // SwOut: Universe
    r[200] = 0x00;                     // Style: StNode
    memcpy(&r[201], mac, 6);
    for (int k = 0; k < 4; k++) r[207 + k] = ip[k];  // BindIp
    r[211] = i + 1;                                  // BindIndex
    r[212] = apMode ? 0x09 : 0x0F;  // Status2: Web-Konfig, (DHCP), 15-Bit Port-Address

    artnetUdp.beginPacket(destination, ARTNET_PORT);
    artnetUdp.write(r, sizeof(r));
    artnetUdp.endPacket();
  }
}

// Wertet ein ArtDMX-Paket aus (Header und OpCode sind schon geprüft)
void handleArtDmx(const uint8_t* p, int size) {
  if (size < 18) return;
  uint16_t portAddress = p[14] | ((p[15] & 0x7F) << 8);
  int universeIndex = (int)portAddress - (int)startPortAddress();
  if (universeIndex < 0 || universeIndex >= universeCount()) return;  // nicht für diese Box

  int length = (p[16] << 8) | p[17];  // Big Endian
  if (length > size - 18) length = size - 18;
  ledsWriteUniverse(universeIndex, p + 18, length);  // in leds.h

  lastDmxMillis = millis();
  lastSenderIP = artnetUdp.remoteIP();
  packetCounter++;

  if (receivedUniverses == 0) frameStartMillis = millis();
  receivedUniverses |= (1UL << universeIndex);
  if (receivedUniverses == (1UL << universeCount()) - 1) showFrame();  // Bild komplett
}

// aufgerufen in mc.ino -> loop()
void handleArtnet() {
  // Alle wartenden Pakete lesen (höchstens 20 pro Durchgang, damit der Rest nicht blockiert)
  for (int n = 0; n < 20; n++) {
    int size = artnetUdp.parsePacket();
    if (size <= 0) break;
    if (size > (int)sizeof(artnetBuffer) || size < 10) {
      artnetUdp.clear();  // zu grosses oder zu kleines Paket verwerfen
      continue;
    }
    artnetUdp.read(artnetBuffer, size);

    if (memcmp(artnetBuffer, "Art-Net", 8) != 0) continue;  // vergleicht auch das Nullbyte
    uint16_t opcode = artnetBuffer[8] | (artnetBuffer[9] << 8);  // Little Endian

    if (opcode == OP_DMX) handleArtDmx(artnetBuffer, size);
    else if (opcode == OP_SYNC) showFrame();
    else if (opcode == OP_POLL) sendArtPollReply(artnetUdp.remoteIP());
  }

  // Unvollständiges Bild (z. B. Sender schickt nur ein Universe) nach Timeout anzeigen
  if (receivedUniverses != 0 && millis() - frameStartMillis > FRAME_TIMEOUT_MS) showFrame();

  // Pakete pro Sekunde für das Display
  if (millis() - lastStatsMillis >= 1000) {
    packetsPerSecond = packetCounter;
    packetCounter = 0;
    lastStatsMillis = millis();
  }
}

#endif
