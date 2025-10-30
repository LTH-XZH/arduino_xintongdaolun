//A端
 #include <SoftwareSerial.h>
 #include <Wire.h>
 // SoftSerial A端，TX=2, RX=3
 SoftwareSerial mySerial(3, 2); // RX, TX
 char sendText[64] = "Hello B";
 char recvText[64] = "";
 unsigned short msgCount = 0;
 void setup() {
 Serial.begin(9600); // 硬串口做调试用
mySerial.begin(9600); // 软串口与B通信
Serial.println("A Ready");
 }
 void loop() {
// 周期性发送数据给B
 mySerial.println(sendText);
 Serial.print("A sent: ");
 Serial.println(sendText);
 int idx = 0;
 // 如果收到B的数据
while (mySerial.available()) {
 if(!idx) msgCount++;
 char c = mySerial.read();
 recvText[idx++] = c;
 if (c == '\n') break;
 }
 Serial.print("Message Count: ");
 Serial.println(msgCount);
 Serial.print("A received: ");
 Serial.println(recvText);
 strcpy(recvText, "");
 delay(2000);
 }