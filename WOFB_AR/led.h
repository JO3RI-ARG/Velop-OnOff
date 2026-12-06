#ifndef LED_H
#define LED_H

#include "globals.h"

// Three LEDs, each with one meaning. All dark when nothing happens.
// (The same table is in the manual on the web page, see web.h.)
//
//   yellow  busy        on: waiting for an answer
//                       fast blink: the radios are starting or stopping
//   green   all good    fading in and out 5 s: Wi-Fi is on
//                       5 quick flashes: started, the router answers (boot.h)
//   red     Wi-Fi off   fading in and out 5 s: Wi-Fi is off (like the red LED on the access point)
//           a problem   on: the radios did not switch                (until the next press)
//                       double flash: the router has not answered since start-up (until it answers)
//                       slow flash: the access point does not answer (until the next press)
//                       fast blink: the router is silent             (until it answers again)
//                       flicker: no Ethernet chip found
//   yellow + red        blinking together: the internet is down (the router says so; only when nothing
//                       more important is shown, and the yellow LED isn't busy with a press)

const byte ledPins[LED_COUNT] PROGMEM = { PIN_LED_YELLOW, PIN_LED_GREEN, PIN_LED_RED };

// a pattern is LED_PHASES steps, repeated: brightness and length of each step
struct LedPattern
{
  byte bright[LED_PHASES];
  unsigned int ms[LED_PHASES];
};

const LedPattern ledPatterns[] PROGMEM =
{
  { { 0,        0,        0,        0        }, { 1000, 1000, 1000, 1000 } },  // LED_PATTERN_DARK
  { { LED_FULL, LED_FULL, LED_FULL, LED_FULL }, { 1000, 1000, 1000, 1000 } },  // LED_PATTERN_ON
  { { LED_FULL, 0,        LED_FULL, 0        }, { 500,  500,  500,  500  } },  // LED_PATTERN_BLINK (internet down)
  { { LED_FULL, 0,        LED_FULL, 0        }, { 150,  150,  150,  150  } },  // LED_PATTERN_FAST
  { { LED_FULL, 0,        LED_FULL, 0        }, { 200,  1800, 200,  1800 } },  // LED_PATTERN_SLOW_FLASH
  { { LED_FULL, 0,        LED_FULL, 0        }, { 50,   100,  50,   100  } },  // LED_PATTERN_FLICKER
  { { LED_FULL, 0,        LED_FULL, 0        }, { 150,  150,  150,  1550 } },  // LED_PATTERN_DOUBLE
  { { 0,        0,        0,        0        }, { 1000, 1000, 1000, 1000 } },  // LED_PATTERN_FADE (see ledFade)
};

// fade: dark -> bright -> dark every LED_FADE_MS, starting dark
// (squared, because the eye sees small changes in a dim LED much better than in a bright one)
byte ledFade(byte led)
{
  unsigned long t = (millis() - ledShownAt[led]) % LED_FADE_MS;
  unsigned long half = LED_FADE_MS / 2;
  unsigned long x = (t < half) ? t : LED_FADE_MS - t;          // 0 .. half .. 0
  unsigned long level = x * LED_FULL / half;                   // 0 .. 255
  return level * level / LED_FULL;
}

void ledWrite(byte led)
{
  if (ledPattern[led] == LED_PATTERN_FADE)
  {
    analogWrite(pgm_read_byte(&ledPins[led]), ledFade(led));
    return;
  }
  const LedPattern *p = &ledPatterns[ledPattern[led]];
  analogWrite(pgm_read_byte(&ledPins[led]), pgm_read_byte(&p->bright[ledPhase[led]]));
}

// show a pattern on one LED for ms milliseconds, then dark (LED_FOREVER: until the next ledShow)
void ledShow(byte led, byte pattern, unsigned long ms)
{
  ledPattern[led] = pattern;
  ledFor[led] = ms;
  ledShownAt[led] = millis();
  ledPhase[led] = 0;
  ledSince[led] = millis();
  ledWrite(led);
}

void ledBegin()
{
  for (byte led = 0; led < LED_COUNT; led++)
  {
    pinMode(pgm_read_byte(&ledPins[led]), OUTPUT);
    ledShow(led, LED_PATTERN_DARK, LED_FOREVER);
  }
}

// a problem on the red LED stays until solved (LED_FOREVER); the Wi-Fi-off fade is timed
// (this includes the internet-down blink)
bool ledRedProblem()
{
  return (ledFor[LED_RED] == LED_FOREVER) && (ledPattern[LED_RED] != LED_PATTERN_DARK);
}

// the internet-down blink is showing (yellow and red together)
bool ledInternetShown()
{
  return (ledFor[LED_RED] == LED_FOREVER) && (ledPattern[LED_RED] == LED_PATTERN_BLINK);
}

// the red LED shows the most important problem; with no problem, a timed fade may run.
// Lowest: internet down, shown as yellow + red blinking together.
void ledRedChoose()
{
  byte pattern = redAlarm;
  if (routerSilent) pattern = LED_PATTERN_FAST;
  if (bootNoAnswer) pattern = LED_PATTERN_DOUBLE;
  if (!ethernetOk) pattern = LED_PATTERN_FLICKER;

  bool yellowBlink = (ledFor[LED_YELLOW] == LED_FOREVER) && (ledPattern[LED_YELLOW] == LED_PATTERN_BLINK);
  if ((pattern == LED_PATTERN_DARK) && (internetState == INTERNET_DOWN))
  {
    bool redFree = (ledFor[LED_RED] == LED_FOREVER);        // not during the timed Wi-Fi-off fade
    bool yellowFree = (ledFor[LED_YELLOW] == LED_FOREVER) &&
                      ((ledPattern[LED_YELLOW] == LED_PATTERN_DARK) || yellowBlink);   // not busy with a press
    if (redFree && yellowFree)
    {
      if (!(yellowBlink && ledInternetShown()))
      {
        ledShow(LED_RED, LED_PATTERN_BLINK, LED_FOREVER);   // both at the same moment: they blink together
        ledShow(LED_YELLOW, LED_PATTERN_BLINK, LED_FOREVER);
      }
    }
    else if (ledInternetShown()) ledShow(LED_RED, LED_PATTERN_DARK, LED_FOREVER);   // yellow busy with a press: pause
    return;
  }
  if (yellowBlink) ledShow(LED_YELLOW, LED_PATTERN_DARK, LED_FOREVER);   // internet back (or a bigger problem)

  if (pattern != LED_PATTERN_DARK)
  {
    if (!ledRedProblem() || (pattern != ledPattern[LED_RED])) ledShow(LED_RED, pattern, LED_FOREVER);
  }
  else if (ledRedProblem()) ledShow(LED_RED, LED_PATTERN_DARK, LED_FOREVER);
}

// call often: steps through each pattern
void ledUpdate()
{
  ledRedChoose();
  for (byte led = 0; led < LED_COUNT; led++)
  {
    if ((ledFor[led] != LED_FOREVER) && (millis() - ledShownAt[led] >= ledFor[led]))
    {
      ledShow(led, LED_PATTERN_DARK, LED_FOREVER);
      continue;
    }
    if (ledPattern[led] == LED_PATTERN_FADE)
    {
      ledWrite(led);                 // follows the clock
      continue;
    }
    const LedPattern *p = &ledPatterns[ledPattern[led]];
    unsigned int ms = pgm_read_word(&p->ms[ledPhase[led]]);
    if (millis() - ledSince[led] < ms) continue;
    ledPhase[led] = (ledPhase[led] + 1) % LED_PHASES;
    ledSince[led] = millis();
    ledWrite(led);
  }
}

#endif
