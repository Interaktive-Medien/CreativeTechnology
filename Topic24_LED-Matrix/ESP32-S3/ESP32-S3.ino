#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
#include <Adafruit_GFX.h>

// Matrix-Dimensionen konfigurieren
#define PANEL_RES_X 64      // Breite deiner Matrix
#define PANEL_RES_Y 32      // Höhe deiner Matrix
#define PANEL_CHAIN 1       // Anzahl der verketteten Module

MatrixPanel_I2S_DMA *dma_display = nullptr;

void setup() {
  Serial.begin(115200);

  // HUB75-Konfiguration für das Panel zuweisen
  HUB75_I2S_CFG mxconfig(
    PANEL_RES_X,   // Breite
    PANEL_RES_Y,   // Höhe
    PANEL_CHAIN    // Module in Serie
  );

  // Falls du einen ESP32-S3 nutzt, einkommentiere folgende Zeilen zur Pin-Zuweisung:
  
  mxconfig.gpio.r1 = 11; 
  mxconfig.gpio.g1 = 12; 
  mxconfig.gpio.b1 = 13;

  mxconfig.gpio.r2 = 14; 
  mxconfig.gpio.g2 = 15; 
  mxconfig.gpio.b2 = 16;

  mxconfig.gpio.a = 5;   
  mxconfig.gpio.b = 6;   
  mxconfig.gpio.c = 7; 
  mxconfig.gpio.d = 8;

  mxconfig.gpio.clk = 3; 
  mxconfig.gpio.lat = 4; 
  mxconfig.gpio.oe = 2;
  

  // Zeilen-Scan-Modus festlegen (Deine Matrizen nutzen alle 1/16 Scan)
  // Bei fehlerhafter Darstellung "HEX_D" oder "SHIFT_REG" ausprobieren.
  mxconfig.clkphase = true;

  mxconfig.latch_blanking = 4; // Erhöht die Totzeit beim Zeilenwechsel (Standard ist meist 1 oder 2)
  // mxconfig.i2sspeed = (HUB75_I2S_CFG::clk_speed)10000000; // Erzwingt die 10MHz   // Drosselt die I2S-Taktfrequenz leicht (z.B. von 20MHz auf 10MHz)


  // Multiplexer Treiber auswählen

  // 1. Erster Versuch für Matrix 1 (TC5020A):
  // mxconfig.driver = HUB75_I2S_CFG::ICN2038S;  
  // 2. Alternativer Versuch (falls ICN2038S nicht klappt):
  // mxconfig.driver = HUB75_I2S_CFG::MBI5124;
  
  mxconfig.gpio.e = -1; // -1 bedeutet: Diese Matrix hat keinen E-Pin / wird nicht genutzt (wäre z.B. bei 64*64px der Fall)

  // Display initialisieren
  dma_display = new MatrixPanel_I2S_DMA(mxconfig);
  dma_display->begin();
  dma_display->setBrightness8(90); // Helligkeit (0-255) einstellen um Netzteil zu schonen
  dma_display->clearScreen();

}

void loop() {
  // Bildbuffer leeren, um Text-Artefakte zu vermeiden
  dma_display->clearScreen();

  // 1. Einfaches Test-Rechteck zeichnen (Rot) - temporär auskommentiert für bessere Text-Lesbarkeit
  dma_display->drawRect(0, 0, dma_display->width(), dma_display->height(), dma_display->color565(255, 255, 0));

  // 2. Text ausgeben (Adafruit GFX Funktionen nutzen)
  dma_display->setTextSize(1);                           // Standard-Schriftgröße (8 Pixel hoch)
  dma_display->setTextColor(dma_display->color565(0, 255, 255)); // Cyan-Farbe für guten Kontrast
  dma_display->setTextWrap(false);                       // Zeilenumbruch deaktivieren, da wir manuell positionieren

  // Zeile 1: "Polenta" linksbündig (X=2, Y=4)
  dma_display->setCursor(6, 4);
  dma_display->print("Polenta ");

  // Zeile 2: "7000" direkt darunter linksbündig (X=2, Y=16)
  dma_display->setCursor(6, 16);
  dma_display->print("7000");

  // dma_display->setTextSize(1);
  // dma_display->setTextColor(dma_display->color565(0, 255, 0)); // Cyan
  // dma_display->setCursor(4, 4);
  // dma_display->print("Ciao");

  // 3. Ein paar farbige Pixel setzen
  // dma_display->drawPixel(60, 28, dma_display->color565(255, 255, 255)); // Weiß
  // dma_display->drawPixel(61, 28, dma_display->color565(0, 255, 0));     // Grün

  delay(1000);
}