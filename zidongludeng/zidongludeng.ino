int threshold =3; 
void setup() {
   pinMode(A3,INPUT);
   Serial.begin(9600);    //设置串口波特率
   pinMode(10,OUTPUT);  //设置输出端口

}

void loop() {
  int ledState = digitalRead(10);
  int n = analogRead(A3);   //读取模拟口A3
    Serial.println(n);    //串口打印，输出n的值
    if (n>threshold )         //晚上光线暗，n值变大
        digitalWrite(10, HIGH);    //点亮路灯
    else
        digitalWrite(10, LOW);     //关闭路灯
    delay(200);

  // put your main code here, to run repeatedly:

}
