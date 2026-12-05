#ifndef WEB_H
#define WEB_H

#include "globals.h"
#include "W5100.h"
#include "datetime.h"
#include "logbook.h"

// A small web server, everything from PROGMEM, composed on the fly:
//   /         the log as a page, newest first, local time, with live lamps and a manual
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
  "td.n{text-align:right}pre{font:13px/1.15 Menlo,Consolas,monospace;margin:0 0 1em}"
  "pre b{font-weight:normal}.r{color:#ff2020}.y{color:#ffb400}.g{color:#00c000}.o{color:#ccc}"
  "@media(prefers-color-scheme:dark){.o{color:#444}}"
  "summary{cursor:pointer;margin:1.5em 0 .5em;font-weight:bold}h3{font-size:1em;margin:1em 0 .3em}"
  "</style></head><body><pre>\n"
  "__        __  ___   _____  ____     ___\n"
  "\\ \\      / / / _ \\ |  ___|| __ )   |(";
// the live lamps go between these pieces (webAddLamp)
const char pageLogo2[] PROGMEM = ")|\n \\ \\ /\\ / / | | | || |_   |  _ \\   |(";
const char pageLogo3[] PROGMEM = ")|\n  \\ V  V /  | |_| ||  _|  | |_) |  |(";
const char pageLogo4[] PROGMEM = ")|\n   \\_/\\_/    \\___/ |_|    |____/   |___|\n"
  "</pre><p>Wi-Fi On/Off Button, version ";
const char lampStart[] PROGMEM = "<b class=";
const char lampEnd[] PROGMEM = ">" "\xE2\x97\x8F" "</b>";   // a full circle (UTF-8 for U+25CF)
const char lampClass[LED_COUNT] PROGMEM = { 'y', 'g', 'r' };   // in the order of LED_YELLOW, LED_GREEN, LED_RED
const char pageVersion[] PROGMEM = VERSION;
const char pageRouter[] PROGMEM = "<br>Router: ";
const char pageRouterOk[] PROGMEM = "answers";
const char pageRouterSilent[] PROGMEM = "<b>silent</b>";
const char pageNtp1[] PROGMEM = "<br>Time questions: ";
const char pageNtp2[] PROGMEM = " sent, ";
const char pageNtp3[] PROGMEM = " answered, ";
const char pageNtp4[] PROGMEM = " not sent";
const char pageLast[] PROGMEM = "<br>Last answer: ";
const char pageNone[] PROGMEM = "none yet";
const char pageAgo[] PROGMEM = " ago";
const char pageRunning[] PROGMEM = "<br>Running for ";
const char ageH[] PROGMEM = " h ";
const char ageMin[] PROGMEM = " min";
const char ageS[] PROGMEM = " s";
const char pageCount[] PROGMEM = "<br>";
const char pageOf[] PROGMEM = " of ";
const char pageTable[] PROGMEM =
  " switches kept, local time. <a href=\"log.csv\">log.csv</a></p>"
  "<table><tr><th>Date</th><th>Time</th><th>Button</th><th>Result</th><th>Seconds</th></tr>";
const char pageEmpty[] PROGMEM = "<tr><td colspan=\"5\">nothing switched yet</td></tr>";
const char pageRow[] PROGMEM = "<tr><td>";
const char pageCell[] PROGMEM = "</td><td>";
const char pageCellN[] PROGMEM = "</td><td class=\"n\">";
const char pageNoTime[] PROGMEM = "<tr><td colspan=\"2\">time unknown";
const char pageRowEnd[] PROGMEM = "</td></tr>";
const char pageEnd[] PROGMEM =
  "</table><details><summary>Manual</summary>"
  "<h3>Button</h3><table>"
  "<tr><td>Short press</td><td>Shows the Wi-Fi state. Switches nothing.</td></tr>"
  "<tr><td>Hold 1 second</td><td>Switches the Wi-Fi on or off, and logs it.</td></tr></table>"
  "<h3>LEDs</h3><table><tr><th>LED</th><th>Looks</th><th>Means</th></tr>"
  "<tr><td><span class=g>green</span> <span class=y>yellow</span> <span class=r>red</span></td>"
  "<td>Running in turn</td><td>Starting up, waiting for the router</td></tr>"
  "<tr><td class=g>green</td><td>5 quick flashes</td><td>Started, the router answers</td></tr>"
  "<tr><td class=y>yellow</td><td>On</td><td>Waiting for the access point</td></tr>"
  "<tr><td class=y>yellow</td><td>Fast blinking</td><td>Radios are switching on or off</td></tr>"
  "<tr><td class=g>green</td><td>Fading in and out for 5 s</td><td>Wi-Fi is on</td></tr>"
  "<tr><td class=r>red</td><td>Fading in and out for 5 s</td><td>Wi-Fi is off</td></tr>"
  "<tr><td class=r>red</td><td>On</td><td>The radios did not switch (until the next press)</td></tr>"
  "<tr><td class=r>red</td><td>Double flash</td><td>The router has not answered since start-up</td></tr>"
  "<tr><td class=r>red</td><td>Slow flash</td><td>The access point does not answer (until the next press)</td></tr>"
  "<tr><td class=r>red</td><td>Fast blinking</td><td>The router is silent (no answer for 15 min)</td></tr>"
  "<tr><td class=r>red</td><td>Flicker</td><td>No network chip found</td></tr>"
  "<tr><td>all dark</td><td></td><td>Nothing to report</td></tr></table>"
  "<h3>Lamps on this page</h3><table>"
  "<tr><td class=g>green</td><td>All is well</td></tr>"
  "<tr><td class=y>yellow</td><td>The radios are switching right now</td></tr>"
  "<tr><td class=r>red</td><td>A problem (red LED on, flashing or flickering, not fading)</td></tr></table>"
  "</details></body></html>";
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

