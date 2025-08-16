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
  wdt_enable(WDTO_1S); //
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

    // giai ma ra thanh tung thanh phan
    for (size_t i = 0; i < DATA_SIZE; i++)
    {
      if (i < 6)
      {
        donGia = donGia + findElement(data[i]);
      }
      else if (i >= 6 && i < 12)
      {
        // in don gia ra
        soLit = soLit + findElement(data[i]);
      }
      else if (i >= 12 && i < DATA_SIZE)
      {
        // in cai cuoi ra
        thanhTien = thanhTien + findElement(data[i]);
        // if(thanhTien =="." && i==12) return; // loai nhiu
      }
    }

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
    else if (counter > 0 && data[0] == 0)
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
  Wire.beginTransmission(8); // Ð?a ch? c?a thi?t b? slave (8 trong ví d? này)
  // G?i m?ng d? li?u
  Wire.write((dataToSend).c_str());

  int transmissionStatus = Wire.endTransmission(); // K?t thúc truy?n và ki?m tra tình tr?ng

  if (transmissionStatus == 0)
  {
    Serial.println("Du lieu duoc goi thanh cong qua i2c.");
  }
  else
  {
    Serial.print("Loi goi du lieu qua i2c. Ma loi: ");
    Serial.println(transmissionStatus);
  }
}

const char *findElement(int target)
{
  switch (target)
  {
  case 63:
    return "0";
  case 191:
    return "0.";
  case 6:
    return "1";
  case 134:
    return "1.";
  case 91:
    return "2";
  case 219:
    return "2.";
  case 79:
    return "3";
  case 207:
    return "3.";
  case 102:
    return "4";
  case 230:
    return "4.";
  case 109:
    return "5";
  case 237:
    return "5.";
  case 125:
    return "6";
  case 253:
    return "6.";
  case 127:
    return "8";
  case 255:
    return "8.";
  case 111:
    return "9";
  case 239:
    return "9.";
  case 136:
    return "A";
  case 140:
    return "P";
  case 161:
    return "d";
  case 198:
    return "C";
  case 135:
    return "7.";
  case 7:
    return "7";
  case 119:
    return "$";
  case 163:
    return "o";
  case 121:
    return "E";
  case 137:
    return "H";
  case 142:
    return "F";
  case 156:
    return "*";
  case 194:
    return "G";
  case 128:
    return ".";
  case 99:
    return "L";
  default:
    return "";
  }
}