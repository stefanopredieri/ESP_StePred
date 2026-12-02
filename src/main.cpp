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


hw_timer_t * timer0 = NULL;


Adafruit_SSD1306 display = Adafruit_SSD1306(COL, ROW, &Wire, OLED_RST);
Adafruit_BMP280 bmp;
Adafruit_AHTX0 aht;

volatile bool sec = false;

void IRAM_ATTR onTimer() {
    sec = true;
}

//void IRAM_ATTR onButtonPress() {}

void setup() {
  Serial.begin(115200);
  

  pinMode(BUTTON, INPUT_PULLUP);
  //attachInterrupt(digitalPinToInterrupt(BUTTON), onButtonPress, FALLING);

  timer0 = timerBegin(1000000);        
  timerAttachInterrupt(timer0, &onTimer); 
  timerAlarm(timer0, 1000000, true, 0); 

  Wire.begin(SDA, SCL);

  aht.begin();
  
  bmp.begin(BMP280_ADDR);
   
  if (!oled_init(display, 0x3C, 2, 2)) {   
    Serial.println("OLED non trovato");
    while (true) delay(10);
  }
  oled_riga("Avvio...", 1, CENTRO);
  oled_aggiorna();

}

void loop() {
  static long tempo;
  static bool sensore = false;
  sensors_event_t humidity, temp;
  aht.getEvent(&humidity, &temp);
  oled_pulisci();
  if (sec) {
    tempo++;
    sec = false;
    sensore ^= true;
  }

  oled_riga(String(tempo / 60) + ":" + String(tempo % 60), 2, CENTRO);

  if (sensore) {
    oled_titolo("AHTX0", 1);
    oled_valore(String(temp.temperature) + " C", String(humidity.relative_humidity) + " %");

  } else {
    oled_titolo("BMP280", 1);
    oled_valore(String(bmp.readTemperature()) + " C", String(bmp.readPressure() / 100.0F) + " hPa");
  }
  
  oled_aggiorna();
}