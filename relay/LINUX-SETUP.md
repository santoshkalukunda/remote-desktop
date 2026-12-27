# RemoteDesk server on Linux (bru.com.np): to do

**Status (2026-12-27): not set up yet.** RemoteDesk 1.5.6 points everything at bru.com.np. Until the steps below are done
on bru.com.np, installed apps show **Connecting…** and cannot activate licenses.

What the apps (1.5.6 and later) expect, built in `src/core/server_config.h`:

| What | Address | Served by |
|---|---|---|
| Connections (relay) | `bru.com.np:21116` (raw TCP) | `server.js` |
| Updates | `https://bru.com.np/remotedesk/latest.json` (+ `files/RemoteDesk-setup-<ver>.exe`) | nginx → `server.js` port 21117, from `/opt/remotedesk/relay/updates/` |
| Licenses | `https://bru.com.np/remotedesk/api/...` | nginx → `server.js` port 21117 |
| Fallback when HTTPS fails | `http://bru.com.np:21117/latest.json`, `/api/...` | `server.js` directly |

`server.js` is plain Node.js: no `npm install`, no database. One systemd service runs it.
The fonelekha website (`/download`) only offers a copy of the installer for download; the apps never ask fonelekha.

---

## 0. Before you start

- A Linux server with systemd and sudo (Ubuntu / Debian / AlmaLinux / Rocky all work).
- **DNS:** `bru.com.np` must point straight at this server. Behind Cloudflare with the orange cloud (proxied), raw TCP
  on 21116 never arrives: set the record to *DNS only*.
