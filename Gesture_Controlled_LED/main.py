import cv2
import mediapipe as mp
import pyrebase
import time

# Firebase configuration
config = {
    "apiKey": "AIzaSyBwcPJTcWvgDkx4p909YSoF1Q1k4biaVmI",
    "authDomain": "esp32-led-828bb.firebaseapp.com",
    "databaseURL": "https://esp32-led-828bb-default-rtdb.firebaseio.com",
    "projectId": "esp32-led-828bb",
    "storageBucket": "esp32-led-828bb.firebasestorage.app",
    "messagingSenderId": "922949533478",
    "appId": "1:922949533478:web:ac0ca44e009d43df9fcbe7",
    "measurementId": "G-H7B0G63V8J"
}

firebase = pyrebase.initialize_app(config)
db = firebase.database()

# Set default to B5 at start
db.child("ledCommand").set("B5")
print("Default: Database updated to ledCommand = B5")

mp_hands = mp.solutions.hands
mp_drawing = mp.solutions.drawing_utils
hands = mp_hands.Hands(
    static_image_mode=False,
    max_num_hands=1,
    min_detection_confidence=0.7,
    min_tracking_confidence=0.5
)

cap = cv2.VideoCapture(0)

def count_fingers(landmarks):
    finger_tips = [4, 8, 12, 16, 20]
    finger_pips = [3, 6, 10, 14, 18]
    fingers = []
    # Thumb (compare x)
    if landmarks[finger_tips[0]].x > landmarks[finger_pips[0]].x:
        fingers.append(1)
    else:
        fingers.append(0)
    # Other fingers (compare y)
    for i in range(1, 5):
        if landmarks[finger_tips[i]].y < landmarks[finger_pips[i]].y:
            fingers.append(1)
        else:
            fingers.append(0)
    return sum(fingers)

def get_command_from_count(finger_count, hand_detected):
    if not hand_detected:
        return "B5"
    if finger_count == 0:
        return "OFF"
    if 1 <= finger_count <= 5:
        return f"B{finger_count}"
    return "B5"  # fallback

def main():
    print("Show your hand to the camera. Press 'q' to quit.")
    last_command = ""
    last_update_time = 0
    update_interval = 0.5

    while True:
        ret, frame = cap.read()
        if not ret:
            break

        frame = cv2.flip(frame, 1)
        rgb_frame = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
        results = hands.process(rgb_frame)

        hand_detected = results.multi_hand_landmarks is not None
        finger_count = 0

        if hand_detected:
            for hand_landmarks in results.multi_hand_landmarks:
                mp_drawing.draw_landmarks(
                    frame, hand_landmarks, mp_hands.HAND_CONNECTIONS)
                finger_count = count_fingers(hand_landmarks.landmark)

        command = get_command_from_count(finger_count, hand_detected)

        cv2.putText(frame, f'Fingers: {finger_count}', (50, 50),
                    cv2.FONT_HERSHEY_SIMPLEX, 1, (0, 255, 0), 2)
        cv2.putText(frame, f'Command: {command}', (50, 100),
                    cv2.FONT_HERSHEY_SIMPLEX, 1, (255, 0, 0), 2)

        current_time = time.time()
        # Only update Firebase if command changed and enough time has passed
        if command != last_command and (current_time - last_update_time > update_interval):
            db.child("ledCommand").set(command)
            print(f"Database updated: ledCommand = {command}")
            last_command = command
            last_update_time = current_time

        cv2.imshow('Hand Gesture Recognition', frame)
        if cv2.waitKey(1) & 0xFF == ord('q'):
            break

    cap.release()
    cv2.destroyAllWindows()

if __name__ == "__main__":
    main()
