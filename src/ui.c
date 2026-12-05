/*
 * ui.c - Implementação da interface durante o jogo
 */
#include "ui.h"
#include "widgets.h"
#include "common.h"

#include <stdio.h>

#define PAD          16
#define CONTENT_W    (UI_PANEL_WIDTH - 2 * PAD)
#define CONTENT_TOP  98
#define VALUE_COL    128

static const char *TAB_NAMES[UI_TAB_COUNT] = { "Construir", "Cidade", "Mapas" };
static const char *SPEED_LABELS[SPEED_COUNT] = { "||", ">", ">>", ">>>" };

/* ------------------------------------------------------------------ */
/* Áreas da tela                                                      */
/* ------------------------------------------------------------------ */
Rectangle ui_panel_rect(void)
{
    return (Rectangle){ 0.0f, 0.0f, (float)UI_PANEL_WIDTH, (float)GetScreenHeight() };
}

Rectangle ui_topbar_rect(void)
{
    return (Rectangle){ (float)UI_PANEL_WIDTH, 0.0f, (float)(GetScreenWidth() - UI_PANEL_WIDTH), (float)UI_TOPBAR_HEIGHT };
}

Rectangle ui_map_viewport(void)
{
    return (Rectangle){
        (float)UI_PANEL_WIDTH, (float)UI_TOPBAR_HEIGHT,
        (float)(GetScreenWidth() - UI_PANEL_WIDTH), (float)(GetScreenHeight() - UI_TOPBAR_HEIGHT)
    };
}

bool ui_point_over_ui(Vector2 point)
{
    return CheckCollisionPointRec(point, ui_panel_rect()) || CheckCollisionPointRec(point, ui_topbar_rect());
}

void ui_init(UIState *ui)
{
    ui->tab = UI_TAB_BUILD;
}

static void push_action(UIActions *actions, UIActionType type, int a, int b)
{
    if (actions->count >= UI_MAX_ACTIONS) return;
    actions->items[actions->count++] = (UIAction){ type, a, b };
}

static Color tool_swatch(ToolType type)
{
    const ToolDef *def = tool_def(type);
    if (def->zone != ZONE_NONE) return zone_def(def->zone)->color;
    if (def->building != BUILDING_NONE) return building_def(def->building)->color;
    if (type == TOOL_POWER_LINE) return (Color){ 200, 150, 90, 255 };
    if (type == TOOL_DEMOLISH)   return THEME_BAD;
    return THEME_TEXT;
}

