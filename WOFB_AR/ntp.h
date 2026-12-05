#ifndef NTP_H
#define NTP_H

#include "globals.h"

// Asks the NTP server for the time: at every long press, and every few minutes as a router check (router.h).
// Nothing runs in between, so the Arduino's own clock never drifts away.
// The answer is read byte by byte, so no 48-byte buffer is needed.
// Each question uses a new local port (like other NTP clients do), so an answer can't
// end up at a leftover socket on the same port. The W5100 keeps the answer in its own
// memory until it is read, so the Arduino doesn't need to be fast, only to wait.
//
// Returns UTC in Unix seconds, or 0 when there is no trustworthy time:
// no answer, or the server says its own clock is not synced
// (the router has no battery clock: after a power cut without internet it does not know the time).

unsigned long ntpGetTime()
{
  ntpSent = FALSE;
  ntpAnswered = FALSE;
  netTidy();
  unsigned int port = NTP_LOCAL_PORT + ntpPortStep;
  ntpPortStep = (ntpPortStep + 1) % NTP_LOCAL_PORTS;
  if (!udp.begin(port))                    // no free socket: nothing sent, not the router's fault
  {
    ntpCountNotSent++;
    return 0;
  }

  udp.beginPacket(ntpIp, NTP_PORT);
  udp.write((byte)0x1B);                             // LI 0, version 3, mode 3 (client)
  for (byte i = 1; i < NTP_PACKET_SIZE; i++) udp.write((byte)0);
  ntpSent = udp.endPacket();
  if (!ntpSent)
  {
    udp.stop();
    ntpCountNotSent++;
    return 0;
  }
  ntpCountSent++;

  unsigned long t = 0;
  unsigned long start = millis();
  while (millis() - start < NTP_TIMEOUT_MS)
  {
    if (udp.parsePacket() < NTP_PACKET_SIZE) continue;
    ntpAnswered = TRUE;                              // the router is there, even if its clock is not synced
    byte flags = udp.read();                         // LI (2 bits), version (3 bits), mode (3 bits)
    byte stratum = udp.read();
    for (byte i = 2; i < 40; i++) udp.read();        // skip to the transmit time
    for (byte i = 0; i < 4; i++) t = (t << 8) | udp.read();   // seconds since 1900

    if ((flags >> 6) == 3) t = 0;                    // LI 3: the server's clock is not synced
    if ((flags & 0x07) != 4) t = 0;                  // not a server answer
    if ((stratum == 0) || (stratum > 15)) t = 0;     // 0 and 16: not synced either
    break;
  }
  udp.stop();

  if (t) t -= NTP_TO_UNIX;
  if (t < TIME_MIN_VALID) t = 0;                     // a clock before 2025 is wrong
  if (ntpAnswered)
  {
    ntpCountAnswered++;
    ntpLastAnswerAt = millis();
    ntpLastTime = t;
  }
  return t;
}

#endif
