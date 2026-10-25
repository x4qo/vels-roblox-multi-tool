# Vels Multi Tool

Vels Multi Tool is a Windows desktop utility for Roblox workflows. It is a native C++ Win32 app whose interface is an HTML page rendered with Microsoft Edge WebView2, kept separate from the automation/backend code. The page, brand icon and `WebView2Loader.dll` are all embedded in the exe; text uses the Windows system font (Segoe UI).

## Features

**Multiple clients.** Toggling Multi Instance holds the singleton mutex and closes any `ROBLOX_singletonEvent` handles, which is what lets a second client start at all. The handles are closed from user mode (duplicate-and-close), with `handle64.exe` only as a fallback when a client can't be opened that way. Running instances are counted live.

**Accounts.** Add them by logging in through Chrome, pasting cookies, or loading a cookie file. The store is encrypted with Windows DPAPI, so `accounts.dat` only decrypts on the machine that wrote it. Each account keeps its avatar, stats, an optional alias and password, and a menu to copy its cookie, `user:pass`, username or password.

**Launching.** Select any number of accounts and send them all into a Place ID. Paste a private server link (`roblox.com/share?code=...&type=Server`, or a `?privateServerLinkCode=` URL) and it resolves the code through Roblox's share-link API, then launches every selected account into that server. Places and private servers can both be saved as named presets.

**Downgrading.** Live, previous and upcoming Windows versions come from the WEAO API. Picking one downloads the packages from Roblox's deployment CDN the same way rdd.weao.gg does, unpacks them into `Builds\<version-hash>` next to the exe, and writes the `AppSettings.xml` the client needs. A switch decides whether launches use that build or your normal install, so deleting the folder is all it takes to undo.

**Custom font.** Settings → Roblox font takes a `.ttf`, `.otf` or `.ttc` and uses it for all text in the client. The font is copied to `content\fonts\CustomFont.ttf` in every Roblox install (system installs and downloaded builds) and each file in `content\fonts\families` is pointed at it. The untouched family files are kept in `families.velsbak`, so switching it off puts them back. Roblox updates land in a new folder, so the font is re-applied at startup and before each launch. If Bloxstrap or Fishstrap is installed, the font is also placed in its `Modifications` folder so it wins over a font set there; that font is kept and put back when you switch this off.

**FPS limit per account.** Right-click an account → FPS limit. Roblox reads its frame cap from a settings file every client shares, so the wanted value is written just before that account starts; accounts without a limit get your own setting back.

**Cursor, shift-lock cursor and death sound.** Settings → Cursor and sounds replaces them with your own `.png` / `.ogg`, in every install (and in the `Modifications` folder of Bloxstrap/Fishstrap). The originals are kept beside them as `.velsbak`.

**Fast flags.** Settings → Fast flags edits the 18 flags on Roblox's local allowlist and writes them to `ClientSettings\ClientAppSettings.json` in each install. Flags outside the allowlist are ignored by Roblox and are not offered.

