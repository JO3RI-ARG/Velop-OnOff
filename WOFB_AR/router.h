#ifndef ROUTER_H
#define ROUTER_H

#include "globals.h"
#include "ntp.h"
#include "internet.h"

// Is the router still there?
// Every ROUTER_CHECK_MS the router is asked the time (ntp.h): any answer counts, synced or not.
// After ROUTER_MISSES_MAX missed answers in a row the red LED blinks fast (led.h),
// until the router answers again.
// A question that could not even be sent (NTP socket not open) is not counted:
// that is the Arduino's problem, not the router's. It is simply asked again next time.
// When the router answered, it is also asked whether the internet works (internet.h).
// (The router can check this Arduino the other way round with a ping: the W5100 answers it by itself.)

void routerResult(bool answered)
{
  routerChecked = millis();
  if (answered)
  {
    routerMisses = 0;
    routerSilent = FALSE;
    bootNoAnswer = FALSE;
    return;
  }
  if (routerMisses < ROUTER_MISSES_MAX) routerMisses++;
  if (routerMisses == ROUTER_MISSES_MAX) routerSilent = TRUE;
}

// one check = up to two questions: only when both go unanswered, it counts as a miss
void routerAsk()
{
  ntpGetTime();
  if (ntpSent && !ntpAnswered) ntpGetTime();         // ask once more
  if (ntpSent) routerResult(ntpAnswered);
  else routerChecked = millis();                     // try again at the next check
  if (ntpAnswered) internetAsk();
  else internetState = INTERNET_UNKNOWN;             // no router, no idea about the internet
}

// call often
void routerCheck()
{
  unsigned long interval = bootNoAnswer ? ROUTER_RETRY_MS : ROUTER_CHECK_MS;
  if (millis() - routerChecked >= interval) routerAsk();
}

#endif
