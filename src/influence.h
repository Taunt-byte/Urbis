/*
 * influence.h - Mapas de influência
 *
 * Calcula, para cada tile:
 *   - acesso a estrada (flag TILE_FLAG_ROAD_ACCESS)
 *   - poluição (indústria, usina a carvão, estradas)
 *   - cobertura de polícia e de educação (só de prédios com energia)
 *   - valor do terreno (água/floresta perto, parques, serviços, poluição)
 */
#ifndef INFLUENCE_H
#define INFLUENCE_H

#include "map.h"

#define ROAD_ACCESS_DISTANCE 3  /* distância máxima (em tiles) até uma estrada */

void influence_update_road_access(Map *map);
void influence_update(Map *map);   /* poluição, serviços e valor do terreno */

#endif /* INFLUENCE_H */
