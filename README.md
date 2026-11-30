# Velop on/off: switch Wi-Fi on and off from a web page

A tiny web page with one iOS-style switch that turns all Wi-Fi radios of an OpenWrt router or
access point on or off. It shows the current state.

It was written for a Linksys Velop WHW03 V2 running OpenWrt 25.12, used as an access point in an
off-grid house that should be free of radio signals at night. It should work on any OpenWrt device
that runs the standard `uhttpd` web server (the one behind LuCI).

No extra packages, no app, no cloud.

## How it works

```
browser ──HTTP──> router: /www/wifi.html          (the page)
        ──HTTP──> router: /www/cgi-bin/wifi       (small shell script, run by uhttpd)
                           └─ uci set wireless.radioN.disabled=0|1 ; uci commit ; wifi
```

- `www/cgi-bin/wifi` is a CGI shell script.
  - `GET /cgi-bin/wifi` returns the state: `{"wifi":"on"}` or `{"wifi":"off"}`.
  - `POST /cgi-bin/wifi?cmd=on` or `?cmd=off` switches the radios and returns the new state.
- `www/wifi.html` is the page. It asks the script for the state when it opens, and sends the command
  when you tap the switch.

The page does not need to live on the router. You can open it from the NAS, from your computer or any
other web server, as long as it is served over **http** (see "Hosting the page elsewhere").

## Files

| File in this repo | Goes to on the router |
|---|---|
| `www/wifi.html` | `/www/wifi.html` |
| `www/cgi-bin/wifi` | `/www/cgi-bin/wifi` (must be executable) |

## Adapt it to your own setup

1. **Router address.** In `www/wifi.html`, change this line to the IP address of your router or access point:

   ```js
   const ROUTER = '192.168.1.1';
   ```

   `192.168.1.1` is the OpenWrt default. Use the address your device actually has
   (for example `192.168.100.2` for an access point in a `192.168.100.x` network).

2. **Radio names.** The script switches `radio0`, `radio1` and `radio2` (the Velop has three radios).
   Check yours on the router:

   ```sh
   uci show wireless | grep '=wifi-device'
   ```

   A two-radio router usually has `radio0` and `radio1`. Edit this line in `www/cgi-bin/wifi`:

   ```sh
   RADIOS="radio0 radio1 radio2"
   ```

## Install

From the folder of this repo, with your computer on the same network as the router
(replace `192.168.1.1` with your router's address):

```sh
scp -O www/wifi.html      root@192.168.1.1:/www/wifi.html
scp -O www/cgi-bin/wifi   root@192.168.1.1:/www/cgi-bin/wifi
ssh root@192.168.1.1 'chmod 755 /www/cgi-bin/wifi'
```

- `-O` makes macOS/Linux `scp` use the old protocol. OpenWrt has no SFTP server by default,
  so without it `scp` fails.
- If `scp` says the host key changed (after a re-flash), run `ssh-keygen -R 192.168.1.1` first.

**Keep the files through firmware upgrades** (when you flash with "Keep settings"):

```sh
ssh root@192.168.1.1 'printf "/www/wifi.html\n/www/cgi-bin/wifi\n" >> /etc/sysupgrade.conf'
```

## Use

Open `http://192.168.1.1/wifi.html` (your router's address).
On an iPhone: Share → **Add to Home Screen**, so it opens like an app.

The page shows a Wi-Fi icon, the current state and one iOS-style switch: tap it to switch the Wi-Fi
on or off. It follows the light or dark mode of your device.

The page is a single file: the icons (Wi-Fi on, Wi-Fi off and the home-screen icon) are embedded in
the HTML as base64, so no other files are needed on the router.

Test from a terminal:

```sh
curl http://192.168.1.1/cgi-bin/wifi                      # state
curl -X POST 'http://192.168.1.1/cgi-bin/wifi?cmd=off'    # off
curl -X POST 'http://192.168.1.1/cgi-bin/wifi?cmd=on'     # on
```

## Good to know

- **The state is saved.** The script changes the saved Wi-Fi configuration, not just the running state.
  Wi-Fi that is switched off stays off after a power cut or reboot, until you switch it on again.
- **Switching off from a phone on that same Wi-Fi works.** The router waits 2 seconds before switching
  off, so the answer still reaches the phone. Then the phone loses its connection, as expected.
- **Switching on needs another way in.** When the Wi-Fi is off, a phone that only uses this Wi-Fi
  cannot reach the page. Switch it on from a device that is connected by cable (or through another
  access point that is still on). A hardware button on the router is a good extra fallback.
- **Switching on takes about 30 seconds** before the network is visible again.
- **Other radios.** The Velop WHW03 V2 also contains Bluetooth and Zigbee chips. Under OpenWrt no
  software drives them; check on your own device with
  `ls /sys/class/bluetooth` and `dmesg | grep -i hci0` (both empty means no Bluetooth device is active).
  A Bluetooth scanner app on a phone next to the router is a good final check.
- **Not tested on every device.** Switch off and on once after installing.

## Security

This is meant for a small private home network. Read this before you use it anywhere else.

- **No password.** Anyone who can reach the router on the local network can open the page and switch
  the Wi-Fi on or off.
- **Runs as root.** On OpenWrt, `uhttpd` runs CGI scripts as root. The script only acts on exactly
  `cmd=on` or `cmd=off` and ignores everything else, but it is still a script with root rights,
  so do not extend it carelessly with user input.
- **Do not expose it to the internet.** By default the OpenWrt firewall blocks the web interface from the
  WAN side. Keep it that way, and do not add port forwards to the router's web server.
- **Cross-site requests.** The script sends `Access-Control-Allow-Origin: *` so that the page can be
  hosted elsewhere. That also means a web page you visit on a computer inside your network could, in
  theory, send the same `POST` and switch your Wi-Fi. The worst case is Wi-Fi going on or off.
  If you host the page on the router itself, you can remove the
  `Access-Control-Allow-Origin` line from the script to make this harder.
- **Plain http.** The page and commands are not encrypted. On a home LAN that is acceptable here,
  because there is no password or private data in the traffic.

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
- Keep the `Access-Control-Allow-Origin` line in the script, otherwise the browser blocks the request.

## Remove

```sh
ssh root@192.168.1.1 'rm /www/wifi.html /www/cgi-bin/wifi'
```

Also remove the two lines from `/etc/sysupgrade.conf` if you added them.
To switch the radios back on by hand: `uci set wireless.radio0.disabled=0` (and so on for each radio),
then `uci commit wireless; wifi`.

## License

See [LICENSE](LICENSE).
