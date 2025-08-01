// --- KHAI BÁO CÁC THƯ VIỆN CẦN THIẾT ---
#include <Wire.h>             // Thư viện cho giao tiếp I2C, cần thiết để LCD hoạt động.
#include <LiquidCrystal_I2C.h> // Thư viện điều khiển màn hình LCD qua giao thức I2C.
#include <Keypad.h>           // Thư viện để đọc tín hiệu từ bàn phím ma trận 4x4.

// --- CẤU HÌNH PHẦN CỨNG: BÀN PHÍM ---
const byte ROWS = 4; // Số hàng của bàn phím.
const byte COLS = 4; // Số cột của bàn phím.
// Sơ đồ bố trí các phím trên bàn phím.
char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};
// Các chân Arduino được kết nối với các hàng (rows) của bàn phím.
byte rowPins[ROWS] = {9, 10, 11, 12};    
// Các chân Arduino được kết nối với các cột (cols) của bàn phím.
byte colPins[COLS] = {5, 6, 7, 8};       

// --- KHỞI TẠO CÁC ĐỐI TƯỢNG PHẦN CỨNG ---
// Tạo đối tượng 'keypad' để tương tác với bàn phím.
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);
// Tạo đối tượng 'lcd' với địa chỉ I2C là 0x27 và kích thước 16 cột x 2 hàng.
LiquidCrystal_I2C lcd(0x27, 16, 2);

// --- CẤU HÌNH CẢM BIẾN VÀ CÁC BIẾN TRẠNG THÁI ---
const int lightSensorPin = 2;  // Chân Digital số 2 được dùng để đọc tín hiệu từ cảm biến ánh sáng.
String rxBuffer = "";          // Bộ đệm (buffer) để lưu trữ các ký tự nhận được từ cổng Serial.

// Các biến cờ (flag) để quản lý trạng thái hoạt động của chương trình
bool numberMode = false;       // 'true' khi người dùng đang ở chế độ nhập chuỗi tùy chỉnh, 'false' ở chế độ bình thường.
String numberBuffer = "";      // Bộ đệm để lưu chuỗi ký tự mà người dùng đang nhập.

unsigned long lastSendTime = 0; // Biến lưu lại mốc thời gian (ms) cuối cùng gửi dữ liệu cảm biến.
bool isKey1Pressed = false;      // 'true' khi chế độ gửi dữ liệu cảm biến ánh sáng định kỳ được bật.

// --- HÀM SETUP(): CHẠY MỘT LẦN DUY NHẤT KHI ARDUINO KHỞI ĐỘNG ---
void setup() {
  Wire.begin();         // Khởi động giao thức I2C để sẵn sàng giao tiếp với LCD.
  lcd.init();           // Khởi tạo màn hình LCD.
  lcd.backlight();      // Bật đèn nền của màn hình LCD.
  Serial.begin(9600);   // Bắt đầu giao tiếp Serial với tốc độ 9600 bit/giây.
  pinMode(lightSensorPin, INPUT); // Cấu hình chân cảm biến ánh sáng là một chân NHẬN tín hiệu (INPUT).

  // Hiển thị thông báo chào mừng và định danh cho Node này.
  lcd.setCursor(0,0); // Đặt con trỏ ở cột 0, hàng 0.
  lcd.print("Zigbee2:Anh sang"); // Hiển thị tên "Zigbee2: Ánh sáng".
  delay(2000); // Tạm dừng 2 giây.
  lcd.clear(); // Xóa toàn bộ màn hình.
  lcd.print("Nhan phim..."); // Hiển thị lời nhắc "Nhấn phím...".
}

