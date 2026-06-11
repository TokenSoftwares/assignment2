# Assignment2 — Multiplayer Submission Guide

Unreal Engine **5.7** project implementing Phases 1–3: lobby Host/Join, teams + dash, timer HUD, victory overlay, nameplates, and round restart on the **DashCrash** arena.

---

## Quick Start

1. Open `Assignment2.uproject` in Unreal Editor 5.7.
2. **Build** if prompted (or compile `Assignment2Editor` from Xcode / Rider).
3. Run the one-shot asset setup (optional if assets are already wired):

```bash
"/Users/Shared/Epic Games/UE_5.7/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" \
  "/path/to/Assignment2/Assignment2.uproject" \
  -ExecutePythonScript="Content/Python/setup_submission_all.py" \
  -Quit -stdout -unattended -nosplash -nop4
```

4. Play from **Lobby** map, or use **PIE** with 2 players (see Testing below).

---

## Architecture Overview

| Class | Role |
|-------|------|
| `UNetGameInstance` | Nickname storage, `HostGame()` / `JoinGame()`, map paths |
| `ANetLobbyGameMode` | Lobby only — no teams, timer, or round logic |
| `ANetGameMode` | Teams, 30s timer, wins, Blue–Red swap, round restart |
| `ANetGameState` | Replicated timer, result, dash bounds |
| `ANetPlayerController` | Lobby UI, match HUD, input, nickname RPC |
| `ANetPlayerState` | Replicated `Team`, `Nickname` |
| `ANetBaseCharacter` | Movement, dash, overlap, team visuals, nameplate |
| `ANetAvatar` | Default gameplay pawn (mannequin + nameplate) |
| `ANetLobbyPreviewCharacter` | Lobby-only preview (`BP_StylizedCharacter`) |
| `ANetDashBoundsVolume` | Arena XY bounds for Red dash clamping |
| `UNetCharCreationWidget` | Host/Join C++ base for `W_CharCreation` |
| `UNetMatchHudWidget` | Timer + victory overlay (C++ fallback UI) |
| `UNetNameplateWidget` | Floating nickname + team label |

### Blueprint Assets

| Asset | Parent Class |
|-------|--------------|
| `BP_NetLobbyGameMode` | `ANetLobbyGameMode` |
| `BP_NetGameMode` | `ANetGameMode` |
| `BP_NetGameState` | `ANetGameState` |
| `BP_NetPlayerController` | `ANetPlayerController` |
| `BP_NetPlayerState` | `ANetPlayerState` |
| `BP_NetAvatar` | `ANetAvatar` |
| `BP_StylizedCharacter` | `ANetLobbyPreviewCharacter` |
| `W_CharCreation` | `UNetCharCreationWidget` |
| `W_MatchHud` | `UNetMatchHudWidget` |
| `W_Nameplate` | `UNetNameplateWidget` |

### Maps

| Map | Game Mode | Purpose |
|-----|-----------|---------|
| `/Game/Maps/Lobby` | `BP_NetLobbyGameMode` | Character creation + Host/Join |
| `/Game/Maps/DashCrash` | `BP_NetGameMode` | Gameplay arena (canonical match map) |
| `/Game/Maps/GameMap` | Legacy duplicate — not used at runtime |

`DefaultEngine.ini` sets Lobby as startup map and DashCrash as server default map.

---

## Phase 1 — Host / Join

**Flow**

1. Lobby loads with `W_CharCreation` (nickname + IP fields).
2. **Host** → `UNetGameInstance::HostGame` opens **DashCrash** as listen server (`?listen`).
3. **Join** → `ClientTravel` to `IP/Game/Maps/DashCrash`.
4. Nickname saved in `UNetGameInstance`, sent to server via `ANetPlayerController::ServerSetPlayerNickname`, replicated on `ANetPlayerState`.

**W_CharCreation widget bindings (Blueprint)**

- `btnHostGame` — Button (name must match; C++ binds in `NativeConstruct`)
- `btnJoinGame` — Button
- `NicknameText` — Editable Text Box (optional name)
- `IPAddressText` — Editable Text Box (default `127.0.0.1`)

C++ handles all button clicks. Do **not** add Blueprint `OnClicked` events on Host/Join or customization buttons.

### Lobby preview (`BP_StylizedCharacter`)

The Lobby map uses a **separate** preview actor — not `BP_NetAvatar` (gameplay pawn).

| Item | Value |
|------|--------|
| Blueprint | `/Game/Blueprints/BP_StylizedCharacter` |
| Parent C++ | `ANetLobbyPreviewCharacter` |
| Level actor label | `BP_CharAvatar` |
| Actor tag | `CharAvatar` |
| Mesh offset | `(0, 0, -CapsuleHalfHeight)` on capsule |
| Animation | `AnimBP_Mannequin` idle on leader mesh |
| Replication | `bReplicates = true` (appearance indices replicate) |

