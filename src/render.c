/*
 * render.c - Implementação do desenho do mundo
 *
 * Os prédios são desenhados com formas simples (retângulos, círculos e
 * triângulos), sem imagens externas. Para trocar por sprites no futuro,
 * basta substituir as funções draw_* deste arquivo.
 */
#include "render.h"
#include "common.h"

#include <math.h>
#include <stddef.h>

#define TS TILE_SIZE

static const Color TREE_COLOR       = { 36, 94, 44, 255 };
static const Color TREE_DARK_COLOR  = { 26, 72, 34, 255 };
static const Color GRID_COLOR       = { 0, 0, 0, 45 };
static const Color BORDER_COLOR     = { 15, 18, 24, 255 };
static const Color ASPHALT_COLOR    = { 72, 76, 84, 255 };
static const Color ASPHALT_EDGE     = { 58, 61, 68, 255 };
static const Color LANE_COLOR       = { 236, 210, 120, 255 };
static const Color WIRE_COLOR       = { 36, 34, 32, 255 };
static const Color POLE_COLOR       = { 110, 78, 50, 255 };
static const Color OUTLINE_COLOR    = { 30, 30, 36, 255 };
static const Color WINDOW_COLOR     = { 250, 238, 170, 255 };
static const Color CONCRETE_COLOR   = { 168, 166, 160, 255 };

static const Color ROOF_COLORS[4] = {
    { 178, 70, 58, 255 }, { 120, 84, 64, 255 }, { 70, 90, 140, 255 }, { 150, 110, 70, 255 }
};
static const Color WALL_COLORS[4] = {
    { 236, 226, 206, 255 }, { 214, 196, 170, 255 }, { 226, 214, 226, 255 }, { 206, 220, 214, 255 }
};

/* ------------------------------------------------------------------ */
/* Primitivas                                                         */
/* ------------------------------------------------------------------ */
static void draw_block(int x, int y, int w, int h, Color color)
{
    DrawRectangle(x, y, w, h, color);
    DrawRectangleLinesEx((Rectangle){ (float)x, (float)y, (float)w, (float)h }, 1.0f, OUTLINE_COLOR);
}

static void draw_windows(int x, int y, int w, int h, int cols, int rows, Color color)
{
    if (cols <= 0 || rows <= 0) return;
    float cw = (float)w / (float)cols, rh = (float)h / (float)rows;
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            DrawRectangle(x + (int)(cw * (float)c + cw * 0.25f), y + (int)(rh * (float)r + rh * 0.25f),
                          (int)fmaxf(1.0f, cw * 0.5f), (int)fmaxf(1.0f, rh * 0.5f), color);
        }
    }
}

/* Telhado triangular (vértices em sentido anti-horário, como a raylib exige) */
static void draw_roof(int x, int y, int w, int h, Color color)
{
    DrawTriangle((Vector2){ (float)x + (float)w * 0.5f, (float)y },
                 (Vector2){ (float)x, (float)(y + h) },
                 (Vector2){ (float)(x + w), (float)(y + h) }, color);
}

static void draw_tree(int x, int y, float radius)
{
    DrawCircle(x, y, radius, TREE_DARK_COLOR);
    DrawCircle(x - 1, y - 1, radius * 0.78f, TREE_COLOR);
}

static void draw_alert(int x, int y, double time)
{
    /* Ícone piscando de "sem energia" */
    if (fmod(time, 1.0) > 0.6) return;
    DrawCircle(x, y, 6.0f, (Color){ 220, 50, 40, 255 });
    DrawRectangle(x - 1, y - 4, 2, 5, RAYWHITE);
    DrawRectangle(x - 1, y + 2, 2, 2, RAYWHITE);
}

