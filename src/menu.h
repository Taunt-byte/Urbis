/*
 * menu.h - Menu principal e menu de pausa
 */
#ifndef MENU_H
#define MENU_H

#include <stdbool.h>
#include "raylib.h"
#include "map.h"
#include "minimap.h"

typedef enum MenuAction {
    MENU_ACTION_NONE = 0,
    MENU_ACTION_NEW_GAME,
    MENU_ACTION_LOAD,
    MENU_ACTION_QUIT,
    MENU_ACTION_RESUME,
    MENU_ACTION_SAVE,
    MENU_ACTION_MAIN_MENU
} MenuAction;

#define MENU_SIZE_OPTIONS 3

typedef struct MainMenu {
    int          sizeIndex;     /* índice em menu_map_size() */
    unsigned int seed;
    Map          previewMap;    /* mapa só de terreno para a prévia */
    Minimap      preview;
    bool         previewReady;
    bool         hasSave;
} MainMenu;

void menu_main_init(MainMenu *menu, unsigned int seed, bool hasSave);
void menu_main_free(MainMenu *menu);
MenuAction menu_main_draw(MainMenu *menu);

MenuAction menu_pause_draw(bool hasSave);

int menu_map_size(int index);

#endif /* MENU_H */
