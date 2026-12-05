#ifndef W5100_H
#define W5100_H

#include "globals.h"

// The W5100 and the SD slot share the SPI bus.
// There is no SD card, but pin 4 must stay HIGH so the slot never answers on the bus.

void ethernetBegin()
{
  pinMode(PIN_SD_CS, OUTPUT);
  digitalWrite(PIN_SD_CS, HIGH);

  Ethernet.init(PIN_W5100_CS);
  Ethernet.begin(myMac, myIp, myDns, myGateway, mySubnet);
  ethernetOk = (Ethernet.hardwareStatus() == EthernetW5100);
  client.setConnectionTimeout(CONNECT_TIMEOUT_MS);
}

// Close browser connections that have ended (closed or half-closed by the browser).
// Called before anything takes a new socket: a socket that has ended is free for the W5100,
// but still remembered in webSlot. If the NTP question or the access point took it first,
// the later clean-up in webServe would close their socket instead.
void netTidy()
{
  for (byte i = 0; i < WEB_SLOTS; i++)
  {
    if (webSlot[i] && !webSlot[i].connected()) webSlot[i].stop();
  }
}

// Everything that goes out over TCP is collected in netBuf
// and sent in pieces of NET_BUFFER_SIZE bytes (one TCP packet each, instead of one per byte).

void netBegin(EthernetClient &c)
{
  netOut = &c;
  netLen = 0;
}

void netFlush()
{
  if (netLen) netOut->write(netBuf, netLen);
  netLen = 0;
}

void netAdd(char c)
{
  netBuf[netLen++] = c;
  if (netLen == NET_BUFFER_SIZE) netFlush();
}

// text from PROGMEM
void netAddP(const char *text)
{
  char c;
  while ((c = pgm_read_byte(text++)) != 0) netAdd(c);
}

void netAddNum(unsigned long n)
{
  char digits[10];
  byte i = 0;
  do
  {
    digits[i++] = '0' + (n % 10);
    n /= 10;
  } while (n);
  while (i) netAdd(digits[--i]);
}

// two digits, with a leading zero
void netAdd2(byte n)
{
  netAdd('0' + n / 10);
  netAdd('0' + n % 10);
}

#endif
