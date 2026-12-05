/*
 * tools.c - Implementação das ferramentas de construção
 */
#include "tools.h"
#include "common.h"

#include <stdlib.h>
#include <string.h>

static const ToolDef TOOL_DEFS[TOOL_COUNT] = {
    [TOOL_INSPECT]          = { "Inspecionar", "Clique num tile para ver detalhes", SHAPE_NONE,      BUILDING_NONE,         ZONE_NONE },
    [TOOL_ROAD]             = { "Estrada",     "Arraste para traçar estradas",      SHAPE_LINE,      BUILDING_ROAD,         ZONE_NONE },
    [TOOL_POWER_LINE]       = { "Energia",     "Linhas levam energia às zonas",     SHAPE_LINE,      BUILDING_NONE,         ZONE_NONE },
    [TOOL_ZONE_RESIDENTIAL] = { "Residencial", "Casas e prédios para moradores",    SHAPE_AREA,      BUILDING_NONE,         ZONE_RESIDENTIAL },
    [TOOL_ZONE_COMMERCIAL]  = { "Comercial",   "Lojas e escritórios (empregos)",    SHAPE_AREA,      BUILDING_NONE,         ZONE_COMMERCIAL },
    [TOOL_ZONE_INDUSTRIAL]  = { "Industrial",  "Fábricas: empregos e poluição",     SHAPE_AREA,      BUILDING_NONE,         ZONE_INDUSTRIAL },
    [TOOL_COAL_PLANT]       = { "Usina Carvão","Barata e forte, mas polui",         SHAPE_FOOTPRINT, BUILDING_COAL_PLANT,   ZONE_NONE },
    [TOOL_SOLAR_PLANT]      = { "Usina Solar", "Limpa, porém cara e mais fraca",    SHAPE_FOOTPRINT, BUILDING_SOLAR_PLANT,  ZONE_NONE },
    [TOOL_PARK]             = { "Parque",      "Valoriza o terreno ao redor",       SHAPE_FOOTPRINT, BUILDING_PARK,         ZONE_NONE },
    [TOOL_POLICE]           = { "Delegacia",   "Segurança: atrai moradores",        SHAPE_FOOTPRINT, BUILDING_POLICE,       ZONE_NONE },
    [TOOL_SCHOOL]           = { "Escola",      "Educação: valoriza o terreno",      SHAPE_FOOTPRINT, BUILDING_SCHOOL,       ZONE_NONE },
    [TOOL_DEMOLISH]         = { "Demolir",     "Arraste para limpar uma área",      SHAPE_AREA,      BUILDING_NONE,         ZONE_NONE },
};

const ToolDef *tool_def(ToolType type)
{
    if (type < 0 || type >= TOOL_COUNT) return &TOOL_DEFS[TOOL_INSPECT];
    return &TOOL_DEFS[type];
}

int tool_unit_cost(ToolType type)
{
    const ToolDef *def = tool_def(type);
    if (type == TOOL_POWER_LINE) return COST_POWER_LINE;
    if (type == TOOL_DEMOLISH)   return COST_DEMOLISH;
    if (def->zone != ZONE_NONE)  return zone_def(def->zone)->cost;
    if (def->building != BUILDING_NONE) return building_def(def->building)->cost;
    return 0;
}

/* ------------------------------------------------------------------ */
/* Ciclo de vida                                                      */
/* ------------------------------------------------------------------ */
bool tool_init(ToolState *tools, int mapWidth, int mapHeight)
{
    memset(tools, 0, sizeof(*tools));
    tools->selectionCapacity = mapWidth * mapHeight;
    tools->selection      = (TileCoord *)malloc(sizeof(TileCoord) * (size_t)tools->selectionCapacity);
    tools->selectionValid = (bool *)malloc(sizeof(bool) * (size_t)tools->selectionCapacity);
    if (tools->selection == NULL || tools->selectionValid == NULL) {
        tool_free(tools);
        return false;
    }
    tools->active = TOOL_INSPECT;
    return true;
}