// a duration: "3 h 12 min", "12 min" or "40 s"
void webAddAge(unsigned long ms)
{
  unsigned long s = ms / 1000;
  if (s < 60)
  {
    netAddNum(s);
    netAddP(ageS);
    return;
  }
  unsigned long m = s / 60;
  if (m >= 60)
  {
    netAddNum(m / 60);
    netAddP(ageH);
    m %= 60;
  }
  netAddNum(m);
  netAddP(ageMin);
}

// local time of day hh:mm:ss for a UTC time
void webAddClock(unsigned long utc)
{
  timeSplit(timeLocal(utc));
  netAdd2(tHour); netAdd(':'); netAdd2(tMinute); netAdd(':'); netAdd2(tSecond);
}

// how the time questions to the router went (to find out why it is silent)
void webSendNtp()
{
  netAddP(pageNtp1);
  netAddNum(ntpCountSent);
  netAddP(pageNtp2);
  netAddNum(ntpCountAnswered);
  netAddP(pageNtp3);
  netAddNum(ntpCountNotSent);
  netAddP(pageNtp4);
  netAddP(pageLast);
  if (ntpCountAnswered == 0) netAddP(pageNone);
  else
  {
    webAddAge(millis() - ntpLastAnswerAt);
    netAddP(pageAgo);
    if (ntpLastTime)
    {
      netAdd(' '); netAdd('(');
      webAddClock(ntpLastTime);
      netAdd(')');
    }
  }
  netAddP(pageRunning);
  webAddAge(millis());
}

// which lamp is lit: red = a problem (the red LED is on), yellow = switching, green = all is well
byte webLampLit()
{
  if (ledRedProblem()) return LED_RED;                // not the timed Wi-Fi-off fade
  if (toggleState == TOGGLE_FOLLOW) return LED_YELLOW;
  return LED_GREEN;
}

void webAddLamp(byte led, byte lit)
{
  netAddP(lampStart);
  netAdd((led == lit) ? (char)pgm_read_byte(&lampClass[led]) : 'o');   // 'o' = grey, not lit
  netAddP(lampEnd);
}

void webBegin()
{
  server.begin();
}

void webSendHtml()
{
  netAddP(httpHtml);
  byte lit = webLampLit();
  netAddP(pageHead);
  webAddLamp(LED_RED, lit);
  netAddP(pageLogo2);
  webAddLamp(LED_YELLOW, lit);
  netAddP(pageLogo3);
  webAddLamp(LED_GREEN, lit);
  netAddP(pageLogo4);
  netAddP(pageVersion);
  netAddP(pageRouter);
  netAddP((routerSilent || bootNoAnswer) ? pageRouterSilent : pageRouterOk);
  webSendNtp();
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

// answer one browser (or the NAS) that has sent its request
void webAnswer(EthernetClient &web)
{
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

// call often.
// Browsers (Safari) open extra connections "just in case" and keep them open without sending anything.
// Each one holds one of the W5100's 4 sockets, and then the NTP question or the access point
// can't get one. So every new connection is taken at once (accept), at most WEB_SLOTS of them,
// answered when its request arrives, and closed when it sends nothing for WEB_IDLE_MS.
void webServe()
{
  netTidy();                                         // before accept() may open a new listening socket
  EthernetClient fresh = server.accept();            // a new connection, even before it sends anything
  if (fresh)
  {
    byte slot = 0;                                   // a free slot, or else the oldest one
    for (byte i = 0; i < WEB_SLOTS; i++)
    {
      if (!webSlot[i]) { slot = i; break; }
      if (millis() - webSlotSince[i] > millis() - webSlotSince[slot]) slot = i;
    }
    if (webSlot[slot]) webSlot[slot].stop();
    webSlot[slot] = fresh;
    webSlotSince[slot] = millis();
  }

  for (byte i = 0; i < WEB_SLOTS; i++)
  {
    if (!webSlot[i]) continue;
    if (webSlot[i].available()) webAnswer(webSlot[i]);
    else if (!webSlot[i].connected() || (millis() - webSlotSince[i] >= WEB_IDLE_MS)) webSlot[i].stop();
  }
}

#endif
