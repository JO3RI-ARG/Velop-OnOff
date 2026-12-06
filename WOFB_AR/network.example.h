#ifndef NETWORK_H
#define NETWORK_H

// Copy this file to network.h and fill in your own addresses.
// network.h is not in git (see .gitignore), so your real addresses stay private.

// MAC address: from the sticker under the Arduino Ethernet board.
// Every device on the network needs its own MAC address.
byte myMac[] = { 0x90, 0xA2, 0xDA, 0x00, 0x00, 0x00 };

IPAddress myIp(192, 168, 100, 6);          // this Arduino (a free, fixed address)
IPAddress myGateway(192, 168, 100, 1);     // the main router
IPAddress myDns(192, 168, 100, 1);
IPAddress mySubnet(255, 255, 255, 0);

IPAddress velopIp(192, 168, 100, 2);       // the access point with wifi-switch installed
IPAddress routerIp(192, 168, 100, 1);      // the router: its web server answers /cgi-bin/internet
IPAddress ntpIp(192, 168, 100, 1);         // NTP server (OpenWrt: System -> Time Synchronization -> Provide NTP server)

const char routerName[] PROGMEM = "router"; // name of the router on the web page ("router heartbeat healthy")

#endif
