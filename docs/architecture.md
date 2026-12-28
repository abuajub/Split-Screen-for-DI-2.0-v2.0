<a id="english"></a>

**English** · [Português](#portugues)

# How the mod is organized

Everything lives in [`src/main.cpp`](../src/main.cpp), compiled as `xinput9_1_0.dll` (x86, 32-bit).

## Loading

The game imports `XINPUT9_1_0.dll` to read controllers, and Windows looks for DLLs in the game folder first. Our DLL is loaded in its
place, forwards every call to the real one and installs its hooks before the game starts running.

## Safety

The mod only knows one build of the game. Every hook checks the original bytes before changing anything; if they differ, the log
says `SKIP`, that hook is left out and the game goes on without it. Everything happens in memory: no game file is changed.

## What each part does

| Part | Purpose |
|------|---------|
| XInput proxy | detects START on controllers 2–4 and runs the mod's per-frame work |
| Player creation | adds P2 in the same order the game uses for P1: player, view, avatar, figure |
| Figures and Power Discs | keeps P2's in their own slot, separate from P1's |
| Unlocks | lets P2 use what P1 has unlocked |
| Lua snippets | add options to P2's messages, fix the position of PC-only screens, enable the controller in My Collection |
| Power Disc meter | mirrors P2's meter so it fits on the screen |
| Toy Box editor | routes the camera, input and ribbon to the player editing the map |
| ToolSelect | opens the wheel for the owner’s input device and keeps tool slots aligned with the selection grid |
| Overlay and log | debug keys and `splitscreen_mod.log` |

## Toy Box editor and tool wheel

The DLL loads the editor hooks from [coop_editor.inl](../src/coop_editor.inl). The port uses the original Lab routines for the
shared editing camera, object controls and the transition back to gameplay. It adapts their input and camera callbacks to
the proxy’s current player assignments. The DLL applies the corresponding Lua edits as the game loads its screens and
adds the controller placement binding when it reads the Win32 controls table.

The [Lab sources](../src/lab_editor/README.md) document the upstream modules and how to regenerate the native and Lua
tables. The standard DLL build uses the checked-in tables.

## Rules for changing it

- **Do things the way the game does.** Call the same function, in the same order, instead of faking its result.
- **Never keep a Lua state for later.** Run Lua only inside a call in progress; a saved state may no longer exist and crashes the game.
- **Do not rely on the per-frame work while loading.** The game does not read controllers on loading screens.
- **Check calling conventions.** A wrong one corrupts the stack and crashes far from the mistake.
- **Per-player state belongs to the instance.** A table in a Lua class is shared by both players.
- **Test joining, leaving, rejoining and changing worlds** after any change to P2, and look for `SKIP` and `ERRO` in the log.

---

<a id="portugues"></a>

[English](#english) · **Português**

# Como o mod é organizado

Tudo fica em [`src/main.cpp`](../src/main.cpp), compilado como `xinput9_1_0.dll` (x86, 32 bits).

## Carregamento

O jogo importa a `XINPUT9_1_0.dll` para ler os controles, e o Windows procura DLLs primeiro na pasta do jogo. A nossa DLL é carregada
no lugar dela, repassa todas as chamadas para a verdadeira e instala os ganchos antes de o jogo começar a rodar.

## Segurança

O mod só conhece uma versão do jogo. Cada gancho confere os bytes originais antes de alterar algo; se forem diferentes, o log mostra
`SKIP`, aquele gancho fica de fora e o jogo segue sem ele. Tudo acontece em memória: nenhum arquivo do jogo é alterado.

## O que cada parte faz

| Parte | Para quê |
|-------|----------|
| Proxy de XInput | detecta START nos controles 2–4 e roda o trabalho do mod a cada quadro |
| Criação de jogador | adiciona o P2 na mesma ordem que o jogo usa para o P1: jogador, tela, avatar, figura |
| Figuras e power discs | mantém os do P2 no espaço dele, separados dos do P1 |
| Desbloqueios | deixa o P2 usar o que o P1 desbloqueou |
| Trechos Lua | acrescentam opções aos avisos do P2, corrigem a posição de telas exclusivas do PC, ligam o controle na Minha Coleção |
| Medidor de power discs | espelha o medidor do P2 para caber na tela |
| Overlay e log | teclas de depuração e `splitscreen_mod.log` |

## Regras para mexer

- **Faça como o jogo faz.** Chame a mesma função, na mesma ordem, em vez de forjar o resultado.
- **Nunca guarde um estado Lua para depois.** Execute Lua só dentro de uma chamada em andamento; um estado guardado pode não existir mais e
  derruba o jogo.
- **Não conte com o trabalho por quadro durante o carregamento.** O jogo não lê controles nessas telas.
- **Confira as convenções de chamada.** Uma errada corrompe a pilha e derruba o jogo longe do erro.
- **Estado por jogador fica na instância.** Uma tabela em classe Lua é compartilhada pelos dois jogadores.
- **Teste entrar, sair, voltar e trocar de mundo** depois de qualquer mudança no P2, e procure `SKIP` e `ERRO` no log.
