// === 利用串口绘图器，绘制接收端电压曲线 ===
const int sensorPin = A0;

void setup() {
  Serial.begin(9600);
  Serial.println("开始读取光敏电阻电压值并绘图...");
}

void loop() {
  int val = analogRead(sensorPin);  // 读取0~1023
  float voltage = val * 5.0 / 1023.0; // 转换为电压
  Serial.println(voltage);  // 串口输出电压（单位：V）
  delay(20);  // 采样周期20ms ≈ 50Hz，可调
}
