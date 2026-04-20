/**************************************************************************
  Project: Lunar Lander
  Authors: Peter Vitaz
  Date: 2026-03-30
  Based on: https://bhoite.com/sculptures/cumin-lander/

  Libraries used: Adafruit SSD1306 OLED display library, Adafruit GFX graphics library
 
 **************************************************************************/

#include <WiFi.h>
#include "time.h"
//#include "secrets.h"
#include <Adafruit_SSD1306.h>
#include <Adafruit_GFX.h>
#include "DSEG7_Classic_Mini_Regular_15.h"
#include "TomThumb.h"
#include <Adafruit_SHT31.h>
#include "FS.h"
#include "SD.h"
#include "SPI.h"

#define RED_LED   D6
#define GREEN_LED D2
#define speakerPin D0

int notes[] = 
{0,
/* C,  C#,   D,  D#,   E,   F,  F#,   G,  G#,   A,  A#,   B */
3817,3597,3401,3205,3030,2857,2703,2551,2404,2273,2146,2024,   // 3 (1-12)
1908,1805,1701,1608,1515,1433,1351,1276,1205,1136,1073,1012,   // 4 (13-24)
 956, 903, 852, 804, 759, 716, 676, 638, 602, 568, 536, 506,   // 5 (25-37)
 478, 451, 426, 402, 379, 358, 338, 319, 301, 284, 268, 253,   // 6 (38-50)
 239, 226, 213, 201, 190, 179, 169, 159, 151, 142, 134, 127 }; // 7 (51-62)

#define NOTE_G3  2551
#define NOTE_G4  1276
#define NOTE_C5  956
#define NOTE_E5  759
#define NOTE_G5  638
#define RELEASE  20
#define BPM      100

// notes in the melody:
int melody[] = {NOTE_E5,NOTE_E5,0,NOTE_E5,0,NOTE_C5,NOTE_E5,0,NOTE_G5,0,0,NOTE_G4};

// note durations: 4 = quarter note, 2 = half note, etc.:
int noteDurations[] = {4,4,4,4,4,4,4,4,4,2,4,4};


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

// Terminal output settings
int lineCount = 0;
const int MAX_LINES = 4;
String terminalLines[MAX_LINES];

// SHT31 sensor
bool enableHeater = false;
uint8_t loopCnt = 0;

Adafruit_SHT31 sht31 = Adafruit_SHT31();

int prevSecond = 0;

// Variable to store Name and Password WIFI
char ssid[15];
char password[15];
// Settings bits: Enable, Sunday, Monday, Tuesday, Wednesday, Thursday, Friday, Saturday
struct {
    int hour = 12;
    int min = 0;
    bool enable = false;
    bool sunday = false;
    bool monday = false;
    bool tuesday = false;
    bool wednesday = false;
    bool thursday = false;
    bool friday = false;
    bool saturday = false;
} myAlarm;

/**************************************************************************
  Declaration of Functions
  **************************************************************************/
boolean connectToWiFi();
void disconnectWifi();
void printLocalTime();  
void updateDisplay();
void addToTerminal(String newText); 
void readFile(fs::FS &fs, const char *path);

/**************************************************************************
  SETUP AND LOOP
  **************************************************************************/
