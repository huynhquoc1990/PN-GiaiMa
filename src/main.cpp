#include <Arduino.h>
#include <SPI.h>
#include <avr/wdt.h>
#include <Wire.h>
#include <EEPROM.h>

#define RESET_THRESHOLD 20 // Ngưỡng số lần kiểm tra SPI trước khi reset

int i = 0;
#define DATA_SIZE 18 // Example size of data array
uint8_t data[DATA_SIZE];
bool flag_check[7] = {false};
String tempThanhTien = "";
String tempSolit = "";

String trangthai = "";
String tempTrangthai = "";
int counter = -1;
int StatusPum = 0;
String tempdata = "";
int filter = 0;
unsigned long timeTemp = 0;
String donGia = "";
String thanhTien = "";
String soLit = "";

String result = "";
String dtaSend = "";
byte dataRead = 0;
volatile bool spiInterrupt = false;  // Biến cờ đánh dấu ngắt SPI
unsigned long lastInterruptTime = 0; // Thời gian lần cuối cùng có ngắt SPI
int resetCounter = 0;                // Biến đếm số lần kiểm tra SPI không thành công
// Biến thời gian để đếm
unsigned long lastSPICheckTime = 0;

// Hằng số thời gian kiểm tra SPI
const unsigned long SPI_CHECK_INTERVAL = 5000; // 5 giây
// String findElement(int target);
const char *findElement(int target);
void SendDta(String dataToSend);
double convertStrtoInt(String str, int type);
// Hàm thực hiện reset Arduino
void resetArduino()
{
  Serial.println("Resetting Arduino due to SPI failure...");
  delay(1000); // Đợi 1 giây để tránh việc reset nhiều lần liên tiếp khi nút nhấn vẫn được giữ
  // Thực hiện reset
  asm volatile("  jmp 0");
}
void setup()
{
  Wire.begin(); // Kh?i d?ng thu vi?n Wire
  Serial.begin(115200);
  SPI.setClockDivider(SPI_CLOCK_DIV128);
  SPI.setDataMode(SPI_MODE2);

  pinMode(SS, INPUT_PULLUP); // ensure SS stays high for now
  pinMode(MISO, OUTPUT);     // must do
  pinMode(MOSI, INPUT);      // always do
  pinMode(SCK, INPUT);       // always do
  bitSet(SPCR, SPE);         // SPI Port is enabled
  bitClear(SPCR, MSTR);      // Arduino is Slave
  SPI.attachInterrupt();     // interrupt logic is enabled

//  EEPROM.begin();
  //dataRead = EEPROM.read(1);
 // dataRead++;
  //EEPROM.write(1, dataRead);
  Serial.println("Setup complete");
  // wdt_enable(WDTO_1S); //
  //WDTCSR = (1<<WDCE);  // Watchdog Change Enable
}

ISR(SPI_STC_vect)
{
  spiInterrupt = true;
  lastInterruptTime = millis(); // Cập nhật thời gian lần cuối có ngắt SPI
  switch (SPDR)
  {
  case 128:
    data[5] = SPI.transfer(0);
    data[11] = SPI.transfer(0);
    data[17] = SPI.transfer(0);
    flag_check[0] = true;
    break;
  case 64:
    data[4] = SPI.transfer(0);
    data[10] = SPI.transfer(0);
    data[16] = SPI.transfer(0);
    flag_check[1] = true;
    break;
  case 32:

    data[3] = SPI.transfer(0);
    data[9] = SPI.transfer(0);
    data[15] = SPI.transfer(0);
    flag_check[2] = true;
    break;
  case 16:
    data[2] = SPI.transfer(0);
    data[8] = SPI.transfer(0);
    data[14] = SPI.transfer(0);
    flag_check[3] = true;
    break;
  case 8:
    data[1] = SPI.transfer(0);
    data[7] = SPI.transfer(0);
    data[13] = SPI.transfer(0);
    flag_check[4] = true;
    break;
  case 4:
    data[0] = SPI.transfer(0);
    data[6] = SPI.transfer(0);
    data[12] = SPI.transfer(0);
    flag_check[5] = true;
    break;
  }
}

