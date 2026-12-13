# Art-Net Box

## About

Die **Art-Net Box** macht aus einem ESP32-C6 eine **Art-Net-Node**. Sie empfängt Art-Net-Signale per WLAN, z. B. von **TouchDesigner** (DMX Out CHOP / DMX Out POP), einer Lichtsteuer-App auf dem Smartphone oder einem Lichtpult, und gibt sie als Pixel aus:

- auf dem eingebauten **LED-Ring** (12 × WS2812B) und
- parallel dazu auf einem **LED-Strip**, der optional an die Schraubklemmen angeschlossen werden kann (WS2812B, WS2813 oder WS2815).

Die Box verhält sich wie eine gewöhnliche Art-Net-Node: Auf eine Suchanfrage (ArtPoll) meldet sie sich mit Namen, IP-Adresse und Universe (ArtPollReply), sodass Art-Net-Software sie automatisch findet. Ein OLED-Display zeigt Netzwerk, Art-Net-Einstellungen und Live-Daten an. Eingestellt wird die Box mit Smartphone oder Laptop über eine Konfigurationsseite (Captive Portal).

Die Art-Net Box entstand im Minor Creative Technology an der Fachhochschule Graubünden (FHGR). Technisch baut sie auf der [Sensorbox](https://github.com/Interaktive-Medien/sensorbox) auf.

---

## Inhaltsverzeichnis

> [!TIP]
> **Du möchtest die Box einfach nur benutzen?**
> Dann reicht dir **Teil 1**. Der Entwickler-Teil weiter unten ist eingeklappt und für die Nutzung nicht nötig.

| Teil 1 – Für Anwender:innen _(Usage / Getting started)_                                                                                                                                                                                                                                                                                                                                                     | Teil 2 – Für Entwickler:innen _(Nachbau & Technik)_                                                                                                                             |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| 1. [Anschlüsse & Stromversorgung](#anschlüsse--stromversorgung)<br>2. [Box mit dem WLAN verbinden](#box-mit-dem-wlan-verbinden)<br>3. [Art-Net einstellen](#art-net-einstellen)<br>4. [Display bedienen](#display-bedienen)<br>5. [Art-Net senden aus TouchDesigner](#art-net-senden-aus-touchdesigner)<br>6. [Kanalbelegung (Pixelmapping)](#kanalbelegung-pixelmapping)<br>7. [Fehlersuche](#fehlersuche) | 👉 [**Zum Entwickler-Teil springen**](#teil-2-für-entwicklerinnen-nachbau--technik)<br>_(Hardware, Steckplan, Pinbelegung, Arduino-Code, LittleFS, **Art-Net verstehen am Code**, Gehäuse)_ |

---

# Teil 1: Für Anwender:innen (Usage / Getting started)

## Anschlüsse & Stromversorgung

| Anschluss               | Funktion                                                                                 |
| ----------------------- | ---------------------------------------------------------------------------------------- |
| **USB-C**               | Stromversorgung von ESP32 und LED-Ring (5 V) und Programmierung                          |
| **Schraubklemme 1 / 2** | Externes Netzteil **+ / −** (alternativ: DC-Hohlbuchse)                                  |
| **Schraubklemme 3**     | LED-Strip **+** (5 V bzw. 12 V, kommt direkt vom externen Netzteil)                      |
| **Schraubklemme 4**     | LED-Strip **GND**                                                                        |
| **Schraubklemme 5**     | LED-Strip **Data In**                                                                    |
| **Taster „Hotspot“**    | Startet das eigene WLAN der Box für die Konfiguration. Nochmals drücken: zurück ins WLAN |
| **Taster „Display“**    | Schaltet zwischen den Seiten auf dem Display um                                          |
| **Taster „Reset“**      | Startet die Box neu                                                                      |

> [!IMPORTANT]
> **Der LED-Strip braucht immer ein externes Netzteil.** Klemme 3 ist nur mit dem Netzteil verbunden, nicht mit USB. So kann man auch WS2815-Strips mit **12 V** anschliessen, ohne den ESP32 zu gefährden.
>
> - **WS2812B / WS2813** → **5-V-Netzteil**
> - **WS2815** → **12-V-Netzteil**
>
> Die Spannung des Netzteils muss zum Strip passen. 12 V an einem 5-V-Strip zerstört ihn sofort. Pro LED bei voller Helligkeit (weiss) mit ca. **60 mA** rechnen (WS2812B).

Der Strip bekommt dieselben Daten wie der Ring: Die ersten 12 LEDs des Strips leuchten gleich wie der Ring, die weiteren LEDs zeigen die weiteren Pixel. Wie viele Pixel ausgegeben werden, stellst du auf der Konfigurationsseite ein.

## Box mit dem WLAN verbinden

1. **Hotspot aktivieren:** Drücke den Taster **„Hotspot“** (oder starte die Box an einem Ort ohne bekanntes WLAN). Die Box öffnet ein eigenes, offenes WLAN namens **`artnetbox<ID>`**, z. B. `artnetbox1`. Status-LED und LED-Ring leuchten **rot**.
2. **Verbinden & Konfigurationsseite öffnen:** Verbinde Smartphone oder Laptop mit diesem WLAN. Die Konfigurationsseite öffnet sich automatisch (Captive Portal), sonst im Browser `http://192.168.4.1` aufrufen.
3. **WLAN-Daten eingeben:**
   - **Heimnetz:** SSID und Passwort.
   - **Schulnetz (WPA2-Enterprise / eduroam):** Netzwerkname, Benutzername (z. B. `me@fhgr.ch`) und Passwort.
4. **Speichern:** Die Box startet neu und verbindet sich. Status-LED und LED-Ring wechseln auf **grün**, das Display zeigt die **IP-Adresse**.

> [!TIP]
> **Ohne Router:** Auch im Hotspot-Modus empfängt die Box Art-Net. Verbinde den Laptop mit `artnetbox1` und schicke Art-Net an **`192.168.4.1`**. Praktisch für unterwegs oder wenn das Schul-WLAN Art-Net blockiert.

## Art-Net einstellen

Die Konfigurationsseite ist im Hotspot erreichbar **und im normalen WLAN** unter `http://<IP der Box>` (IP steht auf dem Display). Im Reiter **„Art-Net“** stellst du ein:

| Einstellung          | Standard | Bedeutung                                                                |
| -------------------- | -------- | ------------------------------------------------------------------------ |
| **Net**              | `0`      | Art-Net Net (0–127)                                                      |
| **Subnet**           | `0`      | Art-Net Subnet (0–15)                                                    |
| **Universe**         | `0`      | Erstes Universe der Box (0–15)                                           |
| **DMX-Startadresse** | `1`      | Ab diesem Kanal beginnt Pixel 1                                          |
| **Anzahl Pixel**     | `12`     | Nur Ring: 12. Mit Strip: Anzahl LEDs des Strips (max. 680)               |
| **Max. Helligkeit**  | `150`    | Begrenzt die Helligkeit (0–255). Schont USB-Anschluss und Netzteil       |
| **Farbreihenfolge**  | `GRB`    | GRB für WS2812B, WS2813, WS2815. Falls Rot und Grün vertauscht sind: RGB |
| **Box-ID**           | `1`      | Nummer der Box, bestimmt den Namen `artnetbox<ID>`                       |

Unter dem Formular siehst du, welche Universes und Kanäle belegt werden. Nach dem Speichern startet die Box neu. Alle Werte bleiben auch ohne Strom gespeichert.

## Display bedienen

Mit dem Taster **„Display“** wechselst du zwischen fünf Seiten:

| Seite          | Inhalt                                                                                                                  |
| -------------- | ----------------------------------------------------------------------------------------------------------------------- |
| **1 Netzwerk** | WLAN verbunden / getrennt, Netzwerkname, **IP-Adresse**, Name der Box. Im Hotspot-Modus: WLAN-Name und IP `192.168.4.1`. Unten: **„Receiving Art-Net data...“** oder, wenn seit 5 s nichts mehr ankam, **„Waiting for Art-Net data...“** |
| **2 Art-Net**  | Net / Subnet / Universe, belegte Universes, Startadresse, Pixelanzahl, Farbreihenfolge, Helligkeit                      |
| **3 Live**     | Empfangene Art-Net-Pakete pro Sekunde, Zeit seit dem letzten Paket, IP des Senders, aktuelle Farbe von Pixel 1          |
| **4 Pixel 2–7** | Empfangene Farbwerte R G B (0–255) von Pixel 2 bis 7 |
| **5 Pixel 8–12** | Empfangene Farbwerte R G B (0–255) von Pixel 8 bis 12 |

Die **Status-LED** auf dem ESP32 und der **LED-Ring** zeigen den WLAN-Status:

* **Rot:** nicht mit dem WLAN verbunden (direkt nach dem Einschalten, während der Verbindung, im Hotspot-Modus)
* **Grün:** mit dem WLAN verbunden

Sobald die ersten Art-Net-Daten ankommen, zeigt der Ring nur noch die empfangenen Pixel. Die Status-LED auf dem ESP32 zeigt den WLAN-Status weiterhin an.

## Art-Net senden aus TouchDesigner

1. Laptop und Box im **selben WLAN** (oder Laptop im Hotspot der Box).
2. Einen **DMX Out CHOP** anlegen und einstellen:
   - **Interface:** `Art-Net`
   - **Net / Subnet / Universe:** wie auf Display-Seite 2 (Standard `0 / 0 / 0`)
   - **Network Address:** IP der Box (Display-Seite 1). Alternativ die Broadcast-Adresse des Netzes, z. B. `192.168.1.255`
   - **Rate:** z. B. `40` (Bilder pro Sekunde)
3. Als Eingang ein CHOP mit den Kanalwerten **0–255** in der Reihenfolge `R1 G1 B1 R2 G2 B2 …` (für den Ring 36 Werte). Werte von 0–1 vorher mit einem Math CHOP auf 0–255 skalieren.
4. Auf Display-Seite 3 (**Live**) siehst du, ob Pakete ankommen.

Mit den **DMX POPs** (DMX Fixture POP + DMX Out POP) lässt sich die Box ebenfalls ansteuern. Das Pixelmapping (Pixel → Universe / Kanal) übernehmen dann die POPs.

Andere Art-Net-Software (z. B. Resolume, QLC+, Lichtpult-Apps) funktioniert genauso. Viele finden die Box über **Art-Net Poll** automatisch. Sie meldet sich als `artnetbox1`.

## Kanalbelegung (Pixelmapping)

Jedes Pixel belegt **3 Kanäle (R, G, B)**. Ein Universe hat 512 Kanäle, also passen **170 Pixel** in ein Universe.

| Pixel                     | Kanäle (Startadresse 1) |
| ------------------------- | ----------------------- |
| 1                         | 1 (R), 2 (G), 3 (B)     |
| 2                         | 4, 5, 6                 |
| …                         | …                       |
| 12 (letzte LED des Rings) | 34, 35, 36              |
| 170                       | 508, 509, 510           |

Mehr als 170 Pixel werden automatisch auf die **folgenden Universes** verteilt (Pixel 171–340 im nächsten Universe, ab Kanal 1, usw.). Maximal sind 4 Universes bzw. 680 Pixel möglich.

**Kommen keine Daten mehr an, zeigen die LEDs das zuletzt empfangene Bild** (wie bei üblichen Art-Net-Nodes). Zum Ausschalten schwarz senden.

## Fehlersuche

| Problem                                 | Lösung                                                                                                                                                             |
| --------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| LED bleibt rot                          | WLAN-Daten prüfen: Taster „Hotspot“, neu eingeben. Bei eduroam den Benutzernamen mit `@fhgr.ch` angeben                                                            |
| Display-Seite „Live“ zeigt keine Pakete | IP / Universe in TouchDesigner prüfen. Firewall am Laptop prüfen. Manche Schulnetze blockieren Geräte untereinander (Client Isolation) → Hotspot der Box verwenden |
| Pakete kommen an, LEDs bleiben dunkel   | Startadresse und Pixelanzahl prüfen. Helligkeit nicht auf 0                                                                                                        |
| Farben vertauscht                       | Farbreihenfolge auf der Konfigurationsseite umstellen                                                                                                              |
| Strip leuchtet nicht                    | Externes Netzteil angeschlossen? GND des Strips an Klemme 4?                                                                                                       |
| Strip flackert / falsche Farben am Ende | Netzteil zu schwach oder Strip zu lang ohne zusätzliche Einspeisung. Helligkeit reduzieren                                                                         |

---

<br>

> [!IMPORTANT]
> ** Ende des Anwender-Teils. Ab hier nur für Entwickler:innen & Nachbau.**

<br>

---

# Teil 2: Für Entwickler:innen (Nachbau & Technik)

<details>
<summary><strong>📂 Technische Dokumentation & Nachbau-Anleitung aufklappen (Hardware, Pinbelegung, ESP32-Code, LittleFS, Art-Net)</strong></summary>

<br>

## Setup

### Was benötige ich?

- **Microcontroller:** Waveshare **ESP32-C6-N8** (wie Sensorbox) + USB-C-Datenkabel
- **Arduino IDE** 2.x mit **ESP32 Arduino Core 3.3.x** (Boardverwalter)
- **LittleFS-Plugin:** [arduino-littlefs-upload](https://github.com/earlephilhower/arduino-littlefs-upload) zum Hochladen der Konfigurationsseite
- **Elektronik:** LED-Ring 12 × WS2812B, SSD1306-OLED (128 × 64, I2C), 3 Taster, 2 × 330-Ω-Widerstand (Datenleitung Ring / Strip), Elko ca. 1000 µF / 10 V über 5 V/GND, 5-polige Schraubklemme, DC-Hohlbuchse

### Arduino-Libraries

| Library                                                 | Zweck                     |
| ------------------------------------------------------- | ------------------------- |
| `Adafruit NeoPixel`                                     | WS2812B / WS2813 / WS2815 |
| `Adafruit SSD1306` (+ `Adafruit GFX`, `Adafruit BusIO`) | OLED-Display              |

`WiFi`, `WiFiUdp`, `WebServer`, `DNSServer`, `Preferences`, `Wire`, `FS`, `LittleFS` und `esp_eap_client.h` sind im ESP32-Core enthalten.

### Board-Einstellungen

- **Board:** `ESP32C6 Dev Module`
- **USB CDC On Boot:** `Enabled` (sonst bleibt der Serial Monitor am USB-Anschluss stumm)
- **Partition Scheme:** Standard (`Default 4MB with spiffs`) reicht (Sketch ca. 94 %). Falls der Sketch zu gross wird: `Huge APP (3MB No OTA/1MB SPIFFS)`. Danach LittleFS erneut hochladen.

---

## Steckplan & Pinbelegung

![Steckplan](mc/Steckplan.png)

Die bearbeitbare Fritzing-Datei liegt unter [mc/Steckplan.fzz](mc/Steckplan.fzz).

| ESP32-C6 Pin             | Bauteil / Funktion                                                   | Modus            | Hinweise                                                                 |
| ------------------------ | -------------------------------------------------------------------- | ---------------- | ------------------------------------------------------------------------ |
| **GPIO 2**               | Data In LED-Ring **und** Schraubklemme 5 (Strip)                     | NeoPixel (RMT)   | Je ein eigener 330-Ω-Widerstand pro Ausgang                              |
| **GPIO 6**               | OLED **SDA**                                                         | I2C              |                                                                          |
| **GPIO 7**               | OLED **SCL**                                                         | I2C              | 400 kHz                                                                  |
| **GPIO 10**              | Taster **Display**                                                   | `INPUT_PULLDOWN` | Taster gegen **3.3 V**                                                   |
| **GPIO 20**              | Taster **Hotspot**                                                   | `INPUT_PULLDOWN` | Taster gegen **3.3 V**                                                   |
| **RST**                  | Taster **Reset**                                                     | –                | Taster gegen **GND**                                                     |
| **3V3**                  | OLED VDD, Taster Display + Hotspot                                   | –                | **Nie 5 V an GPIOs!**                                                    |
| **5V**                   | LED-Ring 5V                                                          | –                | kommt vom USB                                                            |
| **GND**                  | Ring, OLED, Schraubklemme 4 (gemeinsame Masse mit externem Netzteil) | –                |                                                                          |
| **BUILTIN_LED** (GPIO 8) | Onboard-RGB-LED                                                      | `rgbLedWrite()`  | Grün = WLAN verbunden, Rot = nicht verbunden / Hotspot |

**Schraubklemmen (von links):**

| Klemme | Verbindung                                                      |
| ------ | --------------------------------------------------------------- |
| 1      | Netzteil + (parallel zur DC-Buchse) → Brücke zu Klemme 3        |
| 2      | Netzteil − (parallel zur DC-Buchse) → Brücke zu Klemme 4        |
| 3      | Strip + (**nur** vom Netzteil, nicht mit 5 V des ESP verbunden) |
| 4      | Strip GND = GND des ESP32                                       |
| 5      | Strip Data In (GPIO 2 über 330 Ω)                               |

> [!NOTE]
> Der ESP32 gibt 3.3-V-Datensignale aus. Die meisten WS2812B / WS2815 kommen damit zurecht. Bei langen Zuleitungen oder Flackern hilft ein Pegelwandler (z. B. 74AHCT125) zwischen GPIO 2 und Klemme 5.

> [!NOTE]
> **Onboard-LED:** Beim Waveshare ESP32-C6 (wie in der Sensorbox) sind Rot und Grün der Onboard-LED vertauscht. Das gleicht `STATUS_LED_SWAP_RG` in [mc/wlan.h](mc/wlan.h) aus.

---

## Microcontroller-Software (`mc/`)

Die Hauptdatei ist [mc/mc.ino](mc/mc.ino). Die Programmteile sind in `.h`-Dateien ausgelagert. Die Arduino IDE zeigt sie als eigene Tabs.

```text
mc/
├── mc.ino        # Zentrale: Pins, setup(), loop(), Auslieferung der LittleFS-Dateien
├── settings.h    # Einstellungen aus Preferences laden, Universe-/Kanal-Mapping berechnen
├── leds.h        # LED-Ring + Strip (Adafruit NeoPixel), DMX-Werte -> Pixel
├── artnet.h      # Art-Net: ArtDMX, ArtSync empfangen, ArtPollReply senden
├── display.h     # SSD1306: 5 Seiten (Netzwerk, Art-Net, Live, Pixel 2-7, Pixel 8-12) + Display-Taster
├── wlan.h        # WLAN (Heimnetz & eduroam), Reconnect, Captive Portal, Webserver, Status-LED
├── data/         # Konfigurationsseite (Upload via LittleFS)
│   ├── index.html
│   ├── css/style.css
│   └── js/script.js
├── Steckplan.fzz / Steckplan.png
```

### Zusammenspiel

- **`mc.ino`** bindet alle Header ein und ruft in `setup()` nacheinander `loadSettings()`, `setupDisplay()`, `setupLeds()`, `setupWLAN()` und `setupArtnet()` auf. Im `loop()` laufen `handleArtnet()`, `maintainWiFiConnection()`, `checkDisplayButton()` und `updateDisplay()`. Keine dieser Funktionen blockiert, damit Art-Net-Pakete ohne Verzögerung verarbeitet werden.
- **`settings.h`** hält alle Einstellungen im Struct `settings` und berechnet, wie viele Pixel ins erste Universe passen (`pixelsInFirstUniverse()`) und wie viele Universes nötig sind (`universeCount()`).
- **`artnet.h`** liest alle wartenden UDP-Pakete. Pro ArtDMX-Paket wird geprüft, ob das Universe zur Box gehört, dann schreibt `ledsWriteUniverse()` (in `leds.h`) die Werte in die Pixel. Angezeigt wird, sobald alle Universes eines Bildes da sind, bei einem ArtSync oder spätestens nach 40 ms.
- **`wlan.h`** verbindet mit dem WLAN, startet bei Bedarf das Captive Portal und stellt die Konfigurationsseite bereit: `/` (index.html), `/config` (aktuelle Einstellungen als JSON) und `/save` (Formular speichern + Neustart).
- **`display.h`** zeichnet die aktuelle Seite einmal pro Sekunde neu.

### Persistente Werte (Preferences)

| Namespace   | Keys                                                                                                  |
| ----------- | ----------------------------------------------------------------------------------------------------- |
| `artnetbox` | `boxid`, `net`, `subnet`, `universe`, `startaddr`, `pixels`, `brightness`, `colororder`               |
| `wifi`      | `mode` (`home` / `school`), `ssid_privat`, `pass_privat`, `ssid_schule`, `user_schule`, `pass_schule` |

Alle Werte lassen sich über die Konfigurationsseite ändern. Ein separater Sketch zum Setzen der Box-ID ist nicht nötig.

---

## Captive Portal – Website mit LittleFS hochladen

1. Plugin **[arduino-littlefs-upload](https://github.com/earlephilhower/arduino-littlefs-upload)** installieren.
2. [mc/mc.ino](mc/mc.ino) in der Arduino IDE öffnen. **Serial Monitor schliessen.**
3. **CMD + SHIFT + P** (Windows: `Ctrl + Shift + P`) → **„Upload LittleFS to Pico/ESP8266/ESP32“**.
4. Der Inhalt von [mc/data/](mc/data) wird auf den ESP32 übertragen.

## Erstinbetriebnahme

1. Libraries und ESP32-Core installieren, Board-Einstellungen wie oben.
2. [mc/data/](mc/data) per LittleFS hochladen.
3. [mc/mc.ino](mc/mc.ino) kompilieren und hochladen.
4. Beim Start leuchten Status-LED und LED-Ring **rot**, nach erfolgreicher WLAN-Verbindung **grün**. Das ist gleichzeitig der Verkabelungstest für den Ring.
5. Ohne gespeichertes WLAN startet der Hotspot `artnetbox1`. Verbinden, im Reiter **Art-Net** die Box-ID setzen (falls mehrere Boxen), dann WLAN eintragen.
6. Mit TouchDesigner testen (siehe Teil 1).

---

## Art-Net verstehen – am Code der Box erklärt

Art-Net wird vollständig in **[mc/artnet.h](mc/artnet.h)** behandelt. Wie die Werte auf die Pixel kommen, steht in `ledsWriteUniverse()` in [mc/leds.h](mc/leds.h), die Universe-Berechnung in [mc/settings.h](mc/settings.h).

### Was ist Art-Net?

**DMX** ist der klassische Standard der Lichttechnik: Ein Kabel überträgt ein **Universe** mit **512 Kanälen**, jeder Kanal ist ein Wert von **0–255** (z. B. Helligkeit eines Dimmers oder der Rotanteil einer LED). Für die Pixel der Box gilt: **3 Kanäle = 1 Pixel (R, G, B)**.

**Art-Net** packt diese DMX-Daten in **UDP-Pakete** und schickt sie übers Netzwerk (LAN oder WLAN) statt über ein DMX-Kabel. Statt einem Kabel pro Universe gibt es eine **Adresse pro Universe**, die sogenannte **Port-Address**. Eine Art-Net-Node wie diese Box empfängt die Pakete und gibt sie aus, hier direkt auf WS2812-Pixel.

```mermaid
flowchart LR
    A["TouchDesigner<br/>DMX Out CHOP"] -- "UDP, Port 6454<br/>ArtDMX-Pakete" --> B["WLAN"]
    B --> C["ESP32-C6<br/>artnet.h"]
    C -- "ledsWriteUniverse()" --> D["LED-Ring<br/>+ LED-Strip"]
    A -. "ArtPoll: wer ist da?" .-> C
    C -. "ArtPollReply: artnetbox1" .-> A
```

### Schritt 1: Pakete empfangen (`setupArtnet()`, `handleArtnet()`)

Art-Net nutzt immer den UDP-Port **6454**. Beim Start öffnet die Box diesen Port:

```cpp
#define ARTNET_PORT 6454

void setupArtnet() {
  artnetUdp.stop();
  artnetUdp.begin(ARTNET_PORT);   // ab jetzt landen alle UDP-Pakete an Port 6454 bei uns
}
```

In jedem `loop()`-Durchlauf holt `handleArtnet()` alle wartenden Pakete ab. Ein TouchDesigner-Projekt mit 40 fps schickt 40 Pakete pro Sekunde und Universe. Deshalb darf der `loop()` nirgends blockieren (kein `delay()`).

```cpp
for (int n = 0; n < 20; n++) {
  int size = artnetUdp.parsePacket();     // Grösse des nächsten Pakets, 0 = keins da
  if (size <= 0) break;
  ...
  artnetUdp.read(artnetBuffer, size);     // Paket in den Puffer kopieren
```

### Schritt 2: Ist das überhaupt Art-Net? (Header + OpCode)

Jedes Art-Net-Paket beginnt mit denselben 8 Bytes: dem Text `Art-Net` plus einem **Nullbyte**. Danach folgt der **OpCode**, der sagt, *welche Art* von Paket es ist:

```cpp
if (memcmp(artnetBuffer, "Art-Net", 8) != 0) continue;       // 8 Bytes inkl. \0 vergleichen
uint16_t opcode = artnetBuffer[8] | (artnetBuffer[9] << 8);  // Little Endian!

if (opcode == OP_DMX) handleArtDmx(artnetBuffer, size);              // 0x5000: Lichtwerte
else if (opcode == OP_SYNC) showFrame();                            // 0x5200: jetzt anzeigen
else if (opcode == OP_POLL) sendArtPollReply(artnetUdp.remoteIP()); // 0x2000: wer ist da?
```

> [!NOTE]
> **Little Endian vs. Big Endian:** Der OpCode `0x5000` steht als `00 50` im Paket, also das *niedrige* Byte zuerst (Little Endian). Die Kanalanzahl weiter hinten steht dagegen *hohes* Byte zuerst (Big Endian). Das ist eine Eigenheit von Art-Net. Deshalb wird im Code einmal `[8] | [9] << 8` und einmal `[16] << 8 | [17]` gerechnet.

Alle anderen OpCodes (z. B. ArtAddress, ArtTodRequest für RDM) ignoriert die Box einfach. Das ist erlaubt: Eine Node muss nur verstehen, was sie braucht.

### Schritt 3: Ein ArtDMX-Paket Byte für Byte

So sieht ein echtes Paket aus, wenn TouchDesigner an **Universe 0** sendet: Pixel 1 rot, Pixel 2 grün, der Rest schwarz (36 Kanäle für den Ring):

| Byte | Wert (hex) | Bedeutung | im Code |
|---|---|---|---|
| 0–7 | `41 72 74 2D 4E 65 74 00` | `"Art-Net\0"` | `memcmp(…, "Art-Net", 8)` |
| 8–9 | `00 50` | OpCode `0x5000` = ArtDMX (Little Endian) | `opcode == OP_DMX` |
| 10–11 | `00 0E` | Protokollversion 14 | nicht ausgewertet |
| 12 | `2A` | Sequence (Zähler 1–255, für Reihenfolge) | nicht ausgewertet |
| 13 | `00` | Physical (Eingang am Sender) | nicht ausgewertet |
| 14 | `00` | **SubUni** = Subnet × 16 + Universe | `packet[14]` |
| 15 | `00` | **Net** | `packet[15]` |
| 16–17 | `00 24` | **Anzahl Kanäle** = 36 (Big Endian) | `(packet[16] << 8) \| packet[17]` |
| 18–20 | `FF 00 00` | Kanal 1–3 → **Pixel 1 = Rot** | `packet + 18` |
| 21–23 | `00 FF 00` | Kanal 4–6 → **Pixel 2 = Grün** | |
| 24–53 | `00 …` | Kanal 7–36 → Pixel 3–12 schwarz | |

`packet` ist dabei das empfangene Paket als Byte-Array, `packet[14]` also Byte 14 aus der Tabelle. `handleArtDmx()` liest daraus genau drei Dinge: **Adresse**, **Anzahl Kanäle** und **Werte**:

```cpp
void handleArtDmx(const uint8_t* packet, int size) {
  uint16_t portAddress = packet[14] | ((packet[15] & 0x7F) << 8);     // an welches Universe?
  int universeIndex = (int)portAddress - (int)startPortAddress();
  if (universeIndex < 0 || universeIndex >= universeCount()) return;  // nicht für mich

  int length = (packet[16] << 8) | packet[17];             // wie viele Kanäle?
  if (length > size - 18) length = size - 18;              // Schutz vor kaputten Paketen
  ledsWriteUniverse(universeIndex, packet + 18, length);   // Werte ab Byte 18 -> Pixel
  ...
}
```

> [!TIP]
> Viele Sender (auch TouchDesigner) schicken immer alle **512 Kanäle**, selbst wenn nur 36 benutzt werden. Das ist kein Problem: `ledsWriteUniverse()` nimmt nur so viele Werte, wie Pixel eingestellt sind.

### Schritt 4: Net, Subnet, Universe = Port-Address

Art-Net adressiert bis zu 32 768 Universes mit einer **15-Bit-Zahl**, aufgeteilt in drei Teile:

```text
 Net (7 Bit)    Subnet (4 Bit)   Universe (4 Bit)
 0 … 127        0 … 15           0 … 15

 Port-Address = Net × 256 + Subnet × 16 + Universe
```

| Einstellung in TouchDesigner | Byte 15 (Net) | Byte 14 (SubUni) | Port-Address |
|---|---|---|---|
| Net 0, Subnet 0, Universe 0 | `00` | `00` | 0 |
| Net 0, Subnet 0, Universe 1 | `00` | `01` | 1 |
| Net 0, Subnet 1, Universe 0 | `00` | `10` | 16 |
| Net 1, Subnet 2, Universe 3 | `01` | `23` | 291 |

In [mc/settings.h](mc/settings.h) rechnet die Box ihre eigene Adresse aus den Einstellungen der Konfigurationsseite genauso aus:

```cpp
uint16_t startPortAddress() {
  return (settings.net << 8) | (settings.subnet << 4) | settings.universe;
}
```

Kommt ein Paket an, vergleicht `handleArtDmx()` dessen Port-Address mit der eigenen. **Stimmen Net, Subnet oder Universe in TouchDesigner und Box nicht überein, ignoriert die Box das Paket.** Das ist der häufigste Grund, warum „nichts leuchtet“. Auf Display-Seite 2 siehst du, auf welche Adresse die Box hört.

### Schritt 5: Kanäle → Pixel (`ledsWriteUniverse()` in leds.h)

Jetzt werden aus den Kanalwerten Farben. Pixel 1 beginnt bei der **DMX-Startadresse**, jedes Pixel belegt 3 Kanäle:

```cpp
channel = settings.startAddress - 1;       // Startadresse 1 -> Index 0 im Array
for (int i = 0; i < pixelCount; i++) {
  strip.setPixelColor(pixel, dmx[channel], dmx[channel + 1], dmx[channel + 2]);  // R, G, B
  channel += 3;
}
```

Beispiel mit **Startadresse 10**: Pixel 1 = Kanal 10/11/12, Pixel 2 = Kanal 13/14/15 usw. So können sich mehrere Geräte ein Universe teilen, z. B. eine Box ab Kanal 1, eine zweite ab Kanal 37.

**Mehr als 170 Pixel:** Ein Universe hat 512 Kanäle, also passen 512 / 3 = **170 Pixel** hinein (2 Kanäle bleiben übrig). Pixel 171 und folgende liegen im **nächsten Universe** ab Kanal 1. `universeIndex` sagt, um welches Universe der Box es sich handelt (0 = erstes, 1 = zweites …).

### Schritt 6: Wann wird angezeigt? (`showFrame()`, ArtSync)

`setPixelColor()` ändert nur den Speicher. Sichtbar wird das Bild erst mit `strip.show()`. Bei einem Universe ist das einfach: Paket da → anzeigen. Bei mehreren Universes soll das Bild **gleichzeitig** wechseln, sonst sieht man einen „Riss“ zwischen Ring-Anfang und Strip-Ende. Die Box merkt sich deshalb in einer Bitmaske, welche Universes schon da sind:

```cpp
receivedUniverses |= (1UL << universeIndex);                          // z. B. 0b01, dann 0b11
if (receivedUniverses == (1UL << universeCount()) - 1) showFrame();   // alle da -> anzeigen
```

Zusätzlich gibt es zwei Notausgänge: Schickt der Sender ein **ArtSync**-Paket (`0x5200`), wird sofort angezeigt. Fehlt ein Universe, wird nach **40 ms** trotzdem angezeigt (`FRAME_TIMEOUT_MS`).

### Schritt 7: Gefunden werden (ArtPoll / ArtPollReply)

Damit Art-Net-Software die Box **automatisch** findet, schickt der Sender eine Rundfrage an alle: **ArtPoll** (`0x2000`, „Wer ist da?“). Jede Node antwortet mit einem **ArtPollReply** (`0x2100`), einem 239 Byte langen Steckbrief. `sendArtPollReply()` füllt ihn Byte für Byte:

```cpp
uint8_t reply[239];                                         // die Antwort, 239 Bytes
memcpy(reply, "Art-Net", 8);                                // Header wie immer
reply[8] = OP_POLL_REPLY & 0xFF;                            // OpCode 0x2100, Little Endian
reply[9] = OP_POLL_REPLY >> 8;
for (int k = 0; k < 4; k++) reply[10 + k] = ip[k];          // meine IP-Adresse
reply[18] = (portAddress >> 8) & 0x7F;                      // mein Net
reply[19] = (portAddress >> 4) & 0x0F;                      // mein Subnet
snprintf((char*)&reply[26], 18, "%s", boxName().c_str());   // ShortName "artnetbox1"
reply[174] = 0x80;                                          // ich habe einen DMX-Ausgang
reply[190] = portAddress & 0x0F;                            // mein Universe
...
artnetUdp.beginPacket(destination, ARTNET_PORT);            // zurück an den Fragenden
artnetUdp.write(reply, sizeof(reply));
artnetUdp.endPacket();
```

Belegt die Box mehrere Universes, schickt sie pro Universe einen eigenen Reply (`BindIndex` 1, 2, …). Als Hersteller-Code (ESTA) steht `0x7FF0` drin. Diesen Code reserviert Art-Net für Prototypen und Eigenbauten.

### Zusammengefasst: Weg eines Pakets durch den Code

```mermaid
flowchart TD
    A["loop() in mc.ino"] --> B["handleArtnet()<br/>parsePacket() / read()"]
    B --> C{"beginnt mit<br/>Art-Net\0 ?"}
    C -- nein --> B
    C -- ja --> D{"OpCode?"}
    D -- "0x5000 ArtDMX" --> E["handleArtDmx()<br/>Port-Address passt?"]
    E -- nein --> B
    E -- ja --> F["ledsWriteUniverse()<br/>Kanäle → Pixel"]
    F --> G{"alle Universes<br/>des Bildes da?"}
    G -- ja --> H["showFrame()<br/>strip.show()"]
    G -- nein, nach 40 ms --> H
    D -- "0x5200 ArtSync" --> H
    D -- "0x2000 ArtPoll" --> I["sendArtPollReply()"]
```

### Selbst ausprobieren

* **Serial Monitor + Display-Seite 3 (Live):** Zeigt Pakete pro Sekunde und den Absender. So siehst du sofort, ob überhaupt etwas ankommt.
* **Wireshark:** Mit dem Filter `artnet` (oder `udp.port == 6454`) zeigt Wireshark jedes Paket mit allen Feldern aus der Tabelle oben. So lässt sich gut vergleichen, was TouchDesigner wirklich schickt.
* **Universe absichtlich falsch einstellen:** In TouchDesigner Universe 1 statt 0 wählen. Display-Seite 3 zeigt dann zwar keine Pakete mehr für diese Box (sie werden in `handleArtDmx()` verworfen), Wireshark sieht sie aber weiterhin.


---

## Gehäuse

Für die Art-Net Box entsteht ein eigenes Gehäuse mit den drei Tastern, dem Display, dem LED-Ring und der 5-poligen Schraubklemme. Die CAD-Dateien werden in `mc/gehaeuse/` abgelegt.

---

## Known Bugs & Hinweise

- **WLAN beim Start nicht erreichbar:** Wie bei der Sensorbox startet die Box den Hotspot, wenn sie das gespeicherte WLAN beim Booten nicht findet. Ist das WLAN wieder da: Reset drücken. Geht die Verbindung **während** des Betriebs verloren, verbindet sich die Box alle 10 s selbst neu.
- **Hotspot ohne Passwort:** Das WLAN `artnetbox<ID>` ist offen (wie bei der Sensorbox). Jede Person in Reichweite kann die Einstellungen ändern, solange der Hotspot aktiv ist.
- **Client Isolation:** In manchen Netzen (z. B. eduroam) können sich Geräte untereinander nicht erreichen. Dann kommen keine Art-Net-Pakete an → Hotspot der Box verwenden.
- **Bildrate bei langen Strips:** WS2812 brauchen ca. 30 µs pro Pixel. Bei 680 Pixeln dauert eine Ausgabe ca. 20 ms, also höchstens ca. 45 Bilder pro Sekunde.
- **Display bremst kurz:** Das Neuzeichnen des Displays (einmal pro Sekunde) dauert einige Millisekunden. Pakete werden in dieser Zeit gepuffert, nicht verloren.

</details>
