/*
 * game.c - Implementação do módulo principal do jogo
 */
#include "game.h"
#include "render.h"
#include "savegame.h"
#include "widgets.h"

#include <string.h>

#define MINIMAP_REFRESH_SECONDS 0.5f

static const Color BACKGROUND_COLOR = { 20, 24, 30, 255 };

/* ------------------------------------------------------------------ */
/* Partida: abrir e fechar                                            */
/* ------------------------------------------------------------------ */
static void session_close(Game *game)
{
    if (!game->cityLoaded) return;
    minimap_free(&game->minimap);
    tool_free(&game->tools);
    city_free(&game->city);
    game->cityLoaded = false;
}

/* Assume a cidade já preenchida em game->city e prepara o resto da sessão */
static bool session_start(Game *game)
{
    if (!tool_init(&game->tools, game->city.map.width, game->city.map.height)) {
        city_free(&game->city);
        return false;
    }
    if (!minimap_init(&game->minimap, &game->city.map)) {
        tool_free(&game->tools);
        city_free(&game->city);
        return false;
    }

    game->cityLoaded = true;
    ui_init(&game->ui);
    cam_init(&game->camera, ui_map_viewport(), map_world_size(&game->city.map));
    game->overlay = OVERLAY_NONE;
    game->pauseMenuOpen = false;
    game->helpOpen = false;
    game->hasHoveredTile = false;
    game->minimapTimer = 0.0f;
    game->screen = SCREEN_PLAYING;
    return true;
}

static void start_new_game(Game *game)
{
    session_close(game);
    int size = menu_map_size(game->mainMenu.sizeIndex);
    if (!city_init(&game->city, size, size, game->mainMenu.seed) || !session_start(game)) {
        notify_push(&game->notifier, NOTIFY_ERROR, "Não foi possível criar o mapa");
        return;
    }
    menu_main_free(&game->mainMenu);
    notify_push(&game->notifier, NOTIFY_INFO, "Comece por uma usina, estradas e zonas. F1 mostra a ajuda.");
}

static void load_game(Game *game)
{
    City loaded;
    if (!savegame_load(SAVE_FILE_NAME, &loaded)) {
        notify_push(&game->notifier, NOTIFY_ERROR, "Não foi possível carregar o save");
        return;
    }
    session_close(game);
    game->city = loaded;
    if (!session_start(game)) {
        notify_push(&game->notifier, NOTIFY_ERROR, "Memória insuficiente para carregar");
        return;
    }
    menu_main_free(&game->mainMenu);
    notify_push(&game->notifier, NOTIFY_SUCCESS, "Jogo carregado");
}

static void save_game(Game *game)
{
    if (!game->cityLoaded) return;
    if (savegame_save(&game->city, SAVE_FILE_NAME)) notify_push(&game->notifier, NOTIFY_SUCCESS, "Jogo salvo em %s", SAVE_FILE_NAME);
    else notify_push(&game->notifier, NOTIFY_ERROR, "Erro ao salvar o jogo");
}

static void go_to_main_menu(Game *game)
{
    session_close(game);
    menu_main_init(&game->mainMenu, GAME_DEFAULT_SEED, savegame_exists(SAVE_FILE_NAME));
    game->screen = SCREEN_MAIN_MENU;
}

/* ------------------------------------------------------------------ */
/* Ciclo de vida                                                      */
/* ------------------------------------------------------------------ */
bool game_init(Game *game)
{
    memset(game, 0, sizeof(*game));

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(GAME_SCREEN_WIDTH, GAME_SCREEN_HEIGHT, GAME_TITLE);
    if (!IsWindowReady()) return false;

    SetWindowMinSize(GAME_MIN_WIDTH, GAME_MIN_HEIGHT);
    SetTargetFPS(GAME_TARGET_FPS);
    SetExitKey(KEY_NULL);   /* Esc abre o menu em vez de fechar o jogo */

    notify_init(&game->notifier);
    game->showGrid = true;
    go_to_main_menu(game);
    return true;
}

void game_shutdown(Game *game)
{
    session_close(game);
    menu_main_free(&game->mainMenu);
    CloseWindow();
}

bool game_should_close(const Game *game)
{
    return game->quitRequested || WindowShouldClose();
}

/* ------------------------------------------------------------------ */
/* Atualização                                                        */
/* ------------------------------------------------------------------ */
static void select_tool(Game *game, ToolType tool)
{
    tool_select(&game->tools, tool);
    game->ui.tab = UI_TAB_BUILD;
}

static void set_overlay(Game *game, OverlayType overlay)
{
    game->overlay = overlay;
    minimap_refresh(&game->minimap, &game->city.map, game->overlay);
}

