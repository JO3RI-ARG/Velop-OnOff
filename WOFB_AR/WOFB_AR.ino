/*
  WOFB_AR
  Wifi On/Off Button for ARduino
  Arduino Ethernet R3 (W5100, no SD card) + 1 push button + 3 LEDs

  Short press: only ask the access point its state and show it (switches nothing).
  Long press (1 s): switch the Wi-Fi of the Velop access point to the other setting,
               follow it until the radios are really on or off, and log it in EEPROM.
  The LEDs stay dark unless something happens: yellow = busy, green fading = Wi-Fi on,
  red fading = Wi-Fi off, red on/flashing = a problem (see led.h). The router is asked the time every 5 minutes;
  when it stops answering, the red LED blinks fast (see router.h).
  The router also says whether the internet works (router/internet-check + router/internet);
  internet down = yellow and red blinking together (see internet.h).
  The time of every switch comes from the NTP server on the router (see ntp.h).
  Boot test: the three LEDs run one after the other until the router answers,
  then green flashes 5 times; no answer within 30 s = red LED double-flashes until it does (see boot.h).

  Web page: http://<this Arduino>/         the log, newest first
            http://<this Arduino>/log.csv  the log for the NAS, oldest first, times in UTC

  Talks to the same web interface as the web page (www/cgi-bin/wifi in this repo).

  Wiring:
    D2  push button to GND (internal pull-up, no resistor needed)
    D3  green LED + 220 ohm resistor to GND
    D5  red LED + 220 ohm resistor to GND
    D9  yellow LED + 220 ohm resistor to GND (the board's own L9 LED lights up with it)
    RJ45 to the network

  Your own addresses go in network.h (not in git), see network.example.h.

  CREATED by
  2026 - JO3RI
  License: MIT : https://opensource.org/licenses/MIT
*/

#define VERSION "0.4.1"          // the only place to change the version

#include "globals.h"
#include "led.h"
#include "W5100.h"
#include "ntp.h"
#include "internet.h"
#include "router.h"
#include "boot.h"
#include "datetime.h"
#include "velop.h"
#include "logbook.h"
#include "web.h"
#include "toggle.h"
#include "button.h"


void setup()
{
  ledBegin();
  pinMode(PIN_BUTTON, INPUT_PULLUP);

  logBegin();
  ethernetBegin();
  if (ethernetOk)
  {
    webBegin();                      // socket for the web page
    ntpBegin();                      // socket for the time questions, stays open
  }
  bootTest();                        // LEDs in sequence until the router answers
}

void loop()
{
  byte press = buttonRead();         // always read, so no release is missed
  if (ethernetOk)
  {
    if (toggleState == TOGGLE_FOLLOW) toggleFollow();
    else if (press == BUTTON_SHORT) toggleAsk();
    else if (press == BUTTON_LONG) toggleStart();
    else routerCheck();
    webServe();
  }
  ledUpdate();
}
