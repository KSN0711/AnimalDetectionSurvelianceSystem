/*
 * ESP32-CAM Animal Detection with HTTP Upload
 * Fixed Version - All Errors Corrected
 * 
 * Hardware:
 * - ESP32-CAM (AI Thinker)
 * - PIR Sensor on GPIO 13
 * - Python server running detector.py
 * 
 * Author: Fixed Version
 * Date: 2025
 */

#include "esp_camera.h"
#include <WiFi.h>
#include <HTTPClient.h>

// ==================== CONFIGURATION ====================

// Wi-Fi Credentials
const char* ssid = "APPUKUTTAN";
const char* password = "hypromazz";

// Python Server Configuration
const char* serverIp = "10.85.40.3"; 
const int serverPort = 5000;
const char* serverPath = "/detect";

// Hardware Configuration
#define PIR_SENSOR_PIN 13
#define FLASH_LED_PIN 4        // Built-in flash LED

// Detection Settings
unsigned long lastDetectionTime = 0;
const long detectionInterval = 10000; // 10 seconds between captures

// ==================== CAMERA PIN DEFINITIONS ====================
// AI Thinker ESP32-CAM Standard Pins

#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27

#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5

#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

// ==================== FUNCTION PROTOTYPES ====================

void initCamera();
void sendPhoto();
void blinkLED(int times);

// ==================== SETUP ====================

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n\n================================");
  Serial.println("ESP32-CAM Animal Detection System");
  Serial.println("================================\n");
  
  // Setup PIR sensor
  pinMode(PIR_SENSOR_PIN, INPUT);
  pinMode(FLASH_LED_PIN, OUTPUT);
  digitalWrite(FLASH_LED_PIN, LOW);
  
  // Connect to Wi-Fi
  Serial.println("Connecting to WiFi...");
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✓ WiFi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
    Serial.print("Signal strength: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
  } else {
    Serial.println("\n✗ WiFi connection FAILED!");
    Serial.println("Check SSID and password, then restart.");
    while(1) { delay(1000); }
  }
  
  // Initialize camera
  initCamera();
  
  blinkLED(3);
  Serial.println("\n>>> System Ready - Monitoring for motion <<<\n");
}

// ==================== MAIN LOOP ====================

void loop() {
  // Check PIR sensor for motion
  if (digitalRead(PIR_SENSOR_PIN) == HIGH) {
    unsigned long currentTime = millis();
    
    // Check cooldown period
    if (currentTime - lastDetectionTime > detectionInterval) {
      Serial.println("\n!!! MOTION DETECTED !!!");
      digitalWrite(FLASH_LED_PIN, HIGH);
      
      lastDetectionTime = currentTime;
      sendPhoto();
      
      digitalWrite(FLASH_LED_PIN, LOW);
      Serial.println("Detection cycle complete\n");
    } else {
      Serial.println("Motion detected but in cooldown period");
    }
  }
  
  delay(100);
}

// ==================== CAMERA INITIALIZATION ====================

void initCamera() {
  Serial.println("Initializing camera...");
  
  camera_config_t config;
  
  // Core configuration
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.fb_count = 1;
  
  // Pin mapping
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  
  // Image settings
  config.frame_size = FRAMESIZE_VGA;  // 640x480
  config.jpeg_quality = 12;           // 0-63, lower = better quality
  
  // Initialize
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("✗ Camera init FAILED: 0x%x\n", err);
    Serial.println("Troubleshooting:");
    Serial.println("1. Check camera ribbon cable");
    Serial.println("2. Verify 3.3V power supply (500mA+)");
    Serial.println("3. Try GPIO 0 to GND, then reset");
    while(1) { blinkLED(10); delay(1000); }
  }
  
  // Camera settings
  sensor_t *s = esp_camera_sensor_get();
  s->set_brightness(s, 0);
  s->set_contrast(s, 0);
  s->set_saturation(s, 0);
  s->set_vflip(s, 1);      // Flip vertically
  s->set_hmirror(s, 1);    // Mirror horizontally
  s->set_whitebal(s, 1);   // Enable white balance
  s->set_awb_gain(s, 1);   // Auto white balance gain
  s->set_exposure_ctrl(s, 1); // Auto exposure
  
  Serial.println("✓ Camera initialized successfully!");
}

