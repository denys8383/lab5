#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_BMP280.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>

// --- Піни ---
#define ONE_WIRE_BUS 4
#define ADC_PIN 34

// --- Датчики ---
Adafruit_BMP280 bmp;
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// --- BLE UUIDs ---
#define SERVICE_UUID        "181A" // Стандартний UUID для Environmental Sensing
#define CHARACTERISTIC_UUID "2AFB" // Кастомний для освітленості

BLEService *pService;
BLECharacteristic *tempCharacteristic;
BLECharacteristic *pressureCharacteristic;
BLECharacteristic *luminosityCharacteristic;

void setup() {
  Serial.begin(115200);
  Serial.println("Запуск системи датчиків та BLE...");

  // Ініціалізація DS18B20
  sensors.begin();

  // Ініціалізація BMP280
  if (!bmp.begin(0x76)) {
    Serial.println("Помилка: BMP280 не знайдено! Перевірте підключення.");
    while (1);
  }
  Serial.println("BMP280 успішно знайдено!");

  // --- Ініціалізація BLE ---
  BLEDevice::init("ESP32 Sensor BLE");
  BLEServer *pServer = BLEDevice::createServer();
  pService = pServer->createService(SERVICE_UUID);

  // Створюємо характеристики (READ - для читання, NOTIFY - для автоматичного оновлення на телефоні)
  tempCharacteristic = pService->createCharacteristic(
                         "2A6E", // UUID для температури
                         BLECharacteristic::PROPERTY_READ |
                         BLECharacteristic::PROPERTY_NOTIFY
                       );

  pressureCharacteristic = pService->createCharacteristic(
                             "2A6D", // UUID для тиску
                             BLECharacteristic::PROPERTY_READ |
                             BLECharacteristic::PROPERTY_NOTIFY
                           );

  luminosityCharacteristic = pService->createCharacteristic(
                               CHARACTERISTIC_UUID, // Кастомний UUID
                               BLECharacteristic::PROPERTY_READ |
                               BLECharacteristic::PROPERTY_NOTIFY
                             );

  // Встановлюємо початкові значення
  tempCharacteristic->setValue("0");
  pressureCharacteristic->setValue("0");
  luminosityCharacteristic->setValue("0");
  
  pService->start();
  
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06); 
  pAdvertising->setMinPreferred(0x12);
  BLEDevice::startAdvertising();
  
  Serial.println("BLE сервер запущено. Очікування підключення...");
  Serial.println("-----------------------");
}
  
void loop() {
  // ---- Зчитування даних з датчиків ----
  
  // 1. DS18B20 (Температура)
  sensors.requestTemperatures(); 
  float tempDS = sensors.getTempCByIndex(0);
  
  // 2. BMP280 (Тиск у hPa)
  float pressure = bmp.readPressure() / 100.0F;
  
  // 3. Фоторезистор (Освітленість)
  int luminosity = analogRead(ADC_PIN);

  // ---- Вивід у Serial Monitor ----
  if (tempDS != DEVICE_DISCONNECTED_C) {
    Serial.print("Температура (DS18B20): ");
    Serial.print(tempDS);
    Serial.println(" C");
  } else {
    Serial.println("Помилка: DS18B20 не знайдено!");
  }

  Serial.print("Тиск (BMP280): ");
  Serial.print(pressure);
  Serial.println(" hPa");

  Serial.print("Освітленість: ");
  Serial.println(luminosity);
  Serial.println("-----------------------");

  // ---- Оновлення даних по BLE ----
  
  // Використовуємо масиви достатнього розміру, щоб уникнути переповнення пам'яті
  char tempString[10];
  char pressString[10];
  char lumString[10];

  if (tempDS != DEVICE_DISCONNECTED_C) {
    dtostrf(tempDS, 1, 2, tempString);
    tempCharacteristic->setValue(tempString);
    tempCharacteristic->notify(); // Відправляємо оновлення підключеному пристрою
  }
  
  dtostrf(pressure, 1, 2, pressString);
  pressureCharacteristic->setValue(pressString);
  pressureCharacteristic->notify();

  dtostrf(luminosity, 1, 0, lumString); // 0 знаків після коми для цілого числа
  luminosityCharacteristic->setValue(lumString);
  luminosityCharacteristic->notify();

  // Затримка перед наступним зчитуванням 
  delay(2000);
}