/* ------------------------------------------------------------------ */
/* Terreno                                                            */
/* ------------------------------------------------------------------ */
static void draw_terrain(const Tile *tile, int px, int py)
{
    int shade = (int)(tile->variation % 13U) - 6;
    DrawRectangle(px, py, TS, TS, color_shade(map_terrain_color(tile->terrain), shade));

    if (tile->terrain == TERRAIN_FOREST) {
        unsigned char v = tile->variation;
        draw_tree(px + 9 + (v & 0x3),         py + 11 + ((v >> 2) & 0x3), 7.0f);
        draw_tree(px + 21 + ((v >> 4) & 0x3), py + 20 + ((v >> 6) & 0x3), 6.0f);
    } else if (tile->terrain == TERRAIN_WATER && (tile->variation & 0x7) == 0) {
        DrawRectangle(px + 6 + (tile->variation >> 5), py + 12, 10, 2, (Color){ 120, 170, 220, 140 });
    }
}

/* ------------------------------------------------------------------ */
/* Estradas e linhas de energia                                       */
/* ------------------------------------------------------------------ */
static bool is_road(const Map *map, int x, int y)
{
    const Tile *t = map_get_tile_const(map, x, y);
    return t && t->building == BUILDING_ROAD;
}

static void draw_road(const Map *map, int x, int y, int px, int py)
{
    bool n = is_road(map, x, y - 1), s = is_road(map, x, y + 1);
    bool w = is_road(map, x - 1, y), e = is_road(map, x + 1, y);

    DrawRectangle(px + 5, py + 5, 22, 22, ASPHALT_EDGE);
    DrawRectangle(px + 6, py + 6, 20, 20, ASPHALT_COLOR);
    if (n) DrawRectangle(px + 6, py, 20, 6, ASPHALT_COLOR);
    if (s) DrawRectangle(px + 6, py + 26, 20, 6, ASPHALT_COLOR);
    if (w) DrawRectangle(px, py + 6, 6, 20, ASPHALT_COLOR);
    if (e) DrawRectangle(px + 26, py + 6, 6, 20, ASPHALT_COLOR);

    /* Faixas: tracejado do centro para cada saída */
    Color lane = color_alpha(LANE_COLOR, 200);
    int connections = (int)n + (int)s + (int)w + (int)e;
    if (n) DrawRectangle(px + 15, py + 1, 2, 7, lane);
    if (s) DrawRectangle(px + 15, py + 24, 2, 7, lane);
    if (w) DrawRectangle(px + 1, py + 15, 7, 2, lane);
    if (e) DrawRectangle(px + 24, py + 15, 7, 2, lane);
    if (connections == 2 && n && s) DrawRectangle(px + 15, py + 12, 2, 8, lane);
    if (connections == 2 && w && e) DrawRectangle(px + 12, py + 15, 8, 2, lane);
}

static bool wire_connects(const Map *map, int x, int y)
{
    const Tile *t = map_get_tile_const(map, x, y);
    return t && map_tile_conducts_power(t);
}

static void draw_power_line(const Map *map, int x, int y, int px, int py)
{
    Vector2 c = { (float)px + 16.0f, (float)py + 16.0f };
    if (wire_connects(map, x, y - 1)) DrawLineEx(c, (Vector2){ c.x, (float)py },        1.5f, WIRE_COLOR);
    if (wire_connects(map, x, y + 1)) DrawLineEx(c, (Vector2){ c.x, (float)(py + TS) }, 1.5f, WIRE_COLOR);
    if (wire_connects(map, x - 1, y)) DrawLineEx(c, (Vector2){ (float)px, c.y },        1.5f, WIRE_COLOR);
    if (wire_connects(map, x + 1, y)) DrawLineEx(c, (Vector2){ (float)(px + TS), c.y }, 1.5f, WIRE_COLOR);

    DrawRectangle(px + 14, py + 13, 4, 7, POLE_COLOR);
    DrawRectangle(px + 10, py + 13, 12, 2, POLE_COLOR);
}

