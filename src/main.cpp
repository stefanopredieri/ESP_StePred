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
//Adafruit_BMP280 bmp;
//Adafruit_AHTX0 aht;

enum mode {
  start,
  pausa,
  reset
};
volatile bool sec = false;
volatile mode stato = reset;



void IRAM_ATTR onTimer() {
  if (stato == start) {
    sec = true;
  }
}

void IRAM_ATTR onButtonPress() {
  if (stato == start) {
    stato = pausa;
  } else if (stato == pausa) {
    stato = reset;
  }
}

void setup() {
  Serial.begin(115200);
  

  pinMode(BUTTON, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BUTTON), onButtonPress, FALLING);

  // Codice per ESP32 Core v3.0+
  timer0 = timerBegin(1000000);        
  timerAttachInterrupt(timer0, &onTimer); 
  timerAlarm(timer0, 1000000, true, 0); 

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
  static long tempo;
  oled_pulisci();
  if (stato == reset) {
    tempo = 0;
    stato = start;
  }
  if (sec) {
    tempo++;
    sec = false;
  }
  oled_titolo("Timer", 2);
  oled_riga(" ");
  oled_riga(String(tempo / 60) + ":" + String(tempo % 60), 1, CENTRO);
  oled_aggiorna();
}