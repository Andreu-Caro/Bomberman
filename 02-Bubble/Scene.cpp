#include <iostream>
#include <cmath>
#include <algorithm>
#include <cstdlib>
#include <glm/gtc/matrix_transform.hpp>
#include "Scene.h"
#include "Game.h"
#include "Enemy.h"
#include "PowerUp.h"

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

	for (size_t i = 0; i < powerups.size(); i++)
		if (powerups[i] != NULL) delete powerups[i];
	powerups.clear();
}

void Scene::init()
{
	initShaders();

	if (map != NULL) { delete map; map = NULL; }
	if (player != NULL) { delete player; player = NULL; }

	for (size_t i = 0; i < bombs.size(); ++i) delete bombs[i];
	bombs.clear();
	for (size_t i = 0; i < enemies.size(); ++i) delete enemies[i];
	enemies.clear();
	for (size_t i = 0; i < powerups.size(); ++i) delete powerups[i];
	powerups.clear();

	map = TileMap::createTileMap("levels/level01.txt", glm::vec2(SCREEN_X, SCREEN_Y), texProgram);
	player = new Player();
	player->init(glm::ivec2(SCREEN_X, SCREEN_Y), texProgram);
	player->setPosition(glm::vec2(INIT_PLAYER_X_TILES * map->getTileSize(), INIT_PLAYER_Y_TILES * map->getTileSize()));
	player->setTileMap(map);
	player->setBombs(&bombs);

	int tileSize = map->getTileSize();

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

	currentTime = 0.0f;
	bDropBombPressed = false;
	updateCamera();
}

void Scene::resetLevel()
{
	if (map != NULL)
	{
		delete map;
		map = NULL;
	}
	map = TileMap::createTileMap("levels/level01.txt", glm::vec2(SCREEN_X, SCREEN_Y), texProgram);

	for (size_t i = 0; i < bombs.size(); i++) if (bombs[i] != NULL) delete bombs[i];
	bombs.clear();

	for (size_t i = 0; i < enemies.size(); i++) if (enemies[i] != NULL) delete enemies[i];
	enemies.clear();

	for (size_t i = 0; i < powerups.size(); i++) if (powerups[i] != NULL) delete powerups[i];
	powerups.clear();

	int tileSize = map->getTileSize();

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

	player->setPosition(glm::vec2(INIT_PLAYER_X_TILES * map->getTileSize(), INIT_PLAYER_Y_TILES * map->getTileSize()));
	player->setTileMap(map);
}

