#ifndef _POWERUP_INCLUDE
#define _POWERUP_INCLUDE

#include <glm/glm.hpp>
#include "Sprite.h"

// Definimos el enum fuera de la clase para que sea accesible globalmente
enum PowerUpType
{
	POWERUP_BOMB_UP = 0,       // 1- Bomb Up
	POWERUP_FIRE_UP = 1,       // 2- Fire Up
	POWERUP_SPEED_UP = 2,      // 3- Speed Up
	POWERUP_INVINCIBILITY = 3, // 4- Invincibility Suit
	POWERUP_HEART = 4,         // 5- Heart
	POWERUP_UNUSED_6 = 5,      // 6- XXX
	POWERUP_CLOGS = 6,         // 7- Clogs (Speed Down)
	POWERUP_CLOCK = 7,         // 8- Clock
	POWERUP_UNUSED_9 = 8,      // 9- Vacío
	POWERUP_REMOTE_CONTROL = 9,// 10- Remote Control
	POWERUP_PENETRATE = 10,    // 11- Penetrate
	POWERUP_UNUSED_12 = 11     // 12- XXX
};

class PowerUp
{
public:
	PowerUp();
	~PowerUp();

	void init(const glm::ivec2& tileMapPos, const glm::ivec2& startLocalPos, int itemType, ShaderProgram& shaderProgram);
	void render();

	glm::ivec2 getPosition() const { return posPowerUp; }
	glm::ivec2 getSize() const { return glm::ivec2(32, 32); }
	int getType() const { return type; }

private:
	glm::ivec2 tileMapDispl, posPowerUp;
	int type;

	Texture spritesheet;
	Sprite* sprite;
};

#endif // _POWERUP_INCLUDE