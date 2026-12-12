<p align="center">
  <img src="docs/logo.png" width="110" alt="Vicio City">
</p>

<h1 align="center">Vicio City</h1>

<p align="center">
  Story mode trainer for <b>GTA VI</b>, built from scratch in Brazil 🇧🇷
</p>

<p align="center">
  <a href="README.md">Português</a> ·
  <b>English</b> ·
  <a href="README.es.md">Español</a> ·
  <a href="README.fr.md">Français</a> ·
  <a href="README.de.md">Deutsch</a> ·
  <a href="README.it.md">Italiano</a>
</p>

---

> [!IMPORTANT]
> **Tested only on the VODKA launcher** (v0.6.3) with GTA VI **Scarlett 1.0.2.1**.
> On any other game version or launcher it will most likely not connect.
> Made **for story mode (offline) only**. Do not use it online.

## About

Vicio City is a cheat panel for story mode. It has two parts:

- **VicioCity.exe**: the panel, with a dark look, categories, hotkeys and live game status.
- **trainervi_v2.dll**: the part that runs inside the game. The panel injects it automatically as soon as the game starts.

No third-party tools are needed: the panel, the DLL and the injector are all original code.
The panel's interface is in Portuguese.

<p align="center">
  <img src="docs/screenshot.png" width="720" alt="Vicio City panel">
</p>

## Features

### Player

| Feature | Hotkey | What it does |
|---|---|---|
| Invincibility | `Insert` | Gunshots, falls, explosions and crashes deal no damage |
| Restore all | `Home` | Refills health and stamina, cleans blood and wet clothes |
| Run faster | `Num 1` | Walk and run at twice the speed |
| Super jump | `Num 2` | While on, press `Space` on foot to jump very high, with no fall damage |
| Infinite stamina | `Num 3` | Run and swim without getting tired, never drown |
| Stay on your feet | — | Not knocked down by crashes, gunshots or explosions |
| Invisible | `Num /` | Your character disappears from the screen |
| Launch up | `Num 7` | Throws you (or your vehicle) into the air |
| Teleport to waypoint | `F6` | Teleports to the map marker, with 20 s of no damage |
| Move forward 8 m | `Num *` | Short forward teleport, goes through walls |

### Weapons

| Feature | Hotkey | What it does |
|---|---|---|
| Infinite ammo | `Num 8` | No ammo used, no reloading |
| Refill ammo | `Num 9` | Max ammo for every weapon type |

### Vehicle

| Feature | Hotkey | What it does |
|---|---|---|
| Indestructible vehicle | `Num 4` | No dents, no flat tyres, no explosions |
| Repair vehicle | `Num 5` | Makes the vehicle brand new instantly |
| Engine boost | `Num 6` | Much more power and acceleration |
| Launch forward | `Num +` | Pushes the vehicle forward at 250 km/h |
| Instant stop | `Num -` | Stops the vehicle instantly |
| Flip upright | `Num .` | Puts the vehicle back on its wheels |
| Seatbelt | — | Never thrown out of a car or off a bike |
| Zero-gravity vehicle | — | The vehicle floats |

### Police

| Feature | Hotkey | What it does |
|---|---|---|
| Raise wanted level | `Page Up` | One more star |
| Lower wanted level | `Page Down` | One star less |
| Never wanted | `Delete` | The police never come after you |

### World

| Feature | Hotkey | What it does |
|---|---|---|
| Slow motion | `F8` | The whole game runs at 35% speed |
| Morning / Afternoon / Sunset / Night | — | Changes the time of day |
| Sun / Rain / Fog | — | Changes the weather |
| Normal weather | — | Hands the weather back to the game |

> `Num` hotkeys are on the numeric keypad, with **Num Lock on**.
> `F9` and `F10` are not used because the VODKA overlay already takes them.

## How to use

1. Start the game through **VODKA** and load story mode.
2. Open **VicioCity.exe**. `trainervi_v2.dll` must be in the **same folder**.
3. When the panel shows **Conectado** (connected) with your health, everything is active.
4. Toggle features from the panel or with the hotkeys, even with the game in full screen.

If you open the panel before the game, it waits and connects automatically when the game starts.

## Building

Requirements:

- Windows 10 or 11 (64-bit)
- [Zig](https://ziglang.org/download/) 0.17 or newer (builds the C DLL)
- .NET Framework 4 (ships with Windows; builds the C# panel)

```powershell
git clone https://github.com/JuniorSixx/viciocity.git
cd viciocity
.\build.ps1 -Zig C:\path\to\zig.exe
```

`VicioCity.exe` and `trainervi_v2.dll` end up in the `bin` folder.

## How it works

- The DLL finds the game's internal functions (natives) by reading the `.pdata` table of the game module and resolves **68 of 68** natives used.
- It hooks the game's script update, so every function is called on the right thread, every frame.
- The panel talks to the DLL through shared memory (`Local\TrainerVI_shm`): toggles, commands, health and wanted level.
- Every call into the game is guarded: if a game function faults, it gets disabled instead of crashing the game.
- A newer DLL version replaces the old one while the game is running, no restart needed.
- Diagnostic log at `%TEMP%\trainervi.log`.

## Limitations

- Tested only on **VODKA v0.6.3** with **GTA VI Scarlett 1.0.2.1**. Game updates may break the hook or the natives.
- Some game functions freeze this version, so they are **not** in the trainer: low gravity and freeze time.
- Use at your own risk. Save your game before trying new things.

## Disclaimer

Non-profit fan project, not affiliated with Rockstar Games or Take-Two Interactive.
GTA and Grand Theft Auto are trademarks of their respective owners. No game files are distributed here.

## Credits

Made by **[JuniorSixx](https://github.com/JuniorSixx)** 🇧🇷

If you like it, leave a ⭐ on the repository.