void tool_free(ToolState *tools)
{
    free(tools->selection);
    free(tools->selectionValid);
    tools->selection = NULL;
    tools->selectionValid = NULL;
    tools->selectionCapacity = 0;
    tools->selectionCount = 0;
}

void tool_cancel(ToolState *tools)
{
    tools->dragging = false;
    tools->selectionCount = 0;
    tools->previewCost = 0;
    tools->previewValidCount = 0;
}

void tool_select(ToolState *tools, ToolType type)
{
    tool_cancel(tools);
    tools->active = (type >= 0 && type < TOOL_COUNT) ? type : TOOL_INSPECT;
}

/* ------------------------------------------------------------------ */
/* Validação                                                          */
/* ------------------------------------------------------------------ */
static bool tile_has_something(const Tile *tile)
{
    return tile->building != BUILDING_NONE
        || tile->zone != ZONE_NONE
        || (tile->flags & TILE_FLAG_POWER_LINE)
        || tile->terrain == TERRAIN_FOREST;
}

bool tool_tile_valid(ToolType type, const Map *map, int x, int y)
{
    const Tile *tile = map_get_tile_const(map, x, y);
    if (tile == NULL) return false;

    switch (type) {
        case TOOL_ROAD:
            /* Pode passar por cima de uma linha de energia */
            return map_tile_is_land(tile) && tile->building == BUILDING_NONE && tile->zone == ZONE_NONE;

        case TOOL_POWER_LINE:
            /* Pode passar por cima de uma estrada */
            return map_tile_is_land(tile)
                && (tile->flags & TILE_FLAG_POWER_LINE) == 0
                && tile->zone == ZONE_NONE
                && (tile->building == BUILDING_NONE || tile->building == BUILDING_ROAD);

        case TOOL_ZONE_RESIDENTIAL:
        case TOOL_ZONE_COMMERCIAL:
        case TOOL_ZONE_INDUSTRIAL: {
            ZoneType target = tool_def(type)->zone;
            if (!map_tile_is_land(tile) || tile->building != BUILDING_NONE) return false;
            if (tile->flags & TILE_FLAG_POWER_LINE) return false;
            /* Permite rezonear um lote vazio de outro tipo */
            return tile->zone == ZONE_NONE || (tile->zone != target && tile->density == 0);
        }

        case TOOL_COAL_PLANT:
        case TOOL_SOLAR_PLANT:
        case TOOL_PARK:
        case TOOL_POLICE:
        case TOOL_SCHOOL:
            return map_tile_is_empty(tile);

        case TOOL_DEMOLISH:
            return tile_has_something(tile);

        case TOOL_INSPECT:
        case TOOL_COUNT:
            break;
    }
    return false;
}

/* ------------------------------------------------------------------ */
/* Seleção                                                            */
/* ------------------------------------------------------------------ */
static void selection_push(ToolState *tools, const Map *map, int x, int y)
{
    if (!map_in_bounds(map, x, y)) return;
    if (tools->selectionCount >= tools->selectionCapacity) return;
    tools->selection[tools->selectionCount++] = (TileCoord){ x, y };
}

static int tile_cost(ToolType type, const Tile *tile)
{
    if (type == TOOL_DEMOLISH) return COST_DEMOLISH;
    int cost = (tool_def(type)->shape == SHAPE_FOOTPRINT) ? 0 : tool_unit_cost(type);
    /* Linhas de energia passam por cima de florestas sem desmatar */
    if (tile->terrain == TERRAIN_FOREST && type != TOOL_POWER_LINE) cost += COST_FOREST_CLEAR;
    return cost;
}

