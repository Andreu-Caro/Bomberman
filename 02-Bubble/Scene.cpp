#include <iostream>
#include <cmath>
#include <algorithm>
#include <cstdlib>
#include <glm/gtc/matrix_transform.hpp>
#include "Scene.h"
#include "Game.h"
#include "SoundManager.h"

using namespace std;

#define SCREEN_X 32
#define SCREEN_Y 16
#define INIT_PLAYER_X_TILES 4
#define INIT_PLAYER_Y_TILES 10

// Variables estáticas para la gestión de los pinchos (pinchos.png)
static Texture spikeTexture;
static std::vector<Sprite*> spikeSprites;
static std::vector<glm::vec2> spikePositions;

static bool checkAABBCollision(const glm::vec2& posA, const glm::vec2& sizeA,
	const glm::vec2& posB, const glm::vec2& sizeB)
{
	return (posA.x < posB.x + sizeB.x && posA.x + sizeA.x > posB.x &&
		posA.y < posB.y + sizeB.y && posA.y + sizeA.y > posB.y);
}

Scene::Scene()
{
	map = NULL;
	player = NULL;
	cameraPos = glm::vec2(0.f, 0.f);
	bDropBombPressed = false;
	timeRemainingMs = 240000;
	currentLevel = 1;
	doorContactTimeMs = 0;
	bDoorOpened = false;
	bTouchingDoor = false;

	transitionState = TRANS_NONE;
	fadeAlpha = 0.0f;
	whiteTexture = 0;
	quadVAO = 0;
	quadVBO = 0;

	exitSprite = NULL;
	exitBlinkTimerMs = 0;

	platformSprite = NULL;
	boss = NULL;

	platformState = PLAT_HORIZONTAL;
	platformAngle = 0.0f;
}

Scene::~Scene()
{
	texProgram.free();
	if (map != NULL) delete map;
	if (player != NULL) delete player;

	for (size_t i = 0; i < bombs.size(); i++) if (bombs[i] != NULL) delete bombs[i];
	bombs.clear();

	for (size_t i = 0; i < enemies.size(); i++) if (enemies[i] != NULL) delete enemies[i];
	enemies.clear();

	for (size_t i = 0; i < enemyAirs.size(); i++) if (enemyAirs[i] != NULL) delete enemyAirs[i];
	enemyAirs.clear();

	for (size_t i = 0; i < enemyChasers.size(); i++) if (enemyChasers[i] != NULL) delete enemyChasers[i];
	enemyChasers.clear();

	for (size_t i = 0; i < powerups.size(); i++) if (powerups[i] != NULL) delete powerups[i];
	powerups.clear();

	for (size_t i = 0; i < spikeSprites.size(); i++) if (spikeSprites[i] != NULL) delete spikeSprites[i];
	spikeSprites.clear();
	spikePositions.clear();

	activePillarDestructions.clear();

	if (exitSprite != NULL) delete exitSprite;
	if (whiteTexture != 0) glDeleteTextures(1, &whiteTexture);
	if (quadVAO != 0) glDeleteVertexArrays(1, &quadVAO);
	if (quadVBO != 0) glDeleteBuffers(1, &quadVBO);
	if (platformSprite != NULL) delete platformSprite;
	if (boss != NULL) delete boss;
}

void Scene::init()
{
	initShaders();

	if (player != NULL)
	{
		delete player;
		player = NULL;
	}

	// Cargar sprite de la imagen exit.png
	exitTexture.loadFromFile("images/exit.png", TEXTURE_PIXEL_FORMAT_RGBA);
	exitTexture.setMagFilter(GL_NEAREST);
	exitTexture.setMinFilter(GL_NEAREST);
	exitSprite = Sprite::createSprite(glm::ivec2(64, 32), glm::vec2(1.0f, 1.0f), &exitTexture, &texProgram);
	exitSprite->setNumberAnimations(1);
	exitSprite->addKeyframe(0, glm::vec2(0.0f, 0.0f));
	exitSprite->changeAnimation(0);

	// Cargar imagen de pinchos.png
	spikeTexture.loadFromFile("images/pinchos.png", TEXTURE_PIXEL_FORMAT_RGBA);
	spikeTexture.setMagFilter(GL_NEAREST);
	spikeTexture.setMinFilter(GL_NEAREST);

	// Textura blanca 1x1 para el fundido
	unsigned char whitePixel[4] = { 255, 255, 255, 255 };
	glGenTextures(1, &whiteTexture);
	glBindTexture(GL_TEXTURE_2D, whiteTexture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, whitePixel);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	platformTexture.loadFromFile("images/platform.png", TEXTURE_PIXEL_FORMAT_RGBA);
	platformTexture.setMagFilter(GL_NEAREST);
	platformTexture.setMinFilter(GL_NEAREST);

	platformSprite = Sprite::createSprite(glm::ivec2(64, 32), glm::vec2(1.0f, 1.0f), &platformTexture, &texProgram);
	platformSprite->setNumberAnimations(1);
	platformSprite->addKeyframe(0, glm::vec2(0.0f, 0.0f));
	platformSprite->changeAnimation(0);

	float quadVertices[] = {
		0.0f, 0.0f, 0.0f, 0.0f,
		1.0f, 0.0f, 1.0f, 0.0f,
		1.0f, 1.0f, 1.0f, 1.0f,

		0.0f, 0.0f, 0.0f, 0.0f,
		1.0f, 1.0f, 1.0f, 1.0f,
		0.0f, 1.0f, 0.0f, 1.0f
	};

	glGenVertexArrays(1, &quadVAO);
	glGenBuffers(1, &quadVBO);
	glBindVertexArray(quadVAO);
	glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);

	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);

	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));

	glBindVertexArray(0);

	hud.init(texProgram);
	currentLevel = 1;
	loadLevel(currentLevel, false);
}

