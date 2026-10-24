#ifndef _BOMB_INCLUDE
#define _BOMB_INCLUDE

#include <glm/glm.hpp>
#include "Sprite.h"
#include "ShaderProgram.h"
#include "SoundManager.h"

enum BombState { BOMB_TICKING, BOMB_EXPLODING, BOMB_DONE };

class Bomb
{
public:
	Bomb();
	~Bomb();

	void init(const glm::ivec2& tileMapPos, const glm::ivec2& localTilePos, int tileSize, ShaderProgram& shaderProgram);
	void update(int deltaTime);
	void render();

	void explode();

	// Posición y dimensiones
	glm::ivec2 getPosition() const { return localPos; }
	glm::vec2 getLocalPosition() const { return glm::vec2(localPos.x, localPos.y); }
	glm::ivec2 getSize() const { return glm::ivec2(size, size); }

	// Estado
	BombState getState() const { return state; }
	bool isDone() const { return state == BOMB_DONE; }
	bool isBlocking() const { return state == BOMB_TICKING; }

	// Propiedades y Power-Ups
	int getBlastRadius() const { return blastRadius; }
	void setBlastRadius(int r) { blastRadius = r; }

	bool isPenetrate() const { return bPenetrate; }
	void setPenetrate(bool p) { bPenetrate = p; }

	bool isRemoteControl() const { return bRemoteControl; }
	void setRemoteControl(bool r) { bRemoteControl = r; }

	bool hasHurt() const { return alreadyHurt; }
	void markHurt() { alreadyHurt = true; }

private:
	glm::ivec2 tileMapDispl, localPos;
	int size;
	int timerMs;
	int explosionMs;
	BombState state;
	int blastRadius;
	bool alreadyHurt;
	bool bPenetrate;
	bool bRemoteControl;

	Texture bombTexture;
	Texture explosionTexture;
	Sprite* bombSprite;
	Sprite* explosionSprite;

	void renderSegment(const glm::vec2& pos, int basePartType, int phase);

	enum BombAnims { TICKING };
	enum ExplosionParts {
		EXP_CENTER = 0,    // 0: Small, 1: Mid, 2: Big
		EXP_HORIZ = 3,     // 3: Small, 4: Mid, 5: Big
		EXP_VERT = 6,      // 6: Small, 7: Mid, 8: Big
		EXP_LEFT = 9,      // 9: Small, 10: Mid, 11: Big
		EXP_RIGHT = 12,    // 12: Small, 13: Mid, 14: Big
		EXP_TOP = 15,      // 15: Small, 16: Mid, 17: Big
		EXP_BOTTOM = 18    // 18: Small, 19: Mid, 20: Big
	};
};

#endif // _BOMB_INCLUDE