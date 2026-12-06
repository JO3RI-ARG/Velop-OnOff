#ifndef BOOT_H
#define BOOT_H

#include "globals.h"
#include "led.h"
#include "ntp.h"
#include "router.h"

// Boot test: the three LEDs light up one after the other (green, yellow, red: up the stop light), at least once,
// and keep going round until the router answers an NTP question.
// (After power-up the network needs a few seconds; after a power cut the router itself needs a minute or two.)
// The router answered: the green LED flashes BOOT_OK_FLASHES times.
// No answer within BOOT_MAX_MS: the red LED double-flashes until the router answers (then it just goes out).
// Until then router.h asks again every ROUTER_RETRY_MS instead of every 5 minutes.

const byte bootOrder[LED_COUNT] PROGMEM = { LED_GREEN, LED_YELLOW, LED_RED };

void bootTest()
{
  unsigned long start = millis();
  bool answered = FALSE;
  do
  {
    for (byte i = 0; i < LED_COUNT; i++)
    {
      byte led = pgm_read_byte(&bootOrder[i]);
      ledShow(led, LED_PATTERN_ON, LED_FOREVER);
      delay(BOOT_STEP_MS);
      ledShow(led, LED_PATTERN_DARK, LED_FOREVER);
    }
    if (ethernetOk)
    {
      ntpGetTime();
      answered = ntpAnswered;
    }
  } while (ethernetOk && !answered && (millis() - start < BOOT_MAX_MS));

  if (!ethernetOk) return;           // the red LED flickers (led.h)
  // not answered (also when nothing could be sent): wait for the router, red double flash
  routerResult(answered);
  if (answered)
  {
    ledShow(LED_GREEN, LED_PATTERN_FAST, BOOT_OK_FLASHES * 300UL);   // FAST = 150 ms on, 150 ms off
    internetAsk();
  }
  else bootNoAnswer = TRUE;
}

#endif
