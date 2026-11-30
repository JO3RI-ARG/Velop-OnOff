#ifndef LOGBOOK_H
#define LOGBOOK_H

#include "globals.h"

// The log of every short press, in EEPROM (1024 bytes).
// (named logbook.h, not eeprom.h: on a Mac "#include <EEPROM.h>" would pick up a local eeprom.h)
//
//   byte 0-1   'W' 'O': there is a log
//   byte 2     next entry to write
//   byte 3     number of entries
//   byte 4-    LOG_ENTRIES entries of 6 bytes (LogEntry in globals.h), the oldest is overwritten first
//
// A cell lasts about 100,000 writes: bytes 2 and 3 change at every press,
// so that is 100,000 presses (about 130 years at 2 presses a day).

void logBegin()
{
  logNext = EEPROM.read(LOG_ADDR_NEXT);
  logCount = EEPROM.read(LOG_ADDR_COUNT);
  if ((EEPROM.read(0) != LOG_MAGIC_0) || (EEPROM.read(1) != LOG_MAGIC_1) ||
      (logNext >= LOG_ENTRIES) || (logCount > LOG_ENTRIES))
  {
    logNext = 0;                     // no log yet (or another sketch used the EEPROM): start a new one
    logCount = 0;
    EEPROM.update(0, LOG_MAGIC_0);
    EEPROM.update(1, LOG_MAGIC_1);
    EEPROM.update(LOG_ADDR_NEXT, 0);
    EEPROM.update(LOG_ADDR_COUNT, 0);
    Serial.println(F("log: new"));
  }
  Serial.print(F("log: "));
  Serial.print(logCount);
  Serial.println(F(" entries"));
}

void logAdd(unsigned long time, byte button, byte result, unsigned long ms)
{
  LogEntry entry;
  entry.time = time;
  entry.what = button | (result << 4);
  unsigned long s = ms / 1000;
  entry.seconds = (s > LOG_SECONDS_MAX) ? LOG_SECONDS_MAX : s;

  EEPROM.put(LOG_START + logNext * LOG_ENTRY_SIZE, entry);   // entry first, then the header
  logNext = (logNext + 1) % LOG_ENTRIES;
  if (logCount < LOG_ENTRIES) logCount++;
  EEPROM.update(LOG_ADDR_NEXT, logNext);
  EEPROM.update(LOG_ADDR_COUNT, logCount);
}

// entry i of the log: 0 = oldest, logCount - 1 = newest
void logGet(byte i, LogEntry &entry)
{
  unsigned int n = ((unsigned int)logNext + LOG_ENTRIES - logCount + i) % LOG_ENTRIES;
  EEPROM.get(LOG_START + n * LOG_ENTRY_SIZE, entry);
}

#endif
