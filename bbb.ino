#include <WiFi.h>
#include <WiFiClient.h>
#include <ArduinoJson.h>

String comdata = "";
char myjson[250] = "";

// 网络通信控制标志
bool shouldCheckNetwork = false;
unsigned long lastNetworkCheck = 0;
const unsigned long networkCheckInterval = 5000;

// 引脚定义 一一对应硬件
int relay1 = 15;    
int relay2 = 4;   // ON2 → LED指示灯
int relay3 = 16;  // IN1 电机控制
int relay4 = 17;  // ENA 电机使能
int relay5 = 5;
int relay6 = 18;  // IN2 电机反向控制
int relay7 = 19;
int relay8 = 22;
int relay9 = 13;
int relay10 = 12;
int relay11 = 14;    
int relay12 = 27; 
int relay13 = 26;

// ========== 修改点1：对接电脑网络调试助手参数 ==========
const char *ssid = "CIAlab";        // 改成你自己WiFi名称
const char *password = "81234567";  // 改成你自己WiFi密码
const char* server_host = "47.113.229.47";// 电脑调试助手本地IP/"47.113.229.47";
const int server_port = 3007;       // 和调试助手端口保持3007

WiFiClient client;

void handleSerialCommand(String command);

void setup() {
  Serial.begin(9600);
  // 全部引脚设为输出
  pinMode(relay1, OUTPUT);
  pinMode(relay2, OUTPUT);
  pinMode(relay3, OUTPUT);
  pinMode(relay4, OUTPUT);
  pinMode(relay5, OUTPUT);
  pinMode(relay6, OUTPUT);
  pinMode(relay7, OUTPUT);
  pinMode(relay8, OUTPUT);
  pinMode(relay9, OUTPUT);
  pinMode(relay10, OUTPUT);
  pinMode(relay11, OUTPUT);
  pinMode(relay12, OUTPUT);
  pinMode(relay13, OUTPUT);

  // 上电全部低电平关闭
  digitalWrite(relay1, LOW);
  digitalWrite(relay2, LOW);
  digitalWrite(relay3, LOW);
  digitalWrite(relay4, LOW);
  digitalWrite(relay5, LOW);
  digitalWrite(relay6, LOW);
  digitalWrite(relay7, LOW);
  digitalWrite(relay8, LOW);
  digitalWrite(relay9, LOW);
  digitalWrite(relay10,LOW);
  digitalWrite(relay11,LOW);
  digitalWrite(relay12,LOW);
  digitalWrite(relay13,LOW);

  // WiFi初始化
  if (String(ssid) != "" && String(password) != "") {
    WiFi.begin(ssid, password);
    Serial.print("正在连接WiFi ");
    Serial.println(ssid);
    while (WiFi.status() != WL_CONNECTED) {
      delay(500);
      Serial.print(".");
    }
    Serial.println("\nWiFi连接成功");
    Serial.print("本机IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("WiFi参数为空，跳过联网功能");
  }
  
  Serial.println("\n===== 串口控制命令 =====");
  Serial.println("ON2  打开LED指示灯");
  Serial.println("OFF2 关闭LED指示灯");
  Serial.println("ON3  启动电机(自动开启ENA+IN1)");
  Serial.println("OFF3 停止电机(自动关闭ENA+IN1)");
  Serial.println("STATUS 查看所有IO状态");
  Serial.println("HELP   显示帮助");
  Serial.println("===========================");
}

void loop() {
  // 处理串口输入
  if (Serial.available() > 0) {
    String serialCommand = Serial.readStringUntil('\n');
    serialCommand.trim();
    handleSerialCommand(serialCommand);
    shouldCheckNetwork = true;
  }

  // 定时网络检测
  unsigned long currentMillis = millis();
  if (currentMillis - lastNetworkCheck >= networkCheckInterval) {
    shouldCheckNetwork = true;
    lastNetworkCheck = currentMillis;
  }

  if (shouldCheckNetwork && WiFi.status() == WL_CONNECTED && String(server_host)!="") {
    if (!client.connected()) {
      Serial.print("连接服务器 ");
      Serial.print(server_host);
      Serial.print(":");
      Serial.println(server_port);
      if (client.connect(server_host, server_port)) {
        Serial.println("服务器连接成功");
      } else {
        Serial.println("服务器连接失败");
        shouldCheckNetwork = false;
        return;
      }
    }
    client.print("ea6c0421-a541-4988-9805-411dcbb41e3c");
    delay(100);
    while (client.available()) {
      comdata += char(client.read());
      delay(5);
    }
    shouldCheckNetwork = false;
  }
  
  // 解析远程JSON指令
  if (comdata.length() > 0) {
    comdata.toCharArray(myjson, comdata.length() + 1);
    StaticJsonDocument<200> doc;
    DeserializationError error = deserializeJson(doc, myjson);
    if (error) {
      Serial.print("JSON解析错误: ");
      Serial.println(error.c_str());
      comdata = "";
      return;
    }
    int data = doc["data"];
    String command = doc["command"];

    // ========== 修改点2：新增远程一键启停电机指令 ==========
    if (command == "@!4powerOn#%") {
      digitalWrite(relay4, HIGH);
      Serial.println("电机使能ENA开启");
    } else if (command == "@!4powerOff#%") {
      digitalWrite(relay4, LOW);
      Serial.println("电机使能ENA关闭");
    } else if (command == "@motorStart#%") {
      // 远程一键启动电机，同时打开IN1+ENA
      digitalWrite(relay3, HIGH);
      digitalWrite(relay4, HIGH);
      Serial.println("远程指令：电机启动");
    } else if (command == "@motorStop#%") {
      // 远程一键停止电机，同时关闭IN1+ENA
      digitalWrite(relay3, LOW);
      digitalWrite(relay4, LOW);
      Serial.println("远程指令：电机停止");
    }

    switch (data) {
      case 1: digitalWrite(relay1, HIGH); Serial.println("设备1开启"); break;
      case 2: digitalWrite(relay1, LOW); Serial.println("设备1关闭"); break;
      case 3: digitalWrite(relay2, HIGH); Serial.println("LED设备2开启"); break;
      case 4: digitalWrite(relay2, LOW); Serial.println("LED设备2关闭"); break;
      case 5: digitalWrite(relay3, HIGH); Serial.println("IN1设备3开启"); break;
      case 6: digitalWrite(relay3, LOW); Serial.println("IN1设备3关闭"); break;
      case 7: digitalWrite(relay4, HIGH); Serial.println("ENA设备4开启"); break;
      case 8: digitalWrite(relay4, LOW); Serial.println("ENA设备4关闭"); break;
      case 9: digitalWrite(relay5, HIGH); Serial.println("设备5开启"); break;
      case 10:digitalWrite(relay5, LOW); Serial.println("设备5关闭"); break;
      case 11:digitalWrite(relay6, HIGH); Serial.println("IN2设备6开启"); break;
      case 12:digitalWrite(relay6, LOW); Serial.println("IN2设备6关闭"); break;
      case 13:digitalWrite(relay7, HIGH); Serial.println("设备7开启"); break;
      case 14:digitalWrite(relay7, LOW); Serial.println("设备7关闭"); break;
      case 15:digitalWrite(relay8, HIGH); Serial.println("设备8开启"); break;
      case 16:digitalWrite(relay8, LOW); Serial.println("设备8关闭"); break;
      case 17:digitalWrite(relay9, HIGH); Serial.println("设备9开启"); break;
      case 18:digitalWrite(relay9, LOW); Serial.println("设备9关闭"); break;
      case 19:digitalWrite(relay10,HIGH); Serial.println("设备10开启"); break;
      case 20:digitalWrite(relay10,LOW); Serial.println("设备10关闭"); break;
      case 21:digitalWrite(relay11,HIGH); Serial.println("设备11开启"); break;
      case 22:digitalWrite(relay11,LOW); Serial.println("设备11关闭"); break;
      case 23:digitalWrite(relay12,HIGH); Serial.println("设备12开启"); break;
      case 24:digitalWrite(relay12,LOW); Serial.println("设备12关闭"); break;
      case 25:digitalWrite(relay13,HIGH); Serial.println("设备13开启"); break;
      case 26:digitalWrite(relay13,LOW); Serial.println("设备13关闭"); break;
      default: Serial.println("未知远程指令"); break;
    }
    comdata = "";
  }
}

// 串口命令核心处理函数（实现ON2灯、ON3电机逻辑）
void handleSerialCommand(String command) {
  command.toUpperCase();
  shouldCheckNetwork = true;

  if (command == "HELP") {
    Serial.println("\n===== 串口控制命令 =====");
    Serial.println("ON2  打开LED指示灯");
    Serial.println("OFF2 关闭LED指示灯");
    Serial.println("ON3  启动电机(自动开启ENA+IN1)");
    Serial.println("OFF3 停止电机(自动关闭ENA+IN1)");
    Serial.println("STATUS 查看所有IO状态");
    Serial.println("HELP   显示帮助");
    Serial.println("===========================");
    return;
  }

  if (command == "STATUS") {
    Serial.println("\n===== IO当前状态 =====");
    Serial.print("设备1(GPIO15): "); Serial.println(digitalRead(relay1)?"开启":"关闭");
    Serial.print("设备2(LED GPIO4): "); Serial.println(digitalRead(relay2)?"点亮":"熄灭");
    Serial.print("设备3(IN1 GPIO16): "); Serial.println(digitalRead(relay3)?"高电平":"低电平");
    Serial.print("设备4(ENA GPIO17): "); Serial.println(digitalRead(relay4)?"使能开启":"使能关闭");
    Serial.print("设备6(IN2 GPIO18): "); Serial.println(digitalRead(relay6)?"高电平":"低电平");
    Serial.println("=======================\n");
    return;
  }

  // ========== 本地串口逻辑无改动 ==========
  // ON2：点亮LED（设备2 relay2=GPIO4）
  if (command == "ON2") {
    digitalWrite(relay2, HIGH);
    Serial.println("执行 ON2 → LED指示灯已点亮");
    return;
  }
  // OFF2：关闭LED
  if (command == "OFF2") {
    digitalWrite(relay2, LOW);
    Serial.println("执行 OFF2 → LED指示灯已熄灭");
    return;
  }
  // ON3：启动电机，同时打开IN1(relay3)+ENA(relay4)
  if (command == "ON3") {
    digitalWrite(relay3, HIGH); // IN1高
    digitalWrite(relay4, HIGH); // ENA使能
    Serial.println("执行 ON3 → IN1+ENA已打开，电机开始转动");
    return;
  }
  // OFF3：停止电机，同时关闭IN1+ENA
  if (command == "OFF3") {
    digitalWrite(relay3, LOW);
    digitalWrite(relay4, LOW);
    Serial.println("执行 OFF3 → IN1+ENA已关闭，电机停止转动");
    return;
  }

  // 原有通用ON/OFF逻辑（兼容其他设备1/4~13）
  if (!command.startsWith("ON") && !command.startsWith("OFF")) {
    Serial.println("无效命令，输入HELP查看指令");
    return;
  }
  int deviceNumber = 0;
  if (command.length() >= 3) {
    int splitIdx = command.startsWith("OFF") ? 3 : 2;
    deviceNumber = command.substring(splitIdx).toInt();
  }
  if (deviceNumber <1 || deviceNumber>13) {
    Serial.println("设备号范围1-13，输入HELP查看指令");
    return;
  }
  int relayPin = -1;
  switch(deviceNumber) {
    case 1: relayPin = relay1; break;
    case 2: relayPin = relay2; break;
    case 3: relayPin = relay3; break;
    case 4: relayPin = relay4; break;
    case 5: relayPin = relay5; break;
    case 6: relayPin = relay6; break;
    case 7: relayPin = relay7; break;
    case 8: relayPin = relay8; break;
    case 9: relayPin = relay9; break;
    case 10:relayPin = relay10; break;
    case 11:relayPin = relay11; break;
    case 12:relayPin = relay12; break;
    case 13:relayPin = relay13; break;
  }
  if (command.startsWith("ON")) {
    digitalWrite(relayPin, HIGH);
    Serial.print("通用指令 ON");Serial.print(deviceNumber);Serial.println(" → 设备开启");
  } else {
    digitalWrite(relayPin, LOW);
    Serial.print("通用指令 OFF");Serial.print(deviceNumber);Serial.println(" → 设备关闭");
  }
}