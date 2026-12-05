/*
 * main.c - Ponto de entrada do Urbis
 *
 * Mantido propositalmente pequeno: toda a lógica fica no módulo game.
 */
#include "game.h"

int main(void)
{
    static Game game;   /* static: a estrutura é grande para a pilha */

    if (!game_init(&game)) {
        return 1;
    }

    while (!game_should_close(&game)) {
        game_update(&game, GetFrameTime());
        game_draw(&game);
    }

    game_shutdown(&game);
    return 0;
}