**Server history.** The History button lists servers your accounts joined (found through each account's own presence a few seconds after it joins) and can send accounts back in.

**Discord Rich Presence.** Off by default. Shows the launched game on your Discord profile with the game's thumbnail, through the Discord desktop app's local pipe.

**Anti-AFK.** Off by default. Roblox disconnects a client after 20 minutes without input, so every 18 minutes the tool brings each Roblox window forward in turn, clicks twice near the top of it, then puts your previous window and cursor back. It waits for a short pause if you are typing or moving the mouse, restores minimised windows only for the click, and never clicks if another window is covering the spot. The PC has to stay unlocked. Toggle it from the toolbar or Settings → Anti-AFK; the switch is stored in `antiafk.dat`.

**Updates.** Settings → Updates compares the running exe with the prebuilt one on GitHub by git blob hash. Updating downloads it, verifies the hash, swaps it in (the old exe is kept as `VelsMultiTool.exe.old` until the next start) and restarts. The same check runs at startup and offers the update in a dialog. "Do not show this again" turns that off, and the **Auto-update** switch (off by default) installs new builds without asking; both are stored in `update.dat`. A local build newer than the one on GitHub is never replaced.

**Cleanup.** Clears `RobloxCookies.dat` and can lock it, and scans browsers for leftover Roblox cookies. MAC spoofing lists adapters and restores the original address.

Admin rights are requested when a feature needs them, not at startup.

## Layout

Everything sits on one screen. The header holds Multi Instance, Launch Client (opens the Roblox app without joining a game), Kill All and Launch Selected. The left column has the launch target, private server, add-account and Roblox client cards; the right is the account list, which scrolls on its own instead of growing the window.

Accounts can be reordered by dragging the grip handle, and starred as **priority**. Priority accounts stay grouped at the top and launch first. Order and priority are saved in `accounts.dat` (older files are backed up to `accounts.dat.v3.bak` the first time they're loaded).

Sub-places (e.g. `10561483644`) show their parent game's name and icon, with the sub-place name as a badge.

Set `VELS_DEVTOOLS=1` before starting the exe to enable the WebView2 dev tools and context menu.

## Quick Install

Run this in PowerShell to download the prebuilt tool and launch it (no build tools needed):

```powershell
irm https://raw.githubusercontent.com/x4qo/vels-roblox-multi-tool/main/install.ps1 | iex
```

This fetches `VelsMultiTool.exe` and `handle64.exe` into `%LOCALAPPDATA%\VelsMultiTool` and starts the app. To build from source instead, see [Build](#build) below.

## Requirements

- Windows
- Google Chrome, required for the add-account login flow
- Roblox Player
- Administrator rights for MAC spoofing and singleton-handle cleanup
- MinGW-w64 with `g++` and `windres` on `PATH`
- `handle64.exe` next to `VelsMultiTool.exe` (optional fallback for singleton handle cleanup)

The build script suggests installing MinGW-w64 with:

```bat
winget install BrechtSanders.WinLibs.POSIX.UCRT
```

Restart your terminal after installing so `g++` and `windres` are available.

## Build

From the project root:

```bat
build.bat
```

If the build succeeds, it creates:

```text
VelsMultiTool.exe
```

The script compiles the app icon resource, then builds the executable from the C++ source, bundled Dear ImGui files, and Win32/DirectX dependencies.

## Run

Place these files in the same folder:

```text
VelsMultiTool.exe
handle64.exe
```

Then run `VelsMultiTool.exe`. The app will request administrator access when needed.

## Project Structure

```text
assets/              App icon (app.ico) and brand image (brand.png)
ui/index.html        The whole interface (HTML/CSS/JS), embedded into the exe
third_party/webview2 WebView2 SDK headers and WebView2Loader.dll
src/main.cpp         Win32 window, WebView2 host and UI message bridge
src/json.h           Small JSON reader/writer for the UI bridge
src/backend.cpp      Roblox, cookie, adapter, account, and launch logic
src/backend.h        Shared backend data structures and API
src/login.cpp        Chrome-based Roblox login helper
src/login.h          Login helper API
src/imgui/           Bundled Dear ImGui source and backends
build.bat            MinGW-w64 build script
handle64.exe         Sysinternals Handle helper used at runtime
```

## Runtime Data

The app generates local runtime files next to the executable:

```text
accounts.dat         DPAPI-encrypted account store
placeid.dat          Saved Roblox Place ID
places.dat           Named place presets
privateserver.dat    Active private server
privateservers.dat   Named private server presets
activebuild.dat      Which downloaded build to launch, if any
font.dat             Custom font on/off and its name
customfont.ttf       Copy of the chosen Roblox font
Builds/              Downloaded Roblox clients, one folder per version
chrome_login_data/   Temporary Chrome login profiles
webview2_data/       Runtime browser data, if created
```

These files are ignored by `.gitignore` and should not be committed.

## Account and Cookie Notes

Saved Roblox accounts are stored in `accounts.dat` using Windows DPAPI, so the data is encrypted for the current Windows user/machine. The app still handles `.ROBLOSECURITY` cookies, which are sensitive session credentials. Do not share `accounts.dat`, logs, screenshots, or copied cookies.

Use this tool only with accounts you own or have explicit permission to manage.

## Cleaning a Repository Before Publishing

Runtime data and build leftovers (`src\app_icon.res`, `chrome_login_data/`, `webview2_data/`, `accounts.dat`, the `.dat` presets, and `Builds/`) are already in `.gitignore` and should stay out of commits. `Builds/` in particular is hundreds of MB of downloaded Roblox clients. The prebuilt `VelsMultiTool.exe` is committed on purpose so the quick installer can fetch it.

Keep `handle64.exe` only if you are allowed to redistribute it. If not, remove it from the repo and tell users to download it separately from Microsoft Sysinternals.