void Scene::update(int deltaTime)
{
	currentTime += deltaTime;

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
	static bool prevK = false;
	bool k = Game::instance().getKey(GLFW_KEY_K);
	if (k && !prevK)
	{
		for (unsigned int i = 0; i < enemies.size(); i++)
		{
			if (enemies[i] != NULL)
				delete enemies[i];
		}
		enemies.clear();
	}
	prevK = k;

	bool wasDying = player->isDying();
	player->update(deltaTime);

	for (size_t i = 0; i < enemies.size(); ++i)
	{
		if (enemies[i] != NULL && enemies[i]->isAlive())
			enemies[i]->update(deltaTime);
	}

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

	glm::vec2 playerPos = player->getPosition();
	glm::vec2 playerSize = glm::vec2(32, 32);

	if (!player->isDying())
	{
		// 1. Colisión Jugador vs Enemigos
		for (size_t i = 0; i < enemies.size(); ++i)
		{
			if (enemies[i] != NULL && enemies[i]->isAlive() && !enemies[i]->isDying())
			{
				glm::vec2 enemyPos = enemies[i]->getPosition();
				glm::vec2 enemySize = enemies[i]->getSize();
				if (checkAABBCollision(playerPos, playerSize, enemyPos, enemySize))
				{
					player->hit();
				}
			}
		}

		// 2. Colisión Explosión vs Jugador, Enemigos y Mapeado
		for (size_t i = 0; i < bombs.size(); ++i)
		{
			if (bombs[i]->getState() == BOMB_EXPLODING)
			{
				glm::vec2 bombPos = bombs[i]->getPosition();
				int blastRadius = bombs[i]->getBlastRadius();
				int tileSize = map->getTileSize();

				auto checkAndDestroyTile = [&](const glm::vec2& pos) -> bool {
					int tx = int(pos.x) / tileSize;
					int ty = int(pos.y) / tileSize;
					int tileId = map->getTile(tx, ty);

					if (tileId == 3) // Arbusto
					{
						map->setTile(tx, ty, 10);

						PowerUp* newPowerUp = new PowerUp();
						int randomType = rand() % 12;
						newPowerUp->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(tx * tileSize, ty * tileSize), randomType, texProgram);
						powerups.push_back(newPowerUp);

						return true; 
					}
					else if (tileId != 0 && tileId != 10)
					{
						return true;
					}
					return false;
					};

				checkAndDestroyTile(bombPos);

				bool stopLeft = false, stopRight = false, stopUp = false, stopDown = false;
				for (int r = 1; r <= blastRadius; ++r)
				{
					if (!stopLeft)  stopLeft = checkAndDestroyTile(bombPos + glm::vec2(-r * tileSize, 0));
					if (!stopRight) stopRight = checkAndDestroyTile(bombPos + glm::vec2(r * tileSize, 0));
					if (!stopUp)    stopUp = checkAndDestroyTile(bombPos + glm::vec2(0, -r * tileSize));
					if (!stopDown)  stopDown = checkAndDestroyTile(bombPos + glm::vec2(0, r * tileSize));
				}

				// Daño al Jugador
				if (checkAABBCollision(playerPos, playerSize, bombPos, glm::vec2(tileSize, tileSize)))
				{
					player->hit();
				}

				for (int r = 1; r <= blastRadius; ++r)
				{
					if (checkAABBCollision(playerPos, playerSize, bombPos + glm::vec2(-r * tileSize, 0), glm::vec2(tileSize, tileSize))) player->hit();
					if (checkAABBCollision(playerPos, playerSize, bombPos + glm::vec2(r * tileSize, 0), glm::vec2(tileSize, tileSize))) player->hit();
					if (checkAABBCollision(playerPos, playerSize, bombPos + glm::vec2(0, -r * tileSize), glm::vec2(tileSize, tileSize))) player->hit();
					if (checkAABBCollision(playerPos, playerSize, bombPos + glm::vec2(0, r * tileSize), glm::vec2(tileSize, tileSize))) player->hit();
				}

				// Daño a Enemigos
				for (size_t j = 0; j < enemies.size(); ++j)
				{
					if (enemies[j] != NULL && enemies[j]->isAlive() && !enemies[j]->isDying())
					{
						glm::vec2 ePos = enemies[j]->getPosition();
						glm::vec2 eSize = enemies[j]->getSize();

						if (checkAABBCollision(ePos, eSize, bombPos, glm::vec2(tileSize, tileSize)))
							enemies[j]->kill();

						for (int r = 1; r <= blastRadius; ++r)
						{
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(-r * tileSize, 0), glm::vec2(tileSize, tileSize))) enemies[j]->kill();
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(r * tileSize, 0), glm::vec2(tileSize, tileSize))) enemies[j]->kill();
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(0, -r * tileSize), glm::vec2(tileSize, tileSize))) enemies[j]->kill();
							if (checkAABBCollision(ePos, eSize, bombPos + glm::vec2(0, r * tileSize), glm::vec2(tileSize, tileSize))) enemies[j]->kill();
						}
					}
				}
			}
		}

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
	}

	bool stillDying = player->isDying();

	if (wasDying && !stillDying)
	{
		if (player->getLives() > 0)
		{
			resetLevel();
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
		bombs[i]->render();
	}

	for (size_t i = 0; i < enemies.size(); ++i)
	{
		if (enemies[i] != NULL)
			enemies[i]->render();
	}

	player->render();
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