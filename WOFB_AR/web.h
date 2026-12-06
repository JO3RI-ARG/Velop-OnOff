#ifndef WEB_H
#define WEB_H

#include "globals.h"
#include "W5100.h"
#include "datetime.h"
#include "logbook.h"

// A small web server, everything from PROGMEM, composed on the fly:
//   /         logo with 3 live LEDs, router heartbeat, the log (newest first, local time) and a manual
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
  "td.n{text-align:right}pre{font-family:Menlo,Consolas,monospace;font-size:min(13px,2.6vw);line-height:1;margin:0}"
  ".w{display:inline-block}.c{text-align:center;margin:.8em 0 .3em}hr{border:0;border-top:1px solid;margin:0 0 1em}"
  "pre b{font-weight:normal}.r{color:#ff2020}.y{color:#ffb400}.g{color:#00c000}.o{color:#ccc}"
  "@media(prefers-color-scheme:dark){.o{color:#444}}"
  "summary{cursor:pointer;margin:1.5em 0 .5em;font-weight:bold}h3{font-size:1em;margin:1em 0 .3em}"
  "</style></head><body><div class=w><pre>\n";

// The logo, compact: it only uses spaces and 8 block characters (U+2580..U+2593).
// In UTF-8 each of those is E2 96 xx; only the last byte (xx, 0x80 and up) is stored here,
// webAddArt() puts E2 96 in front while sending. 689 bytes instead of 1,621.
const char pageLogo[] PROGMEM =
  "\x84\x84\x84\x84\x84  \x84\x84\x84\x84\x84  \x84\x84\x84\x84\x84 \x84\x84\x84\x84\x84\x84\x84\x84\x84\x84\x84\x84 \x84\x84\x84\x84\x84\x84\x84\x84\x84\x84\x84 \x84\x84\x84\x84\x84\x84\x84\x84\x84\n"
  "\x88   \x88  \x88   \x88  \x88   \x88 \x88          \x88 \x88         \x88 \x88        \x80\x84\n"
  "\x88   \x88  \x88   \x88  \x88   \x88 \x88          \x88 \x88\x91        \x88 \x88          \x88\n"
  "\x88\x91  \x88  \x88\x91  \x88  \x88\x91  \x88 \x88\x91  \x88\x80\x80\x84\x91  \x88 \x88\x91\x91\x91\x88\x80\x80\x80\x80\x80\x80 \x88\x91  \x88\x80\x84 \x91  \x88\n"
  "\x88\x91\x91 \x88  \x88\x91\x91 \x88  \x88\x91\x91 \x88 \x88\x91\x91 \x88  \x88\x91\x91 \x88 \x88\x91\x91\x92\x80\x84\x84\x84\x84\x84  \x88\x91\x91\x91\x88  \x88\x91\x91 \x88\n"
  "\x88\x91\x91\x91\x88  \x88\x91\x91\x91\x88  \x88\x91\x91\x91\x88 \x88\x91\x91\x91\x88  \x88\x91\x91\x91\x88 \x88\x91\x92\x92\x92\x92\x91\x91\x91\x88  \x88\x91\x92\x92\x88\x84\x84\x88\x91\x93\x80\n"
  "\x88\x92\x92\x91\x88  \x88\x92\x92\x91\x88  \x88\x92\x92\x91\x88 \x88\x92\x92\x91\x88  \x88\x92\x92\x91\x88 \x88\x92\x92\x92\x92\x92\x92\x92\x91\x88  \x88\x92\x92\x92\x84\x84\x84\x84\x92\x80\x84\n"
  "\x88\x93\x92\x92\x88  \x88\x93\x92\x92\x88  \x88\x93\x92\x92\x88 \x88\x93\x92\x92\x88  \x88\x93\x92\x92\x88 \x88\x93\x93\x92\x88\x80\x80\x80\x80\x80  \x88\x93\x92\x92\x88  \x88\x93\x92\x92\x84\n"
  "\x88\x93\x93\x93\x88  \x88\x93\x93\x93\x88  \x88\x93\x93\x93\x88 \x88\x93\x93\x93\x88  \x88\x93\x93\x93\x88 \x88\x93\x93\x93\x88       \x88\x93\x93\x93\x88  \x88\x93\x93\x93\x88\n"
  "\x88\x88\x93\x93\x80\x84\x84\x88\x88\x93\x93\x88\x84\x84\x88\x88\x93\x93\x88 \x88\x88\x93\x93\x80\x84\x84\x88\x88\x93\x93\x88 \x88\x93\x88\x88\x88       \x88\x88\x93\x93\x80\x84\x84\x80\x88\x93\x93\x88\n"
  "\x88\x88\x88\x88\x88\x88\x88\x88\x88\x84\x88\x88\x88\x88\x88\x88\x88\x88\x88 \x88\x88\x88\x88\x88\x88\x88\x88\x88\x88\x88\x88 \x88\x88\x88\x88\x88       \x88\x88\x88\x88\x88\x88\x88\x88\x88\x88\x88\x88\n"
  "\x88\x88\x88\x88\x88\x88\x88\x84\x80 \x80\x84\x88\x88\x88\x88\x88\x88\x88 \x88\x88\x88\x88\x88\x88\x88\x88\x88\x88\x88\x88 \x88\x88\x88\x88\x88       \x88\x88\x88\x88\x88\x88\x88\x88\x88\x84\x80\n";

