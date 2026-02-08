/*
 * =====================================================
 * 大学生物联网入门项目：DHT11温湿度气象站2
 * =====================================================
 * 
 * 项目功能：采集DHT11温湿度数据，通过蓝牙HM-10发送给微信小程序
 * 硬件组成：Arduino UNO R3 + DHT11传感器 + HM-10蓝牙模块
 * 
 * 数据流程：
 * DHT11传感器 → Arduino读取 → 串口发送到HM-10 → 蓝牙传输 → 微信小程序
 * 
 * 作者：邮百工教学团队
 * 适用：大一学生物联网入门教学
 */

#include <DHT.h>
#include <SoftwareSerial.h>

// ========== 学生个人设置区域 ==========
// 重要：请修改下面的设备名称，避免与同班同学重复！
// 建议格式：SensorData_姓名 或 SensorData_学号后几位
#define DEVICE_NAME "SensorData_1688李文宣"  // 请修改这里！例如：SensorData_张三

// ========== 硬件引脚定义 ==========
#define DHT_PIN 2          // DHT11数据引脚连接到数字引脚2
#define DHT_TYPE DHT11     // 指定传感器类型为DHT11
#define BLUETOOTH_RX 10    // HM-10的TX连接到Arduino的数字引脚10
#define BLUETOOTH_TX 11    // HM-10的RX连接到Arduino的数字引脚11

// ========== 初始化硬件对象 ==========
DHT dht(DHT_PIN, DHT_TYPE);                    // 创建DHT11传感器对象
SoftwareSerial bluetooth(BLUETOOTH_RX, BLUETOOTH_TX);  // 创建蓝牙串口对象

// ========== 全局变量定义 ==========
float temperature = 0.0;    // 存储当前温度值（摄氏度）
float humidity = 0.0;       // 存储当前湿度值（百分比）
unsigned long lastSendTime = 0;  // 记录上次发送数据的时间
const unsigned long SEND_INTERVAL = 3000;  // 数据发送间隔：3秒

// =====================================================
//                    系统初始化
// =====================================================
void setup() {
  // 第一步：初始化串口通信（用于调试和查看运行状态）
  Serial.begin(9600);
  Serial.println("=================================");
  Serial.println("     气象站系统启动中...        ");
  Serial.println("=================================");
  Serial.print("📱 设备名称: ");
  Serial.println(DEVICE_NAME);
  Serial.println("⚠️  请确认设备名称不与同学重复！");
  Serial.println("=================================");
  
  // 第二步：初始化蓝牙通信
  bluetooth.begin(9600);  // HM-10默认波特率为9600
  Serial.println("✅ HM-10蓝牙模块初始化完成");
  
  // 第三步：配置HM-10蓝牙模块
  setupBluetoothModule();
  
  // 第四步：初始化DHT11温湿度传感器
  dht.begin();
  Serial.println("✅ DHT11传感器初始化完成");
  
  // 第五步：等待传感器稳定（DHT11需要启动时间）
  delay(2000);
  Serial.println("✅ 系统就绪，开始数据采集...");
  Serial.println("=================================");
}

// =====================================================
//                  蓝牙模块配置
// =====================================================
/**
 * 配置HM-10蓝牙模块
 * 功能说明：
 * 1. 设置模块为透传模式（数据直接转发，不需要特殊指令）
 * 2. 设置设备名称（避免学生设备混淆）
 * 3. 设置为从机模式（等待手机连接）
 */
void setupBluetoothModule() {
  Serial.println("🔧 开始配置HM-10蓝牙模块...");

  // 为了可靠：先确保模块稳定
  delay(500);

  // 说明：下面改为“发送→等待响应或超时”的机制，更健壮、可诊断
  // 步骤1：测试通信（期望收到“OK”）
  if (!sendATCommand("AT", "OK", 1000)) {
    Serial.println("   ❗ 通信测试失败，请检查HM-10接线(5V/GND/TXD→D10/RXD→D11)与供电");
  }

  // 步骤2：设置为透传模式（MODE0）
  // 透传模式：Arduino发送的数据将被HM-10原样转发到手机
  sendATCommand("AT+MODE0", "OK", 1000);

  // 步骤3：设置为从机模式（ROLE0）
  // 从机模式：等待手机主动连接
  sendATCommand("AT+ROLE0", "OK", 1000);

  // 步骤4：设置设备名称（便于学生识别自己的设备）
  {
    String setNameCmd = String("AT+NAME") + DEVICE_NAME;
    if (sendATCommand(setNameCmd, "OK", 1200)) {
      Serial.print("   📱 设备名已设置为: ");
      Serial.println(DEVICE_NAME);
    }
  }

  // 步骤5：重启模块使配置生效（部分固件返回“OK+RESET”，我们匹配“OK”子串即可）
  sendATCommand("AT+RESET", "OK", 2000);

  Serial.println("✅ HM-10配置完成");
}

/**
 * 读取并显示蓝牙模块的AT命令响应
 * 参数：commandName - 命令名称，用于显示
 */