void Scene::loadLevel(int levelNum, bool isDeathReset)
{
	currentLevel = levelNum;
	doorContactTimeMs = 0;
	bDoorOpened = false;
	bTouchingDoor = false;
	exitBlinkTimerMs = 0;

	platformState = PLAT_HORIZONTAL;
	platformAngle = 0.0f;

	int savedLives = -1;
	if (player != NULL && isDeathReset)
	{
		savedLives = player->getLives();
	}

	if (map != NULL) { delete map; map = NULL; }
	if (boss != NULL) { delete boss; boss = NULL; }

	for (size_t i = 0; i < bombs.size(); ++i) if (bombs[i] != NULL) delete bombs[i];
	bombs.clear();
	for (size_t i = 0; i < enemies.size(); ++i) if (enemies[i] != NULL) delete enemies[i];
	enemies.clear();
	for (size_t i = 0; i < enemyAirs.size(); ++i) if (enemyAirs[i] != NULL) delete enemyAirs[i];
	enemyAirs.clear();
	for (size_t i = 0; i < enemyChasers.size(); ++i) if (enemyChasers[i] != NULL) delete enemyChasers[i];
	enemyChasers.clear();
	for (size_t i = 0; i < powerups.size(); ++i) if (powerups[i] != NULL) delete powerups[i];
	powerups.clear();

	for (size_t i = 0; i < spikeSprites.size(); ++i) if (spikeSprites[i] != NULL) delete spikeSprites[i];
	spikeSprites.clear();
	spikePositions.clear();

	activePillarDestructions.clear();

	std::string levelFile = "levels/level0" + std::to_string(currentLevel) + ".txt";
	map = TileMap::createTileMap(levelFile.c_str(), glm::vec2(SCREEN_X, SCREEN_Y), texProgram);

	int tileSize = map->getTileSize();

	if (player == NULL)
	{
		player = new Player();
		player->init(glm::ivec2(SCREEN_X, SCREEN_Y), texProgram);
	}
	else if (isDeathReset)
	{
		player->init(glm::ivec2(SCREEN_X, SCREEN_Y), texProgram);
		if (savedLives != -1)
		{
			player->setLives(savedLives);
		}
	}

	// ASIGNAR POSICIÓN DE SPAWN SEGÚN EL NIVEL
	if (currentLevel == 1)
	{
		player->setPosition(glm::vec2(INIT_PLAYER_X_TILES * tileSize, INIT_PLAYER_Y_TILES * tileSize));
	}
	else if (currentLevel == 2)
	{
		player->setPosition(glm::vec2(4 * tileSize, 29 * tileSize));
	}
	else if (currentLevel == 3)
	{
		player->setPosition(glm::vec2(2 * tileSize, 13 * tileSize));
	}
	else if (currentLevel == 4)
	{
		player->setPosition(glm::vec2(4 * tileSize, 13 * tileSize));
	}
	else if (currentLevel == 5)
	{
		player->setPosition(glm::vec2(4 * tileSize, 8 * tileSize));
	}

	player->setTileMap(map);
	player->setBombs(&bombs);
	player->setFrozen(false);

	// CARGA DE ENEMIGOS SEGÚN NIVEL
	if (currentLevel == 1)
	{
		Enemy* enemy1 = new Enemy();
		enemy1->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(5 * tileSize, 7 * tileSize), texProgram);
		enemy1->setTileMap(map);
		enemy1->setCheckLedges(true);
		enemies.push_back(enemy1);

		Enemy* enemy2 = new Enemy();
		enemy2->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(1 * tileSize, 9 * tileSize), texProgram);
		enemy2->setTileMap(map);
		enemy2->setCheckLedges(true);
		enemies.push_back(enemy2);

		Enemy* enemy3 = new Enemy();
		enemy3->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(14 * tileSize, 13 * tileSize), texProgram);
		enemy3->setTileMap(map);
		enemy3->setCheckLedges(false);
		enemies.push_back(enemy3);

		EnemyAir* enemyAir = new EnemyAir();
		enemyAir->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(14 * tileSize, 13 * tileSize), texProgram);
		enemyAir->setTileMap(map);
		enemyAirs.push_back(enemyAir);

		EnemyChaser* enemyChaser = new EnemyChaser();
		enemyChaser->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(8 * tileSize, 4 * tileSize), texProgram);
		enemyChaser->setTileMap(map);
		enemyChaser->setBombs(&bombs);
		enemyChasers.push_back(enemyChaser);
	}
	else if (currentLevel == 2)
	{
		glm::vec2 platPos = glm::vec2(5 * tileSize, 14 * tileSize);
		glm::vec2 platSize = glm::vec2(64.0f, 16.0f);

		Enemy* e1 = new Enemy();
		e1->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(3 * tileSize, 26 * tileSize), texProgram);
		e1->setTileMap(map);
		e1->setCheckLedges(true);
		enemies.push_back(e1);

		Enemy* e2 = new Enemy();
		e2->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(13 * tileSize, 25 * tileSize), texProgram);
		e2->setTileMap(map);
		e2->setCheckLedges(false);
		enemies.push_back(e2);

		Enemy* e3 = new Enemy();
		e3->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(5 * tileSize, 13 * tileSize), texProgram);
		e3->setTileMap(map);
		e3->setCheckLedges(true);
		e3->setPlatformBounds(platPos, platSize);
		enemies.push_back(e3);

		Enemy* e4 = new Enemy();
		e4->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(5 * tileSize, 4 * tileSize), texProgram);
		e4->setTileMap(map);
		e4->setCheckLedges(true);
		enemies.push_back(e4);

		Enemy* e5 = new Enemy();
		e5->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(5 * tileSize, 7 * tileSize), texProgram);
		e5->setTileMap(map);
		e5->setCheckLedges(true);
		enemies.push_back(e5);
	}
	else if (currentLevel == 3)
	{
		glm::vec2 platPos = glm::vec2(17 * tileSize, 4 * tileSize);
		glm::vec2 platSize = glm::vec2(64.0f, 32.0f);

		Enemy* e1 = new Enemy();
		e1->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(6 * tileSize, 4 * tileSize), texProgram);
		e1->setTileMap(map);
		e1->setCheckLedges(true);
		enemies.push_back(e1);

		Enemy* e2 = new Enemy();
		e2->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(4 * tileSize, 6 * tileSize), texProgram);
		e2->setTileMap(map);
		e2->setCheckLedges(true);
		enemies.push_back(e2);

		Enemy* e3 = new Enemy();
		e3->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(17 * tileSize, 3 * tileSize), texProgram);
		e3->setTileMap(map);
		e3->setCheckLedges(true);
		e3->setPlatformBounds(platPos, platSize);
		enemies.push_back(e3);

		Enemy* e4 = new Enemy();
		e4->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(4 * tileSize, 7 * tileSize), texProgram);
		e4->setTileMap(map);
		e4->setCheckLedges(true);
		enemies.push_back(e4);

		Enemy* e5 = new Enemy();
		e5->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(14 * tileSize, 10 * tileSize), texProgram);
		e5->setTileMap(map);
		e5->setCheckLedges(true);
		enemies.push_back(e5);

		Enemy* e6 = new Enemy();
		e6->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(19 * tileSize, 12 * tileSize), texProgram);
		e6->setTileMap(map);
		e6->setCheckLedges(true);
		enemies.push_back(e6);

		Enemy* e7 = new Enemy();
		e7->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(22 * tileSize, 7 * tileSize), texProgram);
		e7->setTileMap(map);
		e7->setCheckLedges(true);
		enemies.push_back(e7);
	}
	else if (currentLevel == 4)
	{
		glm::vec2 platPos = glm::vec2(17 * tileSize, 4 * tileSize);
		glm::vec2 platSize = glm::vec2(64.0f, 32.0f);

		Enemy* e1 = new Enemy();
		e1->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(14 * tileSize, 1 * tileSize), texProgram);
		e1->setTileMap(map);
		e1->setCheckLedges(true);
		enemies.push_back(e1);

		Enemy* e2 = new Enemy();
		e2->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(6 * tileSize, 11 * tileSize), texProgram);
		e2->setTileMap(map);
		e2->setCheckLedges(true);
		enemies.push_back(e2);

		Enemy* e3 = new Enemy();
		e3->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(20 * tileSize, 9 * tileSize), texProgram);
		e3->setTileMap(map);
		e3->setCheckLedges(true);
		enemies.push_back(e3);

		Enemy* e4 = new Enemy();
		e4->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(24 * tileSize, 2 * tileSize), texProgram);
		e4->setTileMap(map);
		e4->setCheckLedges(true);
		enemies.push_back(e4);

		Enemy* e5 = new Enemy();
		e5->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(27 * tileSize, 10 * tileSize), texProgram);
		e5->setTileMap(map);
		e5->setCheckLedges(true);
		enemies.push_back(e5);
	}
	else if (currentLevel == 5) {
		boss = new Boss();
		boss->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::vec2(8 * tileSize, 4 * tileSize), texProgram);
		boss->setTileMap(map);
		SoundManager::instance().stopMusic();
		SoundManager::instance().playMusic("sounds/boss.mp3");
		SoundManager::instance().setVolume(0.1f);
	}

	// LIMPIEZA DE SPRITES DEL ARO AL CARGAR NIVEL
	if (ringSprite1 != NULL) { delete ringSprite1; ringSprite1 = NULL; }
	if (ringSprite2 != NULL) { delete ringSprite2; ringSprite2 = NULL; }

	ringTimerMs = 0;
	bRingActive = false;

	// CARGA DEL ARO ENERGÉTICO (SOLO EN EL NIVEL 4)
	if (currentLevel == 4)
	{
		ringTexture1.loadFromFile("images/aro1.png", TEXTURE_PIXEL_FORMAT_RGBA);
		ringTexture1.setMinFilter(GL_NEAREST);
		ringTexture1.setMagFilter(GL_NEAREST);

		ringTexture2.loadFromFile("images/aro2.png", TEXTURE_PIXEL_FORMAT_RGBA);
		ringTexture2.setMinFilter(GL_NEAREST);
		ringTexture2.setMagFilter(GL_NEAREST);

		// Sprite Frame 1
		ringSprite1 = Sprite::createSprite(glm::ivec2(2 * tileSize, tileSize), glm::vec2(1.0f, 1.0f), &ringTexture1, &texProgram);
		ringSprite1->setNumberAnimations(1);
		ringSprite1->addKeyframe(0, glm::vec2(0.0f, 0.0f));
		ringSprite1->changeAnimation(0);
		ringSprite1->setPosition(glm::vec2(float(SCREEN_X + 9 * tileSize), float(SCREEN_Y + 7 * tileSize)));

		// Sprite Frame 2
		ringSprite2 = Sprite::createSprite(glm::ivec2(2 * tileSize, tileSize), glm::vec2(1.0f, 1.0f), &ringTexture2, &texProgram);
		ringSprite2->setNumberAnimations(1);
		ringSprite2->addKeyframe(0, glm::vec2(0.0f, 0.0f));
		ringSprite2->changeAnimation(0);
		ringSprite2->setPosition(glm::vec2(float(SCREEN_X + 9 * tileSize), float(SCREEN_Y + 7 * tileSize)));

		bRingActive = true;
	}


	currentTime = 0.0f;
	timeRemainingMs = 240000;
	bDropBombPressed = false;
	updateCamera();
}