static void handle_tool_result(Game *game, ToolResult result)
{
    switch (result) {
        case TOOL_RESULT_NO_MONEY:
            notify_push(&game->notifier, NOTIFY_ERROR, "Dinheiro insuficiente ($ %d)", game->tools.previewCost);
            break;
        case TOOL_RESULT_INVALID:
            if (game->tools.active != TOOL_DEMOLISH) notify_push(&game->notifier, NOTIFY_WARNING, "Não é possível construir aqui");
            break;
        case TOOL_RESULT_DONE:
            game->minimapTimer = MINIMAP_REFRESH_SECONDS; /* atualiza o minimapa logo */
            break;
        case TOOL_RESULT_SELECTED:
        case TOOL_RESULT_NONE:
            break;
    }
}

static void handle_city_events(Game *game, unsigned int events)
{
    City *city = &game->city;
    if (events & CITY_EVENT_MILESTONE) {
        notify_push(&game->notifier, NOTIFY_SUCCESS, "Marco atingido: %d moradores!", city_milestone_value(city->milestoneIndex - 1));
    }
    if (events & CITY_EVENT_NEW_MONTH) {
        const MonthlyReport *r = &city->economy.lastReport;
        notify_push(&game->notifier, r->balance >= 0 ? NOTIFY_INFO : NOTIFY_WARNING,
                    "%s %d: saldo do mês %+d", city_month_name(city->date.month), city->date.year, r->balance);
    }
    if (events & CITY_EVENT_NO_POWER) {
        notify_push(&game->notifier, NOTIFY_WARNING, "%d prédios sem energia", city->power.unpoweredBuildings);
    }
    if (events & CITY_EVENT_DEBT) {
        notify_push(&game->notifier, NOTIFY_ERROR, "A prefeitura está devendo! Aumente impostos ou corte gastos.");
    }
}

static void handle_keyboard(Game *game)
{
    if (IsKeyPressed(KEY_F1)) game->helpOpen = !game->helpOpen;
    if (IsKeyPressed(KEY_F5)) save_game(game);
    if (IsKeyPressed(KEY_F9)) {
        load_game(game);
        return;
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        if (game->tools.dragging) tool_cancel(&game->tools);
        else if (game->helpOpen) game->helpOpen = false;
        else if (game->tools.active != TOOL_INSPECT) select_tool(game, TOOL_INSPECT);
        else game->pauseMenuOpen = true;
    }

    if (IsKeyPressed(KEY_SPACE)) {
        game->city.speed = game->city.speed == SPEED_PAUSED ? SPEED_NORMAL : SPEED_PAUSED;
    }
    if (IsKeyPressed(KEY_ONE))   game->city.speed = SPEED_NORMAL;
    if (IsKeyPressed(KEY_TWO))   game->city.speed = SPEED_FAST;
    if (IsKeyPressed(KEY_THREE)) game->city.speed = SPEED_ULTRA;
    if (IsKeyPressed(KEY_G))     game->showGrid = !game->showGrid;
    if (IsKeyPressed(KEY_O))     set_overlay(game, (OverlayType)((game->overlay + 1) % OVERLAY_COUNT));
    if (IsKeyPressed(KEY_B))     select_tool(game, TOOL_DEMOLISH);
}

void game_update(Game *game, float dt)
{
    notify_update(&game->notifier, dt);
    if (game->screen != SCREEN_PLAYING || !game->cityLoaded) return;

    if (IsWindowResized()) cam_set_viewport(&game->camera, ui_map_viewport());

    /* Com o menu de pausa aberto, nada do mundo é atualizado */
    if (game->pauseMenuOpen) {
        if (IsKeyPressed(KEY_ESCAPE)) game->pauseMenuOpen = false;
        return;
    }

    handle_keyboard(game);
    if (game->screen != SCREEN_PLAYING || game->pauseMenuOpen) return;

    Vector2 mouse = GetMousePosition();
    Rectangle viewport = ui_map_viewport();
    Rectangle mini = minimap_screen_rect(viewport);
    bool overMinimap = CheckCollisionPointRec(mouse, mini);
    bool mouseOnMap = !game->helpOpen && !ui_point_over_ui(mouse) && !overMinimap && CheckCollisionPointRec(mouse, viewport);

    /* Clique (ou arraste) no minimapa move a câmera */
    if (overMinimap && !game->helpOpen && IsMouseButtonDown(MOUSE_BUTTON_LEFT) && !game->tools.dragging) {
        cam_center_on(&game->camera, minimap_to_world(&game->city.map, mini, mouse));
    }

    cam_update(&game->camera, dt, mouseOnMap);

    game->hasHoveredTile = false;
    if (mouseOnMap) {
        Vector2 world = cam_screen_to_world(&game->camera, mouse);
        game->hasHoveredTile = map_world_to_tile(&game->city.map, world, &game->hoveredTile);
    }

    if (!game->helpOpen) {
        ToolResult result = tool_update(&game->tools, &game->city, mouseOnMap, game->hasHoveredTile, game->hoveredTile);
        handle_tool_result(game, result);
    }

    handle_city_events(game, city_update(&game->city, dt));

    game->minimapTimer += dt;
    if (game->minimapTimer >= MINIMAP_REFRESH_SECONDS) {
        game->minimapTimer = 0.0f;
        minimap_refresh(&game->minimap, &game->city.map, game->overlay);
    }
}