/* ------------------------------------------------------------------ */
/* Barra superior                                                     */
/* ------------------------------------------------------------------ */
static void draw_topbar(const UIContext *ctx, UIActions *actions)
{
    const City *city = ctx->city;
    Rectangle bar = ui_topbar_rect();
    char money[32], pop[32];

    DrawRectangleRec(bar, THEME_PANEL_DARK);
    DrawLine((int)bar.x, (int)(bar.y + bar.height - 1), (int)(bar.x + bar.width), (int)(bar.y + bar.height - 1), THEME_BORDER);

    int x = (int)bar.x + 16;
    int y = (int)bar.y + 12;

    widget_format_money(city->economy.money, money, sizeof(money));
    const char *moneyText = TextFormat("$ %s", money);
    DrawText(moneyText, x, y - 1, 22, city->economy.money < 0 ? THEME_BAD : THEME_GOOD);
    x += MeasureText(moneyText, 22) + 28;

    widget_format_money(city->stats.population, pop, sizeof(pop));
    const char *popText = TextFormat("Pop. %s", pop);
    DrawText(popText, x, y + 1, 18, THEME_TEXT);
    x += MeasureText(popText, 18) + 28;

    const char *dateText = TextFormat("%s %d", city_month_name(city->date.month), city->date.year);
    DrawText(dateText, x, y + 1, 18, THEME_TEXT);
    x += MeasureText(dateText, 18) + 28;

    bool powerOk = city->power.demand <= city->power.supply && city->power.unpoweredBuildings == 0;
    const char *powerText = TextFormat("Energia %d/%d", city->power.consumed, city->power.supply);
    DrawText(powerText, x, y + 3, 14, powerOk ? THEME_TEXT_MUTED : THEME_BAD);

    /* Botões à direita: velocidades, ajuda, menu */
    float right = bar.x + bar.width - 12.0f;
    Rectangle menuBtn = { right - 70.0f, bar.y + 8.0f, 70.0f, 28.0f };
    Rectangle helpBtn = { menuBtn.x - 36.0f, bar.y + 8.0f, 30.0f, 28.0f };
    if (widget_button(menuBtn, "Menu", false, true)) push_action(actions, UI_ACTION_OPEN_MENU, 0, 0);
    if (widget_button(helpBtn, "?", false, true))    push_action(actions, UI_ACTION_TOGGLE_HELP, 0, 0);

    float sx = helpBtn.x - 14.0f - (float)SPEED_COUNT * 42.0f;
    for (int s = 0; s < SPEED_COUNT; s++) {
        Rectangle b = { sx + (float)s * 42.0f, bar.y + 8.0f, 38.0f, 28.0f };
        if (widget_button(b, SPEED_LABELS[s], city->speed == (SimSpeed)s, true)) {
            push_action(actions, UI_ACTION_SET_SPEED, s, 0);
        }
    }
}

/* ------------------------------------------------------------------ */
/* Aba Construir                                                      */
/* ------------------------------------------------------------------ */
static int draw_tool_info(const UIContext *ctx, int y)
{
    char buf[32];
    ToolType type = ctx->tools->active;
    const ToolDef *def = tool_def(type);

    y = widget_section("FERRAMENTA", PAD, y, CONTENT_W);
    DrawText(def->name, PAD, y, 18, THEME_TEXT);
    y += 22;
    DrawText(def->description, PAD, y, 12, THEME_TEXT_MUTED);
    y += 20;

    int cost = tool_unit_cost(type);
    if (def->shape == SHAPE_FOOTPRINT) {
        const BuildingDef *b = building_def(def->building);
        y = widget_label_value("Custo", TextFormat("$ %s", widget_format_money(cost, buf, sizeof(buf))), PAD, y, VALUE_COL, THEME_TEXT);
        y = widget_label_value("Manutenção", TextFormat("$ %d/mês", b->upkeep), PAD, y, VALUE_COL, THEME_TEXT);
        if (b->powerProduction > 0) y = widget_label_value("Energia", TextFormat("+%d", b->powerProduction), PAD, y, VALUE_COL, THEME_GOOD);
        else y = widget_label_value("Tamanho", TextFormat("%dx%d", b->width, b->height), PAD, y, VALUE_COL, THEME_TEXT);
    } else if (cost > 0) {
        y = widget_label_value("Custo", TextFormat("$ %d por tile", cost), PAD, y, VALUE_COL, THEME_TEXT);
    }
    return y + 6;
}

