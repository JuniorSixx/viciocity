<p align="center">
  <img src="docs/logo.png" width="110" alt="Vicio City">
</p>

<h1 align="center">Vicio City</h1>

<p align="center">
  Trainer para el modo historia de <b>GTA VI</b>, hecho desde cero en Brasil 🇧🇷
</p>

<p align="center">
  <a href="README.md">Português</a> ·
  <a href="README.en.md">English</a> ·
  <b>Español</b> ·
  <a href="README.fr.md">Français</a> ·
  <a href="README.de.md">Deutsch</a> ·
  <a href="README.it.md">Italiano</a>
</p>

---

> [!IMPORTANT]
> **Probado solo en el launcher VODKA** (v0.6.3) con GTA VI **Scarlett 1.0.2.1**.
> En cualquier otra versión del juego u otro launcher lo más probable es que no se conecte.
> Hecho **solo para el modo historia (sin conexión)**. No lo uses en línea.

## Acerca de

Vicio City es un panel de trucos para el modo historia. Tiene dos partes:

- **VicioCity.exe**: el panel, con estilo oscuro, categorías, atajos de teclado y estado del juego en tiempo real.
- **trainervi_v2.dll**: la parte que se ejecuta dentro del juego. El panel la inyecta solo en cuanto el juego se abre.

No necesita ningún programa de terceros: el panel, la DLL y el inyector son código propio.
La interfaz del panel está en portugués.

<p align="center">
  <img src="docs/screenshot.png" width="720" alt="Panel de Vicio City">
</p>

## Funciones

### Jugador

| Función | Atajo | Qué hace |
|---|---|---|
| Invencibilidad | `Insert` | Disparos, caídas, explosiones y choques no quitan vida |
| Recuperar todo | `Home` | Llena vida y aguante, limpia sangre y ropa mojada |
| Correr más rápido | `Num 1` | Camina y corre al doble de velocidad |
| Súper salto | `Num 2` | Activado, pulsa `Espacio` a pie para saltar muy alto, sin daño al caer |
| Aguante infinito | `Num 3` | Corre y nada sin cansarte y no te ahogas |
| No caer al suelo | — | No te derriban choques, disparos ni explosiones |
| Invisible | `Num /` | Tu personaje desaparece de la pantalla |
| Lanzar hacia arriba | `Num 7` | Te lanza a ti (o al vehículo) por los aires |
| Ir al punto del mapa | `F6` | Teletransporta al marcador del mapa, con 20 s sin recibir daño |
| Avanzar 8 metros | `Num *` | Teletransporte corto hacia adelante, atraviesa paredes |

### Armas

| Función | Atajo | Qué hace |
|---|---|---|
| Munición infinita | `Num 8` | No gasta balas ni hace falta recargar |
| Llenar munición | `Num 9` | Munición máxima para todos los tipos de arma |

### Vehículo

| Función | Atajo | Qué hace |
|---|---|---|
| Vehículo indestructible | `Num 4` | No se abolla, no se pinchan las ruedas y no explota |
| Reparar vehículo | `Num 5` | Deja el vehículo como nuevo al instante |
| Motor potenciado | `Num 6` | Mucha más fuerza y aceleración |
| Arrancada | `Num +` | Empujón hacia adelante a 250 km/h |
| Frenar en seco | `Num -` | Detiene el vehículo al instante |
| Enderezar | `Num .` | Pone el vehículo de nuevo sobre sus ruedas |
| Cinturón de seguridad | — | No sales despedido del coche ni te caes de la moto |
| Vehículo sin gravedad | — | El vehículo flota |

### Policía

| Función | Atajo | Qué hace |
|---|---|---|
| Subir búsqueda | `Page Up` | Una estrella más |
| Bajar búsqueda | `Page Down` | Una estrella menos |
| Nunca buscado | `Delete` | La policía nunca va a por ti |

### Mundo

| Función | Atajo | Qué hace |
|---|---|---|
| Cámara lenta | `F8` | Todo el juego va al 35% de velocidad |
| Mañana / Tarde / Atardecer / Noche | — | Cambia la hora del día |
| Sol / Lluvia / Niebla | — | Cambia el clima |
| Clima normal | — | Devuelve el control del clima al juego |

> Los atajos `Num` son del teclado numérico, con **Bloq Num activado**.
> `F9` y `F10` no se usan porque ya los ocupa el overlay de VODKA.

## Cómo usar

1. Abre el juego desde **VODKA** y entra en el modo historia.
2. Abre **VicioCity.exe**. `trainervi_v2.dll` debe estar en la **misma carpeta**.
3. Cuando el panel muestre **Conectado** con tu vida, todo está activo.
4. Activa las funciones desde el panel o con los atajos, incluso con el juego en pantalla completa.

Si abres el panel antes que el juego, espera y se conecta solo cuando el juego arranca.

## Cómo compilar

Requisitos:

- Windows 10 u 11 (64 bits)
- [Zig](https://ziglang.org/download/) 0.17 o más reciente (compila la DLL en C)
- .NET Framework 4 (viene con Windows; compila el panel en C#)

```powershell
git clone https://github.com/JuniorSixx/viciocity.git
cd viciocity
.\build.ps1 -Zig C:\ruta\a\zig.exe
```

`VicioCity.exe` y `trainervi_v2.dll` quedan en la carpeta `bin`.

## Cómo funciona

- La DLL encuentra las funciones internas del juego (natives) leyendo la tabla `.pdata` del módulo del juego y resuelve **68 de 68** natives usadas.
- Engancha la actualización de scripts del juego, así cada función se llama en el hilo correcto, en cada fotograma.
- El panel se comunica con la DLL por memoria compartida (`Local\TrainerVI_shm`): activar funciones, comandos, vida y nivel de búsqueda.
- Cada llamada al juego está protegida: si una función del juego falla, se desactiva sola en lugar de cerrar el juego.
- Una versión más nueva de la DLL sustituye a la anterior con el juego abierto, sin reiniciar.
- Registro de diagnóstico en `%TEMP%\trainervi.log`.

## Limitaciones

- Solo se probó en **VODKA v0.6.3** con **GTA VI Scarlett 1.0.2.1**. Las actualizaciones del juego pueden romper el gancho o las natives.
- Algunas funciones del juego bloquean esta versión y por eso **no están** en el trainer: gravedad baja y congelar la hora.
- Úsalo bajo tu propia responsabilidad. Guarda la partida antes de probar cosas nuevas.

## Aviso legal

Proyecto de fans, sin ánimo de lucro y sin relación con Rockstar Games ni Take-Two Interactive.
GTA y Grand Theft Auto son marcas de sus respectivos dueños. Aquí no se distribuye ningún archivo del juego.

## Créditos

Hecho por **[JuniorSixx](https://github.com/JuniorSixx)** 🇧🇷

Si te gusta, deja una ⭐ en el repositorio.