- Files from the build PC (`C:\nginx\html\remote-desktop\relay\`): `server.js`, `update-server.js`, `license-server.js`,
  `license-store.js`, `deploy/`, `licenses/` (`license-signing-key.pem` + `licenses.json`) and from `updates/` only
  `latest.json` + `files/RemoteDesk-setup-<newest>.exe`.
  **Never copy** `keys/update-signing-key.pem` (stays on the build PC).
- Do **not** install or enable a firewall tool just for this (step 4 says what to do instead).

## 1. Node.js 18 or newer

```sh
node --version || sudo apt install -y nodejs        # Debian / Ubuntu  (dnf install -y nodejs on AlmaLinux / Rocky)
which node                                         # /usr/bin/node (the service file uses that path)
```

## 2. Copy the files

From the build PC (Git Bash), only what the server needs:

```sh
R=C:/nginx/html/remote-desktop/relay
ssh USER@bru.com.np "mkdir -p /tmp/relay/updates/files"
scp -r $R/server.js $R/update-server.js $R/license-server.js $R/license-store.js $R/deploy $R/licenses USER@bru.com.np:/tmp/relay/
scp $R/updates/latest.json USER@bru.com.np:/tmp/relay/updates/
scp $R/updates/files/RemoteDesk-setup-1.5.6.exe USER@bru.com.np:/tmp/relay/updates/files/
```

On the server:

```sh
sudo useradd --system --home /opt/remotedesk --shell /usr/sbin/nologin remotedesk   # service account: no login, no sudo
sudo mkdir -p /opt/remotedesk
sudo cp -r /tmp/relay /opt/remotedesk/
sudo mkdir -p /opt/remotedesk/relay/data
sudo chown -R remotedesk:remotedesk /opt/remotedesk
sudo chmod 600 /opt/remotedesk/relay/licenses/license-signing-key.pem
rm -rf /tmp/relay
```

## 3. Run it as a service

```sh
sudo cp /opt/remotedesk/relay/deploy/remotedesk-relay.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable --now remotedesk-relay
sudo systemctl status remotedesk-relay        # active (running)
journalctl -u remotedesk-relay -n 20          # "relay listening on :21116", "serving ... on :21117"
```

## 4. Let ports 21116 and 21117 (TCP) in

Find out what the server uses, and add the two ports only there:

| `command` shows | Do |
|---|---|
| `sudo ufw status` → active | `sudo ufw allow 21116/tcp && sudo ufw allow 21117/tcp` |
| `sudo firewall-cmd --state` → running | `sudo firewall-cmd --permanent --add-port=21116/tcp --add-port=21117/tcp && sudo firewall-cmd --reload` |
| neither, `sudo iptables -L INPUT -n` → `policy ACCEPT` | nothing on the server |

Always: allow **21116 and 21117 TCP inbound** in the hosting provider's firewall / security group for bru.com.np.

## 5. HTTPS for updates and licenses (nginx)

In the `server { listen 443 ssl; server_name bru.com.np ... }` block (certificate: `sudo certbot --nginx -d bru.com.np`
if there is none yet), above any `location /`:

```nginx
    location /remotedesk/ {
        proxy_pass http://127.0.0.1:21117/;      # trailing slash: /remotedesk/x -> /x
        proxy_set_header Host $host;
        proxy_set_header X-Real-IP $remote_addr; # license rate limits per real client
        proxy_read_timeout 300s;
        client_max_body_size 1m;
        proxy_buffering off;                     # installers stream straight through
    }
```

```sh
sudo nginx -t && sudo systemctl reload nginx
```

## 6. Check (from your own PC)

```sh
nc -vz bru.com.np 21116                                         # open  (PowerShell: Test-NetConnection bru.com.np -Port 21116)
curl -s https://bru.com.np/remotedesk/latest.json               # {"version":"1.5.6",...}
curl -s -X POST https://bru.com.np/remotedesk/api/check -d "{}" # short JSON error = OK; an HTML 404 page = step 5 missing
curl -s http://bru.com.np:21117/latest.json                     # same JSON (fallback)
```

Then open RemoteDesk: **Connecting…** turns online within seconds.

## Publishing a new version later

On the build PC: `release.bat 1.5.7 "What changed"`, then upload (installer FIRST, latest.json LAST):

```sh
scp C:/nginx/html/remote-desktop/relay/updates/files/RemoteDesk-setup-1.5.7.exe USER@bru.com.np:/tmp/
scp C:/nginx/html/remote-desktop/relay/updates/latest.json USER@bru.com.np:/tmp/
ssh USER@bru.com.np 'sudo mv /tmp/RemoteDesk-setup-1.5.7.exe /opt/remotedesk/relay/updates/files/ && \
  sudo mv /tmp/latest.json /opt/remotedesk/relay/updates/ && sudo chown -R remotedesk:remotedesk /opt/remotedesk/relay/updates'
```

No restart needed. Optional: copy the installer over `public/downloads/remotedesk/RemoteDesk-setup.exe` on the fonelekha
website so its Downloads page offers the newest one.

## Daily use

| Task | Command |
|---|---|
| Live log | `journalctl -u remotedesk-relay -f` |
| Restart | `sudo systemctl restart remotedesk-relay` |
| New server code | copy the .js files to `/opt/remotedesk/relay/`, `chown -R remotedesk:remotedesk`, restart |
| Backup (daily) | `/opt/remotedesk/relay/licenses/` (key + issued licenses) |

## Undo everything (any server, e.g. the diyalodev.com test setup of 2026-12-27)

The test setup on diyalodev.com is not used any more (the system administrator does not allow the extra service and ports
there). Run this on that server, or on any server where these steps should be taken back. Nothing else on the server
(users, website, SSH, firewall) is touched.

```sh
# 1. stop and remove the service
sudo systemctl disable --now remotedesk-relay
sudo rm -f /etc/systemd/system/remotedesk-relay.service
sudo systemctl daemon-reload
sudo systemctl reset-failed remotedesk-relay 2>/dev/null

# 2. remove the files and the service account
sudo rm -rf /opt/remotedesk /tmp/relay
sudo userdel remotedesk
sudo groupdel remotedesk 2>/dev/null     # only if it says the group still exists

# 3. only if the nginx "location /remotedesk/" block was added: delete it from the site file, then
sudo nginx -t && sudo systemctl reload nginx

# 4. only if ports were opened for it (ufw / firewalld / provider panel): close 21116 and 21117 again there
```

Check it is gone:

```sh
systemctl status remotedesk-relay      # "could not be found"
id remotedesk                          # "no such user"
sudo ss -ltnp | grep -E '2111[67]'     # prints nothing
```

Leave alone:
- **Node.js**: if `apt install nodejs` was run for this, ask the system administrator before removing it; other systems on
  the server may use it.
- **License files**: deleting `/opt/remotedesk` loses nothing, the originals are on the build PC in `relay\licenses\`.
- The website's `public/downloads/remotedesk/` (installer download + latest.json) stays: copies installed during the test
  read their update from there and move to 1.5.6 (bru.com.np).

## If it does not connect

| Symptom | Look at |
|---|---|
| `nc` to 21116 times out | provider firewall, step 4, Cloudflare proxy on the DNS record |
| `nc` refused | `systemctl status remotedesk-relay`, `journalctl -u remotedesk-relay -n 50` |
| Service fails (EACCES / read-only) | `sudo chown -R remotedesk:remotedesk /opt/remotedesk` |
| `node: not found` in the log | `which node`; fix `ExecStart=` in the service file, `daemon-reload`, restart |
| latest.json / license fails, relay fine | step 5 (HTML 404 = nginx block missing) and port 21117 |
