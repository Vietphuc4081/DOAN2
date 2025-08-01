// --- THƯ VIỆN CẦN THIẾT ---
#include <Keypad.h>           // Thư viện cho bàn phím ma trận
#include <Wire.h>             // Thư viện cho giao tiếp I2C (cần cho LCD)
#include <LiquidCrystal_I2C.h> // Thư viện cho màn hình LCD giao tiếp qua I2C

// --- CẤU HÌNH BÀN PHÍM ---
const byte ROWS = 4; // Số hàng của bàn phím
const byte COLS = 4; // Số cột của bàn phím
// Sơ đồ các phím trên bàn phím
char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};
// Các chân Arduino kết nối với hàng của bàn phím
byte rowPins[ROWS] = {9, 10, 11, 12};    
// Các chân Arduino kết nối với cột của bàn phím
byte colPins[COLS] = {5, 6, 7, 8}; 

// Khởi tạo đối tượng keypad
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);
// Khởi tạo đối tượng LCD với địa chỉ I2C là 0x27, kích thước 16x2
LiquidCrystal_I2C lcd(0x27, 16, 2);

// --- CẤU HÌNH CẢM BIẾN VÀ BIẾN TOÀN CỤC ---
const int soundSensorPin = 2; // Chân Digital kết nối với cảm biến âm thanh
String rxBuffer = "";         // Bộ đệm để lưu dữ liệu nhận được từ cổng Serial

// Các biến trạng thái để điều khiển logic của chương trình
bool numberMode = false;      // Cờ báo hiệu đang ở chế độ nhập chuỗi (true) hay không (false)
String numberBuffer = "";     // Bộ đệm lưu chuỗi ký tự do người dùng nhập

unsigned long lastSendTime = 0; // Biến lưu thời điểm cuối cùng gửi dữ liệu cảm biến
bool isKey1Pressed = false;     // Cờ báo hiệu chế độ gửi dữ liệu cảm biến có được bật hay không

// --- HÀM SETUP: CHẠY MỘT LẦN KHI KHỞI ĐỘNG ---
void setup() {
  Wire.begin();         // Khởi tạo giao thức I2C
  lcd.init();           // Khởi tạo màn hình LCD
  lcd.backlight();      // Bật đèn nền cho LCD
  Serial.begin(9600);   // Bắt đầu giao tiếp Serial với tốc độ 9600 bps
  pinMode(soundSensorPin, INPUT); // Cấu hình chân cảm biến âm thanh là INPUT

  // Hiển thị thông báo khởi động
  lcd.setCursor(0,0);
  lcd.print("Zigbee1:Am thanh"); // "Zigbee1: Âm thanh"
  delay(2000);
  lcd.clear();
  lcd.print("Nhan phim..."); // "Nhấn phím..."
}

