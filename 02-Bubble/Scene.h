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

// Máquina de estados para la transición multi-etapa
enum TransitionState {
	TRANS_NONE,
	TRANS_FADE_TO_WHITE_1, // 1. Nivel actual -> Blanco
	TRANS_SHOW_AREA,       // 2. Muestra la imagen estática area{N}.png
	TRANS_FADE_TO_WHITE_2, // 3. area{N}.png -> Blanco
	TRANS_FADE_TO_GAME,    // 4. Blanco -> Nuevo Nivel

	// Alias de compatibilidad con código previo
	TRANS_FADE_IN = TRANS_FADE_TO_WHITE_1,
	TRANS_FADE_OUT = TRANS_FADE_TO_GAME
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

	// Pinchos
	Texture spikeTexture;
	std::vector<Sprite*> spikeSprites;
	std::vector<glm::vec2> spikePositions;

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

	// Sistema de Transición de Nivel y Pantalla de Área
	TransitionState transitionState;
	float fadeAlpha;
	Texture areaTexture;
	int areaTimerMs;
	GLuint whiteTexture;
	GLuint quadVAO;
	GLuint quadVBO;

	// Plataforma rotatoria (Niveles 2, 3 y 4)
	Texture platformTexture;
	Sprite* platformSprite;
	Boss* boss;

	enum PlatformState {
		PLAT_HORIZONTAL,         // Horizontal y sólida
		PLAT_TURNING_VERTICAL,   // Rotando hacia vertical
		PLAT_VERTICAL            // Abierta fija en vertical
	};

	PlatformState platformState;
	float platformAngle;

	// Aro Energético Animado (Nivel 4)
	Texture ringTexture1, ringTexture2;
	Sprite* ringSprite1;
	Sprite* ringSprite2;
	int ringTimerMs;
	bool bRingActive;
};

#endif // _SCENE_INCLUDE