// --- HÀM LOOP(): VÒNG LẶP CHÍNH, CHẠY LIÊN TỤC SAU KHI SETUP() HOÀN TẤT ---
void loop() {
  // --- TÁC VỤ 1: KIỂM TRA VÀ XỬ LÝ TÍN HIỆU TỪ BÀN PHÍM ---
  char key = keypad.getKey(); // Đọc xem có phím nào được nhấn không.
  if (key) { // Nếu có một phím được nhấn (biến 'key' khác rỗng).
    if (numberMode) { // KIỂM TRA: CÓ ĐANG Ở CHẾ ĐỘ NHẬP LIỆU KHÔNG?
      // Nếu có (đã nhấn phím '3' trước đó).
      if (key == 'D') { // Nếu phím nhấn là 'D', đây là lệnh để gửi chuỗi.
        numberMode = false; // Thoát khỏi chế độ nhập liệu.
        Serial.println("TEXT:" + numberBuffer); // Gửi chuỗi qua Serial với tiền tố "TEXT:".
        lcd.clear();
        lcd.setCursor(0,0);
        lcd.print("Da gui:"); // Hiển thị thông báo "Đã gửi:".
        lcd.setCursor(0,1);
        lcd.print(numberBuffer); // Hiển thị chuỗi vừa gửi.
        delay(1000); // Chờ 1 giây.
        numberBuffer = ""; // Xóa bộ đệm chuỗi để chuẩn bị cho lần nhập sau.
        lcd.clear();
        lcd.print("Nhan phim..."); // Quay về màn hình chờ.
      } else { // Nếu là các phím khác 'D'.
        numberBuffer += key; // Nối ký tự vừa nhấn vào chuỗi đang nhập.
        lcd.clear();
        lcd.setCursor(0,0);
        lcd.print("Nhap chuoi:"); // Hiển thị hướng dẫn "Nhập chuỗi:".
        lcd.setCursor(0,1);
        lcd.print(numberBuffer); // Hiển thị chuỗi đang được nhập.
      }
    } else { // NẾU ĐANG Ở CHẾ ĐỘ LỆNH BÌNH THƯỜNG
      if (key == '1') {
        // Phím '1' bật chế độ gửi dữ liệu cảm biến ánh sáng.
        isKey1Pressed = true; 
      } else if (key == '2') {
        // Phím '2' gửi ngay lập tức một chuỗi được định sẵn (Mã số sinh viên).
        Serial.println("TEXT:21161348"); 
        lcd.clear();
        lcd.setCursor(0,0);
        lcd.print("Da gui 21161348");
        delay(500);
        lcd.clear();
        lcd.print("Nhan phim...");
      } else if (key == '3') {
        // Phím '3' kích hoạt chế độ nhập chuỗi tùy chỉnh.
        numberMode = true;
        numberBuffer = ""; // Xóa bộ đệm cũ (nếu có).
        lcd.clear();
        lcd.print("Nhap chuoi:");
      }
    }
  }

  // --- TÁC VỤ 2: GỬI DỮ LIỆU CẢM BIẾN ÁNH SÁNG ĐỊNH KỲ ---
  // Điều kiện này chỉ đúng khi: chế độ gửi được bật VÀ đã trôi qua ít nhất 1000ms.
  if (isKey1Pressed && millis() - lastSendTime >= 1000) {
    int sensorState = digitalRead(lightSensorPin); // Đọc giá trị từ cảm biến ánh sáng (HIGH hoặc LOW).
    Serial.println("LIGHT:" + String(sensorState)); // Gửi dữ liệu qua Serial với tiền tố "LIGHT:".
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Gui LIGHT:"); // Hiển thị thông báo đang gửi.
    lcd.setCursor(0,1);
    lcd.print(sensorState); // Hiển thị giá trị 0 hoặc 1.
    lastSendTime = millis(); // Cập nhật lại mốc thời gian vừa gửi xong.
  }

  // --- TÁC VỤ 3: TỰ ĐỘNG TẮT CHẾ ĐỘ GỬI DỮ LIỆU ---
  // Logic này sẽ tắt chế độ gửi khi người dùng không còn tương tác với bàn phím nữa.
  if (!keypad.getState() && isKey1Pressed && keypad.getKey() != '1') {
    isKey1Pressed = false;
    lcd.clear();
    lcd.print("Nhan phim...");
  }

  // --- TÁC VỤ 4: NHẬN VÀ XỬ LÝ DỮ LIỆU TỪ THIẾT BỊ KHÁC ---
  while (Serial.available()) { // Lặp lại khi có dữ liệu trong bộ đệm Serial.
    char c = Serial.read(); // Đọc một ký tự.
    if (c == '\n') { // Nếu ký tự đó là ký tự xuống dòng (báo hiệu kết thúc tin nhắn).
      rxBuffer.trim(); // Xóa các khoảng trắng không cần thiết ở đầu và cuối chuỗi.
      processData(rxBuffer); // Gọi hàm để xử lý toàn bộ tin nhắn đã nhận.
      rxBuffer = ""; // Xóa bộ đệm nhận để sẵn sàng cho tin nhắn tiếp theo.
    } else { // Nếu chưa phải là cuối tin nhắn.
      rxBuffer += c; // Nối ký tự vào bộ đệm nhận.
    }
  }
}

// --- HÀM processData(): PHIÊN DỊCH DỮ LIỆU NHẬN ĐƯỢC ---
void processData(String data) {
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Nhan du lieu:"); // Hiển thị thông báo "Nhận dữ liệu:".
  lcd.setCursor(0,1);

  // Phân tích nội dung tin nhắn dựa vào tiền tố (prefix).
  if (data.startsWith("LIGHT:")) { // Nếu là tin nhắn về ÁNH SÁNG.
    int val = data.substring(6).toInt(); // Trích xuất con số từ vị trí thứ 6 trở đi.
    // Hiển thị "Sang" nếu giá trị là LOW (0), "Toi" nếu là HIGH (1).
    // Logic này phổ biến với các module cảm biến ánh sáng: nhiều ánh sáng -> điện trở thấp -> tín hiệu LOW.
    lcd.print(val == LOW ? "Sang" : "Toi"); 
  }
  else if (data.startsWith("SOUND:")) { // Nếu là tin nhắn về ÂM THANH (được gửi từ Node 1).
    int val = data.substring(6).toInt(); // Trích xuất giá trị.
    lcd.print(val == HIGH ? "Co am thanh" : "Ko co am thanh"); // Hiển thị "Có âm thanh" hoặc "Không có âm thanh".
  }
  else if (data.startsWith("TEXT:")) { // Nếu là một tin nhắn VĂN BẢN thông thường.
    lcd.print(data.substring(5)); // Trích xuất và hiển thị nội dung văn bản.
  }
}