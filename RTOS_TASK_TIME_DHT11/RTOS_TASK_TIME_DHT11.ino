#include <WiFi.h>
#include <time.h>
#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <SPI.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "SimpleDHT.h"  
#include "Font_Data.h"

#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 4
#define CLK_PIN   18
#define DATA_PIN  19
#define CS_PIN    5
                
// DHT config.
int pinDHT11 = 23;
SimpleDHT11 dht11(pinDHT11);

// Arbitrary output pins
MD_Parola P = MD_Parola(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);

#define SPEED_TIME  75
#define PAUSE_TIME  0
#define MAX_MESG  20

void displayTask(void *pvParameters);
void timeTask(void *pvParameters);

TaskHandle_t DisplayTask;
TaskHandle_t TimeTask;

const char* ssid = "T1";
const char* password = "";

int timezone = 7 * 3600; // UTC+7 giờ Việt Nam
int dst = 0;             // Không có Daylight Saving Time
uint16_t  h, m;
uint8_t dow;
int  day;
uint8_t month;
String  year;
// Global variables
char szTime[9];    // mm:ss\0
char szMesg[MAX_MESG+1] = "";

uint8_t degC[] = { 6, 3, 3, 56, 68, 68, 68 }; // Deg C

char *mon2str(uint8_t mon, char *psz, uint8_t len)
// Get a label from PROGMEM into a char array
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

void getTime(char *psz, bool f = true)
{
  time_t now = time(nullptr);
  struct tm* p_tm = localtime(&now);
  h = p_tm->tm_hour;
  m = p_tm->tm_min;
  sprintf(psz, "%02d%02d", h, m);
}

void getDate(char *psz)
// Code for reading clock date
{
  char  szBuf[10];
  time_t now = time(nullptr);
  struct tm* p_tm = localtime(&now);
      dow = p_tm->tm_wday+1;
      day = p_tm->tm_mday;
      month = p_tm->tm_mon + 1;
  sprintf(psz, "%d %s %04d", day, mon2str(month, szBuf, sizeof(szBuf)-1), (p_tm->tm_year + 1900));
}
void getHumidit(char *psz)
// Code for reading clock date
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
void getTemperatur(char *psz)
// Code for reading clock date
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

void setup(void)
{
    Serial.begin(115200);
    delay(10);

    // We start by connecting to a WiFi network
    Serial.println();
    Serial.println();
    Serial.print("Connecting to ");
    Serial.println(ssid);

    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
      delay(500);
      Serial.print(".");
    }
    delay(2000);  // Đảm bảo wifi kết nối ổn định
    getTimentp();

    Serial.println("");
    Serial.println("WiFi connected");
    Serial.println("IP address: ");
    Serial.println(WiFi.localIP());
  delay(3000);
  getTimentp();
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

  xTaskCreatePinnedToCore(displayTask, "DisplayTask", 8000, NULL, 1, &DisplayTask, 0);
  xTaskCreatePinnedToCore(timeTask, "TimeTask", 8000, NULL, 1, &TimeTask, 1);
}

void getTimentp()
{

  configTime(timezone, dst, "pool.ntp.org","time.nist.gov");

  while(!time(nullptr)){
        delay(500);
        Serial.print(".");
  }
        Serial.print("Time Update");
}

void displayTask(void *pvParameters)
{
  while (1)
  {
    static uint8_t  display = 0;  // current display mode
    P.displayAnimate();

    if (P.getZoneStatus(0))
    {
      switch (display)
      {
      case 0: // Thứ
        P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
        display++;
        dow2str(dow, szMesg, MAX_MESG);
        break;

      case 1: // Ngày tháng năm
        P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
        display++;
        getDate(szMesg);
        break;

      case 2: // Nhiệt độ
        P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
        display++;
        getTemperatur(szMesg);
        break;

      default: // Độ ẩm
        P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
        display = 0;
        getHumidit(szMesg);
        break;
      }

      P.displayReset(0);
    }

    vTaskDelay(pdMS_TO_TICKS(100)); // Adjust the delay as needed
  }
}

void timeTask(void *pvParameters)
{
  while (1)
  {
    static uint32_t lastTime = 0; // millis() memory
    static bool flasher = false;  // seconds passing flasher
    if (millis() - lastTime >= 1000)
    {
      lastTime = millis();
      getTime(szTime, flasher);
      flasher = !flasher;

      P.displayReset(1);
      P.displayReset(2);
    }

    vTaskDelay(pdMS_TO_TICKS(1000)); // Adjust the delay as needed
  }
}

void loop(void)
{}