#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_BMP280.h>
#include <Adafruit_AHTX0.h>

#include "oled_utils.h"

#define SDA 21
#define SCL 22   
#define OLED_RST -1
#define ROW 64
#define COL 128
#define BMP280_ADDR 0x77
#define AHTX0_ADDR 0x38

Adafruit_SSD1306 display = Adafruit_SSD1306(COL, ROW, &Wire, OLED_RST);
Adafruit_BMP280 bmp;
Adafruit_AHTX0 aht;


void setup() {
  Serial.begin(115200);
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
  sensors_event_t humidity, temp;
  aht.getEvent(&humidity, &temp);
  Serial.print("Temperatura: ");
  Serial.println(temp.temperature);
  Serial.print("Umidità: ");
  Serial.println(humidity.relative_humidity);
  oled_pulisci();
  oled_titolo("AHT20", 2);
  oled_valore("T", String(temp.temperature) + " C", 1);
  oled_valore("H", String(humidity.relative_humidity) + " %", 1);
  oled_aggiorna();
  delay(2000);
}