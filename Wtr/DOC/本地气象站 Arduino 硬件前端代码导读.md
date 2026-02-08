## 本地气象站 Arduino 硬件前端代码导读

### 文档目的
面向大一学生，帮助快速读懂`Arduino/WeatherStation/WeatherStation.ino`：了解引脚映射、启动配置、数据格式、非阻塞时序，以及与微信小程序的协作关系。

## 1. 项目位置与文件
```
Arduino/
  └── WeatherStation/
      └── WeatherStation.ino   // 本导读覆盖的核心固件
```

## 2. 硬件引脚与连接

### 2.1 引脚映射（与接线图一致）
- **DHT11 DATA → Arduino D2**
- **HM-10 TXD → Arduino D10**（软件串口 RX）
- **HM-10 RXD → Arduino D11**（软件串口 TX）
- **VCC → 5V，GND → GND**

代码中的宏：
- `#define DHT_PIN 2`
- `#define BLUETOOTH_RX 10`
- `#define BLUETOOTH_TX 11`

设备名建议：
- `#define DEVICE_NAME "SensorData_学号或姓名"`（避免课堂名称冲突）

### 2.2 核心对象
- `DHT dht(DHT_PIN, DHT11)`
- `SoftwareSerial bluetooth(BLUETOOTH_RX, BLUETOOTH_TX)`

## 3. 代码总体结构

- 全局数据：`temperature`、`humidity`、`lastSendTime`、`SEND_INTERVAL=3000ms`
- 初始化：`setup()` → 串口 → 蓝牙串口 → HM-10 AT配置 → DHT11 → 传感器稳定
- 主循环：`loop()` → 每3秒采集发送 → 随时响应手机命令
- 蓝牙配置：`setupBluetoothModule()`（基于`sendATCommand()`的“发送-校验-超时”机制）
- 传感器与发送：`readSensorData()` + `sendSensorData()`
- 命令响应：`processBluetoothData()`（收到任意命令即刻回发数据，冗余发送2次）

## 4. 启动与运行流程

### 4.1 启动阶段（简图）
```mermaid
sequenceDiagram
  participant A as Arduino
  participant H as HM-10
  participant D as DHT11

  A->>A: Serial.begin(9600)
  A->>A: bluetooth.begin(9600)
  A->>H: setupBluetoothModule()
  Note right of A: sendATCommand 发送并校验：AT → MODE0 → ROLE0 → NAME → RESET
  H-->>A: OK / OK+RESET
  A->>D: dht.begin()
  A->>A: delay(2000) 传感器稳定
  A-->>A: 系统就绪
```

### 4.2 运行阶段（循环）
```mermaid
sequenceDiagram
  participant A as Arduino
  participant D as DHT11
  participant H as HM-10
  participant M as 手机(小程序)

  loop 每3秒（millis 非阻塞）
    A->>D: readHumidity()/readTemperature()
    D-->>A: 湿度/温度
    A->>A: isnan 校验(失败置 0.0)
    A->>H: 串口发送 "温度,湿度"
    H-->>M: BLE Notify FFE1("温度,湿度")
  end

  opt 手机发送任意命令
    M->>H: 写入 FFE1（任意命令）
    H->>A: 串口透传命令
    A->>D: 立即读取
    A->>H: sendSensorData()
    H-->>M: BLE Notify FFE1("温度,湿度")
    A->>H: delay(100)sendSensorData()
    H-->>M: BLE Notify FFE1("温度,湿度")（冗余一次）
  end
```

- **setup()**的详细运行逻辑

```mermaid
flowchart TD
  %% 总览：基于“发送-响应校验-超时”的AT配置机制

  subgraph Setup[setup阶段]
    A1[初始化软件串口<br/>bluetooth.begin9600]
    A2[定义AT命令序列<br/>AT, AT+MODE0, AT+ROLE0,<br/>AT+NAME+DEVICE_NAME, 可选AT+BAUDx, AT+RESET]
    A1 --> A2
    A3[依次调用 sendATCommand-cmd, expected, timeout]
    A2 --> A3

    A4{当前cmd是AT+BAUD且返回成功?}
    A3 --> A4
    A4 -- 是 --> A5[依据新波特率<br/>bluetooth.begin新波特率]
    A4 -- 否 --> A6[继续下一条AT命令]
    A5 --> A6

    A6 --> A7[全部执行后进入正常工作]
  end

  %% 详细：sendATCommand 内部机制
  subgraph Func[sendATCommand-command, expectedResponse, timeoutMs]
    F1[bluetooth.listen<br/>保证监听RX]
    F2[清空接收缓冲<br/>while-available read]
    F3[串口打印“→ 发送AT命令: command”]
    F4[bluetooth.print-command<br/>发送AT指令]
    F5{在timeout内循环读取<br/>累积response，是否包含expectedResponse?}
    F1 --> F2 --> F3 --> F4 --> F5
    F5 -- 是 --> F6[匹配成功<br/>串口打印“模块响应: .../✅ 成功”<br/>return true]
    F5 -- 超时/未匹配 --> F7[匹配失败<br/>串口打印“模块响应: 无/不含OK/❌ 失败或超时”<br/>return false]
  end

  %% 关联说明（逻辑调用关系）
  A3 -. 调用 .-> Func
```
- **sendATCommand(cmd, expected, timeout)**的运行逻辑

```mermaid
flowchart TD
  S[开始] --> L[bluetooth.listen 启用监听]
  L --> C[清空接收缓冲<br/>while-available<br/>bluetooth.read]
  C --> P[串口打印:<br/>“→ 发送AT命令: command”]
  P --> B[bluetooth<br/>print-command<br/>发送指令]
  B --> W{在超时内?}
  W -->|有数据| R[读取1字节<br/>拼接到 response]
  R --> E{response 是否包含<br/>expectedResponse?}
  E -->|是| OK[串口打印: “模块响应... / ✅ 成功”]--> T[return true]
  E -->|否| W
  W -->|超时| TO[串口打印:<br/>“模块响应 无/不含OK<br/>/ ❌ 失败或超时”] --> F[return false]
```

