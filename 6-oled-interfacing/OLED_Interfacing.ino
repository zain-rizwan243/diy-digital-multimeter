#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Pin Definitions
const int BUTTON_PIN = 6;

// State Machine Variables
int currentMode = 0;          // 0: DC V, 1: Res/Cont/Diode, 2: Current, 3: AC V
int lastButtonState = LOW;    // Pull-down starts LOW

// A perfectly scaled 16x16 pixel Omega (Ω) symbol (2 bytes per row)
static const uint8_t PROGMEM omega_16x16[] = {
  0x03, 0xC0,  //       ####      
  0x0F, 0xF0,  //     ########    
  0x1C, 0x38,  //    ###    ###   
  0x38, 0x1C,  //   ###      ###  
  0x30, 0x0C,  //   ##        ##  
  0x30, 0x0C,  //   ##        ##  
  0x30, 0x0C,  //   ##        ##  
  0x30, 0x0C,  //   ##        ##  
  0x18, 0x18,  //    ###    ###   
  0x1C, 0x38,  //    ###    ###   
  0x0E, 0x70,  //     ###  ###    
  0x0E, 0x70,  //     ###  ###    
  0x1F, 0xF8,  //    ##########   
  0x3B, 0xDC,  //   ### ### ###   
  0x73, 0xCE,  //  ###  ###  ###  
  0xE1, 0x87   // ###   ###   ### 
};

void setup() {
  Serial.begin(9600);
  
  pinMode(BUTTON_PIN, INPUT);

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { 
    Serial.println(F("SSD1306 allocation failed"));
    for(;;);
  }
  
  display.clearDisplay();
  display.display();
}

void loop() {
  int reading = digitalRead(BUTTON_PIN);

  // Check if button transitioned from LOW to HIGH (Pressed)
  if (reading == HIGH && lastButtonState == LOW) {
    delay(40); // Simple simulation-safe debounce delay
    
    // Double check it's still pressed to prevent noise glitches
    if (digitalRead(BUTTON_PIN) == HIGH) { 
      currentMode++;
      if (currentMode > 3) {
        currentMode = 0; 
      }
    }
  }
  
  // Update the tracking state
  lastButtonState = reading;

  // Refresh Screen Layout
  display.clearDisplay();
  drawUIHeader();

  switch(currentMode) {
    case 0: drawDCVoltageScreen(); break;
    case 1: drawResistanceScreen(); break;
    case 2: drawCurrentScreen(); break;
    case 3: drawACVoltageScreen(); break;
  }

  display.display();
  delay(50); // Small pause to prevent simulation lag
}

// --- UI Layout Functions ---
void drawUIHeader() {
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("DIY DMM v1.0");
  display.drawFastHLine(0, 11, 128, SSD1306_WHITE);
}

void drawDCVoltageScreen() {
  display.setCursor(0, 16);
  display.setTextSize(1);
  display.print("MODE: DC VOLTAGE");

  // "22.00" = 5 chars * 18px wide = 90px total width. 
  display.setTextSize(3);
  display.setCursor(0, 28);
  display.print("22.00"); 
  
  // Placed right after the digits at Size 2 to prevent screen edge spillover
  display.setTextSize(2);
  display.setCursor(95, 35);
  display.print("V");
  
  display.setTextSize(1);
  display.setCursor(0, 56);
  display.print("Range: +/- 0-76V");
}

void drawResistanceScreen() {
  display.setCursor(0, 16);
  display.setTextSize(1);
  display.print("MODE: AUTO RESIST");
  
  display.setTextSize(3);
  display.setCursor(0, 28);
  display.print("22.00");
  
  // Placed neatly right after the numbers
  display.drawBitmap(95, 32, (const uint8_t *)omega_16x16, 16, 16, SSD1306_WHITE);
  
  display.setTextSize(1);
  display.setCursor(0, 56);
  display.print("Auto:R / Cont / Diode");
}

void drawCurrentScreen() {
  display.setCursor(0, 16);
  display.setTextSize(1);
  display.print("MODE: CURRENT (A)");
  
  display.setTextSize(3);
  display.setCursor(0, 28);
  display.print("22.00");
  
  display.setTextSize(2);
  display.setCursor(95, 35);
  display.print("A");
  
  // Relocated notice bar to the lower right corner to give the header room to breathe
  display.setTextSize(1);
  display.setCursor(92, 56);
  display.print("AC+DC");
}

void drawACVoltageScreen() {
  display.setCursor(0, 16);
  display.setTextSize(1);
  display.print("MODE: AC VOLTAGE");
  
  display.setTextSize(3);
  display.setCursor(0, 28);
  display.print("22.00");
  
  display.setTextSize(1);
  display.setCursor(92, 33);
  display.print("V");
  display.setCursor(92, 43);
  display.print("RMS");
  
  display.setTextSize(1);
  display.setCursor(0, 56);
  display.print("Max Range: 600V");
}

