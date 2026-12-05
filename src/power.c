/*
 * power.c - Implementação da rede elétrica (busca em largura por rede)
 */
#include "power.h"

#include <stdlib.h>
#include <string.h>

int power_tile_consumption(const Tile *tile)
{
    if (tile->zone != ZONE_NONE) {
        return tile->density * zone_def(tile->zone)->powerPerDensity;
    }
    if (tile->building != BUILDING_NONE && map_tile_is_origin(tile)) {
        return building_def(tile->building)->powerConsumption;
    }
    return 0;
}

static int tile_production(const Tile *tile)
{
    if (tile->building == BUILDING_NONE || !map_tile_is_origin(tile)) return 0;
    return building_def(tile->building)->powerProduction;
}

void power_update(Map *map, PowerStats *stats)
{
    const int count = map->width * map->height;
    PowerStats result = { 0, 0, 0, 0 };
    if (count <= 0) {
        if (stats) *stats = result;
        return;
    }

    for (int i = 0; i < count; i++) {
        map->tiles[i].flags &= (unsigned char)~TILE_FLAG_POWERED;
        result.demand += power_tile_consumption(&map->tiles[i]);
        result.supply += tile_production(&map->tiles[i]);
    }

    int           *queue   = (int *)malloc(sizeof(int) * (size_t)count);
    unsigned char *visited = (unsigned char *)calloc((size_t)count, 1);
    if (queue == NULL || visited == NULL) {
        free(queue);
        free(visited);
        if (stats) *stats = result;
        return;
    }

    static const int DX[4] = { 1, -1, 0, 0 };
    static const int DY[4] = { 0, 0, 1, -1 };

    for (int start = 0; start < count; start++) {
        if (visited[start] || tile_production(&map->tiles[start]) == 0) continue;

        /* 1) Busca em largura: descobre a rede inteira e sua capacidade */
        int head = 0, tail = 0, capacity = 0;
        queue[tail++] = start;
        visited[start] = 1;

        while (head < tail) {
            int index = queue[head++];
            int x = index % map->width;
            int y = index / map->width;
            capacity += tile_production(&map->tiles[index]);

            for (int d = 0; d < 4; d++) {
                int nx = x + DX[d], ny = y + DY[d];
                if (!map_in_bounds(map, nx, ny)) continue;
                int ni = ny * map->width + nx;
                if (visited[ni] || !map_tile_conducts_power(&map->tiles[ni])) continue;
                visited[ni] = 1;
                queue[tail++] = ni;
            }
        }

        /* 2) Distribui a energia na ordem da busca (mais perto da usina primeiro) */
        int used = 0;
        for (int i = 0; i < tail; i++) {
            Tile *tile = &map->tiles[queue[i]];
            int need = power_tile_consumption(tile);
            if (used + need <= capacity) {
                used += need;
                tile->flags |= TILE_FLAG_POWERED;
            }
        }
        result.consumed += used;
    }

    /* 3) Partes de prédios grandes seguem o estado da origem */
    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            Tile *tile = &map->tiles[y * map->width + x];
            if (tile->building == BUILDING_NONE || map_tile_is_origin(tile)) continue;
            TileCoord o = map_building_origin(map, x, y);
            const Tile *origin = map_get_tile_const(map, o.x, o.y);
            if (origin && (origin->flags & TILE_FLAG_POWERED)) tile->flags |= TILE_FLAG_POWERED;
            else tile->flags &= (unsigned char)~TILE_FLAG_POWERED;
        }
    }

    for (int i = 0; i < count; i++) {
        const Tile *tile = &map->tiles[i];
        if (tile->zone != ZONE_NONE && tile->density > 0 && !(tile->flags & TILE_FLAG_POWERED)) {
            result.unpoweredBuildings++;
        }
    }

    free(queue);
    free(visited);
    if (stats) *stats = result;
}