void Scene::nextLevel()
{
	currentLevel++;
	if (currentLevel > 4 && currentLevel != 5)
	{
		Game::instance().goToMenu();
	}
	else
	{
		loadLevel(currentLevel, false);
	}
}

void Scene::resetLevel()
{
	loadLevel(currentLevel, true);
}

void Scene::update(int deltaTime)
{
	exitBlinkTimerMs += deltaTime;

	// --- SECUENCIA DE TRANSICIÓN ENTRE NIVELES ---
	if (transitionState == TRANS_FADE_TO_WHITE_1)
	{
		fadeAlpha += deltaTime / 800.0f; // Duración de subida a blanco (~0.8s)
		if (fadeAlpha >= 1.0f)
		{
			fadeAlpha = 1.0f;

			if (currentLevel == 5) {
				Game::instance().goToYouWin();
				transitionState = TRANS_NONE;
			}
			else {
				// Cargar la imagen del área correspondiente al siguiente nivel
				int nextLevelNum = currentLevel + 1;
				std::string areaPath = "images/area" + std::to_string(nextLevelNum) + ".png";
				areaTexture.loadFromFile(areaPath, TEXTURE_PIXEL_FORMAT_RGBA);
				areaTexture.setMinFilter(GL_NEAREST);
				areaTexture.setMagFilter(GL_NEAREST);

				areaTimerMs = 2000; // Tiempo que permanece visible la imagen (2 segundos)
				transitionState = TRANS_SHOW_AREA;
			}
		}
	}
	else if (transitionState == TRANS_SHOW_AREA)
	{
		// El blanco se desvanece dejando ver la pantalla del área
		if (fadeAlpha > 0.0f)
		{
			fadeAlpha -= deltaTime / 800.0f;
			if (fadeAlpha < 0.0f) fadeAlpha = 0.0f;
		}
		else
		{
			// Temporizador para mantener la imagen estática visible
			areaTimerMs -= deltaTime;
			if (areaTimerMs <= 0)
			{
				transitionState = TRANS_FADE_TO_WHITE_2;
			}
		}
	}
	else if (transitionState == TRANS_FADE_TO_WHITE_2)
	{
		// Fundido a blanco desde la imagen del área
		fadeAlpha += deltaTime / 800.0f;
		if (fadeAlpha >= 1.0f)
		{
			fadeAlpha = 1.0f;
			nextLevel(); // Carga el nuevo nivel y reubica al jugador por detrás
			transitionState = TRANS_FADE_TO_GAME;
		}
	}
	else if (transitionState == TRANS_FADE_TO_GAME)
	{
		// El blanco se desvanece revelando el nuevo nivel cargado
		fadeAlpha -= deltaTime / 800.0f;
		if (fadeAlpha <= 0.0f)
		{
			fadeAlpha = 0.0f;
			transitionState = TRANS_NONE;
		}
	}

	currentTime += deltaTime;

	if (timeRemainingMs > 0 && player != NULL && !player->isDying())
	{
		timeRemainingMs -= deltaTime;
		if (timeRemainingMs < 0) timeRemainingMs = 0;
	}

	// CONTROLES Y ATAJOS DE TECLADO

	// Soltar bomba ('Z')
	if (Game::instance().getKey('z') || Game::instance().getKey('Z'))
	{
		if (!bDropBombPressed)
		{
			dropBomb();
			bDropBombPressed = true;
		}
	}
	else
	{
		bDropBombPressed = false;
	}

	// Control remoto ('X')
	static bool prevX = false;
	bool keyX = Game::instance().getKey('x') || Game::instance().getKey('X');
	if (keyX && !prevX && player != NULL && player->hasRemoteControl() && !player->isDying())
	{
		for (size_t i = 0; i < bombs.size(); ++i)
		{
			if (bombs[i] != NULL && !bombs[i]->isDone() && bombs[i]->getState() == BOMB_TICKING)
			{
				bombs[i]->explode();
			}
		}
	}
	prevX = keyX;

	// Tecla K: Eliminar enemigos
	static bool prevK = false;
	bool k = Game::instance().getKey('k') || Game::instance().getKey('K');
	if (k && !prevK)
	{
		for (size_t i = 0; i < enemies.size(); i++)
		{
			if (enemies[i] != NULL && enemies[i]->isAlive()) {
				enemies[i]->kill();
				SoundManager::instance().playSound("sounds/enemy_death.wav");
			}
		}
		for (size_t i = 0; i < enemyAirs.size(); i++)
		{
			if (enemyAirs[i] != NULL && enemyAirs[i]->isAlive()) {
				enemyAirs[i]->kill();
				SoundManager::instance().playSound("sounds/enemy_death.wav");
			}
		}
		for (size_t i = 0; i < enemyChasers.size(); i++)
		{
			if (enemyChasers[i] != NULL && enemyChasers[i]->isAlive()) {
				enemyChasers[i]->kill();
				SoundManager::instance().playSound("sounds/enemy_death.wav");
			}
		}
		if (boss && boss->isAlive())
		{
			boss->kill();
			SoundManager::instance().playSound("sounds/enemy_death.wav");
			SoundManager::instance().stopMusic();
			if (transitionState == TRANS_NONE)
				transitionState = TRANS_FADE_IN;
		}
	}
	prevK = k;

	// Tecla G: Modo Dios / Invulnerable
	static bool prevG = false;
	bool g = Game::instance().getKey('g') || Game::instance().getKey('G');
	if (g && !prevG && player != NULL)
	{
		player->setGodMode(!player->isGodMode());
	}
	prevG = g;

	// Teclas '1' a '5': Carga automática de nivel
	static bool prevNumKeys[5] = { false, false, false, false, false };
	for (int i = 0; i < 5; ++i)
	{
		char keyChar = '1' + i;
		bool keyState = Game::instance().getKey(keyChar);

		if (keyState && !prevNumKeys[i])
		{
			int targetLevel = i + 1;
			if (currentLevel == 5 && targetLevel != 5) {
				SoundManager::instance().stopMusic();
				SoundManager::instance().playMusic("sounds/bamboo.mp3");
				SoundManager::instance().setVolume(0.1f);
			}
			loadLevel(targetLevel, false);
		}
		prevNumKeys[i] = keyState;
	}

	// ACTUALIZACIÓN DE ENTIDADES

	bool wasDying = player->isDying();
	player->update(deltaTime);

	// LÓGICA DE LA PLATAFORMA ROTATORIA (NIVELES 2, 3 Y 4)
	static float platformDir = 1.0f; // 1.0f: Horario (+90°), -1.0f: Antihorario (-90°)

	if ((currentLevel == 2 || currentLevel == 3 || currentLevel == 4) && player != NULL && !player->isDying())
	{
		glm::vec2 pPos = player->getCollisionPos();
		glm::vec2 pSize = player->getCollisionSize();
		int tileSize = map->getTileSize();

		glm::vec2 platPos;
		glm::vec2 platSize;

		if (currentLevel == 2)
		{
			platPos = glm::vec2(5 * tileSize, 14 * tileSize);
			platSize = glm::vec2(64.0f, 32.0f);
		}
		else // Niveles 3 y 4
		{
			platPos = glm::vec2(17 * tileSize, 5 * tileSize);
			platSize = glm::vec2(64.0f, 32.0f);
		}

		// 1. Detectar si el jugador la toca mientras esté plana (ángulo < 45°)
		if (std::abs(platformAngle) < 45.0f)
		{
			bool alignsX = (pPos.x + pSize.x > platPos.x) && (pPos.x < platPos.x + platSize.x);
			float feetY = pPos.y + pSize.y;
			bool touchesTopY = (feetY >= platPos.y) && (feetY <= platPos.y + 12.0f);

			if (alignsX && touchesTopY)
			{
				if (platformState == PLAT_HORIZONTAL)
				{
					// Calcular centro para decidir el sentido de giro
					float playerCenterX = pPos.x + pSize.x / 2.0f;
					float platformCenterX = platPos.x + platSize.x / 2.0f;

					// Toca a la izquierda -> Giro Antihorario (-1)
					// Toca a la derecha -> Giro Horario (+1)
					platformDir = (playerCenterX < platformCenterX) ? -1.0f : 1.0f;
					platformState = PLAT_TURNING_VERTICAL;
				}
			}
		}

		// 2. Animación de rotación según la dirección elegida
		if (platformState == PLAT_TURNING_VERTICAL)
		{
			platformAngle += platformDir * 180.0f * (float(deltaTime) / 1000.0f);

			if (platformDir > 0.0f && platformAngle >= 90.0f)
			{
				platformAngle = 90.0f;
				platformState = PLAT_VERTICAL;
			}
			else if (platformDir < 0.0f && platformAngle <= -90.0f)
			{
				platformAngle = -90.0f;
				platformState = PLAT_VERTICAL;
			}
		}
	}

	// Cascada / Pilares
	for (size_t i = 0; i < activePillarDestructions.size(); )
	{
		PillarDestruction& pd = activePillarDestructions[i];
		pd.timerMs += deltaTime;

		if (pd.timerMs >= pd.intervalMs)
		{
			pd.timerMs -= pd.intervalMs;
			int tx = pd.tileX;
			int ty = pd.currentY;

			if (ty > pd.minY)
			{
				map->setTile(tx, ty, 10);
				pd.currentY--;
				map->setTile(tx, pd.currentY, 9);
			}

			if (pd.currentY <= pd.minY)
			{
				activePillarDestructions.erase(activePillarDestructions.begin() + i);
				continue;
			}
		}
		++i;
	}

	// Actualizar Enemigos
	for (size_t i = 0; i < enemies.size(); ++i)
		if (enemies[i] != NULL && enemies[i]->isAlive()) enemies[i]->update(deltaTime);

	for (size_t i = 0; i < enemyAirs.size(); ++i)
		if (enemyAirs[i] != NULL && enemyAirs[i]->isAlive()) enemyAirs[i]->update(deltaTime);

	for (size_t i = 0; i < enemyChasers.size(); ++i)
		if (enemyChasers[i] != NULL && enemyChasers[i]->isAlive()) enemyChasers[i]->update(deltaTime, player->getCollisionPos());

	// Actualizar Bombas
	for (size_t i = 0; i < bombs.size(); )
	{
		bombs[i]->update(deltaTime);
		if (bombs[i]->isDone())
		{
			delete bombs[i];
			bombs.erase(bombs.begin() + i);
		}
		else ++i;
	}

	// COLISIONES Y EXPLOSIONES

	glm::vec2 playerPos = player->getCollisionPos();
	glm::vec2 playerSize = player->getCollisionSize();

	if (!player->isDying())
	{
		// Colisiones Jugador vs Pinchos (pinchos.png)
		for (size_t i = 0; i < spikePositions.size(); ++i)
		{
			if (checkAABBCollision(playerPos, playerSize, spikePositions[i], glm::vec2(map->getTileSize(), map->getTileSize())))
			{
				player->hit();
			}
		}

		// Colisiones Jugador vs Enemigos
		for (size_t i = 0; i < enemies.size(); ++i)
		{
			if (enemies[i] != NULL && enemies[i]->isAlive() && !enemies[i]->isDying())
			{
				if (checkAABBCollision(playerPos, playerSize, enemies[i]->getPosition(), enemies[i]->getSize())) player->hit();
			}
		}

		for (size_t i = 0; i < enemyAirs.size(); ++i)
		{
			if (enemyAirs[i] != NULL && enemyAirs[i]->isAlive() && !enemyAirs[i]->isDying())
			{
				if (checkAABBCollision(playerPos, playerSize, enemyAirs[i]->getPosition(), enemyAirs[i]->getSize())) player->hit();
			}
		}

		if (currentLevel == 5 && boss != NULL && boss->isAlive())
		{
			if (checkAABBCollision(playerPos, playerSize, boss->getPosition(), boss->getSize())) player->hit();
		}

		for (size_t i = 0; i < enemyChasers.size(); ++i)
		{
			if (enemyChasers[i] != NULL && enemyChasers[i]->isAlive() && !enemyChasers[i]->isDying())
			{
				if (checkAABBCollision(playerPos, playerSize, enemyChasers[i]->getPosition(), enemyChasers[i]->getSize())) player->hit();
			}
		}

		// Explosiones
		for (size_t i = 0; i < bombs.size(); ++i)
		{
			if (bombs[i]->getState() == BOMB_EXPLODING)
			{
				glm::vec2 bombPos = bombs[i]->getPosition();
				int blastRadius = bombs[i]->getBlastRadius();
				bool bPenetrate = bombs[i]->isPenetrate();
				int tileSize = map->getTileSize();

				int bombTx = int(bombPos.x + 16.0f) / tileSize;
				int bombTy = int(bombPos.y + 16.0f) / tileSize;

				auto checkAndDestroyTile = [&](int tx, int ty) -> bool {
					glm::ivec2 mapSize = map->getMapSize();
					if (tx < 0 || ty < 0 || tx >= mapSize.x || ty >= mapSize.y) return true;

					int tileId = map->getTile(tx, ty);

					if (tileId == 3)
					{
						map->setTile(tx, ty, 10);

						// Arbustos especiales de la fila inferior en Nivel 3 que sacan pinchos
						if (currentLevel == 3 && ((tx == 2 && ty == 14) || (tx == 30 && ty == 14)))
						{
							Sprite* newSpike = Sprite::createSprite(glm::ivec2(tileSize, tileSize), glm::vec2(1.0f, 1.0f), &spikeTexture, &texProgram);
							newSpike->setNumberAnimations(1);
							newSpike->addKeyframe(0, glm::vec2(0.0f, 0.0f));
							newSpike->changeAnimation(0);

							glm::vec2 renderPos = glm::vec2(SCREEN_X + tx * tileSize, SCREEN_Y + ty * tileSize);
							newSpike->setPosition(renderPos);

							glm::vec2 localPos = glm::vec2(tx * tileSize, ty * tileSize);

							spikeSprites.push_back(newSpike);
							spikePositions.push_back(localPos);
						}
						else
						{
							int powerUpType = getPowerUpTypeForTile(tx, ty);
							if (powerUpType != -1)
							{
								PowerUp* newPowerUp = new PowerUp();
								newPowerUp->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(tx * tileSize, ty * tileSize), powerUpType, texProgram);
								powerups.push_back(newPowerUp);
							}
						}
						return !bPenetrate;
					}
					else if (tileId == 12)
					{
						int topY = ty;
						while (topY > 0)
						{
							int above = map->getTile(tx, topY - 1);
							if (above == 12 || above == 11 || above == 9) topY--;
							else break;
						}

						if (map->getTile(tx, topY) == 12)
						{
							int checkY = topY + 1;
							int bottomY = topY;
							bool foundBase = false;

							while (checkY < map->getMapSize().y)
							{
								int currentTile = map->getTile(tx, checkY);
								if (currentTile != 11 && currentTile != 9) break;

								bottomY = checkY;
								if (currentTile == 9) { foundBase = true; break; }
								checkY++;
							}

							bool alreadyDestroying = false;
							for (size_t k = 0; k < activePillarDestructions.size(); ++k)
							{
								if (activePillarDestructions[k].tileX == tx) { alreadyDestroying = true; break; }
							}

							if (!alreadyDestroying && foundBase && bottomY > topY + 1)
							{
								PillarDestruction pd;
								pd.tileX = tx;
								pd.currentY = bottomY;
								pd.minY = topY + 1;
								pd.timerMs = 0;
								pd.intervalMs = 120;
								activePillarDestructions.push_back(pd);
							}
						}
						return true;
					}
					else if (tileId != 0 && tileId != 10) return true;

					return false;
					};

				checkAndDestroyTile(bombTx, bombTy);
				bool stopLeft = false, stopRight = false, stopUp = false, stopDown = false;

				for (int r = 1; r <= blastRadius; ++r)
				{
					if (!stopLeft)  stopLeft = checkAndDestroyTile(bombTx - r, bombTy);
					if (!stopRight) stopRight = checkAndDestroyTile(bombTx + r, bombTy);
					if (!stopUp)    stopUp = checkAndDestroyTile(bombTx, bombTy - r);
					if (!stopDown)  stopDown = checkAndDestroyTile(bombTx, bombTy + r);
				}

				// Dano al jugador
				float expPadding = 5.0f;
				glm::vec2 expOffset(expPadding, expPadding);
				glm::vec2 expHitboxSize(tileSize - 2.0f * expPadding, tileSize - 2.0f * expPadding);

				if (checkAABBCollision(playerPos, playerSize, bombPos + expOffset, expHitboxSize)) player->hit();

				for (int r = 1; r <= blastRadius; ++r)
				{
					if (checkAABBCollision(playerPos, playerSize, bombPos + glm::vec2(-r * tileSize, 0) + expOffset, expHitboxSize)) player->hit();
					if (checkAABBCollision(playerPos, playerSize, bombPos + glm::vec2(r * tileSize, 0) + expOffset, expHitboxSize)) player->hit();
					if (checkAABBCollision(playerPos, playerSize, bombPos + glm::vec2(0, -r * tileSize) + expOffset, expHitboxSize)) player->hit();
					if (checkAABBCollision(playerPos, playerSize, bombPos + glm::vec2(0, r * tileSize) + expOffset, expHitboxSize)) player->hit();
				}

				// Dano a enemigos
				bool enemyKilled = false;
				for (size_t j = 0; j < enemies.size(); ++j)
				{
					if (enemies[j] != NULL && enemies[j]->isAlive() && !enemies[j]->isDying())
					{
						glm::vec2 ePos = enemies[j]->getPosition();
						glm::vec2 eSize = enemies[j]->getSize();

						bool killedThisOne = false;
						if (checkAABBCollision(ePos, eSize, bombPos, glm::vec2(tileSize, tileSize))) killedThisOne = true;
						for (int r = 1; r <= blastRadius; ++r)
						{
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(-r * tileSize, 0), glm::vec2(tileSize, tileSize))) killedThisOne = true;
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(r * tileSize, 0), glm::vec2(tileSize, tileSize))) killedThisOne = true;
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(0, -r * tileSize), glm::vec2(tileSize, tileSize))) killedThisOne = true;
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(0, r * tileSize), glm::vec2(tileSize, tileSize))) killedThisOne = true;
						}
						if (killedThisOne) { enemies[j]->kill(); enemyKilled = true; }
					}
				}

				for (size_t j = 0; j < enemyAirs.size(); ++j)
				{
					if (enemyAirs[j] != NULL && enemyAirs[j]->isAlive() && !enemyAirs[j]->isDying())
					{
						glm::vec2 ePos = enemyAirs[j]->getPosition();
						glm::vec2 eSize = enemyAirs[j]->getSize();

						bool killedThisOne = false;
						if (checkAABBCollision(ePos, eSize, bombPos, glm::vec2(tileSize, tileSize))) killedThisOne = true;
						for (int r = 1; r <= blastRadius; ++r)
						{
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(-r * tileSize, 0), glm::vec2(tileSize, tileSize))) killedThisOne = true;
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(r * tileSize, 0), glm::vec2(tileSize, tileSize))) killedThisOne = true;
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(0, -r * tileSize), glm::vec2(tileSize, tileSize))) killedThisOne = true;
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(0, r * tileSize), glm::vec2(tileSize, tileSize))) killedThisOne = true;
						}
						if (killedThisOne) { enemyAirs[j]->kill(); enemyKilled = true; }
					}
				}

				for (size_t j = 0; j < enemyChasers.size(); ++j)
				{
					if (enemyChasers[j] != NULL && enemyChasers[j]->isAlive() && !enemyChasers[j]->isDying())
					{
						glm::vec2 ePos = enemyChasers[j]->getPosition();
						glm::vec2 eSize = enemyChasers[j]->getSize();

						bool killedThisOne = false;
						if (checkAABBCollision(ePos, eSize, bombPos, glm::vec2(tileSize, tileSize))) killedThisOne = true;
						for (int r = 1; r <= blastRadius; ++r)
						{
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(-r * tileSize, 0), glm::vec2(tileSize, tileSize))) killedThisOne = true;
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(r * tileSize, 0), glm::vec2(tileSize, tileSize))) killedThisOne = true;
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(0, -r * tileSize), glm::vec2(tileSize, tileSize))) killedThisOne = true;
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(0, r * tileSize), glm::vec2(tileSize, tileSize))) killedThisOne = true;
						}
						if (killedThisOne) { enemyChasers[j]->kill(); enemyKilled = true; }
					}
				}
				if (enemyKilled) SoundManager::instance().playSound("sounds/enemy_death.wav");
			}
		}

		// Recoger PowerUps
		for (size_t i = 0; i < powerups.size(); )
		{
			if (checkAABBCollision(playerPos, playerSize, powerups[i]->getPosition(), powerups[i]->getSize()))
			{
				int type = powerups[i]->getType();
				player->applyPowerUp(type);

				SoundManager::instance().playSound("sounds/powerup.wav");
				delete powerups[i];
				powerups.erase(powerups.begin() + i);
			}
			else ++i;
		}

		// Puerta y cambio de nivel
		int remainingEnemies = 0;
		if (currentLevel != 5) {
			for (size_t i = 0; i < enemies.size(); ++i)
				if (enemies[i] != NULL && enemies[i]->isAlive()) remainingEnemies++;

			for (size_t i = 0; i < enemyAirs.size(); ++i)
				if (enemyAirs[i] != NULL && enemyAirs[i]->isAlive()) remainingEnemies++;

			for (size_t i = 0; i < enemyChasers.size(); ++i)
				if (enemyChasers[i] != NULL && enemyChasers[i]->isAlive()) remainingEnemies++;
		}

		if (currentLevel == 5 && boss != NULL) {
			if (boss->isAlive()) remainingEnemies = 1;
			else remainingEnemies = 0;
		}

		if (remainingEnemies == 0 && currentLevel != 5)
		{
			glm::ivec2 mapSize = map->getMapSize();
			int tileSize = map->getTileSize();

			// Convertir la puerta (Tile 4) al bloque abierto (Tile 24)
			if (!bDoorOpened)
			{
				for (int ty = 0; ty < mapSize.y; ++ty)
				{
					for (int tx = 0; tx < mapSize.x; ++tx)
					{
						if (map->getTile(tx, ty) == 4)
						{
							map->setTile(tx, ty, 24);
						}
					}
				}
				bDoorOpened = true;
			}

			// Comprobar si el jugador toca la puerta (bloque 24)
			float margin = 3.0f;
			glm::vec2 doorCheckPos = playerPos - glm::vec2(margin, margin);
			glm::vec2 doorCheckSize = playerSize + glm::vec2(2.0f * margin, 2.0f * margin);

			int minTileX = std::max(0, int(doorCheckPos.x) / tileSize);
			int maxTileX = std::min(mapSize.x - 1, int(doorCheckPos.x + doorCheckSize.x) / tileSize);
			int minTileY = std::max(0, int(doorCheckPos.y) / tileSize);
			int maxTileY = std::min(mapSize.y - 1, int(doorCheckPos.y + doorCheckSize.y) / tileSize);

			bool touching = false;
			int doorTileX = -1;
			int doorTileY = -1;
			for (int ty = minTileY; ty <= maxTileY; ++ty)
			{
				for (int tx = minTileX; tx <= maxTileX; ++tx)
				{
					int tile = map->getTile(tx, ty);
					if (tile == 4 || tile == 24)
					{
						touching = true;
						doorTileX = tx;
						doorTileY = ty;
						break;
					}
				}
				if (touching) break;
			}

			bTouchingDoor = touching;

			if (touching)
			{
				glm::vec2 playerCenter = playerPos + playerSize * 0.5f;
				glm::vec2 doorCenter = glm::vec2(doorTileX * tileSize + tileSize * 0.5f, doorTileY * tileSize + tileSize * 0.5f);

				bool isDeepInside = abs(playerCenter.x - doorCenter.x) < 8.0f && abs(playerCenter.y - doorCenter.y) < 8.0f;

				if (isDeepInside)
				{
					player->setFrozen(true, 1);
					doorContactTimeMs += deltaTime;
					if (doorContactTimeMs >= 3000 && transitionState == TRANS_NONE)
					{
						transitionState = TRANS_FADE_IN;
					}
				}
			}
			else
			{
				if (transitionState == TRANS_NONE) doorContactTimeMs = 0;
			}
		}
		else
		{
			bDoorOpened = false;
			bTouchingDoor = false;
			doorContactTimeMs = 0;
		}
	}

	// GESTIÓN DE FINALIZACIÓN DE ANIMACIÓN DE MUERTE DEL JUGADOR
	bool stillDying = player->isDying();
	if (wasDying && !stillDying)
	{
		if (player->getLives() > 0)
		{
			resetLevel();
			if (currentLevel != 5) SoundManager::instance().playMusic("sounds/bamboo.mp3");
			else SoundManager::instance().playMusic("sounds/boss.mp3");
			SoundManager::instance().setVolume(0.1f);
		}
	}

	if (currentLevel == 5 && boss != NULL && boss->isAlive())
	{
		bool wasBossAlive = boss->isAlive();
		boss->update(deltaTime, player->getCollisionPos(), bombs);

		if (!player->isDying())
		{
			if (boss->checkProjectileHit(playerPos, playerSize))
				player->hit();

			int spawnType = boss->consumeSpawnRequest();
			if (spawnType != SPAWN_NONE)
			{
				glm::ivec2 basePos = glm::ivec2(boss->getPosition());

				for (int n = 0; n < 2; n++)
				{
					glm::ivec2 spawnPos = basePos + glm::ivec2((n == 0 ? -32 : 32), 0);

					if (spawnType == SPAWN_ENEMY_AIR)
					{
						EnemyAir* a = new EnemyAir();
						a->init(glm::ivec2(SCREEN_X, SCREEN_Y), spawnPos, texProgram);
						a->setTileMap(map);
						enemyAirs.push_back(a);
					}
					else if (spawnType == SPAWN_ENEMY)
					{
						Enemy* e = new Enemy();
						e->init(glm::ivec2(SCREEN_X, SCREEN_Y), spawnPos, texProgram);
						e->setTileMap(map);
						e->setBombs(&bombs);
						enemies.push_back(e);
					}
					else if (spawnType == SPAWN_ENEMY_CHASER)
					{
						EnemyChaser* c = new EnemyChaser();
						c->init(glm::ivec2(SCREEN_X, SCREEN_Y), spawnPos, texProgram);
						c->setTileMap(map);
						c->setBombs(&bombs);
						enemyChasers.push_back(c);
					}
				}
			}
		}

		if (wasBossAlive && !boss->isAlive())
		{
			for (size_t i = 0; i < enemies.size(); ++i)
				if (enemies[i] != NULL && enemies[i]->isAlive()) enemies[i]->kill();

			for (size_t i = 0; i < enemyAirs.size(); ++i)
				if (enemyAirs[i] != NULL && enemyAirs[i]->isAlive()) enemyAirs[i]->kill();

			for (size_t i = 0; i < enemyChasers.size(); ++i)
				if (enemyChasers[i] != NULL && enemyChasers[i]->isAlive()) enemyChasers[i]->kill();

			SoundManager::instance().stopMusic();
			if (transitionState == TRANS_NONE)
				transitionState = TRANS_FADE_IN;
		}
	}

	// --- LÓGICA DEL ARO ENERGÉTICO (SOLO EN NIVEL 4) ---
	if (currentLevel == 4)
	{
		ringTimerMs += deltaTime;

		// Activo durante los primeros 3000ms de cada ciclo de 6000ms
		bRingActive = (ringTimerMs % 6000) < 3000;

		if (bRingActive)
		{
			// Colisión del jugador contra la zona del aro (casillas 8,7 y 9,7)
			if (player != NULL && !player->isDying())
			{
				int tileSize = map->getTileSize();
				glm::vec2 ringPos = glm::vec2(9 * tileSize, 7 * tileSize);
				glm::vec2 ringSize = glm::vec2(2 * tileSize, tileSize);

				if (checkAABBCollision(player->getCollisionPos(), player->getCollisionSize(), ringPos, ringSize))
				{
					player->hit();
				}
			}
		}
	}
	else
	{
		bRingActive = false;
	}


	updateCamera();
}

