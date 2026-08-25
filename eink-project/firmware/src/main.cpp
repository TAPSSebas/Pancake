#include <WiFi.h>
#include <HTTPClient.h>
#include <GxEPD2_3C.h>
#include <GxEPD2_750c_86BF.h>

// =================== EDIT THESE ===================
const char* WIFI_SSID     = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Point this at your ZimaOS server's IP and port
const char* SERVER_URL = "http://YOUR_SERVER_IP:5000/api/image/raw";

// How often to check for a new image (minutes)
const uint32_t SLEEP_MINUTES = 15;

// Pin wiring between the breakout board and your Seeed XIAO.
// Edit these to match how you actually wired it.
#define PIN_CS   5
#define PIN_DC   17
#define PIN_RST  16
#define PIN_BUSY 4
// ====================================================

GxEPD2_3C<GxEPD2_750c_86BF, GxEPD2_750c_86BF::HEIGHT> display(
  GxEPD2_750c_86BF(PIN_CS, PIN_DC, PIN_RST, PIN_BUSY)
);

const uint16_t WIDTH = 800;
const uint16_t HEIGHT = 480;

bool connectWiFi()
{
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(250);
    Serial.print(".");
    if (millis() - start > 20000)
    {
      Serial.println("\nWiFi connect timed out");
      return false;
    }
  }
  Serial.println("\nWiFi connected, IP: " + WiFi.localIP().toString());
  return true;
}

// Downloads the raw pixel stream from the server (one byte per pixel: 0=white,
// 1=black, 2=red) and draws it straight onto the display as it arrives.
void fetchAndShowImage()
{
  HTTPClient http;
  http.begin(SERVER_URL);
  int httpCode = http.GET();

  if (httpCode != 200)
  {
    Serial.printf("HTTP GET failed, code %d\n", httpCode);
    http.end();
    return;
  }

  WiFiClient* stream = http.getStreamPtr();

  display.setFullWindow();
  display.firstPage();
  do
  {
    display.fillScreen(GxEPD_WHITE);
    for (uint16_t y = 0; y < HEIGHT; y++)
    {
      for (uint16_t x = 0; x < WIDTH; x++)
      {
        while (!stream->available()) { delay(1); }
        uint8_t code = stream->read();

        uint16_t color = GxEPD_WHITE;
        if (code == 1) color = GxEPD_BLACK;
        else if (code == 2) color = GxEPD_RED;

        display.drawPixel(x, y, color);
      }
    }
  } while (display.nextPage());

  http.end();
  Serial.println("Image displayed.");
}

void setup()
{
  Serial.begin(115200);
  delay(200);

  display.init(115200, true, 2, false);

  if (connectWiFi())
  {
    fetchAndShowImage();
  }
  else
  {
    Serial.println("Skipping image fetch, no WiFi.");
  }

  display.hibernate();

  Serial.println("Going to sleep...");
  esp_sleep_enable_timer_wakeup((uint64_t)SLEEP_MINUTES * 60ULL * 1000000ULL);
  esp_deep_sleep_start();
}

void loop()
{
  // never reached — setup() ends in deep sleep, and the chip restarts
  // setup() fresh on each wake
}
