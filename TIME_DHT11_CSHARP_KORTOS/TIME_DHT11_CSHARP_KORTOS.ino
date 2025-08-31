#include <WiFi.h>
#include <time.h>
#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <SPI.h>
#include "SimpleDHT.h"
#include "Font_Data.h"

#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 4
#define CLK_PIN 18
#define DATA_PIN 19
#define CS_PIN 5
#define SPEED_TIME 75
#define PAUSE_TIME 0
#define MAX_MESG 20

MD_Parola P = MD_Parola(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);
String inputString = "";
boolean stringComplete = false;
String commandString = "";
boolean isConnected = false;
String text = "";

int pinDHT11 = 23;
SimpleDHT11 dht11(pinDHT11);

const char* ssid = "T1";
const char* password = "";

int timezone = 7 * 3600;
int dst = 0;
uint16_t h, m;
uint8_t dow;
int day;
uint8_t month;
String year;
char szTime[9];
char szMesg[MAX_MESG + 1] = "";

uint8_t degC[] = {6, 3, 3, 56, 68, 68, 68};

/* Hàm chuyển đổi số tháng thành chuỗi viết tắt tiếng Anh. */
char *mon2str(uint8_t mon, char *psz, uint8_t len)
{
  static const char str[][4] PROGMEM =
  {
    "Jan", "Feb", "Mar", "Apr", "May", "Jun",
    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
  };

  *psz = '\0';
  mon--;
  if (mon < 12)
  {
    strncpy_P(psz, str[mon], len);
    psz[len] = '\0';
  }

  return(psz);
}

/* Hàm chuyển đổi số thứ thành chuỗi viết bằng tiếng Anh. */
char *dow2str(uint8_t code, char *psz, uint8_t len)
{
  static const char str[][10] PROGMEM =
  {
    "Sunday", "Monday", "Tuesday", "Wednesday",
    "Thursday", "Friday", "Saturday"
  };

  *psz = '\0';
  code--;
  if (code < 7)
  {
    strncpy_P(psz, str[code], len);
    psz[len] = '\0';
  }

  return(psz);
}

/* Hàm lấy thời gian hiện tại và định dạng thành chuỗi. */
void getTime(char *psz, bool f = true)
{
  time_t now = time(nullptr);
  struct tm* p_tm = localtime(&now);
  h = p_tm->tm_hour;
  m = p_tm->tm_min;
  sprintf(psz, "%02d%02d", h, m);
}

/* Hàm lấy ngày tháng năm hiện tại và định dạng thành chuỗi. */
void getDate(char *psz)
{
  char  szBuf[10];
  time_t now = time(nullptr);
  struct tm* p_tm = localtime(&now);
      dow = p_tm->tm_wday+1;
      day = p_tm->tm_mday;
      month = p_tm->tm_mon + 1;
  sprintf(psz, "%d %s %04d", day, mon2str(month, szBuf, sizeof(szBuf)-1), (p_tm->tm_year + 1900));
}

/* Hàm đọc độ ẩm từ cảm biến DHT11 và định dạng thành chuỗi. */
void getHumidit(char *psz)
{ 
  byte temperature = 0;
  byte humidity = 0;
  int err = SimpleDHTErrSuccess;
  if ((err = dht11.read(&temperature, &humidity, NULL)) != SimpleDHTErrSuccess) {
    delay(100);
    return;
  }
        float  hu = ((int)humidity);
          dtostrf(hu, 3, 0, szMesg);
          strcat(szMesg, " %RH");
}

/* Hàm đọc nhiệt độ từ cảm biến DHT11 và định dạng thành chuỗi. */
void getTemperatur(char *psz)
{
  byte temperature = 0;
  byte humidity = 0;
  int err = SimpleDHTErrSuccess;
  if ((err = dht11.read(&temperature, &humidity, NULL)) != SimpleDHTErrSuccess) {
    delay(100);
    return;
  }
        float t = ((int)temperature);
          dtostrf(t, 3, 0, szMesg);
          strcat(szMesg, " $");
}

/* Thực hiện kết nối WiFi, cài đặt LED matrix, và hiển thị thông tin nếu có kết nối với C#. */
void setup()
{
  Serial.begin(115200);
  delay(10);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  delay(2000);
  getTimentp();

  Serial.println("");
  Serial.println("WiFi connected");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());
  delay(3000);
  getTimentp();

  P.begin();
  P.displayText("Ready to connect", PA_CENTER, 50, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);

  P.begin(3);
  P.setInvert(false);

  P.setZone(0, 0, 1);
  P.setZone(1, 2, 3);
  P.setFont(1, numeric7Seg);
  P.setFont(2, numeric7Se);
  P.displayZoneText(1, szTime, PA_CENTER, SPEED_TIME, 0, PA_PRINT, PA_NO_EFFECT);
  P.displayZoneText(0, szMesg, PA_CENTER, SPEED_TIME, 0, PA_PRINT, PA_SCROLL_LEFT);

  P.addChar('$', degC);
  getDate(szMesg);
  getTime(szTime);
}

void loop()
{
  static uint32_t lastTime = 0;
  static uint8_t display = 0;
  static bool flasher = false;

  P.displayAnimate();

  if (P.getZoneStatus(0))
  {
    switch (display)
    {
    case 0:
      P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
      display++;
      dow2str(dow, szMesg, MAX_MESG);
      break;

    case 1:
      P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
      display++;
      getDate(szMesg);
      break;

    case 2:
      P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
      display++;
      getTemperatur(szMesg);
      break;

    default:
      P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
      display = 0;
      getHumidit(szMesg);
      break;
    }

    P.displayReset(0);
  }

  if (millis() - lastTime >= 1000)
  {
    lastTime = millis();
    getTime(szTime, flasher);
    flasher = !flasher;

    P.displayReset(1);
    P.displayReset(2);
  }

  if (stringComplete)
  {
    stringComplete = false;
    getCommand();
    if (commandString.equals("1"))
    {
      P.displayReset();
      P.displayText("Bat dau", PA_CENTER, 50, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
      inputString = "";
    }
    else if (commandString.equals("0"))
    {
      P.displayReset();
      P.displayText("Ket thuc", PA_CENTER, 50, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
      inputString = "";
    }
    else if (commandString.equals("2"))
    {
      P.displayReset();
      P.displayText(text.c_str(), PA_CENTER, 50, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
      inputString = "";
    }
    else if (commandString.equals("3"))
    {
      inputString = "";
    }
  }
}

void getCommand()
{
  if (inputString.length() > 0)
  {
    commandString = inputString.substring(1, 2);
    text = inputString.substring(3, inputString.length() - 1);
  }
}

String getTextToPrint()
{
  if (inputString.length() > 0)
  {
    return inputString.substring(1, 3);
  }
  return "";
}

void serialEvent()
{
  while (Serial.available())
  {
    char inChar = (char)Serial.read();
    inputString += inChar;
    if (inChar == '\n')
    {
      stringComplete = true;
    }
  }
}

void getTimentp()
{
  configTime(timezone, dst, "pool.ntp.org", "time.nist.gov");

  while (!time(nullptr))
  {
    delay(500);
    Serial.print(".");
  }
  Serial.print("Time Update");
}