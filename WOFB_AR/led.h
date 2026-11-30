#ifndef LED_H
#define LED_H

#include "globals.h"

// The LED is dark, except after a press or when something is wrong.
// It follows the Velop's own LED as closely as one colour allows:
//
//   Velop LED                   WOFB_AR LED                                  when
//   -                           on                                           press: waiting for the Velop
//   yellow blinking             fast blink                                   radios starting or stopping
//   green 5 s, then off         on 5 s, then dark                            Wi-Fi is really on
//   red blinking (dimmed)       dim blink 5 s, then dark                     Wi-Fi is really off
//   yellow and red alternating  bright / dim, until the next press           radios did not get there in time
//   -                           short flash every 2 s, until the next press  the Velop does not answer
//   -                           flicker                                      no Ethernet chip found

struct LedPattern
{
  byte brightA;                      // brightness in the first half
  byte brightB;                      // brightness in the second half
  unsigned int msA;                  // length of the first half
  unsigned int msB;                  // length of the second half
};

const LedPattern ledPatterns[] PROGMEM =
{
  { 0,        0,        1000, 1000 },  // LED_PATTERN_DARK
  { LED_DIM,  0,        500,  500  },  // LED_PATTERN_WIFI_OFF
  { LED_FULL, 0,        150,  150  },  // LED_PATTERN_BUSY
  { LED_FULL, LED_FULL, 1000, 1000 },  // LED_PATTERN_WIFI_ON
  { LED_FULL, LED_DIM,  500,  500  },  // LED_PATTERN_ERROR
  { LED_FULL, 0,        50,   1950 },  // LED_PATTERN_NO_VELOP
  { LED_FULL, 0,        50,   100  },  // LED_PATTERN_NO_ETHERNET
  { LED_FULL, LED_FULL, 1000, 1000 },  // LED_PATTERN_WAIT (the sketch waits, so no blinking)
};

void ledWrite()
{
  const LedPattern *p = &ledPatterns[ledPattern];
  analogWrite(PIN_LED, pgm_read_byte(ledPhaseB ? &p->brightB : &p->brightA));
}

// show a pattern for ms milliseconds, then dark (LED_FOREVER: until the next ledShow)
void ledShow(byte pattern, unsigned long ms)
{
  ledPattern = pattern;
  ledFor = ms;
  ledShownAt = millis();
  ledPhaseB = FALSE;
  ledSince = millis();
  ledWrite();
}

// call often: switches between the two halves of the pattern
void ledUpdate()
{
  if ((ledFor != LED_FOREVER) && (millis() - ledShownAt >= ledFor))
  {
    ledShow(LED_PATTERN_DARK, LED_FOREVER);
    return;
  }
  const LedPattern *p = &ledPatterns[ledPattern];
  unsigned int ms = pgm_read_word(ledPhaseB ? &p->msB : &p->msA);
  if (millis() - ledSince < ms) return;
  ledPhaseB = !ledPhaseB;
  ledSince = millis();
  ledWrite();
}

#endif
