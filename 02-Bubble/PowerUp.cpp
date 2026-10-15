#include <iostream>
#include "PowerUp.h"

PowerUp::PowerUp()
{
	sprite = NULL;
	type = 0;
}

PowerUp::~PowerUp()
{
	if (sprite != NULL)
		delete sprite;
}

void PowerUp::init(const glm::ivec2& tileMapPos, const glm::ivec2& startLocalPos, int itemType, ShaderProgram& shaderProgram)
{
	tileMapDispl = tileMapPos;
	posPowerUp = glm::vec2(startLocalPos.x, startLocalPos.y);
	type = itemType;

	spritesheet.loadFromFile("images/mejoras.png", TEXTURE_PIXEL_FORMAT_RGBA);
	spritesheet.setMagFilter(GL_NEAREST);
	spritesheet.setMinFilter(GL_NEAREST);

	float unitX = 0.25f;
	float unitY = 0.25f;

	int col = type % 4;
	int row = type / 4;

	sprite = Sprite::createSprite(glm::ivec2(32, 32), glm::vec2(unitX, unitY), &spritesheet, &shaderProgram);
	sprite->setNumberAnimations(1);

	sprite->setAnimationSpeed(0, 1);
	sprite->addKeyframe(0, glm::vec2(col * unitX, row * unitY));
	sprite->changeAnimation(0);

	sprite->setPosition(glm::vec2(float(tileMapDispl.x + posPowerUp.x), float(tileMapDispl.y + posPowerUp.y)));
}

void PowerUp::render()
{
	if (sprite != NULL)
		sprite->render();
}