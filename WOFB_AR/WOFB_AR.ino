/*
  WOFB_AR
  Wifi On/Off Button for ARduino
  Arduino Ethernet R3 (W5100, no SD card) + 1 push button + 1 LED

  Short press: switch the Wi-Fi of the Velop access point to the other setting,
               follow it until the radios are really on or off, and log it in EEPROM.
  Long press (1 s): only show the state on the LED.
  The Velop is asked nothing in between; the LED stays dark unless something is wrong.
  The time of every press comes from the NTP server (see ntp.h).

  Web page: http://<this Arduino>/         the log, newest first
            http://<this Arduino>/log.csv  the log for the NAS, oldest first, times in UTC

  Talks to the same web interface as the web page (www/cgi-bin/wifi in this repo).

  Wiring:
    D2  push button to GND (internal pull-up, no resistor needed)
    D9  LED + 220 ohm resistor to GND (the board's own L9 LED lights up with it)
    RJ45 to the network

  Your own addresses go in network.h (not in git), see network.example.h.

  CREATED by
  2026 - JO3RI
  License: MIT : https://opensource.org/licenses/MIT
*/

#define VERSION "0.2.0"          // the only place to change the version

#include "globals.h"
#include "led.h"
#include "W5100.h"
#include "ntp.h"
#include "datetime.h"
#include "velop.h"
#include "logbook.h"
#include "web.h"
#include "toggle.h"
#include "button.h"


void setup()
{
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  Serial.begin(SERIAL_BAUD);         // only with an FTDI cable, for testing
  Serial.print(F("WOFB_AR v"));
  Serial.println(F(VERSION));

  logBegin();
  ethernetBegin();
  if (ethernetOk) webBegin();
  else ledShow(LED_PATTERN_NO_ETHERNET, LED_FOREVER);
}

void loop()
{
  byte press = buttonRead();         // always read, so no release is missed
  if (ethernetOk)
  {
    if (toggleState == TOGGLE_FOLLOW) toggleFollow();
    else if (press == BUTTON_SHORT) toggleStart();
    else if (press == BUTTON_LONG) toggleShow();
    webServe();
  }
  ledUpdate();
}
