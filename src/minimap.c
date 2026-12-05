/*
 * minimap.c - Implementação do minimapa
 */
#include "minimap.h"
#include "common.h"

#include <stdlib.h>

Color minimap_tile_color(const Tile *tile)
{
    if (tile->zone != ZONE_NONE) {
        Color c = zone_def(tile->zone)->color;
        return tile->density == 0 ? color_mix(map_terrain_color(TERRAIN_GRASS), c, 0.5f)
                                  : color_shade(c, -25 * (tile->density - 1));
    }
    if (tile->building != BUILDING_NONE) return building_def(tile->building)->color;
    if (tile->flags & TILE_FLAG_POWER_LINE) return (Color){ 150, 120, 90, 255 };
    return map_terrain_color(tile->terrain);
}

bool minimap_init(Minimap *minimap, const Map *map)
{
    minimap->width  = map->width;
    minimap->height = map->height;
    minimap->pixels = (Color *)malloc(sizeof(Color) * (size_t)(map->width * map->height));
    minimap->loaded = false;
    if (minimap->pixels == NULL) return false;

    Image image = GenImageColor(map->width, map->height, BLACK);
    minimap->texture = LoadTextureFromImage(image);
    UnloadImage(image);
    minimap->loaded = minimap->texture.id != 0;

    minimap_refresh(minimap, map, OVERLAY_NONE);
    return minimap->loaded;
}

void minimap_free(Minimap *minimap)
{
    if (minimap->loaded) UnloadTexture(minimap->texture);
    free(minimap->pixels);
    minimap->pixels = NULL;
    minimap->loaded = false;
}

void minimap_refresh(Minimap *minimap, const Map *map, OverlayType overlay)
{
    if (!minimap->loaded || minimap->pixels == NULL) return;
    if (map->width != minimap->width || map->height != minimap->height) return;

    for (int i = 0; i < map->width * map->height; i++) {
        Color c = minimap_tile_color(&map->tiles[i]);
        Color o;
        if (overlay != OVERLAY_NONE && overlay_tile_color(overlay, &map->tiles[i], &o)) {
            c = color_mix(c, color_alpha(o, 255), (float)o.a / 255.0f);
        }
        minimap->pixels[i] = c;
    }
    UpdateTexture(minimap->texture, minimap->pixels);
}

Rectangle minimap_screen_rect(Rectangle viewport)
{
    const float margin = 12.0f;
    return (Rectangle){
        viewport.x + viewport.width - MINIMAP_SIZE - margin,
        viewport.y + viewport.height - MINIMAP_SIZE - margin,
        (float)MINIMAP_SIZE, (float)MINIMAP_SIZE
    };
}

void minimap_draw(const Minimap *minimap, const Map *map, Rectangle dst, const Rectangle *viewWorld)
{
    if (!minimap->loaded) return;

    DrawRectangleRec((Rectangle){ dst.x - 3, dst.y - 3, dst.width + 6, dst.height + 6 }, (Color){ 20, 22, 28, 230 });
    DrawTexturePro(minimap->texture,
                   (Rectangle){ 0, 0, (float)minimap->width, (float)minimap->height },
                   dst, (Vector2){ 0, 0 }, 0.0f, WHITE);

    if (viewWorld != NULL) {
        Vector2 size = map_world_size(map);
        float sx = dst.width / size.x, sy = dst.height / size.y;
        Rectangle r = {
            dst.x + viewWorld->x * sx, dst.y + viewWorld->y * sy,
            viewWorld->width * sx, viewWorld->height * sy
        };
        /* Recorta ao minimapa */
        float rx1 = clampf(r.x, dst.x, dst.x + dst.width), ry1 = clampf(r.y, dst.y, dst.y + dst.height);
        float rx2 = clampf(r.x + r.width, dst.x, dst.x + dst.width), ry2 = clampf(r.y + r.height, dst.y, dst.y + dst.height);
        DrawRectangleLinesEx((Rectangle){ rx1, ry1, rx2 - rx1, ry2 - ry1 }, 1.5f, WHITE);
    }
}

Vector2 minimap_to_world(const Map *map, Rectangle dst, Vector2 screenPoint)
{
    Vector2 size = map_world_size(map);
    return (Vector2){
        clampf((screenPoint.x - dst.x) / dst.width, 0.0f, 1.0f) * size.x,
        clampf((screenPoint.y - dst.y) / dst.height, 0.0f, 1.0f) * size.y
    };
}