// ==================== SEND PHOTO VIA HTTP ====================

void sendPhoto() {
  Serial.println("Capturing image...");
  
  // ✅ FIXED: Use correct function name
  camera_fb_t *fb = esp_camera_fb_get();
  
  if (!fb) {
    Serial.println("✗ Camera capture failed!");
    return;
  }
  
  Serial.printf("✓ Image captured: %d bytes\n", fb->len);
  
  // Check WiFi connection
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("✗ WiFi disconnected! Reconnecting...");
    WiFi.reconnect();
    delay(5000);
    
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("✗ WiFi reconnection failed!");
      esp_camera_fb_return(fb);
      return;
    }
  }
  
  HTTPClient http;
  
  // Build server URL
  String serverUrl = "http://" + String(serverIp) + ":" + 
                     String(serverPort) + String(serverPath);
  
  Serial.println("Connecting to: " + serverUrl);
  
  if (!http.begin(serverUrl)) {
    Serial.println("✗ HTTP begin failed!");
    esp_camera_fb_return(fb);
    return;
  }
  
  // ✅ FIXED: Create complete multipart payload in memory
  String boundary = "----WebKitFormBoundary7MA4YWxkTrZu0gW";
  
  // Build the complete body
  String bodyStart = "--" + boundary + "\r\n";
  bodyStart += "Content-Disposition: form-data; name=\"image\"; filename=\"capture.jpg\"\r\n";
  bodyStart += "Content-Type: image/jpeg\r\n\r\n";
  
  String bodyEnd = "\r\n--" + boundary + "--\r\n";
  
  // Calculate total size
  int totalSize = bodyStart.length() + fb->len + bodyEnd.length();
  
  // Allocate buffer for complete payload
  uint8_t *payload = (uint8_t*)malloc(totalSize);
  if (!payload) {
    Serial.println("✗ Memory allocation failed!");
    http.end();
    esp_camera_fb_return(fb);
    return;
  }
  
  // Assemble complete payload
  memcpy(payload, bodyStart.c_str(), bodyStart.length());
  memcpy(payload + bodyStart.length(), fb->buf, fb->len);
  memcpy(payload + bodyStart.length() + fb->len, bodyEnd.c_str(), bodyEnd.length());
  
  // Set headers
  http.addHeader("Content-Type", "multipart/form-data; boundary=" + boundary);
  http.addHeader("Content-Length", String(totalSize));
  
  Serial.println("Uploading image to server...");
  
  // ✅ FIXED: Send complete payload in ONE POST request
  int httpCode = http.POST(payload, totalSize);
  
  // Free allocated memory
  free(payload);
  esp_camera_fb_return(fb);
  
  // Handle response
  if (httpCode > 0) {
    Serial.printf("✓ HTTP Response code: %d\n", httpCode);
    
    if (httpCode == HTTP_CODE_OK || httpCode == HTTP_CODE_MOVED_PERMANENTLY) {
      String response = http.getString();
      Serial.println("Server Response:");
      Serial.println(response);
    }
  } else {
    Serial.printf("✗ HTTP POST failed: %s\n", http.errorToString(httpCode).c_str());
    Serial.println("Troubleshooting:");
    Serial.println("1. Check if Python server is running");
    Serial.println("2. Verify server IP and port");
    Serial.println("3. Check firewall settings");
  }
  
  http.end();
}

// ==================== UTILITY: BLINK LED ====================

void blinkLED(int times) {
  for (int i = 0; i < times; i++) {
    digitalWrite(FLASH_LED_PIN, HIGH);
    delay(200);
    digitalWrite(FLASH_LED_PIN, LOW);
    delay(200);
  }
}