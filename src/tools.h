/*
 * tools.h - Ferramentas de construção
 *
 * Cada ferramenta tem uma "forma" de seleção:
 *   SHAPE_NONE      - só inspeciona
 *   SHAPE_LINE      - arrasta e forma um caminho em L (estradas, linhas)
 *   SHAPE_AREA      - arrasta e forma um retângulo (zonas, demolir)
 *   SHAPE_FOOTPRINT - clica e coloca um prédio de tamanho fixo
 *
 * O módulo calcula a seleção e a prévia (tiles válidos e custo) a cada
 * quadro e aplica tudo de uma vez ao soltar o botão (ou ao clicar,
 * no caso de prédios).
 */
#ifndef TOOLS_H
#define TOOLS_H

#include <stdbool.h>
#include "map.h"
#include "city.h"

typedef enum ToolType {
    TOOL_INSPECT = 0,
    TOOL_ROAD,
    TOOL_POWER_LINE,
    TOOL_ZONE_RESIDENTIAL,
    TOOL_ZONE_COMMERCIAL,
    TOOL_ZONE_INDUSTRIAL,
    TOOL_COAL_PLANT,
    TOOL_SOLAR_PLANT,
    TOOL_PARK,
    TOOL_POLICE,
    TOOL_SCHOOL,
    TOOL_DEMOLISH,
    TOOL_COUNT
} ToolType;

typedef enum ToolShape {
    SHAPE_NONE = 0,
    SHAPE_LINE,
    SHAPE_AREA,
    SHAPE_FOOTPRINT
} ToolShape;

typedef struct ToolDef {
    const char  *name;
    const char  *description;
    ToolShape    shape;
    BuildingType building;  /* prédio colocado (ou BUILDING_NONE) */
    ZoneType     zone;      /* zona aplicada (ou ZONE_NONE) */
} ToolDef;

typedef enum ToolResult {
    TOOL_RESULT_NONE = 0,     /* nada aconteceu neste quadro */
    TOOL_RESULT_DONE,         /* construiu/demoliu */
    TOOL_RESULT_NO_MONEY,
    TOOL_RESULT_INVALID,      /* local inválido */
    TOOL_RESULT_SELECTED      /* inspeção: tile selecionado */
} ToolResult;

typedef struct ToolState {
    ToolType   active;
    bool       dragging;
    TileCoord  dragStart;
    TileCoord  cursor;
    bool       hasCursor;

    /* Seleção atual (recalculada a cada quadro) */
    TileCoord *selection;
    bool      *selectionValid;
    int        selectionCount;
    int        selectionCapacity;
    int        previewCost;
    int        previewValidCount;

    /* Último tile clicado com a ferramenta de inspeção */
    TileCoord  inspected;
    bool       hasInspected;

    /* Último resultado aplicado (para mensagens) */
    int        lastCost;
    int        lastCount;
} ToolState;

const ToolDef *tool_def(ToolType type);
int            tool_unit_cost(ToolType type);   /* custo por tile (ou do prédio) */

bool tool_init(ToolState *tools, int mapWidth, int mapHeight);
void tool_free(ToolState *tools);
void tool_select(ToolState *tools, ToolType type);
void tool_cancel(ToolState *tools);

/*
 * Atualiza a ferramenta com a entrada do mouse.
 *   mouseOnMap: o mouse está sobre o mapa (fora da interface)
 *   hasTile/tile: tile sob o mouse
 */
ToolResult tool_update(ToolState *tools, City *city, bool mouseOnMap, bool hasTile, TileCoord tile);

/* Verifica um único tile (usado pela prévia e pelos testes) */
bool tool_tile_valid(ToolType type, const Map *map, int x, int y);

/* Aplica a ferramenta numa lista de tiles (usado por tool_update e pelos testes) */
ToolResult tool_apply(ToolState *tools, City *city);

/* Recalcula a seleção para um arraste de "start" até "end" */
void tool_build_selection(ToolState *tools, const City *city, TileCoord start, TileCoord end);

#endif /* TOOLS_H */
