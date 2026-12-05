/*
 * power.h - Rede elétrica
 *
 * A energia sai das usinas e se espalha (vizinhos em cruz) por tudo
 * que conduz: linhas de energia, zonas e prédios com conductsPower.
 * Estradas não conduzem; para atravessar uma estrada, coloque uma
 * linha de energia sobre ela.
 *
 * Cada rede conectada tem sua própria capacidade. Se o consumo passar
 * da capacidade, os tiles mais distantes da usina ficam sem energia.
 */
#ifndef POWER_H
#define POWER_H

#include "map.h"

typedef struct PowerStats {
    int supply;              /* capacidade total das usinas */
    int demand;              /* consumo total de todos os consumidores */
    int consumed;            /* consumo efetivamente atendido */
    int unpoweredBuildings;  /* prédios de zona sem energia */
} PowerStats;

/* Recalcula a flag TILE_FLAG_POWERED de todo o mapa */
void power_update(Map *map, PowerStats *stats);

/* Consumo de energia de um tile (0 para tiles que só conduzem) */
int power_tile_consumption(const Tile *tile);

#endif /* POWER_H */
