#include <WiFi.h>
#include <WiFiUdp.h>

#include <SPI.h>
#include <MD_MAX72xx.h>

// ---------- WiFi ----------

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

const uint16_t localPort = 5300;

// ---------- MAX7219 ----------

#define HARDWARE_TYPE MD_MAX72XX::FC16_HW

#define MAX_DEVICES 1

#define CLK_PIN 18
#define DATA_PIN 23
#define CS_PIN 5


float rpm = 0;

float maxSeenRPM = 0;

bool flashState = false;

unsigned long flashTimer = 0;

float learnedRedline = 0;

unsigned long lastPeakTime = 0;

MD_MAX72XX mx(HARDWARE_TYPE, CS_PIN, MAX_DEVICES);

WiFiUDP udp;

int lastGear = -1;


// ---------- FONTS ----------

// Reverse
const uint8_t GEAR_R[8] =
{
  B01111000,
  B01000100,
  B01000100,
  B01111000,
  B01010000,
  B01001000,
  B01000100,
  B00000000
};

// Neutral
const uint8_t GEAR_N[8] =
{
  B01000010,
  B01100010,
  B01010010,
  B01001010,
  B01000110,
  B01000010,
  B01000010,
  B00000000
};

// 1
const uint8_t GEAR_1[8] =
{
  B00110000,
  B01110000,
  B00110000,
  B00110000,
  B00110000,
  B00110000,
  B01111100,
  B00000000
};

// 2
const uint8_t GEAR_2[8] =
{
  B00111100,
  B01100110,
  B00000110,
  B00001100,
  B00011000,
  B00110000,
  B01111110,
  B00000000
};

// 3
const uint8_t GEAR_3[8] =
{
  B00111100,
  B01100110,
  B00000110,
  B00011100,
  B00000110,
  B01100110,
  B00111100,
  B00000000
};

// 4
const uint8_t GEAR_4[8] =
{
  B00001100,
  B00011100,
  B00101100,
  B01001100,
  B01111110,
  B00001100,
  B00001100,
  B00000000
};

// 5
const uint8_t GEAR_5[8] =
{
  B01111110,
  B01100000,
  B01111100,
  B00000110,
  B00000110,
  B01100110,
  B00111100,
  B00000000
};

// 6
const uint8_t GEAR_6[8] =
{
  B00111100,
  B01100000,
  B01111100,
  B01100110,
  B01100110,
  B01100110,
  B00111100,
  B00000000
};

// 7
const uint8_t GEAR_7[8] =
{
  B01111110,
  B00000110,
  B00001100,
  B00011000,
  B00110000,
  B00110000,
  B00110000,
  B00000000
};

const uint8_t GEAR_8[8] =
{
  B00111100,
  B01100110,
  B01100110,
  B00111100,
  B01100110,
  B01100110,
  B00111100,
  B00000000
};


void updateRPMEffects()
{
  // ---------- Learn current car redline ----------

  if (rpm > learnedRedline)
  {
    learnedRedline = rpm;
    lastPeakTime = millis();
  }

  // If RPM stays low for 3 seconds,
  // assume a new car was selected

  if (rpm < 1500)
  {
    if (millis() - lastPeakTime > 3000)
    {
      learnedRedline = rpm;
    }
  }

  // ---------- Brightness ----------

  int intensity;

  float percent = rpm / learnedRedline;

  if (percent < 0.30)
    intensity = 2;

  else if (percent < 0.60)
    intensity = 5;

  else if (percent < 0.80)
    intensity = 9;

  else if (percent < 0.95)
    intensity = 12;

  else
    intensity = 15;

  mx.control(MD_MAX72XX::INTENSITY, intensity);


  // ---------- Rev limiter ----------

  bool revLimiter = percent >= 0.97;

  if (revLimiter)
  {
    if (millis() - flashTimer >= 35)
    {
      flashTimer = millis();

      flashState = !flashState;

      if (flashState)
      {
        displayGear(lastGear);
      }
      else
      {
        mx.clear();
        mx.update();
      }
    }

    return;
  }


  // ---------- Restore display ----------

  if (flashState)
  {
    flashState = false;

    displayGear(lastGear);
  }
}
// ---------- DRAW FUNCTION ----------

// MIRROR + ROTATE 90° CLOCKWISE

void drawBitmap(const uint8_t bmp[])
{
  mx.clear();

  for (int row = 0; row < 8; row++)
  {
    for (int col = 0; col < 8; col++)
    {
      bool pixel = bitRead(bmp[row], 7 - col);

      if (pixel)
      {
        // Mirror horizontally
        int mirrorCol = 7 - col;

        // Rotate -90° (counter-clockwise)
        int newRow = 7 - mirrorCol;
        int newCol = row;

        mx.setPoint(newRow, newCol, true);
      }
    }
  }

  mx.update();
}


// ---------- DISPLAY GEAR ----------

void displayGear(uint8_t gear)
{
  switch (gear)
  {
    case 0:
      drawBitmap(GEAR_R);
      break;

    case 1:
      drawBitmap(GEAR_1);
      break;

    case 2:
      drawBitmap(GEAR_2);
      break;

    case 3:
      drawBitmap(GEAR_3);
      break;

    case 4:
      drawBitmap(GEAR_4);
      break;

    case 5:
      drawBitmap(GEAR_5);
      break;

    case 6:
      drawBitmap(GEAR_6);
      break;

    case 7:
      drawBitmap(GEAR_7);
      break;

    case 8:
      drawBitmap(GEAR_8);
      break;

    default:
      mx.clear();
      break;
  }
}


// ---------- SETUP ----------

void setup()
{
  Serial.begin(115200);

  SPI.begin(CLK_PIN, -1, DATA_PIN, CS_PIN);

  mx.begin();

  mx.control(MD_MAX72XX::INTENSITY, 4);

  mx.clear();

  Serial.println("Connecting WiFi...");

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);

    Serial.print(".");
  }

  Serial.println();

  Serial.println("WiFi Connected");

  Serial.print("IP: ");

  Serial.println(WiFi.localIP());

  udp.begin(localPort);

  Serial.print("UDP Port: ");

  Serial.println(localPort);

  displayGear(0);
}


// ---------- LOOP ----------

void loop()
{
  int packetSize = udp.parsePacket();

  if (packetSize <= 319)
    return;

  byte buffer[512];

  int bytesRead = udp.read(buffer, sizeof(buffer));

  if (bytesRead <= 319)
    return;

  // Read RPM
  rpm = *(float*)&buffer[16];

  // Read gear
  uint8_t gear = buffer[319];

  // Update display ONLY if gear changed
  if (gear != lastGear)
{
  lastGear = gear;
}

// Only draw continuously when NOT at rev limiter

if (rpm < 9200)
{
  displayGear(lastGear);
}

updateRPMEffects();
Serial.printf("RPM=%.0f  MAX=%.0f\n", rpm, maxSeenRPM);
Serial.printf("Gear=%d RPM=%.0f\n", gear, rpm);
}