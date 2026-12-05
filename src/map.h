/*
 * map.h - Módulo do mapa (grade de tiles e terreno)
 *
 * Responsável por:
 *   - Armazenar a grade de tiles.
 *   - Gerar o terreno inicial (água, areia, grama, floresta).
 *   - Converter coordenadas de mundo <-> coordenadas de tile.
 *   - Consultas simples sobre tiles (vazio? terra? origem do prédio?).
 *
 * O desenho do mapa fica em render.c; este módulo só guarda dados.
 */
#ifndef MAP_H
#define MAP_H

#include <stdbool.h>
#include "raylib.h"
#include "buildings.h"

/* Tamanho de um tile em unidades de mundo (pixels com zoom 1.0) */
#define TILE_SIZE    32
#define MAP_MIN_SIZE 16
#define MAP_MAX_SIZE 256

typedef enum TerrainType {
    TERRAIN_WATER = 0,
    TERRAIN_SAND,
    TERRAIN_GRASS,
    TERRAIN_FOREST,
    TERRAIN_COUNT
} TerrainType;

/* Flags do tile */
#define TILE_FLAG_POWER_LINE  0x01  /* persistente: há linha de energia no tile */
#define TILE_FLAG_POWERED     0x02  /* calculado: recebe energia */
#define TILE_FLAG_ROAD_ACCESS 0x04  /* calculado: há estrada por perto */
#define TILE_FLAGS_PERSISTENT (TILE_FLAG_POWER_LINE)

typedef struct Tile {
    /* Dados persistentes (vão para o save) */
    TerrainType   terrain;
    BuildingType  building;
    ZoneType      zone;
    unsigned char density;     /* 0 = lote vazio, 1..3 = nível do prédio da zona */
    unsigned char partX;       /* posição dentro de um prédio grande (0,0 = origem) */
    unsigned char partY;
    unsigned char flags;
    unsigned char variation;   /* variação visual (0-255) */
    unsigned char neglect;     /* meses seguidos sem energia/estrada */

    /* Dados calculados pela simulação (recalculados ao carregar) */
    unsigned char pollution;   /* 0-255 */
    unsigned char landValue;   /* 0-255 */
    unsigned char police;      /* cobertura 0-255 */
    unsigned char education;   /* cobertura 0-255 */
} Tile;

typedef struct TileCoord {
    int x;
    int y;
} TileCoord;

typedef struct Map {
    int          width;   /* em tiles */
    int          height;  /* em tiles */
    unsigned int seed;
    Tile        *tiles;   /* width * height, linha por linha */
} Map;

/* Ciclo de vida */
bool map_init(Map *map, int width, int height, unsigned int seed);
bool map_init_empty(Map *map, int width, int height, unsigned int seed); /* sem gerar terreno (usado ao carregar) */
void map_free(Map *map);

/* Consulta */
bool        map_in_bounds(const Map *map, int x, int y);
Tile       *map_get_tile(Map *map, int x, int y);
const Tile *map_get_tile_const(const Map *map, int x, int y);
Vector2     map_world_size(const Map *map);

bool map_tile_is_land(const Tile *tile);
bool map_tile_is_empty(const Tile *tile);        /* terra sem prédio, zona ou linha */
bool map_tile_is_origin(const Tile *tile);       /* origem de um prédio (ou prédio 1x1) */
bool map_tile_conducts_power(const Tile *tile);
TileCoord map_building_origin(const Map *map, int x, int y);

/* Conversões entre mundo e grade */
bool    map_world_to_tile(const Map *map, Vector2 world, TileCoord *out);
Vector2 map_tile_to_world(TileCoord tile);

/* Cores e nomes */
Color       map_terrain_color(TerrainType terrain);
const char *map_terrain_name(TerrainType terrain);

#endif /* MAP_H */
