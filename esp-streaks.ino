#include <EEPROM.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <time.h>
#include <Adafruit_NeoPixel.h>
#include "index_html.h"

// 1: ADD TIME OFFSET.
#define TIME_OFFSET -4

#define COLOR_1 strip.Color(128, 100, 80)
#define COLOR_2 strip.Color(225,79,30)
#define COLOR_3 strip.Color(237,119,16)

// 2: ADD NETWORK INFO.
const char* ssid = "Fios-Wm3tQ";
const char* password = "vie938zap765yet";

//////////////////////////////////////////////////////////

#define LED_PIN    5
#define LED_COUNT  64

#define CURRENT_TIME (time(nullptr) + TIME_OFFSET * 3600)

/////////////////////// STORAGE //////////////////////////

struct Data {
  uint64_t jobSearch; // each bit represents a day. most recent day, right most bit
  uint64_t drawing;
  time_t lastLogged; // how many days since started recording
  time_t startDate; // the time/date the streak started
};

Data history;

void saveHistory() {
  EEPROM.put(0, history);
  EEPROM.commit();
}

void loadHistory() {
  EEPROM.get(0, history);
}

void offTimeCatchup() {
  // returns the number of date changes passed since last logged.
  int daysOff = CURRENT_TIME / 86400 - history.lastLogged / 86400;
  
  if (daysOff > 0) {
    Serial.print("Off for");
    Serial.print(daysOff);
    Serial.println("day(s)... catching up");

    history.drawing <<= daysOff;
    history.jobSearch <<= daysOff;
  }
}

bool midnightUpdateDone = true;
void checkForNewDay() {
  if(CURRENT_TIME % 86400 < 60) {
    if(!midnightUpdateDone) {
      history.jobSearch <<= 1;
      history.drawing <<= 1;
      midnightUpdateDone = true;
    }
  } else {
    midnightUpdateDone = false;
  }
}

void logHabit(uint64_t * counter) {
    if(*counter & 1) return;
    *counter |= 1ULL;
    history.lastLogged = CURRENT_TIME;
    saveHistory();
}

/////////////////////// LIGHTS //////////////////////////

Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

void setupLights() {
  strip.begin();           // Initialize NeoPixel strip
  strip.show();            // Turn OFF all pixels initially
  strip.setBrightness(5); // 0-255 brightness
}

void display() {
  uint64_t h1 = history.drawing;
  uint64_t h2 = history.jobSearch;

  int daysActive = CURRENT_TIME / 86400 - history.startDate / 86400;
  if (daysActive > 63) daysActive = 63;

  // clear the board
  strip.fill(strip.Color(0, 0, 0));

  for(int i = daysActive; i >= 0; i--) {
    if (h1 & 1 && h2 & 1) {
      strip.setPixelColor(i, COLOR_1);
    } else if (h1 & 1) {
      strip.setPixelColor(i, COLOR_2);
    } else if (h2 & 1) {
      strip.setPixelColor(i, COLOR_3);
    }

    h1 >>= 1;
    h2 >>= 1;
  }

  //blinking cursor
  if(time(nullptr) % 2)
    strip.setPixelColor(daysActive, COLOR_1);

  strip.show();
  // Serial.print("showing: ");
  // Serial.println(num);
}

int animationState = 0;
void load() {
    strip.fill(strip.Color(0, 0, 0));
    strip.setPixelColor(animationState, COLOR_1);
    strip.show();

    animationState = (animationState + 1) % 3;

}

////////////////////// WIFI ///////////////////////////////

void connectWifi() {
  WiFi.begin(ssid, password);

  Serial.print("Connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    load();
  }
  Serial.println(" connected!");

}

ESP8266WebServer server(80);  // HTTP server runs on port 80

void startServer() {
  // Route definitions
  server.on("/", HTTP_GET, sendHomePage);
  server.on("/jobSearch", HTTP_POST, onJobPost);
  server.on("/drawing", HTTP_POST, onDrawPost);
  server.on("/reset", HTTP_POST, onResetPost);
  
  server.begin();
  Serial.println("server started!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

///////////////////// END POINTS /////////////////////////
void sendHomePage() {
  server.send(200, "text/html", MAIN_page);
}
void onJobPost() {
  logHabit(&(history.jobSearch));
  server.sendHeader("Location", "/"); // Redirect back to home
  server.send(303);
}
void onDrawPost() {
  logHabit(&(history.drawing));
  server.sendHeader("Location", "/"); // Redirect back to home
  server.send(303);
}

void onResetPost() {
  history.drawing = 0;
  history.jobSearch = 0;
  history.startDate = CURRENT_TIME;
  history.lastLogged = CURRENT_TIME;

  saveHistory();

  server.sendHeader("Location", "/"); // Redirect back to home
  server.send(303);
}

/////////////////////// DATE /////////////////////////////

// sets up time and date, synced with api.
// call time(nullptr) to get it.
void setupDate() {

  configTime(0, 0, "pool.ntp.org", "time.nist.gov"); 

  Serial.println("Waiting for time sync...");
  time_t now = time(nullptr); // returns seconds since 1970
  while (now < 3600) {  // Wait until valid (time() will return seconds since power-on until synced)
    delay(500);
    Serial.print(".");
    load();
    now = time(nullptr);
  }
  Serial.println(" time synced!");
}

/////////////////////// MAIN //////////////////////////////

void setup() {
  Serial.begin(9600);
  EEPROM.begin(512);
  loadHistory();
  setupLights();
  connectWifi();
  setupDate();
  offTimeCatchup();
  startServer();
}

void loop() {
  server.handleClient();
  checkForNewDay();
  display();
}