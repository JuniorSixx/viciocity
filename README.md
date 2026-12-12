<p align="center">
  <img src="docs/logo.png" width="110" alt="Vicio City">
</p>

<h1 align="center">Vicio City</h1>

<p align="center">
  Trainer para o modo história de <b>GTA VI</b>, feito do zero no Brasil 🇧🇷
</p>

<p align="center">
  <b>Português</b> ·
  <a href="README.en.md">English</a> ·
  <a href="README.es.md">Español</a> ·
  <a href="README.fr.md">Français</a> ·
  <a href="README.de.md">Deutsch</a> ·
  <a href="README.it.md">Italiano</a>
</p>

---

> [!IMPORTANT]
> **Testado somente no launcher VODKA** (v0.6.3) com o GTA VI **Scarlett 1.0.2.1**.
> Em qualquer outra versão do jogo ou outro launcher ele provavelmente não vai conectar.
> É feito **apenas para o modo história (offline)**. Não use online.

## Sobre

O Vicio City é um painel de cheats para o modo história. Ele tem duas partes:

- **VicioCity.exe**: o painel, com visual escuro, categorias, teclas de atalho e status do jogo em tempo real.
- **trainervi_v2.dll**: a parte que roda dentro do jogo. O painel injeta a DLL sozinho assim que o jogo abre.

Não precisa de nenhum programa de terceiros: o painel, a DLL e a injeção são código próprio.

<p align="center">
  <img src="docs/screenshot.png" width="720" alt="Painel do Vicio City">
</p>

## Funções

### Jogador

| Função | Atalho | O que faz |
|---|---|---|
| Invencibilidade | `Insert` | Tiro, queda, explosão e batida não tiram vida |
| Recuperar tudo | `Home` | Enche vida e fôlego e limpa sangue e roupa molhada |
| Correr mais rápido | `Num 1` | Anda e corre com o dobro da velocidade |
| Super pulo | `Num 2` | Com isso ligado, aperte `Espaço` a pé para pular muito alto, sem dano na queda |
| Fôlego infinito | `Num 3` | Corre e nada sem cansar e não se afoga |
| Não cai no chão | — | Não é derrubado por batidas, tiros ou explosões |
| Invisível | `Num /` | Seu personagem some da tela |
| Lançar para cima | `Num 7` | Joga você (ou o veículo) para o alto |
| Ir para o ponto do mapa | `F6` | Teleporta até o ponto marcado no mapa, com 20 s sem tomar dano |
| Avançar 8 metros | `Num *` | Teleporte curto para frente, atravessa paredes |

### Armas

| Função | Atalho | O que faz |
|---|---|---|
| Munição infinita | `Num 8` | Não gasta bala e não precisa recarregar |
| Encher munição | `Num 9` | Munição máxima de todos os tipos de arma |

### Veículo

| Função | Atalho | O que faz |
|---|---|---|
| Veículo indestrutível | `Num 4` | Não amassa, não fura pneu e não explode |
| Consertar veículo | `Num 5` | Deixa o veículo novo na hora |
| Motor turbinado | `Num 6` | Muito mais força e aceleração |
| Arrancada | `Num +` | Empurrão para frente a 250 km/h |
| Parar na hora | `Num -` | Para o veículo instantaneamente |
| Desvirar | `Num .` | Coloca o veículo de pé sobre as rodas |
| Cinto de segurança | — | Não é arremessado do veículo nem cai da moto |
| Veículo sem gravidade | — | O veículo flutua |

### Polícia

| Função | Atalho | O que faz |
|---|---|---|
| Aumentar procurado | `Page Up` | Uma estrela a mais |
| Diminuir procurado | `Page Down` | Uma estrela a menos |
| Nunca procurado | `Delete` | A polícia nunca vem atrás de você |

### Mundo

| Função | Atalho | O que faz |
|---|---|---|
| Câmera lenta | `F8` | O jogo inteiro roda a 35% da velocidade |
| Manhã / Tarde / Pôr do sol / Noite | — | Muda a hora do dia |
| Sol / Chuva / Neblina | — | Muda o clima |
| Clima normal | — | Devolve o clima para o jogo controlar |

> Os atalhos `Num` são do teclado numérico, com o **Num Lock ligado**.
> `F9` e `F10` não são usados porque já pertencem ao overlay do VODKA.

## Como usar

1. Abra o jogo pelo **VODKA** e entre no modo história.
2. Abra o **VicioCity.exe**. A `trainervi_v2.dll` precisa estar na **mesma pasta**.
3. Quando o painel mostrar **Conectado** com a sua vida, está tudo ativo.
4. Ligue as funções pelo painel ou pelas teclas de atalho, mesmo com o jogo em tela cheia.

Se o painel for aberto antes do jogo, ele espera e conecta sozinho quando o jogo abrir.

## Como compilar

Requisitos:

- Windows 10 ou 11 (64 bits)
- [Zig](https://ziglang.org/download/) 0.17 ou mais novo (compila a DLL em C)
- .NET Framework 4 (já vem no Windows; compila o painel em C#)

```powershell
git clone https://github.com/JuniorSixx/viciocity.git
cd viciocity
.\build.ps1 -Zig C:\caminho\para\zig.exe
```

O `VicioCity.exe` e a `trainervi_v2.dll` ficam na pasta `bin`.

## Como funciona

- A DLL acha as funções internas do jogo (natives) lendo a tabela `.pdata` do módulo do jogo e encontra **68 de 68** natives usadas.
- Ela instala um gancho no update de scripts do jogo, então toda função é chamada na thread certa, a cada quadro.
- O painel conversa com a DLL por memória compartilhada (`Local\TrainerVI_shm`): ligar e desligar funções, comandos, vida e estrelas.
- Cada chamada ao jogo é protegida: se uma função do jogo der erro, ela é desligada sozinha em vez de derrubar o jogo.
- Uma DLL de versão mais nova substitui a antiga com o jogo aberto, sem reiniciar.
- Registro de diagnóstico em `%TEMP%\trainervi.log`.

## Limitações

- Só foi testado no **VODKA v0.6.3** com o **GTA VI Scarlett 1.0.2.1**. Atualizações do jogo podem quebrar o gancho ou as natives.
- Algumas funções do jogo travam esta versão e por isso **não estão** no trainer: gravidade baixa e congelar a hora.
- Use por sua conta e risco. Salve o jogo antes de testar coisas novas.

## Aviso legal

Projeto de fã, sem fins lucrativos e sem nenhuma ligação com a Rockstar Games ou a Take-Two Interactive.
GTA e Grand Theft Auto são marcas dos seus donos. Nenhum arquivo do jogo é distribuído aqui.

## Créditos

Feito por **[JuniorSixx](https://github.com/JuniorSixx)** 🇧🇷

Se curtiu, deixe uma ⭐ no repositório.