// =====================================================
//              通用AT指令发送与响应校验
// =====================================================
/**
 * 向HM-10发送AT指令，并在给定超时内等待期望响应
 * 设计目的：替代“盲目delay”，显著提升配置的可靠性与可诊断性
 * 
 * 参数示例：
 * sendATCommand("AT", "OK", 1000);
 * sendATCommand("AT+ROLE0", "OK", 1000);
 * sendATCommand(String("AT+NAME")+DEVICE_NAME, "OK", 1200);
 */
bool sendATCommand(const String &command, const String &expectedResponse, unsigned long timeoutMs) {
  // 1) 确保SoftwareSerial正在监听
  bluetooth.listen();

  // 2) 清空接收缓冲，避免历史残留干扰
  while (bluetooth.available()) {
    bluetooth.read();
  }

  // 3) 发送指令（HM-10通常无需换行，这里使用print以兼容更多固件）
  Serial.print("   → 发送AT命令: ");
  Serial.println(command);
  bluetooth.print(command);

  // 4) 在超时内读取响应并匹配期望子串
  unsigned long start = millis();
  String response = "";
  bool matched = false;

  while (millis() - start < timeoutMs) {
    if (bluetooth.available()) {
      char c = static_cast<char>(bluetooth.read());
      response += c;
      if (response.indexOf(expectedResponse) >= 0) {
        matched = true;
        break;
      }
    }
  }

  response.trim();
  if (response.length() == 0) {
    Serial.println("   ← 模块响应: [无响应]");
  } else {
    Serial.print("   ← 模块响应: ");
    Serial.println(response);
  }

  if (matched) {
    Serial.println("   ✅ 指令执行成功");
  } else {
    Serial.println("   ❌ 指令执行失败或超时");
  }

  return matched;
}

// =====================================================
//                    主程序循环
// =====================================================
void loop() {
  unsigned long currentTime = millis();
  
  // 任务1：定期读取传感器数据
  if (currentTime - lastSendTime >= SEND_INTERVAL) {
    readSensorData();      // 读取DHT11数据
    sendSensorData();      // 通过蓝牙发送数据
    lastSendTime = currentTime;
  }
  
  // 任务2：处理来自手机的命令
  processBluetoothData();
  
  // 短暂延迟，避免CPU占用过高
  delay(100);
}

// =====================================================
//                   传感器数据处理
// =====================================================
/**
 * 读取DHT11传感器数据
 * 功能说明：
 * 1. 从DHT11读取温度和湿度
 * 2. 检查数据有效性
 * 3. 在串口输出调试信息
 */
void readSensorData() {
  // 从DHT11读取湿度值（百分比）
  humidity = dht.readHumidity();
  
  // 从DHT11读取温度值（摄氏度）
  temperature = dht.readTemperature();
  
  // 检查读取的数据是否有效
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("❌ 错误：无法从DHT11传感器读取数据！");
    // 如果读取失败，使用默认值避免程序崩溃
    if (isnan(humidity)) humidity = 0.0;
    if (isnan(temperature)) temperature = 0.0;
  } else {
    // 数据有效，在串口显示（便于学生观察）
    Serial.print("🌡️  温度: ");
    Serial.print(temperature);
    Serial.print("°C, 💧 湿度: ");
    Serial.print(humidity);
    Serial.println("%");
  }
}

/**
 * 通过蓝牙发送传感器数据
 * 数据格式：温度值,湿度值 （例如：29.7,65.0）
 * 
 * 为什么使用这种格式？
 * - 简单易解析：手机端只需按逗号分割
 * - 数据量小：减少蓝牙传输时间
 * - 兼容性好：文本格式，任何设备都能识别
 */
void sendSensorData() {
  // 构建数据包：温度值,湿度值（保留1位小数）
  String dataPacket = String(temperature, 1) + "," + String(humidity, 1);
  
  // 通过蓝牙串口发送给HM-10模块
  bluetooth.print(dataPacket);
  
  // 在串口显示发送的数据（便于调试）
  Serial.print("📡 蓝牙发送: ");
  Serial.println(dataPacket);
}

// =====================================================
//                  蓝牙通信处理
// =====================================================
/**
 * 处理来自手机的蓝牙数据
 * 功能说明：
 * 1. 检查是否有来自手机的命令
 * 2. 立即响应命令，发送最新的传感器数据
 * 
 * 常见命令：GET_DATA, READ, ? 等
 */
void processBluetoothData() {
  if (bluetooth.available()) {
    // 读取手机发送的命令
    String command = bluetooth.readString();
    command.trim();  // 先调用trim()修改字符串
    
    Serial.print("📱 收到手机命令: ");
    Serial.println(command);  // 然后再打印修改后的字符串
    
    // 不管收到什么命令，都立即发送最新数据
    readSensorData();  // 重新读取传感器
    sendSensorData();  // 立即发送数据
    
    // 为了确保手机能收到，再发送一次
    delay(100);
    sendSensorData();
  }
}