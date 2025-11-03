# AnimalDetectionSurveillanceSystem
ESP32-CAM & MediaPipe Animal Detection System
This project combines an ESP32-CAM with a Python server to create a motion-activated animal detection system. When the PIR sensor detects motion, the ESP32-CAM captures a photo and sends it to a Flask server. The server uses MediaPipe (TensorFlow Lite) for object detection. If a target animal (or person) is identified, the server sends an alert with the annotated image to a Telegram chat.

How It Works

Motion Detection: A PIR sensor connected to the ESP32-CAM (on GPIO 13 ) detects motion.



Capture & Upload: The ESP32-CAM wakes from a 10-second cooldown , turns on its flash , captures a VGA-resolution photo , and uploads it via HTTP POST to the Python server's /detect endpoint.





Analysis: The Flask server receives the image and processes it using the MediaPipe efficientdet_lite0.tflite model.

Filtering: The server checks the detection results against a list of TARGET_LABELS (e.g., 'dog', 'cat', 'bird', 'person').

Notification:

If a target is found: The server draws a bounding box on the image, saves it, and sends a "🚨 ANIMAL ALERT!" notification with the image to your specified Telegram chat.


If no target is found: The server prints a message to its console and returns a 200 "Motion detected but no target found" response. The ESP32-CAM receives this and returns to monitoring.

Hardware Required
ESP32-CAM (AI-Thinker model is assumed by the pin configuration)

PIR Motion Sensor (e.g., HC-SR501)

FTDI Programmer (e.g., FT232RL, for uploading the sketch to the ESP32-CAM)

5V Power Supply (A stable power supply is crucial for the ESP32-CAM and PIR)

Jumper Wires

Computer or Raspberry Pi: To run the Python Flask server 24/7.

Wiring
1. ESP32-CAM to PIR Sensor
PIR Sensor	ESP32-CAM
VCC	5V
GND	GND
OUT	
GPIO 13 [cite: 7]


Export to Sheets

2. ESP32-CAM to FTDI (For Programming)
To upload the ADSS.ino sketch, you must connect an FTDI programmer:

FTDI Programmer	ESP32-CAM
VCC (Set to 5V)	5V
GND	GND
TX	U0R (GPIO 3)
RX	U0T (GPIO 1)

Export to Sheets

IMPORTANT: You must also connect GPIO 0 to GND before powering it on to enter "Flash Mode". After uploading, disconnect GPIO 0 from GND and press the reset button to run the program.

3. ESP32-CAM Pins (Reference)
The ADSS.ino sketch is configured for a standard AI-Thinker board using these pins :


C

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
Software Setup
Part 1: Python Server (detector.py)
This server runs on your computer or Raspberry Pi and does the heavy lifting.

Clone this Repository:

Bash

git clone <your-repo-url>
cd <your-repo-name>
Create a requirements.txt file:

flask
numpy
opencv-python-headless
python-telegram-bot
mediapipe
requests
Install Dependencies:

Bash

pip install -r requirements.txt
Download the MediaPipe Model: The code requires the efficientdet_lite0.tflite model.

Download Link: TensorFlow Hub - EfficientDet-Lite0

Download the file and place it in the same directory as detector.py. Ensure its name is exactly efficientdet_lite0.tflite.

Configure detector.py: Open detector.py and edit the configuration section with your Telegram Bot details.

TELEGRAM_BOT_TOKEN: Get this from BotFather on Telegram.

TELEGRAM_CHAT_ID: Get this from a bot like @userinfobot.

TARGET_LABELS: You can add or remove labels as needed. The model supports 80 classes (e.g., 'dog', 'cat', 'bird', 'person', 'car').

Part 2: ESP32-CAM (ADSS.ino)
This code runs on the ESP32-CAM.

Open in Arduino IDE:

Ensure you have the ESP32 Board Manager installed.

In Tools > Board, select "AI Thinker ESP32-CAM".

Set Tools > Partition Scheme to "Huge APP (3MB No OTA...)".

Configure ADSS.ino: Open the sketch and edit the configuration variables at the top.


ssid: Your Wi-Fi network name.


password: Your Wi-Fi password.


serverIp: The local IP address of the computer running the detector.py server. (e.g., "192.168.1.50", "10.85.40.3").

Upload the Sketch:

Connect your FTDI programmer as described in the "Wiring" section.

Remember to connect GPIO 0 to GND.

Power on the ESP32-CAM.

Click "Upload" in the Arduino IDE.

After uploading, disconnect GPIO 0 from GND and press the RST button on the ESP32-CAM.

Usage
Start the Python Server: On your server machine (computer or Pi), run:

Bash

python detector.py
You should see:

INFO: Created TensorFlow Lite XNNPACK delegate for CPU.
Starting Flask server...
* Serving Flask app 'detector'
* Running on http://0.0.0.0:5000
Power on the ESP32-CAM: After uploading the sketch and removing the GPIO 0 to GND jumper, power on the ESP32-CAM. Open the Arduino Serial Monitor (Baud: 115200) to see the status. It will attempt to connect to your Wi-Fi. If successful, you'll see its IP address and the "System Ready" message.



Test: Wave your hand in front of the PIR sensor.

The ESP32-CAM's flash should light up.


On the ESP32-CAM Serial Monitor: You will see "MOTION DETECTED" followed by "Capturing image...", "Uploading image...", and "HTTP Response code: 200" .

On the Python Server Console: You will see the POST request and a message: "No target animal detected" (if you waved your hand) or "Animal detected and notification sent" (if it saw a person/animal).

On Telegram: If a target was detected, you will receive the photo with the bounding box.