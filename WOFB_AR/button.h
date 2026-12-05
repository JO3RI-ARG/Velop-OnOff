#ifndef BUTTON_H
#define BUTTON_H

#include "globals.h"

// Push button between D2 and GND, internal pull-up: LOW = pressed.
//   BUTTON_SHORT  on release, when held shorter than LONG_PRESS_MS (only asks, switches nothing)
//   BUTTON_LONG   while still held, as soon as LONG_PRESS_MS is reached (switches; nothing on release)

byte buttonRead()
{
  bool raw = (digitalRead(PIN_BUTTON) == LOW);
  if (raw != buttonRaw)
  {
    buttonRaw = raw;
    buttonSince = millis();
  }

  if ((millis() - buttonSince >= DEBOUNCE_MS) && (raw != buttonStable))
  {
    buttonStable = raw;
    if (raw)                                         // pressed
    {
      buttonDownAt = millis();
      buttonLongDone = FALSE;
      return BUTTON_NONE;
    }
    return buttonLongDone ? BUTTON_NONE : BUTTON_SHORT;   // released
  }

  if (buttonStable && !buttonLongDone && (millis() - buttonDownAt >= LONG_PRESS_MS))
  {
    buttonLongDone = TRUE;
    return BUTTON_LONG;
  }
  return BUTTON_NONE;
}

#endif