void setup() {
    delay(1000); // Wait for a moment to ensure everything is ready
    Serial.begin(115200);
    delay(1000);
    Serial.println("Lunar Lander Starting...");

    // SSD1306_SWITCHCAPVCC = generate display voltage from 3.3V internally
    if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
        Serial.println(F("SSD1306 allocation failed"));
        for(;;); // Don't proceed, loop forever
    }

    // Clear the buffer
    display.clearDisplay();  
    display.setTextSize(1);      // Normal 1:1 pixel scale
    display.setTextColor(SSD1306_WHITE); // Draw white text
    display.println("Lunar Lander");
    display.display();      // REFRESH DISPLAY Drawing operations are not visible until this function is called.
    delay(2000);

    addToTerminal(String("Lunar Lander Starting..."));
    
    pinMode(GREEN_LED,OUTPUT);  //external LED active high
    pinMode(RED_LED,OUTPUT);    //external LED active high
  
    digitalWrite(speakerPin,LOW);
    for (int thisNote = 0; thisNote < 12; thisNote++) {

        // to calculate the note duration, take one second
        // divided by the note type.
        // e.g. quarter note = 1000 / 4, eighth note = 1000/8, etc.
        int noteDuration = 60*1000/BPM/noteDurations[thisNote];
        tone(speakerPin, (melody[thisNote]!=0)?(500000/melody[thisNote]):0,noteDuration-RELEASE);

        // blocking delay needed because tone() does not block
        delay(noteDuration);
    }

    noTone(speakerPin);
    
    //  tone(speakerPin,1000,100);
    //  delay(50);
    //  tone(speakerPin,4000,200);

    //turn OFF all LEDs
    digitalWrite(GREEN_LED,LOW);
    digitalWrite(RED_LED,LOW);
    
    //pinMode(speakerPin,OUTPUT);

    // SD card initialization
    if (!SD.begin()) {
        Serial.println("Card Mount Failed");
        addToTerminal(String("Card Mount Failed"));
        return;
    }
    uint8_t cardType = SD.cardType();

    if (cardType == CARD_NONE) {
        Serial.println("No SD card attached");
        addToTerminal(String("No SD card attached"));
        return;
    }

    Serial.print("SD Card Type: ");
    addToTerminal(String("SD Card Type: "));
    if (cardType == CARD_MMC) {
        Serial.println("MMC");
        addToTerminal(String("MMC"));
    } else if (cardType == CARD_SD) {
        Serial.println("SDSC");
        addToTerminal(String("SDSC"));
    } else if (cardType == CARD_SDHC) {
        Serial.println("SDHC");
        addToTerminal(String("SDHC"));
    } else {
        Serial.println("UNKNOWN");
        addToTerminal(String("UNKNOWN"));
    }
    // Read setup values from CSV file on SD card
    readFile(SD, "/setup.csv");
    // Try to connect to WiFi and get time from NTP server
    bool status = connectToWiFi();

    if (status) {
        Serial.println("Connected to WiFi, getting time...");
        addToTerminal(String("Connected to WiFi, getting time..."));
        // Init and get the time
        configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
        prevSecond = timeinfo.tm_sec;
        printLocalTime();
        disconnectWifi();
    } else {
        Serial.println("Failed to connect to WiFi, proceeding without time sync..."); 
        Serial.println("Setting time manually to 2026-03-30 12:00:00"); 
        addToTerminal(String("Failed to connect to WiFi, proceeding without time sync..."));
        addToTerminal(String("Setting time manually to 2026-03-30 12:00:00"));
        //delay(2000);
        timeinfo.tm_year = 2026 - 1900; // tm_year is years since 1900
        timeinfo.tm_mon = 3 - 1;        // tm_mon is months since January (0-11)
        timeinfo.tm_mday = 30;          // tm_mday is day of the month (1-31)
        timeinfo.tm_hour = 12;       // tm_hour is hours since midnight (0-23)
        timeinfo.tm_min = 0;        // tm_min is minutes after the hour (0-59)
        timeinfo.tm_sec = 0;        // tm_sec is seconds after the minute (0-59)
        timeinfo.tm_isdst = 0;     // tm_isdst is Daylight Saving Time flag
        
        time_t t = mktime(&timeinfo);
        if (t == -1) {
            Serial.println("Failed to make time");
            addToTerminal(String("Failed to make time"));
        } else {
            struct timeval now = { .tv_sec = t };
            settimeofday(&now, NULL);
            Serial.println("Time set manually.");
            addToTerminal(String("Time set manually."));
        }
        printLocalTime();

    }
    
    // Initialize SHT31 sensor
    Serial.println("SHT31 test");
    addToTerminal(String("SHT31 test"));
    if (! sht31.begin(0x44)) {   // Set to 0x45 for alternate i2c addr
        Serial.println("Couldn't find SHT31");
        addToTerminal(String("Couldn't find SHT31"));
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
        //addToTerminal(String("Failed to obtain time"));
    } else {
        if (timeinfo.tm_sec == prevSecond) {
            delay(200); // Avoid multiple prints within the same second
        } else {
            Serial.println(&timeinfo, "%H:%M:%S");
            //addToTerminal(String("Time: ") + String(timeinfo.tm_hour) + ":" + String(timeinfo.tm_min) + ":" + String(timeinfo.tm_sec));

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

            canvas.setCursor(0, 120);
            canvas.setFont(&TomThumb); // Select custom font
            canvas.setTextSize(1);
            canvas.print(&timeinfo, "%d/%m/%y");
            //canvas.print(&timeinfo, "%x");
            display.drawBitmap(0,0,canvas.getBuffer(),128,32,1,0);
            display.display();

            if (timeinfo.tm_sec % 5 == 0) {
                Serial.println("Blinking red LED every 5 seconds");
                digitalWrite(RED_LED,HIGH);
                delay(5);
                digitalWrite(RED_LED,LOW);
            }
            
     
            // Toggle heater enabled state every 30 seconds
            // An ~3.0 degC temperature increase can be noted when heater is enabled
            if (loopCnt >= 30) {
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

            prevSecond = timeinfo.tm_sec;
        }
    }
  
    //delay(990);

}


