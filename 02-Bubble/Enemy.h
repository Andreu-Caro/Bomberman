#ifndef _ENEMY_INCLUDE
#define _ENEMY_INCLUDE

#include "Sprite.h"
#include "TileMap.h"
#include <vector>
#include "Bomb.h"

class Enemy
{
public:
	Enemy();
	~Enemy();

	void init(const glm::ivec2& tileMapPos, const glm::ivec2& startLocalPos, ShaderProgram& shaderProgram);
	void update(int deltaTime);
	void render();

	void setTileMap(TileMap* tileMap) { map = tileMap; }
	void setCheckLedges(bool check) { bCheckLedges = check; } // Si es true, da la vuelta en los bordes
	void setBombs(vector<Bomb*>* bombs);

	glm::ivec2 getPosition() const { return posEnemy; }
	glm::ivec2 getSize() const { return glm::ivec2(32, 32); }

	bool isAlive() const { return alive; }
	void kill() { alive = false; }

private:
	glm::ivec2 tileMapDispl, posEnemy;
	int dir; // -1 izquierda, +1 derecha
	bool alive;
	bool bCheckLedges;
	vector<Bomb*>* bombs;

	Texture spritesheet;
	Sprite* sprite;
	TileMap* map;
};

#endif // _ENEMY_INCLUDE