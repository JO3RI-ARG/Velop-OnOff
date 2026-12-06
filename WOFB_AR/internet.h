#ifndef INTERNET_H
#define INTERNET_H

#include "globals.h"
#include "W5100.h"

// Is the internet working? The router checks it (router/internet-check, every minute from cron),
// the Arduino only asks the router: GET /cgi-bin/internet -> "up", "down" or "unknown".
// So the Arduino itself never talks to the internet.
// Asked after every router check (router.h) in which the router answered.
//
// TCP with the Ethernet library (checked in EthernetClient.cpp / socket.cpp):
//   client.connect() returns 1 when connected, 0 on any failure
//   each client.write() is sent on its own (write_data at offset 0), so several writes are fine

const char requestInternet[] PROGMEM = "GET /cgi-bin/internet HTTP/1.0\r\n\r\n";

// ask the router; sets internetState
void internetAsk()
{
  internetState = INTERNET_UNKNOWN;
  netTidy();
  if (!client.connect(routerIp, ROUTER_HTTP_PORT))
  {
    client.stop();
    return;
  }

  netBegin(client);
  netAddP(requestInternet);
  netFlush();

  // "HTTP/1.0 200 OK" ... empty line ... "up\n"
  byte pos = 0;                      // position in the first line
  bool ok = FALSE;                   // the status code is 200
  byte newlines = 0;                 // an empty line ends the headers
  bool body = FALSE;
  char first = 0;                    // first character of the answer
  unsigned long start = millis();

  while (client.connected() || client.available())
  {
    if (millis() - start >= HTTP_TIMEOUT_MS) break;
    if (!client.available()) continue;
    char c = client.read();

    if (body)
    {
      first = c;
      break;
    }
    if (pos < 12)                    // "HTTP/1.x 200": the code is at positions 9, 10, 11
    {
      if (pos == 9) ok = (c == '2');
      if ((pos == 10) || (pos == 11)) ok = ok && (c == '0');
      pos++;
    }
    if (c == '\n')
    {
      if (++newlines == 2) body = TRUE;
    }
    else if (c != '\r') newlines = 0;
  }
  client.stop();

  if (!ok) return;
  if (first == 'u') internetState = INTERNET_UP;
  else if (first == 'd') internetState = INTERNET_DOWN;
}

#endif
