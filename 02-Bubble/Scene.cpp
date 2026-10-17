#include <iostream>
#include <cmath>
#include <algorithm>
#include <cstdlib>
#include <glm/gtc/matrix_transform.hpp>
#include "Scene.h"
#include "Game.h"
#include "Enemy.h"
#include "Enemyair.h"
#include "Enemychaser.h"
#include "PowerUp.h"
#include "SoundManager.h"

using namespace std;

#define SCREEN_X 32
#define SCREEN_Y 16
#define INIT_PLAYER_X_TILES 4
#define INIT_PLAYER_Y_TILES 10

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
}

Scene::~Scene()
{
	texProgram.free();
	if (map != NULL)
		delete map;
	if (player != NULL)
		delete player;

	for (size_t i = 0; i < bombs.size(); i++)
		if (bombs[i] != NULL) delete bombs[i];
	bombs.clear();

	for (size_t i = 0; i < enemies.size(); i++)
		if (enemies[i] != NULL) delete enemies[i];
	enemies.clear();

	for (size_t i = 0; i < enemyAirs.size(); i++)
		if (enemyAirs[i] != NULL) delete enemyAirs[i];
	enemyAirs.clear();

	for (size_t i = 0; i < enemyChasers.size(); i++)
		if (enemyChasers[i] != NULL) delete enemyChasers[i];
	enemyChasers.clear();

	for (size_t i = 0; i < powerups.size(); i++)
		if (powerups[i] != NULL) delete powerups[i];
	powerups.clear();

	activePillarDestructions.clear();
}

void Scene::init()
{
	initShaders();
	hud.init(texProgram);
	currentLevel = 1;
	loadLevel(currentLevel);
}

void Scene::loadLevel(int levelNum)
{
	currentLevel = levelNum;
	doorContactTimeMs = 0;
	bDoorOpened = false;

	if (map != NULL) { delete map; map = NULL; }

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
	activePillarDestructions.clear();

	std::string levelFile = "levels/level0" + std::to_string(currentLevel) + ".txt";
	map = TileMap::createTileMap(levelFile.c_str(), glm::vec2(SCREEN_X, SCREEN_Y), texProgram);

	if (player == NULL)
		player = new Player();

	player->init(glm::ivec2(SCREEN_X, SCREEN_Y), texProgram);
	player->setPosition(glm::vec2(INIT_PLAYER_X_TILES * map->getTileSize(), INIT_PLAYER_Y_TILES * map->getTileSize()));
	player->setTileMap(map);
	player->setBombs(&bombs);

	int tileSize = map->getTileSize();

	// Configurar enemigos según el nivel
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
		Enemy* enemy1 = new Enemy();
		enemy1->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(3 * tileSize, 5 * tileSize), texProgram);
		enemy1->setTileMap(map);
		enemy1->setCheckLedges(true);
		enemies.push_back(enemy1);

		EnemyChaser* enemyChaser = new EnemyChaser();
		enemyChaser->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(10 * tileSize, 15 * tileSize), texProgram);
		enemyChaser->setTileMap(map);
		enemyChaser->setBombs(&bombs);
		enemyChasers.push_back(enemyChaser);
	}

	currentTime = 0.0f;
	timeRemainingMs = 240000;
	bDropBombPressed = false;
	updateCamera();
}

void Scene::nextLevel()
{
	currentLevel++;
	if (currentLevel > 2)
	{
		Game::instance().goToMenu();
	}
	else
	{
		loadLevel(currentLevel);
	}
}

void Scene::resetLevel()
{
	loadLevel(currentLevel);
}

