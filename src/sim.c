/*
 * sim.c - Implementação do crescimento e da demanda
 */
#include "sim.h"
#include "common.h"

#include <string.h>

#define NEGLECT_MONTHS_TO_DECAY 3
#define TAX_NEUTRAL_RATE        7

/* Ajustes de balanceamento da demanda */
#define WORKER_RATIO            0.5f   /* fração dos moradores que trabalha */
#define COMMERCE_PER_RESIDENT   0.18f  /* empregos comerciais desejados por morador */
#define INDUSTRY_PER_RESIDENT   0.30f  /* empregos industriais desejados por morador */
#define DEMAND_BASE             0.35f
#define DEMAND_GAIN             1.5f

void sim_compute_stats(const Map *map, CityStats *stats)
{
    memset(stats, 0, sizeof(*stats));
    const int count = map->width * map->height;

    for (int i = 0; i < count; i++) {
        const Tile *tile = &map->tiles[i];

        if (tile->building == BUILDING_ROAD) stats->roads++;
        if (tile->flags & TILE_FLAG_POWER_LINE) stats->powerLines++;
        if (tile->zone == ZONE_NONE) continue;

        stats->zoned[tile->zone]++;
        if (tile->density > 0) stats->developed[tile->zone]++;

        int capacity = zone_def(tile->zone)->capacity[tile->density];
        switch (tile->zone) {
            case ZONE_RESIDENTIAL: stats->population     += capacity; break;
            case ZONE_COMMERCIAL:  stats->commercialJobs += capacity; break;
            case ZONE_INDUSTRIAL:  stats->industrialJobs += capacity; break;
            default: break;
        }
    }
}

static float tax_effect(int rate)
{
    int diff = rate - TAX_NEUTRAL_RATE;
    return diff > 0 ? -0.06f * (float)diff : -0.04f * (float)diff;
}

void sim_compute_demand(const CityStats *stats, const int taxRates[ZONE_COUNT], Demand *demand)
{
    float population = (float)stats->population;
    float workers    = population * WORKER_RATIO;
    float jobs       = (float)(stats->commercialJobs + stats->industrialJobs);
    float com        = (float)stats->commercialJobs;
    float ind        = (float)stats->industrialJobs;

    /*
     * Cada demanda = base + diferença relativa entre o que falta e o que existe.
     *   Residencial: sobe quando há mais empregos que trabalhadores.
     *   Comercial:   sobe quando há moradores (clientes) sem comércio.
     *   Industrial:  sobe quando há moradores (mão de obra) sem indústria.
     * Usar diferenças relativas evita um "teto" de população.
     */
    float res = DEMAND_BASE + DEMAND_GAIN * (jobs - workers) / (workers + 40.0f);
    float c   = DEMAND_BASE + DEMAND_GAIN * (population * COMMERCE_PER_RESIDENT - com) / (com + 30.0f);
    float i   = DEMAND_BASE + DEMAND_GAIN * (population * INDUSTRY_PER_RESIDENT - ind) / (ind + 30.0f);

    demand->residential = clampf(res + tax_effect(taxRates[ZONE_RESIDENTIAL]), -1.0f, 1.0f);
    demand->commercial  = clampf(c   + tax_effect(taxRates[ZONE_COMMERCIAL]),  -1.0f, 1.0f);
    demand->industrial  = clampf(i   + tax_effect(taxRates[ZONE_INDUSTRIAL]),  -1.0f, 1.0f);
}

float sim_demand_for_zone(const Demand *demand, ZoneType zone)
{
    switch (zone) {
        case ZONE_RESIDENTIAL: return demand->residential;
        case ZONE_COMMERCIAL:  return demand->commercial;
        case ZONE_INDUSTRIAL:  return demand->industrial;
        default:               return 0.0f;
    }
}

float sim_tile_desirability(const Tile *tile)
{
    float land      = ((float)tile->landValue - 100.0f) / 155.0f;  /* ~ -0.6 a 1 */
    float pollution = (float)tile->pollution / 255.0f;
    float police    = (float)tile->police / 255.0f;
    float education = (float)tile->education / 255.0f;

    switch (tile->zone) {
        case ZONE_RESIDENTIAL: return land * 0.6f - pollution * 0.9f + police * 0.2f + education * 0.3f;
        case ZONE_COMMERCIAL:  return land * 0.6f - pollution * 0.3f + police * 0.2f;
        case ZONE_INDUSTRIAL:  return 0.2f + police * 0.1f;
        default:               return 0.0f;
    }
}

static void grow_tile(Tile *tile, const Demand *demand, unsigned int *rng)
{
    bool hasRoad  = (tile->flags & TILE_FLAG_ROAD_ACCESS) != 0;
    bool hasPower = (tile->flags & TILE_FLAG_POWERED) != 0;

    if (!hasRoad || !hasPower) {
        if (tile->density > 0 && ++tile->neglect >= NEGLECT_MONTHS_TO_DECAY) {
            tile->density--;
            tile->neglect = 0;
        }
        return;
    }
    tile->neglect = 0;

    float score = sim_demand_for_zone(demand, tile->zone) + sim_tile_desirability(tile) * 0.5f;

    /* Densidades maiores exigem uma pontuação maior */
    float threshold = 0.25f * (float)tile->density;
    if (tile->density < ZONE_MAX_DENSITY && score > threshold) {
        if (rng_float(rng) < (score - threshold) * 0.8f + 0.1f) tile->density++;
    } else if (tile->density > 0 && score < -0.3f) {
        if (rng_float(rng) < 0.25f) tile->density--;
    }
}

void sim_grow_rows(Map *map, const Demand *demand, int rowStart, int rowEnd, unsigned int *rng)
{
    rowStart = clampi(rowStart, 0, map->height);
    rowEnd   = clampi(rowEnd, 0, map->height);

    for (int y = rowStart; y < rowEnd; y++) {
        for (int x = 0; x < map->width; x++) {
            Tile *tile = &map->tiles[y * map->width + x];
            if (tile->zone != ZONE_NONE) grow_tile(tile, demand, rng);
        }
    }
}