/* ------------------------------------------------------------------ */
/* Zonas                                                              */
/* ------------------------------------------------------------------ */
static void draw_zone_lot(const Tile *tile, int px, int py)
{
    Color zc = zone_def(tile->zone)->color;
    DrawRectangle(px + 2, py + 2, TS - 4, TS - 4, color_alpha(zc, 60));
    DrawRectangleLinesEx((Rectangle){ (float)px + 2.0f, (float)py + 2.0f, TS - 4.0f, TS - 4.0f }, 1.0f, color_alpha(zc, 210));
    const char *letter = zone_def(tile->zone)->letter;
    DrawText(letter, px + 16 - MeasureText(letter, 10) / 2, py + 11, 10, color_alpha(color_shade(zc, -60), 220));
}

static void draw_residential(const Tile *tile, int px, int py)
{
    unsigned char v = tile->variation;
    Color roof = ROOF_COLORS[v & 3], wall = WALL_COLORS[(v >> 2) & 3];

    DrawRectangle(px + 1, py + 1, TS - 2, TS - 2, (Color){ 118, 180, 98, 255 });   /* jardim */

    switch (tile->density) {
        case 1:
            draw_block(px + 9, py + 15, 14, 11, wall);
            draw_roof(px + 7, py + 7, 18, 8, roof);
            DrawRectangle(px + 14, py + 20, 4, 6, color_shade(roof, -40));
            break;
        case 2:
            draw_block(px + 3, py + 15, 12, 11, wall);
            draw_roof(px + 2, py + 8, 14, 7, roof);
            draw_block(px + 18, py + 12, 11, 14, WALL_COLORS[(v >> 4) & 3]);
            draw_roof(px + 17, py + 5, 13, 7, ROOF_COLORS[(v >> 6) & 3]);
            break;
        default:
            draw_block(px + 5, py + 3, 22, 25, wall);
            DrawRectangle(px + 5, py + 3, 22, 3, roof);
            draw_windows(px + 6, py + 7, 20, 20, 3, 4, (Color){ 90, 120, 160, 255 });
            break;
    }
}

static void draw_commercial(const Tile *tile, int px, int py)
{
    unsigned char v = tile->variation;
    DrawRectangle(px + 1, py + 1, TS - 2, TS - 2, (Color){ 190, 190, 196, 255 });   /* calçada */

    switch (tile->density) {
        case 1: {
            Color c = (v & 1) ? (Color){ 120, 160, 210, 255 } : (Color){ 210, 150, 120, 255 };
            draw_block(px + 5, py + 11, 22, 15, c);
            for (int i = 0; i < 5; i++) {
                DrawRectangle(px + 5 + i * 5, py + 9, 3, 4, (i & 1) ? RAYWHITE : (Color){ 200, 60, 60, 255 });
            }
            DrawRectangle(px + 9, py + 17, 14, 5, (Color){ 200, 230, 250, 255 });
            break;
        }
        case 2:
            draw_block(px + 4, py + 6, 24, 21, (Color){ 104, 132, 176, 255 });
            draw_windows(px + 5, py + 8, 22, 17, 4, 3, (Color){ 190, 220, 250, 255 });
            break;
        default:
            draw_block(px + 7, py + 1, 18, 28, (Color){ 70, 110, 170, 255 });
            draw_windows(px + 8, py + 3, 16, 24, 3, 6, (Color){ 170, 210, 250, 255 });
            DrawRectangle(px + 14, py - 2, 2, 4, OUTLINE_COLOR); /* antena */
            break;
    }
}

static void draw_smoke(int x, int y, double time, unsigned char seed)
{
    for (int i = 0; i < 3; i++) {
        float t = (float)fmod(time * 0.6 + (double)i / 3.0 + (double)seed / 255.0, 1.0);
        float r = 2.0f + t * 4.0f;
        DrawCircle(x + (int)(t * 6.0f), y - (int)(t * 14.0f), r, (Color){ 120, 120, 120, (unsigned char)(150.0f * (1.0f - t)) });
    }
}

