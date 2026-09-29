#ifndef _ENEMY_INCLUDE
#define _ENEMY_INCLUDE


#include "Sprite.h"
#include "TileMap.h"


// Enemigo basico: patrulla en horizontal y rebota contra las paredes,
// usando las mismas colisiones de TileMap que el Player. Se dibuja con
// Sprite, usando la criatura de images/varied.png (celda superior derecha)
// como placeholder hasta que tengais el sprite definitivo del enemigo.

class Enemy
{
public:
	Enemy();
	~Enemy();

	void init(const glm::ivec2& tileMapPos, const glm::ivec2& startLocalPos, ShaderProgram& shaderProgram);
	void update(int deltaTime);
	void render();

	void setTileMap(TileMap* tileMap) { map = tileMap; }

	glm::ivec2 getPosition() const { return posEnemy; } // posicion LOCAL al mapa
	glm::ivec2 getSize() const { return glm::ivec2(32, 32); }

	bool isAlive() const { return alive; }
	void kill() { alive = false; }

private:
	glm::ivec2 tileMapDispl, posEnemy;
	int dir; // -1 izquierda, +1 derecha
	bool alive;

	Texture spritesheet;
	Sprite* sprite;
	TileMap* map;

};


#endif // _ENEMY_INCLUDE