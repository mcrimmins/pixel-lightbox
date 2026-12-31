// Everything about the hardware and the fixed settings lives in this one file.
#pragma once
#include <Arduino.h>

#define FW_VERSION   "0.7.1"
#define HOST_NAME    "lightbox"          // http://lightbox.local
#define SETUP_SSID   "Lightbox-Setup"
#define TIME_ZONE    "MST7"              // Tucson: no daylight saving
#define NTP_1        "pool.ntp.org"
#define NTP_2        "time.nist.gov"

// ---- pins ----
#define PIN_LED      16
#define PIN_SDA      21
#define PIN_SCL      22
#define PIN_ENC_CLK  18
#define PIN_ENC_DT   19
#define PIN_ENC_SW   23
#define PIN_TEMP      4
#define PIN_MIC_SCK  26                  // drive at GPIO_DRIVE_CAP_0 ("gentle")
#define PIN_MIC_WS   25                  // drive at GPIO_DRIVE_CAP_0 ("gentle")
#define PIN_MIC_SD   32
#define PIN_BOOT      0                  // BOOT button on the ESP32 board

#define I2C_HZ       100000
#define OLED_ADDR    0x3C
#define OLED_CONTRAST 90                 // 0-255. Lower lasts longer.

// ---- matrix ----
#define LED_IDLE_MA       1.0f           // each pixel, even when dark
#define LED_CHANNEL_MA    20.0f          // each of red, green and blue at full
#define LIMIT_START_MA    1000           // power limit to begin with
#define LIMIT_TOP_MA      3000           // the highest the web page allows (the fuse is 5 A)
#define ROOM_DARK         0.25f          // automatic dimming goes down to this much in a dark room
#define KNOB_STEP         4              // brightness change per click

// ---- heat, measured inside the box ----
#define HOT_DIM_F        113.0f          // 45 C: start dimming the matrix
#define HOT_OFF_F        131.0f          // 55 C: turn it off
#define HOT_BACK_F       122.0f          // 50 C: turn it on again

// ---- weather ----
#ifndef NWS_BASE
#define NWS_BASE     "https://api.weather.gov"
#endif
#if __has_include("private.h")
#include "private.h"                                     // your own HOME_LAT and HOME_LON; git ignores this file
#endif
#ifndef HOME_LAT
#define HOME_LAT     32.22f                              // downtown Tucson; can be changed on the web page
#define HOME_LON     -110.97f
#endif
#define ALERT_EVERY  300000UL            // show a serious alert over other pictures this often

// ---- timing, in milliseconds ----
#define JOIN_TIMEOUT      30000UL        // give a new Wi-Fi password this long
#define RETRY_EVERY       20000UL        // retry a lost network this often, every third time after resetting the radio
#define RESTART_AFTER    180000UL        // offline this long after being online: restart the chip, once
#define RESTART_AGAIN   1800000UL        // still offline: restart this often
#define SETUP_AFTER      300000UL        // offline this long: also offer the setup network
#define FORGET_HOLD        5000UL        // hold BOOT this long to forget Wi-Fi
#define TRIAL_GOOD_AFTER  60000UL        // a new update must run well this long
#define TRIAL_GIVE_UP    300000UL        // or it is undone after this long
#define TEMP_EVERY        10000UL        // read the temperature this often
#define TEMP_STALE       120000UL        // no good reading for this long: show "--"
#define LUX_STALE         10000UL
#define PAGE_CLOCK_MS     15000UL        // small screen: time on the clock page
#define PAGE_WEATHER_MS   10000UL        // small screen: time on the weather page
#define PAGE_SENSORS_MS   10000UL        // small screen: time on the sensor page
#define PAGE_KNOB_MS      60000UL        // a page chosen by pressing the knob stays this long
#define BRIGHT_SHOW_MS    2500UL         // small screen: time the brightness stays up
#define KNOB_DOUBLE_MS    350UL          // two presses within this time: a quick look at the weather
#define PEEK_MS         12000UL          // how long that look lasts
#define KNOB_HOLD_MS      800UL          // hold the knob this long to turn the matrix off or on
#define WATCHDOG_MS       30000          // restart if the main loop hangs this long
