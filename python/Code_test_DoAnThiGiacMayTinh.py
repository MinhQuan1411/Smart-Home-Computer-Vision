import cv2
import mediapipe as mp
import serial
import time
import threading

# ==========================================
# CẤU HÌNH CỔNG SERIAL KHỚP VỚI ARDUINO
# ==========================================
SERIAL_PORT = 'COM3'  # Sửa lại cổng COM của bạn nếu khác
BAUD_RATE = 115200

try:
    esp32 = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)
    time.sleep(2)  # Chờ 2 giây để nạp Serial ổn định
    print(f"[*] Kết nối thành công tới ESP32 qua cổng {SERIAL_PORT}")
except Exception as e:
    print(f"[!] Lỗi kết nối Serial: {e}")
    esp32 = None

# ==========================================
# KHỞI TẠO AI NHẬN DIỆN KHUÔN MẶT
# ==========================================
mp_face = mp.solutions.face_detection
mp_draw = mp.solutions.drawing_utils
face_detection = mp_face.FaceDetection(min_detection_confidence=0.6)

# Các biến cờ quản lý thời gian
door_timer_active = False  # Cờ kiểm tra xem có đang trong quá trình đếm ngược 10s giữ cửa không
TIME_HOLD_OPEN = 10        # Thời gian mở cửa tự động (10 giây)

def send_command(cmd):
    """Hàm bổ trợ gửi ký tự lệnh xuống ESP32"""
    if esp32 and esp32.is_open:
        esp32.write(cmd.encode())
        print(f"[SERIAL] Gửi lệnh: {cmd}")

def auto_door_countdown():
    """Luồng xử lý đếm ngược thời gian giữ cửa"""
    global door_timer_active
    door_timer_active = True
    
    # 1. Phát hiện mặt -> Ra lệnh MỞ CỬA ngay lập tức
    send_command('o')
    print(f"[AI CONTROL] Phát hiện khuôn mặt -> Đang mở cửa. Giữ cửa trong {TIME_HOLD_OPEN}s...")
    
    # 2. Chờ 10 giây
    time.sleep(TIME_HOLD_OPEN)
    
    # 3. Hết 10 giây -> Ra lệnh ĐÓNG CỬA (đưa cửa về trạng thái mặc định)
    send_command('c')
    print("[AI CONTROL] Hết 10 giây -> Ra lệnh đóng cửa.")
    
    door_timer_active = False

# ==========================================
# VÒNG LẶP XỬ LÝ FRAME CAMERA CHÍNH
# ==========================================
cap = cv2.VideoCapture(0)

print("[*] Hệ thống camera sẵn sàng. Nhấn phím 'q' tại cửa sổ camera để thoát.")

while cap.isOpened():
    ret, frame = cap.read()
    if not ret:
        print("[!] Không thể kết nối hoặc đọc luồng video từ camera.")
        break

    # Lật ảnh theo chiều ngang để thuận mắt người nhìn
    frame = cv2.flip(frame, 1)
    h, w, c = frame.shape
    
    # Chuyển đổi định dạng màu từ BGR (OpenCV) sang RGB (MediaPipe)
    rgb_frame = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
    results = face_detection.process(rgb_frame)

    # Nếu AI phát hiện thấy có khuôn mặt trong khung hình
    if results.detections:
        for detection in results.detections:
            # Lấy tọa độ khung bao khuôn mặt để vẽ lên màn hình
            bboxC = detection.location_data.relative_bounding_box
            xmin, ymin = int(bboxC.xmin * w), int(bboxC.ymin * h)
            box_w, box_h = int(bboxC.width * w), int(bboxC.height * h)
            
            # Vẽ hình vuông màu xanh biểu thị phát hiện mặt thành công
            cv2.rectangle(frame, (xmin, ymin), (xmin + box_w, ymin + box_h), (0, 255, 0), 2)
            cv2.putText(frame, "FACE DETECTED", (xmin, ymin - 10), 
                        cv2.FONT_HERSHEY_SIMPLEX, 0.6, (0, 255, 0), 2)
        
        # Đồng bộ logic: Chỉ kích hoạt chu kỳ mở cửa nếu chu kỳ cũ đã kết thúc (Cửa đang đóng)
        if not door_timer_active:
            # Tạo luồng chạy ngầm đếm ngược riêng để tránh treo giật đứng khung hình video
            threading.Thread(target=auto_door_countdown, daemon=True).start()
            
    else:
        # Nếu không có người, hiển thị chữ quét trên màn hình
        cv2.putText(frame, "STATUS: SCANNING...", (20, 40), 
                    cv2.FONT_HERSHEY_SIMPLEX, 0.7, (0, 0, 255), 2)

    # Hiển thị cửa sổ camera
    cv2.imshow("He Thong Cua AI - Dong Bo Serial", frame)

    # Kiểm tra phím bấm tắt 'q'
    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

# Giải phóng bộ nhớ thiết bị
cap.release()
cv2.destroyAllWindows()
if esp32:
    esp32.close()
print("[*] Đã đóng chương trình.")