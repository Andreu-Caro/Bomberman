#include <iostream>
#include <cmath>
#include <algorithm>
#include <glm/gtc/matrix_transform.hpp>
#include "Scene.h"
#include "Game.h"

//Usar scrolling renderiza los tiles, antiguos x = 32 y =16
#define SCREEN_X 0
#define SCREEN_Y 0

#define INIT_PLAYER_X_TILES 4
#define INIT_PLAYER_Y_TILES 25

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
	if(map != NULL)
		delete map;
	if(player != NULL)
		delete player;
	for (unsigned int i = 0; i < bombs.size(); i++)
	{
		if (bombs[i] != NULL)
			delete bombs[i];
	}
	bombs.clear();
}


void Scene::init()
{
	initShaders();
	map = TileMap::createTileMap("levels/level01.txt", glm::vec2(SCREEN_X, SCREEN_Y), texProgram);
	player = new Player();
	player->init(glm::ivec2(SCREEN_X, SCREEN_Y), texProgram);

	float startX = INIT_PLAYER_X_TILES * map->getTileSize();
	float startY = INIT_PLAYER_Y_TILES * map->getTileSize() + 8.0f;

	player->setPosition(glm::vec2(startX, startY));

	player->setTileMap(map);

	//Enemy* enemy1 = new Enemy();
	// init(tileMapPos, startLocalPos, shaderProgram)
	//enemy1->init(glm::ivec2(SCREEN_X, SCREEN_Y), glm::ivec2(128, 64), texProgram);
	//enemy1->setTileMap(map);
	//enemies.push_back(enemy1);

	currentTime = 0.0f;
	bDropBombPressed = false;
	updateCamera();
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
	player->update(deltaTime);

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
	/*
	for (size_t i = 0; i < enemies.size(); ++i)
	{
		if (enemies[i] != NULL && enemies[i]->isAlive())
		{
			glm::vec2 enemyPos = enemies[i]->getPosition();
			glm::vec2 enemySize = glm::vec2(32, 32);

			if (checkAABBCollision(playerPos, playerSize, enemyPos, enemySize))
			{
				player->hit();
			}
		}
	}
	*/

	for (size_t i = 0; i < bombs.size(); ++i)
	{
		if (bombs[i]->getState() == BOMB_EXPLODING)
		{
			glm::vec2 bombPos = bombs[i]->getPosition();
			int blastRadius = bombs[i]->getBlastRadius();
			int tileSize = 32;

			// Check Centro
			if (checkAABBCollision(playerPos, playerSize, bombPos, glm::vec2(tileSize, tileSize)))
			{
				player->hit();
			}

			// Check Brazos de la explosión
			for (int r = 1; r <= blastRadius; ++r)
			{
				// Izquierda
				if (checkAABBCollision(playerPos, playerSize, bombPos + glm::vec2(-r * tileSize, 0), glm::vec2(tileSize, tileSize)))
					player->hit();
				// Derecha
				if (checkAABBCollision(playerPos, playerSize, bombPos + glm::vec2(r * tileSize, 0), glm::vec2(tileSize, tileSize)))
					player->hit();
				// Arriba
				if (checkAABBCollision(playerPos, playerSize, bombPos + glm::vec2(0, -r * tileSize), glm::vec2(tileSize, tileSize)))
					player->hit();
				// Abajo
				if (checkAABBCollision(playerPos, playerSize, bombPos + glm::vec2(0, r * tileSize), glm::vec2(tileSize, tileSize)))
					player->hit();
			}
		}
	}

	if (player->getLives() <= 0)
	{
		// Liberar memoria previa y reiniciar nivel
		if (map != NULL) delete map;
		if (player != NULL) delete player;
		for (size_t i = 0; i < bombs.size(); ++i) delete bombs[i];
		bombs.clear();
		for (size_t i = 0; i < enemies.size(); ++i) delete enemies[i];
		enemies.clear();

		// Cargar el nivel desde cero
		init();
		return;
	}
	updateCamera();
}

void Scene::dropBomb()
{
	if (player == NULL || map == NULL)
		return;

	glm::vec2 playerPos = player->getPosition();
	int renderSize = 32; // Coincidir con el tamaño de render del personaje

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

	glm::ivec2 mapSize = map->getMapSize();  
	int tileSize = map->getTileSize();
	float mapWidthPx = float(mapSize.x * tileSize);
	float mapHeightPx = float(mapSize.y * tileSize);

	// Centro del jugador (su posicion es la esquina superior-izquierda, 32x32)
	glm::vec2 playerPos = player->getPosition();
	float playerCenterX = playerPos.x + 16.f;
	float playerCenterY = playerPos.y + 16.f;

	// Queremos al jugador centrado en la camara
	cameraPos.x = playerCenterX - SCREEN_WIDTH / 2.f;
	cameraPos.y = playerCenterY - SCREEN_HEIGHT / 2.f;

	// cameraX en [0, mapWidth*tileSize - cameraWidth], igual para Y (formula del PDF)
	float maxCameraX = mapWidthPx - SCREEN_WIDTH;
	float maxCameraY = mapHeightPx - SCREEN_HEIGHT;

	cameraPos.x = (maxCameraX < 0.f) ? 0.f : std::max(0.f, std::min(cameraPos.x, maxCameraX));
	cameraPos.y = (maxCameraY < 0.f) ? 0.f : std::max(0.f, std::min(cameraPos.y, maxCameraY));
}

void Scene::render()
{
	glm::mat4 modelview;

	projection = glm::ortho(cameraPos.x, cameraPos.x + SCREEN_WIDTH,
		cameraPos.y + SCREEN_HEIGHT, cameraPos.y);

	texProgram.use();
	texProgram.setUniformMatrix4f("projection", projection);
	texProgram.setUniform4f("color", 1.0f, 1.0f, 1.0f, 1.0f);

	modelview = glm::mat4(1.0f);
	float mapScale = 2.0f;
	modelview = glm::scale(modelview, glm::vec3(mapScale, mapScale, 1.0f));
	texProgram.setUniformMatrix4f("modelview", modelview);
	texProgram.setUniform2f("texCoordDispl", 0.f, 0.f);

	map->render();

	modelview = glm::mat4(1.0f);
	texProgram.setUniformMatrix4f("modelview", modelview);

	for (size_t i = 0; i < bombs.size(); ++i)
	{
		bombs[i]->render();
	}
	player->render();
}

void Scene::initShaders()
{
	Shader vShader, fShader;

	vShader.initFromFile(VERTEX_SHADER, "shaders/texture.vert");
	if(!vShader.isCompiled())
	{
		cout << "Vertex Shader Error" << endl;
		cout << "" << vShader.log() << endl << endl;
	}
	fShader.initFromFile(FRAGMENT_SHADER, "shaders/texture.frag");
	if(!fShader.isCompiled())
	{
		cout << "Fragment Shader Error" << endl;
		cout << "" << fShader.log() << endl << endl;
	}
	texProgram.init();
	texProgram.addShader(vShader);
	texProgram.addShader(fShader);
	texProgram.link();
	if(!texProgram.isLinked())
	{
		cout << "Shader Linking Error" << endl;
		cout << "" << texProgram.log() << endl << endl;
	}
	texProgram.bindFragmentOutput("outColor");
	vShader.free();
	fShader.free();
}



