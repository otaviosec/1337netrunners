#ifndef GAME_H
#define GAME_H

#include "types.h"

void GameInit(GameState *g);
void GameStartNewSession(GameState *g);
void GameSetScreen(GameState *g, Screen next);
void GameNotify(GameState *g, const char *msg);
void GameCompleteNodeBreach(GameState *g, int node_idx);
void GameTriggerCloudSync(GameState *g, bool force_signin);
void GameUpdate(GameState *g, float dt);
void GameDraw(const GameState *g);
void GameShutdown(void);

#endif /* GAME_H */