void Scene::dropBomb()
{
	if (player == NULL || map == NULL) return;

	int activeBombs = 0;
	for (size_t i = 0; i < bombs.size(); ++i)
	{
		if (bombs[i] != NULL && !bombs[i]->isDone()) activeBombs++;
	}

	if (activeBombs >= player->getMaxBombs()) return;

	glm::vec2 playerPos = player->getPosition();
	int renderSize = 32;

	int tileX = int(playerPos.x + renderSize / 2.0f) / renderSize;
	int tileY = int(playerPos.y + renderSize / 2.0f) / renderSize;

	glm::ivec2 bombTilePos = glm::ivec2(tileX * renderSize, tileY * renderSize);

	for (size_t i = 0; i < bombs.size(); ++i)
	{
		if (bombs[i]->getPosition() == bombTilePos && !bombs[i]->isDone()) return;
	}

	Bomb* newBomb = new Bomb();
	newBomb->init(glm::ivec2(SCREEN_X, SCREEN_Y), bombTilePos, map->getTileSize(), texProgram);
	newBomb->setBlastRadius(player->getBlastRadius());
	newBomb->setPenetrate(player->hasPenetrate());
	newBomb->setRemoteControl(player->hasRemoteControl());

	bombs.push_back(newBomb);
	SoundManager::instance().playSound("sounds/bomb_lay.wav");
}

