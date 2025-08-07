#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// OLED Configuration
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
bool oledConnected = false;

// Pin Configuration
const int soilSensor1 = 34;
const int soilSensor2 = 35;
const int rainSensor = 32;
const int relayPin = 25;
const int ledPin = 26; // ✅ LED Pin for real-time feedback

// WiFi Configuration
const char* ssid = "P'joyce";
const char* password = "Olara123#";

WebServer server(80);

// Global Variables
int soilVal1 = 0;
int soilVal2 = 0;
int rainVal = 0;
bool irrigationOn = false;

void setup() {
  Serial.begin(115200);
  
  // Initialize OLED with retry logic
  Wire.begin();
  delay(100);
  for (int i = 0; i < 3; i++) {
    if(display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
      oledConnected = true;
      display.clearDisplay();
      display.display();
      Serial.println("OLED initialized successfully");
      break;
    }
    delay(500);
    Serial.println("OLED initialization attempt failed, retrying...");
  }
  
  if (!oledConnected) {
    Serial.println("OLED failed to initialize, continuing without display");
  }

  // Initialize GPIO
  pinMode(relayPin, OUTPUT);
  digitalWrite(relayPin, LOW);

  pinMode(ledPin, OUTPUT);         // ✅ LED pin initialized
  digitalWrite(ledPin, LOW);       // ✅ Ensure LED is OFF at start

  // Start WiFi AP Mode
  Serial.println("\nStarting WiFi AP...");
  WiFi.mode(WIFI_AP);
  
  bool apStatus = WiFi.softAP(ssid, password);
  if (!apStatus) {
    Serial.println("AP FAILED TO START!");
    if (oledConnected) {
      display.clearDisplay();
      display.setTextSize(1);
      display.setTextColor(WHITE);
      display.setCursor(0, 0);
      display.println("AP FAILED!");
      display.println("Check Serial");
      display.display();
    }
    while(1);
  }

  Serial.println("\nWiFi AP Started Successfully");
  Serial.print("SSID: "); Serial.println(ssid);
  Serial.print("IP: "); Serial.println(WiFi.softAPIP());
  Serial.print("MAC: "); Serial.println(WiFi.softAPmacAddress());

  // Start web server with enhanced dashboard
  server.on("/", []() {
    String html = R"=====(<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Smart Irrigation Dashboard</title>
  <style>
    :root {
      --primary: #4a6fa5;
      --secondary: #166088;
      --accent: #4fc3f7;
      --success: #4caf50;
      --danger: #f44336;
      --warning: #ff9800;
      --light: #f8f9fa;
      --dark: #212529;
    }

    body {
      font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
      background: linear-gradient(135deg, #c3cfe2 0%, #f5f7fa 100%);
      margin: 0;
      padding: 0;
      min-height: 100vh;
      color: var(--dark);
    }

    .container {
      max-width: 1200px;
      margin: 0 auto;
      padding: 20px;
    }

    header {
      background: linear-gradient(to right, var(--primary), var(--secondary));
      color: white;
      padding: 20px;
      border-radius: 10px;
      margin-bottom: 30px;
      box-shadow: 0 4px 6px rgba(0, 0, 0, 0.1);
      text-align: center;
    }

    h1 {
      margin: 0;
      font-size: 2.5rem;
    }

    .ip-address {
      background-color: rgba(255, 255, 255, 0.2);
      padding: 8px 15px;
      border-radius: 20px;
      display: inline-block;
      margin-top: 10px;
      font-family: monospace;
    }

    .dashboard {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(300px, 1fr));
      gap: 20px;
    }

    .card {
      background-color: white;
      border-radius: 10px;
      padding: 20px;
      box-shadow: 0 4px 6px rgba(0, 0, 0, 0.1);
      transition: transform 0.3s ease;
    }

    .card:hover {
      transform: translateY(-5px);
    }

    .card-header {
      display: flex;
      justify-content: space-between;
      align-items: center;
      margin-bottom: 15px;
      padding-bottom: 10px;
      border-bottom: 1px solid #eee;
    }

    .card-title {
      font-size: 1.2rem;
      font-weight: 600;
      margin: 0;
      color: var(--secondary);
    }

    .card-icon {
      font-size: 1.5rem;
    }

    .sensor-value {
      font-size: 2.5rem;
      font-weight: bold;
      text-align: center;
      margin: 20px 0;
    }

    .moisture-bar {
      height: 20px;
      background-color: #e0e0e0;
      border-radius: 10px;
      overflow: hidden;
      margin: 15px 0;
    }

    .moisture-fill {
      height: 100%;
      background: linear-gradient(to right, #8bc34a, #4caf50);
      width: 0%;
      transition: width 0.5s ease;
    }

    .status {
      display: inline-block;
      padding: 5px 10px;
      border-radius: 20px;
      font-weight: bold;
      text-transform: uppercase;
      font-size: 0.8rem;
    }

    .status-on {
      background-color: var(--success);
      color: white;
    }

    .status-off {
      background-color: var(--danger);
      color: white;
    }

    .btn-group {
      display: flex;
      justify-content: space-between;
      margin-top: 20px;
    }

    .btn {
      border: none;
      padding: 12px 20px;
      border-radius: 5px;
      font-weight: bold;
      cursor: pointer;
      transition: all 0.3s ease;
      text-decoration: none;
      text-align: center;
    }

    .btn-on {
      background-color: var(--success);
      color: white;
      flex: 1;
      margin-right: 10px;
    }

    .btn-off {
      background-color: var(--danger);
      color: white;
      flex: 1;
    }

    .btn:hover {
      opacity: 0.9;
      transform: translateY(-2px);
    }

    .footer {
      text-align: center;
      margin-top: 40px;
      padding: 20px;
      color: #666;
    }

    @media (max-width: 768px) {
      .dashboard {
        grid-template-columns: 1fr;
      }
    }
  </style>
</head>
<body>
  <div class="container">
    <header>
      <h1>Smart Irrigation System</h1>
      <div class="ip-address">IP: )=====";
    html += WiFi.softAPIP().toString();
    html += R"=====(</div>
    </header>
    
    <div class="dashboard">
      <div class="card">
        <div class="card-header">
          <h2 class="card-title">Soil Sensor 1</h2>
          <div class="card-icon">🌱</div>
        </div>
        <div class="sensor-value">)=====";
    html += soilVal1;
    html += R"=====(</div>
        <div class="moisture-bar">
          <div class="moisture-fill" style="width: )=====";
    html += map(soilVal1, 0, 4095, 0, 100);
    html += R"=====(%;"></div>
        </div>
        <div>Dry <span style="float:right">Wet</span></div>
      </div>
      
      <div class="card">
        <div class="card-header">
          <h2 class="card-title">Soil Sensor 2</h2>
          <div class="card-icon">🌿</div>
        </div>
        <div class="sensor-value">)=====";
    html += soilVal2;
    html += R"=====(</div>
        <div class="moisture-bar">
          <div class="moisture-fill" style="width: )=====";
    html += map(soilVal2, 0, 4095, 0, 100);
    html += R"=====(%;"></div>
        </div>
        <div>Dry <span style="float:right">Wet</span></div>
      </div>
      
      <div class="card">
        <div class="card-header">
          <h2 class="card-title">Rain Sensor</h2>
          <div class="card-icon">🌧️</div>
        </div>
        <div class="sensor-value">)=====";
    html += rainVal;
    html += R"=====(</div>
        <div class="moisture-bar">
          <div class="moisture-fill" style="width: )=====";
    html += map(rainVal, 0, 4095, 0, 100);
    html += R"=====(%;"></div>
        </div>
        <div>No Rain <span style="float:right">Rain</span></div>
      </div>
      
      <div class="card">
        <div class="card-header">
          <h2 class="card-title">Irrigation Status</h2>
          <div class="card-icon">💧</div>
        </div>
        <div style="text-align: center; margin: 30px 0;">
          <span class="status )=====";
    html += irrigationOn ? "status-on" : "status-off";
    html += R"=====(">)=====";
    html += irrigationOn ? "ON" : "OFF";
    html += R"=====(</span>
        </div>
        <div class="btn-group">
          <a href="/on" class="btn btn-on">Turn ON</a>
          <a href="/off" class="btn btn-off">Turn OFF</a>
        </div>
      </div>
    </div>
    
    <div class="footer">
      <p>Smart Irrigation System &copy; 2025 | Refresh page to update values</p>
    </div>
  </div>

  <script>
    setTimeout(function() {
      location.reload();
    }, 5000);
  </script>