void Scene::update(int deltaTime)
{
	currentTime += deltaTime;

	if (timeRemainingMs > 0)
	{
		timeRemainingMs -= deltaTime;
		if (timeRemainingMs < 0)
			timeRemainingMs = 0;
	}

	// SOLTAR BOMBA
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

	// CONTROL REMOTO (DETONACIÓN CON 'X')
	static bool prevX = false;
	bool keyX = Game::instance().getKey('x') || Game::instance().getKey('X');
	if (keyX && !prevX && player->hasRemoteControl())
	{
		for (size_t i = 0; i < bombs.size(); ++i)
		{
			if (bombs[i] != NULL && !bombs[i]->isDone())
			{
				bombs[i]->explode();
			}
		}
	}
	prevX = keyX;

	// ACTUALIZAR JUGADOR
	bool wasDying = player->isDying();
	player->update(deltaTime);

	// ANIMACIÓN DE LA CASCADA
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

	// ACTUALIZAR ENEMIGOS
	for (size_t i = 0; i < enemies.size(); ++i)
	{
		if (enemies[i] != NULL && enemies[i]->isAlive())
			enemies[i]->update(deltaTime);
	}

	for (size_t i = 0; i < enemyAirs.size(); ++i)
	{
		if (enemyAirs[i] != NULL && enemyAirs[i]->isAlive())
			enemyAirs[i]->update(deltaTime);
	}

	for (size_t i = 0; i < enemyChasers.size(); ++i)
	{
		if (enemyChasers[i] != NULL && enemyChasers[i]->isAlive())
			enemyChasers[i]->update(deltaTime, player->getCollisionPos());
	}

	// ACTUALIZAR BOMBAS
	for (size_t i = 0; i < bombs.size(); )
	{
		bombs[i]->update(deltaTime);

		if (bombs[i]->isDone())
		{
			delete bombs[i];
			bombs.erase(bombs.begin() + i);
		}
		else
		{
			++i;
		}
	}

	// CAJA DE COLISIÓN DEL JUGADOR
	glm::vec2 playerPos = player->getCollisionPos();
	glm::vec2 playerSize = player->getCollisionSize();

	if (!player->isDying())
	{
		// COLISIÓN JUGADOR VS ENEMIGOS
		for (size_t i = 0; i < enemies.size(); ++i)
		{
			if (enemies[i] != NULL && enemies[i]->isAlive() && !enemies[i]->isDying())
			{
				glm::vec2 enemyPos = enemies[i]->getPosition();
				glm::vec2 enemySize = enemies[i]->getSize();
				if (checkAABBCollision(playerPos, playerSize, enemyPos, enemySize)) player->hit();
			}
		}

		for (size_t i = 0; i < enemyAirs.size(); ++i)
		{
			if (enemyAirs[i] != NULL && enemyAirs[i]->isAlive() && !enemyAirs[i]->isDying())
			{
				glm::vec2 enemyPos = enemyAirs[i]->getPosition();
				glm::vec2 enemySize = enemyAirs[i]->getSize();
				if (checkAABBCollision(playerPos, playerSize, enemyPos, enemySize)) player->hit();
			}
		}

		for (size_t i = 0; i < enemyChasers.size(); ++i)
		{
			if (enemyChasers[i] != NULL && enemyChasers[i]->isAlive() && !enemyChasers[i]->isDying())
			{
				glm::vec2 enemyPos = enemyChasers[i]->getPosition();
				glm::vec2 enemySize = enemyChasers[i]->getSize();
				if (checkAABBCollision(playerPos, playerSize, enemyPos, enemySize)) player->hit();
			}
		}

		// COLISIONES DE LA EXPLOSIÓN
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

				auto checkAndDestroyTile =
					[&](int tx, int ty) -> bool
					{
						glm::ivec2 mapSize = map->getMapSize();
						if (tx < 0 || ty < 0 || tx >= mapSize.x || ty >= mapSize.y) return true;

						int tileId = map->getTile(tx, ty);

						if (tileId == 3) // Arbusto
						{
							map->setTile(tx, ty, 10);
							int powerUpType = getPowerUpTypeForTile(tx, ty);

							if (powerUpType != -1)
							{
								PowerUp* newPowerUp = new PowerUp();
								newPowerUp->init(
									glm::ivec2(SCREEN_X, SCREEN_Y),
									glm::ivec2(tx * tileSize, ty * tileSize),
									powerUpType,
									texProgram
								);
								powerups.push_back(newPowerUp);
							}

							return !bPenetrate;
						}
						else if (tileId == 12) // Cascada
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
						else if (tileId != 0 && tileId != 10)
						{
							return true;
						}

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

				// DAÑO AL JUGADOR POR EXPLOSIÓN
				float expPadding = 5.0f;
				glm::vec2 expOffset(expPadding, expPadding);
				glm::vec2 expHitboxSize(tileSize - 2.0f * expPadding, tileSize - 2.0f * expPadding);

				if (checkAABBCollision(playerPos, playerSize, bombPos + expOffset, expHitboxSize))
					player->hit();

				for (int r = 1; r <= blastRadius; ++r)
				{
					if (checkAABBCollision(playerPos, playerSize, bombPos + glm::vec2(-r * tileSize, 0) + expOffset, expHitboxSize))
						player->hit();
					if (checkAABBCollision(playerPos, playerSize, bombPos + glm::vec2(r * tileSize, 0) + expOffset, expHitboxSize))
						player->hit();
					if (checkAABBCollision(playerPos, playerSize, bombPos + glm::vec2(0, -r * tileSize) + expOffset, expHitboxSize))
						player->hit();
					if (checkAABBCollision(playerPos, playerSize, bombPos + glm::vec2(0, r * tileSize) + expOffset, expHitboxSize))
						player->hit();
				}

				// DAÑO A ENEMIGOS
				for (size_t j = 0; j < enemies.size(); ++j)
				{
					if (enemies[j] != NULL && enemies[j]->isAlive() && !enemies[j]->isDying())
					{
						glm::vec2 ePos = enemies[j]->getPosition();
						glm::vec2 eSize = enemies[j]->getSize();

						if (checkAABBCollision(ePos, eSize, bombPos, glm::vec2(tileSize, tileSize))) enemies[j]->kill();

						for (int r = 1; r <= blastRadius; ++r)
						{
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(-r * tileSize, 0), glm::vec2(tileSize, tileSize))) enemies[j]->kill();
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(r * tileSize, 0), glm::vec2(tileSize, tileSize))) enemies[j]->kill();
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(0, -r * tileSize), glm::vec2(tileSize, tileSize))) enemies[j]->kill();
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(0, r * tileSize), glm::vec2(tileSize, tileSize))) enemies[j]->kill();
						}
					}
				}

				for (size_t j = 0; j < enemyAirs.size(); ++j)
				{
					if (enemyAirs[j] != NULL && enemyAirs[j]->isAlive() && !enemyAirs[j]->isDying())
					{
						glm::vec2 ePos = enemyAirs[j]->getPosition();
						glm::vec2 eSize = enemyAirs[j]->getSize();

						if (checkAABBCollision(ePos, eSize, bombPos, glm::vec2(tileSize, tileSize))) enemyAirs[j]->kill();

						for (int r = 1; r <= blastRadius; ++r)
						{
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(-r * tileSize, 0), glm::vec2(tileSize, tileSize))) enemyAirs[j]->kill();
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(r * tileSize, 0), glm::vec2(tileSize, tileSize))) enemyAirs[j]->kill();
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(0, -r * tileSize), glm::vec2(tileSize, tileSize))) enemyAirs[j]->kill();
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(0, r * tileSize), glm::vec2(tileSize, tileSize))) enemyAirs[j]->kill();
						}
					}
				}

				for (size_t j = 0; j < enemyChasers.size(); ++j)
				{
					if (enemyChasers[j] != NULL && enemyChasers[j]->isAlive() && !enemyChasers[j]->isDying())
					{
						glm::vec2 ePos = enemyChasers[j]->getPosition();
						glm::vec2 eSize = enemyChasers[j]->getSize();

						if (checkAABBCollision(ePos, eSize, bombPos, glm::vec2(tileSize, tileSize))) enemyChasers[j]->kill();

						for (int r = 1; r <= blastRadius; ++r)
						{
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(-r * tileSize, 0), glm::vec2(tileSize, tileSize))) enemyChasers[j]->kill();
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(r * tileSize, 0), glm::vec2(tileSize, tileSize))) enemyChasers[j]->kill();
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(0, -r * tileSize), glm::vec2(tileSize, tileSize))) enemyChasers[j]->kill();
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(0, r * tileSize), glm::vec2(tileSize, tileSize))) enemyChasers[j]->kill();
						}
					}
				}
			}
		}

		// RECOGER POWER-UPS
		for (size_t i = 0; i < powerups.size(); )
		{
			glm::vec2 puPos = powerups[i]->getPosition();
			glm::vec2 puSize = powerups[i]->getSize();

			if (checkAABBCollision(playerPos, playerSize, puPos, puSize))
			{
				int type = powerups[i]->getType();

				if (type == POWERUP_CLOCK)
				{
					timeRemainingMs += 60000;
				}
				else
				{
					player->applyPowerUp(type);
				}

				delete powerups[i];
				powerups.erase(powerups.begin() + i);
			}
			else
			{
				++i;
			}
		}

		// COMPROBACIÓN DE LA PUERTA Y CAMBIO DE NIVEL CON ESPERA DE 3 SEGUNDOS
		int remainingEnemies = 0;
		for (size_t i = 0; i < enemies.size(); ++i)
			if (enemies[i] != NULL && enemies[i]->isAlive()) remainingEnemies++;

		for (size_t i = 0; i < enemyAirs.size(); ++i)
			if (enemyAirs[i] != NULL && enemyAirs[i]->isAlive()) remainingEnemies++;

		for (size_t i = 0; i < enemyChasers.size(); ++i)
			if (enemyChasers[i] != NULL && enemyChasers[i]->isAlive()) remainingEnemies++;

		if (remainingEnemies == 0)
		{
			glm::ivec2 mapSize = map->getMapSize();

			// 1. Convertir la puerta (Tile 4) al bloque abierto (Tile 24)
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

			// 2. Comprobar si el jugador toca la puerta (Tile 24 o 4)
			int tileSize = map->getTileSize();
			float margin = 3.0f;
			glm::vec2 doorCheckPos = playerPos - glm::vec2(margin, margin);
			glm::vec2 doorCheckSize = playerSize + glm::vec2(2.0f * margin, 2.0f * margin);

			int minTileX = std::max(0, int(doorCheckPos.x) / tileSize);
			int maxTileX = std::min(mapSize.x - 1, int(doorCheckPos.x + doorCheckSize.x) / tileSize);
			int minTileY = std::max(0, int(doorCheckPos.y) / tileSize);
			int maxTileY = std::min(mapSize.y - 1, int(doorCheckPos.y + doorCheckSize.y) / tileSize);

			bool touchingDoor = false;
			for (int ty = minTileY; ty <= maxTileY; ++ty)
			{
				for (int tx = minTileX; tx <= maxTileX; ++tx)
				{
					int tile = map->getTile(tx, ty);
					if (tile == 4 || tile == 24)
					{
						touchingDoor = true;
						break;
					}
				}
				if (touchingDoor) break;
			}

			// 3. Temporizador de 3 segundos (3000 ms) en contacto continuo
			if (touchingDoor)
			{
				doorContactTimeMs += deltaTime;
				if (doorContactTimeMs >= 3000)
				{
					nextLevel();
					return;
				}
			}
			else
			{
				doorContactTimeMs = 0; // Se reinicia si el jugador se aparta
			}
		}
		else
		{
			doorContactTimeMs = 0;
		}
	}

	// REINICIAR EL NIVEL
	bool stillDying = player->isDying();

	if (wasDying && !stillDying)
	{
		if (player->getLives() > 0)
		{
			resetLevel();
			SoundManager::instance().playMusic("sounds/bamboo.mp3");
			SoundManager::instance().setVolume(0.25f);
		}
		else
		{
			Game::instance().goToMenu();
			return;
		}
	}

	updateCamera();
}