void Scene::updateCamera()
{
	if (player == NULL || map == NULL) return;

	float zoom = 2.0f;
	float viewWidth = SCREEN_WIDTH / zoom;
	float viewHeight = SCREEN_HEIGHT / zoom;

	glm::ivec2 mapSize = map->getMapSize();
	int tileSize = map->getTileSize();
	float mapWidthPx = float(mapSize.x * tileSize);
	float mapHeightPx = float(mapSize.y * tileSize);

	glm::vec2 playerPos = player->getPosition();
	float playerCenterX = playerPos.x + 16.f;
	float playerCenterY = playerPos.y + 16.f;

	float targetX = playerCenterX - viewWidth / 2.f;
	float targetY = playerCenterY - viewHeight / 2.f;

	float maxCameraX = mapWidthPx - viewWidth;
	float maxCameraY = mapHeightPx - viewHeight;

	targetX = (maxCameraX < 0.f) ? 0.f : std::max(0.f, std::min(targetX, maxCameraX));
	targetY = (maxCameraY < 0.f) ? 0.f : std::max(0.f, std::min(targetY, maxCameraY));

	float lerpFactor = 0.1f;
	cameraPos.x += (targetX - cameraPos.x) * lerpFactor;
	cameraPos.y += (targetY - cameraPos.y) * lerpFactor;

	projection = glm::ortho(cameraPos.x, cameraPos.x + viewWidth, cameraPos.y + viewHeight, cameraPos.y);
}

