#ifndef _POWERUP_INCLUDE
#define _POWERUP_INCLUDE

#include <glm/glm.hpp>
#include "Sprite.h"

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