# Urbis

City builder 2D inspirado em SimCity, escrito em **C (C99)** com a biblioteca gráfica **raylib** e compilado com **GCC** no Windows.

> *Urbis* vem do latim e quer dizer "da cidade".

Construa estradas, divida a cidade em zonas residenciais, comerciais e industriais, leve energia até elas e veja a cidade crescer. Equilibre a demanda R C I, cuide da poluição e do valor do terreno com parques, delegacias e escolas, e mantenha as contas da prefeitura no azul.

## Funcionalidades

| Etapa | O que entrou |
|-------|--------------|
| 1 | Janela, mapa com grade, terreno procedural, câmera com zoom, menu lateral |
| 2 | Estradas (com conexões automáticas), zonas R/C/I, demolição, dinheiro e custos |
| 3 | Data e velocidades, crescimento das zonas (3 níveis), população, empregos, demanda RCI |
| 4 | Usina a carvão e solar, linhas de energia, rede elétrica com capacidade |
| 5 | Parque, delegacia e escola; poluição, segurança, educação e valor do terreno |
| 6 | Impostos por zona, manutenção, relatório mensal, avisos de dívida |
| 7 | Mapas de informação (overlays), minimapa clicável, notificações |
| 8 | Menu principal com prévia do mapa, pausa, ajuda (F1), salvar e carregar |

Os detalhes de cada etapa estão em [docs/ETAPAS.md](docs/ETAPAS.md).

## Estrutura

```
Urbis/
├── src/
│   ├── main.c            Ponto de entrada (laço principal)
│   ├── game.c/.h         Telas, entrada e ligação entre os módulos
│   ├── common.h          Utilitários (clamp, cores, gerador aleatório)
│   │
│   ├── map.c/.h          Grade de tiles e geração do terreno
│   ├── buildings.c/.h    Catálogo de prédios e zonas (custos, energia, poluição...)
│   ├── city.c/.h         A cidade: tempo, eventos e todos os subsistemas
│   ├── tools.c/.h        Ferramentas de construção, prévia e custo
│   ├── sim.c/.h          Crescimento das zonas, estatísticas e demanda RCI
│   ├── power.c/.h        Rede elétrica
│   ├── influence.c/.h    Acesso a estrada, poluição, serviços e valor do terreno
│   ├── economy.c/.h      Dinheiro, impostos e orçamento
│   ├── savegame.c/.h     Salvar e carregar (formato binário versionado)
│   │
│   ├── camera.c/.h       Movimento, arraste, zoom e limites da câmera
│   ├── render.c/.h       Desenho do mundo (terreno, estradas, prédios, prévia)
│   ├── overlay.c/.h      Mapas de informação
│   ├── minimap.c/.h      Minimapa (também usado na prévia do menu)
│   ├── ui.c/.h           Barra superior, menu lateral e ajuda
│   ├── widgets.c/.h      Botões, seções, barras (componentes reutilizáveis)
│   ├── menu.c/.h         Menu principal e menu de pausa
│   └── notify.c/.h       Mensagens rápidas na tela
├── docs/ETAPAS.md        O que cada etapa adicionou
├── build.bat             Script de compilação para Windows
└── README.md
```

Os módulos de simulação (`map`, `buildings`, `city`, `tools`, `sim`, `power`, `influence`, `economy`, `savegame`) não desenham nada, então podem ser testados sem abrir janela. A interface só lê a cidade e devolve "ações" que o `game.c` aplica.

## Como instalar a raylib no Windows

**Opção A (recomendada): instalador oficial**

1. Baixe o instalador "raylib (Windows Installer, MinGW)" em https://www.raylib.com (botão *Download*).
2. Instale no local padrão `C:\raylib`. Ele já traz o GCC (w64devkit) em `C:\raylib\w64devkit\bin`.

**Opção B: MSYS2** (se você já usa o `C:\msys64\mingw64`)

Abra o terminal **MSYS2 MINGW64** e instale a raylib:

```bash
pacman -S mingw-w64-x86_64-raylib
```

Com o MSYS2 a raylib fica no caminho padrão do compilador, então o `build.bat` funciona sem configurar nada.

> **VS Code:** o botão "Run" da extensão C/C++ Runner compila só o arquivo aberto e não liga a raylib, então dá erro de "undefined reference". Use o `build.bat` no terminal.

## Como compilar e executar

Abra um terminal (cmd ou PowerShell) na pasta do projeto:

```bat
build.bat          :: debug, com console para ver mensagens
build.bat run      :: compila e já abre o jogo
build.bat release  :: otimizado e sem janela de console
```

O executável fica em `build\urbis.exe`. O `build.bat` compila todos os arquivos `.c` da pasta `src`, então módulos novos entram sozinhos.

Se a raylib estiver em outro lugar:

```bat
set RAYLIB_PATH=D:\libs\raylib
build.bat
```

Comando manual equivalente (num terminal bash, como o do w64devkit ou do MSYS2, onde `src/*.c` é expandido):

```bash
gcc src/*.c -o build/urbis.exe -std=c99 -Wall -Wextra -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
```

O save fica em `urbis_save.dat`, na pasta de onde o jogo foi aberto (com `build.bat run`, dentro de `build\`).

## Como jogar

1. Construa uma **usina** (carvão é mais barata; solar não polui).
2. Trace **estradas**. Toda zona precisa de uma estrada a até 3 tiles.
3. Crie **zonas** encostadas na usina, umas nas outras, ou ligadas por **linhas de energia**. Estradas não conduzem energia: para atravessar uma estrada, passe uma linha por cima dela.
4. Acompanhe a **demanda R C I** na aba *Cidade* e zoneie o que estiver em alta.
5. Afaste a **indústria** das casas (poluição) e use **parques, delegacias e escolas** para valorizar o terreno. Delegacias e escolas precisam de energia para funcionar.
6. Ajuste os **impostos**: impostos altos rendem mais, mas derrubam a demanda.

Um "!" vermelho piscando sobre um prédio ou lote significa **sem energia**.

## Controles

| Tecla / Mouse                 | Ação                                 |
|-------------------------------|--------------------------------------|
| WASD ou setas                 | Mover a câmera                       |
| Shift (segurando)             | Mover mais rápido                    |
| Botão direito ou do meio      | Arrastar o mapa / cancelar arraste   |
| Roda do mouse, `+` / `-`      | Zoom                                 |
| Home                          | Recentralizar                        |
| Clique no minimapa            | Ir até o local                       |
| Botão esquerdo                | Usar a ferramenta (clique ou arraste)|
| B                             | Ferramenta demolir                   |
| Espaço                        | Pausar / continuar                   |
| 1, 2, 3                       | Velocidade normal, rápida, ultra     |
| O                             | Alternar mapas de informação         |
| G                             | Mostrar/ocultar a grade              |
| F1                            | Ajuda                                |
| F5 / F9                       | Salvar / carregar                    |
| Esc                           | Cancelar / voltar à inspeção / menu  |

## Como expandir

- **Novo prédio:** acrescente um valor em `BuildingType` (buildings.h), uma linha na tabela de `buildings.c`, uma ferramenta em `tools.c` e um desenho em `draw_building` (render.c).
- **Novo mapa de informação:** acrescente em `OverlayType` (overlay.h) e trate em `overlay_tile_color`.
- **Balanceamento:** custos e capacidades em `buildings.c`; demanda em `sim.c` (constantes no topo); impostos em `economy.c`; velocidade do tempo em `city.c`.
- **Mudou o formato do save?** Aumente `SAVE_VERSION` em savegame.h.

## Licença

MIT. Veja [LICENSE](LICENSE).
