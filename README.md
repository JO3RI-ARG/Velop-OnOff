# Velop on/off: switch Wi-Fi on and off from a web page or the reset button

Switch all Wi-Fi radios of an OpenWrt router or access point on and off:

- from a **web page** with one iOS-style switch, which also shows the current state,
- or with a **short press of the router's reset button**.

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
wifi-switch led        # set the LED to match the setting (used at boot)
```

**How "really on" is checked:** a radio counts as on when OpenWrt reports it as up
(`ubus call network.wireless status`) **and** all its Wi-Fi interfaces are running
(`/sys/class/net/<interface>/operstate`). Switching off is finished when no radio is up any more.

## Adapt it to your own setup

1. **Router address.** In `www/wifi.html`, change this line to the IP address of your router or access point:

   ```js
   const ROUTER = '192.168.1.1';
   ```

   `192.168.1.1` is the OpenWrt default. Use the address your device actually has
   (for example `192.168.100.2` for an access point in a `192.168.100.x` network).

2. **Radio names.** `wifi-switch` switches `radio0`, `radio1` and `radio2` (the Velop has three radios).
   Check yours on the router:

   ```sh
   uci show wireless | grep '=wifi-device'
   ```

   A two-radio router usually has `radio0` and `radio1`. Edit this line in `usr/sbin/wifi-switch`:

   ```sh
   RADIOS="radio0 radio1 radio2"
   ```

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
scp -O www/cgi-bin/wifi      root@192.168.1.1:/www/cgi-bin/wifi
scp -O www/wifi.html         root@192.168.1.1:/www/wifi.html
scp -O www/apple-touch-icon.png root@192.168.1.1:/www/apple-touch-icon.png
scp -O etc/init.d/wifi-led   root@192.168.1.1:/etc/init.d/wifi-led
ssh root@192.168.1.1 'chmod 755 /usr/sbin/wifi-switch /www/cgi-bin/wifi /etc/init.d/wifi-led'
ssh root@192.168.1.1 'chmod 644 /www/wifi.html /www/apple-touch-icon.png'
ssh root@192.168.1.1 '/etc/init.d/wifi-led enable'
```

The `chmod` lines matter: `scp` copies the file permissions from your computer, and the OpenWrt
web server refuses (`403 Forbidden`) to serve files that are not readable for everyone. This happens
easily when the repo is on an external drive.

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
- one iOS-style switch: tap it to switch the Wi-Fi on or off.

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

`GET /cgi-bin/wifi` returns for example `{"wifi":"on","status":"starting","name":"OpenWrt"}`:
`wifi` is the saved setting (the position of the switch), `status` is what the radios are really doing.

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
ssh root@192.168.1.1 'rm /usr/sbin/wifi-switch /etc/init.d/wifi-led /www/wifi.html /www/apple-touch-icon.png /www/cgi-bin/wifi'
# only if you installed the button script: put OpenWrt's own script back
ssh root@192.168.1.1 'mv /etc/rc.button/reset.orig /etc/rc.button/reset'
```

Also remove the lines you added to `/etc/sysupgrade.conf`.
To switch the radios back on by hand: `uci set wireless.radio0.disabled=0` (and so on for each radio),
then `uci commit wireless; wifi`.

## License

See [LICENSE](LICENSE).
