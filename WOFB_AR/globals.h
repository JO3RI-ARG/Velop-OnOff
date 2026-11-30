#ifndef GLOBALS_H
#define GLOBALS_H

#include <Arduino.h>
#include <SPI.h>
#include <Ethernet.h>
#include <EthernetUdp.h>
#include <EEPROM.h>

// constants /////////////////////////////////////////////////////////////////

#define FALSE                        0
#define TRUE                         1

//define pins (Arduino Ethernet R3)
#define PIN_BUTTON                   2    // push button to GND (internal pull-up)
#define PIN_SD_CS                    4    // SD card chip select: no card, but keep the slot deselected
#define PIN_LED                      9    // extra LED (PWM), also the board's own L9 LED
#define PIN_W5100_CS                 10   // Ethernet chip select

//define the Velop web interface (www/cgi-bin/wifi in this repo)
#define VELOP_PORT                   80
#define FOLLOW_MS                    2000UL    // after a press: ask every 2 s until the radios are on or off
#define FOLLOW_MAX_MS                200000UL  // give up after 200 s (the Velop itself gives up after 180 s)
#define HTTP_TIMEOUT_MS              3000UL    // give up on an answer after 3 s
#define CONNECT_TIMEOUT_MS           1500      // give up on connecting after 1.5 s
#define NET_BUFFER_SIZE              32        // everything is sent in pieces this big
#define VALUE_SIZE                   10        // longest JSON value we read: "stopping" + 0

//define the NTP client (the time is asked at every press, nothing runs in between)
#define NTP_PORT                     123
#define NTP_LOCAL_PORT               8888
#define NTP_TIMEOUT_MS               1000UL
#define NTP_PACKET_SIZE              48
#define NTP_TO_UNIX                  2208988800UL   // seconds from 1900 to 1970
#define TIME_MIN_VALID               1735689600UL   // 2025-01-01: anything earlier is a wrong clock

//define the time on the web page (the log itself is in UTC)
#define TIME_OFFSET_MIN              0         // minutes from UTC in winter: 0 = Lisbon, 60 = Amsterdam
#define TIME_EU_DST                  1         // 1 = EU summer time (last Sunday of March to last Sunday of October)

//define the web server
#define WEB_PORT                     80
#define WEB_PATH_SIZE                12        // longest path we know: "/log.csv"

//define the log in EEPROM (see logbook.h)
#define LOG_MAGIC_0                  'W'
#define LOG_MAGIC_1                  'O'
#define LOG_ADDR_NEXT                2
#define LOG_ADDR_COUNT               3
#define LOG_START                    4
#define LOG_ENTRY_SIZE               6
#define LOG_ENTRIES                  170       // (1024 - 4) / 6
#define LOG_SECONDS_MAX              255       // 255 = 255 seconds or more

//define the button
#define DEBOUNCE_MS                  30
#define LONG_PRESS_MS                1000UL    // held this long = long press
#define BUTTON_NONE                  0
#define BUTTON_SHORT                 1         // on release, shorter than LONG_PRESS_MS
#define BUTTON_LONG                  2         // while still held, after LONG_PRESS_MS

//define the LED
#define LED_DIM                      40        // like the dimmed red LED on the Velop
#define LED_FULL                     255
#define LED_SHOW_MS                  5000UL    // how long a result is shown, then the LED goes dark
#define LED_FOREVER                  0         // shown until the next press

//define the serial port (only with an FTDI cable)
#define SERIAL_BAUD                  9600

//define Wi-Fi states, in the same order as the words in velop.h
#define WIFI_UNKNOWN                 0
#define WIFI_ON                      1
#define WIFI_OFF                     2
#define WIFI_STARTING                3
#define WIFI_STOPPING                4
#define WIFI_ERROR                   5

//define requests to the Velop
#define VELOP_GET                    0
#define VELOP_ON                     WIFI_ON
#define VELOP_OFF                    WIFI_OFF

//define results in the log, in the same order as the words in web.h
#define RESULT_NONE                  0         // also: button unknown (the Velop did not answer)
#define RESULT_ON                    WIFI_ON
#define RESULT_OFF                   WIFI_OFF
#define RESULT_NOT_SWITCHED          3         // the radios did not get there in time
#define RESULT_NO_ANSWER             4         // the Velop did not answer

//define the toggle states
#define TOGGLE_IDLE                  0
#define TOGGLE_FOLLOW                1         // waiting until the radios are really on or off

//define LED patterns, in the same order as ledPatterns[] in led.h
#define LED_PATTERN_DARK             0
#define LED_PATTERN_WIFI_OFF         1
#define LED_PATTERN_BUSY             2
#define LED_PATTERN_WIFI_ON          3
#define LED_PATTERN_ERROR            4
#define LED_PATTERN_NO_VELOP         5
#define LED_PATTERN_NO_ETHERNET      6
#define LED_PATTERN_WAIT             7

// globals ///////////////////////////////////////////////////////////////////

#include "network.h"                 // your MAC and IP addresses (not in git)

// one log entry in EEPROM, 6 bytes
struct __attribute__((packed)) LogEntry
{
  uint32_t time;                     // UTC, Unix seconds (0 = time unknown)
  byte what;                         // low 4 bits: button (on/off), high 4 bits: result
  byte seconds;                      // from the command until really on or off
};
static_assert(sizeof(LogEntry) == LOG_ENTRY_SIZE, "LogEntry must be LOG_ENTRY_SIZE bytes");

EthernetClient client;               // to the Velop
EthernetUDP udp;                     // to the NTP server
EthernetServer server(WEB_PORT);     // the web page
bool ethernetOk = FALSE;             // W5100 found

EthernetClient *netOut;              // where netAdd() sends to
byte netBuf[NET_BUFFER_SIZE];
byte netLen = 0;

byte wifiSetting = WIFI_UNKNOWN;     // saved setting on the Velop: WIFI_ON or WIFI_OFF
byte wifiStatus = WIFI_UNKNOWN;      // what the radios are really doing

byte toggleState = TOGGLE_IDLE;
byte toggleTarget = RESULT_NONE;     // WIFI_ON or WIFI_OFF
unsigned long toggleTime = 0;        // UTC of the press (0 = unknown)
unsigned long toggleSince = 0;       // millis() of the command
unsigned long toggleAsked = 0;       // millis() of the last question
bool toggleLastOk = FALSE;           // the Velop answered the last question

byte logNext = 0;                    // next entry to write
byte logCount = 0;                   // entries in the log

unsigned int tYear;                  // a time split up by timeSplit()
byte tMonth, tDay, tHour, tMinute, tSecond;

bool buttonRaw = FALSE;              // button as read (TRUE = pressed)
bool buttonStable = FALSE;           // button after debouncing
bool buttonLongDone = FALSE;         // the long press of this press is handled
unsigned long buttonSince = 0;       // millis() of the last change as read
unsigned long buttonDownAt = 0;      // millis() of the press

byte ledPattern = LED_PATTERN_DARK;  // current pattern
bool ledPhaseB = FALSE;              // which half of the pattern
unsigned long ledSince = 0;          // millis() of the current half
unsigned long ledShownAt = 0;        // millis() of ledShow()
unsigned long ledFor = LED_FOREVER;  // then dark

#endif
