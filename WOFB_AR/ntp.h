#ifndef NTP_H
#define NTP_H

#include "globals.h"

// Asks the NTP server for the time: at every long press, and every few minutes as a router check (router.h).
// Nothing runs in between, so the Arduino's own clock never drifts away.
//
// Done the way Arduino's own UdpNtpClient example does it:
//   - ONE UDP socket, opened once at start-up (ntpBegin) and never closed.
//     (Opening and closing a socket for every question only worked for the first question.)
//   - the 48-byte question built in a buffer and sent with ONE udp.write()
//     (several small writes give a garbled packet: the library moves the write pointer twice)
//   - the answer read whole, all 48 bytes at once
// The buffer is on the stack, only during the question.
//
// Returns UTC in Unix seconds, or 0 when there is no trustworthy time:
// no answer, or the server says its own clock is not synced
// (the router has no battery clock: after a power cut without internet it does not know the time).

void ntpBegin()
{
  ntpOpen = udp.begin(NTP_LOCAL_PORT);
}

unsigned long ntpGetTime()
{
  ntpSent = FALSE;
  ntpAnswered = FALSE;
  if (!ntpOpen) ntpBegin();                          // not open yet (no free socket at start-up): try now
  if (!ntpOpen) return 0;

  while (udp.parsePacket() > 0) ;                    // throw away late answers to earlier questions

  byte packet[NTP_PACKET_SIZE];
  memset(packet, 0, NTP_PACKET_SIZE);
  packet[0] = 0x1B;                                  // LI 0, version 3, mode 3 (client)
  udp.beginPacket(ntpIp, NTP_PORT);
  udp.write(packet, NTP_PACKET_SIZE);                // one write
  ntpSent = udp.endPacket();
  if (!ntpSent) return 0;

  unsigned long t = 0;
  unsigned long start = millis();
  while (millis() - start < NTP_TIMEOUT_MS)
  {
    if (udp.parsePacket() < NTP_PACKET_SIZE) continue;
    ntpAnswered = TRUE;                              // the router is there, even if its clock is not synced
    udp.read(packet, NTP_PACKET_SIZE);               // the whole answer at once
    byte flags = packet[0];                          // LI (2 bits), version (3 bits), mode (3 bits)
    byte stratum = packet[1];
    for (byte i = 40; i < 44; i++) t = (t << 8) | packet[i];  // transmit time, seconds since 1900

    if ((flags >> 6) == 3) t = 0;                    // LI 3: the server's clock is not synced
    if ((flags & 0x07) != 4) t = 0;                  // not a server answer
    if ((stratum == 0) || (stratum > 15)) t = 0;     // 0 and 16: not synced either
    break;
  }

  if (t) t -= NTP_TO_UNIX;
  if (t < TIME_MIN_VALID) t = 0;                     // a clock before 2025 is wrong
  return t;
}

#endif
