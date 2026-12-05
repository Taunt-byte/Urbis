/*
 * map.c - Implementação do módulo do mapa
 */
#include "map.h"
#include "common.h"

#include <stdlib.h>
#include <math.h>

static const Color TERRAIN_COLORS[TERRAIN_COUNT] = {
    { 52, 114, 186, 255 },  /* água     */
    { 222, 204, 140, 255 }, /* areia    */
    { 96, 166, 78, 255 },   /* grama    */
    { 74, 140, 62, 255 },   /* floresta (chão) */
};

static const char *TERRAIN_NAMES[TERRAIN_COUNT] = {
    "Água", "Areia", "Grama", "Floresta"
};

/* ------------------------------------------------------------------ */
/* Geração procedural (value noise + fBm)                             */
/* ------------------------------------------------------------------ */
static unsigned int hash2d(int x, int y, unsigned int seed)
{
    unsigned int h = seed;
    h ^= (unsigned int)x * 0x27d4eb2dU;
    h = (h ^ (h >> 15)) * 0x85ebca6bU;
    h ^= (unsigned int)y * 0x165667b1U;
    h = (h ^ (h >> 13)) * 0xc2b2ae35U;
    h ^= h >> 16;
    return h;
}

static float hash_to_unit(unsigned int h)
{
    return (float)(h & 0xFFFFFFU) / (float)0xFFFFFFU;
}

static float smoothstep_unit(float t)
{
    return t * t * (3.0f - 2.0f * t);
}

static float value_noise(float x, float y, unsigned int seed)
{
    int   x0 = (int)floorf(x);
    int   y0 = (int)floorf(y);
    float tx = smoothstep_unit(x - (float)x0);
    float ty = smoothstep_unit(y - (float)y0);

    float a = hash_to_unit(hash2d(x0,     y0,     seed));
    float b = hash_to_unit(hash2d(x0 + 1, y0,     seed));
    float c = hash_to_unit(hash2d(x0,     y0 + 1, seed));
    float d = hash_to_unit(hash2d(x0 + 1, y0 + 1, seed));

    return lerpf(lerpf(a, b, tx), lerpf(c, d, tx), ty);
}

static float fbm(float x, float y, unsigned int seed, int octaves)
{
    float sum = 0.0f, amplitude = 1.0f, frequency = 1.0f, norm = 0.0f;
    for (int i = 0; i < octaves; i++) {
        sum  += value_noise(x * frequency, y * frequency, seed + (unsigned int)i * 101U) * amplitude;
        norm += amplitude;
        amplitude *= 0.5f;
        frequency *= 2.0f;
    }
    return sum / norm;
}

static void map_generate_terrain(Map *map)
{
    const float cx = (float)map->width  * 0.5f;
    const float cy = (float)map->height * 0.5f;
    const float maxDist = sqrtf(cx * cx + cy * cy);

    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            /* Elevação: ruído + leve elevação no centro (mais terra no meio, mais água nas bordas) */
            float elevation = fbm((float)x / 18.0f, (float)y / 18.0f, map->seed, 4);
            float dx = (float)x - cx, dy = (float)y - cy;
            float distNorm = sqrtf(dx * dx + dy * dy) / maxDist;
            elevation += 0.30f * (0.45f - distNorm);

            /* Umidade: decide onde nasce floresta */
            float moisture = fbm((float)x / 10.0f, (float)y / 10.0f, map->seed ^ 0x9E3779B9U, 3);

            Tile *tile = &map->tiles[y * map->width + x];
            if (elevation < 0.40f)                           tile->terrain = TERRAIN_WATER;
            else if (elevation < 0.435f)                     tile->terrain = TERRAIN_SAND;
            else if (moisture > 0.60f && elevation > 0.46f)  tile->terrain = TERRAIN_FOREST;
            else                                             tile->terrain = TERRAIN_GRASS;

            tile->variation = (unsigned char)(hash2d(x, y, map->seed + 7U) & 0xFFU);
        }
    }
}

