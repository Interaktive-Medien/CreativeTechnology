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
| 1. [Anschlüsse & Stromversorgung](#anschlüsse--stromversorgung)<br>2. [Box mit dem WLAN verbinden](#box-mit-dem-wlan-verbinden)<br>3. [Art-Net einstellen](#art-net-einstellen)<br>4. [Display bedienen](#display-bedienen)<br>5. [Art-Net senden aus TouchDesigner](#art-net-senden-aus-touchdesigner)<br>6. [Kanalbelegung (Pixelmapping)](#kanalbelegung-pixelmapping)<br>7. [Fehlersuche](#fehlersuche) | 👉 [**Zum Entwickler-Teil springen**](#teil-2-für-entwicklerinnen-nachbau--technik)<br>_(Hardware, Steckplan, Pinbelegung, Arduino-Code, LittleFS, Art-Net-Protokoll, Gehäuse)_ |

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

## Art-Net-Protokoll

Art-Net überträgt DMX per UDP auf **Port 6454**. Jedes Paket beginnt mit `"Art-Net\0"` (8 Bytes), gefolgt vom **OpCode** (Little Endian).

| OpCode   | Name        | Reaktion der Box                                          |
| -------- | ----------- | --------------------------------------------------------- |
| `0x5000` | **ArtDMX**  | DMX-Werte ab Byte 18 auf die Pixel schreiben              |
| `0x5200` | **ArtSync** | Empfangene Universes sofort gleichzeitig anzeigen         |
| `0x2000` | **ArtPoll** | Mit **ArtPollReply** (`0x2100`) an den Absender antworten |

**ArtDMX:** Byte 14 = SubUni (Subnet × 16 + Universe), Byte 15 = Net, Byte 16–17 = Anzahl Kanäle (Big Endian), ab Byte 18 die Kanalwerte. Daraus ergibt sich die 15-Bit **Port-Address** = Net × 256 + Subnet × 16 + Universe.

**ArtPollReply:** 239 Bytes mit IP, MAC, ShortName (`artnetbox1`), LongName, Port-Address und Status. Belegt die Box mehrere Universes, schickt sie pro Universe einen Reply (`BindIndex` 1, 2, …). So zeigt Art-Net-Software jedes Universe als eigenen Port an. Als Hersteller-Code (ESTA) wird `0x7FF0` (Prototyp) verwendet.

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
