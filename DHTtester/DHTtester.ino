// Example testing sketch for various DHT humidity/temperature sensors
// Written by ladyada, public domain

// REQUIRES the following Arduino libraries:
// - DHT Sensor Library: https://github.com/adafruit/DHT-sensor-library
// - Adafruit Unified Sensor Lib: https://github.com/adafruit/Adafruit_Sensor

#include "DHT.h"
#define DHTPIN 2// Digital pin connected to the DHT sensor

#define DHTTYPE DHT11
// Pin 15 can work but DHT must be disconnected during program upload.

// Uncomment whatever type you're using!
//#define DHTTYPE DHT11   // DHT 11
 // DHT 22  (AM2302), AM2321
//#define DHTTYPE DHT21   // DHT 21 (AM2301)

// Connect pin 1 (on the left) of the sensor to +5V
// NOTE: If using a board with 3.3V logic like an Arduino Due connect pin 1
// to 3.3V instead of 5V!
// Connect pin 2 of the sensor to whatever your DHTPIN is
// Connect pin 3 (on the right) of the sensor to GROUND (if your sensor has 3 pins)
// Connect pin 4 (on the right) of the sensor to GROUND and leave the pin 3 EMPTY (if your sensor has 4 pins)
// Connect a 10K resistor from pin 2 (data) to pin 1 (power) of the sensor

// Initialize DHT sensor.
// Note that older versions of this library took an optional third parameter to
// tweak the timings for faster processors.  This parameter is no longer needed
// as the current DHT reading algorithm adjusts itself to work on faster procs.
DHT dht(DHTPIN, DHTTYPE);

void setup(){
Serial.begin(9600);
Serial.println("DHT11 Temperature & Humidity Test"); // 串口输出标题
dht.begin(); // 初始化DHT11传感器
}
void loop(){
// 读取湿度和温度
float h = dht.readHumidity(); // 读取湿度（%）
float t = dht.readTemperature(); // 读取摄氏温度（℃）
// float f = dht.readTemperature(true); // 如果需要华氏温度则使用此行
// 检查是否读取失败
if (isnan(h) || isnan(t)) {
Serial.println("Failed to read from DHT11 sensor!"); // 串口输出错误信息
return;
}
// 串口输出温湿度
Serial.print("Humidity: ");
Serial.print(h);
Serial.print("% Temperature: ");
Serial.print(t);
Serial.println("°C");
delay(2000); // DHT11建议2秒以上读取一次
}
