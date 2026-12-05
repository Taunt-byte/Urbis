/*
 * overlay.h - Mapas de informação (camadas coloridas sobre o mapa)
 */
#ifndef OVERLAY_H
#define OVERLAY_H

#include <stdbool.h>
#include "raylib.h"
#include "map.h"

typedef enum OverlayType {
    OVERLAY_NONE = 0,
    OVERLAY_POWER,
    OVERLAY_POLLUTION,
    OVERLAY_LAND_VALUE,
    OVERLAY_POLICE,
    OVERLAY_EDUCATION,
    OVERLAY_ROAD_ACCESS,
    OVERLAY_COUNT
} OverlayType;

const char *overlay_name(OverlayType type);

/* Cor do overlay para um tile; devolve false se o tile não deve ser pintado */
bool overlay_tile_color(OverlayType type, const Tile *tile, Color *out);

/* Cores das pontas da legenda (valor baixo e alto) e seus rótulos */
void overlay_legend(OverlayType type, Color *low, Color *high, const char **lowLabel, const char **highLabel);

#endif /* OVERLAY_H */
