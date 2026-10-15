#ifndef _HUD_INCLUDE
#define _HUD_INCLUDE

#include <glm/glm.hpp>
#include "Sprite.h"
#include "Texture.h"
#include "ShaderProgram.h"

class HUD
{
public:
	HUD();
	~HUD();

	void init(ShaderProgram& shaderProgram);
	void render(int timeRemainingMs, int lives, bool hasHeart, int remainingEnemies, int maxBombs, int blastRadius, float viewWidth, float viewHeight);

private:
	void renderTile(int col, int row, const glm::vec2& pos);
	void renderDigit(int digit, const glm::vec2& pos);

	Texture hudTexture;
	Texture bgTexture;
	Sprite* tileSprite;
	Sprite* bgSprite;
	ShaderProgram* program;
};

#endif // _HUD_INCLUDE