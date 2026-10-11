#ifndef _BOMB_COLLISION_INCLUDE
#define _BOMB_COLLISION_INCLUDE


#include <vector>
#include <glm/glm.hpp>
#include "Bomb.h"


using namespace std;


// Bloqueo lateral
bool bombsCollisionMoveSide(const glm::ivec2& pos, const glm::ivec2& size, const vector<Bomb*>& bombs);

// Aterrizar encima de una bomba
bool bombsCollisionMoveDown(const glm::ivec2& pos, const glm::ivec2& size, int* posY, const vector<Bomb*>& bombs);


#endif // _BOMB_COLLISION_INCLUDE