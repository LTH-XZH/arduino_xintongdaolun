#include <Wire.h>             // I²C库
#include <Adafruit_Sensor.h> // 统一传感器库
#include <Adafruit_BMP280.h> // BMP280库
// 使用I²C接口初始化BMP280对象
Adafruit_BMP280 bmp; // I²C模式
void setup() {
  Serial.begin(9600);
  Serial.println("BMP280 Sensor Test");
 // 初始化BMP280（默认I²C地址0x77，有些模块是0x76）
  if (!bmp.begin(0x76)) {
    Serial.println("no BMP280 sensor!");
    Serial.println("");
  while (1); // 卡住程序
  }
}
void loop() {
  // 读取温度（摄氏）
  float temperature = bmp.readTemperature();
  // 读取气压（Pa）
  float pressure = bmp.readPressure();
  // 将气压转换为海拔（单位：米，第二个参数为标准气压）
  float altitude = bmp.readAltitude(1013.25);
 // 串口输出
  Serial.print("Temperature = ");
  Serial.print(temperature);
  Serial.println(" °C");
  Serial.print("Pressure = ");
  Serial.print(pressure / 100.0F); // 转成hPa
  Serial.println(" hPa");
  Serial.print("Approx. Altitude = ");
  Serial.print(altitude);
  Serial.println(" m");
  Serial.println(); // 空一行
  delay(2000); // 每2秒更新一次
}