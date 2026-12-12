<p align="center">
  <img src="docs/logo.png" width="110" alt="Vicio City">
</p>

<h1 align="center">Vicio City</h1>

<p align="center">
  Trainer per la modalità storia di <b>GTA VI</b>, creato da zero in Brasile 🇧🇷
</p>

<p align="center">
  <a href="README.md">Português</a> ·
  <a href="README.en.md">English</a> ·
  <a href="README.es.md">Español</a> ·
  <a href="README.fr.md">Français</a> ·
  <a href="README.de.md">Deutsch</a> ·
  <b>Italiano</b>
</p>

---

> [!IMPORTANT]
> **Testato solo sul launcher VODKA** (v0.6.3) con GTA VI **Scarlett 1.0.2.1**.
> Con un'altra versione del gioco o un altro launcher molto probabilmente non si collegherà.
> Pensato **solo per la modalità storia (offline)**. Non usarlo online.

## Informazioni

Vicio City è un pannello di trucchi per la modalità storia. È composto da due parti:

- **VicioCity.exe**: il pannello, con stile scuro, categorie, tasti rapidi e stato del gioco in tempo reale.
- **trainervi_v2.dll**: la parte che gira dentro il gioco. Il pannello la inietta da solo appena il gioco si avvia.

Non servono programmi di terze parti: pannello, DLL e iniettore sono codice originale.
L'interfaccia del pannello è in portoghese.

<p align="center">
  <img src="docs/screenshot.png" width="720" alt="Pannello di Vicio City">
</p>

## Funzioni

### Giocatore

| Funzione | Tasto | Cosa fa |
|---|---|---|
| Invincibilità | `Insert` | Spari, cadute, esplosioni e incidenti non tolgono vita |
| Recupera tutto | `Home` | Riempie vita e resistenza, pulisce sangue e vestiti bagnati |
| Corsa veloce | `Num 1` | Cammina e corri al doppio della velocità |
| Super salto | `Num 2` | Se attivo, premi `Spazio` a piedi per saltare altissimo, senza danni da caduta |
| Resistenza infinita | `Num 3` | Corri e nuoti senza stancarti e non anneghi |
| Sempre in piedi | — | Non vieni atterrato da urti, spari o esplosioni |
| Invisibile | `Num /` | Il tuo personaggio sparisce dallo schermo |
| Lancia in alto | `Num 7` | Lancia te (o il veicolo) in aria |
| Vai al segnalino | `F6` | Teletrasporta al segnalino della mappa, con 20 s senza danni |
| Avanza di 8 metri | `Num *` | Breve teletrasporto in avanti, attraversa i muri |

### Armi

| Funzione | Tasto | Cosa fa |
|---|---|---|
| Munizioni infinite | `Num 8` | Nessun colpo consumato, niente ricarica |
| Riempi munizioni | `Num 9` | Munizioni al massimo per tutti i tipi di arma |

### Veicolo

| Funzione | Tasto | Cosa fa |
|---|---|---|
| Veicolo indistruttibile | `Num 4` | Niente ammaccature, gomme a terra o esplosioni |
| Ripara veicolo | `Num 5` | Rende il veicolo come nuovo all'istante |
| Motore potenziato | `Num 6` | Molta più potenza e accelerazione |
| Spinta | `Num +` | Spinge il veicolo in avanti a 250 km/h |
| Stop immediato | `Num -` | Ferma il veicolo all'istante |
| Raddrizza | `Num .` | Rimette il veicolo sulle ruote |
| Cintura di sicurezza | — | Mai sbalzato fuori dall'auto né dalla moto |
| Veicolo senza gravità | — | Il veicolo fluttua |

### Polizia

| Funzione | Tasto | Cosa fa |
|---|---|---|
| Aumenta ricercato | `Page Up` | Una stella in più |
| Diminuisci ricercato | `Page Down` | Una stella in meno |
| Mai ricercato | `Delete` | La polizia non ti insegue mai |

### Mondo

| Funzione | Tasto | Cosa fa |
|---|---|---|
| Rallentatore | `F8` | Tutto il gioco gira al 35% della velocità |
| Mattina / Pomeriggio / Tramonto / Notte | — | Cambia l'ora del giorno |
| Sole / Pioggia / Nebbia | — | Cambia il meteo |
| Meteo normale | — | Restituisce il controllo del meteo al gioco |

> I tasti `Num` sono sul tastierino numerico, con **Bloc Num attivo**.
> `F9` e `F10` non sono usati perché li occupa già l'overlay di VODKA.

## Come si usa

1. Avvia il gioco da **VODKA** ed entra nella modalità storia.
2. Apri **VicioCity.exe**. `trainervi_v2.dll` deve essere nella **stessa cartella**.
3. Quando il pannello mostra **Conectado** (collegato) con la tua vita, è tutto attivo.
4. Attiva le funzioni dal pannello o con i tasti rapidi, anche con il gioco a schermo intero.

Se apri il pannello prima del gioco, aspetta e si collega da solo quando il gioco parte.

## Compilazione

Requisiti:

- Windows 10 o 11 (64 bit)
- [Zig](https://ziglang.org/download/) 0.17 o più recente (compila la DLL in C)
- .NET Framework 4 (incluso in Windows; compila il pannello in C#)

```powershell
git clone https://github.com/JuniorSixx/viciocity.git
cd viciocity
.\build.ps1 -Zig C:\percorso\di\zig.exe
```

`VicioCity.exe` e `trainervi_v2.dll` finiscono nella cartella `bin`.

## Come funziona

- La DLL trova le funzioni interne del gioco (natives) leggendo la tabella `.pdata` del modulo del gioco e risolve **68 su 68** natives usate.
- Si aggancia all'aggiornamento degli script del gioco, così ogni funzione viene chiamata sul thread giusto, a ogni fotogramma.
- Il pannello comunica con la DLL tramite memoria condivisa (`Local\TrainerVI_shm`): attivazioni, comandi, vita e livello di ricercato.
- Ogni chiamata al gioco è protetta: se una funzione del gioco va in errore, viene disattivata invece di far crashare il gioco.
- Una versione più recente della DLL sostituisce quella vecchia a gioco aperto, senza riavviare.
- Log di diagnostica in `%TEMP%\trainervi.log`.

## Limitazioni

- Testato solo su **VODKA v0.6.3** con **GTA VI Scarlett 1.0.2.1**. Gli aggiornamenti del gioco possono rompere l'aggancio o le natives.
- Alcune funzioni del gioco bloccano questa versione e quindi **non sono** incluse: gravità ridotta e blocco dell'orologio.
- Usalo a tuo rischio. Salva la partita prima di provare cose nuove.

## Avviso legale

Progetto di fan, senza scopo di lucro e senza legami con Rockstar Games o Take-Two Interactive.
GTA e Grand Theft Auto sono marchi dei rispettivi proprietari. Qui non viene distribuito alcun file del gioco.

## Crediti

Creato da **[JuniorSixx](https://github.com/JuniorSixx)** 🇧🇷

Se ti piace, lascia una ⭐ al repository.
