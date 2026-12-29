<a id="english"></a>

**English** · [Русский](#russian) · [Português](#portugues)

# Disney Infinity 2.0 Gold Edition — Split-screen Mod

Brings **local split-screen multiplayer (2 players)** back to the PC (Steam) version of Disney Infinity 2.0 Gold Edition,
just like it worked on consoles, in both the **Toy Box** and the **Play Sets**.

The split-screen code is still in the PC executable. The mod activates it in memory without changing any game files.

> Fan project, not affiliated with Disney, Disney Interactive or Avalanche Software.
> This repository does not contain or distribute any game files.

---

## What the mod does

- 🎮 **P2 joins at any time**: with the game running, press **START** on a second controller and the screen splits.
- 🚪 **P2 leaves at any time**: in P2's pause menu, choose **Drop Out** and the game goes back to full screen.
- 🔁 **P2 comes back at any time**: just press START again. Join, leave and rejoin as often as you like, mid-level.
- 🧸 **Independent characters**: the first time, P2 picks their own character; after leaving and rejoining, they return with the
  last one they used. Switch whenever you want in **My Collection** (P2's pause menu → My Collection) without affecting P1.
  P2 can use every character you have already unlocked.
- 💿 **Power Discs per player**: ability discs and costumes chosen by P2 apply to P2, not to P1.
- 🕹️ **"My Collection" with a controller**: remove discs from the base and toggle a character's costume without a mouse
  (P1 and P2). The screen shows controller button prompts when you use a gamepad.
- 🎥 **Shared camera**: supported camera modes merge when the players come within 12 game units of one another and split
  again at 18 units or while a local challenge invitation is pending.
- 🏁 **Local challenges**: the two players can invite one another and respond using their own inputs.
- ⏸️ The world pauses while either local player has **My Collection** or the **revive** screen open.
- 🗺️ **Works in the Toy Box and in Play Sets**, and P2 stays in the game when you travel to another world.
- 🧩 If P2's character does not belong to the current Play Set, P2's message offers **My Collection** as well as **Drop out**.
- 🔌 **Controllers at any time**: you can start the game with no controller and connect them later.

## Requirements

- **Disney Infinity 2.0 Gold Edition (Steam)**, current version. The DLL checks the executable before applying any change
  (see [Compatibility](#compatibility)).
- **Two XInput-compatible controllers**, or **a keyboard and mouse plus one XInput-compatible controller**.

## Installation

1. In Steam, right-click *Disney Infinity 2.0 Gold Edition* and choose **Manage → Browse local files**.
   It is the folder that contains `DisneyInfinity2.exe`
   (usually `C:\Program Files (x86)\Steam\steamapps\common\Disney Infinity 2.0 Gold Edition`).
2. Download [SplitScreen.asi][splitscreen-download] from [release v2][release-v2] and place it next to `DisneyInfinity2.exe`.
3. If you still need the loader, put the Win32 `dinput8.dll` in the same folder. [Ultimate ASI Loader][asi-loader]
4. Launch the game from Steam and load a world.

When upgrading, remove the old `SplitScreen.dll` from the game folder and replace the old Split Screen loader with the Win32 `dinput8.dll` from Ultimate ASI Loader.

### With LiteralCrab 1.0.0

Use the same installation and put `SplitScreen.asi` beside `LiteralCrab.asi`. Keep the filenames so the loader starts LiteralCrab first.

Keep `[Mods] Enabled=1` in `LiteralCrab.ini` to load packages from `mods/<folder>/mod.ini`. Lua patches can run together. A LiteralCrab package that completely replaces a shared Lua script can override SplitScreen's changes to that script.

### Uninstalling

Remove `SplitScreen.asi` from the game folder. You can also delete `splitscreen_mod.log` (the mod's log).
Your saves are never affected.

## How to play

| Action | How |
|--------|-----|
| P1 | Keyboard and/or the **first** controller you connect |
| P2 joins with two controllers | Once P1 can move in a loaded world, press **START** on the second controller |
| P2 changes character | P2's pause menu → **My Collection** |
| P2 leaves | P2's pause menu → **Drop Out** |
| P2 comes back | **START** again |

### Controls and language

In **Settings → Controls**, open **Keyboard and mouse** or **Gamepad** and choose **Character**, **Flight**, **Car** or **Aircraft**. Choose a button slot and press its replacement. Keyboard and mouse offer two slots per action. The gamepad layout has one slot per action and applies to both players. **Reset this category** restores the selected category. Escape cancels keyboard capture. Start or Escape cancels gamepad capture.

While assigning a slot, hold **E** on the keyboard or **X** on the gamepad for one second and release to clear the slot. A tap assigns the key or button for the selected device. **Car → Exit vehicle** controls dismounting from cars. **Aircraft → Exit aircraft** applies to planes and helicopters. Both default to **R** on the keyboard.

**Aircraft** also covers helicopter throttle and the primary weapon button. Helicopter modes that use a stick for throttle keep their analog input. The gamepad's alternate **RT** weapon input remains available where the game allows it.

In a Toy Box biplane, use **Aircraft → Pitch down / descend** to lower the nose. The same binding commands vertical descent in hovering aircraft. While hovering, **Space** climbs, **S** reverses and **T** toggles takeoff or landing. **Brake in guided flight** applies during flight along a set route.

Use **Settings → Select Language** from the main menu to change the game language. Confirm and start the game again. The mod saves the language and button layouts in `splitscreen_input.ini` next to the DLL.

### Keyboard and mouse plus one controller

Before launching the game, save [splitscreen_input.ini][input-config] next to the DLLs. P1 uses the controller until you hold
**START** for about one second in a loaded world. P2 then joins with the controller and P1 uses the keyboard and mouse.
The controller returns to P1 when P2 drops out.

To switch to two controllers, set `ShareSingleGamepad=0` in `splitscreen_input.ini` and restart the game.

### Controllers that need x360ce

If your controller needs an emulator, configure it with [x360ce 3.x (32-bit)][x360ce]. The x360ce DLL must be named
`xinput9_1_0.dll` and placed next to `DisneyInfinity2.exe`. Release v2 uses Windows XInput when that DLL is absent.

### Split-screen performance

With two viewports active, the mod skips ambient occlusion (SSAO), motion blur, bloom and depth of field to reduce GPU work.
The engine uses your regular video settings with one viewport. To keep all effects in split screen, set
`SplitScreenPerformance=0` under `[Performance]` in `splitscreen_input.ini` and restart the game.

### On the "My Collection" screen

| Tab | Controller | Keyboard (P1) |
|-----|------------|---------------|
| Discs: select a disc on the base | D-pad ↑ / ↓ | Arrows ↑ / ↓ |
| Discs: remove | **X** | Left Alt |
| Characters: toggle the costume | **X** | Left Alt |
| Characters: buy a level for the selected character | **Y** | Mouse |
| Open the available filter | **LB** | Mouse |
| Switch tabs | **LT** for previous, **RT** for next | Stock tab controls |

With no disc selected on the base, **X** removes the disc highlighted in the bottom strip (if it is on the base) or the top one
in the stack.

### Good to know

- The **first time they join**, P2 gets a message with **Drop out** and the option to open the collection and pick a character.
  After that, they return directly with the **last character they used** (until the game is closed).
- P2 appears at the level's spawn point (not necessarily next to P1).
- If P2 is playing when you change worlds or enter a Play Set, they load in with you, already in split screen.
  If P2 chose **Drop Out**, they only come back with START.

## Known limitations

- **My Collection in split screen**: it opens in **full screen**, controlled by the player who opened it. The screen was made
  only for PC (consoles used the physical base) and has no split-screen layout. A version with a shared base and each player's
  selection side by side would require editing the screen's Flash file, which is out of the current scope.
- **Play Sets**: if P2's last character does not belong to the Play Set, use **My Collection** in P2's message.
- **Hex Discs** share the base's three slots. Sky and terrain change the world for both players. Personal discs apply to their owner.
- **2 players**. The console game supports up to 4 local players; the mod only enables the 2nd.
- **Local play only**. The game's official online service was shut down by Disney.

## Troubleshooting

- **Nothing happens / the mod does not seem to load**: check the filenames in the same folder as `DisneyInfinity2.exe`.
  Check for `SplitScreen.asi` and Ultimate ASI Loader's Win32 `dinput8.dll`.
  After starting the game, a file named **`splitscreen_mod.log`** should appear there.
- **START on the 2nd controller does not bring P2 in**: the level must be fully loaded and P1 must already have a character.
  Check that Windows recognizes the controller as an Xbox (XInput) controller.
- **The log says `SKIP ... versao diferente do exe?`** ("different exe version?"): your executable is not the one the mod knows
  (a Steam update or another edition). For safety, the mod changes nothing at that point. Open an *issue* with the log attached.
- **Antivirus flags the DLL**: "proxy" DLLs (loaded by the game in place of a system DLL) are sometimes flagged by heuristics.
  The full source code is in this repository, so you can build your own (see below).
- **Reporting a bug**: open an *issue* describing the steps and attach `splitscreen_mod.log` (it accumulates every session; you
  can delete it before reproducing the problem to keep it short). The log messages are in Portuguese.

## Compatibility

- Built for and tested on the Steam version of *Disney Infinity 2.0 Gold Edition*: `buildstamp.lua` → branch
  `in2/togo/master`, p4 `1171915`, `DisneyInfinity2.exe` with 24,207,872 bytes.
- Every in-memory change checks the expected bytes/addresses before being applied. If they do not match, it is skipped and
  logged: the game goes on without that part of the mod instead of crashing.
- The mod does not change game files, so Steam's "Verify integrity of game files" does not affect it.

## Debug keys

Useful for testing and bug reports (the square in the top left corner flashes in the given color):

| Key | Color | Effect |
|-----|-------|--------|
| F11 | green | Marks the log and writes the state of players, controllers and views |
| F9 / F10 | yellow / orange | Places / removes P2's figure (slot 2) |
| F5 | white | Creates P2 (experimental, prefer START) |
| F4, F6, F7, F8 | — | Internal experiments (not needed to play) |

## How it works (summary)

Ultimate ASI Loader loads `SplitScreen.asi`. The mod reads controllers through XInput and installs hooks in the
executable and the game's Lua scripts to enable local split-screen.

- creates player 2 through the same internal path the game uses for local players, then creates the 2nd view and the avatar;
- links the controller that pressed START to P2;
- places P2's figure and Power Discs in **slot 2** of the base (the PC version only used slot 1);
- lets P2 see P1's unlocks;
- adjusts interface data (messages and screen positions) directly in the game's Lua states.

More in [`docs/architecture.md`](docs/architecture.md).

## Documentation

| Document | Contents |
|----------|----------|
| [`CHANGELOG.md`](CHANGELOG.md) | Upstream 1.0.0 changelog. See [release v2][release-v2] for this project's installation guide. |
| [`docs/architecture.md`](docs/architecture.md) | How the mod is organized |

## Building from source

Requires **MinGW-w64 for x86 (32-bit)**, because the game is 32-bit.

```sh
# Linux:   sudo apt install g++-mingw-w64-i686
LOADER=asi sh build.sh    # creates build/SplitScreen.asi

# Windows: MSYS2 -> pacman -S mingw-w64-i686-gcc, then in the "MSYS2 MINGW32" terminal:
CXX=g++ LOADER=asi sh build.sh
```

To build the standalone XInput variant (`build/xinput9_1_0.dll`), run the same command without `LOADER=asi`.

## Contributing

Open a pull request to `main` from a branch with one of these prefixes. When it is merged, GitHub Actions builds the DLL and
publishes the release by itself:

| Branch | Use it for | Version |
|--------|------------|---------|
| `fix/...` | bug fix | 1.0.0 → 1.0.**1** |
| `feat/...` | new feature | 1.0.0 → 1.**1**.0 |
| `major/...` | big update | 1.0.0 → **2**.0.0 |
| `chore/...` | documentation, housekeeping | no build, no release |

Every pull request that is not `chore/` also gets a test DLL, in the *Build* run → *Artifacts*. The release text comes from the
"Release notes" section of the pull request. Never commit game files.

## Repository layout

```
src/                    the whole DLL (XInput proxy + hooks) and its exports
build.sh                build script
docs/                   documentation
.github/                build and release automation
```

## Credits and license

- Project contributors: [LucasTameirao](https://github.com/LucasTameirao) and [abuajub](https://github.com/abuajub).
- Development and testing: **Lucas Tameirão**, with code done together with Claude (Anthropic).
- Released under the [MIT license](LICENSE), which covers only this repository's code.
- Disney Infinity is a Disney trademark. This is a non-commercial fan project.

---

<a id="portugues"></a>

[English](#english) · [Русский](#russian) · **Português**

# Disney Infinity 2.0 Gold Edition — Split-screen Mod (Português)

Traz de volta o **multiplayer local em tela dividida (2 jogadores)** para o Disney Infinity 2.0 Gold Edition de PC (Steam),
do jeito que existia nos consoles — na **Toy Box** e nos **Play Sets**.

O código de tela dividida continua no executável de PC. O mod o ativa em memória sem alterar os arquivos do jogo.

> Projeto de fãs, sem relação com Disney, Disney Interactive ou Avalanche Software.
> Este repositório não contém nem distribui arquivos do jogo.

---

## O que o mod faz

- 🎮 **P2 entra quando quiser**: com o jogo rodando, aperte **START** em um segundo controle e a tela se divide.
- 🚪 **P2 sai quando quiser**: no menu de pause do P2, escolha **Abandonar** — a tela volta a ser cheia.
- 🔁 **P2 volta quando quiser**: START de novo. Pode entrar, sair e voltar quantas vezes quiser, no meio da fase.
- 🧸 **Bonecos independentes**: na primeira vez o P2 escolhe o boneco dele; se sair e voltar, volta com o último que usou.
  Troca quando quiser pela **Minha Coleção** (pause do P2 → Minha Coleção), sem afetar o P1. O P2 enxerga todos os bonecos
  que você já desbloqueou.
- 💿 **Power discs por jogador**: discos de habilidade e trajes que o P2 escolhe valem para o P2, não para o P1.
- 🕹️ **"Minha coleção" pelo controle**: tirar discos da base e ligar o traje do boneco sem precisar do mouse (P1 e P2).
  A tela mostra os ícones dos botões ao usar um controle.
- 🎥 **Câmera compartilhada**: nos modos compatíveis, as câmeras se juntam a 12 unidades de distância e voltam a se
  separar a 18 unidades ou enquanto houver um convite pendente para um desafio local.
- 🏁 **Desafios locais**: cada jogador pode convidar o outro e responder usando seus próprios comandos.
- ⏸️ O mundo pausa enquanto um jogador local está na **Minha Coleção** ou na tela de **reviver**.
- 🗺️ **Funciona em Toy Box e Play Sets**, e o P2 continua no próximo mapa quando vocês trocam de mundo.
- 🧩 Se o P2 estiver com um boneco que não pertence ao Play Set, o aviso do P2 oferece **Minha Coleção** além de
  **Abandonar**.
- 🔌 **Controles a qualquer momento**: pode abrir o jogo sem controle nenhum e ligar depois.

## Requisitos

- **Disney Infinity 2.0 Gold Edition (Steam)**, versão atual. A DLL confere o executável antes de aplicar qualquer
  alteração (veja [Compatibilidade](#compatibilidade)).
- **Dois controles compatíveis com XInput** ou **teclado e mouse com um controle compatível com XInput**.

## Instalação

1. Na Steam, clique com o botão direito em *Disney Infinity 2.0 Gold Edition* e escolha
   **Gerenciar → Ver arquivos locais**. É a pasta onde está o `DisneyInfinity2.exe`
   (normalmente `C:\Program Files (x86)\Steam\steamapps\common\Disney Infinity 2.0 Gold Edition`).
2. Baixe [SplitScreen.asi][splitscreen-download] da [versão v2][release-v2] e coloque o arquivo ao lado do `DisneyInfinity2.exe`.
3. Se o carregador ainda não estiver instalado, coloque o `dinput8.dll` Win32 na mesma pasta. [Ultimate ASI Loader][asi-loader]
4. Abra o jogo pela Steam e carregue um mundo.

Ao atualizar, remova o `SplitScreen.dll` antigo da pasta do jogo e substitua o carregador antigo do Split Screen pelo `dinput8.dll` Win32 do Ultimate ASI Loader.

### Com LiteralCrab 1.0.0

Siga os mesmos passos e coloque o `SplitScreen.asi` ao lado do `LiteralCrab.asi`. Mantenha os nomes dos arquivos para que o carregador inicie o LiteralCrab primeiro.

Para carregar pacotes de `mods/<pasta>/mod.ini`, mantenha `[Mods] Enabled=1` em `LiteralCrab.ini`. Um pacote que substitui um script Lua compartilhado por inteiro pode sobrescrever as alterações do SplitScreen nesse script.

### Desinstalação

Remova o `SplitScreen.asi` da pasta do jogo. Você também pode apagar o `splitscreen_mod.log` (o log do mod).
Seus saves não são afetados em nenhum momento.

## Como jogar

| Ação | Como |
|------|------|
| P1 | Teclado e/ou o **primeiro** controle que você ligar |
| P2 entra com dois controles | Com o mundo carregado e P1 já controlando o personagem, aperte **START** no segundo controle |
| P2 troca de boneco | Pause do P2 → **Minha Coleção** |
| P2 sai | Pause do P2 → **Abandonar** |
| P2 volta | **START** de novo |

### Teclado e mouse com um controle

Antes de iniciar o jogo, salve [splitscreen_input.ini][input-config] na pasta das DLLs. Com o mundo carregado, segure
**START** por cerca de um segundo. O controle passa para P2 e P1 continua com teclado e mouse. Se P2 sair, o controle
volta para P1.

Para voltar a jogar com dois controles, defina `ShareSingleGamepad=0` em `splitscreen_input.ini` e reinicie o jogo.

### Controles que precisam do x360ce

Se o controle precisar de um emulador, configure-o no [x360ce 3.x (32 bits)][x360ce]. A DLL do x360ce deve se chamar
`xinput9_1_0.dll` e ficar ao lado do `DisneyInfinity2.exe`. Sem essa DLL, a versão v2 usa o XInput do Windows.

### Controles e idioma

Em **Configurações → Controles**, escolha **Teclado e mouse** ou **Controle** e abra **Personagem**, **Voo**, **Carro** ou **Avião**. O teclado e o mouse têm duas atribuições por ação. O controle tem uma atribuição por ação e usa o mesmo esquema para os dois jogadores. Use **Restaurar esta categoria** para recuperar os botões padrão da categoria atual.

Ao atribuir um botão, segure **E** no teclado ou **X** no controle por um segundo e depois solte para limpar a atribuição. Um toque rápido atribui a tecla ou o botão do dispositivo selecionado. A saída de carros fica em **Carro** e a saída de aviões e helicópteros fica em **Avião**. A tecla padrão para sair é **R**.

**Avião** também inclui a aceleração e o botão principal de disparo do helicóptero. Nos modos de helicóptero que usam o analógico para acelerar, o analógico continua ativo. O disparo alternativo com **RT** continua disponível onde o jogo permite.

No biplano da Toy Box, ajuste a inclinação do nariz no menu **Avião** para descer. A mesma atribuição reduz a altitude das aeronaves que pairam. Nelas, **Espaço** sobe, **S** recua e **T** alterna entre decolagem e pouso. O freio se aplica ao voo em uma rota fixa.

Para mudar o idioma, abra **Configurações → Selecionar idioma** no menu principal, confirme e inicie o jogo novamente. O mod salva o idioma e os botões em `splitscreen_input.ini`, ao lado da DLL.

### Desempenho em tela dividida

Com duas câmeras ativas, o mod desativa a oclusão de ambiente (SSAO), o desfoque de movimento, o bloom e a profundidade de
campo para reduzir a carga da GPU. Com uma câmera ativa, valem as configurações de vídeo do jogo. Para manter todos os
efeitos em tela dividida, defina `SplitScreenPerformance=0` na seção `[Performance]` de `splitscreen_input.ini` e reinicie o jogo.

### Na tela "Minha coleção"

| Aba | Controle | Teclado (P1) |
|-----|----------|--------------|
| Discos: escolher um disco da base | Direcional ↑ / ↓ | Setas ↑ / ↓ |
| Discos: remover | **X** | Alt esquerdo |
| Discos de Poder: detalhes do disco marcado | **A** | Enter / Espaço |
| Personagens: ligar/desligar o traje | **X** ou direcional ↑ | Alt esquerdo ou seta ↑ |

Sem nenhum disco marcado, **X** remove o disco destacado na faixa de baixo (se ele estiver na base) ou o de cima da pilha.

### Bom saber

- Na **primeira entrada**, o jogo mostra ao P2 um aviso com **Abandonar** e a opção de abrir a coleção para escolher o
  boneco. Nas entradas seguintes ele volta direto com o **último boneco que usou** (vale até fechar o jogo).
- O P2 nasce no ponto de spawn da fase (não necessariamente ao lado do P1).
- Se o P2 estava jogando e vocês trocam de mundo / entram num Play Set, ele já carrega junto, com a tela dividida.
  Se ele tinha escolhido **Abandonar**, só volta com START.

## Limitações conhecidas

- **Minha Coleção em tela dividida**: abre em **tela cheia**, controlada pelo jogador que a chamou. Ela foi feita só para o
  PC (o console usava a base física) e não tem layout próprio de tela dividida. Uma versão com o desenho da base
  compartilhado e a seleção de cada jogador lado a lado exigiria editar o Flash da tela — fora do escopo atual.
- **Play Sets**: se o último boneco do P2 não for do Play Set, use a opção **Minha Coleção** no aviso do P2.
- **Discos hexagonais** (cenário e brinquedos da Toy Box) continuam valendo para o mundo todo, como no console.
- **2 jogadores**. O jogo suporta até 4 locais no console; o mod só ativa o 2º.
- Somente **jogo local**. O online oficial do jogo foi desligado pela Disney.

## Solução de problemas

- **Nada acontece / o mod não parece carregado**: confira os nomes dos arquivos na pasta do `DisneyInfinity2.exe`.
  Confira se estão lá o `SplitScreen.asi` e o `dinput8.dll` Win32 do Ultimate ASI Loader.
  Depois de abrir o jogo deve aparecer o arquivo **`splitscreen_mod.log`** nessa pasta.
- **START do 2º controle não faz o P2 entrar**: o mapa precisa estar totalmente carregado e o P1 já com boneco. Confira
  no Windows se o controle é reconhecido como controle de Xbox (XInput).
- **O log fala em `SKIP ... versao diferente do exe?`**: o executável é diferente do que o mod conhece (atualização da
  Steam ou outra edição). O mod não aplica nada nesse ponto, por segurança. Abra uma *issue* anexando o log.
- **Antivírus acusando a DLL**: DLLs "proxy" (que o jogo carrega no lugar de uma DLL do sistema) às vezes são marcadas
  por heurística. O código-fonte completo está neste repositório; você pode compilar a sua própria (veja abaixo).
- **Reportar um bug**: abra uma *issue* descrevendo o passo a passo e anexe o `splitscreen_mod.log` (ele acumula todas as
  sessões; pode apagá-lo antes de reproduzir o problema para ficar menor).

## Compatibilidade

- Feito e testado na versão Steam do *Disney Infinity 2.0 Gold Edition*: `buildstamp.lua` → branch `in2/togo/master`,
  p4 `1171915`, `DisneyInfinity2.exe` de 24.207.872 bytes.
- Cada alteração em memória confere os bytes/endereços esperados antes de ser aplicada. Se não baterem, é pulada e
  registrada no log — o jogo segue sem o mod naquele ponto em vez de travar.
- O mod não altera arquivos do jogo, então "Verificar integridade dos arquivos" da Steam não o afeta.

## Teclas de depuração

Úteis para testes e para reportar bugs (o quadrado no canto superior esquerdo pisca na cor indicada):

| Tecla | Cor | Efeito |
|-------|-----|--------|
| F11 | verde | Marca no log + estado dos jogadores, controles e telas |
| F9 / F10 | amarelo / laranja | Coloca / tira a figura do P2 (slot 2) |
| F5 | branco | Cria o P2 (experimental — prefira START) |
| F4, F6, F7, F8 | — | Experimentos internos (não são necessários para jogar) |

## Como funciona (resumo)

O Ultimate ASI Loader carrega o `SplitScreen.asi`. O mod lê os controles via XInput e instala ganchos no executável
e nos scripts Lua do jogo para ativar a tela dividida local.

- cria o jogador 2 pelo mesmo caminho interno que o jogo usa para criar jogadores locais, cria a 2ª tela e o avatar;
- liga o controle que apertou START ao P2;
- coloca a figura e os power discs do P2 no **slot 2** da base (o PC só usava o slot 1);
- faz o P2 enxergar os desbloqueios do P1;
- ajusta dados de interface (avisos e posição de telas) direto nos estados Lua do jogo.

Mais em [`docs/architecture.md`](docs/architecture.md#portugues).

## Documentação

| Documento | Conteúdo |
|-----------|----------|
| [`CHANGELOG.md`](CHANGELOG.md#portugues) | Histórico da versão 1.0.0 do projeto original. Veja a [versão v2][release-v2] para as instruções de instalação deste projeto. |
| [`docs/architecture.md`](docs/architecture.md#portugues) | Como o mod é organizado |

## Compilar a partir do código

Requer **MinGW-w64 para x86 (32 bits)** — o jogo é 32 bits.

```sh
# Linux:   sudo apt install g++-mingw-w64-i686
LOADER=asi sh build.sh    # gera build/SplitScreen.asi

# Windows: MSYS2 -> pacman -S mingw-w64-i686-gcc e, no terminal "MSYS2 MINGW32":
CXX=g++ LOADER=asi sh build.sh
```

Para compilar a variante XInput independente (`build/xinput9_1_0.dll`), execute o mesmo comando sem `LOADER=asi`.

## Contribuir

Abra um pull request para a `main` a partir de uma branch com um destes prefixos. Quando ele é aceito, o GitHub Actions compila a
DLL e publica a release sozinho:

| Branch | Para quê | Versão |
|--------|----------|--------|
| `fix/...` | correção de bug | 1.0.0 → 1.0.**1** |
| `feat/...` | novidade | 1.0.0 → 1.**1**.0 |
| `major/...` | grande atualização | 1.0.0 → **2**.0.0 |
| `chore/...` | documentação, organização | não compila nem gera release |

Todo pull request que não seja `chore/` também ganha uma DLL de teste, na execução *Build* → *Artifacts*. O texto da release vem da
seção "Release notes" do pull request. Nunca envie arquivos do jogo.

## Estrutura do repositório

```
src/                    toda a DLL (proxy XInput + ganchos) e seus exports
build.sh                compilação
docs/                   documentação
.github/                automação de compilação e release
```

## Créditos e licença

- Colaboradores do projeto: [LucasTameirao](https://github.com/LucasTameirao) e [abuajub](https://github.com/abuajub).
- Desenvolvimento e testes: **Lucas Tameirão**, com código feito em conjunto com o Claude (Anthropic).
- Distribuído sob a [licença MIT](LICENSE), que vale apenas para o código deste repositório.
- Disney Infinity é marca da Disney. Este é um projeto de fãs, sem fins comerciais.

---

<a id="russian"></a>

[English](#english) · **Русский** · [Português](#portugues)

# Disney Infinity 2.0 Gold Edition — разделённый экран

Мод добавляет игру вдвоём на одном ПК в **Disney Infinity 2.0 Gold Edition (Steam)**. Разделённый экран работает в Toy Box и Play Sets.

## Установка

1. В Steam нажмите правой кнопкой на игру и выберите **Управление → Просмотреть локальные файлы**.
2. Скачайте [SplitScreen.asi][splitscreen-download] из [релиза v2][release-v2] и положите его рядом с `DisneyInfinity2.exe`.
3. Если загрузчик ещё не установлен, скачайте `dinput8.dll` для Win32 и положите его в ту же папку. [Ultimate ASI Loader][asi-loader]
4. Запустите игру и загрузите мир.

При обновлении уберите старый `SplitScreen.dll` из папки игры и замените прежний загрузчик Split Screen на `dinput8.dll` для Win32 от Ultimate ASI Loader.

### Вместе с LiteralCrab 1.0.0

Выполните те же шаги и положите `SplitScreen.asi` рядом с `LiteralCrab.asi`. Сохраните имена файлов, чтобы загрузчик запускал LiteralCrab первым.

Для загрузки пакетов из `mods/<папка>/mod.ini` оставьте `[Mods] Enabled=1` в `LiteralCrab.ini`. Правки Lua могут работать вместе. Если пакет LiteralCrab целиком заменяет общий Lua-скрипт, его версия может перекрыть правки SplitScreen в этом скрипте.

## Как играть вдвоём

**Два геймпада.** Когда первый игрок сможет управлять персонажем, нажмите **START** на втором геймпаде.

**Клавиатура и мышь + один геймпад.** Перед запуском игры сохраните [splitscreen_input.ini][input-config] рядом с DLL.
В загруженном мире удерживайте **START** на геймпаде около секунды. Геймпад перейдёт второму игроку, а первый продолжит
играть на клавиатуре и мыши. Чтобы вернуться к двум геймпадам, задайте `ShareSingleGamepad=0` в INI-файле и перезапустите игру.

В меню паузы второго игрока выберите **My Collection**, чтобы сменить персонажа, или **Drop Out**, чтобы вернуться к одиночной игре.

## Настройки геймпадов и помощь

- Если контроллеру нужен эмулятор, настройте его в [x360ce 3.x (32-bit)][x360ce]. Библиотека x360ce должна называться
  `xinput9_1_0.dll` и лежать рядом с `DisneyInfinity2.exe`.
- Если **START** не срабатывает, проверьте, загрузился ли мир и управляет ли первый игрок персонажем. Журнал мода
  `splitscreen_mod.log` находится в папке игры.

[release-v2]: https://github.com/abuajub/Split-Screen-for-DI-2.0-v2.0/releases/tag/v2
[asi-loader]: https://github.com/ThirteenAG/Ultimate-ASI-Loader
[splitscreen-download]: https://github.com/abuajub/Split-Screen-for-DI-2.0-v2.0/releases/download/v2/SplitScreen.asi
[input-config]: https://raw.githubusercontent.com/abuajub/Split-Screen-for-DI-2.0-v2.0/v2/splitscreen_input.ini
[x360ce]: https://www.x360ce.com/#Version_3_Help
