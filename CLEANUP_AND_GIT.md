# Assignment2 — Cleanup & Git Submission Guide

Follow these steps to prepare a clean, submittable copy of the project.

**Requirements:** Unreal Engine **5.7**, macOS (project was built on Mac).

---

## What to keep vs remove

| Keep (commit to Git) | Remove / ignore (do not submit) |
|----------------------|----------------------------------|
| `Assignment2.uproject` | `Intermediate/` (~GB, rebuilds automatically) |
| `Source/` | `Saved/` (editor caches, logs, local config) |
| `Content/` (maps, blueprints, Python) | `Binaries/` (recompile on open) |
| `Config/` | `DerivedDataCache/` |
| `SUBMISSION.md`, `CLEANUP_AND_GIT.md` | `Build/` |
| `Assignment2 (Mac).xcworkspace` (optional, Xcode) | `*.rar`, `*.zip` labwork archives |
| `.gitignore` | `.DS_Store` |

**Maps** live under `Content/Maps/`:

- `Lobby.umap` — character creation + Host/Join
- `DashCrash.umap` — gameplay arena
- `GameMap.umap` — legacy duplicate (not used at runtime)

---

## Step 1 — Clean the project folder

Run from the project root (`Assignment2/`):

```bash
cd "/Users/tarekalaaavnihijazi/Documents/Unreal Projects/Assignment2"
```

### 1a. Delete generated Unreal folders

```bash
rm -rf Intermediate Saved Binaries DerivedDataCache Build
```

These are recreated when you open or compile the project.

### 1b. Delete labwork archives (optional backups)

```bash
rm -f Labwork2_Content.rar Labwork3_Content.rar Labwork4_BaseFiles.rar Assignment2_Phase2Files.rar
```

### 1c. Remove macOS junk files

```bash
find . -name ".DS_Store" -delete
```

### 1d. Verify essential folders remain

```bash
ls -la Assignment2.uproject Source/ Config/ Content/Maps/
```

You should see `Lobby.umap`, `DashCrash.umap`, and `GameMap.umap` under `Content/Maps/`.

---

## Step 2 — Confirm the project still runs

1. Double-click **`Assignment2.uproject`** (or open from Epic Launcher → UE 5.7).
2. Click **Yes** when prompted to **rebuild** missing modules (`Assignment2Editor`).
3. Wait for compilation to finish (recreates `Binaries/` and `Intermediate/` locally — they stay out of Git).
4. Open map **`/Game/Maps/Lobby`**.
5. **Play** (PIE): test Host/Join and preview mesh.
6. Host → **DashCrash**: test timer HUD, dash, nameplates.

Optional asset wiring (if blueprints need refresh):

```bash
"/Users/Shared/Epic Games/UE_5.7/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" \
  "/path/to/Assignment2/Assignment2.uproject" \
  -ExecutePythonScript="/path/to/Assignment2/Content/Python/setup_submission_all.py" \
  -Quit -unattended -nosplash -nop4
```

---

## Step 3 — Initialize Git and commit

```bash
cd "/Users/tarekalaaavnihijazi/Documents/Unreal Projects/Assignment2"

# Initialize (skip if .git already exists)
git init

# Stage tracked files (.gitignore excludes generated folders)
git add .

# Review what will be committed
git status

# Commit
git commit -m "Assignment2 final submission"
```

Expected commit size: roughly **400–500 MB** (mostly `Content/` assets). That is normal for an Unreal project.

---

## Step 4 — Push to a remote (optional)

Create an empty repository on GitHub/GitLab, then:

```bash
git remote add origin <YOUR_REPO_URL>
git branch -M main
git push -u origin main
```

If the push fails due to file size, use [Git LFS](https://git-lfs.com/) for `*.uasset` / `*.umap`, or submit a **zip of the clean folder** instead (see Step 5).

---

## Step 5 — Zip submission (if Git is not required)

After Step 1 cleanup, create an archive **without** regenerated folders:

```bash
cd "/Users/tarekalaaavnihijazi/Documents/Unreal Projects/Assignment2/.."
zip -r Assignment2_submission.zip Assignment2 \
  -x "Assignment2/Intermediate/*" \
  -x "Assignment2/Saved/*" \
  -x "Assignment2/Binaries/*" \
  -x "Assignment2/DerivedDataCache/*" \
  -x "Assignment2/Build/*" \
  -x "Assignment2/.git/*" \
  -x "Assignment2/*.rar"
```

Upload `Assignment2_submission.zip` to your course portal.

---

## Step 6 — Instructor quick test checklist

| # | Test | Expected |
|---|------|----------|
| 1 | Open `Assignment2.uproject` in UE 5.7 | Compiles without errors |
| 2 | Play **Lobby** | `W_CharCreation` visible, preview upright |
| 3 | Enter nickname, **Host** | Loads **DashCrash** as listen server |
| 4 | Second client **Join** `127.0.0.1:7777` | Both players in match |
| 5 | Red dashes (Shift), Blue survives 30s | Timer HUD, win overlay, nameplates |

Full details: see **`SUBMISSION.md`**.

---

## Troubleshooting

| Problem | Fix |
|---------|-----|
| “Missing Assignment2 modules” on open | Allow editor to compile C++ (or build `Assignment2Editor` in Xcode) |
| Lobby preview wrong / underground | Run `Content/Python/restore_lobby_preview.py` (absolute path) |
| Huge Git repo | Ensure `.gitignore` exists; never `git add` `Intermediate/` or `Saved/` |
| Maps missing | Maps are in `Content/Maps/`, not a root `Maps/` folder |
