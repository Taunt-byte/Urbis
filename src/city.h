/*
 * city.h - A cidade: junta mapa, simulação, energia, economia e tempo
 *
 * É a única estrutura que precisa ser salva/carregada. Não depende de
 * desenho nem de interface, então pode ser testada sem janela.
 */
#ifndef CITY_H
#define CITY_H

#include <stdbool.h>
#include "map.h"
#include "sim.h"
#include "power.h"
#include "economy.h"

#define CITY_DAYS_PER_MONTH 30
#define CITY_START_YEAR     2027

typedef enum SimSpeed {
    SPEED_PAUSED = 0,
    SPEED_NORMAL,
    SPEED_FAST,
    SPEED_ULTRA,
    SPEED_COUNT
} SimSpeed;

typedef struct GameDate {
    int day;    /* 1..30 */
    int month;  /* 0..11 */
    int year;
} GameDate;

/* Eventos devolvidos por city_update (combinados com |) */
#define CITY_EVENT_NEW_MONTH     0x01
#define CITY_EVENT_NEW_YEAR      0x02
#define CITY_EVENT_MILESTONE     0x04
#define CITY_EVENT_NO_POWER      0x08
#define CITY_EVENT_DEBT          0x10

typedef struct City {
    Map         map;
    Economy     economy;
    CityStats   stats;
    Demand      demand;
    PowerStats  power;

    GameDate     date;
    SimSpeed     speed;
    float        dayTimer;
    unsigned int rng;
    int          milestoneIndex;  /* próximo marco de população a anunciar */
    bool         dirty;           /* o mapa mudou: recalcular energia/influência */
} City;

bool city_init(City *city, int width, int height, unsigned int seed);
void city_free(City *city);

/* Avança o tempo; devolve os eventos que aconteceram neste quadro */
unsigned int city_update(City *city, float dt);

/* Avança exatamente um dia (usado por city_update e pelos testes) */
unsigned int city_advance_day(City *city);

/* Marca o mapa como alterado; o recálculo acontece em city_refresh */
void city_mark_dirty(City *city);
/* Recalcula imediatamente energia, acesso a estrada, influência, estatísticas e demanda */
void city_refresh(City *city);

int         city_milestone_value(int index);   /* população do marco (0 = fim da lista) */
const char *city_month_name(int month);
const char *city_speed_name(SimSpeed speed);

#endif /* CITY_H */
