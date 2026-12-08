# Velop on/off: switch Wi-Fi on and off from a web page or the reset button

Switch all Wi-Fi radios of an OpenWrt router or access point on and off:

- from a **web page** with one iOS-style switch, which also shows the current state,
- or with a **short press of the router's reset button**.
- or with a **separate button on an Arduino** anywhere on the network ([WOFB_AR](WOFB_AR/README.md)).

A second switch on the page chooses between **full power** (all radios, maximum transmit power) and
**low power** (fewer radios, less transmit power), so you can go back to the original settings with
one tap.

The router's LED shows what the radios are **really** doing, not just what was asked:

| Router LED | Meaning |
|---|---|
| red blinking (dimmed), stays on | Wi-Fi is off |
| yellow blinking | radios are starting or stopping |
| green blinking for 5 seconds, then off | all radios are really on |
| yellow and red alternating | radios did not start or stop in time |

The web page shows the same LED, blinking all the time.

![The web page: Wi-Fi on, starting, off, and did not start](docs/page-states.png)

It was written for a Linksys Velop WHW03 V2 running OpenWrt 25.12, used as an access point in an
off-grid house that should be free of radio signals at night. It should work on most OpenWrt devices
that run the standard `uhttpd` web server (the one behind LuCI).

No extra packages, no app, no cloud.

## How it works

```
web page  ──HTTP──> /www/cgi-bin/wifi ──┐
                                        ├──> /usr/sbin/wifi-switch ──> uci (save) + wifi (apply)
reset button ─────> /etc/rc.button/reset┘                │
                                                         └──> waits until the radios are really on/off,
boot ─────────────> /etc/init.d/wifi-led ──> wifi-switch led     sets the LED
```

| File in this repo | Goes to on the router | What it does |
|---|---|---|
| `usr/sbin/wifi-switch` | `/usr/sbin/wifi-switch` | Does the actual work: switches the radios, saves the setting, follows the real state, sets the LED |
| `etc/config/wifiswitch` | `/etc/config/wifiswitch` | Settings: Wi-Fi on/off, full or low power, which radios and how much power in low power |
| `www/cgi-bin/wifi` | `/www/cgi-bin/wifi` | Web interface for `wifi-switch`, run by `uhttpd` |
| `www/wifi.html` | `/www/wifi.html` | The web page |
| `www/apple-touch-icon.png` | `/www/apple-touch-icon.png` | Icon for the iPhone/iPad home screen |
| `etc/init.d/wifi-led` | `/etc/init.d/wifi-led` | Sets the LED at boot (red blinking when Wi-Fi was left off) |
| `etc/rc.button/reset` | `/etc/rc.button/reset` | Optional: short press of the reset button = toggle Wi-Fi |

The scripts must be executable on the router (`chmod 755`).

`wifi-switch` can also be used by hand on the router:

```sh
wifi-switch state      # saved setting: on or off
wifi-switch status     # real state: on, off, starting, stopping or error
wifi-switch on
wifi-switch off
wifi-switch toggle
wifi-switch off 2      # switch off after 2 seconds (used by the web page)
wifi-switch mode       # low or full
wifi-switch mode low   # low power
wifi-switch mode full  # full power
wifi-switch led        # set the LED to match the setting (used at boot)
```

**How "really on" is checked:** a radio counts as on when OpenWrt reports it as up
(`ubus call network.wireless status`) **and** all its Wi-Fi interfaces are running
(`/sys/class/net/<interface>/operstate`). Switching on is finished when all radios of the current mode
are up and the radios that are not used in this mode are down. Switching off is finished when no radio
is up any more.

## Adapt it to your own setup

1. **Router address.** In `www/wifi.html`, change this line to the IP address of your router or access point:

   ```js
   const ROUTER = '192.168.1.1';
   ```

   `192.168.1.1` is the OpenWrt default. Use the address your device actually has
   (for example `192.168.100.2` for an access point in a `192.168.100.x` network).

