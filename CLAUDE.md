# RemoteDesk: project handoff

Read this first. It explains the project, how to build and publish it, and the rules to follow. It is written
so that work can continue on another PC, by a person or by Claude.

Designed and developed by **Balram Upadhyay** and **Santosh Kalukunda** (bru.com.np).

## 1. What RemoteDesk is

A Windows remote desktop app (similar to AnyDesk). It is a native Win32 C++ app, with a Node.js server on Linux.

| Part | Where | What it does |
|---|---|---|
| App | `src/` (C++, one exe) | Viewer and host in one `RemoteDesk.exe`. Screen sharing, input, file transfer (resumable, pause/resume), recording, remote sound, voice calls, permissions, Wake-on-LAN, Pro license |
| Lock-screen service | `src/app/service.cpp`, `agent.cpp` | `RemoteDeskService` (LocalSystem) runs `RemoteDesk.exe --agent` in the console session, so the lock and sign-in screens can be controlled. The app talks to it over the pipe `\\.\pipe\RemoteDeskAgent-<session>` |
| Server | `relay/server.js` | Relay on TCP **21116**, plus updates and the license API on **21117** (`update-server.js`, `license-server.js`) |
| Installer | `installer/RemoteDesk.iss` | Inno Setup. Gives `build\setup.exe` (with the optional lock-screen service) |
| Store package | `build-msix.ps1`, `packaging/` | `build\RemoteDesk.msix` for the Microsoft Store (no service) |
| Tools | `tools/release.js`, `tools/license.js` | Sign and publish releases; create and revoke license keys |

Main docs: `README.md`, `relay/DEPLOY.md` (server), `STORE.md` (Store),
`docs/RemoteDesk - Linux server setup.pdf`, `docs/RemoteDesk - Wake-on-LAN guide.pdf`.

## 2. Current state (December 2026)