/* ------------------------------------------------------------------ */
/* Ciclo de vida                                                      */
/* ------------------------------------------------------------------ */
bool map_init_empty(Map *map, int width, int height, unsigned int seed)
{
    if (map == NULL) return false;
    if (width < MAP_MIN_SIZE || height < MAP_MIN_SIZE) return false;
    if (width > MAP_MAX_SIZE || height > MAP_MAX_SIZE) return false;

    /* calloc zera tudo: BUILDING_NONE, ZONE_NONE, densidade 0, sem flags */
    map->tiles = (Tile *)calloc((size_t)width * (size_t)height, sizeof(Tile));
    if (map->tiles == NULL) return false;

    map->width  = width;
    map->height = height;
    map->seed   = seed;
    return true;
}

bool map_init(Map *map, int width, int height, unsigned int seed)
{
    if (!map_init_empty(map, width, height, seed)) return false;
    map_generate_terrain(map);
    return true;
}

void map_free(Map *map)
{
    if (map == NULL) return;
    free(map->tiles);
    map->tiles  = NULL;
    map->width  = 0;
    map->height = 0;
}

/* ------------------------------------------------------------------ */
/* Consulta                                                           */
/* ------------------------------------------------------------------ */
bool map_in_bounds(const Map *map, int x, int y)
{
    return x >= 0 && y >= 0 && x < map->width && y < map->height;
}

Tile *map_get_tile(Map *map, int x, int y)
{
    if (!map_in_bounds(map, x, y)) return NULL;
    return &map->tiles[y * map->width + x];
}

const Tile *map_get_tile_const(const Map *map, int x, int y)
{
    if (!map_in_bounds(map, x, y)) return NULL;
    return &map->tiles[y * map->width + x];
}

Vector2 map_world_size(const Map *map)
{
    return (Vector2){ (float)(map->width * TILE_SIZE), (float)(map->height * TILE_SIZE) };
}

bool map_tile_is_land(const Tile *tile)
{
    return tile->terrain != TERRAIN_WATER;
}

bool map_tile_is_empty(const Tile *tile)
{
    return map_tile_is_land(tile)
        && tile->building == BUILDING_NONE
        && tile->zone == ZONE_NONE
        && (tile->flags & TILE_FLAG_POWER_LINE) == 0;
}

bool map_tile_is_origin(const Tile *tile)
{
    return tile->partX == 0 && tile->partY == 0;
}

bool map_tile_conducts_power(const Tile *tile)
{
    if (tile->flags & TILE_FLAG_POWER_LINE) return true;
    if (tile->zone != ZONE_NONE) return true;
    if (tile->building != BUILDING_NONE) return building_def(tile->building)->conductsPower;
    return false;
}

TileCoord map_building_origin(const Map *map, int x, int y)
{
    const Tile *tile = map_get_tile_const(map, x, y);
    if (tile == NULL) return (TileCoord){ x, y };
    return (TileCoord){ x - tile->partX, y - tile->partY };
}

bool map_world_to_tile(const Map *map, Vector2 world, TileCoord *out)
{
    if (world.x < 0.0f || world.y < 0.0f) return false;

    int tx = (int)(world.x / (float)TILE_SIZE);
    int ty = (int)(world.y / (float)TILE_SIZE);
    if (!map_in_bounds(map, tx, ty)) return false;

    if (out != NULL) {
        out->x = tx;
        out->y = ty;
    }
    return true;
}

Vector2 map_tile_to_world(TileCoord tile)
{
    return (Vector2){ (float)(tile.x * TILE_SIZE), (float)(tile.y * TILE_SIZE) };
}

/* ------------------------------------------------------------------ */
/* Cores e nomes                                                      */
/* ------------------------------------------------------------------ */
Color map_terrain_color(TerrainType terrain)
{
    if (terrain < 0 || terrain >= TERRAIN_COUNT) return MAGENTA;
    return TERRAIN_COLORS[terrain];
}

const char *map_terrain_name(TerrainType terrain)
{
    if (terrain < 0 || terrain >= TERRAIN_COUNT) return "?";
    return TERRAIN_NAMES[terrain];
}