2. **Radios, full and low power.** All radio settings are in `etc/config/wifiswitch`
   (on the router: `/etc/config/wifiswitch`):

   ```
   list full_radios 'radio0'       # full power: these radios, at maximum power
   list full_radios 'radio1'
   list full_radios 'radio2'

   list low_radios 'radio1'        # low power: only these radios ...
   list low_radios 'radio2'
   list low_txpower 'radio1=14'    # ... at this power in dBm
   list low_txpower 'radio2=17'
   option low_beacon_int ''        # optional, e.g. 300: fewer beacons in low power
   ```

   The example is for the Velop. See which radios your device has and which is which:

   ```sh
   for r in $(uci show wireless | sed -n "s/^wireless\.\(radio[0-9]*\)=wifi-device/\1/p"); do
     echo "$r: $(uci get wireless.$r.band) channel $(uci get wireless.$r.channel)"
   done
   iwinfo | grep -E "ESSID|Channel|Tx-Power"
   ```

   A two-radio router usually has `radio0` and `radio1`: put both in `full_radios`, and choose for
   `low_radios`.

   **Which radios in low power?** The Velop has one 2.4 GHz and two 5 GHz radios; the second 5 GHz
   radio was meant for the link between mesh nodes, which you do not need when your access points are
   connected by cable. Fewer radios means less transmitting (every radio sends its own beacons, about
   10 per second) and less power use. Keep at least one 2.4 GHz radio (longest range, needed by many
   printers and older devices) and, if you want the speed, one 5 GHz radio. A 5 GHz radio on channel 52
   or higher needs a radar check (DFS) before it may transmit, which can take 1 to 10 minutes, so that
   is a good one to leave out.

   **How much power?** Find it out by testing, in the room furthest from the router:

   1. Look at the signal on a laptop. On a Mac: hold Option and click the Wi-Fi icon; it shows the
      channel (1 = 2.4 GHz, 36 = 5 GHz), **RSSI** (signal) and **noise**. RSSI better than about
      −70 dBm is good; around −75 dBm still works with a quiet background (noise around −90 or lower).
   2. On the router, set a lower power for one radio and restart only that radio. Run it in the
      background like this, so it finishes even when your own connection drops while the radio restarts:

      ```sh
      ( uci set wireless.radio1.txpower=14; uci commit wireless; wifi down radio1; sleep 2; wifi up radio1 ) >/dev/null 2>&1 &
      ```

      `iw dev <interface> set txpower` is faster, but does not work on every Wi-Fi chip (it does not on the Velop).
   3. Check with `iwinfo | grep Tx-Power`, look at the RSSI again, and go down step by step
      (for example 20 → 17 → 14 dBm). Each 3 dB is half the power.
   4. Put the values you chose in `low_txpower`.

   On the Velop, 14 dBm on 2.4 GHz and 17 dBm on 5 GHz (about 75 mW together instead of about 700 mW
   with all three radios at full power) still covered the whole house.

   When the Wi-Fi is off, switching between full and low power only saves the choice; it is used the
   next time the Wi-Fi is switched on.

