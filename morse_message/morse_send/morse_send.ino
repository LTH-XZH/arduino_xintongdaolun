 const int ledPin = 9;
 void setup() {
  pinMode(ledPin, OUTPUT);
  Serial.begin(9600);
  Serial.println("发送端程序启动完成,倒计时5秒...");
  for (int i = 5; i > 0; i--) {
    Serial.println(i);
    delay(1000);
  }
  Serial.println("请输入您想传送的信息");
 }
 void loop() {
  String msg = Serial.readString();
  if(msg != 0){
    Serial.println("开始发送...");
    sendWord(msg);
    Serial.println("发送完成");
  }
  delay(1500); //延迟1.5秒重新发送
}
 void sendWord(String word) { //发送一个字符串
  for (int i = 0; i < word.length(); i++) {
    sendMorseLetter(word[i]);
    delay(600); // 字符间隔,3倍点的时长
  }
 }
 void sendMorseLetter(char c) { //发送一个字符的摩尔斯码
  String morse = getMorse(c);
  Serial.print(c); Serial.print(" -> ");
  Serial.println(morse);
  for (int i = 0; i < morse.length(); i++) {
    if (morse[i] == '.') {
      sendDot();
      delay(300);}
    else if (morse[i] == '-') {
      sendDash();
      delay(300);} // 点划间隔,1倍点的时长
    else if (morse[i] == ' '){
      delay(1000);
    }
  }
 }
 void sendDot() {
  digitalWrite(ledPin, HIGH);
  delay(200); // 点 200ms
  digitalWrite(ledPin, LOW);
 }
 void sendDash() {
  digitalWrite(ledPin, HIGH);
  delay(600); // 划 600ms,3倍点的时长
  digitalWrite(ledPin, LOW);
 }
 String getMorse(char c) {
  switch (tolower(c)) {
    case 'a': return ".-";
    case 'b': return "-...";
    case 'c': return "-.-.";
    case 'd': return "-..";
    case 'e': return ".";
    case 'f': return "..-.";
    case 'g': return "--.";
    case 'h': return "....";
    case 'i': return "..";
    case 'j': return ".---";
    case 'k': return "-.-";
    case 'l': return ".-..";
    case 'm': return "--";
    case 'n': return "-.";
    case 'o': return "---";
    case 'p': return ".--.";
    case 'q': return "--.-";
    case 'r': return ".-.";
    case 's': return "...";
    case 't': return "-";
    case 'u': return "..-";
    case 'v': return "...-";
    case 'w': return ".--";
    case 'x': return "-..-";
    case 'y': return "-.--";
    case 'z': return "--..";
    case ' ': return "..--.-";
    default: return "";
  }
 }