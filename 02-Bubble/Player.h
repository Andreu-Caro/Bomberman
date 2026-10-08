#ifndef _PLAYER_INCLUDE
#define _PLAYER_INCLUDE

#include <glm/glm.hpp>
#include "Bomb.h"
#include "Sprite.h"
#include "TileMap.h"


// Player (Bomberman). Basado en el ejemplo de clase: es un Sprite con
// posicion, salto y colisiones contra el TileMap. Encima le anadimos
// bombas, vidas y god mode para el minijuego.


class Player
{
public:
	Player();
	~Player();

public:
	void init(const glm::ivec2& tileMapPos, ShaderProgram& shaderProgram);
	void update(int deltaTime);
	void render();

	void setTileMap(TileMap* tileMap);
	void setPosition(const glm::vec2& pos);
	void setBombs(vector<Bomb*>* bombs);
	glm::vec2 getPosition() const { return posPlayer; } 

	// Bombas: Scene pregunta cada frame si toca soltar una (con deteccion de flanco hecha aqui dentro)
	bool consumeBombRequest();

	void toggleGodMode() { godMode = !godMode; }
	bool isGodMode() const { return godMode; }

	void hit(); // llamado por Scene cuando toca un enemigo o le alcanza una explosion
	bool isDying() const { return dyingMs > 0; } // para parpadeo de sprite
	int getInvulnerableMs() const { return invulnerableMs; } // para parpadeo de sprite
	int getDyingMs() const { return dyingMs; } // para parpadeo de sprite
	bool isAlive() const { return lives > 0; }
	int getLives() const { return lives; }
	void resetLives() { lives = 3; invulnerableMs = 0; dyingMs = 0; }

private:
	bool bJumping;
	bool collisionWithBomb(const glm::vec2& position);
	glm::ivec2 tileMapDispl, posPlayer;
	int jumpAngle, startY;
	Texture spritesheet;
	Sprite* sprite;
	TileMap* map;
	vector<Bomb*>* bombs;

	bool godMode;
	bool bDying;
	int lives;
	int invulnerableMs; // ms de invulnerabilidad tras el ultimo golpe
	int dyingMs; // ms de parpadeo tras el ultimo golpe

	bool prevSpace, prevG; // para deteccion de flanco (una accion por pulsacion, no por frame)
	bool bombRequest;

};


#endif // _PLAYER_INCLUDE