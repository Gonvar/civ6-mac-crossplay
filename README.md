# civ6-mac-crossplay

An out-of-process **Epic Online Services (EOS) ↔ Local Network** bridge that lets **macOS Steam** players of *Sid Meier's Civilization VI* join **Unified PC Play** multiplayer lobbies hosted by friends on **Epic Games Store / Windows** — without modifying `Civ6.app`, without running Windows Civ VI under Wine/CrossOver, and without asking your friend to install anything.

## Why this exists

Aspyr's macOS build of Civilization VI (Steam) matches the Windows network version (`1.0.12.54 (951533)`) and even ships Epic's `libEOSSDK-Mac-Shipping.dylib` (v1.10.1, `x86_64`) inside `Civ6.app/Contents/MacOS/`. However, Aspyr compiled out the EOS lobby/session classes (`FNetLobbyEOS`, `FNetSessionEOS`, `FNetEOSTransportThread`) and stubbed `IsCrossPlayLobbyServiceAvailable()` to `return 0`, so Unified PC Play cannot be enabled via Lua or config edits alone.

This tool bridges the gap out-of-process:

```
Mac Steam Civ VI (unmodified, native arm64)
   │  FLANLobby UDP discovery (:62900) + Firaxis ENet 1.2 (:62056 on 127.0.0.2)
   ▼
civ6-eos-bridge (tiny x86_64 helper using Civ6.app's bundled libEOSSDK-Mac-Shipping.dylib)
   │  EOS Connect (Steam EncryptedAppTicket) + EOS Lobby + EOS P2P ("DATA")
   ▼
Epic Games Store / Windows Unified PC Play host
```

Your Civ VI game itself stays **100% unmodified and native Apple Silicon (`arm64`)**; only the tiny bridge binary runs under Rosetta (`x86_64`) to load the `x86_64`-only `libEOSSDK-Mac-Shipping.dylib` already installed with your game.

## Requirements

- macOS with Apple Silicon + Rosetta 2 (or Intel Mac) and Xcode Command Line Tools (`clang`, `make`)
- Legitimate copy of *Sid Meier's Civilization VI* on **Mac Steam** (`1.0.12.54 (951533)`)
- Steam running and logged in
- A friend hosting a **Unified PC Play** lobby on Windows (Epic or Steam) who gives you their **Join Code**

## Quick Start

1. **Clone and build:**
   ```sh
   git clone https://github.com/Gonvar/civ6-mac-crossplay.git
   cd civ6-mac-crossplay
   make
   ```

2. **Add local loopback aliases (once per reboot):**
   ```sh
   ./setup-loopback.sh
   ```
   *(Adds `127.0.0.2`–`127.0.0.5` on `lo0` so the bridge and Civ VI can both use UDP port `62056` without colliding.)*

3. **Connect to your friend's Unified PC Play lobby:**
   ```sh
   ./civ6-eos-bridge join <JOIN_CODE>
   ```
   *(You can also run `./civ6-eos-bridge list` to browse live Unified PC Play lobbies.)*

4. **Join from Civ VI on Mac:**
   - Launch Civ VI normally through Steam.
   - Go to **Multiplayer → Local Network**.
   - Your friend's game will appear in the list — click **Join**!
   - Press `Ctrl+C` in the terminal when you're done to leave the EOS lobby cleanly.

### Options

- `-v`, `--verbose` — log every FireWire message and connect payload hex dump.
- `--civ6-dir <PATH>` (or `CIV6_MACOS_DIR` env var) — override the default `~/Library/Application Support/Steam/steamapps/common/Sid Meier's Civilization VI/Civ6.app/Contents/MacOS` path if your Steam library is on an external drive.

## Technical Notes

A few quirky details uncovered while reverse-engineering Civ VI's FireWire / EOS / LAN layers:

- **Steam session release:** Steam watches the PID of any process that calls `SteamAPI_Init()` for AppID `289070` and blocks launching Civ VI until that PID exits. The bridge forks a short-lived helper child just to fetch the Steam `EncryptedAppTicket`, then exits the child immediately so Steam stays free.
- **EOS CoreFoundation runloop:** `libEOSSDK-Mac-Shipping.dylib` uses `NSURLSession` internally; ticking `EOS_Platform_Tick` requires pumping `CFRunLoopRunInMode`.
- **Firaxis CRC32 `roomID`:** `FNetLobbyEOS` hashes the EOS `LobbyId` string with standard IEEE polynomial `0xEDB88320` starting from `0xFFFFFFFF`, **without** the final bitwise `~crc` inversion.
- **EOS uppercase vs. LAN PascalCase KV keys:** EOS uppercases all lobby attribute keys (`INITIALIZED`, `GAMEVERSION`, `RULESET`, ...), whereas Mac's `FLANLobby` / `Lobby.lua` reads them case-sensitively in PascalCase (`Initialized`, `GameVersion`, `RuleSet`, ...). Missing `Initialized` causes `Lobby.lua` to silently filter the server out.
- **Firaxis-patched ENet 1.2.5:** Firaxis modified `ENetProtocolConnect` (44 bytes) and `ENetProtocolVerifyConnect` (40 bytes) to append a network-order `uint16_t dataLength` field carrying `connectPacket` bytes on `CONNECT` (echoed with 0 trailing bytes on `VERIFY_CONNECT`).
- **UDP port `62056` coexistence:** Mac Civ VI's `enet_socket_create` binds `0.0.0.0:62056` *without* `SO_REUSEADDR`, and `FLANLobby` hardcodes destination port `62056`. The bridge uses `libproc` (`PROC_PIDLISTFDS` / `PROC_PIDFDSOCKETINFO`) to detect when `Civ6_Exe_Child` binds UDP `62056`, then immediately binds `127.0.0.2:62056` with `SO_REUSEADDR` set *before* `bind()`, rewriting loopback alias source IPs back to `127.0.0.1` on receive so replies route back to Civ VI's wildcard socket.
- **FireWire system message translation:**
  - `NetIntroduction (0x4B6)` ↔ `NetIntroductionEOS (0x4C0)`
  - `NetPeerInfo (0x4B1)` ↔ `NetPeerInfoEOS (0x4BF)` (allocating per-peer loopback slots `127.0.0.2`–`127.0.0.5`)
  - EOS P2P framing: `'S','P'`/`'S','p'` keepalives, `'F'` + `"NNOCeriF"` / `"YLPReriF"` / `"SUFReriF"` / `0x46697265B9133AB7` (disconnect), then `'F'` + raw FireWire `FNetMessage` payloads.

## Current Limitations

- **Join mode only** (your friend on Windows/Epic hosts the Unified PC Play lobby and gives you the Join Code). Hosting from Mac is not implemented yet.
- Multi-peer (>2 players) routing is implemented via `127.0.0.2`–`127.0.0.5` slots, though primary live testing so far is 2-player lobbies.
- Both sides must be on the same game version (`1.0.12.54 (951533)`) and compatible DLC/mods.

## License

- Bridge code: MIT (see [LICENSE](LICENSE)).
- Bundled patched ENet 1.2.5 (`third_party/enet-1.2.5/`): MIT (see [third_party/enet-1.2.5/LICENSE](third_party/enet-1.2.5/LICENSE)).
- This is an unofficial interoperability project for legitimate owners of *Civilization VI* and is not affiliated with Firaxis Games, 2K, Aspyr, or Epic Games.
