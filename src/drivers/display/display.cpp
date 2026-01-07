#include "display.h"
#include "pin_config.h"

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH   128
#define SCREEN_HEIGHT   64
#define OLED_ADDR     0x3C

static Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

void display_init()
{
    Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);

    if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
        return;
    }

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setRotation(2);   // Lật 180 độ

}

void display_show_status(const SystemStatus& s)
{
    display.clearDisplay();

    // Line 1: Connection
    display.setCursor(0, 0);
    display.print("MQTT: ");
    display.println(s.connected ? "CONNECTED" : "DISCONNECT");

    // Line 2: Rate
    display.setCursor(0, 10);
    display.print("Rate: ");
    display.println(s.rate);

    // Line 3: Target
    display.setCursor(0, 20);
    display.print("Target: ");
    display.println(s.target);

    // Line 4: Mode
    display.setCursor(0, 30);
    display.print("Mode: ");
    display.println(s.type);

    // Line 5: Pumping
    display.setCursor(0, 40);
    display.print("Pumping: ");
    display.println(s.pumping ? "ON" : "OFF");

    // Line 6: Progress
    display.setCursor(0, 50);
    display.print("Progress: ");
    display.print(s.progress);
    display.println(" %");

    display.display();
}

void display_show_error(const char* msg)
{
    display.clearDisplay();
    display.setCursor(0, 20);
    display.println("ERROR:");
    display.println(msg);
    display.display();
}