void Scene::dropBomb()
{
	if (player == NULL || map == NULL)
		return;

	int activeBombs = 0;
	for (size_t i = 0; i < bombs.size(); ++i)
	{
		if (bombs[i] != NULL && !bombs[i]->isDone())
			activeBombs++;
	}

	if (activeBombs >= player->getMaxBombs())
		return;

	glm::vec2 playerPos = player->getPosition();
	int renderSize = 32;

	int tileX = int(playerPos.x + renderSize / 2.0f) / renderSize;
	int tileY = int(playerPos.y + renderSize / 2.0f) / renderSize;

	glm::ivec2 bombTilePos = glm::ivec2(tileX * renderSize, tileY * renderSize);

	for (size_t i = 0; i < bombs.size(); ++i)
	{
		if (bombs[i]->getPosition() == bombTilePos && !bombs[i]->isDone())
			return;
	}

	Bomb* newBomb = new Bomb();
	newBomb->init(glm::ivec2(SCREEN_X, SCREEN_Y), bombTilePos, map->getTileSize(), texProgram);
	newBomb->setBlastRadius(player->getBlastRadius());
	newBomb->setPenetrate(player->hasPenetrate());
	newBomb->setRemoteControl(player->hasRemoteControl());

	bombs.push_back(newBomb);
}