static void draw_industrial(const Tile *tile, int px, int py, double time)
{
    DrawRectangle(px + 1, py + 1, TS - 2, TS - 2, (Color){ 150, 140, 120, 255 });   /* pátio */
    Color wall = { 176, 150, 100, 255 };

    switch (tile->density) {
        case 1:
            draw_block(px + 4, py + 13, 24, 14, wall);
            for (int i = 0; i < 3; i++) draw_roof(px + 4 + i * 8, py + 8, 8, 5, (Color){ 120, 110, 100, 255 });
            break;
        case 2:
            draw_block(px + 3, py + 12, 20, 16, wall);
            draw_block(px + 23, py + 4, 5, 24, (Color){ 150, 70, 60, 255 });
            draw_smoke(px + 25, py + 3, time, tile->variation);
            break;
        default:
            draw_block(px + 2, py + 10, 28, 19, (Color){ 160, 130, 90, 255 });
            draw_block(px + 6, py + 2, 5, 9, (Color){ 150, 70, 60, 255 });
            draw_block(px + 20, py + 2, 5, 9, (Color){ 150, 70, 60, 255 });
            draw_smoke(px + 8, py + 1, time, tile->variation);
            draw_smoke(px + 22, py + 1, time, (unsigned char)(tile->variation + 90));
            draw_windows(px + 4, py + 14, 24, 10, 6, 1, (Color){ 240, 200, 120, 255 });
            break;
    }
}

/* ------------------------------------------------------------------ */
/* Prédios de serviço e usinas (desenhados a partir da origem)        */
/* ------------------------------------------------------------------ */
static void draw_building(const Tile *tile, int px, int py, double time)
{
    const BuildingDef *def = building_def(tile->building);
    int w = def->width * TS, h = def->height * TS;

    switch (tile->building) {
        case BUILDING_COAL_PLANT:
            DrawRectangle(px + 2, py + 2, w - 4, h - 4, CONCRETE_COLOR);
            draw_block(px + 8, py + 40, 56, 44, def->color);
            draw_windows(px + 10, py + 50, 52, 28, 6, 2, WINDOW_COLOR);
            draw_block(px + 70, py + 12, 10, 72, (Color){ 210, 210, 210, 255 });
            for (int i = 0; i < 4; i++) DrawRectangle(px + 70, py + 16 + i * 16, 10, 6, (Color){ 200, 60, 50, 255 });
            draw_block(px + 14, py + 14, 18, 26, (Color){ 140, 120, 108, 255 });
            draw_smoke(px + 75, py + 10, time, 10);
            draw_smoke(px + 23, py + 12, time, 140);
            DrawRectangle(px + 40, py + 10, 22, 22, (Color){ 40, 38, 36, 255 }); /* carvão */
            break;

        case BUILDING_SOLAR_PLANT:
            DrawRectangle(px + 2, py + 2, w - 4, h - 4, (Color){ 120, 150, 100, 255 });
            for (int r = 0; r < 4; r++) {
                for (int c = 0; c < 3; c++) {
                    int x = px + 6 + c * 29, y = py + 6 + r * 22;
                    DrawRectangle(x, y, 26, 18, def->color);
                    DrawRectangle(x + 1, y + 1, 24, 2, (Color){ 120, 160, 220, 255 });
                    DrawLine(x + 13, y, x + 13, y + 18, (Color){ 90, 120, 180, 255 });
                }
            }
            break;

        case BUILDING_PARK: {
            DrawRectangle(px + 1, py + 1, TS - 2, TS - 2, (Color){ 112, 190, 96, 255 });
            DrawRectangle(px + 14, py + 1, 4, TS - 2, (Color){ 220, 200, 150, 255 });
            DrawRectangle(px + 1, py + 14, TS - 2, 4, (Color){ 220, 200, 150, 255 });
            draw_tree(px + 7, py + 7, 5.0f);
            draw_tree(px + 25, py + 24, 5.0f);
            DrawCircle(px + 25, py + 8, 4.0f, (Color){ 80, 150, 220, 255 });
            break;
        }

        case BUILDING_POLICE:
            DrawRectangle(px + 2, py + 2, w - 4, h - 4, CONCRETE_COLOR);
            draw_block(px + 6, py + 10, 52, 40, (Color){ 220, 224, 232, 255 });
            DrawRectangle(px + 6, py + 10, 52, 8, def->color);
            draw_windows(px + 8, py + 22, 48, 14, 6, 1, (Color){ 120, 150, 200, 255 });
            DrawText("POLÍCIA", px + 32 - MeasureText("POLÍCIA", 10) / 2, py + 39, 10, def->color);
            DrawRectangle(px + 10, py + 52, 12, 7, (Color){ 30, 50, 120, 255 });  /* viatura */
            break;

        case BUILDING_SCHOOL:
            DrawRectangle(px + 2, py + 2, w - 4, h - 4, (Color){ 110, 170, 90, 255 });
            draw_block(px + 5, py + 6, 38, 30, (Color){ 230, 206, 170, 255 });
            DrawRectangle(px + 5, py + 6, 38, 6, def->color);
            draw_windows(px + 7, py + 15, 34, 16, 4, 2, (Color){ 120, 150, 200, 255 });
            DrawText("ESCOLA", px + 24 - MeasureText("ESCOLA", 10) / 2, py + 40, 10, RAYWHITE);
            DrawRectangleLinesEx((Rectangle){ (float)px + 8.0f, (float)py + 52.0f, 48.0f, 9.0f }, 1.0f, RAYWHITE);
            break;

        default:
            draw_block(px + 2, py + 2, w - 4, h - 4, def->color);
            break;
    }
}

