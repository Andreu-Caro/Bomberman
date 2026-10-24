#ifndef _ENEMY_INCLUDE
#define _ENEMY_INCLUDE

#include "Sprite.h"
#include "TileMap.h"
#include <vector>
#include "Bomb.h"

enum EnemyAnims
{
	ENEMY_MOVE_LEFT,
	ENEMY_MOVE_RIGHT,
	ENEMY_DIE
};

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
	bool isDying() const { return bDying; }
	void kill();

	void setPlatformBounds(const glm::vec2& pos, const glm::vec2& size);

private:
	glm::ivec2 tileMapDispl, posEnemy;
	float subPixelX;
	int dir;
	bool alive;
	bool bDying;
	int dyingMs;
	bool bCheckLedges;
	vector<Bomb*>* bombs;

	bool bPaused;
	int stateTimerMs;

	Texture spritesheet;
	Sprite* sprite;
	TileMap* map;

	bool bHasPlatform = false;
	glm::vec2 platformPos;
	glm::vec2 platformSize;
};

#endif // _ENEMY_INCLUDE