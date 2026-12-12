<p align="center">
  <img src="docs/logo.png" width="110" alt="Vicio City">
</p>

<h1 align="center">Vicio City</h1>

<p align="center">
  Trainer für den Story-Modus von <b>GTA VI</b>, von Grund auf in Brasilien entwickelt 🇧🇷
</p>

<p align="center">
  <a href="README.md">Português</a> ·
  <a href="README.en.md">English</a> ·
  <a href="README.es.md">Español</a> ·
  <a href="README.fr.md">Français</a> ·
  <b>Deutsch</b> ·
  <a href="README.it.md">Italiano</a>
</p>

---

> [!IMPORTANT]
> **Nur mit dem VODKA-Launcher getestet** (v0.6.3) mit GTA VI **Scarlett 1.0.2.1**.
> Mit einer anderen Spielversion oder einem anderen Launcher verbindet er sich höchstwahrscheinlich nicht.
> **Nur für den Story-Modus (offline)** gedacht. Nicht online verwenden.

## Über das Projekt

Vicio City ist ein Cheat-Panel für den Story-Modus. Es besteht aus zwei Teilen:

- **VicioCity.exe**: das Panel, im dunklen Design, mit Kategorien, Tastenkürzeln und Live-Spielstatus.
- **trainervi_v2.dll**: der Teil, der im Spiel läuft. Das Panel injiziert sie automatisch, sobald das Spiel startet.

Es werden keine Tools von Dritten benötigt: Panel, DLL und Injektor sind eigener Code.
Die Oberfläche des Panels ist auf Portugiesisch.

<p align="center">
  <img src="docs/screenshot.png" width="720" alt="Vicio City Panel">
</p>

## Funktionen

### Spieler

| Funktion | Taste | Wirkung |
|---|---|---|
| Unverwundbarkeit | `Insert` | Schüsse, Stürze, Explosionen und Unfälle verursachen keinen Schaden |
| Alles auffüllen | `Home` | Füllt Gesundheit und Ausdauer auf, entfernt Blut und nasse Kleidung |
| Schneller rennen | `Num 1` | Gehen und Rennen mit doppelter Geschwindigkeit |
| Supersprung | `Num 2` | Wenn aktiv, zu Fuß `Leertaste` drücken, um sehr hoch zu springen, ohne Fallschaden |
| Unendliche Ausdauer | `Num 3` | Rennen und Schwimmen ohne Ermüdung, kein Ertrinken |
| Nicht umfallen | — | Wird von Unfällen, Schüssen oder Explosionen nicht umgeworfen |
| Unsichtbar | `Num /` | Deine Figur verschwindet vom Bildschirm |
| Nach oben schleudern | `Num 7` | Schleudert dich (oder das Fahrzeug) in die Luft |
| Zur Markierung | `F6` | Teleportiert zur Kartenmarkierung, 20 s ohne Schaden |
| 8 Meter vorwärts | `Num *` | Kurzer Teleport nach vorne, geht durch Wände |

### Waffen

| Funktion | Taste | Wirkung |
|---|---|---|
| Unendliche Munition | `Num 8` | Kein Munitionsverbrauch, kein Nachladen |
| Munition auffüllen | `Num 9` | Maximale Munition für alle Waffentypen |

### Fahrzeug

| Funktion | Taste | Wirkung |
|---|---|---|
| Unzerstörbares Fahrzeug | `Num 4` | Keine Dellen, keine platten Reifen, keine Explosion |
| Fahrzeug reparieren | `Num 5` | Macht das Fahrzeug sofort wie neu |
| Turbo-Motor | `Num 6` | Deutlich mehr Leistung und Beschleunigung |
| Schub | `Num +` | Schiebt das Fahrzeug mit 250 km/h nach vorne |
| Sofort anhalten | `Num -` | Stoppt das Fahrzeug sofort |
| Aufrichten | `Num .` | Stellt das Fahrzeug wieder auf die Räder |
| Sicherheitsgurt | — | Nie aus dem Auto geschleudert, nie vom Motorrad gefallen |
| Schwereloses Fahrzeug | — | Das Fahrzeug schwebt |

