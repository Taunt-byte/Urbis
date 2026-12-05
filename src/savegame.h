/*
 * savegame.h - Salvar e carregar a cidade
 *
 * Formato binário próprio, com cabeçalho "URBS" e número de versão.
 * Só os dados persistentes são gravados; energia, poluição, valor do
 * terreno etc. são recalculados ao carregar. Se o formato mudar no
 * futuro, aumente SAVE_VERSION e trate as versões antigas em savegame.c.
 */
#ifndef SAVEGAME_H
#define SAVEGAME_H

#include <stdbool.h>
#include "city.h"

#define SAVE_FILE_NAME "urbis_save.dat"
#define SAVE_VERSION   1

bool savegame_exists(const char *path);
bool savegame_save(const City *city, const char *path);

/* Carrega numa cidade nova (out não precisa estar inicializada).
 * Em caso de falha, out fica vazia e nada precisa ser liberado. */
bool savegame_load(const char *path, City *out);

#endif /* SAVEGAME_H */
