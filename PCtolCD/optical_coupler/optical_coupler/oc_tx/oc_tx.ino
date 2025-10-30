// === 可见光通信 发送端 ===
const int ledPin = 9;

void setup() {
  pinMode(ledPin, OUTPUT);
  Serial.begin(9600);
  Serial.println("发送端程序启动完成,倒计时5秒...");
  for (int i = 5; i > 0; i--) {
    Serial.println(i);
    delay(1000);
  }
}

void loop() {
  Serial.println("开始发送“beiyou”的摩尔斯码...");
  sendWord("beiyou");
  Serial.println("发送完成");
  delay(1500); //延迟1.5秒重新发送
}

void sendWord(String word) {    //发送一个字符串
  for (int i = 0; i < word.length(); i++) {
    sendMorseLetter(word[i]);
    delay(600);    // 字符间隔,3倍点的时长
  }
}

void sendMorseLetter(char c) {   //发送一个字符的摩尔斯码
  String morse = getMorse(c);
  Serial.print(c); Serial.print(" -> ");
  Serial.println(morse);

  for (int i = 0; i < morse.length(); i++) {
    if (morse[i] == '.') sendDot();
    else if (morse[i] == '-') sendDash();
    delay(300); // 点划间隔,1倍点的时长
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
    case 'b': return "-...";
    case 'e': return ".";
    case 'i': return "..";
    case 'y': return "-.--";
    case 'o': return "---";
    case 'u': return "..-";
    default: return "";
  }
}
