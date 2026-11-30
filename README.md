# Velop on/off: switch Wi-Fi on and off from a web page or the reset button

Switch all Wi-Fi radios of an OpenWrt router or access point on and off:

- from a **web page** with one iOS-style switch, which also shows the current state,
- or with a **short press of the router's reset button**.

The router's LED confirms every switch: **red, softly pulsing** = Wi-Fi off, **purple, softly pulsing** =
Wi-Fi on. The pulse lasts about 5 seconds, then the LED goes back to what it was doing. The web page
shows the same LED, pulsing all the time.

It was written for a Linksys Velop WHW03 V2 running OpenWrt 25.12, used as an access point in an
off-grid house that should be free of radio signals at night. It should work on most OpenWrt devices
that run the standard `uhttpd` web server (the one behind LuCI).

No extra packages, no app, no cloud.

## How it works

```
web page  ──HTTP──> /www/cgi-bin/wifi ──┐
                                        ├──> /usr/sbin/wifi-switch ──> uci (save) + wifi (apply) + LED pulse
reset button ─────> /etc/rc.button/reset┘
```

| File in this repo | Goes to on the router | What it does |
|---|---|---|
| `usr/sbin/wifi-switch` | `/usr/sbin/wifi-switch` | Does the actual work: switches the radios, saves the setting, pulses the LED |
| `www/cgi-bin/wifi` | `/www/cgi-bin/wifi` | Web interface for `wifi-switch`, run by `uhttpd` |
| `www/wifi.html` | `/www/wifi.html` | The web page |
| `etc/rc.button/reset` | `/etc/rc.button/reset` | Optional: short press of the reset button = toggle Wi-Fi |

All three scripts must be executable on the router (`chmod 755`).

`wifi-switch` can also be used by hand on the router:

```sh
wifi-switch state      # prints on or off
wifi-switch on
wifi-switch off
wifi-switch toggle
wifi-switch off 2      # switch off after 2 seconds (used by the web page)
```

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

   `wifi-switch` uses the first LED with `red`, `green` or `blue` in its name. Purple is red and blue
   together. If your LEDs have other names, fill them in at the top of `usr/sbin/wifi-switch`
   (the full path of the LED's folder in `/sys/class/leds/`):

   ```sh
   LED_RED="/sys/class/leds/<your red LED>"
   LED_GREEN="/sys/class/leds/<your green LED>"
   LED_BLUE="/sys/class/leds/<your blue LED>"
   ```

   If no red LED is found, Wi-Fi still switches, only without LED feedback.
   `PULSE_SECONDS=5` sets how long the LED pulses.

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
ssh root@192.168.1.1 'chmod 755 /usr/sbin/wifi-switch /www/cgi-bin/wifi'
```

- `-O` makes macOS/Linux `scp` use the old protocol. OpenWrt has no SFTP server by default,
  so without it `scp` fails.
- If `scp` says the host key changed (after a re-flash), run `ssh-keygen -R 192.168.1.1` first.

Test it on the router before using the page:

```sh
ssh root@192.168.1.1 'wifi-switch state'
```

**Keep the files through firmware upgrades** (when you flash with "Keep settings"):

```sh
ssh root@192.168.1.1 'printf "/usr/sbin/wifi-switch\n/www/wifi.html\n/www/cgi-bin/wifi\n" >> /etc/sysupgrade.conf'
```

## Use the web page

Open `http://192.168.1.1/wifi.html` (your router's address).
On an iPhone: Share → **Add to Home Screen**, so it opens like an app.

The page shows, from top to bottom:

- the **name of the router**,
- the **connection** to the router: *Connecting…*, *Connected* or *Not connected*,
- a hint, such as *You can toggle the switch*,
- a Wi-Fi icon,
- the **router LED** (red = off, purple = on, softly pulsing) and the state,
- one iOS-style switch: tap it to switch the Wi-Fi on or off.

The page checks the router every 10 seconds, so it notices when the connection is lost (for example
after switching off the Wi-Fi your phone uses) and when it comes back.
It follows the light or dark mode of your device.

The page is a single file: the icons (Wi-Fi on, Wi-Fi off and the home-screen icon) are embedded in
the HTML as base64, and the pulsing LED is drawn with CSS, so no other files are needed on the router.

Test from a terminal:

```sh
curl http://192.168.1.1/cgi-bin/wifi                      # state and name
curl -X POST 'http://192.168.1.1/cgi-bin/wifi?cmd=off'    # off
curl -X POST 'http://192.168.1.1/cgi-bin/wifi?cmd=on'     # on
```

`GET /cgi-bin/wifi` returns for example `{"wifi":"on","name":"OpenWrt"}`.

## Hardware button (optional)

`etc/rc.button/reset` changes what a **short press** of the router's reset button does:

| Press | What happens |
|---|---|
| short (less than 3 seconds) | Wi-Fi toggles on or off; the LED pulses purple (on) or red (off) |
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

**Test:** press the button briefly. The LED pulses and the Wi-Fi changes. `logread | grep wifi-switch`
shows every switch.

## Good to know

- **The state is saved.** `wifi-switch` changes the saved Wi-Fi configuration, not just the running state.
  Wi-Fi that is switched off stays off after a power cut or reboot, until you switch it on again.
- **Switching off from a phone on that same Wi-Fi works.** The web page asks the router to wait 2 seconds
  before switching off, so the answer still reaches the phone. Then the phone loses its connection, as expected.
- **Switching on needs another way in.** When the Wi-Fi is off, a phone that only uses this Wi-Fi
  cannot reach the page. Use the reset button, or a device that is connected by cable (or through another
  access point that is still on).
- **Switching on takes about 30 seconds** before the network is visible again.
- **LED feedback** needs the LEDs to be controllable from `/sys/class/leds/` (most OpenWrt devices).
  `wifi-switch` picks the best way your device offers to make the LED pulse:
  1. the kernel's `pattern` LED trigger (smoothest; check with `cat /sys/class/leds/<LED>/trigger`),
  2. a loop with short pauses (needs `sleep 0.05` or `usleep`, which not every OpenWrt build has),
  3. the kernel's `timer` LED trigger: the LED **blinks** instead of fading,
  4. otherwise the LED lights up steadily in the colour for 5 seconds.

  The `pattern` trigger is in the package `kmod-ledtrig-pattern`
  (`apk add kmod-ledtrig-pattern` on OpenWrt 25.12, needs internet).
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

You can put `wifi.html` on another web server (for example a NAS). Then:

- Set `ROUTER` to the router's address (see above).
- Serve the page over **http**, not https. A browser blocks an https page from calling an http address
  ("mixed content").
- Keep the `Access-Control-Allow-Origin` line in the web script, otherwise the browser blocks the request.

## Remove

```sh
ssh root@192.168.1.1 'rm /usr/sbin/wifi-switch /www/wifi.html /www/cgi-bin/wifi'
# only if you installed the button script: put OpenWrt's own script back
ssh root@192.168.1.1 'mv /etc/rc.button/reset.orig /etc/rc.button/reset'
```

Also remove the lines you added to `/etc/sysupgrade.conf`.
To switch the radios back on by hand: `uci set wireless.radio0.disabled=0` (and so on for each radio),
then `uci commit wireless; wifi`.

## License

See [LICENSE](LICENSE).
