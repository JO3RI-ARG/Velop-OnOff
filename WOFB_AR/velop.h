#ifndef VELOP_H
#define VELOP_H

#include "globals.h"
#include "W5100.h"

// Talks to www/cgi-bin/wifi on the Velop (the same as the web page does).
//   GET  /cgi-bin/wifi          -> state only
//   POST /cgi-bin/wifi?cmd=on   -> switch on, then state
//   POST /cgi-bin/wifi?cmd=off  -> switch off (after 2 s), then state
// The answer is one line of JSON:
//   {"wifi":"on","status":"starting","name":"..."}
//   wifi   = saved setting (on/off): the button switches to the other one
//   status = what the radios are really doing

// requests, HTTP/1.0 so the Velop closes the connection when it is done
const char requestGet[] PROGMEM = "GET /cgi-bin/wifi HTTP/1.0\r\n\r\n";
const char requestOn[]  PROGMEM = "POST /cgi-bin/wifi?cmd=on HTTP/1.0\r\nContent-Length: 0\r\n\r\n";
const char requestOff[] PROGMEM = "POST /cgi-bin/wifi?cmd=off HTTP/1.0\r\nContent-Length: 0\r\n\r\n";

// the two JSON keys we look for
const char keyWifi[]   PROGMEM = "\"wifi\":\"";
const char keyStatus[] PROGMEM = "\"status\":\"";

// JSON values, in the order of the WIFI_ defines (index + 1)
const char wordOn[]       PROGMEM = "on";
const char wordOff[]      PROGMEM = "off";
const char wordStarting[] PROGMEM = "starting";
const char wordStopping[] PROGMEM = "stopping";
const char wordError[]    PROGMEM = "error";
const char * const wifiWords[] PROGMEM = { wordOn, wordOff, wordStarting, wordStopping, wordError };
#define WIFI_WORDS 5

byte wordToState(const char *value)
{
  for (byte i = 0; i < WIFI_WORDS; i++)
  {
    if (strcmp_P(value, (const char *)pgm_read_word(&wifiWords[i])) == 0) return i + 1;
  }
  return WIFI_UNKNOWN;
}

// follow a key while the answer comes in, one character at a time
// returns how many characters of the key match so far
byte matchKey(char c, const char *key, byte matched)
{
  if (c == (char)pgm_read_byte(&key[matched])) return matched + 1;
  return (c == (char)pgm_read_byte(&key[0])) ? 1 : 0;
}

bool keyComplete(const char *key, byte matched)
{
  return pgm_read_byte(&key[matched]) == 0;
}

void velopPrint()
{
  Serial.print(F("Velop: wifi "));
  Serial.print((const __FlashStringHelper *)pgm_read_word(&wifiWords[wifiSetting - 1]));
  Serial.print(F(", status "));
  Serial.println((const __FlashStringHelper *)pgm_read_word(&wifiWords[wifiStatus - 1]));
}

// send one request and read the answer into wifiSetting and wifiStatus
// TRUE when both keys were found
bool velopRequest(byte request)
{
  if (!client.connect(velopIp, VELOP_PORT))
  {
    client.stop();
    Serial.println(F("Velop: no answer"));
    return FALSE;
  }

  netBegin(client);
  if (request == VELOP_ON) netAddP(requestOn);
  else if (request == VELOP_OFF) netAddP(requestOff);
  else netAddP(requestGet);
  netFlush();

  byte matchW = 0;                   // characters of keyWifi matched
  byte matchS = 0;                   // characters of keyStatus matched
  byte reading = 0;                  // 0 = looking for a key, 1 = wifi value, 2 = status value
  char value[VALUE_SIZE];
  byte valueLen = 0;
  byte newSetting = WIFI_UNKNOWN;
  byte newStatus = WIFI_UNKNOWN;
  unsigned long start = millis();

  while (client.connected() || client.available())
  {
    if (millis() - start >= HTTP_TIMEOUT_MS) break;
    if (!client.available()) continue;
    char c = client.read();

    if (reading)
    {
      if ((c == '"') || (valueLen == VALUE_SIZE - 1))
      {
        value[valueLen] = 0;
        if (reading == 1) newSetting = wordToState(value);
        else newStatus = wordToState(value);
        reading = 0;
      }
      else value[valueLen++] = c;
      continue;
    }

    matchW = matchKey(c, keyWifi, matchW);
    if (keyComplete(keyWifi, matchW)) { reading = 1; valueLen = 0; matchW = 0; }
    matchS = matchKey(c, keyStatus, matchS);
    if (keyComplete(keyStatus, matchS)) { reading = 2; valueLen = 0; matchS = 0; }
  }
  client.stop();

  if (((newSetting != WIFI_ON) && (newSetting != WIFI_OFF)) || (newStatus == WIFI_UNKNOWN))
  {
    Serial.println(F("Velop: no answer"));
    return FALSE;
  }
  wifiSetting = newSetting;
  wifiStatus = newStatus;
  velopPrint();
  return TRUE;
}

#endif
