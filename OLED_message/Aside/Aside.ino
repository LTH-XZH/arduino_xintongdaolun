 #include <SoftwareSerial.h>
 #include <Adafruit_SSD1306.h>
 #include <Wire.h>
 SoftwareSerial mySerial(3, 2); // TX=2, RX=3
 // OLED
 #define SCREEN_WIDTH 128
 #define SCREEN_HEIGHT 64
 Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
 char sendText[64] = "MISS YOU!(T_T)";
 char recvText[64] = "";
 unsigned short msgCount = 0;
 void setup() {
  //u8g2.begin();
  Serial.begin(9600); // 硬串口做调试用
  mySerial.begin(9600); // 软串口与B通信
  // 初始化 OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;); // I2C地址可能是0x3D，停在这里
  }
  // 启动界面
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2); // 大号字体
  display.setCursor(0, 0);
  display.println(F("Arduino A")); // Arduino板，A端
  display.display();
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
  display.clearDisplay();
  // === 上半部分(黄色)显示标题 ===
  display.setTextSize(1); // 大字体
  display.setCursor(0, 0);
  display.println(F("Arduino A")); // 大标题
  // === 下半部分(蓝色)显示编号和内容 ===
  //display.setTextColor(SSD1306_BLUE);
  display.setTextSize(1); // 普通字体
  display.setCursor(0, 24); // 从24像素处开始显示
  display.print(F("Msg#"));
  display.println(msgCount);
  display.setCursor(0, 40);
  if(msgCount %2==0)
  display.setTextColor(SSD1306_BLACK, SSD1306_WHITE);
  else
  display.setTextColor(SSD1306_WHITE, SSD1306_BLACK);
  display.println(recvText);
  display.setTextColor(SSD1306_WHITE, SSD1306_BLACK);
  display.display();
  strcpy(recvText, "");
  delay(1500);
 }