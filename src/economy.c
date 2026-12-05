/*
 * economy.c - Implementação da economia
 */
#include "economy.h"
#include "common.h"

#include <string.h>

/* Quanto cada morador/emprego paga por mês com 100% de imposto */
#define TAX_BASE_PER_UNIT 5

void economy_init(Economy *economy)
{
    memset(economy, 0, sizeof(*economy));
    economy->money = ECONOMY_START_MONEY;
    for (int z = 0; z < ZONE_COUNT; z++) economy->taxRate[z] = ECONOMY_DEFAULT_TAX;
}

bool economy_can_afford(const Economy *economy, int cost)
{
    return cost <= 0 || economy->money >= (long long)cost;
}

bool economy_spend(Economy *economy, int cost)
{
    if (!economy_can_afford(economy, cost)) return false;
    economy->money -= cost;
    return true;
}

void economy_change_tax(Economy *economy, ZoneType zone, int delta)
{
    if (zone <= ZONE_NONE || zone >= ZONE_COUNT) return;
    economy->taxRate[zone] = clampi(economy->taxRate[zone] + delta, ECONOMY_MIN_TAX, ECONOMY_MAX_TAX);
}

void economy_estimate(const Economy *economy, const Map *map, const CityStats *stats, MonthlyReport *out)
{
    memset(out, 0, sizeof(*out));

    out->taxIncome[ZONE_RESIDENTIAL] = stats->population     * economy->taxRate[ZONE_RESIDENTIAL] * TAX_BASE_PER_UNIT / 100;
    out->taxIncome[ZONE_COMMERCIAL]  = stats->commercialJobs * economy->taxRate[ZONE_COMMERCIAL]  * TAX_BASE_PER_UNIT / 100;
    out->taxIncome[ZONE_INDUSTRIAL]  = stats->industrialJobs * economy->taxRate[ZONE_INDUSTRIAL]  * TAX_BASE_PER_UNIT / 100;

    out->roadUpkeep  = stats->roads * UPKEEP_ROAD;
    out->powerUpkeep = (stats->powerLines / 2) * UPKEEP_POWER_LINE_PER_2;

    const int count = map->width * map->height;
    for (int i = 0; i < count; i++) {
        const Tile *tile = &map->tiles[i];
        if (tile->building == BUILDING_NONE || tile->building == BUILDING_ROAD) continue;
        if (!map_tile_is_origin(tile)) continue;

        const BuildingDef *def = building_def(tile->building);
        if (def->powerProduction > 0) out->powerUpkeep   += def->upkeep;
        else                          out->serviceUpkeep += def->upkeep;
    }

    for (int z = 0; z < ZONE_COUNT; z++) out->income += out->taxIncome[z];
    out->expenses = out->roadUpkeep + out->powerUpkeep + out->serviceUpkeep;
    out->balance  = out->income - out->expenses;
}

void economy_close_month(Economy *economy, const Map *map, const CityStats *stats)
{
    economy_estimate(economy, map, stats, &economy->lastReport);
    economy->money += economy->lastReport.balance;

    if (economy->historyCount < ECONOMY_HISTORY) {
        economy->history[economy->historyCount++] = economy->lastReport.balance;
    } else {
        memmove(economy->history, economy->history + 1, sizeof(int) * (ECONOMY_HISTORY - 1));
        economy->history[ECONOMY_HISTORY - 1] = economy->lastReport.balance;
    }
}
