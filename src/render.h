/*
 * render.h - Desenho do mundo (terreno, estradas, zonas, prédios)
 *
 * Tudo aqui é desenhado em coordenadas de mundo, então deve ser
 * chamado entre cam_begin() e cam_end().
 */
#ifndef RENDER_H
#define RENDER_H

#include <stdbool.h>
#include "raylib.h"
#include "city.h"
#include "tools.h"
#include "overlay.h"

typedef struct RenderParams {
    Rectangle        visibleWorld;
    float            zoom;
    bool             showGrid;
    OverlayType      overlay;
    const ToolState *tools;        /* pode ser NULL */
    TileCoord        hovered;
    bool             hasHovered;
    double           time;         /* para animações (fumaça, alertas) */
} RenderParams;

void render_world(const City *city, const RenderParams *params);

#endif /* RENDER_H */