static int draw_tile_info(const UIContext *ctx, int y)
{
    const ToolState *tools = ctx->tools;
    TileCoord c;
    if (tools->active == TOOL_INSPECT && tools->hasInspected) c = tools->inspected;
    else if (ctx->hasHovered) c = ctx->hovered;
    else {
        y = widget_section("TILE", PAD, y, CONTENT_W);
        DrawText("Passe o mouse sobre o mapa", PAD, y, 14, THEME_TEXT_MUTED);
        return y + 20;
    }

    const Map *map = &ctx->city->map;
    const Tile *tile = map_get_tile_const(map, c.x, c.y);
    if (tile == NULL) return y;

    y = widget_section(TextFormat("TILE %d, %d", c.x, c.y), PAD, y, CONTENT_W);
    y = widget_label_value("Terreno", map_terrain_name(tile->terrain), PAD, y, VALUE_COL, THEME_TEXT);

    const char *what = "Vazio";
    if (tile->zone != ZONE_NONE) {
        what = tile->density == 0 ? TextFormat("%s (lote)", zone_def(tile->zone)->name)
                                  : TextFormat("%s nv.%d", zone_def(tile->zone)->name, tile->density);
    } else if (tile->building != BUILDING_NONE) {
        what = building_def(tile->building)->name;
    } else if (tile->flags & TILE_FLAG_POWER_LINE) {
        what = "Linha de energia";
    }
    y = widget_label_value("Ocupação", what, PAD, y, VALUE_COL, THEME_TEXT);

    if (tile->zone != ZONE_NONE) {
        const ZoneDef *z = zone_def(tile->zone);
        int cap = z->capacity[tile->density];
        y = widget_label_value(tile->zone == ZONE_RESIDENTIAL ? "Moradores" : "Empregos", TextFormat("%d", cap), PAD, y, VALUE_COL, THEME_TEXT);
    }

    bool powered = (tile->flags & TILE_FLAG_POWERED) != 0;
    bool road = (tile->flags & TILE_FLAG_ROAD_ACCESS) != 0;
    y = widget_label_value("Energia", powered ? "Sim" : "Não", PAD, y, VALUE_COL, powered ? THEME_GOOD : THEME_BAD);
    y = widget_label_value("Estrada perto", road ? "Sim" : "Não", PAD, y, VALUE_COL, road ? THEME_GOOD : THEME_BAD);
    y = widget_label_value("Poluição", TextFormat("%d%%", tile->pollution * 100 / 255), PAD, y, VALUE_COL, THEME_TEXT);
    y = widget_label_value("Valor terreno", TextFormat("%d%%", tile->landValue * 100 / 255), PAD, y, VALUE_COL, THEME_TEXT);
    return y;
}

static void draw_tab_build(const UIContext *ctx, UIActions *actions)
{
    const float btnW = (CONTENT_W - 6) / 2.0f, btnH = 28.0f;
    int y = CONTENT_TOP;

    for (int i = 0; i < TOOL_COUNT; i++) {
        Rectangle r = { (float)PAD + (float)(i % 2) * (btnW + 6.0f), (float)y + (float)(i / 2) * (btnH + 5.0f), btnW, btnH };
        if (widget_button_swatch(r, tool_def((ToolType)i)->name, tool_swatch((ToolType)i), ctx->tools->active == (ToolType)i)) {
            push_action(actions, UI_ACTION_SELECT_TOOL, i, 0);
        }
    }
    y += ((TOOL_COUNT + 1) / 2) * (int)(btnH + 5.0f) + 8;

    y = draw_tool_info(ctx, y);
    draw_tile_info(ctx, y);
}

/* ------------------------------------------------------------------ */
/* Aba Cidade                                                         */
/* ------------------------------------------------------------------ */
static Color balance_color(int value)
{
    return value >= 0 ? THEME_GOOD : THEME_BAD;
}