// --- HÀM LOOP: CHẠY LẶP ĐI LẶP LẠI LIÊN TỤC ---
void loop() {
  // 1. KIỂM TRA NHẤN PHÍM
  char key = keypad.getKey(); // Đọc giá trị từ bàn phím
  if (key) { // Nếu có một phím được nhấn
    if (numberMode) { // Nếu đang ở chế độ nhập chuỗi (sau khi nhấn phím '3')
      if (key == 'D') { // Nếu nhấn phím 'D', kết thúc nhập và gửi đi
        numberMode = false; // Tắt chế độ nhập chuỗi
        Serial.println("TEXT:" + numberBuffer); // Gửi chuỗi qua Serial với tiền tố "TEXT:"
        // Hiển thị thông báo đã gửi lên LCD
        lcd.clear();
        lcd.setCursor(0,0);
        lcd.print("Da gui:"); // "Đã gửi:"
        lcd.setCursor(0,1);
        lcd.print(numberBuffer);
        delay(1000);
        numberBuffer = ""; // Xóa bộ đệm
        lcd.clear();
        lcd.print("Nhan phim...");
      } else { // Nếu là phím khác 'D', thêm ký tự vào chuỗi
        numberBuffer += key;
        lcd.clear();
        lcd.setCursor(0,0);
        lcd.print("Nhap chuoi:"); // "Nhập chuỗi:"
        lcd.setCursor(0,1);
        lcd.print(numberBuffer);
      }
    } else { // Nếu đang ở chế độ bình thường
      if (key == '1') {
        isKey1Pressed = true; // Bật chế độ gửi dữ liệu cảm biến định kỳ
      } else if (key == '2') {
        Serial.println("TEXT:Viet Phuc"); // Gửi một chuỗi định sẵn
        lcd.clear();
        lcd.setCursor(0,0);
        lcd.print("Da gui Viet Phuc"); // "Đã gửi Viet Phuc"
        delay(500);
        lcd.clear();
        lcd.print("Nhan phim...");
      } else if (key == '3') {
        numberMode = true; // Bật chế độ nhập chuỗi tùy chỉnh
        numberBuffer = "";
        lcd.clear();
        lcd.print("Nhap chuoi:");
      }
    }
  }

  // 2. GỬI DỮ LIỆU CẢM BIẾN ĐỊNH KỲ (NẾU ĐƯỢC KÍCH HOẠT)
  // Non-blocking delay: Chỉ gửi sau mỗi 1000ms (1 giây)
  if (isKey1Pressed && millis() - lastSendTime >= 1000) {
    int sensorState = digitalRead(soundSensorPin); // Đọc trạng thái cảm biến âm thanh
    Serial.println("SOUND:" + String(sensorState)); // Gửi dữ liệu qua Serial với tiền tố "SOUND:"
    // Hiển thị trạng thái đang gửi lên LCD
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Gui SOUND:"); // "Gửi SOUND:"
    lcd.setCursor(0,1);
    lcd.print(sensorState);
    lastSendTime = millis(); // Cập nhật lại thời điểm đã gửi
  }

  // 3. TẮT CHẾ ĐỘ GỬI DỮ LIỆU CẢM BIẾN
  // Logic này hơi phức tạp: nếu người dùng không còn nhấn phím nào nữa và chế độ gửi đang bật,
  // thì tắt chế độ đó đi. Một cách tốt hơn là dùng phím '1' để bật/tắt (toggle).
  if (!keypad.getState() && isKey1Pressed && keypad.getKey() != '1') {
    isKey1Pressed = false;
    lcd.clear();
    lcd.print("Nhan phim...");
  }

  // 4. NHẬN VÀ XỬ LÝ DỮ LIỆU TỪ CỔNG SERIAL
  while (Serial.available()) { // Khi có dữ liệu đến
    char c = Serial.read(); // Đọc từng ký tự
    if (c == '\n') { // Nếu gặp ký tự xuống dòng (kết thúc một tin nhắn)
      rxBuffer.trim(); // Xóa khoảng trắng thừa ở đầu và cuối
      processData(rxBuffer); // Gọi hàm xử lý dữ liệu
      rxBuffer = ""; // Xóa bộ đệm nhận để chuẩn bị cho tin nhắn tiếp theo
    } else {
      rxBuffer += c; // Cộng ký tự vào bộ đệm
    }
  }
}

// --- HÀM XỬ LÝ DỮ LIỆU NHẬN ĐƯỢC ---
void processData(String data) {
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Nhan du lieu:"); // "Nhận dữ liệu:"
  lcd.setCursor(0,1);

  // Phân tích dữ liệu dựa trên tiền tố
  if (data.startsWith("LIGHT:")) { // Nếu là tin nhắn về ánh sáng từ Node 2
    int val = data.substring(6).toInt(); // Lấy giá trị sau "LIGHT:"
    lcd.print(val == LOW ? "Sang" : "Toi"); // Hiển thị "Sáng" nếu giá trị là 0, "Tối" nếu là 1
  } else if (data.startsWith("SOUND:")) { // Nếu là tin nhắn về âm thanh (có thể tự nhận lại)
    int val = data.substring(6).toInt(); // Lấy giá trị sau "SOUND:"
    lcd.print(val == HIGH ? "Co am thanh" : "Ko co am thanh"); // Hiển thị "Có âm thanh" nếu HIGH, ngược lại
  } else if (data.startsWith("TEXT:")) { // Nếu là tin nhắn văn bản
    lcd.print(data.substring(5)); // Hiển thị nội dung văn bản
  }
}