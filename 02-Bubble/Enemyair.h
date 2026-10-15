#ifndef _ENEMY_AIR_INCLUDE
#define _ENEMY_AIR_INCLUDE


#include <vector>
#include "Sprite.h"
#include "TileMap.h"
#include "Bomb.h"


enum EnemyAirState { AIR_FLYING, AIR_LANDED };

class EnemyAir
{
public:
	EnemyAir();
	~EnemyAir();

	void init(const glm::ivec2& tileMapPos, const glm::ivec2& startLocalPos, ShaderProgram& shaderProgram);
	void update(int deltaTime);
	void render();

	void setTileMap(TileMap* tileMap) { map = tileMap; }

	glm::ivec2 getPosition() const { return posEnemy; } 
	glm::ivec2 getSize() const { return glm::ivec2(32, 32); }

	bool isAlive() const { return alive; }
	bool isDying() const { return bDying; }
	void kill();

private:
	void pickNewDirection();
	bool tileIsFree(int tx, int ty) const;

private:
	glm::ivec2 tileMapDispl, posEnemy;
	float subPixelX, subPixelY; 
	float dirX, dirY;          

	EnemyAirState state;
	int stateTimerMs;   

	bool alive, bDying;
	int dyingMs;

	Texture spritesheet;
	Sprite* sprite;
	TileMap* map;

};


#endif // _ENEMY_AIR_INCLUDE