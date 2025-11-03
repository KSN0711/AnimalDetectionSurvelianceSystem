import cv2
import numpy as np
import requests
from flask import Flask, request
from telegram import Bot
import mediapipe as mp
import asyncio 
from config import TELEGRAM_BOT_TOKEN, TELEGRAM_CHAT_ID

# --- Configuration ---

# Define a confidence threshold for detection
CONFIDENCE_THRESHOLD = 0.5
# Define the label you are looking for (e.g., 'dog', 'cat', 'bird').
# 'person' is included for testing as a common detection object.
TARGET_LABELS = ['dog', 'cat', 'bird', 'bear', 'sheep', 'person'] # Note: COCO model uses 'person', not 'people'

# --- Initialize MediaPipe Object Detector ---
BaseOptions = mp.tasks.BaseOptions
ObjectDetector = mp.tasks.vision.ObjectDetector
ObjectDetectorOptions = mp.tasks.vision.ObjectDetectorOptions
VisionRunningMode = mp.tasks.vision.RunningMode

# Path to the MediaPipe model file.
MODEL_PATH = 'efficientdet_lite0.tflite'

# Create the detector options
options = ObjectDetectorOptions(
    base_options=BaseOptions(model_asset_path=MODEL_PATH),
    running_mode=VisionRunningMode.IMAGE,
    score_threshold=CONFIDENCE_THRESHOLD,
    max_results=5 # Max number of objects to detect
)
detector = ObjectDetector.create_from_options(options)
telegram_bot = Bot(TELEGRAM_BOT_TOKEN)
app = Flask(__name__)

# --- Helper Function for Telegram (FIXED to handle async/await) ---
async def _send_photo_async(chat_id, photo_path, caption):
    """Internal asynchronous function to send photo."""
    with open(photo_path, 'rb') as photo_file:
        await telegram_bot.send_photo(
            chat_id=chat_id,
            photo=photo_file,
            caption=caption
        )

def send_telegram_notification(image_path, caption):
    """Wrapper function to run the async photo send call synchronously."""
    try:
        # Run the asynchronous function using asyncio.run()
        asyncio.run(_send_photo_async(TELEGRAM_CHAT_ID, image_path, caption))
        print("Notification sent to Telegram.")
    except Exception as e:
        print(f"Error sending Telegram message: {e}")

# --- Flask Server Endpoint (REVERTED to send ONLY on detection) ---
@app.route('/detect', methods=['POST'])
def handle_image():
    """Receives image from ESP32-CAM, processes it, and sends notification ONLY if a target is detected."""
    if 'image' not in request.files:
        return 'No image part in the request', 400

    image_file = request.files['image']
    
    # Read image from request file stream and decode
    image_np = np.frombuffer(image_file.read(), np.uint8)
    img_cv2 = cv2.imdecode(image_np, cv2.IMREAD_COLOR)

    if img_cv2 is None:
        return 'Could not decode image', 400

    # Convert OpenCV image to MediaPipe's Image format
    mp_image = mp.Image(image_format=mp.ImageFormat.SRGB, data=img_cv2)
    
    # Run MediaPipe Detection
    detection_result = detector.detect(mp_image)

    animal_detected = False
    detected_animal_names = set()

    # --- 1. DETECTION AND BOUNDING BOX DRAWING ---
    for detection in detection_result.detections:
        for category in detection.categories:
            label = category.category_name.lower()
            if label in TARGET_LABELS:
                animal_detected = True
                detected_animal_names.add(category.category_name) # Use the original name for display

                # Draw bounding box on the image
                bbox = detection.bounding_box
                start_point = (bbox.origin_x, bbox.origin_y)
                end_point = (bbox.origin_x + bbox.width, bbox.origin_y + bbox.height)
                cv2.rectangle(img_cv2, start_point, end_point, (0, 255, 0), 2)
                cv2.putText(img_cv2, category.category_name, (bbox.origin_x, bbox.origin_y - 10), 
                            cv2.FONT_HERSHEY_SIMPLEX, 0.9, (0, 255, 0), 2)
            
    # --- 2. CONDITIONAL SEND LOGIC ---
    if animal_detected:
        caption = f"🚨 **ANIMAL ALERT!** Detected: {', '.join(detected_animal_names)}"
        
        # SAVE AND SEND ONLY ON DETECTION
        temp_image_path = 'detected_animal.jpg'
        cv2.imwrite(temp_image_path, img_cv2)
        send_telegram_notification(temp_image_path, caption)
        
        # RETURN SUCCESS (with notification sent)
        return 'Animal detected and notification sent', 200
    else:
        # RETURN SUCCESS (no notification sent)
        print("No target animal detected. No notification sent.")
        # The ESP32 expects a 200 response to continue its loop
        return 'Motion detected but no target found', 200

if __name__ == '__main__':
    print("INFO: Created TensorFlow Lite XNNPACK delegate for CPU.")
    print("Starting Flask server...")
    # Run the server on the network (e.g., on a Raspberry Pi)
    app.run(host='0.0.0.0', port=5000)