static void draw_tab_city(const UIContext *ctx, UIActions *actions)
{
    const City *city = ctx->city;
    const Economy *eco = &city->economy;
    const MonthlyReport *last = &eco->lastReport;
    MonthlyReport estimate;
    char buf[32];
    int y = CONTENT_TOP;

    economy_estimate(eco, &city->map, &city->stats, &estimate);

    y = widget_section("CAIXA", PAD, y, CONTENT_W);
    y = widget_label_value("Dinheiro", TextFormat("$ %s", widget_format_money(eco->money, buf, sizeof(buf))), PAD, y, VALUE_COL,
                           eco->money < 0 ? THEME_BAD : THEME_TEXT);
    y = widget_label_value("Previsão/mês", TextFormat("%+d", estimate.balance), PAD, y, VALUE_COL, balance_color(estimate.balance));
    y += 6;

    y = widget_section("IMPOSTOS", PAD, y, CONTENT_W);
    for (int z = ZONE_RESIDENTIAL; z < ZONE_COUNT; z++) {
        const ZoneDef *zd = zone_def((ZoneType)z);
        DrawRectangle(PAD, y + 3, 8, 14, zd->color);
        DrawText(zd->name, PAD + 14, y + 2, 14, THEME_TEXT_MUTED);
        DrawText(TextFormat("%d%%", eco->taxRate[z]), PAD + 120, y + 2, 16, THEME_TEXT);
        if (widget_button((Rectangle){ (float)(PAD + 170), (float)y, 34, 22 }, "-", false, eco->taxRate[z] > ECONOMY_MIN_TAX)) {
            push_action(actions, UI_ACTION_CHANGE_TAX, z, -1);
        }
        if (widget_button((Rectangle){ (float)(PAD + 206), (float)y, 34, 22 }, "+", false, eco->taxRate[z] < ECONOMY_MAX_TAX)) {
            push_action(actions, UI_ACTION_CHANGE_TAX, z, +1);
        }
        y += 26;
    }
    y += 6;

    y = widget_section("ÚLTIMO MÊS", PAD, y, CONTENT_W);
    y = widget_label_value("Impostos",   TextFormat("+%d", last->income),         PAD, y, VALUE_COL, THEME_GOOD);
    y = widget_label_value("Estradas",   TextFormat("-%d", last->roadUpkeep),     PAD, y, VALUE_COL, THEME_TEXT);
    y = widget_label_value("Energia",    TextFormat("-%d", last->powerUpkeep),    PAD, y, VALUE_COL, THEME_TEXT);
    y = widget_label_value("Serviços",   TextFormat("-%d", last->serviceUpkeep),  PAD, y, VALUE_COL, THEME_TEXT);
    y = widget_label_value("Saldo",      TextFormat("%+d", last->balance),        PAD, y, VALUE_COL, balance_color(last->balance));
    y += 6;

    y = widget_section("DEMANDA", PAD, y, CONTENT_W);
    const float barW = 40.0f, barH = 78.0f, gap = 24.0f;
    float bx = (float)PAD + 8.0f;
    widget_demand_bar((Rectangle){ bx,                    (float)y, barW, barH }, city->demand.residential, zone_def(ZONE_RESIDENTIAL)->color, "R");
    widget_demand_bar((Rectangle){ bx + barW + gap,       (float)y, barW, barH }, city->demand.commercial,  zone_def(ZONE_COMMERCIAL)->color,  "C");
    widget_demand_bar((Rectangle){ bx + 2 * (barW + gap), (float)y, barW, barH }, city->demand.industrial,  zone_def(ZONE_INDUSTRIAL)->color,  "I");
    y += (int)barH + 8;

    y = widget_section("CIDADE", PAD, y, CONTENT_W);
    y = widget_label_value("Moradores", widget_format_money(city->stats.population, buf, sizeof(buf)), PAD, y, VALUE_COL, THEME_TEXT);
    y = widget_label_value("Empregos", TextFormat("%d C / %d I", city->stats.commercialJobs, city->stats.industrialJobs), PAD, y, VALUE_COL, THEME_TEXT);
    widget_label_value("Energia", TextFormat("%d / %d", city->power.demand, city->power.supply), PAD, y, VALUE_COL,
                       city->power.demand <= city->power.supply ? THEME_TEXT : THEME_BAD);
}

