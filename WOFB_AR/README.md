# WOFB_AR: a Wi-Fi on/off button on an Arduino

**W**ifi **O**n/**O**ff **B**utton for **AR**duino: a physical button that switches the Wi-Fi of the
access point on and off. It uses the same web interface as the web page (`/cgi-bin/wifi`), so
`wifi-switch` must be installed on the access point first (see the [main README](../README.md)).

![Boot sequence: the three LEDs run in turn, then green flashes 5 times](../docs/wofb-boot.gif)

- **Short press:** shows the Wi-Fi state on the LEDs. Switches nothing, so an accidental press is harmless.
- **Hold 1 second:** switches the Wi-Fi on or off, follows it until the radios are really on or off,
  and logs it with date and time.
- **3 LEDs** (green, yellow, red): dark when there is nothing to report.
- **Web page** on the Arduino itself: the 3 LEDs live, router and internet state, the log and a manual.
- **`/log.csv`:** the same log for a NAS or a script.
- Checks every 5 minutes that the router still answers, and whether the internet works.

No SD card: the page, the texts and the logo are all in flash memory (PROGMEM), the log is in EEPROM.

## Parts

| Part | Notes |
|---|---|
| Arduino Ethernet R3 (W5100) | Or an Uno + W5100 Ethernet shield. No SD card needed |
| 1 push button | Normally open |
| 3 LEDs: green, yellow, red | 5 mm |
| 3 resistors of 220 ohm | One per LED |
| Network cable | To a switch or the router |
| Power | 7–12 V on the barrel jack, or PoE if your board has the PoE module |

To upload the sketch to an Arduino Ethernet you also need a USB-serial adapter (FTDI, 5 V), because
the board has no USB port.

## Wiring

| Pin | Connect to |
|---|---|
| D2 | push button, other side to GND (the internal pull-up is used, no resistor needed) |
| D3 | green LED (long leg) → 220 ohm → GND (short leg side) |
| D5 | red LED → 220 ohm → GND |
| D9 | yellow LED → 220 ohm → GND (the board's own L9 LED lights up with it) |
| RJ45 | the network |

D4 (SD card) and D10 (Ethernet) are used by the board itself. D3, D5 and D9 are PWM pins, which
the fading needs.

## Set up the sketch

1. Copy `network.example.h` to `network.h` and fill in your own addresses:

   | Setting | What |
   |---|---|
   | `myMac` | MAC address from the sticker under the board. Every device needs its own |
   | `myIp` | a free, fixed address for the Arduino |
   | `myGateway`, `myDns` | the main router |
   | `velopIp` | the access point with `wifi-switch` installed |
   | `routerIp` | the router that answers `/cgi-bin/internet` (see below) |
   | `ntpIp` | the NTP server; on OpenWrt: *System → System → Time Synchronization → Provide NTP server* |
   | `routerName` | the router's name on the web page |

   `network.h` is in `.gitignore`, so your own addresses stay out of git.
2. In `globals.h`, set the local time for the web page: `TIME_OFFSET_MIN` (minutes from UTC in winter)
   and `TIME_EU_DST` (1 = EU summer time). The log itself always keeps UTC.
3. Open `WOFB_AR.ino` in the Arduino IDE, choose *Arduino Ethernet* (or *Arduino Uno* for a shield)
   and upload. Only the standard `Ethernet` library is used (version 2.x, comes with the IDE).

## Install the internet check on the router

The Arduino cannot check the internet itself without using too many of its 4 network sockets, so the
router does it: every minute it pings Quad9 (9.9.9.9, or 149.112.112.112 when that one doesn't answer)
and keeps the result in RAM. The Arduino asks the router for that result.

| File in this folder | Goes to on the router | What it does |
|---|---|---|
| `router/internet-check` | `/usr/sbin/internet-check` | Run every minute by cron, writes `up` or `down` to `/tmp/internet` |
| `router/internet` | `/www/cgi-bin/internet` | Answers `up`, `down` or `unknown` (no result, or older than 10 minutes) |

From the `WOFB_AR` folder (replace `192.168.100.1` with your router's address):

```sh
scp -O router/internet-check root@192.168.100.1:/usr/sbin/internet-check
scp -O router/internet       root@192.168.100.1:/www/cgi-bin/internet
ssh root@192.168.100.1 'chmod 755 /usr/sbin/internet-check /www/cgi-bin/internet'

# run it every minute (busybox cron only starts when /etc/crontabs is not empty)
ssh root@192.168.100.1 'echo "* * * * * /usr/sbin/internet-check" >> /etc/crontabs/root; /etc/init.d/cron enable; /etc/init.d/cron restart'

# keep both through firmware upgrades with "Keep settings"
ssh root@192.168.100.1 'printf "/usr/sbin/internet-check\n/www/cgi-bin/internet\n" >> /etc/sysupgrade.conf'
```

Test it (after a minute):

```sh
curl http://192.168.100.1/cgi-bin/internet      # up
```

This uses the router's standard web server (`uhttpd`, port 80). If `uci get uhttpd.main.redirect_https`
says `1`, plain http is redirected to https and the Arduino cannot read the answer.

To test the **internet down** display without unplugging anything, pause the check and write `down`
yourself; start cron again afterwards:

```sh
ssh root@192.168.100.1 '/etc/init.d/cron stop; echo "down $(date +%s)" > /tmp/internet'
ssh root@192.168.100.1 '/etc/init.d/cron start'
```

Without these files everything else still works; the page then shows *Internet unknown*.

## Start-up

The three LEDs run in turn (green, yellow, red) until the router answers the time (NTP).
Green then flashes 5 times. When the router has not answered within 30 seconds, the red LED
double-flashes until it does.

## The LEDs

| LED | Looks | Means |
|---|---|---|
| green, yellow, red | running in turn | starting up, waiting for the router |
| green | 5 quick flashes | started, the router answers |
| yellow | on | waiting for the access point |
| yellow | fast blinking | the radios are switching on or off |
| green | fading in and out for 5 s | Wi-Fi is on |
| red | fading in and out for 5 s | Wi-Fi is off |
| red | on | the radios did not switch (until the next press) |
| red | double flash | the router has not answered since start-up |
| red | slow flash | the access point does not answer (until the next press) |
| red | fast blinking | the router is silent (no answer for 15 minutes) |
| red | flicker | no network chip found |
| yellow + red | blinking together | the internet is down |
| all dark | | nothing to report |

A problem on the red LED goes before the internet blinking, and the internet blinking pauses while
the yellow LED is busy with a press. The same table is in the manual on the web page.

## Web page and log

Open `http://<the Arduino's address>/`. The page shows:

- the WOFB logo with the 3 LEDs drawn live, in the colours they show now,
- the version,
- **router heartbeat healthy** or **silent**,
- **Internet up**, **down** or **unknown**,
- the log, newest first, in local time,
- a manual with the table above.

The log keeps the last **170 switches** in EEPROM (6 bytes each), so it survives a power cut. Each line
has the date and time, what the button asked (on or off), the result (`on`, `off`, `did not switch`,
`no answer`) and how many seconds it took.

`http://<the Arduino's address>/log.csv` gives the same log, oldest first, with times in UTC, for a NAS
or a script:

```
time_utc,button,result,seconds
```

## Good to know

- **The access point is only asked when you press.** Nothing runs in between, except the router check
  every 5 minutes.
- **One browser at a time.** The W5100 has 4 sockets: the web server, NTP, one browser connection and
  one for talking to the access point or the router. A browser connection that sends nothing for 2
  seconds is closed, so the next one can get in.
- **No password, plain http.** Like the web page: anyone on the local network can open the page.
  The page itself cannot switch anything; only the button can.
- **Size:** about 73 % of the flash and 24 % of the RAM of an ATmega328P (version 0.4.1).

## Planned

Reading 3 Eastron SDM120 energy meters over Modbus (RS485, with a MAX485 module on D6, D7 and D8),
shown on the same web page.

## License

MIT, see [LICENSE](../LICENSE).
