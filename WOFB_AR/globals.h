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
#define PIN_LED_GREEN                3    // green LED (PWM)
#define PIN_LED_RED                  5    // red LED (PWM)
#define PIN_LED_YELLOW               9    // yellow LED (PWM), also the board's own L9 LED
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
#define NTP_LOCAL_PORT               8888      // the one UDP socket, opened once at start-up (ntp.h)
#define NTP_TIMEOUT_MS               2000UL
#define NTP_PACKET_SIZE              48
#define NTP_TO_UNIX                  2208988800UL   // seconds from 1900 to 1970
#define TIME_MIN_VALID               1735689600UL   // 2025-01-01: anything earlier is a wrong clock

//define the router check (see router.h)
#define ROUTER_CHECK_MS              300000UL  // ask the router the time every 5 minutes
#define ROUTER_MISSES_MAX            3         // this many missed answers in a row = router silent
#define ROUTER_RETRY_MS              30000UL   // no answer since boot: ask every 30 s instead

//define the internet check (internet.h; the router does the checking, see router/internet-check)
#define ROUTER_HTTP_PORT             80
#define INTERNET_UNKNOWN             0         // not asked yet, or the router doesn't know (no answer, check too old)
#define INTERNET_UP                  1
#define INTERNET_DOWN                2

//define the boot test (see boot.h)
#define BOOT_STEP_MS                 200       // each LED on this long, one after the other
#define BOOT_MAX_MS                  30000UL   // wait this long for the router's first answer
#define BOOT_OK_FLASHES              5         // green flashes when the router answered

//define the time on the web page (the log itself is in UTC)
#define TIME_OFFSET_MIN              0         // minutes from UTC in winter: 0 = Lisbon, 60 = Amsterdam
#define TIME_EU_DST                  1         // 1 = EU summer time (last Sunday of March to last Sunday of October)

//define the LED drawing under the logo on the web page (web.h)
#define LED_ART_ROWS                 6         // rows of one drawn LED
#define LED_ART_WIDTH                7         // characters per row
#define LED_ART_COLOUR               4         // the first 4 rows take the LED's colour (rim and legs don't)
#define LED_ART_INDENT               11        // spaces before the first LED: centred under the 57-wide logo
#define LED_ART_GAP                  7         // spaces between the LEDs

//define the web server
#define WEB_PORT                     80
#define WEB_PATH_SIZE                12        // longest path we know: "/log.csv"
#define WEB_SLOTS                    1         // browser connections kept at once. The W5100 has 4 sockets:
                                               // web listening + NTP (always open) + 1 browser + the access point
#define WEB_IDLE_MS                  2000UL    // close a browser connection that sends nothing for this long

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
#define BUTTON_SHORT                 1         // on release, shorter than LONG_PRESS_MS: only ask
#define BUTTON_LONG                  2         // while still held, after LONG_PRESS_MS: switch

//define the LEDs, in the same order as ledPins[] in led.h
#define LED_YELLOW                   0
#define LED_GREEN                    1
#define LED_RED                      2
#define LED_COUNT                    3
#define LED_PHASES                   4         // steps in one LED pattern (led.h)
#define LED_FULL                     255
#define LED_SHOW_MS                  5000UL    // how long a result is shown, then the LED goes dark
#define LED_FADE_MS                  2500UL    // one fade in and out (2 in LED_SHOW_MS)
#define LED_FOREVER                  0         // shown until changed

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
#define LED_PATTERN_ON               1
#define LED_PATTERN_BLINK            2
#define LED_PATTERN_FAST             3
#define LED_PATTERN_SLOW_FLASH       4
#define LED_PATTERN_FLICKER          5
#define LED_PATTERN_DOUBLE           6
#define LED_PATTERN_FADE             7         // brightness follows the clock, not the steps (led.h)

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
EthernetClient webSlot[WEB_SLOTS];   // browser connections waiting for their request
unsigned long webSlotSince[WEB_SLOTS];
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

bool ntpOpen = FALSE;                // the NTP socket is open
bool ntpSent = FALSE;                // the last NTP question could be sent (a free socket was found)
bool ntpAnswered = FALSE;            // the NTP server answered the last question (synced or not)
bool routerSilent = FALSE;           // the router missed ROUTER_MISSES_MAX questions in a row
byte internetState = INTERNET_UNKNOWN;   // what the router said about the internet
bool bootNoAnswer = FALSE;           // the router has not answered since boot (red LED double flash)
byte routerMisses = 0;
unsigned long routerChecked = 0;     // millis() of the last question to the router

byte logNext = 0;                    // next entry to write
byte logCount = 0;                   // entries in the log

unsigned int tYear;                  // a time split up by timeSplit()
byte tMonth, tDay, tHour, tMinute, tSecond;

bool buttonRaw = FALSE;              // button as read (TRUE = pressed)
bool buttonStable = FALSE;           // button after debouncing
bool buttonLongDone = FALSE;         // the long press of this press is handled
unsigned long buttonSince = 0;       // millis() of the last change as read
unsigned long buttonDownAt = 0;      // millis() of the press

byte redAlarm = LED_PATTERN_DARK;    // problem from the last press, for the red LED

byte ledPattern[LED_COUNT];          // current pattern per LED
byte ledPhase[LED_COUNT];            // which step of the pattern
unsigned long ledSince[LED_COUNT];   // millis() of the current step
unsigned long ledShownAt[LED_COUNT]; // millis() of ledShow()
unsigned long ledFor[LED_COUNT];     // then dark (LED_FOREVER: stays)

#endif