void Scene::render()
{
	glm::mat4 modelview;

	texProgram.use();
	texProgram.setUniformMatrix4f("projection", projection);
	texProgram.setUniform4f("color", 1.0f, 1.0f, 1.0f, 1.0f);

	modelview = glm::mat4(1.0f);
	texProgram.setUniformMatrix4f("modelview", modelview);
	texProgram.setUniform2f("texCoordDispl", 0.f, 0.f);

	// Mapa de baldosas
	map->render();

	// Renderizar Plataforma Rosa 
	if (currentLevel == 2 || currentLevel == 3 || currentLevel == 4)
	{
		int tileSize = map->getTileSize();
		glm::vec2 platPos;
		glm::vec2 platSize;

		if (currentLevel == 2)
		{
			platPos = glm::vec2(5 * tileSize, 14 * tileSize);
			platSize = glm::vec2(64.0f, 32.0f);
		}
		else // Niveles 3 y 4
		{
			platPos = glm::vec2(17 * tileSize, 5 * tileSize);
			platSize = glm::vec2(64.0f, 32.0f);
		}

		glm::vec2 center = platPos + glm::vec2(platSize.x / 2.0f, platSize.y / 2.0f);

		glm::mat4 platModelview = glm::mat4(1.0f);
		platModelview = glm::translate(platModelview, glm::vec3(SCREEN_X + center.x, SCREEN_Y + center.y, 0.0f));
		platModelview = glm::rotate(platModelview, glm::radians(platformAngle), glm::vec3(0.0f, 0.0f, 1.0f));
		platModelview = glm::translate(platModelview, glm::vec3(-platSize.x / 2.0f, -platSize.y / 2.0f, 0.0f));
		platModelview = glm::scale(platModelview, glm::vec3(platSize.x, platSize.y, 1.0f));

		texProgram.setUniformMatrix4f("modelview", platModelview);
		texProgram.setUniform2f("texCoordDispl", 0.0f, 0.0f);

		glEnable(GL_TEXTURE_2D);
		platformTexture.use();
		glBindVertexArray(quadVAO);
		glDrawArrays(GL_TRIANGLES, 0, 6);
		glBindVertexArray(0);

		// Restaurar modelview
		modelview = glm::mat4(1.0f);
		texProgram.setUniformMatrix4f("modelview", modelview);
	}

	// Renderizar Aro Energético
	if (currentLevel == 4 && bRingActive)
	{
		int currentFrame = (ringTimerMs / 150) % 2;

		if (currentFrame == 0 && ringSprite1 != NULL)
		{
			ringSprite1->render();
		}
		else if (currentFrame == 1 && ringSprite2 != NULL)
		{
			ringSprite2->render();
		}
	}

	// Renderizar Pinchos
	for (size_t i = 0; i < spikeSprites.size(); ++i)
	{
		if (spikeSprites[i] != NULL)
			spikeSprites[i]->render();
	}

	if (currentLevel == 5 && boss != NULL && boss->isAlive())
	{
		boss->render();
	}

	// Powerups, bombas, enemigos y jugador
	for (size_t i = 0; i < powerups.size(); ++i)
		if (powerups[i] != NULL) powerups[i]->render();

	for (size_t i = 0; i < bombs.size(); ++i)
		if (bombs[i] != NULL) bombs[i]->render();

	for (size_t i = 0; i < enemies.size(); ++i)
		if (enemies[i] != NULL && enemies[i]->isAlive()) enemies[i]->render();

	for (size_t i = 0; i < enemyAirs.size(); ++i)
		if (enemyAirs[i] != NULL && enemyAirs[i]->isAlive()) enemyAirs[i]->render();

	for (size_t i = 0; i < enemyChasers.size(); ++i)
		if (enemyChasers[i] != NULL && enemyChasers[i]->isAlive()) enemyChasers[i]->render();

	if (player != NULL) player->render();

	// MOSTRAR CARTEL EXIT! EN EL CENTRO DE LA PANTALLA HASTA TOCAR LA PUERTA
	if (bDoorOpened && !bTouchingDoor && exitSprite != NULL && currentLevel != 5)
	{
		if ((exitBlinkTimerMs / 100) % 2 == 0)
		{
			float zoom = 2.0f;
			float viewWidth = SCREEN_WIDTH / zoom;
			float viewHeight = SCREEN_HEIGHT / zoom;

			float centerX = cameraPos.x + (viewWidth - 64.0f) / 2.0f;
			float centerY = cameraPos.y + (viewHeight - 32.0f) / 2.0f;

			exitSprite->setPosition(glm::vec2(centerX, centerY));
			exitSprite->render();
		}
	}

	// HUD (Interfaz de usuario)
	int remainingEnemies = 0;
	if (player != NULL)
	{
		if (currentLevel != 5) {
			for (size_t i = 0; i < enemies.size(); ++i)
				if (enemies[i] != NULL && enemies[i]->isAlive()) remainingEnemies++;

			for (size_t i = 0; i < enemyAirs.size(); ++i)
				if (enemyAirs[i] != NULL && enemyAirs[i]->isAlive()) remainingEnemies++;

			for (size_t i = 0; i < enemyChasers.size(); ++i)
				if (enemyChasers[i] != NULL && enemyChasers[i]->isAlive()) remainingEnemies++;
		}
		else if (currentLevel == 5 && boss != NULL) {
			if (boss->isAlive()) remainingEnemies++;
		}

		float zoom = 2.0f;
		float viewWidth = SCREEN_WIDTH / zoom;
		float viewHeight = SCREEN_HEIGHT / zoom;

		hud.render(
			timeRemainingMs,
			player->getLives(),
			player->hasHeart(),
			remainingEnemies,
			player->getMaxBombs(),
			player->getBlastRadius(),
			viewWidth,
			viewHeight
		);
	}

	// Transición a blanco entre niveles
	// --- DIBUJAR PANTALLA ESTÁTICA DEL ÁREA ---
	if (transitionState == TRANS_SHOW_AREA || transitionState == TRANS_FADE_TO_WHITE_2)
	{
		texProgram.use();

		float zoom = 2.0f;
		float viewWidth = SCREEN_WIDTH / zoom;
		float viewHeight = SCREEN_HEIGHT / zoom;

		glm::mat4 orthoProj = glm::ortho(cameraPos.x, cameraPos.x + viewWidth, cameraPos.y + viewHeight, cameraPos.y);
		texProgram.setUniformMatrix4f("projection", orthoProj);

		glm::mat4 overlayModelview = glm::translate(glm::mat4(1.0f), glm::vec3(cameraPos.x, cameraPos.y, 0.0f));
		overlayModelview = glm::scale(overlayModelview, glm::vec3(viewWidth, viewHeight, 1.0f));

		texProgram.setUniformMatrix4f("modelview", overlayModelview);
		texProgram.setUniform4f("color", 1.0f, 1.0f, 1.0f, 1.0f);
		texProgram.setUniform2f("texCoordDispl", 0.f, 0.f);

		glActiveTexture(GL_TEXTURE0);
		areaTexture.use();

		glBindVertexArray(quadVAO);
		glDrawArrays(GL_TRIANGLES, 0, 6);
		glBindVertexArray(0);
	}

	// --- OVERLAY DE TRANSICIÓN EN BLANCO ---
	if (transitionState != TRANS_NONE && fadeAlpha > 0.0f)
	{
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

		texProgram.use();

		float zoom = 2.0f;
		float viewWidth = SCREEN_WIDTH / zoom;
		float viewHeight = SCREEN_HEIGHT / zoom;

		glm::mat4 orthoProj = glm::ortho(cameraPos.x, cameraPos.x + viewWidth, cameraPos.y + viewHeight, cameraPos.y);
		texProgram.setUniformMatrix4f("projection", orthoProj);

		glm::mat4 overlayModelview = glm::translate(glm::mat4(1.0f), glm::vec3(cameraPos.x, cameraPos.y, 0.0f));
		overlayModelview = glm::scale(overlayModelview, glm::vec3(viewWidth, viewHeight, 1.0f));

		texProgram.setUniformMatrix4f("modelview", overlayModelview);
		texProgram.setUniform4f("color", 1.0f, 1.0f, 1.0f, fadeAlpha);
		texProgram.setUniform2f("texCoordDispl", 0.f, 0.f);

		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, whiteTexture);

		glBindVertexArray(quadVAO);
		glDrawArrays(GL_TRIANGLES, 0, 6);
		glBindVertexArray(0);

		glDisable(GL_BLEND);
	}
}

