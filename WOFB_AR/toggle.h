#ifndef TOGGLE_H
#define TOGGLE_H

#include "globals.h"
#include "led.h"
#include "ntp.h"
#include "velop.h"
#include "logbook.h"

// Short press: ask the time and the state, send the other setting,
//              then ask every 2 s until the radios are really on or off, and log the result.
// Long press:  only ask the state and show it on the LED.

void toggleDone(byte result)
{
  logAdd(toggleTime, toggleTarget, result, millis() - toggleSince);
  toggleState = TOGGLE_IDLE;
  Serial.print(F("logged, result "));
  Serial.println(result);

  switch (result)
  {
    case RESULT_ON:           ledShow(LED_PATTERN_WIFI_ON, LED_SHOW_MS); break;
    case RESULT_OFF:          ledShow(LED_PATTERN_WIFI_OFF, LED_SHOW_MS); break;
    case RESULT_NOT_SWITCHED: ledShow(LED_PATTERN_ERROR, LED_FOREVER); break;
    default:                  ledShow(LED_PATTERN_NO_VELOP, LED_FOREVER); break;
  }
}

// is the last answer the end? (really on or off, or the Velop gave up)
bool toggleCheck()
{
  if (wifiStatus == toggleTarget) { toggleDone(toggleTarget); return TRUE; }
  if (wifiStatus == WIFI_ERROR)   { toggleDone(RESULT_NOT_SWITCHED); return TRUE; }
  return FALSE;
}

void toggleStart()
{
  Serial.println(F("button: short"));
  ledShow(LED_PATTERN_WAIT, LED_FOREVER);            // LED on while we wait
  toggleSince = millis();
  toggleTarget = RESULT_NONE;
  toggleTime = ntpGetTime();

  if (!velopRequest(VELOP_GET)) { toggleDone(RESULT_NO_ANSWER); return; }

  toggleTarget = (wifiSetting == WIFI_ON) ? WIFI_OFF : WIFI_ON;
  toggleSince = millis();                            // seconds count from the command
  toggleLastOk = velopRequest(toggleTarget);
  if (!toggleLastOk) { toggleDone(RESULT_NO_ANSWER); return; }

  toggleState = TOGGLE_FOLLOW;
  toggleAsked = millis();
  ledShow(LED_PATTERN_BUSY, LED_FOREVER);
  toggleCheck();
}

// call often while toggleState == TOGGLE_FOLLOW
void toggleFollow()
{
  if (millis() - toggleAsked < FOLLOW_MS) return;
  toggleAsked = millis();

  toggleLastOk = velopRequest(VELOP_GET);
  if (toggleLastOk && toggleCheck()) return;
  if (millis() - toggleSince >= FOLLOW_MAX_MS) toggleDone(toggleLastOk ? RESULT_NOT_SWITCHED : RESULT_NO_ANSWER);
}

void toggleShow()
{
  Serial.println(F("button: long"));
  ledShow(LED_PATTERN_WAIT, LED_FOREVER);
  if (!velopRequest(VELOP_GET)) { ledShow(LED_PATTERN_NO_VELOP, LED_FOREVER); return; }

  switch (wifiStatus)
  {
    case WIFI_ON:       ledShow(LED_PATTERN_WIFI_ON, LED_SHOW_MS); break;
    case WIFI_OFF:      ledShow(LED_PATTERN_WIFI_OFF, LED_SHOW_MS); break;
    case WIFI_STARTING:
    case WIFI_STOPPING: ledShow(LED_PATTERN_BUSY, LED_SHOW_MS); break;
    default:            ledShow(LED_PATTERN_ERROR, LED_FOREVER); break;
  }
}

#endif
