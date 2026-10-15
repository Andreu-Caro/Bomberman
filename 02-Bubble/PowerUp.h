#ifndef _POWERUP_INCLUDE
#define _POWERUP_INCLUDE

#include <glm/glm.hpp>
#include "Sprite.h"
#include "Texture.h"
#include "ShaderProgram.h"

enum PowerUpType {
	POWERUP_BOMB_UP = 0,
	POWERUP_FIRE_UP = 1,
	POWERUP_SPEED_UP = 2,
	POWERUP_INVINCIBILITY = 3,
	POWERUP_HEART = 4,
	POWERUP_UNKNOWN_5 = 5,
	POWERUP_CLOGS = 6,
	POWERUP_CLOCK = 7,
	POWERUP_UNKNOWN_8 = 8,
	POWERUP_REMOTE_CONTROL = 9,
	POWERUP_PENETRATE = 10,
	POWERUP_UNKNOWN_11 = 11
};

class PowerUp
{
public:
	PowerUp();
	~PowerUp();

	void init(const glm::ivec2& tileMapPos, const glm::ivec2& startLocalPos, int itemType, ShaderProgram& shaderProgram);
	void render();

	glm::vec2 getPosition() const { return posPowerUp; }
	glm::vec2 getSize() const { return glm::vec2(32, 32); }
	int getType() const { return type; }

private:
	glm::ivec2 tileMapDispl;
	glm::vec2 posPowerUp;
	int type;
	Texture spritesheet;
	Sprite* sprite;
};

#endif // _POWERUP_INCLUDE