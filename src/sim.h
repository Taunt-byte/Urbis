/*
 * sim.h - Crescimento das zonas, estatísticas e demanda RCI
 *
 * Regras principais:
 *   - Uma zona só cresce com acesso a estrada E energia.
 *   - A chance de crescer depende da demanda do tipo de zona e da
 *     atratividade do tile (valor do terreno, poluição, serviços).
 *   - Sem energia/estrada por alguns meses, o prédio regride.
 */
#ifndef SIM_H
#define SIM_H

#include "map.h"

typedef struct CityStats {
    int population;
    int commercialJobs;
    int industrialJobs;
    int zoned[ZONE_COUNT];      /* tiles zoneados por tipo */
    int developed[ZONE_COUNT];  /* tiles com prédio por tipo */
    int roads;
    int powerLines;
} CityStats;

typedef struct Demand {
    float residential;  /* -1 a 1 */
    float commercial;
    float industrial;
} Demand;

void  sim_compute_stats(const Map *map, CityStats *stats);
void  sim_compute_demand(const CityStats *stats, const int taxRates[ZONE_COUNT], Demand *demand);
float sim_demand_for_zone(const Demand *demand, ZoneType zone);
float sim_tile_desirability(const Tile *tile);

/* Processa o crescimento das linhas [rowStart, rowEnd) do mapa */
void sim_grow_rows(Map *map, const Demand *demand, int rowStart, int rowEnd, unsigned int *rng);

#endif /* SIM_H */