- **Version:** 1.5.6 is released (`src/core/version.h`), signed, MSIX 1.5.6.0 built. Git branch `jackrourkek/ui`; `main` is older.
- **Server (from 1.5.6, everything on bru.com.np; the server is NOT set up yet, see `relay/LINUX-SETUP.md`):**
  - relay `bru.com.np:21116`
  - updates `https://bru.com.np/remotedesk/latest.json` (server.js serves `relay/updates/` through nginx `/remotedesk/`)
  - licenses `https://bru.com.np/remotedesk/api`
  - 1.5.4 / 1.5.5 were test builds: 1.5.4 asked diyalodev for updates, 1.5.5 used diyalodev for everything. diyalodev's
    `public/downloads/remotedesk/` holds 1.5.6 so those copies move back to bru.
  - If HTTPS doesn't answer, the app falls back to `http://<relay host>:21117`.
  - Released versions up to 1.5.3 still use the **old server, 10.13.174.12**. That is a server.js on the old office PC, serving `relay\updates\` from that PC's copy of this folder.
- **Credits** ("Designed and developed by Balram Upadhyay and Santosh Kalukunda") are in:
  - the Settings page footer
  - the exe version info (`src/app.rc`)
  - the installer (`AppPublisher`, `AppPublisherURL`)
  - `README.md`
- **Microsoft Store:**
  - The app is reserved in Partner Center as **"Remote Desktop (Client)"**. The identity is in `build-msix.ps1`: Name `Kalukunda.RemoteDesktopClient`, publisher `Kalukunda`.
  - Not submitted yet. It needs the public server and a privacy policy URL first.
- **Privacy policy:** `docs/PRIVACY-draft.txt` is a draft. It needs a support email and a date. Then:
  - replace `PRIVACY.txt` with it
  - bump `POLICY_VERSION` in `src/core/app.h`
  - bump `PolicyDate` in `installer/RemoteDesk.iss`

## 3. Next steps, in order

1. **Set up the Linux server** for bru.com.np. Follow `docs/RemoteDesk - Linux server setup.pdf`; the same steps are in `relay/DEPLOY.md`. In short:
   - a VPS, with a DNS A record pointing to it
   - Node 20, files in `/opt/remotedesk`
   - the systemd unit `relay/deploy/remotedesk-relay.service`
   - ufw open for 22, 80, 443, 21116 and 21117
   - nginx and certbot, with `location /remotedesk/ { proxy_pass http://127.0.0.1:21117/; proxy_set_header X-Real-IP $remote_addr; ... }`

   If the bru.com.np website is hosted somewhere else, use a subdomain such as `remote.bru.com.np`, and change the three addresses in `server_config.h`.
2. **Check it from Windows:**
   - `Test-NetConnection bru.com.np -Port 21116`
   - `curl.exe https://bru.com.np/remotedesk/latest.json`
3. **Release the switch-over version:** run `release.bat 1.5.4 "Moves to the new server"`.
4. **Publish 1.5.4 on BOTH servers:**
   - The **old** one (10.13.174.12): installed apps only know that address, and they move to bru.com.np by updating.
   - The **new** one.

   Keep the old server running for a few weeks.
5. **Licenses:** copy the newest `relay/licenses/` to the server. From then on, create keys **on the server** (see section 6).
6. **Privacy policy:** finish it and publish it as a web page, for example `https://bru.com.np/remotedesk/privacy`.
7. **Store:** submit `build\RemoteDesk.msix` in Partner Center (see `STORE.md`). The submission needs:
   - the privacy policy URL
   - a justification for the `runFullTrust` capability (screen capture, input, files) and for the microphone (calls)
   - test notes for the testers: two PCs and a password

## 4. Setting up the other PC (build machine)

1. **Get the code:** `git clone https://github.com/santoshkalukunda/remote-desktop.git`, then `git checkout jackrourkek/ui` (all the current work is on this branch).
2. **Install the tools:**
   - MinGW-w64: `winget install BrechtSanders.WinLibs.POSIX.UCRT`. `g++` must be on PATH. `build.bat` copes with spaces in the path by using the short 8.3 path and `GCC_EXEC_PREFIX`.
   - Inno Setup 6: `winget install JRSoftware.InnoSetup`
   - Node.js 18 or newer: `winget install OpenJS.NodeJS.LTS`
   - Windows SDK, for the MSIX: `winget install Microsoft.WindowsSDK.10.0.26100`
3. **Copy the secret folders from the old PC.** Use a USB stick or an encrypted archive. Never use git, chat or email. They are git-ignored on purpose:

   | Folder | Why |
   |---|---|
   | `keys/` (`update-signing-key.pem`) | **Required to publish updates.** Apps only install updates signed with it. If it's lost, apps can never be updated again |
   | `relay/licenses/` (`license-signing-key.pem`, `licenses.json`) | License signing key and key database. These belong on the live server; keep a backup |
   | `relay/updates/` | Releases published so far (`latest.json`, `files/RemoteDesk-setup-*.exe`). Optional; `release.bat` writes new ones |

4. **Test it:** run `build.bat`, which should end with "Built build\RemoteDesk.exe". Then `build-installer.bat` should produce `build\setup.exe`.

## 5. Build and release commands

| Command | What it does |
|---|---|
| `build.bat` | Compiles `build\RemoteDesk.exe` (MSVC or MinGW, static) |
| `build-installer.bat` | `build\setup.exe` (Inno Setup) |
| `package.bat` | Builds everything without publishing |
| `release.bat 1.5.3 "notes"` | Bumps `version.h`, builds the exe and setup, signs and publishes to `relay\updates\`, then builds `build\RemoteDesk.msix` |
| `.\build-msix.ps1` | Builds only the Store package |

After `release.bat`, upload to the server, installer first:

```powershell
scp relay\updates\files\RemoteDesk-setup-1.5.3.exe root@bru.com.np:/opt/remotedesk/relay/updates/files/
scp relay\updates\latest.json root@bru.com.np:/opt/remotedesk/relay/updates/
ssh root@bru.com.np "chown -R remotedesk:remotedesk /opt/remotedesk/relay/updates"
```

**Website download (fonelekha / diyalodev): download only.** `C:\nginx\html\admin-panel\public\downloads\remotedesk\`
(`RemoteDesk-setup.exe` = copy of the newest installer) feeds the website Downloads page (`/download`). The apps never read
updates there (from 1.5.6 `RD_UPDATE_URL` is bru). After `release.bat`, optionally copy the new installer over
`RemoteDesk-setup.exe` (and `files/` + `latest.json`, which the page reads for the version shown).

Apps offer the update the next time they start, or within 6 hours if they stay open. For the Store, upload
`build\RemoteDesk.msix` as a new submission. The Store needs a higher version each time.

## 6. License keys (RemoteDesk Pro)

Create them on the server, where the database lives:

```sh
cd /opt/remotedesk
sudo -u remotedesk LICENSE_DIR=/opt/remotedesk/relay/licenses node tools/license.js create --seats 1 --days 365 --note "Customer"
sudo -u remotedesk LICENSE_DIR=/opt/remotedesk/relay/licenses node tools/license.js list
sudo -u remotedesk LICENSE_DIR=/opt/remotedesk/relay/licenses node tools/license.js revoke <key|serial>
```

The key is shown only once. No restart is needed. The public half of the license key is compiled into the app
(`src/core/license_key.h`), so **never run `license.js init` again**: it would make every existing license invalid.

## 7. Code map (for changes)

- `src/core/`:
  - `common.h`: the protocol message list (`MSG_*` up to 35, `MSG_FILE_RESUME`), `CAP_*` capabilities, `PERM_*` permissions (`PERM_ALL` = 31)
  - `server_config.h`: server addresses
  - `version.h`
- `src/app/`:
  - `main.cpp`: command-line flags `--service`, `--agent`, `--install-service`, `--uninstall-service`, `--stop-service`, `--setup-wol`
  - `relay.cpp`: server connection and Wake-on-LAN sending
  - `updater.cpp`, `license.cpp`, `settings.cpp`
  - `service.cpp`, `agent.cpp`, `agent_link.cpp`: lock-screen service
  - `wol.cpp`: Wake-on-LAN setup on the PC
- `src/remote/`:
  - `host.cpp` and `viewer.cpp`: the two ends of a session
  - `files.cpp`: transfers
  - `audio.cpp`: ADPCM sound and calls
  - `sessions.cpp`, `access_prompt.cpp`
- `src/screens/`: the main window pages (home, access, settings, session panel, call prompt)
- `relay/server.js`: relay, Wake-on-LAN (NET/WAKE/BYE, `data/wol.json`), live hosts

**Gotchas:**
- Some files use CRLF line endings: keep whatever the file already uses.
- MinGW `fstream` doesn't accept wide paths: use the Win32 helpers.
- In MinGW there's no `AoAc`, so use `spare2[2]` (see `wol.cpp`).

## 8. Rules (learned the hard way)

- **Test copies must not talk to the real service.** On a PC where the RemoteDesk service is installed, A/B test builds must rename the pipe and mutex (`RemoteDeskAgent-` to `RemoteDeskTestAgent-` in `src/core/pipe.h` and `src/app/agent.cpp`). A test once changed the real service's unattended password and cleared its license.
- Run `release.bat` only when the owner asks for a release.
- Never stop processes by port. Don't touch a running `server.js` or the user's running RemoteDesk without asking.
- Never commit or share `keys/`, `relay/licenses/`, or any `.pem` file.
- Don't leave test files in the user's Downloads, Pictures or Videos. Crop screenshots so they don't show the user's screen.
- Lock-screen access needs the **setup.exe** install, for all users, with the service. The Store version can't have it.
- Wake-on-LAN works from Sleep. It works from shutdown only with onboard network cards that support it; USB adapters usually don't. See the Wake-on-LAN guide.