void tool_build_selection(ToolState *tools, const City *city, TileCoord start, TileCoord end)
{
    const Map *map = &city->map;
    const ToolDef *def = tool_def(tools->active);

    tools->selectionCount = 0;
    tools->previewCost = 0;
    tools->previewValidCount = 0;

    switch (def->shape) {
        case SHAPE_LINE: {
            /* Caminho em L: primeiro no eixo de maior distância, depois no outro */
            int dx = end.x - start.x, dy = end.y - start.y;
            int sx = dx >= 0 ? 1 : -1, sy = dy >= 0 ? 1 : -1;
            int adx = abs(dx), ady = abs(dy);
            if (adx >= ady) {
                for (int i = 0; i <= adx; i++) selection_push(tools, map, start.x + i * sx, start.y);
                for (int j = 1; j <= ady; j++) selection_push(tools, map, end.x, start.y + j * sy);
            } else {
                for (int j = 0; j <= ady; j++) selection_push(tools, map, start.x, start.y + j * sy);
                for (int i = 1; i <= adx; i++) selection_push(tools, map, start.x + i * sx, end.y);
            }
            break;
        }
        case SHAPE_AREA: {
            int x0 = start.x < end.x ? start.x : end.x, x1 = start.x < end.x ? end.x : start.x;
            int y0 = start.y < end.y ? start.y : end.y, y1 = start.y < end.y ? end.y : start.y;
            for (int y = y0; y <= y1; y++)
                for (int x = x0; x <= x1; x++)
                    selection_push(tools, map, x, y);
            break;
        }
        case SHAPE_FOOTPRINT: {
            const BuildingDef *b = building_def(def->building);
            for (int y = 0; y < b->height; y++)
                for (int x = 0; x < b->width; x++)
                    selection_push(tools, map, end.x + x, end.y + y);
            break;
        }
        case SHAPE_NONE:
            selection_push(tools, map, end.x, end.y);
            return;
    }

    /* Validade e custo */
    bool allValid = true;
    for (int i = 0; i < tools->selectionCount; i++) {
        TileCoord c = tools->selection[i];
        bool valid = tool_tile_valid(tools->active, map, c.x, c.y);
        tools->selectionValid[i] = valid;
        if (!valid) { allValid = false; continue; }
        tools->previewValidCount++;
        tools->previewCost += tile_cost(tools->active, map_get_tile_const(map, c.x, c.y));
    }

    if (def->shape == SHAPE_FOOTPRINT) {
        const BuildingDef *b = building_def(def->building);
        /* Prédio: tudo ou nada (inclusive se o prédio sair do mapa) */
        if (!allValid || tools->selectionCount < b->width * b->height) {
            for (int i = 0; i < tools->selectionCount; i++) tools->selectionValid[i] = false;
            tools->previewValidCount = 0;
            tools->previewCost = 0;
        } else {
            tools->previewCost += b->cost;
        }
    }
}

/* ------------------------------------------------------------------ */
/* Aplicação                                                          */
/* ------------------------------------------------------------------ */
static void clear_forest(Tile *tile)
{
    if (tile->terrain == TERRAIN_FOREST) tile->terrain = TERRAIN_GRASS;
}

static void demolish_tile(Map *map, int x, int y)
{
    Tile *tile = map_get_tile(map, x, y);
    if (tile == NULL) return;

    if (tile->building != BUILDING_NONE && tile->building != BUILDING_ROAD) {
        /* Remove o prédio inteiro a partir da origem */
        TileCoord o = map_building_origin(map, x, y);
        const BuildingDef *def = building_def(tile->building);
        for (int yy = 0; yy < def->height; yy++) {
            for (int xx = 0; xx < def->width; xx++) {
                Tile *part = map_get_tile(map, o.x + xx, o.y + yy);
                if (part == NULL) continue;
                part->building = BUILDING_NONE;
                part->partX = part->partY = 0;
            }
        }
    } else {
        tile->building = BUILDING_NONE;
    }

    tile->zone = ZONE_NONE;
    tile->density = 0;
    tile->neglect = 0;
    tile->flags &= (unsigned char)~TILE_FLAG_POWER_LINE;
    clear_forest(tile);
}

