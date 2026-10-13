#ifndef _PLAYER_INCLUDE
#define _PLAYER_INCLUDE

#include <glm/glm.hpp>
#include <vector>
#include "Bomb.h"
#include "Sprite.h"
#include "TileMap.h"
#include "PowerUp.h"

// Player (Bomberman). Basado en el ejemplo de clase: es un Sprite con
// posición, salto y colisiones contra el TileMap. Encima le añadimos
// bombas, vidas y god mode para el minijuego.
class Player
{
public:
	Player();
	~Player();

	void init(const glm::ivec2& tileMapPos, ShaderProgram& shaderProgram);
	void update(int deltaTime);
	void render();

	void setTileMap(TileMap* tileMap);
	void setPosition(const glm::vec2& pos);
	void setBombs(std::vector<Bomb*>* bombs);
	glm::vec2 getPosition() const { return posPlayer; }

	// Bombas: Scene pregunta cada frame si toca soltar una (con detección de flanco hecha aquí dentro)
	bool consumeBombRequest();

	void toggleGodMode() { godMode = !godMode; }
	bool isGodMode() const { return godMode; }

	void hit(); // llamado por Scene cuando toca un enemigo o le alcanza una explosión
	bool isDying() const { return dyingMs > 0; } // para parpadeo de sprite
	int getInvulnerableMs() const { return invulnerableMs; } // para parpadeo de sprite
	int getDyingMs() const { return dyingMs; } // para parpadeo de sprite
	bool isAlive() const { return lives > 0; }
	int getLives() const { return lives; }
	void resetLives() { lives = 3; invulnerableMs = 0; dyingMs = 0; }

	void applyPowerUp(int type);

private:
	bool bJumping;
	bool collisionWithBomb(const glm::vec2& position);
	glm::ivec2 tileMapDispl, posPlayer;
	int jumpAngle, startY;
	Texture spritesheet;
	Sprite* sprite;
	TileMap* map;
	std::vector<Bomb*>* bombs;

	bool godMode;
	bool bDying;
	int lives;
	int invulnerableMs; // ms de invulnerabilidad tras el último golpe
	int dyingMs; // ms de parpadeo tras el último golpe

	bool prevSpace, prevG; // para detección de flanco (una acción por pulsación, no por frame)
	bool bombRequest;

	// Variables para los Power-Ups
	int maxBombs = 1;
	int blastRadius = 2;
	float speed = 2.0f;
	bool bInvincible = false;
	int invincibilityMs = 0;
	bool bHasHeart = false;
	bool bRemoteControl = false;
	bool bPenetrate = false;
};

#endif // _PLAYER_INCLUDE