**Customization (C++ in `UNetCharCreationWidget`)**

- `GenderButton` → toggle male/female meshes
- `RandomizeButton` → random modular parts
- `Chest_L` / `Chest_R`, `Legs_L`, `Hand_L` / `Hand_R` → cycle part variants
- `FaceButton` → cycle face + blend to `FaceCamera`

**Restore script** (after compiling C++):

```bash
UnrealEditor "/path/to/Assignment2/Assignment2.uproject" \
  -ExecutePythonScript="/path/to/Assignment2/Content/Python/restore_lobby_preview.py" \
  -Quit -unattended -nosplash
```

Use the **full absolute path** to the Python script (relative paths resolve from the Engine folder).

Or run the full setup: `Content/Python/setup_submission_all.py`

**Manual Blueprint steps**

1. Create **Blueprint Class** → `NetLobbyPreviewCharacter` → save as `BP_StylizedCharacter`.
2. Open **Lobby** map → select `BP_CharAvatar` → change class to `BP_StylizedCharacter` (or delete `BP_NetAvatar` instance and place `BP_StylizedCharacter`).
3. Set actor tag `CharAvatar`, enable **Replicates**.
4. `BP_NetPlayerController` → **Char Creation Widget Class** = `W_CharCreation` (unchanged).
5. Do **not** change `BP_NetAvatar`, `W_MatchHud`, `W_Nameplate`, or DashCrash.

---

## Phase 2 — Teams & Dash

**Team rules (server-authoritative in `PostLogin`)**

- First connected player → **Blue** (exactly 1)
- All others → **Red** (max 4)
- Teams assigned once; swap only after Blue wins

**Dash (Red only)**

- Key: **Left Shift** (`IA_Dash` in `/Game/Input/Actions/`)
- Server RPC, 1000-unit max distance, 0.25s ease-out
- Clamped to `NetDashBoundsVolume` bounds (replicated via `ANetGameState`)
- Blue cannot dash

**Win conditions**

- **Blue wins** — survives 30 seconds → team swap (first Blue ↔ first Red) → round restart
- **Red wins** — Red pawn overlaps Blue → no swap → round restart

**Round restart**

- Teleports pawns to `PlayerStart`, resets dash state
- Does **not** call `RestartPlayer()` (prevents disappearing pawns)

---

## Phase 3 — UI & Round Flow

| Feature | Implementation |
|---------|----------------|
| 30s countdown HUD | `W_MatchHud` bound to `ANetGameState::RoundTimeRemaining` |
| Warning color ≤5s | Orange in `UNetMatchHudWidget::UpdateTimerDisplay` |
| Victory overlay | "Red Wins!" / "Blue Wins!" for 2.5s (`RoundRestartDelay`) |
| Nameplates | `W_Nameplate` on `WidgetComponent` above each pawn |
| Dash bounds | `DashBounds` actor (`NetDashBoundsVolume`) in DashCrash |

Widgets build a default UI in C++ if the Blueprint designer is empty — the project works even without manual UMG layout.

---

## Blueprint Setup Checklist

Run `Content/Python/setup_submission_all.py` or verify manually:

### BP_NetLobbyGameMode
- Parent: `ANetLobbyGameMode`
- Assigned on **Lobby** World Settings → Game Mode Override

### BP_NetGameMode
- Parent: `ANetGameMode`
- Default Pawn: `BP_NetAvatar`
- Player Controller: `BP_NetPlayerController`
- Player State: `BP_NetPlayerState`
- Game State: `BP_NetGameState`
- Assigned on **DashCrash** World Settings

### BP_NetPlayerController
- `Char Creation Widget Class` → `W_CharCreation`
- `Match Hud Widget Class` → `W_MatchHud`
- Default Mapping Contexts → `/Game/Input/IMC_Default`

### BP_NetAvatar
- Parent: `ANetAvatar`
- `Nameplate Widget Class` → `W_Nameplate`
- Mesh: SK_Mannequin, AnimBP_Mannequin

### DashCrash Map
- `DashBounds` (`NetDashBoundsVolume`) scaled to cover the play floor (~18×12 default from setup script)
- At least 2 `PlayerStart` actors for host + client spawns

### W_CharCreation
- Reparented to `UNetCharCreationWidget`
- Buttons named `btnHostGame`, `btnJoinGame`

---

## C++ Source Layout

```
Source/Assignment2/Multiplayer/
  NetGameInstance.*       — Host/Join, nickname, map paths
  NetLobbyGameMode.*      — Lobby-only game mode
  NetGameMode.*           — Match logic
  NetGameState.*          — Replicated match state
  NetPlayerController.*   — UI + input + nickname RPC
  NetPlayerState.*        — Team + nickname replication
  NetBaseCharacter.*      — Movement, dash, overlap
  NetAvatar.*             — Default pawn
  NetDashBoundsVolume.*   — Arena bounds
  NetCharCreationWidget.* — Lobby widget
  NetMatchHudWidget.*     — Timer + results HUD
  NetNameplateWidget.*    — Nameplate widget
  NetTypes.*              — EPlayerTeam, EGameResult enums
```