void loop()
{
  // Kiểm tra xem có ngắt SPI được kích hoạt không
  if (spiInterrupt)
  {
    // Đặt lại cờ ngắt SPI và cập nhật biến đếm số lần reset
    spiInterrupt = false;
    resetCounter = 0;
  }

  // Kiểm tra xem đã hết thời gian SPI_CHECK_INTERVAL mà không có ngắt SPI nào được kích hoạt không
  if (millis() - lastInterruptTime >= SPI_CHECK_INTERVAL)
  {
    // Tăng biến đếm số lần reset
    resetCounter++;

    // Nếu đã vượt quá ngưỡng số lần reset cho phép, thực hiện reset Arduino
    if (resetCounter >= RESET_THRESHOLD)
    {
      Serial.println("Resetting Arduino due to SPI failure...");
      delay(1000); // Đợi 1 giây để tránh việc reset nhiều lần liên tiếp khi nút nhấn vẫn được giữ
      // Thực hiện reset
      asm volatile("  jmp 0");
    }
  }
  // Serial.println("main loop");
  if (flag_check[0] && flag_check[1] && flag_check[2] && flag_check[3] && flag_check[4] && flag_check[5]) // check for sure 6 frame
  {
    thanhTien = "";
    soLit = "";
    donGia = "";

    // Debug: Print raw data array
      // Serial.print("Raw data array: ");
      // for (size_t i = 0; i < DATA_SIZE; i++) {
      //   Serial.print(data[i]);
      //   Serial.print(" ");
      // }
      // Serial.println();

    // giai ma ra thanh tung thanh phan
    for (size_t i = 0; i < DATA_SIZE; i++)
    {
      const char* element = findElement(data[i]);
      // Serial.print("data[");
      // Serial.print(i);
      // Serial.print("]=");
      // Serial.print(data[i]);
      // Serial.print(" -> '");
      // Serial.print(element);
      // Serial.println("'");
      
      if (i < 6)
      {
        donGia = donGia + element;
      }
      else if (i >= 6 && i < 12)
      {
        // in don gia ra
        soLit = soLit + element;
      }
      else if (i >= 12 && i < DATA_SIZE)
      {
        // in cai cuoi ra
        thanhTien = thanhTien + element;
        // if(thanhTien =="." && i==12) return; // loai nhiu
      }
    }
    
        // Serial.println("Decoded strings:");
        // Serial.println("donGia: " + donGia);
        // Serial.println("soLit: " + soLit);
        // Serial.println("thanhTien: " + thanhTien);

    String valueData = donGia + soLit + thanhTien;
    // Serial.println(thanhTien + "-" + donGia + "-" + soLit +" - "+ counter );
    if (valueData != tempdata)
    {
      filter = 0;
      tempdata = valueData;
    }
    else
    {
      filter++;
    }
    for (int x = 0; x < 6; x++)
    {
      flag_check[x] = false;
    }
  }

  if (filter > 0)
  {
    Serial.println(thanhTien + "-" + donGia + "-" + soLit + " - " + counter + "-" + data[0]);
    if ((strcmp(findElement(data[0]), "$") == 0 || strcmp(findElement(data[0]), "L") == 0) && donGia.length() == 7)
    {
      if (tempdata != tempThanhTien && tempSolit != soLit)
      {
        counter++;
        tempThanhTien = tempdata;
        tempSolit = soLit;
        timeTemp = millis();
        trangthai = "Dang_do_xang: " + String(counter);
        StatusPum = 2;
      }
    }
    else if (counter > 0 && (data[0] == 0 || data[0] == 121))
    {
      StatusPum = 1;
      counter = 0;
      tempThanhTien = "";
      trangthai = "Da_do_xong_xang";
      String result = thanhTien + "-" + soLit + "-" + donGia + "-" + dataRead + "-" + StatusPum + "-" + 0xf0;
      SendDta(result);
    }
    else if (counter == 0)
    {
      StatusPum = 0;
      trangthai = "Khong phat sinh giao dich";
      tempThanhTien = "";
      String result = thanhTien + "-" + soLit + "-" + donGia + "-" + dataRead + "-" + StatusPum + "-" + 0xf0;
      SendDta(result);
      counter = -1;
    }
    filter = 0;
    wdt_reset();
  }
}

void SendDta(String dataToSend)
{
  
  Wire.beginTransmission(8); // Địa chỉ của thiết bị slave (8 trong ví dụ này)
  // Gửi mảng dữ liệu
  Wire.write((dataToSend).c_str());

  int transmissionStatus = Wire.endTransmission(); // Kết thúc truyền và kiểm tra tình trạng

  if (transmissionStatus == 0)
  {
    Serial.println("✅ Du lieu duoc goi thanh cong qua i2c.");
  }
  else
  {
    Serial.print("❌ Loi goi du lieu qua i2c. Ma loi: ");
    Serial.println(transmissionStatus);
  }
  // Serial.println("========================");
}

const char *findElement(int target)
{
  const char* result;
  switch (target)
  {
  case 63:
    result = "0";
    break;
  case 191:
    result = "0.";
    break;
  case 6:
    result = "1";
    break;
  case 134:
    result = "1.";
    break;
  case 91:
    result = "2";
    break;
  case 219:
    result = "2.";
    break;
  case 79:
    result = "3";
    break;
  case 207:
    result = "3.";
    break;
  case 102:
    result = "4";
    break;
  case 230:
    result = "4.";
    break;
  case 109:
    result = "5";
    break;
  case 237:
    result = "5.";
    break;
  case 125:
    result = "6";
    break;
  case 253:
    result = "6.";
    break;
  case 127:
    result = "8";
    break;
  case 255:
    result = "8.";
    break;
  case 111:
    result = "9";
    break;
  case 239:
    result = "9.";
    break;
  case 136:
    result = "A";
    break;
  case 140:
    result = "P";
    break;
  case 161:
    result = "d";
    break;
  case 198:
    result = "C";
    break;
  case 135:
    result = "7.";
    break;
  case 7:
    result = "7";
    break;
  case 119:
    result = "$";
    break;
  case 163:
    result = "o";
    break;
  case 121:
    result = "E";
    break;
  case 137:
    result = "H";
    break;
  case 142:
    result = "F";
    break;
  case 156:
    result = "*";
    break;
  case 194:
    result = "G";
    break;
  case 128:
    result = ".";
    break;
  case 99:
    result = "L";
    break;
  default:
    result = "";
    // Debug unknown values
    // Serial.print("⚠️ Unknown value in findElement: ");
    // Serial.println(target);
    break;
  }
  
  return result;
}
