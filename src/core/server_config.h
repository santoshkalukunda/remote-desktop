#pragma once
// Your RemoteDesk servers. Every copy of the app built from this source connects here:
// users never see or type these addresses. Change them before building a release.
//
//   RD_RELAY_HOST / RD_RELAY_PORT  where relay/server.js runs (the address users connect through)
//   RD_UPDATE_URL                  latest.json served by relay/update-server.js; leave empty to use
//                                  http://<RD_RELAY_HOST>:21117/latest.json (server.js serves it there)
//
// Use a domain name (e.g. relay.yourcompany.com) rather than an IP if you can: you can then move
// the server without shipping a new build. Private addresses (10.x, 192.168.x) only work inside
// that network.
//
// Administrators can still override the relay for one installation (testing, private networks)
// with setup.exe /RELAYHOST=... /RELAYPORT=..., which writes config.ini next to the exe.
#define RD_RELAY_HOST "bru.com.np"
#define RD_RELAY_PORT 21116
// Updates come from the RemoteDesk server itself (server.js serves relay/updates/, nginx passes /remotedesk/ on):
//   https://bru.com.np/remotedesk/latest.json + files/RemoteDesk-setup-<version>.exe (relay/LINUX-SETUP.md)
// The manifest is signed with keys/update-signing-key.pem, so the host doesn't need to be trusted. If it
// doesn't answer, the app falls back to http://<relay host>:21117/latest.json (server.js).
#define RD_UPDATE_URL "https://bru.com.np/remotedesk/latest.json"

// License activation API (relay/license-server.js, served by server.js next to the updates).
// Empty = http://<RD_RELAY_HOST>:21117/api
#define RD_LICENSE_URL "https://bru.com.np/remotedesk/api"

// The https:// addresses above go through nginx on the server, which passes /remotedesk/ on to
// server.js at port 21117 (docs/RemoteDesk - Linux server setup.pdf). If that doesn't answer
// (HTTPS not set up yet), the app falls back to http://<relay host>:21117 directly. Installations
// pointed at another relay (setup.exe /RELAYHOST=...) always use that relay's port 21117.