---

## Testing Instructions

### Option A — Standalone (2 windows)

1. **Window 1 (Host):** Play Standalone from Lobby → enter nickname → **Host**.
2. **Window 2 (Client):** Play Standalone from Lobby → enter nickname → IP `127.0.0.1` → **Join**.
3. Keep **both windows open** until the round ends (closing a client pauses the match).

### Option B — PIE (recommended)

1. **Edit → Editor Preferences → Play → Multiplayer Options**
   - Number of Players: **2**
   - Net Mode: **Play As Listen Server**
   - **Run Under One Process: OFF** (separate windows)
2. Play from Lobby.
3. Window 1: Host. Window 2: Join with `127.0.0.1:7777` if needed.

### Verification Checklist

| Test | Expected |
|------|----------|
| Lobby UI | `W_CharCreation` visible with nickname + IP |
| Travel | Both players spawn on DashCrash with pawns possessed |
| Teams | Player 1 = Blue mesh, Player 2 = Red mesh |
| Timer | Counts 30→0 on **both** clients; turns orange at ≤5s |
| Red dash | Left Shift dashes forward; stops at arena edge |
| Blue dash | Left Shift does nothing |
| Red win | Red touches Blue → "Red Wins!" overlay 2.5s → round restarts |
| Blue win | Timer hits 0 → "Blue Wins!" → Blue↔Red swap → round restarts |
| Nameplates | Nickname + team above each player, team-colored |
| Round restart | Positions reset, timer resets, dash re-enabled |

### Debug Logging

Filter Output Log by `LogAssignment2` for team assignment, round start, swap, and dash bounds.

---

## Replication Summary

| Variable | Owner | Replicated Via |
|----------|-------|----------------|
| Nickname | Server | `ANetPlayerState::Nickname` |
| Team | Server | `ANetPlayerState::Team` |
| Round timer | Server | `ANetGameState::RoundTimeRemaining` |
| Game result | Server | `ANetGameState::GameResult` |
| Dash bounds | Server | `ANetGameState` dash bound properties |
| Movement / dash | Server | `ANetBaseCharacter` RPCs + `SetReplicateMovement` |

All gameplay decisions (teams, dash, timer, wins, swap) are **server-authoritative**.

---

## Python Setup Scripts

| Script | Purpose |
|--------|---------|
| `setup_submission_all.py` | Master script — runs everything below |
| `setup_phase1_assets.py` | Create BP_Net* blueprints, wire IMC + avatar |
| `reparent_char_creation_widget.py` | Reparent W_CharCreation to C++ base |
| `fix_widget_host_join_bindings.py` | Remove BP button bindings (safe skip on UE 5.7) |
| `setup_phase2_assets.py` | IA_Dash, dash montage, map gamemodes |
| `setup_phase2_character.py` | Mannequin mesh on BP_NetAvatar |
| `setup_phase2_nameplate.py` | Nameplate widget setup |
| `setup_phase3_assets.py` | Create W_MatchHud, W_Nameplate, W_GameResults |
| `assign_phase3_widgets.py` | Wire widget classes to BP_PC / BP_Avatar |
| `setup_phase3_dashcrash.py` | DashCrash gamemode + DashBounds volume |
| `fix_lobby_gamemode_defaults.py` | Lobby + DashCrash gamemode defaults |

---

## Submission Package Contents

Include in your zip:

- `Source/` — all C++ multiplayer code
- `Content/Maps/` — Lobby.umap, DashCrash.umap, GameMap.umap
- `Content/Blueprints/` — BP_Net*, UMG widgets
- `Content/Input/` — IMC_Default, IA_Move, IA_Dash, etc.
- `Content/Python/` — setup scripts
- `Config/DefaultEngine.ini`
- `Assignment2.uproject`
- This `SUBMISSION.md`

Build artifacts (`Binaries/`, `Intermediate/`, `DerivedDataCache/`) are optional for source submission.

---

## Known Notes

- **Gameplay map is DashCrash**, not GameMap. `UNetGameInstance::GameMapPath` points to `/Game/Maps/DashCrash`.
- If the timer HUD is missing, confirm `BP_NetPlayerController` has `Match Hud Widget Class = W_MatchHud` (C++ also loads it by default path).
- Resize `DashBounds` in DashCrash if dash clamping does not match your floor geometry.
- UE 5.7 removed `ubergraph_pages` from WidgetBlueprint Python API; Host/Join still works via C++ `BindLobbyButtons`.
