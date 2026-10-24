#ifndef _PROJECTILE_INCLUDE
#define _PROJECTILE_INCLUDE


#include "Sprite.h"
#include "TileMap.h"


class Projectile
{
public:
	Projectile();
	~Projectile();

	void init(const glm::ivec2& tileMapPos, const glm::vec2& startPos, const glm::vec2& dir, ShaderProgram& shaderProgram);
	void update(int deltaTime, TileMap* map);
	void render();

	bool isAlive() const { return alive; }
	void kill() { alive = false; }

	glm::vec2 getPosition() const { return pos; }
	glm::vec2 getSize() const { return glm::vec2(12.f, 12.f); }

private:
	glm::ivec2 tileMapDispl;
	glm::vec2 pos;
	glm::vec2 velocity;
	bool alive;
	float traveledDist;

	Texture texture;
	Sprite* sprite;

};


#endif // _PROJECTILE_INCLUDE