### Polizei

| Funktion | Taste | Wirkung |
|---|---|---|
| Fahndung erhöhen | `Page Up` | Ein Stern mehr |
| Fahndung senken | `Page Down` | Ein Stern weniger |
| Nie gesucht | `Delete` | Die Polizei verfolgt dich nie |

### Welt

| Funktion | Taste | Wirkung |
|---|---|---|
| Zeitlupe | `F8` | Das ganze Spiel läuft mit 35 % Geschwindigkeit |
| Morgen / Nachmittag / Sonnenuntergang / Nacht | — | Ändert die Tageszeit |
| Sonne / Regen / Nebel | — | Ändert das Wetter |
| Normales Wetter | — | Gibt die Wettersteuerung ans Spiel zurück |

> `Num`-Tasten befinden sich auf dem Ziffernblock, mit **aktiviertem Num Lock**.
> `F9` und `F10` werden nicht verwendet, da das VODKA-Overlay sie belegt.

## Verwendung

1. Starte das Spiel über **VODKA** und lade den Story-Modus.
2. Öffne **VicioCity.exe**. `trainervi_v2.dll` muss im **selben Ordner** liegen.
3. Sobald das Panel **Conectado** (verbunden) mit deiner Gesundheit anzeigt, ist alles aktiv.
4. Schalte Funktionen im Panel oder per Tastenkürzel, auch im Vollbild.

Wird das Panel vor dem Spiel geöffnet, wartet es und verbindet sich automatisch, sobald das Spiel startet.

## Kompilieren

Voraussetzungen:

- Windows 10 oder 11 (64 Bit)
- [Zig](https://ziglang.org/download/) 0.17 oder neuer (kompiliert die C-DLL)
- .NET Framework 4 (in Windows enthalten; kompiliert das C#-Panel)

```powershell
git clone https://github.com/JuniorSixx/viciocity.git
cd viciocity
.\build.ps1 -Zig C:\pfad\zu\zig.exe
```

`VicioCity.exe` und `trainervi_v2.dll` landen im Ordner `bin`.

## Funktionsweise

- Die DLL findet die internen Spielfunktionen (Natives) über die `.pdata`-Tabelle des Spielmoduls und löst **68 von 68** verwendeten Natives auf.
- Sie hängt sich in das Skript-Update des Spiels ein, sodass jede Funktion im richtigen Thread und in jedem Frame aufgerufen wird.
- Das Panel kommuniziert mit der DLL über Shared Memory (`Local\TrainerVI_shm`): Schalter, Befehle, Gesundheit und Fahndungslevel.
- Jeder Aufruf ins Spiel ist abgesichert: Stürzt eine Spielfunktion ab, wird sie deaktiviert, statt das Spiel abstürzen zu lassen.
- Eine neuere DLL-Version ersetzt die alte bei laufendem Spiel, ohne Neustart.
- Diagnoseprotokoll unter `%TEMP%\trainervi.log`.

## Einschränkungen

- Nur mit **VODKA v0.6.3** und **GTA VI Scarlett 1.0.2.1** getestet. Spiel-Updates können den Hook oder die Natives unbrauchbar machen.
- Einige Spielfunktionen frieren diese Version ein und sind daher **nicht** enthalten: niedrige Schwerkraft und Uhr anhalten.
- Nutzung auf eigene Gefahr. Speichere, bevor du Neues ausprobierst.

## Haftungsausschluss

Nicht-kommerzielles Fanprojekt ohne Verbindung zu Rockstar Games oder Take-Two Interactive.
GTA und Grand Theft Auto sind Marken ihrer jeweiligen Inhaber. Hier werden keine Spieldateien verbreitet.

## Credits

Erstellt von **[JuniorSixx](https://github.com/JuniorSixx)** 🇧🇷

Wenn es dir gefällt, lass einen ⭐ im Repository da.