/* ------------------------------------------------------------------ */
/* Aba Mapas                                                          */
/* ------------------------------------------------------------------ */
static void draw_tab_maps(const UIContext *ctx, UIActions *actions)
{
    int y = CONTENT_TOP;
    y = widget_section("MAPA DE INFORMAÇÃO", PAD, y, CONTENT_W);

    for (int i = 0; i < OVERLAY_COUNT; i++) {
        Rectangle r = { (float)PAD, (float)y, (float)CONTENT_W, 28.0f };
        if (widget_button(r, overlay_name((OverlayType)i), ctx->overlay == (OverlayType)i, true)) {
            push_action(actions, UI_ACTION_SET_OVERLAY, i, 0);
        }
        y += 32;
    }
    y += 6;

    if (ctx->overlay != OVERLAY_NONE) {
        Color low, high;
        const char *lowLabel, *highLabel;
        overlay_legend(ctx->overlay, &low, &high, &lowLabel, &highLabel);

        y = widget_section("LEGENDA", PAD, y, CONTENT_W);
        const int steps = 24;
        float w = (float)CONTENT_W / (float)steps;
        for (int i = 0; i < steps; i++) {
            Color c = color_alpha(color_mix(low, high, (float)i / (float)(steps - 1)), 255);
            DrawRectangle(PAD + (int)((float)i * w), y, (int)w + 1, 14, c);
        }
        y += 18;
        DrawText(lowLabel, PAD, y, 12, THEME_TEXT_MUTED);
        DrawText(highLabel, PAD + CONTENT_W - MeasureText(highLabel, 12), y, 12, THEME_TEXT_MUTED);
        y += 24;
    }

    y = widget_section("EXIBIÇÃO", PAD, y, CONTENT_W);
    if (widget_button((Rectangle){ (float)PAD, (float)y, (float)CONTENT_W, 28.0f },
                      ctx->showGrid ? "Grade: ligada" : "Grade: desligada", ctx->showGrid, true)) {
        push_action(actions, UI_ACTION_TOGGLE_GRID, 0, 0);
    }
    y += 36;
    DrawText("Tecla O alterna os mapas", PAD, y, 12, THEME_TEXT_MUTED);
}

/* ------------------------------------------------------------------ */
/* Dica de custo perto do cursor                                      */
/* ------------------------------------------------------------------ */
static void draw_tool_tooltip(const UIContext *ctx)
{
    const ToolState *tools = ctx->tools;
    if (tools->active == TOOL_INSPECT || tools->selectionCount == 0 || !tools->hasCursor) return;

    const char *text;
    Color color = THEME_TEXT;
    char buf[32];
    if (tools->previewValidCount == 0) {
        text = "Local inválido";
        color = THEME_BAD;
    } else {
        widget_format_money(tools->previewCost, buf, sizeof(buf));
        text = tools->selectionCount > 1 && tool_def(tools->active)->shape != SHAPE_FOOTPRINT
             ? TextFormat("$ %s  (%d)", buf, tools->previewValidCount)
             : TextFormat("$ %s", buf);
        if (!economy_can_afford(&ctx->city->economy, tools->previewCost)) color = THEME_BAD;
    }

    Vector2 m = GetMousePosition();
    int w = MeasureText(text, 16) + 16;
    Rectangle r = { m.x + 18.0f, m.y + 18.0f, (float)w, 26.0f };
    /* Mantém a dica dentro da tela */
    if (r.x + r.width > (float)GetScreenWidth() - 4.0f)   r.x = m.x - r.width - 10.0f;
    if (r.y + r.height > (float)GetScreenHeight() - 4.0f) r.y = m.y - r.height - 10.0f;
    DrawRectangleRec(r, Fade(THEME_PANEL_DARK, 0.92f));
    DrawRectangleLinesEx(r, 1.0f, THEME_BORDER);
    DrawText(text, (int)r.x + 8, (int)r.y + 5, 16, color);
}