/* ------------------------------------------------------------------ */
/* Prévia da ferramenta                                               */
/* ------------------------------------------------------------------ */
static void draw_tool_preview(const ToolState *tools, float zoom)
{
    if (tools == NULL || tools->selectionCount == 0) return;

    for (int i = 0; i < tools->selectionCount; i++) {
        TileCoord c = tools->selection[i];
        Color color = tools->selectionValid[i] ? (Color){ 80, 230, 120, 255 } : (Color){ 240, 70, 60, 255 };
        if (tools->active == TOOL_DEMOLISH && tools->selectionValid[i]) color = (Color){ 255, 150, 40, 255 };

        Rectangle r = { (float)(c.x * TS), (float)(c.y * TS), (float)TS, (float)TS };
        DrawRectangleRec(r, color_alpha(color, 80));
        DrawRectangleLinesEx(r, 1.5f / zoom, color_alpha(color, 220));
    }
}

/* ------------------------------------------------------------------ */
/* Função principal                                                   */
/* ------------------------------------------------------------------ */
void render_world(const City *city, const RenderParams *params)
{
    const Map *map = &city->map;
    Rectangle view = params->visibleWorld;

    int x0 = (int)floorf(view.x / (float)TS);
    int y0 = (int)floorf(view.y / (float)TS);
    int x1 = (int)floorf((view.x + view.width)  / (float)TS);
    int y1 = (int)floorf((view.y + view.height) / (float)TS);
    x0 = clampi(x0, 0, map->width - 1);
    y0 = clampi(y0, 0, map->height - 1);
    x1 = clampi(x1, 0, map->width - 1);
    y1 = clampi(y1, 0, map->height - 1);

    /* 1) Terreno */
    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            const Tile *tile = &map->tiles[y * map->width + x];
            draw_terrain(tile, x * TS, y * TS);
        }
    }

    /* 2) Construções. Começa um pouco antes para pegar a origem de prédios grandes */
    int bx0 = clampi(x0 - 2, 0, map->width - 1);
    int by0 = clampi(y0 - 2, 0, map->height - 1);
    for (int y = by0; y <= y1; y++) {
        for (int x = bx0; x <= x1; x++) {
            const Tile *tile = &map->tiles[y * map->width + x];
            int px = x * TS, py = y * TS;

            if (tile->zone != ZONE_NONE) {
                if (tile->density == 0) {
                    draw_zone_lot(tile, px, py);
                    if (!(tile->flags & TILE_FLAG_POWERED)) draw_alert(px + 25, py + 7, params->time);
                } else {
                    switch (tile->zone) {
                        case ZONE_RESIDENTIAL: draw_residential(tile, px, py); break;
                        case ZONE_COMMERCIAL:  draw_commercial(tile, px, py); break;
                        case ZONE_INDUSTRIAL:  draw_industrial(tile, px, py, params->time); break;
                        default: break;
                    }
                    if (!(tile->flags & TILE_FLAG_POWERED)) draw_alert(px + 25, py + 7, params->time);
                }
            } else if (tile->building == BUILDING_ROAD) {
                draw_road(map, x, y, px, py);
            } else if (tile->building != BUILDING_NONE && map_tile_is_origin(tile)) {
                draw_building(tile, px, py, params->time);
                const BuildingDef *def = building_def(tile->building);
                if (def->powerConsumption > 0 && !(tile->flags & TILE_FLAG_POWERED)) {
                    draw_alert(px + def->width * TS - 8, py + 8, params->time);
                }
            }

            if (tile->flags & TILE_FLAG_POWER_LINE) draw_power_line(map, x, y, px, py);
        }
    }

    /* 3) Mapa de informação */
    if (params->overlay != OVERLAY_NONE) {
        for (int y = y0; y <= y1; y++) {
            for (int x = x0; x <= x1; x++) {
                Color c;
                if (overlay_tile_color(params->overlay, &map->tiles[y * map->width + x], &c)) {
                    DrawRectangle(x * TS, y * TS, TS, TS, c);
                }
            }
        }
    }

    /* 4) Grade: espessura dividida pelo zoom para ficar com ~1px na tela */
    if (params->showGrid && params->zoom >= 0.35f) {
        float thickness = 1.0f / params->zoom;
        float top = (float)(y0 * TS), bottom = (float)((y1 + 1) * TS);
        float left = (float)(x0 * TS), right = (float)((x1 + 1) * TS);
        for (int x = x0; x <= x1 + 1; x++) {
            DrawLineEx((Vector2){ (float)(x * TS), top }, (Vector2){ (float)(x * TS), bottom }, thickness, GRID_COLOR);
        }
        for (int y = y0; y <= y1 + 1; y++) {
            DrawLineEx((Vector2){ left, (float)(y * TS) }, (Vector2){ right, (float)(y * TS) }, thickness, GRID_COLOR);
        }
    }

    /* 5) Borda do mapa */
    Vector2 size = map_world_size(map);
    DrawRectangleLinesEx((Rectangle){ 0.0f, 0.0f, size.x, size.y }, 3.0f / params->zoom, BORDER_COLOR);

    /* 6) Prévia da ferramenta, tile inspecionado e cursor */
    const ToolState *tools = params->tools;
    draw_tool_preview(tools, params->zoom);

    if (tools && tools->hasInspected && tools->active == TOOL_INSPECT) {
        Rectangle r = { (float)(tools->inspected.x * TS), (float)(tools->inspected.y * TS), (float)TS, (float)TS };
        DrawRectangleLinesEx(r, 2.5f / params->zoom, (Color){ 255, 210, 60, 255 });
    }

    if (params->hasHovered && (tools == NULL || tools->selectionCount == 0)) {
        Rectangle r = { (float)(params->hovered.x * TS), (float)(params->hovered.y * TS), (float)TS, (float)TS };
        DrawRectangleRec(r, Fade(WHITE, 0.2f));
        DrawRectangleLinesEx(r, 2.0f / params->zoom, WHITE);
    }
}
