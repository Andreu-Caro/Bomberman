#ifndef _ENEMY_CHASER_INCLUDE
#define _ENEMY_CHASER_INCLUDE


#include <vector>
#include "Sprite.h"
#include "TileMap.h"
#include "Bomb.h"




class EnemyChaser
{
public:
	EnemyChaser();
	~EnemyChaser();

	void init(const glm::ivec2& tileMapPos, const glm::ivec2& startLocalPos, ShaderProgram& shaderProgram);

	void update(int deltaTime, const glm::ivec2& playerPos);
	void render();

	void setTileMap(TileMap* tileMap) { map = tileMap; }
	void setBombs(vector<Bomb*>* bombsPtr) { bombs = bombsPtr; }

	glm::ivec2 getPosition() const { return posEnemy; }
	glm::ivec2 getSize() const { return glm::ivec2(32, 32); }

	bool isAlive() const { return alive; }
	bool isDying() const { return bDying; }
	void kill();


private:
	bool tileBlocked(int tx, int ty) const; 
	void startHop(int dir, int tilesCount);  
	void tryStep(int preferredDir);                         

private:
	glm::ivec2 tileMapDispl, posEnemy;
	int dir; 

	bool bJumping;
	int jumpAngle;        
	int jumpStartX;
	int jumpDir;
	int jumpTilesCount;   

	bool bChasing;
	int hopPauseMs;

	bool alive, bDying;
	int dyingMs;


	Texture spritesheet;
	Sprite* sprite;
	TileMap* map;
	vector<Bomb*>* bombs;

	enum ChaserAnim { CHASER_WALK, CHASER_CHASE_LEFT, CHASER_CHASE_RIGHT, CHASER_DIE };

};


#endif // _ENEMY_CHASER_INCLUDE