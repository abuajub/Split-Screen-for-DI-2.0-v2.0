<a id="english"></a>

**English** · [Português](#portugues)

# Disney Infinity 2.0 Gold Edition — Split-screen Mod

Brings **local split-screen multiplayer (2 players)** back to the PC (Steam) version of Disney Infinity 2.0 Gold Edition,
just like it worked on consoles, in both the **Toy Box** and the **Play Sets**.

The split-screen code never left the PC executable: it was only missing a way to be activated. The mod is a single DLL that
reconnects those paths in memory, **without changing any game file**.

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
- **Two XInput-compatible controllers** (Xbox 360 / Xbox One / Series, or any controller recognized as an Xbox one).
  P1 can also play with the keyboard.

## Installation

1. Download **`dinput8.dll`** and **`SplitScreen.dll`** from the latest version in
   **[Releases](https://github.com/abuajub/Split-Screen-for-DI-2.0-v2.0/releases/tag/v2)**.
2. Open the game folder: in Steam, right-click *Disney Infinity 2.0 Gold Edition* → **Manage → Browse local files**.
   It is the folder that contains `DisneyInfinity2.exe`
   (usually `C:\Program Files (x86)\Steam\steamapps\common\Disney Infinity 2.0 Gold Edition`).
3. Copy **`dinput8.dll`** and **`SplitScreen.dll`** into that folder, next to `DisneyInfinity2.exe`.
   If there is already one from an older version of the mod, replace it.
4. Start the game from Steam as usual.

That's it. There is no installer and no game file to replace.

To run the mod as `SplitScreen.dll`, run `LOADER=directinput sh build.sh` and copy the generated
`SplitScreen.dll` and `dinput8.dll` next to `DisneyInfinity2.exe`. Remove the old mod's `xinput9_1_0.dll`, if present.
This installation needs the `dinput8.dll` filename, which other mod loaders may already use.

### Uninstalling

Delete the mod files you installed from the game folder. You can also delete `splitscreen_mod.log` (the mod's log).
Your saves are never affected.

## How to play

| Action | How |
|--------|-----|
| P1 | Keyboard and/or the **first** controller you connect |
| P2 joins | With a level loaded, **START** on another controller (2nd, 3rd or 4th) |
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

Copy `splitscreen_input.ini` next to the mod DLL. P1 uses the XInput controller until you hold **START** for one second in a loaded level. P2 then joins with the controller and P1 uses the keyboard and mouse. The controller returns to P1 when P2 drops out.

Set `ShareSingleGamepad=0` and restart the game to use the standard controller assignments above.
The DirectInput build can use the 32-bit x360ce DLL. Name it `xinput9_1_0.dll` and place it next to `DisneyInfinity2.exe`.
It uses Windows XInput when the optional DLL is absent. The standard build always uses Windows XInput.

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
- With **a single controller** connected, it belongs to P1 (together with the keyboard). P2 needs a second controller.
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
  The XInput build uses `xinput9_1_0.dll`. The DirectInput build uses `SplitScreen.dll` and `dinput8.dll`.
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

The game imports `XINPUT9_1_0.dll` (controllers). The mod takes its place: it forwards controller calls to the real Windows DLL
and, when loaded, installs hooks in the executable and in the game's Lua scripts:

- creates player 2 through the same internal path the game uses for local players, then creates the 2nd view and the avatar;
- links the controller that pressed START to P2;
- places P2's figure and Power Discs in **slot 2** of the base (the PC version only used slot 1);
- lets P2 see P1's unlocks;
- adjusts interface data (messages and screen positions) directly in the game's Lua states.

More in [`docs/architecture.md`](docs/architecture.md).

## Documentation

| Document | Contents |
|----------|----------|
| [`CHANGELOG.md`](CHANGELOG.md) | What is in 1.0.0. Later versions are described in [Releases](https://github.com/LucasTameirao/DI2-split-screen-mod/releases) |
| [`docs/architecture.md`](docs/architecture.md) | How the mod is organized |

## Building from source

Requires **MinGW-w64 for x86 (32-bit)**, because the game is 32-bit.

```sh
# Linux:   sudo apt install g++-mingw-w64-i686
sh build.sh          # creates build/xinput9_1_0.dll

# Windows: MSYS2 -> pacman -S mingw-w64-i686-gcc, then in the "MSYS2 MINGW32" terminal:
CXX=g++ sh build.sh
```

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

[English](#english) · **Português**

# Disney Infinity 2.0 Gold Edition — Split-screen Mod (Português)

Traz de volta o **multiplayer local em tela dividida (2 jogadores)** para o Disney Infinity 2.0 Gold Edition de PC (Steam),
do jeito que existia nos consoles — na **Toy Box** e nos **Play Sets**.

O código de tela dividida nunca saiu do executável de PC: ele só ficou sem caminho para ser ativado. O mod é uma única DLL
que reconecta esses caminhos em memória, **sem alterar nenhum arquivo do jogo**.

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
- **Dois controles compatíveis com XInput** (Xbox 360 / Xbox One / Series, ou outro controle reconhecido como de Xbox).
  O P1 também pode jogar no teclado.

## Instalação

1. Baixe o arquivo **`xinput9_1_0.dll`** da versão mais recente em
   **[Releases](https://github.com/LucasTameirao/DI2-split-screen-mod/releases)**.
2. Abra a pasta do jogo: na Steam, clique com o botão direito em *Disney Infinity 2.0 Gold Edition* →
   **Gerenciar → Ver arquivos locais**. É a pasta onde está o `DisneyInfinity2.exe`
   (normalmente `C:\Program Files (x86)\Steam\steamapps\common\Disney Infinity 2.0 Gold Edition`).
3. Copie o **`xinput9_1_0.dll`** para essa pasta, ao lado do `DisneyInfinity2.exe`.
   Se já existir um de uma versão anterior do mod, substitua.
4. Abra o jogo normalmente pela Steam.

Pronto. Não há instalador, nem arquivos do jogo a substituir.

Para usar o mod como `SplitScreen.dll`, execute `LOADER=directinput sh build.sh` e copie os arquivos gerados
`SplitScreen.dll` e `dinput8.dll` para a pasta do `DisneyInfinity2.exe`. Se houver um `xinput9_1_0.dll` do mod antigo,
remova-o. Esta instalação usa o nome `dinput8.dll`, que também pode ser usado por outros carregadores de mods.

### Desinstalação

Apague os arquivos do mod que você instalou na pasta do jogo. Opcionalmente apague também o `splitscreen_mod.log` (o log do mod).
Seus saves não são afetados em nenhum momento.

## Como jogar

| Ação | Como |
|------|------|
| P1 | Teclado e/ou o **primeiro** controle que você ligar |
| P2 entra | Com um mapa carregado, **START** em outro controle (2º, 3º ou 4º) |
| P2 troca de boneco | Pause do P2 → **Minha Coleção** |
| P2 sai | Pause do P2 → **Abandonar** |
| P2 volta | **START** de novo |

A versão DirectInput pode usar a DLL de 32 bits do x360ce. Dê a ela o nome `xinput9_1_0.dll` e coloque-a na pasta do
`DisneyInfinity2.exe`. Se essa DLL estiver ausente, a versão DirectInput usa o XInput do Windows. A versão padrão sempre usa
o XInput do Windows.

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
- Com **um único controle** ligado, ele é do P1 (junto com o teclado). Para ter P2 é preciso um segundo controle.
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
  A versão XInput usa `xinput9_1_0.dll`. A versão DirectInput usa `SplitScreen.dll` e `dinput8.dll`.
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

O jogo importa `XINPUT9_1_0.dll` (controles). O mod se passa por ela: repassa as chamadas de controle para a DLL real do
Windows e, ao ser carregado, instala ganchos no executável e nos scripts Lua do jogo:

- cria o jogador 2 pelo mesmo caminho interno que o jogo usa para criar jogadores locais, cria a 2ª tela e o avatar;
- liga o controle que apertou START ao P2;
- coloca a figura e os power discs do P2 no **slot 2** da base (o PC só usava o slot 1);
- faz o P2 enxergar os desbloqueios do P1;
- ajusta dados de interface (avisos e posição de telas) direto nos estados Lua do jogo.

Mais em [`docs/architecture.md`](docs/architecture.md#portugues).

## Documentação

| Documento | Conteúdo |
|-----------|----------|
| [`CHANGELOG.md`](CHANGELOG.md#portugues) | O que há na 1.0.0. As versões seguintes estão descritas em [Releases](https://github.com/LucasTameirao/DI2-split-screen-mod/releases) |
| [`docs/architecture.md`](docs/architecture.md#portugues) | Como o mod é organizado |

## Compilar a partir do código

Requer **MinGW-w64 para x86 (32 bits)** — o jogo é 32 bits.

```sh
# Linux:   sudo apt install g++-mingw-w64-i686
sh build.sh          # gera build/xinput9_1_0.dll

# Windows: MSYS2 -> pacman -S mingw-w64-i686-gcc e, no terminal "MSYS2 MINGW32":
CXX=g++ sh build.sh
```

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
