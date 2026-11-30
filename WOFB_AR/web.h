#ifndef WEB_H
#define WEB_H

#include "globals.h"
#include "W5100.h"
#include "datetime.h"
#include "logbook.h"

// A small web server, everything from PROGMEM, composed on the fly:
//   /         the log as a page, newest first, local time
//   /log.csv  the log for the NAS, oldest first:  time_utc,button,result,seconds
//             time_utc 0 = time unknown, seconds 255 = 255 or more

const char httpHtml[] PROGMEM = "HTTP/1.0 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n";
const char httpCsv[]  PROGMEM = "HTTP/1.0 200 OK\r\nContent-Type: text/csv; charset=utf-8\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n";
const char http404[]  PROGMEM = "HTTP/1.0 404 Not Found\r\nContent-Type: text/plain\r\nConnection: close\r\n\r\nnot found\n";

const char pathHtml[] PROGMEM = "/";
const char pathCsv[]  PROGMEM = "/log.csv";

const char pageHead[] PROGMEM =
  "<!DOCTYPE html><html><head><meta charset=\"utf-8\">"
  "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\"><title>WOFB_AR</title><style>"
  "body{font:16px -apple-system,Helvetica,sans-serif;margin:1em;color:#222;background:#fff}"
  "@media(prefers-color-scheme:dark){body{color:#ddd;background:#111}a{color:#8af}}"
  "table{border-collapse:collapse}th,td{padding:.3em .8em;text-align:left;border-bottom:1px solid #8885}"
  "td.n{text-align:right}</style></head><body><h1>WOFB_AR</h1><p>Wi-Fi On/Off Button, version ";
const char pageVersion[] PROGMEM = VERSION;
const char pageCount[] PROGMEM = "<br>";
const char pageOf[] PROGMEM = " of ";
const char pageTable[] PROGMEM =
  " presses kept, local time. <a href=\"log.csv\">log.csv</a></p>"
  "<table><tr><th>Date</th><th>Time</th><th>Button</th><th>Result</th><th>Seconds</th></tr>";
const char pageEmpty[] PROGMEM = "<tr><td colspan=\"5\">no presses yet</td></tr>";
const char pageRow[] PROGMEM = "<tr><td>";
const char pageCell[] PROGMEM = "</td><td>";
const char pageCellN[] PROGMEM = "</td><td class=\"n\">";
const char pageNoTime[] PROGMEM = "<tr><td colspan=\"2\">time unknown";
const char pageRowEnd[] PROGMEM = "</td></tr>";
const char pageEnd[] PROGMEM = "</table></body></html>";
const char pageMore[] PROGMEM = "+";

const char csvHead[] PROGMEM = "time_utc,button,result,seconds\r\n";

// words for the button and the result, in the order of the RESULT_ defines
const char logWord0[] PROGMEM = "-";
const char logWord1[] PROGMEM = "on";
const char logWord2[] PROGMEM = "off";
const char logWord3[] PROGMEM = "did not switch";
const char logWord4[] PROGMEM = "no answer";
const char * const logWords[] PROGMEM = { logWord0, logWord1, logWord2, logWord3, logWord4 };
#define LOG_WORDS 5

void webAddWord(byte n)
{
  if (n >= LOG_WORDS) n = 0;
  netAddP((const char *)pgm_read_word(&logWords[n]));
}

void webBegin()
{
  server.begin();
}

void webSendHtml()
{
  netAddP(httpHtml);
  netAddP(pageHead);
  netAddP(pageVersion);
  netAddP(pageCount);
  netAddNum(logCount);
  netAddP(pageOf);
  netAddNum(LOG_ENTRIES);
  netAddP(pageTable);
  if (logCount == 0) netAddP(pageEmpty);

  LogEntry entry;
  for (byte i = logCount; i > 0; i--)                // newest first
  {
    logGet(i - 1, entry);
    if (entry.time)
    {
      timeSplit(timeLocal(entry.time));
      netAddP(pageRow);
      netAddNum(tYear); netAdd('-'); netAdd2(tMonth); netAdd('-'); netAdd2(tDay);
      netAddP(pageCell);
      netAdd2(tHour); netAdd(':'); netAdd2(tMinute); netAdd(':'); netAdd2(tSecond);
    }
    else netAddP(pageNoTime);
    netAddP(pageCell);
    webAddWord(entry.what & 0x0F);
    netAddP(pageCell);
    webAddWord(entry.what >> 4);
    netAddP(pageCellN);
    netAddNum(entry.seconds);
    if (entry.seconds == LOG_SECONDS_MAX) netAddP(pageMore);
    netAddP(pageRowEnd);
  }
  netAddP(pageEnd);
}

void webSendCsv()
{
  netAddP(httpCsv);
  netAddP(csvHead);
  LogEntry entry;
  for (byte i = 0; i < logCount; i++)                // oldest first
  {
    logGet(i, entry);
    netAddNum(entry.time);
    netAdd(',');
    webAddWord(entry.what & 0x0F);
    netAdd(',');
    webAddWord(entry.what >> 4);
    netAdd(',');
    netAddNum(entry.seconds);
    netAdd('\r'); netAdd('\n');
  }
}

// call often: answers one waiting browser (or the NAS)
void webServe()
{
  EthernetClient web = server.available();
  if (!web) return;

  // read the path from the first line ("GET /log.csv HTTP/1.1"), skip the rest of the request
  char path[WEB_PATH_SIZE];
  byte len = 0;
  byte spaces = 0;
  bool firstLine = TRUE;
  bool tooLong = FALSE;
  byte newlines = 0;                 // an empty line ends the request
  unsigned long start = millis();

  while (web.connected() && (millis() - start < HTTP_TIMEOUT_MS))
  {
    if (!web.available()) continue;
    char c = web.read();
    if (firstLine)
    {
      if (c == '\n') firstLine = FALSE;
      else if (c == ' ') spaces++;
      else if (spaces == 1)
      {
        if (len < WEB_PATH_SIZE - 1) path[len++] = c;
        else tooLong = TRUE;
      }
    }
    if (c == '\n')
    {
      if (++newlines == 2) break;
    }
    else if (c != '\r') newlines = 0;
  }
  path[len] = 0;

  netBegin(web);
  if (!tooLong && (strcmp_P(path, pathHtml) == 0)) webSendHtml();
  else if (!tooLong && (strcmp_P(path, pathCsv) == 0)) webSendCsv();
  else netAddP(http404);
  netFlush();
  web.stop();
}

#endif