/**************************************************************************
  Definition of Functions
  **************************************************************************/
boolean connectToWiFi() {
    int counter = 0;

    Serial.print("Connecting to WiFi network: ");
    Serial.println(ssid);
    //addToTerminal(String("Connecting to WiFi network: "));
    //addToTerminal(String(ssid));

    WiFi.begin(ssid, password);

    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
        counter++;
        if (counter > 20) {
        Serial.println("\nFailed to connect to WiFi");
        addToTerminal(String("\nFailed to connect to WiFi"));
        return false; 
        }
    }

    Serial.println("\nWiFi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
    addToTerminal(String("\nWiFi connected!"));
    addToTerminal(String("IP address: "));    
    addToTerminal(WiFi.localIP().toString());
    return true;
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

void updateDisplay() {
  display.clearDisplay();
  display.setCursor(0, 0);
  for(int i = 0; i < MAX_LINES; i++){
    display.println(terminalLines[i]);
  }
  display.display();
}

void addToTerminal(String newText){
  if (lineCount < MAX_LINES) {
    terminalLines[lineCount] = newText;
    lineCount++;
  } else {
    // Shift all lines up by one
    for (int i = 0; i < MAX_LINES - 1; i++) {
      terminalLines[i] = terminalLines[i + 1];
    }
    terminalLines[MAX_LINES - 1] = newText;
  }
  updateDisplay();
}

void readFile(fs::FS &fs, const char *path) {
  
    // Buffer to store the line read from the file
    String line = "";

    Serial.printf("Reading file: %s\n", path);

    File file = fs.open(path);
    if (!file) {
        Serial.println("Failed to open file for reading");
        return;
    }
  
    while (file.available()) {
    
        // Read one line
        line = file.readStringUntil('\n');
        // Ignore comments
        if (line.charAt(0) != '#') {
            
            // Extract the first token
            Serial.println(line);
        
            // Length (with one extra character for the null terminator)
            int str_len = line.length() + 1; 

            // Prepare the character array (the buffer) 
            char char_array[str_len];

            // Copy it over String to char array (buffer) 
            line.toCharArray(char_array, str_len);

            // Use strtok to split the line into tokens based on the comma delimiter
            char * token = strtok(char_array, ",");
            // Copy the first token to ssid and password variables, ensuring we don't exceed the buffer size
            strncpy(ssid, token, sizeof(ssid) - 1);
            ssid[sizeof(ssid) - 1] = '\0'; // Manually adding a terminating character
            Serial.println(ssid);
        
            token = strtok(NULL, ",");
        
            strncpy(password, token, sizeof(password) - 1);
            password[sizeof(password) - 1] = '\0'; // Manually adding a terminating character
            Serial.println(password);
            delay(1000);
            token = strtok(NULL, ",");
            // Convert the remaining tokens to alarm settings
            myAlarm.hour = atoi(token); 
            token = strtok(NULL, ",");
            myAlarm.min = atoi(token); 
            token = strtok(NULL, ",");
            // Convert the binary string to an integer and extract the alarm settings using bitwise operations
            int alarmSettings = (int)strtol(token + 2, NULL, 2);
        
            myAlarm.enable    = (alarmSettings & 0b10000000) == 0 ? false : true;
            myAlarm.sunday    = (alarmSettings & 0b01000000) == 0 ? false : true;
            myAlarm.monday    = (alarmSettings & 0b00100000) == 0 ? false : true;
            myAlarm.tuesday   = (alarmSettings & 0b00010000) == 0 ? false : true;
            myAlarm.wednesday = (alarmSettings & 0b00001000) == 0 ? false : true;
            myAlarm.thursday  = (alarmSettings & 0b00000100) == 0 ? false : true;
            myAlarm.friday    = (alarmSettings & 0b00000010) == 0 ? false : true;
            myAlarm.saturday  = (alarmSettings & 0b00000001) == 0 ? false : true;
            
            while(token != NULL) {
                //Serial.println(token);
                token = strtok(NULL, ",");
            }
        }
    }
    Serial.println("File close.");
    file.close();
}