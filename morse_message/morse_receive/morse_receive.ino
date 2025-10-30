 // === 可见光通信 接收端 ===
 const int sensorPin = A0; // 电压采样端，亮灯高电压
int threshold; // LED亮灭分界阈值
int ambient; // 环境光平均值
bool lastLightState = false; // 当前LED状态，初始为灭
String morseBuffer = ""; // 收到的摩尔斯码
String totalDecodedLetter = ""; // 累积的解析后的字符串
unsigned long lightOnTime = 0; // 记录亮灯时间
unsigned long lastSignal = 0; // 最后一次接收到信号的时间
void setup() {
  Serial.begin(9600);
  Serial.println("可见光通信接收端启动");
  Serial.println("正在自动校准环境光,请保持LED关闭...");
  // === 自动校准环境光 ===
  long sum = 0;
  for (int i = 0; i < 25; i++) {
  sum += analogRead(sensorPin);
  delay(20);
 }
  ambient = sum / 25;
  threshold = ambient + 100; // 阈值比环境值稍高
  Serial.print("环境光平均值=");
  Serial.print(ambient);
  Serial.print("，检测阈值=");
  Serial.println(threshold);
  Serial.println("等待接收光信号...");
 }
 void loop() {
  int val = analogRead(sensorPin); // LED亮时，采集到的电压变高
  bool lightOn = val > threshold; // 若LED亮，为true
  unsigned long now = millis(); // 程序运行到现在经过的毫秒数
  if (lightOn != lastLightState) { // LED状态发生变化
    if (lightOn) { // 若LED亮，更新亮灯起始时间
      lightOnTime = now;
    } else { // 若LED灭，开始解析收到的摩尔斯码
      unsigned long duration = now -lightOnTime; // 若LED灭，甄别收到的摩尔斯码
      if (duration > 140 && duration < 260) decodeSignal('.'); // 点
      else if (duration >= 420 && duration < 780) decodeSignal('-'); // 划
      lastSignal = now;
     }
    lastLightState = lightOn; // 记录当前LED状态
  }
  // 判断字母结束：LED灭超过 600ms视为字母间隔
  if (!lightOn && (now -lastSignal > 600) && morseBuffer.length() > 0) {
    char c = decodeLetter();
    totalDecodedLetter += c; // 累积解析出来的字母
    morseBuffer = "";
    lastSignal = now;
  }
  // 如果空闲超过1.4s，当前序列已结束，可以输出完整的序列
  if (!lightOn && (now-lastSignal>1500) && totalDecodedLetter.length()>0) {
  Serial.println("===你收到一条远方来信===");
  Serial.println(totalDecodedLetter);
  totalDecodedLetter = ""; // 完成输出，清空序列
  }
 }
 // 每次亮灯结束添加到缓冲区
void decodeSignal(char sig) {
 morseBuffer += sig;
 Serial.print(sig);
 }
 // 解码单个字母
char decodeLetter() {
 char letter = morseToChar(morseBuffer);
 if (letter != '?') {
 Serial.print(" -> ");
 Serial.println(letter);
 } else {
 Serial.println("（无法识别）");
 }
 return letter;
 }
 // 摩尔斯码映射表
char morseToChar(String m) {
if (m == ".-") return 'A';
if (m == "-...") return 'B';
if (m == "-.-.") return 'C';
if (m == "-..") return 'D';
if (m == ".") return 'E';
if (m == "..-.") return 'F';
if (m == "--.") return 'G';
if (m == "....") return 'H';
if (m == "..") return 'I';
if (m == ".---") return 'J';
if (m == "-.-") return 'K';
if (m == ".-..") return 'L';
if (m == "--") return 'M';
if (m == "-.") return 'N';
if (m == "---") return 'O';
if (m == ".--.") return 'P';
if (m == "--.-") return 'Q';
if (m == ".-.") return 'R';
if (m == "...") return 'S';
if (m == "-") return 'T';
if (m == "..-") return 'U';
if (m == "...-") return 'V';
if (m == ".--") return 'W';
if (m == "-..-") return 'X';
if (m == "-.--") return 'Y';
if (m == "--..") return 'Z';
if (m == "..--.-") return ' ';
 }
// === 利用串口监视器，绘制接收端电压曲线 ===
 /*const int sensorPin = A0;
 void setup() {
 Serial.begin(9600);
 Serial.println("开始读取光敏电阻电压值并绘图...");
 }
 void loop() {
 int val = analogRead(sensorPin); // 读取0~1023
 float voltage = val * 5.0 / 1023.0; // 转换为电压
Serial.println(voltage); // 串口输出电压（单位：V）
delay(20); // 采样周期20ms ≈ 50Hz，可调
}*/
