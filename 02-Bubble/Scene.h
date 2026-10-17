#ifndef _SCENE_INCLUDE
#define _SCENE_INCLUDE

#include <vector>
#include <glm/glm.hpp>
#include "ShaderProgram.h"
#include "TileMap.h"
#include "Player.h"
#include "Bomb.h"
#include "Enemy.h"
#include "Enemyair.h"
#include "Enemychaser.h"
#include "PowerUp.h"
#include "HUD.h"

using namespace std;

struct PillarDestruction
{
	int tileX;
	int currentY;
	int minY;
	int timerMs;
	int intervalMs;
};

class Scene
{
public:
	Scene();
	~Scene();

	void init();
	void update(int deltaTime);
	void render();
	bool isGameOver() const;

	void loadLevel(int levelNum);
	void nextLevel();

private:
	void initShaders();
	void updateCamera();
	void dropBomb();
	int getPowerUpTypeForTile(int tx, int ty) const;

	TileMap* map;
	Player* player;
	vector<Bomb*> bombs;
	vector<Enemy*> enemies;
	vector<EnemyAir*> enemyAirs;
	vector<EnemyChaser*> enemyChasers;
	ShaderProgram texProgram;
	float currentTime;
	glm::mat4 projection;
	glm::vec2 cameraPos;

	vector<PowerUp*> powerups;

	bool bDropBombPressed;
	int timeRemainingMs;

	void resetLevel();

	std::vector<PillarDestruction> activePillarDestructions;

	HUD hud;

	int currentLevel;
	int doorContactTimeMs;  
	bool bDoorOpened;       

};

#endif // _SCENE_INCLUDE