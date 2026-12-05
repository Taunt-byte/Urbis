# Etapas do desenvolvimento

Cada etapa acrescenta um sistema sobre a anterior, sem quebrar os módulos que já existiam. Esta lista diz o que entrou em cada uma e onde está no código, para facilitar estudar e modificar.

---

## Etapa 1: Fundação

**Arquivos:** `main.c`, `game.c/.h`, `map.c/.h`, `camera.c/.h`, `ui.c/.h`

- Janela 1280x720 redimensionável (`game_init`).
- Mapa em grade com tiles de 32 px (`map.h`: `Tile`, `Map`).
- Terreno procedural com *value noise* + fBm: água, areia, grama e floresta. A semente 65 gera litoral, lago e terra livre no centro (`map_generate_terrain`).
- Câmera 2D (`GameCamera`): WASD/setas, arrastar com o botão direito/meio, zoom centrado no cursor, limite nas bordas.
- Menu lateral básico.

**Mudança posterior:** o desenho do mapa saiu de `map.c` e foi para `render.c` (etapa 2), para `map.c` guardar só dados.

---

## Etapa 2: Construção

**Arquivos novos:** `buildings.c/.h`, `tools.c/.h`, `economy.c/.h`, `render.c/.h`, `widgets.c/.h`, `common.h`

- Catálogo em tabela (`buildings.c`): nome, tamanho, custo, manutenção, energia, poluição, serviço e cor de cada prédio e zona.
- Ferramentas com quatro formas de seleção (`ToolShape`):
  - **linha em L** para estradas e linhas de energia;
  - **retângulo** para zonas e demolição;
  - **prédio** de tamanho fixo (usinas 3x3, delegacia/escola 2x2, parque 1x1);
  - **inspeção**.
- Prévia em verde/vermelho e custo perto do cursor antes de soltar o botão.
- Validação: nada na água, nada sobre outro prédio, construir em floresta desmata (+$5).
- Estradas com conexões automáticas (*autotile*) e faixas tracejadas.
- Demolir remove prédios grandes inteiros, mesmo clicando só num tile.
- Dinheiro inicial de $20.000.

---

## Etapa 3: Tempo e crescimento

**Arquivos novos:** `city.c/.h`, `sim.c/.h`

- Data (dia/mês/ano) e 4 velocidades: pausado, normal, rápido e ultra.
- A cada dia de jogo, uma fatia das linhas do mapa é processada; o mapa inteiro passa em um mês.
- Zonas crescem em 3 níveis de densidade. Residencial: casa, sobrados, prédio. Comercial: loja, escritório, torre. Industrial: galpão, fábrica, complexo com chaminés.
- Regras: precisa de **estrada a até 3 tiles** e **energia**. Sem uma das duas por 3 meses, o prédio regride.
- Demanda R C I (`sim_compute_demand`):
  - residencial sobe quando há mais empregos que trabalhadores;
  - comercial sobe com moradores sem comércio;
  - industrial sobe com moradores sem indústria.
- Marcos de população (100, 500, 1.000, 2.500...).

---

## Etapa 4: Energia

**Arquivos novos:** `power.c/.h`

- Usina a carvão ($3.000, 500 unidades, polui) e solar ($6.000, 250 unidades, limpa).
- Linhas de energia ($5/tile). Podem passar sobre estradas e florestas.
- A energia se espalha por linhas, zonas e prédios conectados (vizinhos em cruz). Estradas não conduzem.
- Cada rede tem capacidade própria. Se o consumo passar dela, os tiles mais distantes da usina ficam sem energia.
- Alerta "!" piscando em prédios e lotes sem energia.

---

## Etapa 5: Serviços, poluição e valor do terreno

**Arquivos novos:** `influence.c/.h`

- Parque (valoriza o terreno ao redor), delegacia (segurança) e escola (educação).
- Delegacia e escola só funcionam com energia.
- Poluição: indústria (cresce com a densidade), usina a carvão e estradas.
- Valor do terreno = base + água/floresta perto + parques + serviços − poluição.
- Atratividade de cada zona (`sim_tile_desirability`): residências fogem da poluição e gostam de escola e polícia; comércio liga para o valor do terreno; indústria quase não se importa.

---

## Etapa 6: Economia

**Arquivos alterados:** `economy.c/.h`, aba *Cidade* em `ui.c`

- Impostos por zona (0% a 20%, padrão 7%). Acima de 7% a demanda cai; abaixo, sobe.
- Fechamento mensal: impostos − (estradas + energia + serviços).
- Previsão do mês corrente, relatório do último mês e histórico de 12 meses.
- Aviso quando o caixa fica negativo.

---

## Etapa 7: Informação

**Arquivos novos:** `overlay.c/.h`, `minimap.c/.h`, `notify.c/.h`

- Mapas de informação: energia, poluição, valor do terreno, segurança, educação e acesso a estrada, cada um com legenda.
- Minimapa no canto (uma textura de 1 pixel por tile). Clique ou arraste nele para mover a câmera.
- Notificações: fechamento do mês, falta de energia, dívida, marcos, erros de construção, save.

---

## Etapa 8: Menus e save

**Arquivos novos:** `menu.c/.h`, `savegame.c/.h`

- Menu principal: novo jogo com tamanho do mapa (64, 96 ou 128) e semente, com **prévia do terreno**; continuar; sair.
- Menu de pausa (Esc): continuar, salvar, carregar, menu principal, sair.
- Janela de ajuda (F1).
- Save binário próprio, com cabeçalho `URBS` e versão. Só grava os dados persistentes; o resto é recalculado ao carregar. Grava primeiro num `.tmp` para não corromper o save anterior e rejeita arquivos inválidos.

---

## Como foi validado

Sem acesso a uma janela raylib, a validação foi feita assim:

1. **Compilação** de todos os arquivos com `-std=c99 -Wall -Wextra -Wpedantic -Wshadow -Wstrict-prototypes -Wmissing-prototypes`, sem nenhum aviso, contra um cabeçalho com as mesmas assinaturas da raylib 5.5.
2. **Testes automáticos da lógica**, com AddressSanitizer e UBSan: construir pelas ferramentas, validar água e sobreposição, energia atravessando estrada, 3 anos de simulação, poluição, save/load idêntico, arquivo corrompido, demolição da usina derrubando a cidade, falta de dinheiro, efeito dos impostos e mapa 128x128.
3. **Capturas de tela** geradas por um renderizador em software que imita a raylib, com o jogo inteiro sendo controlado por cliques e arrastes simulados: menu, construção, crescimento, abas, overlays, zoom, ajuda e pausa. Esse renderizador também confere que todos os triângulos estão em sentido anti-horário, já que a raylib não desenha os que estão no sentido horário.