void Scene::updateCamera()
{
	if (player == NULL || map == NULL)
		return;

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

	projection = glm::ortho(cameraPos.x, cameraPos.x + viewWidth,
		cameraPos.y + viewHeight, cameraPos.y);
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

	map->render();

	for (size_t i = 0; i < powerups.size(); ++i)
	{
		if (powerups[i] != NULL)
			powerups[i]->render();
	}

	for (size_t i = 0; i < bombs.size(); ++i)
	{
		if (bombs[i] != NULL)
			bombs[i]->render();
	}

	for (size_t i = 0; i < enemies.size(); ++i)
	{
		if (enemies[i] != NULL && enemies[i]->isAlive())
			enemies[i]->render();
	}

	for (size_t i = 0; i < enemyAirs.size(); ++i)
	{
		if (enemyAirs[i] != NULL && enemyAirs[i]->isAlive())
			enemyAirs[i]->render();
	}

	for (size_t i = 0; i < enemyChasers.size(); ++i)
	{
		if (enemyChasers[i] != NULL && enemyChasers[i]->isAlive())
			enemyChasers[i]->render();
	}

	if (player != NULL)
		player->render();

	if (player != NULL)
	{
		int remainingEnemies = 0;
		for (size_t i = 0; i < enemies.size(); ++i)
			if (enemies[i] != NULL && enemies[i]->isAlive()) remainingEnemies++;

		for (size_t i = 0; i < enemyAirs.size(); ++i)
			if (enemyAirs[i] != NULL && enemyAirs[i]->isAlive()) remainingEnemies++;

		for (size_t i = 0; i < enemyChasers.size(); ++i)
			if (enemyChasers[i] != NULL && enemyChasers[i]->isAlive()) remainingEnemies++;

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
	return (player->getLives() <= 0 && !player->isDying());
}

int Scene::getPowerUpTypeForTile(int tx, int ty) const
{
	// 1. Arbusto Superior Izquierdo (2 -> Índice 1: Fire Up)
	if (tx == 3 && ty == 1)
		return 1;

	// 2. Arbusto Superior Centro (Etiqueta 'X' -> Sin PowerUp)
	if (tx == 9 && ty == 1)
		return -1;

	// 3. Arbusto Superior Derecho (7 -> Índice 6: Clogs)
	if (tx == 13 && ty == 1)
		return 6;

	// 4. Arbusto Centro junto a la puerta (5 -> Índice 4: Heart)
	if (tx == 8 && ty == 5)
		return 4;

	// 5. Arbusto Medio Derecho (3 -> Índice 2: Speed Up)
	if (tx == 14 && ty == 7)
		return 2;

	// 6. Arbusto Abajo Izquierda [tx: 1, ty: 13] (3 -> Índice 2: Speed Up)
	if (tx == 1 && ty == 13)
		return 2;

	// 7. Arbusto Abajo Centro [tx: 10, ty: 13] (1 -> Índice 0: Bomb Up)
	if (tx == 10 && ty == 13)
		return 0;

	return -1;
}