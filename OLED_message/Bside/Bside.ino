#include <SoftwareSerial.h>
 #include <Adafruit_SSD1306.h>
 #include <Wire.h>
 //#include <U8g2lib.h> // U8g2 图形显示库，需单独安装
//U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);
 SoftwareSerial mySerial(3, 2); // TX=2, RX=3
 // OLED
 #define SCREEN_WIDTH 128
 #define SCREEN_HEIGHT 64
 Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
char sendText[64] = "BUT I DON'T,SORRY :(";
 char recvText[64] = "";
 unsigned short msgCount = 0;
 void setup() {
  Serial.begin(9600); // 硬串口做调试用
  mySerial.begin(9600); // 软串口与A通信
  // 初始化 OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;); // I2C地址可能是0x3D，停在这里
  }
  // 启动界面
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2); // 大号字体
  display.setCursor(0, 0);
  display.println(F("Arduino B")); // Arduino板，B端
  display.display();
  Serial.println("B Ready");
 }
  void loop() {
  // 周期性发送数据给B
  mySerial.println(sendText);
  Serial.print("B sent: ");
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
  Serial.print("B received: ");
  Serial.println(recvText);
  display.clearDisplay();
  // === 上半部分(黄色)显示标题 ===
  //display.setTextColor(SSD1306_YELLOW);
  display.setTextSize(1); // 大字体
  display.setCursor(0, 0);
  display.println(F("Arduino B")); // 大标题
  // === 下半部分(蓝色)显示编号和内容 ===
  //display.setTextColor(SSD1306_BLUE);
  display.setTextSize(1); // 普通字体
  display.setCursor(0, 24); // 从24像素处开始显示
  display.print(F("Msg#"));
  display.println(msgCount);
  if(msgCount %2==0)
  display.setTextColor(SSD1306_BLACK, SSD1306_WHITE);//反转底色
  else
  display.setTextColor(SSD1306_WHITE, SSD1306_BLACK); 
  display.setCursor(0, 40);
  display.println(recvText);
  display.setTextColor(SSD1306_WHITE, SSD1306_BLACK); //重置底色
  display.display();
  strcpy(recvText, "");
  delay(1500);
 }