</body>
</html>
)=====";
    server.send(200, "text/html", html);
  });

  server.on("/on", []() {
    digitalWrite(relayPin, HIGH);
    irrigationOn = true;
    digitalWrite(ledPin, irrigationOn ? HIGH : LOW);
    server.sendHeader("Location", "/");
    server.send(303);
  });

  server.on("/off", []() {
    digitalWrite(relayPin, LOW);
    irrigationOn = false;
    digitalWrite(ledPin, irrigationOn ? HIGH : LOW);
    server.sendHeader("Location", "/");
    server.send(303);
  });

  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();

  soilVal1 = analogRead(soilSensor1);
  soilVal2 = analogRead(soilSensor2);
  rainVal = analogRead(rainSensor);

  if (rainVal < 2000) {
    digitalWrite(relayPin, LOW);
    irrigationOn = false;
    digitalWrite(ledPin, irrigationOn ? HIGH : LOW);
  } else if ((soilVal1 > 3000 || soilVal2 > 3000) && !irrigationOn) {
    digitalWrite(relayPin, HIGH);
    irrigationOn = true;
    digitalWrite(ledPin, irrigationOn ? HIGH : LOW);
  } else if ((soilVal1 < 2500 && soilVal2 < 2500) && irrigationOn) {
    digitalWrite(relayPin, LOW);
    irrigationOn = false;
    digitalWrite(ledPin, irrigationOn ? HIGH : LOW);
  }

  delay(2000);
}
