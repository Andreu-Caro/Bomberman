#ifndef _BOMB_INCLUDE
#define _BOMB_INCLUDE


#include "Sprite.h"


enum BombState { BOMB_TICKING, BOMB_EXPLODING, BOMB_DONE };

class Bomb
{
public:
	Bomb();
	~Bomb();

	void init(const glm::ivec2& tileMapPos, const glm::ivec2& localTilePos, ShaderProgram& shaderProgram);
	void update(int deltaTime);
	void render();

	glm::ivec2 getPosition() const { return localPos; }
	glm::ivec2 getSize() const { return glm::ivec2(32, 32); }

	BombState getState() const { return state; }
	bool isDone() const { return state == BOMB_DONE; }

	int getBlastRadius() const { return blastRadius; }
	void setBlastRadius(int r) { blastRadius = r; }

	bool hasHurt() const { return alreadyHurt; }
	void markHurt() { alreadyHurt = true; }

private:
	glm::ivec2 tileMapDispl, localPos;
	int timerMs, explosionMs;
	BombState state;
	int blastRadius;
	bool alreadyHurt;

	Texture texture;
	Sprite* sprite;

};


#endif // _BOMB_INCLUDE