#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_BMP280.h>
#include <Adafruit_AHTX0.h>

#include "oled_utils.h"

#define BUTTON    0
#define SDA       21
#define SCL       22
#define OLED_RST  -1
#define ROW       64
#define COL       128
#define BMP280_ADDR 0x77
#define AHTX0_ADDR  0x38


//hw_timer_t * timer0 = NULL;


Adafruit_SSD1306 display = Adafruit_SSD1306(COL, ROW, &Wire, OLED_RST);
//Adafruit_BMP280 bmp;
//Adafruit_AHTX0 aht;


//void IRAM_ATTR onTimer() {}
//void IRAM_ATTR onButtonPress() {}

void setup() {
  Serial.begin(115200);
  

  //pinMode(BUTTON, INPUT_PULLUP);
  //attachInterrupt(digitalPinToInterrupt(BUTTON), onButtonPress, FALLING);

  //timer0 = timerBegin(1000000);        
  //timerAttachInterrupt(timer0, &onTimer); 
  //timerAlarm(timer0, 1000000, true, 0); 

  Wire.begin(SDA, SCL);

  
  //aht.begin();
  
  //bmp.begin(BMP280_ADDR);
   
  if (!oled_init(display, 0x3C, 2, 2)) {   
    Serial.println("OLED non trovato");
    while (true) delay(10);
  }
  oled_riga("Avvio...", 1, CENTRO);
  oled_aggiorna();




}

void loop() {

    for (int r = 2; r <= 30; r = r + 2) {
      display.clearDisplay();
      display.drawCircle(64, 32, r, SSD1306_WHITE);        
      display.drawCircle(64, 32, 31 - r, SSD1306_WHITE);   
      display.display();
      delay(100);
    }
}