3. **LEDs.** Look at the LEDs of your device:

   ```sh
   ls /sys/class/leds/
   ```

   `wifi-switch` uses the first LED with `red` and with `green` in its name. Other LEDs (such as a
   blue one) are left alone. If your LEDs have other names, fill them in at the top of
   `usr/sbin/wifi-switch` (the full path of the LED's folder in `/sys/class/leds/`):

   ```sh
   LED_RED="/sys/class/leds/<your red LED>"
   LED_GREEN="/sys/class/leds/<your green LED>"
   ```

   If they are not found, Wi-Fi still switches, only without LED feedback.

   More settings at the top of `usr/sbin/wifi-switch`:

   ```sh
   OFF_BRIGHTNESS=40   # brightness of the red blink while Wi-Fi is off (0-255)
   ON_SECONDS=5        # green blink when the radios are really on
   TIMEOUT_ON=180      # seconds to wait for the radios to start
   TIMEOUT_OFF=30      # seconds to wait for the radios to stop
   WATCH_MAX=900       # after a timeout, keep checking up to this many seconds in total
   ```

   After a timeout the LED alternates yellow and red, but the script keeps checking. If the radios do get
   there later (see "radar check" below), the LED still goes to green or red.

4. **Router name.** The web page shows the router's hostname at the top. Set it in LuCI under
   System → System → **Hostname**, or with
   `uci set system.@system[0].hostname='my-access-point'; uci commit system; /etc/init.d/system reload`.
   Only letters, digits, spaces, dots, dashes and underscores are shown.

## Install

From the folder of this repo, with your computer on the same network as the router
(replace `192.168.1.1` with your router's address):

```sh
scp -O usr/sbin/wifi-switch  root@192.168.1.1:/usr/sbin/wifi-switch
scp -O etc/config/wifiswitch root@192.168.1.1:/etc/config/wifiswitch
scp -O www/cgi-bin/wifi      root@192.168.1.1:/www/cgi-bin/wifi
scp -O www/wifi.html         root@192.168.1.1:/www/wifi.html
scp -O www/apple-touch-icon.png root@192.168.1.1:/www/apple-touch-icon.png
scp -O etc/init.d/wifi-led   root@192.168.1.1:/etc/init.d/wifi-led
ssh root@192.168.1.1 'chmod 755 /usr/sbin/wifi-switch /www/cgi-bin/wifi /etc/init.d/wifi-led'
ssh root@192.168.1.1 'chmod 644 /www/wifi.html /www/apple-touch-icon.png /etc/config/wifiswitch'
ssh root@192.168.1.1 '/etc/init.d/wifi-led enable'
```

The `chmod` lines matter: `scp` copies the file permissions from your computer, and the OpenWrt
web server refuses (`403 Forbidden`) to serve files that are not readable for everyone. This happens
easily when the repo is on an external drive.

- Copying `etc/config/wifiswitch` again later overwrites your own radio and power choices; when you
  update, copy only the other files.
- `-O` makes macOS/Linux `scp` use the old protocol. OpenWrt has no SFTP server by default,
  so without it `scp` fails.
- If `scp` says the host key changed (after a re-flash), run `ssh-keygen -R 192.168.1.1` first.

Test it on the router before using the page:

```sh
ssh root@192.168.1.1 'wifi-switch status'
```

**Keep the files through firmware upgrades** (when you flash with "Keep settings"):

```sh
ssh root@192.168.1.1 'printf "/usr/sbin/wifi-switch\n/etc/init.d/wifi-led\n/www/wifi.html\n/www/apple-touch-icon.png\n/www/cgi-bin/wifi\n" >> /etc/sysupgrade.conf'
```

## Use the web page

Open `http://192.168.1.1/wifi.html` (your router's address).
On an iPhone: open it in **Safari**, then Share → **Add to Home Screen** (with *Open as Web App* on),
so it opens full-screen like an app with its own icon:

<img src="docs/home-screen-icon.png" alt="Home-screen icon: green Wi-Fi symbol with a switch" width="130">

If you added it before the icon was installed, remove it from the home screen and add it again:
iOS keeps the old icon.

The page shows, from top to bottom:

- the **name of the router**,
- the **connection** to the router: *Connecting…*, *Connected* or *Not connected*,
- a hint, such as *You can toggle the switch*,
- a Wi-Fi icon,
- the **router LED** in the same colours as on the router (red = off, yellow = starting or stopping,
  green = on, yellow/red = did not start or stop) and the state,
- one iOS-style switch: tap it to switch the Wi-Fi on or off,
- below it, **Low power**: on = fewer radios and less transmit power, off = all radios at full power.
  Changing it restarts the Wi-Fi briefly (the LED blinks yellow, then green).

The page checks the router every 10 seconds, and every 2 seconds while the radios are starting or
stopping. Every check has a time limit of 3 seconds, so the page shows *Not connected* quickly when
the connection is lost (for example after switching off the Wi-Fi your phone uses: the phone then
switches to mobile data, where the router cannot be reached). It checks again as soon as the app comes
back on screen.
It follows the light or dark mode of your device.

The Wi-Fi icons on the page are embedded in the HTML as base64 and the blinking LED is drawn with CSS.
The LED always blinks, also when *Reduce Motion* is on, because it shows a state.
Only the home-screen icon is a separate file (`apple-touch-icon.png`), because iOS does not reliably
use an icon that is embedded in the page.

Test from a terminal:

```sh
curl http://192.168.1.1/cgi-bin/wifi                      # state and name
curl -X POST 'http://192.168.1.1/cgi-bin/wifi?cmd=off'    # off
curl -X POST 'http://192.168.1.1/cgi-bin/wifi?cmd=on'     # on
```

```sh
curl -X POST 'http://192.168.1.1/cgi-bin/wifi?cmd=low'    # low power
curl -X POST 'http://192.168.1.1/cgi-bin/wifi?cmd=full'   # full power
```

`GET /cgi-bin/wifi` returns for example `{"wifi":"on","status":"starting","mode":"low","name":"OpenWrt"}`:
`wifi` is the saved setting (the position of the switch), `status` is what the radios are really doing,
`mode` is low or full power.

## Hardware button (optional)

`etc/rc.button/reset` changes what a **short press** of the router's reset button does:

| Press | What happens |
|---|---|
| short (less than 3 seconds) | Wi-Fi toggles on or off; the LED shows the progress (see the LED table) |
| 3 to 5 seconds | nothing (as in standard OpenWrt) |
| 5 seconds or longer | **factory reset**, exactly as in standard OpenWrt |

Normally a short press on OpenWrt reboots the router. Holding the button for a factory reset still
works, because the script passes everything except the short press on to OpenWrt's own script, which
is kept as `/etc/rc.button/reset.orig`. `SHORT=3` at the top of the script sets what counts as short.

Install `wifi-switch` first (see "Install"), then (replace `192.168.1.1` with your router's address):

```sh
# 1. check that the button is called "reset" on your device: the list must contain "reset"
ssh root@192.168.1.1 'ls /etc/rc.button/'

# 2. keep OpenWrt's own script (only copies it the first time, never overwrites it)
ssh root@192.168.1.1 '[ -e /etc/rc.button/reset.orig ] || cp /etc/rc.button/reset /etc/rc.button/reset.orig'

# 3. install the new script
scp -O etc/rc.button/reset root@192.168.1.1:/etc/rc.button/reset
ssh root@192.168.1.1 'chmod 755 /etc/rc.button/reset'

# 4. keep both through firmware upgrades with "Keep settings"
ssh root@192.168.1.1 'printf "/etc/rc.button/reset\n/etc/rc.button/reset.orig\n" >> /etc/sysupgrade.conf'
```

Do step 2 **before** step 3. If your device has no button called `reset`, do not install this script.

**Test:** press the button briefly. The LED blinks yellow, then red (off) or green (on).
`logread | grep wifi-switch` shows every switch and when the radios were really on or off.

## External button on an Arduino (optional)

[`WOFB_AR`](WOFB_AR/README.md) (Wifi On/Off Button for ARduino) is a separate button with three LEDs,
on an Arduino Ethernet anywhere on the network. It uses the same `/cgi-bin/wifi` as the web page, so
the access point needs nothing extra:

- **short press** shows the Wi-Fi state, **hold 1 second** switches it,
- every switch is logged with date and time (NTP from the router) and shown on its own small web page,
  also as `log.csv`,
- it also shows whether the router answers and whether the internet works
  (with two small scripts on the router).

Handy when the access point is out of reach, or when the Wi-Fi is off and no phone can reach the page.
See [WOFB_AR/README.md](WOFB_AR/README.md) for the parts, the wiring and the installation.

## Good to know

- **The state is saved.** `wifi-switch` changes the saved Wi-Fi configuration, not just the running state.
  Wi-Fi that is switched off stays off after a power cut or reboot, until you switch it on again.
- **Switching off from a phone on that same Wi-Fi works.** The web page asks the router to wait 2 seconds
  before switching off, so the answer still reaches the phone. Then the phone loses its connection, as expected.
- **Switching on needs another way in.** When the Wi-Fi is off, a phone that only uses this Wi-Fi
  cannot reach the page. Use the reset button, or a device that is connected by cable (or through another
  access point that is still on).
- **Switching on takes a while.** Usually 10 to 30 seconds. A 5 GHz radio on a channel that needs a
  **radar check** (DFS, channels 52 and up) must first listen for about 1 minute, on some channels up to
  10 minutes, before it may transmit. The LED stays yellow during that time. Fixed channels 36 to 48 avoid
  the wait.
- **LED feedback** needs the LEDs to be controllable from `/sys/class/leds/` and the kernel's `timer`
  LED trigger (standard on OpenWrt). The blinking is done by the kernel, so it costs nothing and keeps
  going without a running program. Only the red and green LEDs are touched.
- **Other radios.** The Velop WHW03 V2 also contains Bluetooth and Zigbee chips. Under OpenWrt no
  software drives them; check on your own device with
  `ls /sys/class/bluetooth` and `dmesg | grep -i hci0` (both empty means no Bluetooth device is active).
  A Bluetooth scanner app on a phone next to the router is a good final check.
- **Not tested on every device.** Switch off and on once, with the page and with the button, after installing.

## Security

This is meant for a small private home network. Read this before you use it anywhere else.

- **No password.** Anyone who can reach the router on the local network can open the page and switch
  the Wi-Fi on or off.
- **Runs as root.** On OpenWrt, `uhttpd` runs CGI scripts as root. The web script only acts on exactly
  `cmd=on` or `cmd=off` and ignores everything else, but it is still a script with root rights,
  so do not extend it carelessly with user input.
- **Do not expose it to the internet.** By default the OpenWrt firewall blocks the web interface from the
  WAN side. Keep it that way, and do not add port forwards to the router's web server.
- **Cross-site requests.** The web script sends `Access-Control-Allow-Origin: *` so that the page can be
  hosted elsewhere. That also means a web page you visit on a computer inside your network could, in
  theory, send the same `POST` and switch your Wi-Fi. The worst case is Wi-Fi going on or off.
  If you host the page on the router itself, you can remove the
  `Access-Control-Allow-Origin` line from the script to make this harder.
- **Plain http.** The page and commands are not encrypted. On a home LAN that is acceptable here,
  because there is no password or private data in the traffic.
- **Physical access.** Anyone who can reach the router can toggle the Wi-Fi with the button (and,
  as always with OpenWrt, factory-reset it by holding the button).

In our case the router sits behind its own firewall, the house is off-grid and the network is only used by
the family, so these risks are acceptable. If your situation is different, consider:

- protecting `/cgi-bin/wifi` with HTTP basic authentication (`uhttpd` supports this; see the OpenWrt
  documentation for `uhttpd`),
- or only allowing access from wired devices or a separate management network.

## Hosting the page elsewhere

You can put `wifi.html` (and `apple-touch-icon.png`, in the same folder) on another web server
(for example a NAS). Then:

- Set `ROUTER` to the router's address (see above).
- Serve the page over **http**, not https. A browser blocks an https page from calling an http address
  ("mixed content").
- Keep the `Access-Control-Allow-Origin` line in the web script, otherwise the browser blocks the request.

## Remove

```sh
ssh root@192.168.1.1 '/etc/init.d/wifi-led disable'
ssh root@192.168.1.1 'rm /usr/sbin/wifi-switch /etc/config/wifiswitch /etc/init.d/wifi-led /www/wifi.html /www/apple-touch-icon.png /www/cgi-bin/wifi'
# only if you installed the button script: put OpenWrt's own script back
ssh root@192.168.1.1 'mv /etc/rc.button/reset.orig /etc/rc.button/reset'
```

Also remove the lines you added to `/etc/sysupgrade.conf`.
To switch the radios back on by hand: `uci set wireless.radio0.disabled=0` (and so on for each radio),
then `uci commit wireless; wifi`.

## License

See [LICENSE](LICENSE).
