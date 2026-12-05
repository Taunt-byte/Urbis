/*
 * ui.h - Interface durante o jogo (barra superior e menu lateral)
 *
 * A interface não altera o jogo diretamente: ela devolve uma lista de
 * ações (UIActions) que o módulo game aplica depois de desenhar.
 * Assim a UI só lê a cidade e fica fácil de manter.
 */
#ifndef UI_H
#define UI_H

#include <stdbool.h>
#include "raylib.h"
#include "city.h"
#include "tools.h"
#include "overlay.h"

#define UI_PANEL_WIDTH    272
#define UI_TOPBAR_HEIGHT  44
#define UI_MAX_ACTIONS    8

typedef enum UITab {
    UI_TAB_BUILD = 0,
    UI_TAB_CITY,
    UI_TAB_MAPS,
    UI_TAB_COUNT
} UITab;

typedef enum UIActionType {
    UI_ACTION_NONE = 0,
    UI_ACTION_SELECT_TOOL,    /* a = ToolType */
    UI_ACTION_SET_SPEED,      /* a = SimSpeed */
    UI_ACTION_SET_OVERLAY,    /* a = OverlayType */
    UI_ACTION_CHANGE_TAX,     /* a = ZoneType, b = variação */
    UI_ACTION_TOGGLE_GRID,
    UI_ACTION_OPEN_MENU,
    UI_ACTION_TOGGLE_HELP
} UIActionType;

typedef struct UIAction {
    UIActionType type;
    int a;
    int b;
} UIAction;

typedef struct UIActions {
    UIAction items[UI_MAX_ACTIONS];
    int      count;
} UIActions;

typedef struct UIState {
    UITab tab;
} UIState;

/* O que a interface precisa ler para se desenhar */
typedef struct UIContext {
    const City      *city;
    const ToolState *tools;
    OverlayType      overlay;
    bool             showGrid;
    bool             hasHovered;
    TileCoord        hovered;
} UIContext;

void ui_init(UIState *ui);

/* Desenha barra, painel e dica da ferramenta; preenche "actions" com os cliques */
void ui_draw(UIState *ui, const UIContext *ctx, UIActions *actions);
/* Janela de ajuda (F1) sobre a área do mapa */
void ui_draw_help(Rectangle area, UIActions *actions);

Rectangle ui_panel_rect(void);
Rectangle ui_topbar_rect(void);
Rectangle ui_map_viewport(void);
bool      ui_point_over_ui(Vector2 point);

#endif /* UI_H */
