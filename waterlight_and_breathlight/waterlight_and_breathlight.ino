#include <MsTimer2.h>
// 流水灯，三个单色LED的端口
#define LED0 3
#define LED1 5
#define LED2 6
// 呼吸灯，LED负极接端口5
#define R_LED 6
unsigned tick = 0;
void setup() {
  pinMode(LED0, OUTPUT); 
  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT); 
  // 每隔500ms产生一次中断
  //MsTimer2::set(500, WaterLED);
  //MsTimer2::start(); //启动定时器
}
//void WaterLED() { //流水灯函数，中断服务程序
  //digitalWrite(LED0, tick % 3 == 0 ? HIGH : LOW);
  //digitalWrite(LED1, tick % 3 == 1 ? HIGH : LOW);
  //digitalWrite(LED2, tick % 3 == 2 ? HIGH : LOW);
  //tick++;
//}

//主循环实现呼吸灯，流水灯由中断服务程序实现
void loop() {
  analogWrite(LED0, 127+127*sin(0.0013*millis())); 
  
  analogWrite(LED1, 127+127*sin(0.0013*millis()+100)); 
  
  analogWrite(LED2, 127+127*sin(0.0013*millis()+200)); 
  delay(35); 
}