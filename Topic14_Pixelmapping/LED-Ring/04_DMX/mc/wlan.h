/**********************************************************************************************
 *  wlan.h
 *  WLAN-Verbindung + Captive Portal + Konfigurations-Webserver + Status-LED.
 *  - Verbindet sich mit dem gespeicherten WLAN (Heimnetz mit Passwort oder
 *    WPA2-Enterprise / eduroam mit Benutzername und Passwort).
 *  - Ohne bekanntes WLAN oder per Taster "Hotspot" (GPIO 20): offenes WLAN
 *    "artnetbox<ID>" mit Captive Portal (DNS leitet alle Anfragen auf die Box um).
 *    Erneuter Druck auf den Taster: Neustart -> zurück ins normale WLAN.
 *  - Die Konfigurationsseite (data/ in LittleFS) ist auch im normalen WLAN unter
 *    http://<IP der Box>/ erreichbar.
 *  - Status-LED + LED-Ring: Grün = mit WLAN verbunden, Rot = nicht verbunden / Hotspot.
 *    (Der Ring nur, bis die ersten Art-Net-Daten ankommen.)
 *  WLAN-Daten: Preferences, Namespace "wifi"; Box-Einstellungen: Namespace "artnetbox".
 **********************************************************************************************/

#ifndef WLAN_H
#define WLAN_H

#include "esp_eap_client.h"  // WPA2-Enterprise API
#include <DNSServer.h>
#include <WebServer.h>
#include <WiFi.h>

// Die Onboard-LED des Waveshare ESP32-C6 hat Rot und Grün vertauscht (wie in der Sensorbox).
// Bei einem Board mit korrekter Farbreihenfolge auf false setzen.
#define STATUS_LED_SWAP_RG true

#define RECONNECT_INTERVAL_MS 10000

WebServer server(80);
DNSServer dnsServer;

const byte DNS_PORT = 53;
bool apMode = false;
bool wlanConnected = false;

bool handleFileRead(String path);  // in mc.ino

// Onboard-LED in einer Farbe leuchten lassen (berücksichtigt vertauschtes Rot/Grün)
void writeStatusLed(uint8_t r, uint8_t g, uint8_t b) {
  if (STATUS_LED_SWAP_RG) rgbLedWrite(PIN_LED, g, r, b);
  else rgbLedWrite(PIN_LED, r, g, b);
}

// Status-LED und LED-Ring: true = Grün (WLAN verbunden), false = Rot (nicht verbunden / Hotspot).
// Der Ring zeigt den Status nur, bis die ersten Art-Net-Daten ankommen (siehe leds.h).
// aufgerufen in mc.ino -> setup() und in diesem File
void setStatusLed(bool ok) {
  writeStatusLed(ok ? 0 : 60, ok ? 60 : 0, 0);
  ledsShowStatus(ok);  // in leds.h
}

// ---------------------------------------------------------------------------
// Taster "Hotspot"
// ---------------------------------------------------------------------------

// aufgerufen in mc.ino -> setup()
void setupPortalButton() { pinMode(PIN_BUTTON_PORTAL, INPUT_PULLDOWN); }

// true, wenn der Taster gerade gedrückt wurde (steigende Flanke, entprellt)
bool checkPortalButton() {
  static int prevState = LOW;
  static unsigned long lastPress = 0;
  int state = digitalRead(PIN_BUTTON_PORTAL);
  bool pressed = (state == HIGH && prevState == LOW && millis() - lastPress > 300);
  if (pressed) lastPress = millis();
  prevState = state;
  return pressed;
}

// ---------------------------------------------------------------------------
// Webserver: Konfigurationsseite
// ---------------------------------------------------------------------------

void handleRoot() {
  if (!handleFileRead("/index.html")) {  // in mc.ino
    server.send(404, "text/plain", "Setup-Seite nicht in LittleFS gefunden (data/ hochladen).");
  }
}