void Scene::initShaders()
{
	Shader vShader, fShader;

	vShader.initFromFile(VERTEX_SHADER, "shaders/texture.vert");
	if (!vShader.isCompiled())
	{
		cout << "Vertex Shader Error" << endl;
		cout << "" << vShader.log() << endl << endl;
	}
	fShader.initFromFile(FRAGMENT_SHADER, "shaders/texture.frag");
	if (!fShader.isCompiled())
	{
		cout << "Fragment Shader Error" << endl;
		cout << "" << fShader.log() << endl << endl;
	}
	texProgram.init();
	texProgram.addShader(vShader);
	texProgram.addShader(fShader);
	texProgram.link();
	if (!texProgram.isLinked())
	{
		cout << "Shader Linking Error" << endl;
		cout << "" << texProgram.log() << endl << endl;
	}
	texProgram.bindFragmentOutput("outColor");
	vShader.free();
	fShader.free();
}

bool Scene::isGameOver() const
{
	return (player != NULL && player->getLives() <= 0 && !player->isDying());
}

bool Scene::isTimeOut() const
{
	return (timeRemainingMs <= 0);
}

// ASIGNACIÓN DE POWERUPS SEGÚN NIVEL Y TILE
int Scene::getPowerUpTypeForTile(int tx, int ty) const
{
	if (currentLevel == 1)
	{
		if (tx == 3 && ty == 1) return 1;
		if (tx == 9 && ty == 1) return -1;
		if (tx == 13 && ty == 1) return 6;
		if (tx == 8 && ty == 5) return 4;
		if (tx == 14 && ty == 7) return 2;
		if (tx == 1 && ty == 13) return 2;
		if (tx == 10 && ty == 13) return 0;
	}
	else if (currentLevel == 2)
	{
		if (tx == 5 && ty == 24) return 0;
		if (tx == 8 && ty == 27) return 2;
		if (tx == 11 && ty == 27) return -1;
		if (tx == 1 && ty == 17) return 0;
		if (tx == 2 && ty == 14) return -1;
		if (tx == 11 && ty == 13) return 9;
		if (tx == 8 && ty == 5) return 6;
		if (tx == 13 && ty == 3) return -1;
	}
	else if (currentLevel == 3)
	{
		if (tx == 1 && ty == 2) return 2;    // Velocidad (2)
		if (tx == 21 && ty == 1) return 9;   // Control Remoto (9)
		if (tx == 29 && ty == 1) return 1;   // Fuego (1)
		if (tx == 13 && ty == 4) return 0;   // Bomba (0)
		if (tx == 22 && ty == 4) return -1;
		if (tx == 4 && ty == 8) return 9;    // Control Remoto (9)
		if (tx == 5 && ty == 9) return -1;
		if (tx == 17 && ty == 10) return 4;  // Corazón (4)
		if (tx == 22 && ty == 6) return -1;
		if (tx == 21 && ty == 7) return -1;
		if (tx == 23 && ty == 7) return -1;
		if (tx == 2 && ty == 14) return -1;  // Pinchos
		if (tx == 30 && ty == 14) return -1; // Pinchos
	}
	else if (currentLevel == 4)
	{
		if (tx == 1 && ty == 1) return 0;    // Bomba Extra (0)
		if (tx == 6 && ty == 1) return 4;    // Corazón (4)
		if (tx == 10 && ty == 9) return 4;   // Corazón (4)
		if (tx == 9 && ty == 10) return 1;   // Fuego (1)
		if (tx == 30 && ty == 7) return 2;   // Velocidad (2)
		if (tx == 4 && ty == 8) return -1;
		if (tx == 20 && ty == 3) return -1;
		if (tx == 18 && ty == 10) return -1;
	}
	else if (currentLevel == 5)
	{
		if (tx == 1 && ty == 7) return 9; // Control Remoto (9)
		if (tx == 15 && ty == 7) return 4; // Corazón (4)
		if (tx == 3 && ty == 2) return -1;
		if (tx == 3 && ty == 3) return 1;  // Fuego (1)
		if (tx == 12 && ty == 2) return -1;
		if (tx == 12 && ty == 3) return 0; // Bomba (0)
	}

	return -1;
}