// One LED, drawn 3 times under the logo (webAddLeds), compact like the logo.
// LED_ART_ROWS rows of LED_ART_WIDTH; the first LED_ART_COLOUR rows take the LED's colour.
const char ledArt[] PROGMEM =
  " \x84\x92\x92\x92\x84 "
  "\x90\x91\x92\x92\x92\x93\x8C"
  "\x90\x92\x92\x92\x93\x93\x8C"
  "\x90\x93\x93\x93\x93\x88\x8C"
  "\x80\x80\x80\x80\x80\x80\x80"
  " \x90   \x8C ";
const char ledArtStart[] PROGMEM = "<b class=";
const char ledArtEnd[] PROGMEM = "</b>";
const byte ledArtOrder[LED_COUNT] PROGMEM = { LED_GREEN, LED_YELLOW, LED_RED };   // left to right
const char ledArtClass[LED_COUNT] PROGMEM = { 'y', 'g', 'r' };   // in the order of LED_YELLOW, LED_GREEN, LED_RED
// the version line centred under the logo (the div is as wide as the logo), with a line under it
const char pageInfo[] PROGMEM = "</pre><p class=c>Wi-Fi On/Off Button, version ";
const char pageInfoEnd[] PROGMEM = "</p><hr></div><p>";
const char pageVersion[] PROGMEM = VERSION;
const char pageHeartbeat[] PROGMEM = " heartbeat ";
const char pageHealthy[] PROGMEM = "<b>healthy</b>";
const char pageSilent[] PROGMEM = "<b>silent</b>";
const char pageInternet[] PROGMEM = "<br>Internet ";
const char pageUp[] PROGMEM = "<b>up</b>";
const char pageDown[] PROGMEM = "<b>down</b>";
const char pageUnknown[] PROGMEM = "<b>unknown</b>";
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
  "<tr><td><span class=y>yellow</span> + <span class=r>red</span></td><td>Blinking together</td><td>The internet is down</td></tr>"
  "<tr><td>all dark</td><td></td><td>Nothing to report</td></tr></table>"
  "<h3>LEDs on this page</h3><table>"
  "<tr><td class=g>green</td><td>All is well</td></tr>"
  "<tr><td class=y>yellow</td><td>The radios are switching right now</td></tr>"
  "<tr><td><span class=y>yellow</span> + <span class=r>red</span></td><td>The internet is down</td></tr>"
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

// one character of compact block art (see pageLogo): bytes 0x80 and up get E2 96 in front
void webAddArtChar(char c)
{
  if (c & 0x80)
  {
    netAdd((char)0xE2);
    netAdd((char)0x96);
  }
  netAdd(c);
}

// len characters of block art from PROGMEM
void webAddArt(const char *art, byte len)
{
  for (byte i = 0; i < len; i++) webAddArtChar(pgm_read_byte(art + i));
}

// the whole logo, up to its end (0)
void webAddLogo()
{
  const char *p = pageLogo;
  char c;
  while ((c = pgm_read_byte(p++)) != 0) webAddArtChar(c);
}

// which LEDs are lit on the page (bit per LED): red = a problem (the red LED is on),
// yellow + red = internet down, yellow = switching, green = all is well
byte webLampsLit()
{
  if (ledRedProblem() && !ledInternetShown()) return 1 << LED_RED;   // not the timed Wi-Fi-off fade
  if (internetState == INTERNET_DOWN) return (1 << LED_YELLOW) | (1 << LED_RED);
  if (toggleState == TOGGLE_FOLLOW) return 1 << LED_YELLOW;
  return 1 << LED_GREEN;
}

// 3 LEDs side by side under the logo, the lit one in its colour, the others grey
void webAddLeds()
{
  byte lit = webLampsLit();
  for (byte row = 0; row < LED_ART_ROWS; row++)
  {
    netAdd('\n');
    for (byte i = 0; i < LED_ART_INDENT; i++) netAdd(' ');
    for (byte n = 0; n < LED_COUNT; n++)
    {
      byte led = pgm_read_byte(&ledArtOrder[n]);
      if (n) for (byte i = 0; i < LED_ART_GAP; i++) netAdd(' ');
      bool colour = (row < LED_ART_COLOUR);
      if (colour)
      {
        netAddP(ledArtStart);
        netAdd((lit & (1 << led)) ? (char)pgm_read_byte(&ledArtClass[led]) : 'o');   // 'o' = grey, not lit
        netAdd('>');
      }
      webAddArt(ledArt + row * LED_ART_WIDTH, LED_ART_WIDTH);
      if (colour) netAddP(ledArtEnd);
    }
  }
}

void webBegin()
{
  server.begin();
}

void webSendHtml()
{
  netAddP(httpHtml);
  netAddP(pageHead);
  webAddLogo();
  webAddLeds();
  netAddP(pageInfo);
  netAddP(pageVersion);
  netAddP(pageInfoEnd);
  netAddP(routerName);
  netAddP(pageHeartbeat);
  netAddP((routerSilent || bootNoAnswer) ? pageSilent : pageHealthy);
  netAddP(pageInternet);
  if (internetState == INTERNET_UP) netAddP(pageUp);
  else if (internetState == INTERNET_DOWN) netAddP(pageDown);
  else netAddP(pageUnknown);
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