// Liefert die aktuellen Einstellungen als JSON, damit script.js das Formular vorausfüllt
void handleConfig() {
  preferences.begin("wifi", true);
  String mode = preferences.getString("mode", "home");
  String ssid = preferences.getString(mode == "school" ? "ssid_schule" : "ssid_privat", "");
  preferences.end();
  ssid.replace("\"", "\\\"");  // Anführungszeichen im Namen für JSON maskieren

  String json = "{";
  json += "\"boxname\":\"" + boxName() + "\",";
  json += "\"boxid\":" + String(settings.boxid) + ",";
  json += "\"net\":" + String(settings.net) + ",";
  json += "\"subnet\":" + String(settings.subnet) + ",";
  json += "\"universe\":" + String(settings.universe) + ",";
  json += "\"startaddr\":" + String(settings.startAddress) + ",";
  json += "\"pixels\":" + String(settings.numPixels) + ",";
  json += "\"brightness\":" + String(settings.brightness) + ",";
  json += "\"colororder\":\"" + settings.colorOrder + "\",";
  json += "\"wifimode\":\"" + mode + "\",";
  json += "\"ssid\":\"" + ssid + "\"";
  json += "}";
  server.send(200, "application/json", json);
}

// Antwortseite nach dem Speichern, danach Neustart
void sendSavedPageAndRestart(String message) {
  String resp = "<!DOCTYPE html><html><head><meta charset='utf-8'>";
  resp += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
  resp += "<style>body{font-family:sans-serif;background:#1b1b2f;color:#fff;";
  resp += "display:flex;align-items:center;justify-content:center;height:100vh;text-align:center}</style>";
  resp += "</head><body><div><h2>Gespeichert!</h2><p>" + message + "</p>";
  resp += "<p>Die Art-Net Box startet neu...</p></div></body></html>";
  server.send(200, "text/html", resp);

  Serial.println("Einstellungen gespeichert. Neustart in 2s...");
  displayText("Gespeichert.\nNeustart...");  // in display.h
  delay(2000);
  ESP.restart();
}

// Liest ein Zahlenfeld aus dem Formular und speichert es begrenzt (leere Felder: unverändert)
void saveIntArg(const char* name, const char* key, int minVal, int maxVal) {
  if (server.hasArg(name) && server.arg(name).length() > 0) {
    preferences.putInt(key, constrain(server.arg(name).toInt(), minVal, maxVal));
  }
}

// Formular abgeschickt (POST /save), mode = "home", "school" oder "artnet"
void handleSave() {
  String mode = server.hasArg("mode") ? server.arg("mode") : "home";

  if (mode == "artnet") {
    preferences.begin(PREFS_NAMESPACE, false);
    saveIntArg("boxid", "boxid", 0, 999);
    saveIntArg("net", "net", 0, 127);
    saveIntArg("subnet", "subnet", 0, 15);
    saveIntArg("universe", "universe", 0, 15);
    saveIntArg("startaddr", "startaddr", 1, 510);
    saveIntArg("pixels", "pixels", 1, MAX_PIXELS);
    saveIntArg("brightness", "brightness", 0, 255);
    if (server.hasArg("colororder")) {
      preferences.putString("colororder", server.arg("colororder") == "RGB" ? "RGB" : "GRB");
    }
    preferences.end();
    sendSavedPageAndRestart("Art-Net Einstellungen wurden übernommen.");
    return;
  }

  preferences.begin("wifi", false);
  preferences.putString("mode", mode);
  String ssid;
  if (mode == "school") {
    ssid = server.arg("ssid_schule");
    preferences.putString("ssid_schule", ssid);
    preferences.putString("user_schule", server.arg("user_schule"));
    preferences.putString("pass_schule", server.arg("pass_schule"));
  } else {
    ssid = server.arg("ssid_privat");
    preferences.putString("ssid_privat", ssid);
    preferences.putString("pass_privat", server.arg("pass_privat"));
  }
  preferences.end();
  sendSavedPageAndRestart("WLAN: " + ssid);
}

// Routen einmalig registrieren (gilt im Hotspot und im normalen WLAN)
void setupWebServer() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/config", HTTP_GET, handleConfig);
  server.on("/save", HTTP_POST, handleSave);
  server.onNotFound([]() {
    if (handleFileRead(server.uri())) return;  // in mc.ino
    if (apMode) handleRoot();  // Captive Portal: jede unbekannte Adresse zeigt die Setup-Seite
    else server.send(404, "text/plain", "Nicht gefunden");
  });
  server.begin();
}

// ---------------------------------------------------------------------------
// Captive Portal (Hotspot)
// ---------------------------------------------------------------------------