ToolResult tool_apply(ToolState *tools, City *city)
{
    if (tools->previewValidCount == 0) return TOOL_RESULT_INVALID;
    if (!economy_can_afford(&city->economy, tools->previewCost)) return TOOL_RESULT_NO_MONEY;

    Map *map = &city->map;
    const ToolDef *def = tool_def(tools->active);

    for (int i = 0; i < tools->selectionCount; i++) {
        if (!tools->selectionValid[i]) continue;
        TileCoord c = tools->selection[i];
        Tile *tile = map_get_tile(map, c.x, c.y);
        /* Revalida: um prédio grande demolido antes pode ter mudado o tile */
        if (tile == NULL || !tool_tile_valid(tools->active, map, c.x, c.y)) continue;

        switch (tools->active) {
            case TOOL_ROAD:
                tile->building = BUILDING_ROAD;
                clear_forest(tile);
                break;
            case TOOL_POWER_LINE:
                tile->flags |= TILE_FLAG_POWER_LINE;
                break;
            case TOOL_ZONE_RESIDENTIAL:
            case TOOL_ZONE_COMMERCIAL:
            case TOOL_ZONE_INDUSTRIAL:
                tile->zone = def->zone;
                tile->density = 0;
                tile->neglect = 0;
                clear_forest(tile);
                break;
            case TOOL_COAL_PLANT:
            case TOOL_SOLAR_PLANT:
            case TOOL_PARK:
            case TOOL_POLICE:
            case TOOL_SCHOOL: {
                TileCoord origin = tools->selection[0];
                tile->building = def->building;
                tile->partX = (unsigned char)(c.x - origin.x);
                tile->partY = (unsigned char)(c.y - origin.y);
                clear_forest(tile);
                break;
            }
            case TOOL_DEMOLISH:
                demolish_tile(map, c.x, c.y);
                break;
            case TOOL_INSPECT:
            case TOOL_COUNT:
                break;
        }
    }

    economy_spend(&city->economy, tools->previewCost);
    tools->lastCost  = tools->previewCost;
    tools->lastCount = tools->previewValidCount;
    city_mark_dirty(city);
    return TOOL_RESULT_DONE;
}

ToolResult tool_update(ToolState *tools, City *city, bool mouseOnMap, bool hasTile, TileCoord tile)
{
    const ToolDef *def = tool_def(tools->active);
    ToolResult result = TOOL_RESULT_NONE;

    tools->hasCursor = mouseOnMap && hasTile;
    if (tools->hasCursor) tools->cursor = tile;

    /* Botão direito cancela um arraste em andamento */
    if (tools->dragging && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
        tool_cancel(tools);
        return TOOL_RESULT_NONE;
    }

    switch (def->shape) {
        case SHAPE_NONE:
            tools->selectionCount = 0;
            if (tools->hasCursor && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                tools->inspected = tile;
                tools->hasInspected = true;
                result = TOOL_RESULT_SELECTED;
            }
            break;

        case SHAPE_FOOTPRINT:
            if (tools->hasCursor) {
                tool_build_selection(tools, city, tile, tile);
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) result = tool_apply(tools, city);
                if (result == TOOL_RESULT_DONE) tool_build_selection(tools, city, tile, tile);
            } else {
                tools->selectionCount = 0;
            }
            break;

        case SHAPE_LINE:
        case SHAPE_AREA:
            if (!tools->dragging && tools->hasCursor && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                tools->dragging = true;
                tools->dragStart = tile;
            }

            if (tools->dragging) {
                tool_build_selection(tools, city, tools->dragStart, tools->cursor);
                if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
                    result = tool_apply(tools, city);
                    tool_cancel(tools);
                }
            } else if (tools->hasCursor) {
                /* Prévia do tile sob o cursor antes de começar a arrastar */
                tool_build_selection(tools, city, tile, tile);
            } else {
                tools->selectionCount = 0;
            }
            break;
    }

    return result;
}
