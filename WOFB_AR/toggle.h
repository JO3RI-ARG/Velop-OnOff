#ifndef TOGGLE_H
#define TOGGLE_H

#include "globals.h"
#include "led.h"
#include "ntp.h"
#include "router.h"
#include "velop.h"
#include "logbook.h"

// Short press: only ask the state and show it. Switches nothing, so a bump does no harm.
// Long press:  ask the time and the state, send the other setting,
//              then ask every 2 s until the radios are really on or off, and log the result.
// The LEDs are explained in led.h.

// a new press: forget the last result and problem
void toggleBusy()
{
  redAlarm = LED_PATTERN_DARK;
  ledShow(LED_GREEN, LED_PATTERN_DARK, LED_FOREVER);
  if (!ledRedProblem()) ledShow(LED_RED, LED_PATTERN_DARK, LED_FOREVER);   // stop a Wi-Fi-off fade
  ledShow(LED_YELLOW, LED_PATTERN_ON, LED_FOREVER);   // on while we wait
  ledUpdate();
}

// show what the radios are doing now
void toggleShowState()
{
  ledShow(LED_YELLOW, LED_PATTERN_DARK, LED_FOREVER);
  switch (wifiStatus)
  {
    case WIFI_ON:       ledShow(LED_GREEN, LED_PATTERN_FADE, LED_SHOW_MS); break;
    case WIFI_OFF:      ledShow(LED_RED, LED_PATTERN_FADE, LED_SHOW_MS); break;
    case WIFI_STARTING:
    case WIFI_STOPPING: ledShow(LED_YELLOW, LED_PATTERN_FAST, LED_SHOW_MS); break;
    default:            redAlarm = LED_PATTERN_ON; break;   // the Velop says the radios did not switch
  }
}

void toggleDone(byte result)
{
  logAdd(toggleTime, toggleTarget, result, millis() - toggleSince);
  toggleState = TOGGLE_IDLE;

  ledShow(LED_YELLOW, LED_PATTERN_DARK, LED_FOREVER);
  switch (result)
  {
    case RESULT_ON:           ledShow(LED_GREEN, LED_PATTERN_FADE, LED_SHOW_MS); break;
    case RESULT_OFF:          ledShow(LED_RED, LED_PATTERN_FADE, LED_SHOW_MS); break;
    case RESULT_NOT_SWITCHED: redAlarm = LED_PATTERN_ON; break;
    default:                  redAlarm = LED_PATTERN_SLOW_FLASH; break;
  }
}

// is the last answer the end? (really on or off, or the Velop gave up)
bool toggleCheck()
{
  if (wifiStatus == toggleTarget) { toggleDone(toggleTarget); return TRUE; }
  if (wifiStatus == WIFI_ERROR)   { toggleDone(RESULT_NOT_SWITCHED); return TRUE; }
  return FALSE;
}

// short press
void toggleAsk()
{
  toggleBusy();
  if (!velopRequest(VELOP_GET))
  {
    ledShow(LED_YELLOW, LED_PATTERN_DARK, LED_FOREVER);
    redAlarm = LED_PATTERN_SLOW_FLASH;
    return;
  }
  toggleShowState();
}

// long press
void toggleStart()
{
  toggleBusy();
  toggleSince = millis();
  toggleTarget = RESULT_NONE;
  toggleTime = ntpGetTime();
  if (ntpSent) routerResult(ntpAnswered);            // counts as a router check too

  if (!velopRequest(VELOP_GET)) { toggleDone(RESULT_NO_ANSWER); return; }

  toggleTarget = (wifiSetting == WIFI_ON) ? WIFI_OFF : WIFI_ON;
  toggleSince = millis();                            // seconds count from the command
  toggleLastOk = velopRequest(toggleTarget);
  if (!toggleLastOk) { toggleDone(RESULT_NO_ANSWER); return; }

  toggleState = TOGGLE_FOLLOW;
  toggleAsked = millis();
  ledShow(LED_YELLOW, LED_PATTERN_FAST, LED_FOREVER);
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

#endif
