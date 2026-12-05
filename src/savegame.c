/*
 * savegame.c - Implementação do save (little-endian, campo a campo)
 */
#include "savegame.h"

#include <stdio.h>
#include <string.h>

static const char SAVE_MAGIC[4] = { 'U', 'R', 'B', 'S' };

/* ------------------------------------------------------------------ */
/* Escrita/leitura de inteiros independente da plataforma             */
/* ------------------------------------------------------------------ */
static bool write_u8(FILE *f, unsigned int v)
{
    unsigned char b = (unsigned char)v;
    return fwrite(&b, 1, 1, f) == 1;
}

static bool write_i32(FILE *f, long long v)
{
    unsigned long long u = (unsigned long long)v;
    unsigned char b[4] = { (unsigned char)u, (unsigned char)(u >> 8), (unsigned char)(u >> 16), (unsigned char)(u >> 24) };
    return fwrite(b, 1, 4, f) == 4;
}

static bool write_i64(FILE *f, long long v)
{
    unsigned long long u = (unsigned long long)v;
    unsigned char b[8];
    for (int i = 0; i < 8; i++) b[i] = (unsigned char)(u >> (8 * i));
    return fwrite(b, 1, 8, f) == 8;
}

static bool read_u8(FILE *f, unsigned char *out)
{
    return fread(out, 1, 1, f) == 1;
}

static bool read_i32(FILE *f, int *out)
{
    unsigned char b[4];
    if (fread(b, 1, 4, f) != 4) return false;
    unsigned int u = (unsigned int)b[0] | ((unsigned int)b[1] << 8) | ((unsigned int)b[2] << 16) | ((unsigned int)b[3] << 24);
    *out = (int)u;
    return true;
}

static bool read_i64(FILE *f, long long *out)
{
    unsigned char b[8];
    if (fread(b, 1, 8, f) != 8) return false;
    unsigned long long u = 0;
    for (int i = 0; i < 8; i++) u |= (unsigned long long)b[i] << (8 * i);
    *out = (long long)u;
    return true;
}

/* ------------------------------------------------------------------ */
bool savegame_exists(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL) return false;
    fclose(f);
    return true;
}

static bool write_report(FILE *f, const MonthlyReport *r)
{
    bool ok = true;
    for (int z = 0; z < ZONE_COUNT; z++) ok = ok && write_i32(f, r->taxIncome[z]);
    ok = ok && write_i32(f, r->roadUpkeep) && write_i32(f, r->powerUpkeep) && write_i32(f, r->serviceUpkeep);
    ok = ok && write_i32(f, r->income) && write_i32(f, r->expenses) && write_i32(f, r->balance);
    return ok;
}

static bool read_report(FILE *f, MonthlyReport *r)
{
    bool ok = true;
    for (int z = 0; z < ZONE_COUNT; z++) ok = ok && read_i32(f, &r->taxIncome[z]);
    ok = ok && read_i32(f, &r->roadUpkeep) && read_i32(f, &r->powerUpkeep) && read_i32(f, &r->serviceUpkeep);
    ok = ok && read_i32(f, &r->income) && read_i32(f, &r->expenses) && read_i32(f, &r->balance);
    return ok;
}