## 5. 关键函数导读（做什么、为什么、用法）

- **setup()**
  - 做什么：初始化串口、蓝牙、HM-10、DHT11、稳定等待
  - 为什么：确保通信与传感器准备就绪
- **setupBluetoothModule()**
  - 做什么：按序发送AT指令设置HM-10
  - 为什么：进入透传模式（MODE0）与从机角色（ROLE0），设置设备名
  - 关键：使用`sendATCommand(cmd, expected, timeout)`做“发送-响应校验-超时”，更稳更可诊断
- **sendATCommand(cmd, expected, timeout)**
  - 做什么：清空缓冲→发送→在超时内累积响应→匹配`expected`
  - 输出：串口打印“发送的指令、收到的响应、成功/失败/超时”
- **loop()**
  - 做什么：每3秒采集并发送；每次循环检查是否收到手机命令
  - 为什么：非阻塞逻辑保证兼顾“定时任务”和“即时交互”
- **readSensorData()**
  - 做什么：读湿度与温度，`isnan()`校验
  - 为什么：DHT11读数可能失败；失败时置0.0保障稳定
- **sendSensorData()**
  - 做什么：发送CSV文本`"温度,湿度"`（各1位小数）
  - 为什么：小程序端解析简单、带宽小、教学友好
- **processBluetoothData()**
  - 做什么：手机发来任意命令，立即读取并回发两次（间隔100ms）
  - 为什么：课堂环境下提高“到达概率”，给学生“刷新”更即时的体验

## 6. HM-10 AT 配置（可靠性设计）

- 配置目标：
  - **MODE0**（透传）、**ROLE0**（从机）、**NAME**（便于识别）、**RESET**（生效）
- 推荐顺序与期望响应：
  - `AT` → `OK`
  - `AT+MODE0` → `OK`
  - `AT+ROLE0` → `OK`
  - `AT+NAME<SensorData_XX>` → `OK`
  - `AT+RESET` → `OK`或`OK+RESET`
- 设计优势：
  - 不靠“盲目delay”，而是“**发送-响应校验-超时**”，配置过程可观测、可诊断、成功率高

## 7. 数据格式与协议

- **方向**：Arduino → HM-10 → BLE → 小程序
- **载荷**：纯文本 CSV 字符串
- **格式**：`温度,湿度`（各保留1位小数）
- **示例**：`25.2,60.0`
- **为何CSV**：
  - 简洁易读、带宽小（< 20字节）
  - 小程序解析只需`split(',') + parseFloat`
  - 跨平台/跨语言友好，教学上更容易理解

## 8. 非阻塞时序与稳定性

- **为什么用millis()而非delay()**
  - millis()不阻塞，可一边定时采集发送，一边处理手机命令
  - 定时准确、易扩展多任务（如心跳、状态检查）
- **3秒间隔的理由**
  - DHT11每次采样耗时较久；3秒平衡“实时性/功耗/稳定性”
- **课堂稳定性**
  - `isnan()`容错：失败置0.0避免崩溃
  - 9600波特率：UNO+SoftwareSerial最稳，课堂不建议提高
  - 即时命令回发：冗余两次，增强“看到响应”的确定性

## 9. 串口调试输出（期望与排错）

- 启动期望：
  - “气象站系统启动中… / HM-10配置完成 / DHT11传感器初始化完成”
  - AT配置过程：可看到“→ 发送AT命令… ← 模块响应… ✅ 指令执行成功”
- 运行期望：
  - “🌡️ 温度: X.X°C, 💧 湿度: Y.Y%”
  - “📡 蓝牙发送: X.X,Y.Y”
- 命令期望：
  - “📱 收到手机命令: …”后立刻回发两次数据
- 常见问题排查：
  - 无“OK”：检查TX/RX接反、5V/GND、电源稳定
  - 湿度/温度一直0.0：DHT11连线或供电；等待初始化稳定
  - 小程序搜不到：HM-10 LED需闪烁；设备名含SensorData/HMSoft/HM-10等关键词
  - 刚断开就搜不到：等待1~3秒广播恢复

## 10. 与小程序协作要点

- **数据通道**：HM-10的FFE1通知；小程序工具层（utils/bluetooth.js）优先匹配FFE1
- **解析契约**：小程序端按CSV两字段解析，并做范围校验（温度-40~80，湿度0~100）
- **搜索稳态**：断开后再次搜索需等待广播恢复；小程序已在搜索前清理监听并延时重启扫描

## 11. 扩展练习（建议）

- **增加字段**：如“光照/气压”，扩展为`温度,湿度,光照`；小程序解析同步扩展
- **命令集**：`GET_DATA`/`SET_INTERVAL,ms` 等，练习简单协议设计
- **心跳帧**：每30秒发送`HB,<ms>`，便于端到端保活观察
- **统计与告警**：统计失败次数/重试次数，串口打印→定位问题

## 12. 术语表（入门版）

- **BLE**：低功耗蓝牙
- **GATT/FFE1**：BLE服务/特征值，HM-10默认数据通道
- **SoftwareSerial**：Arduino上用软件模拟的串口（UNO仅1个硬件串口）
- **CSV**：逗号分隔文本格式
- **NaN**：Not a Number，读数失败标志

---
编写时间：2025年  
适用对象：大一学生物联网入门项目  
建议用时：15分钟阅读 + 20分钟跟读代码 + 20分钟联调