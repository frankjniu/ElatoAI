#include "LEDHandler.h"

// Single WS2812 (NeoPixel) status LED, enabled with -D LED_WS2812.
#ifdef LED_WS2812

#include <Adafruit_NeoPixel.h>

#ifndef WS2812_PIN
#define WS2812_PIN 48 // Freenove ESP32-S3
#endif

static const uint8_t LED_BRIGHTNESS = 20; // 0..255
static Adafruit_NeoPixel strip(1, WS2812_PIN, NEO_GRB + NEO_KHZ800);

void setLEDColor(uint8_t r, uint8_t g, uint8_t b)
{
    // The WS2812 latches its color, so only transmit when it changes.
    static uint32_t shown = 0; // setupRGBLED() starts with the LED off
    uint32_t color = Adafruit_NeoPixel::Color(r, g, b);
    if (color == shown) return;
    shown = color;
    strip.setPixelColor(0, color);
    strip.show();
}

void turnOffLED() { setLEDColor(0, 0, 0); }
void turnOnLED() { setLEDColor(255, 255, 255); }

void setupRGBLED()
{
    strip.begin();
    strip.setBrightness(LED_BRIGHTNESS);
    strip.show(); // off
}

// Non-blocking breathing effect; one step per 20 ms tick, 3 s per cycle.
static void breatheColor(uint8_t r, uint8_t g, uint8_t b)
{
    static uint8_t t = 0;
    t = (t + 1) % 150;
    float phase = (t < 75) ? (t / 75.0f) : (2.0f - t / 75.0f); // 0..1..0
    float level = phase * phase; // approximate gamma
    setLEDColor(r * level, g * level, b * level);
}

void ledTask(void *parameter)
{
    setupRGBLED();
    while (1)
    {
        if (shutdownInProgress)
        {
            // The WS2812 would hold its last color throughout deep sleep.
            turnOffLED();
        }
        else
        {
            switch (deviceState)
            {
            case SOFT_AP:
                breatheColor(255, 0, 255); // magenta
                break;
            case PROCESSING:
                breatheColor(255, 64, 0); // amber
                break;
            case SPEAKING:
                setLEDColor(0, 0, 255);
                break;
            case LISTENING:
                setLEDColor(255, 255, 0);
                break;
            case OTA:
                setLEDColor(0, 255, 255);
                break;
            case SLEEP:
                turnOffLED();
                break;
            case IDLE:
            default:
                setLEDColor(0, 255, 0);
                break;
            }
        }
        vTaskDelay(20 / portTICK_PERIOD_MS);
    }
}

#endif // LED_WS2812
