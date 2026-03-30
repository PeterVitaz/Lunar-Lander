/**************************************************************************
  Project: Lunar Lander
  Authors: Peter Vitaz
  Date: 2026-03-30
  Based on: https://bhoite.com/sculptures/cumin-lander/

  Libraries used: Adafruit SSD1306 OLED display library, Adafruit GFX graphics library
 
 **************************************************************************/

#include <WiFi.h>
#include "time.h"
#include "secrets.h"
#include <Adafruit_SSD1306.h>
#include <Adafruit_GFX.h>
#include "DSEG7_Classic_Mini_Regular_15.h"
#include <Adafruit_SHT31.h>


const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = 1 * 3600; // GMT+1
const int   daylightOffset_sec = 3600;

struct tm timeinfo;

// OLED display settings
#define SCREEN_WIDTH 128 // OLED display width, in pixels
#define SCREEN_HEIGHT 32 // OLED display height, in pixels
#define OLED_RESET     -1 // Reset pin # (or -1 if sharing Arduino reset pin)
#define SCREEN_ADDRESS 0x3C ///< See datasheet for Address; 0x3D for 128x64, 0x3C for 128x32
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// A GFX 1-bit canvas context for graphics
GFXcanvas1 canvas(128, 32);


// SHT31 sensor
bool enableHeater = false;
uint8_t loopCnt = 0;

Adafruit_SHT31 sht31 = Adafruit_SHT31();


void connectToWiFi() {
  Serial.print("Connecting to WiFi network: ");
  Serial.println(ssid);

  WiFi.begin(ssid, pass);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi connected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

void disconnectWifi(){
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
}

void printLocalTime(){
  
  if(!getLocalTime(&timeinfo)){
    Serial.println("Failed to obtain time");
    return;
  }

  /*
  The tm structure contains a calendar date and time broken down into its components:

  tm_sec: seconds after the minute;
  tm_min: minutes after the hour;
  tm_hour: hours since midnight;
  tm_mday: day of the month;
  tm_year: years since 1900;
  tm_wday: days since Sunday;
  tm_yday: days since January 1;
  tm_isdst: Daylight Saving Time flag;
  */
  
  Serial.println(&timeinfo);
  Serial.println(&timeinfo, "%A, %B %d %Y %H:%M:%S");
  Serial.print("Day of week: ");
  Serial.println(&timeinfo, "%A");
  Serial.print("Month: ");
  Serial.println(&timeinfo, "%B");
  Serial.print("Day of Month: ");
  Serial.println(&timeinfo, "%d");
  Serial.print("Year: ");
  Serial.println(&timeinfo, "%Y");
  Serial.print("Hour: ");
  Serial.println(&timeinfo, "%H");
  Serial.print("Hour (12 hour format): ");
  Serial.println(&timeinfo, "%I");
  Serial.print("Minute: ");
  Serial.println(&timeinfo, "%M");
  Serial.print("Second: ");
  Serial.println(&timeinfo, "%S");

  Serial.println("Time variables");
  char timeHour[3];
  strftime(timeHour,3, "%H", &timeinfo);
  Serial.println(timeHour);
  char timeWeekDay[10];
  strftime(timeWeekDay,10, "%A", &timeinfo);
  Serial.println(timeWeekDay);
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("Lunar Lander Starting...");

  // SSD1306_SWITCHCAPVCC = generate display voltage from 3.3V internally
  if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;); // Don't proceed, loop forever
  }

  // Clear the buffer
  display.clearDisplay();  
  display.display();      // REFRESH DISPLAY Drawing operations are not visible until this function is called.

 connectToWiFi();

 // Init and get the time
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  printLocalTime();
  disconnectWifi();

  Serial.println("SHT31 test");
  if (! sht31.begin(0x44)) {   // Set to 0x45 for alternate i2c addr
    Serial.println("Couldn't find SHT31");
    while (1) delay(1);
  }

  Serial.print("Heater Enabled State: ");
  if (sht31.isHeaterEnabled())
    Serial.println("ENABLED");
  else
    Serial.println("DISABLED");
}

void loop() {
  // get local time
  if(!getLocalTime(&timeinfo)){
    Serial.println("Failed to obtain time");
  }
  Serial.println(&timeinfo, "%H:%M:%S");

  float t = sht31.readTemperature();
  float h = sht31.readHumidity();

  
  
  
  canvas.fillScreen(0);
  canvas.setTextColor(SSD1306_WHITE, SSD1306_BLACK);       // Draw white text
  canvas.setRotation(1);
  canvas.drawLine(0, 10, 32, 10, SSD1306_WHITE);
  canvas.drawLine(0, 84, 32, 84, SSD1306_WHITE);
  canvas.setFont();
  canvas.setTextSize(1);
  canvas.setCursor(0, 0);            // Start at top-left corner
  canvas.print("/////");
  canvas.setFont(&DSEG7_Classic_Mini_Regular_15);
  // Display hours, minutes and seconds in 3 rows
  canvas.setCursor(5, 40);
  canvas.print(&timeinfo, "%H");

  canvas.setCursor(5, 60);
  canvas.print(&timeinfo, "%M");

  canvas.setCursor(5, 80);
  canvas.print(&timeinfo, "%S");

  canvas.setFont();
  canvas.setTextSize(1);

  if (! isnan(t)) {  // check if 'is not a number'
    Serial.print("Temp *C = "); Serial.print(int(round(t))); Serial.print("\t\t");
    canvas.setCursor(0, 90);
    canvas.print("  ");
    canvas.print(int(round(t)));
    canvas.print("C");
  } else { 
    Serial.println("Failed to read temperature");
  }
  
  if (! isnan(h)) {  // check if 'is not a number'
    Serial.print("Hum. % = "); Serial.println(int(round(h)));
    canvas.setCursor(0, 105);
    canvas.print("  ");
    canvas.print(int(round(h)));
    canvas.print("%");
    //canvas.setCursor(0, 120);
    //canvas.print("");canvas.print(pressure_hPa);canvas.print("hPa");
  } else { 
    Serial.println("Failed to read humidity");
  }
    
  display.drawBitmap(0,0,canvas.getBuffer(),128,32,1,0);
  display.display();



  delay(1000);
 
  // Toggle heater enabled state every 30 seconds
  // An ~3.0 degC temperature increase can be noted when heater is enabled
  if (loopCnt >= 60) {
    enableHeater = !enableHeater;
    sht31.heater(enableHeater);
    Serial.print("Heater Enabled State: ");
    if (sht31.isHeaterEnabled())
      Serial.println("ENABLED");
    else
      Serial.println("DISABLED");

    loopCnt = 0;
  }
  loopCnt++;

}