// aufgerufen in setupWLAN() und handlePortalButton()
void startCaptivePortal() {
  Serial.println("\n-----------------------------\nStarte Hotspot " + boxName());
  WiFi.disconnect(true);
  WiFi.mode(WIFI_AP);
  WiFi.softAP(boxName().c_str());  // offenes WLAN, z. B. "artnetbox1"
  WiFi.setSleep(false);

  dnsServer.start(DNS_PORT, "*", WiFi.softAPIP());
  apMode = true;
  wlanConnected = false;
  setStatusLed(false);
  setupArtnet();  // in artnet.h: UDP-Socket im neuen WLAN-Modus neu öffnen

  Serial.printf("Hotspot aktiv. IP: %s\n", WiFi.softAPIP().toString().c_str());
  currentPage = 1;
  renderCurrentPage();  // in display.h
}

// aufgerufen in maintainWiFiConnection()
void handlePortalButton() {
  if (!checkPortalButton()) return;
  if (apMode) {
    Serial.println("Taster gedrueckt -> Neustart, zurueck ins WLAN");
    displayText("Hotspot beenden.\nNeustart...");
    delay(500);
    ESP.restart();
  } else {
    Serial.println("Taster gedrueckt -> Captive Portal starten");
    displayText("Hotspot wird\ngestartet...");
    startCaptivePortal();
  }
}

// ---------------------------------------------------------------------------
// WLAN-Verbindung & Reconnect
// ---------------------------------------------------------------------------

// Verbindet mit dem gespeicherten WLAN, wartet höchstens 10 s
bool connectToSavedWiFi() {
  preferences.begin("wifi", true);
  String mode = preferences.getString("mode", "home");
  String ssid = preferences.getString(mode == "school" ? "ssid_schule" : "ssid_privat", "");
  String pass = preferences.getString(mode == "school" ? "pass_schule" : "pass_privat", "");
  String user = preferences.getString("user_schule", "");
  preferences.end();

  if (ssid == "") return false;

  Serial.printf("Verbinde mit WLAN: %s (%s)\n", ssid.c_str(), mode.c_str());
  displayText("Verbinde mit WLAN\n" + ssid + "...");
  WiFi.disconnect(true);
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(boxName().c_str());

  if (mode == "school") {
    esp_eap_client_set_identity((uint8_t*)user.c_str(), user.length());
    esp_eap_client_set_username((uint8_t*)user.c_str(), user.length());
    esp_eap_client_set_password((uint8_t*)pass.c_str(), pass.length());
    esp_eap_client_set_disable_time_check(true);
    esp_wifi_sta_enterprise_enable();
    WiFi.begin(ssid.c_str());
  } else {
    WiFi.begin(ssid.c_str(), pass.c_str());
  }

  for (int attempts = 0; WiFi.status() != WL_CONNECTED && attempts < 20; attempts++) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  return WiFi.status() == WL_CONNECTED;
}

// aufgerufen in mc.ino -> setup()
void setupWLAN() {
  displayText("Suche bekanntes\nWLAN Netzwerk...");

  if (connectToSavedWiFi()) {
    apMode = false;
    wlanConnected = true;
    WiFi.setSleep(false);  // kein Modem-Sleep: geringere Latenz für Art-Net
    setStatusLed(true);
    Serial.printf("Verbunden: %s, IP: %s\n", WiFi.SSID().c_str(),
                  WiFi.localIP().toString().c_str());
  } else {
    startCaptivePortal();
  }
  setupWebServer();  // erst jetzt, wenn der Netzwerk-Stack läuft
}

// aufgerufen in mc.ino -> loop()
void maintainWiFiConnection() {
  if (apMode) dnsServer.processNextRequest();
  server.handleClient();
  handlePortalButton();
  if (apMode) return;

  // Verbindungsstatus überwachen, ohne den loop() zu blockieren
  static unsigned long lastReconnect = 0;
  bool connected = WiFi.status() == WL_CONNECTED;

  if (connected && !wlanConnected) {
    wlanConnected = true;
    setStatusLed(true);
    Serial.printf("WLAN wieder verbunden, IP: %s\n", WiFi.localIP().toString().c_str());
  } else if (!connected && wlanConnected) {
    wlanConnected = false;
    setStatusLed(false);
    Serial.println("WLAN Verbindung verloren, reconnect...");
  }

  if (!connected && millis() - lastReconnect > RECONNECT_INTERVAL_MS) {
    lastReconnect = millis();
    WiFi.reconnect();
  }
}

#endif
