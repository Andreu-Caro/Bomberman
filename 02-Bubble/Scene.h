#ifndef _SCENE_INCLUDE
#define _SCENE_INCLUDE


#include <glm/glm.hpp>
#include "ShaderProgram.h"
#include "TileMap.h"
#include "Player.h"
#include "Bomb.h"
#include "Enemy.h"
#include "PowerUp.h"


// Scene contains all the entities of our game.
// It is responsible for updating and render them.


class Scene
{

public:
	Scene();
	~Scene();

	void init();
	void update(int deltaTime);
	void render();

private:
	void initShaders();
	void updateCamera();
	void dropBomb();

private:
	TileMap *map;
	Player *player;
	vector<Bomb*> bombs;
	vector<Enemy*> enemies;
	ShaderProgram texProgram;
	float currentTime;
	glm::mat4 projection;
	glm::vec2 cameraPos;

	vector<PowerUp*> powerups;

	bool bDropBombPressed;

	void resetLevel(); // Resetea el nivel a su estado inicial (mapa, jugador, enemigos, bombas, etc.)

};


#endif // _SCENE_INCLUDE