/* ------------------------------------------------------------------ */
/* Ações vindas da interface e dos menus                              */
/* ------------------------------------------------------------------ */
static void apply_ui_actions(Game *game, const UIActions *actions)
{
    for (int i = 0; i < actions->count; i++) {
        const UIAction *a = &actions->items[i];
        switch (a->type) {
            case UI_ACTION_SELECT_TOOL: select_tool(game, (ToolType)a->a); break;
            case UI_ACTION_SET_SPEED:   game->city.speed = (SimSpeed)a->a; break;
            case UI_ACTION_SET_OVERLAY: set_overlay(game, (OverlayType)a->a); break;
            case UI_ACTION_CHANGE_TAX:
                economy_change_tax(&game->city.economy, (ZoneType)a->a, a->b);
                sim_compute_demand(&game->city.stats, game->city.economy.taxRate, &game->city.demand);
                break;
            case UI_ACTION_TOGGLE_GRID: game->showGrid = !game->showGrid; break;
            case UI_ACTION_OPEN_MENU:   game->pauseMenuOpen = true; break;
            case UI_ACTION_TOGGLE_HELP: game->helpOpen = !game->helpOpen; break;
            case UI_ACTION_NONE: break;
        }
    }
}

static void apply_menu_action(Game *game, MenuAction action)
{
    switch (action) {
        case MENU_ACTION_NEW_GAME:  start_new_game(game); break;
        case MENU_ACTION_LOAD:      load_game(game); break;
        case MENU_ACTION_QUIT:      game->quitRequested = true; break;
        case MENU_ACTION_RESUME:    game->pauseMenuOpen = false; break;
        case MENU_ACTION_SAVE:      save_game(game); game->pauseMenuOpen = false; break;
        case MENU_ACTION_MAIN_MENU: go_to_main_menu(game); break;
        case MENU_ACTION_NONE:      break;
    }
}

/* ------------------------------------------------------------------ */
/* Desenho                                                            */
/* ------------------------------------------------------------------ */
static void draw_playing(Game *game, UIActions *uiActions, MenuAction *menuAction)
{
    City *city = &game->city;
    float zoom = cam_get_zoom(&game->camera);
    Rectangle visible = cam_visible_world(&game->camera);
    Rectangle viewport = ui_map_viewport();

    ClearBackground(BACKGROUND_COLOR);

    cam_begin(&game->camera);
    RenderParams params = {
        .visibleWorld = visible,
        .zoom = zoom,
        .showGrid = game->showGrid,
        .overlay = game->overlay,
        .tools = &game->tools,
        .hovered = game->hoveredTile,
        .hasHovered = game->hasHoveredTile,
        .time = GetTime(),
    };
    render_world(city, &params);
    cam_end();

    if (game->overlay != OVERLAY_NONE) {
        const char *label = TextFormat("Mapa: %s", overlay_name(game->overlay));
        DrawRectangle((int)viewport.x + 10, (int)viewport.y + 10, MeasureText(label, 16) + 16, 26, Fade(THEME_PANEL_DARK, 0.9f));
        DrawText(label, (int)viewport.x + 18, (int)viewport.y + 15, 16, THEME_TEXT);
    }

    minimap_draw(&game->minimap, &city->map, minimap_screen_rect(viewport), &visible);

    UIContext ctx = {
        .city = city,
        .tools = &game->tools,
        .overlay = game->overlay,
        .showGrid = game->showGrid,
        .hasHovered = game->hasHoveredTile,
        .hovered = game->hoveredTile,
    };
    ui_draw(&game->ui, &ctx, uiActions);

    if (city->speed == SPEED_PAUSED && !game->pauseMenuOpen) {
        widget_text_centered("PAUSADO  (Espaço para continuar)",
                             (Rectangle){ viewport.x, viewport.y + 12, viewport.width, 20 }, 18, THEME_ACCENT);
    }

    notify_draw(&game->notifier, (Rectangle){ viewport.x, viewport.y + 30, viewport.width - 0, viewport.height });

    if (game->helpOpen) ui_draw_help(viewport, uiActions);
    if (game->pauseMenuOpen) {
        uiActions->count = 0;   /* com o menu aberto, só ele recebe cliques */
        *menuAction = menu_pause_draw(savegame_exists(SAVE_FILE_NAME));
    }
}

void game_draw(Game *game)
{
    UIActions uiActions = { .count = 0 };
    MenuAction menuAction = MENU_ACTION_NONE;

    BeginDrawing();
    if (game->screen == SCREEN_MAIN_MENU) {
        menuAction = menu_main_draw(&game->mainMenu);
        notify_draw(&game->notifier, (Rectangle){ 0, 0, (float)GetScreenWidth(), (float)GetScreenHeight() });
    } else {
        draw_playing(game, &uiActions, &menuAction);
    }
    EndDrawing();

    /* As ações só são aplicadas depois do quadro desenhado */
    if (game->screen == SCREEN_PLAYING) apply_ui_actions(game, &uiActions);
    apply_menu_action(game, menuAction);
}
