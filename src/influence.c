/*
 * influence.c - Implementação dos mapas de influência
 */
#include "influence.h"
#include "common.h"

#include <stdlib.h>
#include <math.h>

void influence_update_road_access(Map *map)
{
    const int count = map->width * map->height;
    for (int i = 0; i < count; i++) {
        map->tiles[i].flags &= (unsigned char)~TILE_FLAG_ROAD_ACCESS;
    }

    const int r = ROAD_ACCESS_DISTANCE;
    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            if (map->tiles[y * map->width + x].building != BUILDING_ROAD) continue;
            for (int yy = y - r; yy <= y + r; yy++) {
                for (int xx = x - r; xx <= x + r; xx++) {
                    Tile *t = map_get_tile(map, xx, yy);
                    if (t) t->flags |= TILE_FLAG_ROAD_ACCESS;
                }
            }
        }
    }
}

/* Soma uma "mancha" circular com queda linear a partir de (cx, cy) */
static void splat(int *field, const Map *map, float cx, float cy, int radius, int strength)
{
    if (radius <= 0 || strength == 0) return;

    int x0 = (int)floorf(cx - (float)radius), x1 = (int)ceilf(cx + (float)radius);
    int y0 = (int)floorf(cy - (float)radius), y1 = (int)ceilf(cy + (float)radius);

    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            if (!map_in_bounds(map, x, y)) continue;
            float dx = ((float)x + 0.5f) - cx;
            float dy = ((float)y + 0.5f) - cy;
            float dist = sqrtf(dx * dx + dy * dy);
            if (dist > (float)radius + 0.5f) continue;
            float falloff = 1.0f - dist / ((float)radius + 1.0f);
            field[y * map->width + x] += (int)((float)strength * falloff);
        }
    }
}

static bool terrain_nearby(const Map *map, int x, int y, int radius, TerrainType terrain)
{
    for (int yy = y - radius; yy <= y + radius; yy++) {
        for (int xx = x - radius; xx <= x + radius; xx++) {
            const Tile *t = map_get_tile_const(map, xx, yy);
            if (t && t->terrain == terrain) return true;
        }
    }
    return false;
}

void influence_update(Map *map)
{
    const int count = map->width * map->height;

    /* 4 campos inteiros num único bloco */
    int *buffer = (int *)calloc((size_t)count * 4U, sizeof(int));
    if (buffer == NULL) return;
    int *pollution = buffer;
    int *police    = buffer + count;
    int *education = buffer + count * 2;
    int *parks     = buffer + count * 3;

    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            const Tile *tile = &map->tiles[y * map->width + x];

            if (tile->zone != ZONE_NONE && tile->density > 0) {
                int p = zone_def(tile->zone)->pollutionPerDensity * tile->density;
                splat(pollution, map, (float)x + 0.5f, (float)y + 0.5f, 3 + tile->density, p);
            }

            if (tile->building == BUILDING_NONE || !map_tile_is_origin(tile)) continue;

            const BuildingDef *def = building_def(tile->building);
            float cx = (float)x + (float)def->width  * 0.5f;
            float cy = (float)y + (float)def->height * 0.5f;

            splat(pollution, map, cx, cy, def->pollutionRadius, def->pollution);

            /* Serviços que consomem energia só funcionam se estiverem ligados */
            if (def->powerConsumption > 0 && !(tile->flags & TILE_FLAG_POWERED)) continue;

            switch (def->service) {
                case SERVICE_POLICE:    splat(police,    map, cx, cy, def->serviceRadius, def->serviceStrength); break;
                case SERVICE_EDUCATION: splat(education, map, cx, cy, def->serviceRadius, def->serviceStrength); break;
                case SERVICE_PARK:      splat(parks,     map, cx, cy, def->serviceRadius, def->serviceStrength); break;
                case SERVICE_NONE:      break;
            }
        }
    }

    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            int i = y * map->width + x;
            Tile *tile = &map->tiles[i];

            tile->pollution = clamp_u8(pollution[i]);
            tile->police    = clamp_u8(police[i]);
            tile->education = clamp_u8(education[i]);

            int value = 70;
            if (terrain_nearby(map, x, y, 2, TERRAIN_WATER))  value += 40;
            if (terrain_nearby(map, x, y, 2, TERRAIN_FOREST)) value += 20;
            value += parks[i];
            value += (tile->police * 15) / 100;
            value += (tile->education * 20) / 100;
            value -= (tile->pollution * 70) / 100;
            tile->landValue = clamp_u8(value);
        }
    }

    free(buffer);
}
