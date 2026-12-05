/*
 * game.h - Módulo principal do jogo
 *
 * Controla as telas (menu principal / jogando), a entrada de teclado e
 * mouse e junta os módulos: cidade, câmera, ferramentas, interface,
 * minimapa, notificações e save.
 */
#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include "raylib.h"
#include "city.h"
#include "camera.h"
#include "tools.h"
#include "ui.h"
#include "menu.h"
#include "minimap.h"
#include "notify.h"
#include "overlay.h"

#define GAME_TITLE          "Urbis - City Builder"
#define GAME_SCREEN_WIDTH   1280
#define GAME_SCREEN_HEIGHT  720
#define GAME_MIN_WIDTH      1024
#define GAME_MIN_HEIGHT     700
#define GAME_TARGET_FPS     60
#define GAME_DEFAULT_SEED   65U   /* semente com litoral, lago e terra livre no centro */

typedef enum GameScreen {
    SCREEN_MAIN_MENU = 0,
    SCREEN_PLAYING
} GameScreen;

typedef struct Game {
    GameScreen screen;
    bool       quitRequested;

    /* Menu principal */
    MainMenu   mainMenu;

    /* Partida em andamento (válido quando cityLoaded == true) */
    City       city;
    bool       cityLoaded;
    GameCamera camera;
    ToolState  tools;
    Minimap    minimap;
    UIState    ui;

    Notifier    notifier;
    OverlayType overlay;
    bool        showGrid;
    bool        pauseMenuOpen;
    bool        helpOpen;
    TileCoord   hoveredTile;
    bool        hasHoveredTile;
    float       minimapTimer;
} Game;

bool game_init(Game *game);
void game_update(Game *game, float dt);
void game_draw(Game *game);
bool game_should_close(const Game *game);
void game_shutdown(Game *game);

#endif /* GAME_H */
