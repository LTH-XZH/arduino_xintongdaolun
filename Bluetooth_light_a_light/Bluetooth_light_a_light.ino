/*Arduino UNO 通过软串口控制HM-10蓝牙模块
* 功能：通过手机蓝牙发送 '1' 开灯，发送 '0' 关灯
*/
 // 1. 包含软串口库
#include <SoftwareSerial.h>
 // 2. 定义连接HM-10的软串口引脚
#define BLUETOOTH_RX 10 // Arduino的RX引脚，接HM-10的TXD
 #define BLUETOOTH_TX 11 // Arduino的TX引脚，接HM-10的RXD
 // 3. 定义LED引脚
#define LED_PIN 13 // 该引脚连接板载LED，无需外接

#define LED_RED 6//定义红色LED引脚
#define LED_GREEN 7//定义绿色引脚
// 4. 创建软串口对象
SoftwareSerial BluetoothSerial(BLUETOOTH_RX, BLUETOOTH_TX);
 void setup() {
  // 5. 初始化硬件串口，用于调试信息输出（波特率115200可在串口监视器看到信息）
  Serial.begin(115200);//不同波特率防止干扰否？
  Serial.println("Arduino Bluetooth LED Control Started!");
  // 6. 初始化软串口，与HM-10通信（HM-10默认波特率常为9600）
  BluetoothSerial.begin(9600);
  Serial.println("Bluetooth serial initialized at 9600 baud.");
  // 7. 设置LED引脚为输出模式，并初始化为熄灭状态
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
 }
  void loop() {
  // 8. 检查蓝牙串口是否有数据到来
  if (BluetoothSerial.available()) {
  // 读取手机发送过来的一个字符
  char receivedChar = BluetoothSerial.read();
  // 通过硬件串口将收到的字符打印到串口监视器，便于调试
  Serial.print("Received: ");
  Serial.println(receivedChar);
  // 9. 根据收到的字符控制LED
  if (receivedChar == '1') {
    digitalWrite(LED_PIN, HIGH); // 开灯
    BluetoothSerial.println("LED turned ON"); // 通过蓝牙向手机发送反馈
    Serial.println("LED turned ON");
    } else if (receivedChar == '4') {
      digitalWrite(LED_PIN, LOW); // 关灯
      BluetoothSerial.println("LED turned OFF"); //由蓝牙向手机发送反馈
      Serial.println("LED turned OFF");
    } 
     else if (receivedChar == '2') {
      digitalWrite(LED_RED, HIGH); // 关灯
      BluetoothSerial.println("LED(red) turned OFF"); //由蓝牙向手机发送反馈
      Serial.println("LED(red) turned OFF");
    } 
     else if (receivedChar == '5') {
      digitalWrite(LED_RED, LOW); // 关灯
      BluetoothSerial.println("LED(red) turned OFF"); //由蓝牙向手机发送反馈
      Serial.println("LED(red) turned OFF");
    } 
     else if (receivedChar == '3') {
      digitalWrite(LED_GREEN, HIGH); // 关灯
      BluetoothSerial.println("LED(green) turned OFF"); //由蓝牙向手机发送反馈
      Serial.println("LED(green) turned OFF");
    } 
     else if (receivedChar == '6') {
      digitalWrite(LED_GREEN, LOW); // 关灯
      BluetoothSerial.println("LED(green) turned OFF"); //由蓝牙向手机发送反馈
      Serial.println("LED(green) turned OFF");
    }else {
    // 如果收到未知指令，提示用户
    BluetoothSerial.println("Unknown command. Send '1' or '0'.");
    Serial.println("Unknown command received.");
    }
  }
  // 10. （可选）检查硬件串口（用于直接通过电脑控制LED，测试用）
  if (Serial.available()) {
    char cmd = Serial.read();
    BluetoothSerial.print("From Serial: ");
    BluetoothSerial.println(cmd); // 将电脑发送的指令转发给蓝牙，方便测试
  }
 }