/*
 * minimap.h - Minimapa (uma textura com 1 pixel por tile)
 *
 * Também é usado no menu principal para mostrar a prévia do terreno.
 */
#ifndef MINIMAP_H
#define MINIMAP_H

#include <stdbool.h>
#include "raylib.h"
#include "map.h"
#include "overlay.h"

#define MINIMAP_SIZE 168   /* lado do minimapa na tela, em pixels */

typedef struct Minimap {
    Texture2D texture;
    Color    *pixels;
    int       width;
    int       height;
    bool      loaded;
} Minimap;

bool minimap_init(Minimap *minimap, const Map *map);
void minimap_free(Minimap *minimap);
void minimap_refresh(Minimap *minimap, const Map *map, OverlayType overlay);

/* Retângulo do minimapa no canto inferior direito da área do mapa */
Rectangle minimap_screen_rect(Rectangle viewport);

/* Desenha a textura (e, se viewWorld não for NULL, o retângulo da câmera) */
void minimap_draw(const Minimap *minimap, const Map *map, Rectangle dst, const Rectangle *viewWorld);

/* Converte um ponto do minimapa em coordenada de mundo */
Vector2 minimap_to_world(const Map *map, Rectangle dst, Vector2 screenPoint);

Color minimap_tile_color(const Tile *tile);

#endif /* MINIMAP_H */
