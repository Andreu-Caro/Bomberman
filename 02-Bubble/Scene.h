#ifndef _SCENE_INCLUDE
#define _SCENE_INCLUDE

#include <glm/glm.hpp>
#include <vector>
#include <string>
#include <GL/glew.h>

#include "ShaderProgram.h"
#include "TileMap.h"
#include "Player.h"
#include "Bomb.h"
#include "Enemy.h"
#include "Enemyair.h"
#include "Enemychaser.h"
#include "PowerUp.h"
#include "HUD.h"
#include "Sprite.h"
#include "Texture.h"
#include "Boss.h"

enum TransitionState {
	TRANS_NONE,
	TRANS_FADE_IN,
	TRANS_FADE_OUT
};

struct PillarDestruction {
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

	void loadLevel(int levelNum, bool isDeathReset = false);
	void nextLevel();
	void resetLevel();
	bool isGameOver() const;
	bool isTimeOut() const;

private:
	void initShaders();
	void updateCamera();
	void dropBomb();
	int getPowerUpTypeForTile(int tx, int ty) const;

private:
	TileMap* map;
	Player* player;
	HUD hud;
	ShaderProgram texProgram;
	glm::mat4 projection;
	glm::vec2 cameraPos;

	std::vector<Bomb*> bombs;
	std::vector<Enemy*> enemies;
	std::vector<EnemyAir*> enemyAirs;
	std::vector<EnemyChaser*> enemyChasers;
	std::vector<PowerUp*> powerups;
	std::vector<PillarDestruction> activePillarDestructions;

	float currentTime;
	int timeRemainingMs;
	bool bDropBombPressed;

	// Control de puerta y nivel
	int currentLevel;
	int doorContactTimeMs;
	bool bDoorOpened;
	bool bTouchingDoor;

	// Cartel EXIT!
	Texture exitTexture;
	Sprite* exitSprite;
	int exitBlinkTimerMs;

	// Transicion a pantalla blanca
	TransitionState transitionState;
	float fadeAlpha;
	GLuint whiteTexture;
	GLuint quadVAO;
	GLuint quadVBO;

	Texture platformTexture;
	Sprite* platformSprite;
	Boss* boss;

	enum PlatformState {
		PLAT_HORIZONTAL,         // Horizontal y sólida
		PLAT_TURNING_VERTICAL,   // Rotando hacia vertical
		PLAT_VERTICAL            // Abierta fija en vertical (no vuelve a cerrarse)
	};

	PlatformState platformState;
	float platformAngle;


	Texture ringTexture1, ringTexture2;
	Sprite* ringSprite1, * ringSprite2;
	int ringTimerMs;
	bool bRingActive;
};

#endif // _SCENE_INCLUDE