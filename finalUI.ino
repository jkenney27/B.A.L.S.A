#include <SPI.h>
#include <LoRa.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>

#define TFT_CS    13
#define TFT_DC    27
#define TFT_RST   26

#define LORA_CS     5
#define LORA_RST   14
#define LORA_DIO0   2

// --- DEEP SEA PALETTE (RGB565) ---
#define COLOR_WATER     0x0115  // Very Deep Blue
#define COLOR_SAND      0xCE51  // Muted Sand
#define COLOR_SEAWEED   0x05E4  // Deep Kelp Green
#define COLOR_BUBBLE    0x6E7D  // Translucent Cyan
#define COLOR_MSG_BG    0x123A  // Lighter Blue for Msg Bubble
#define COLOR_TEXT      0xFFFF  // Pure White
#define COLOR_METRICS   0x8410  // Slate/Gray for Time

Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);

void drawAquaticBackground() {
  tft.fillScreen(COLOR_WATER);
  
  // Draw the sandy floor
  tft.fillRect(0, 210, 320, 30, COLOR_SAND);
  
  // Draw Seaweed (Overlapping rounded rectangles to look like kelp stalks)
  // Left side kelp
  tft.fillRoundRect(10, 150, 8, 70, 3, COLOR_SEAWEED);
  tft.fillRoundRect(20, 165, 6, 55, 3, COLOR_SEAWEED);
  tft.fillRoundRect(30, 180, 7, 40, 3, COLOR_SEAWEED);
  
  // Center-right kelp
  tft.fillRoundRect(180, 170, 8, 50, 3, COLOR_SEAWEED);
  tft.fillRoundRect(192, 190, 6, 30, 3, COLOR_SEAWEED);

  // Scattered Bubbles
  tft.drawCircle(45, 120, 4, COLOR_BUBBLE);
  tft.drawCircle(35, 90, 2, COLOR_BUBBLE);
  tft.drawCircle(55, 60, 5, COLOR_BUBBLE);
  tft.drawCircle(220, 140, 3, COLOR_BUBBLE);
  tft.drawCircle(210, 100, 6, COLOR_BUBBLE);
  tft.drawCircle(230, 50, 2, COLOR_BUBBLE);
  
  // Static Location Header (Top Left)
  tft.setCursor(10, 10);
  tft.setTextColor(COLOR_BUBBLE);
  tft.setTextSize(2);
  tft.print("B.A.L.S.A");
}

void setup() {
  Serial.begin(115200);

  tft.init(240, 320);
  tft.setRotation(1);
  
  drawAquaticBackground();

  // Loading Status
  tft.setCursor(95, 110);
  tft.setTextColor(COLOR_TEXT);
  tft.setTextSize(2);
  tft.print("Initializing...");

  LoRa.setPins(LORA_CS, LORA_RST, LORA_DIO0);

  if (!LoRa.begin(433E6)) {
    tft.fillRect(80, 100, 160, 40, COLOR_WATER);
    tft.setTextColor(ST77XX_RED);
    tft.setCursor(60, 110);
    tft.println("COMMS LOST (FAIL)");
    while (1);
  }

  // 🚀 MAX RANGE SETTINGS
  LoRa.setTxPower(20);
  LoRa.setSpreadingFactor(12);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(8);
  LoRa.enableCrc();

  delay(1200); 
  
  // Clear the middle area for listening
  tft.fillRect(0, 40, 320, 110, COLOR_WATER);
  
  // Redraw bubbles that got erased
  tft.drawCircle(45, 120, 4, COLOR_BUBBLE);
  tft.drawCircle(35, 90, 2, COLOR_BUBBLE);
  tft.drawCircle(210, 100, 6, COLOR_BUBBLE);
  tft.drawCircle(230, 50, 2, COLOR_BUBBLE);
}

void loop() {
  int packetSize = LoRa.parsePacket();

  if (packetSize) {
    String msg = "";
    while (LoRa.available()) {
      char c = (char)LoRa.read();
      if (isPrintable(c)) msg += c;
    }
    msg.trim();
    int rssi = LoRa.packetRssi();

    // Smart Refresh: Clear previous message & bottom stats without erasing background
    tft.fillRoundRect(15, 60, 290, 80, 10, COLOR_WATER); // Clear message bubble area
    tft.fillRect(0, 210, 320, 30, COLOR_SAND);           // Clear sand footer
    
    // --- DRAW CENTERED MESSAGE BUBBLE ---
    tft.fillRoundRect(15, 60, 290, 80, 10, COLOR_MSG_BG);
    tft.drawRoundRect(15, 60, 290, 80, 10, COLOR_BUBBLE); // Border
    
    // Calculate precise centering based on text size 3 (approx 18px width per char)
    int textWidth = msg.length() * 18;
    int cursorX = (320 - textWidth) / 2;
    if (cursorX < 25) cursorX = 25; // Keep inside bubble
    
    tft.setTextColor(COLOR_TEXT); 
    tft.setTextSize(3);
    
    // Auto-shrink text if it's too long
    if (msg.length() > 14) {
      tft.setTextSize(2);
      textWidth = msg.length() * 12; 
      cursorX = (320 - textWidth) / 2;
      if (cursorX < 25) cursorX = 25;
      tft.setCursor(cursorX, 90);
    } else {
      tft.setCursor(cursorX, 90);
    }
    tft.println(msg);

    // --- LEFT FOOTER: RSSI ---
    tft.setTextSize(2);
    tft.setCursor(10, 218);
    tft.setTextColor(COLOR_METRICS);
    tft.print("SIG: ");
    
    if (rssi > -80) {
      tft.setTextColor(COLOR_SEAWEED); // Strong = Green
    } else if (rssi > -105) {
      tft.setTextColor(COLOR_TEXT);    // Med = White
    } else {
      tft.setTextColor(ST77XX_RED);    // Weak = Red
    }
    tft.print(rssi);

    /*// --- RIGHT FOOTER: TIME & DATE (Static Mockup) ---
    tft.setTextSize(1);
    tft.setTextColor(COLOR_METRICS);
    // Aligning to the far right
    tft.setCursor(195, 214);
    tft.print("Sun, Apr 26, 2026");
    tft.setCursor(240, 226);
    tft.print("12:08 PM PST");
    */
  }
}