/*
 * menu.c - Implementação do menu principal e do menu de pausa
 */
#include "menu.h"
#include "widgets.h"
#include "common.h"

#include <time.h>

static const int  MAP_SIZES[MENU_SIZE_OPTIONS]  = { 64, 96, 128 };
static const char *SIZE_NAMES[MENU_SIZE_OPTIONS] = { "Pequeno", "Médio", "Grande" };

int menu_map_size(int index)
{
    return MAP_SIZES[clampi(index, 0, MENU_SIZE_OPTIONS - 1)];
}

static void rebuild_preview(MainMenu *menu)
{
    if (menu->previewReady) {
        minimap_free(&menu->preview);
        map_free(&menu->previewMap);
        menu->previewReady = false;
    }
    int size = menu_map_size(menu->sizeIndex);
    if (!map_init(&menu->previewMap, size, size, menu->seed)) return;
    if (!minimap_init(&menu->preview, &menu->previewMap)) {
        map_free(&menu->previewMap);
        return;
    }
    menu->previewReady = true;
}

void menu_main_init(MainMenu *menu, unsigned int seed, bool hasSave)
{
    menu->sizeIndex = 0;
    menu->seed = seed;
    menu->hasSave = hasSave;
    menu->previewReady = false;
    rebuild_preview(menu);
}

void menu_main_free(MainMenu *menu)
{
    if (!menu->previewReady) return;
    minimap_free(&menu->preview);
    map_free(&menu->previewMap);
    menu->previewReady = false;
}

static unsigned int random_seed(unsigned int previous)
{
    unsigned int state = (unsigned int)time(NULL) ^ (previous * 2654435761U);
    return (rng_next(&state) % 999999U) + 1U;
}

MenuAction menu_main_draw(MainMenu *menu)
{
    MenuAction action = MENU_ACTION_NONE;
    const float sw = (float)GetScreenWidth(), sh = (float)GetScreenHeight();

    ClearBackground((Color){ 18, 22, 28, 255 });

    /* Faixa decorativa com "prédios" */
    for (int i = 0; i < 40; i++) {
        int h = 40 + (int)((i * 7919) % 120);
        int w = 26 + (i * 31) % 22;
        int x = (int)((float)i * sw / 40.0f);
        DrawRectangle(x, (int)sh - h, w, h, (Color){ 30, 36, 46, 255 });
    }

    /* Coluna esquerda: título e botões */
    const float left = sw * 0.5f - 420.0f;
    DrawText("URBIS", (int)left, (int)(sh * 0.16f), 84, THEME_TEXT);
    DrawText("Construa e administre a sua cidade", (int)left + 4, (int)(sh * 0.16f) + 90, 18, THEME_TEXT_MUTED);

    float by = sh * 0.16f + 150.0f;
    if (widget_button((Rectangle){ left, by, 280, 44 }, "Novo jogo", false, true)) action = MENU_ACTION_NEW_GAME;
    if (widget_button((Rectangle){ left, by + 56, 280, 44 }, "Continuar (último save)", false, menu->hasSave)) action = MENU_ACTION_LOAD;
    if (widget_button((Rectangle){ left, by + 112, 280, 44 }, "Sair", false, true)) action = MENU_ACTION_QUIT;

    /* Coluna direita: opções do novo mapa e prévia */
    const float right = sw * 0.5f + 40.0f;
    float y = sh * 0.16f + 10.0f;
    DrawText("NOVO MAPA", (int)right, (int)y, 16, THEME_ACCENT);
    y += 28;

    for (int i = 0; i < MENU_SIZE_OPTIONS; i++) {
        Rectangle r = { right + (float)i * 128.0f, y, 122, 30 };
        const char *label = TextFormat("%s %d", SIZE_NAMES[i], MAP_SIZES[i]);
        if (widget_button(r, label, menu->sizeIndex == i, true) && menu->sizeIndex != i) {
            menu->sizeIndex = i;
            rebuild_preview(menu);
        }
    }
    y += 42;

    DrawText(TextFormat("Semente: %u", menu->seed), (int)right, (int)y + 7, 18, THEME_TEXT);
    if (widget_button((Rectangle){ right + 250, y, 128, 30 }, "Sortear", false, true)) {
        menu->seed = random_seed(menu->seed);
        rebuild_preview(menu);
    }
    y += 44;

    Rectangle previewRect = { right, y, 378, 260 };
    float side = previewRect.height;
    Rectangle dst = { previewRect.x + (previewRect.width - side) * 0.5f, previewRect.y, side, side };
    if (menu->previewReady) minimap_draw(&menu->preview, &menu->previewMap, dst, NULL);

    DrawText("v1.0  -  C99 + raylib", 12, (int)sh - 22, 12, THEME_TEXT_MUTED);
    return action;
}

MenuAction menu_pause_draw(bool hasSave)
{
    MenuAction action = MENU_ACTION_NONE;
    const float sw = (float)GetScreenWidth(), sh = (float)GetScreenHeight();

    DrawRectangle(0, 0, (int)sw, (int)sh, Fade(BLACK, 0.55f));

    Rectangle box = { sw * 0.5f - 160.0f, sh * 0.5f - 170.0f, 320.0f, 340.0f };
    DrawRectangleRec(box, THEME_PANEL_BG);
    DrawRectangleLinesEx(box, 2.0f, THEME_BORDER);
    widget_text_centered("Pausado", (Rectangle){ box.x, box.y + 14, box.width, 32 }, 28, THEME_TEXT);

    float x = box.x + 30.0f, y = box.y + 70.0f, w = box.width - 60.0f;
    if (widget_button((Rectangle){ x, y,       w, 40 }, "Continuar",          false, true))    action = MENU_ACTION_RESUME;
    if (widget_button((Rectangle){ x, y + 50,  w, 40 }, "Salvar (F5)",        false, true))    action = MENU_ACTION_SAVE;
    if (widget_button((Rectangle){ x, y + 100, w, 40 }, "Carregar (F9)",      false, hasSave)) action = MENU_ACTION_LOAD;
    if (widget_button((Rectangle){ x, y + 150, w, 40 }, "Menu principal",     false, true))    action = MENU_ACTION_MAIN_MENU;
    if (widget_button((Rectangle){ x, y + 200, w, 40 }, "Sair do jogo",       false, true))    action = MENU_ACTION_QUIT;

    return action;
}