bool savegame_save(const City *city, const char *path)
{
    /* Grava num arquivo temporário e só depois substitui o save antigo */
    char tmpPath[512];
    snprintf(tmpPath, sizeof(tmpPath), "%s.tmp", path);

    FILE *f = fopen(tmpPath, "wb");
    if (f == NULL) return false;

    const Map *map = &city->map;
    const Economy *eco = &city->economy;
    bool ok = fwrite(SAVE_MAGIC, 1, 4, f) == 4;

    ok = ok && write_i32(f, SAVE_VERSION);
    ok = ok && write_i32(f, map->width) && write_i32(f, map->height) && write_i32(f, (long long)map->seed);
    ok = ok && write_i32(f, city->date.day) && write_i32(f, city->date.month) && write_i32(f, city->date.year);
    ok = ok && write_i32(f, city->speed) && write_i32(f, (long long)city->rng) && write_i32(f, city->milestoneIndex);

    ok = ok && write_i64(f, eco->money);
    for (int z = 0; z < ZONE_COUNT; z++) ok = ok && write_i32(f, eco->taxRate[z]);
    ok = ok && write_i32(f, eco->historyCount);
    for (int i = 0; i < ECONOMY_HISTORY; i++) ok = ok && write_i32(f, eco->history[i]);
    ok = ok && write_report(f, &eco->lastReport);

    for (int i = 0; ok && i < map->width * map->height; i++) {
        const Tile *t = &map->tiles[i];
        ok = write_u8(f, (unsigned int)t->terrain) && write_u8(f, (unsigned int)t->building) && write_u8(f, (unsigned int)t->zone)
          && write_u8(f, t->density) && write_u8(f, t->partX) && write_u8(f, t->partY)
          && write_u8(f, t->flags & TILE_FLAGS_PERSISTENT) && write_u8(f, t->variation) && write_u8(f, t->neglect);
    }

    ok = (fclose(f) == 0) && ok;
    if (!ok) {
        remove(tmpPath);
        return false;
    }

    remove(path);
    if (rename(tmpPath, path) != 0) {
        remove(tmpPath);
        return false;
    }
    return true;
}

bool savegame_load(const char *path, City *out)
{
    memset(out, 0, sizeof(*out));

    FILE *f = fopen(path, "rb");
    if (f == NULL) return false;

    char magic[4];
    int version = 0, width = 0, height = 0, seed = 0, speed = 0, rng = 0;
    bool ok = fread(magic, 1, 4, f) == 4 && memcmp(magic, SAVE_MAGIC, 4) == 0;
    ok = ok && read_i32(f, &version) && version == SAVE_VERSION;
    ok = ok && read_i32(f, &width) && read_i32(f, &height) && read_i32(f, &seed);
    ok = ok && map_init_empty(&out->map, width, height, (unsigned int)seed);
    if (!ok) {
        fclose(f);
        memset(out, 0, sizeof(*out));
        return false;
    }

    Economy *eco = &out->economy;
    ok = read_i32(f, &out->date.day) && read_i32(f, &out->date.month) && read_i32(f, &out->date.year);
    ok = ok && read_i32(f, &speed) && read_i32(f, &rng) && read_i32(f, &out->milestoneIndex);
    ok = ok && read_i64(f, &eco->money);
    for (int z = 0; z < ZONE_COUNT; z++) ok = ok && read_i32(f, &eco->taxRate[z]);
    ok = ok && read_i32(f, &eco->historyCount);
    for (int i = 0; i < ECONOMY_HISTORY; i++) ok = ok && read_i32(f, &eco->history[i]);
    ok = ok && read_report(f, &eco->lastReport);

    for (int i = 0; ok && i < width * height; i++) {
        Tile *t = &out->map.tiles[i];
        unsigned char terrain, building, zone;
        ok = read_u8(f, &terrain) && read_u8(f, &building) && read_u8(f, &zone)
          && read_u8(f, &t->density) && read_u8(f, &t->partX) && read_u8(f, &t->partY)
          && read_u8(f, &t->flags) && read_u8(f, &t->variation) && read_u8(f, &t->neglect);
        /* Valida para não aceitar um arquivo corrompido */
        ok = ok && terrain < TERRAIN_COUNT && building < BUILDING_COUNT && zone < ZONE_COUNT && t->density <= ZONE_MAX_DENSITY;
        if (!ok) break;
        t->terrain  = (TerrainType)terrain;
        t->building = (BuildingType)building;
        t->zone     = (ZoneType)zone;
        t->flags   &= TILE_FLAGS_PERSISTENT;
    }
    fclose(f);

    ok = ok && out->date.month >= 0 && out->date.month < 12 && out->date.day >= 1 && out->date.day <= CITY_DAYS_PER_MONTH;
    ok = ok && speed >= 0 && speed < SPEED_COUNT && eco->historyCount >= 0 && eco->historyCount <= ECONOMY_HISTORY;
    if (!ok) {
        map_free(&out->map);
        memset(out, 0, sizeof(*out));
        return false;
    }

    out->speed = (SimSpeed)speed;
    out->rng   = (unsigned int)rng;
    city_refresh(out);
    return true;
}