/* ------------------------------------------------------------------ */
/* Desenho principal                                                  */
/* ------------------------------------------------------------------ */
void ui_draw(UIState *ui, const UIContext *ctx, UIActions *actions)
{
    actions->count = 0;

    draw_topbar(ctx, actions);

    Rectangle panel = ui_panel_rect();
    DrawRectangleRec(panel, THEME_PANEL_BG);
    DrawLine(UI_PANEL_WIDTH - 1, 0, UI_PANEL_WIDTH - 1, (int)panel.height, THEME_BORDER);

    DrawText("URBIS", PAD, 14, 30, THEME_TEXT);
    DrawText(TextFormat("%s %d  -  %s", city_month_name(ctx->city->date.month), ctx->city->date.year,
                        city_speed_name(ctx->city->speed)), PAD + 112, 26, 12, THEME_TEXT_MUTED);

    const float tabW = (CONTENT_W - 8) / 3.0f;
    for (int t = 0; t < UI_TAB_COUNT; t++) {
        Rectangle r = { (float)PAD + (float)t * (tabW + 4.0f), 56.0f, tabW, 28.0f };
        if (widget_button(r, TAB_NAMES[t], ui->tab == (UITab)t, true)) ui->tab = (UITab)t;
    }

    switch (ui->tab) {
        case UI_TAB_BUILD: draw_tab_build(ctx, actions); break;
        case UI_TAB_CITY:  draw_tab_city(ctx, actions); break;
        case UI_TAB_MAPS:  draw_tab_maps(ctx, actions); break;
        case UI_TAB_COUNT: break;
    }

    DrawText("F1 ajuda   Esc menu   F5 salvar", PAD, (int)panel.height - 22, 12, THEME_TEXT_MUTED);

    /* Por último, para ficar por cima de tudo */
    draw_tool_tooltip(ctx);
}

void ui_draw_help(Rectangle area, UIActions *actions)
{
    static const char *LINES[] = {
        "CÂMERA",
        "  WASD / setas: mover     Shift: mais rápido",
        "  Botão direito ou do meio: arrastar o mapa",
        "  Roda do mouse ou + / -: zoom     Home: centralizar",
        "  Clique no minimapa para ir até o local",
        "",
        "CONSTRUÇÃO",
        "  Escolha uma ferramenta no menu lateral",
        "  Estradas e linhas: clique e arraste (forma um L)",
        "  Zonas e demolir: clique e arraste um retângulo",
        "  Botão direito durante o arraste: cancelar     B: demolir",
        "",
        "COMO A CIDADE CRESCE",
        "  1. Construa uma usina e ligue-a às zonas com linhas",
        "  2. Toda zona precisa de estrada a até 3 tiles",
        "  3. Siga as barras de demanda R C I (aba Cidade)",
        "  4. Indústria polui: mantenha longe das casas",
        "  5. Parques, delegacias e escolas valorizam o terreno",
        "",
        "TEMPO E ARQUIVO",
        "  Espaço: pausar     1 2 3: velocidades     O: mapas     G: grade",
        "  F5: salvar     F9: carregar     Esc: menu",
    };

    const float w = 560.0f, h = 520.0f;
    Rectangle box = { area.x + (area.width - w) * 0.5f, area.y + (area.height - h) * 0.5f, w, h };
    DrawRectangle((int)area.x, (int)area.y, (int)area.width, (int)area.height, Fade(BLACK, 0.45f));
    DrawRectangleRec(box, THEME_PANEL_BG);
    DrawRectangleLinesEx(box, 2.0f, THEME_BORDER);
    DrawText("Ajuda", (int)box.x + 20, (int)box.y + 16, 24, THEME_TEXT);

    int y = (int)box.y + 54;
    for (int i = 0; i < ARRAY_COUNT(LINES); i++) {
        bool header = LINES[i][0] != ' ' && LINES[i][0] != '\0';
        DrawText(LINES[i], (int)box.x + 20, y, 14, header ? THEME_ACCENT : THEME_TEXT);
        y += 19;
    }

    if (widget_button((Rectangle){ box.x + box.width - 110, box.y + box.height - 44, 90, 30 }, "Fechar", false, true)) {
        push_action(actions, UI_ACTION_TOGGLE_HELP, 0, 0);
    }
}
