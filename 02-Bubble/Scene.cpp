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
	projection = glm::ortho(0.f, float(SCREEN_WIDTH), float(SCREEN_HEIGHT), 0.f);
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

	glm::vec2 playerPos = player->getPosition();

	//Límites del tercio central
	float leftBound = cameraPos.x + float(SCREEN_WIDTH) / 3.0f;
	float rightBound = cameraPos.x + 2.0f * float(SCREEN_WIDTH) / 3.0f;
	float topBound = cameraPos.y + float(SCREEN_HEIGHT) / 3.0f;
	float bottomBound = cameraPos.y + 2.0f * float(SCREEN_HEIGHT) / 3.0f;

	if (playerPos.x < leftBound)
		cameraPos.x = playerPos.x - float(SCREEN_WIDTH) / 3.0f;
	else if (playerPos.x > rightBound)
		cameraPos.x = playerPos.x - 2.0f * float(SCREEN_WIDTH) / 3.0f;

	if (playerPos.y < topBound)
		cameraPos.y = playerPos.y - float(SCREEN_HEIGHT) / 3.0f;
	else if (playerPos.y > bottomBound)
		cameraPos.y = playerPos.y - 2.0f * float(SCREEN_HEIGHT) / 3.0f;

	//Cálculo de límites máximos del mapa
	float mapWidthPx = float(map->getMapWidth() * map->getTileSize());
	float mapHeightPx = float(map->getMapHeight() * map->getTileSize());

	float maxCameraX = std::max(0.0f, mapWidthPx - float(SCREEN_WIDTH));
	float maxCameraY = std::max(0.0f, mapHeightPx - float(SCREEN_HEIGHT));

	cameraPos.x = std::max(0.0f, std::min(cameraPos.x, maxCameraX));
	cameraPos.y = std::max(0.0f, std::min(cameraPos.y, maxCameraY));

	projection = glm::ortho(cameraPos.x, cameraPos.x + float(SCREEN_WIDTH),
		cameraPos.y + float(SCREEN_HEIGHT), cameraPos.y);
}

void Scene::render()
{
	glm::mat4 modelview;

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




