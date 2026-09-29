#include "Bomb.h"


#define BOMB_FUSE_MS 2000     
#define BOMB_EXPLOSION_MS 400 


Bomb::Bomb()
{
	sprite = NULL;
}

Bomb::~Bomb()
{
	if (sprite != NULL)
		delete sprite;
}

void Bomb::init(const glm::ivec2& tileMapPos, const glm::ivec2& localTilePos, ShaderProgram& shaderProgram)
{
	tileMapDispl = tileMapPos;
	localPos = localTilePos;
	timerMs = BOMB_FUSE_MS;
	explosionMs = BOMB_EXPLOSION_MS;
	state = BOMB_TICKING;
	blastRadius = 1; // se podria aumentar con un futuro "Fire Up"
	alreadyHurt = false;

	texture.loadFromFile("images/bomb.png", TEXTURE_PIXEL_FORMAT_RGBA);
	// Toda la imagen es un unico frame -> sizeInSpritesheet (1,1)
	sprite = Sprite::createSprite(glm::ivec2(32, 32), glm::vec2(1.f, 1.f), &texture, &shaderProgram);
	sprite->setNumberAnimations(1);
	sprite->setAnimationSpeed(0, 4);
	sprite->addKeyframe(0, glm::vec2(0.f, 0.f));
	sprite->changeAnimation(0);
	sprite->setPosition(glm::vec2(float(tileMapDispl.x + localPos.x), float(tileMapDispl.y + localPos.y)));
}

void Bomb::update(int deltaTime)
{
	sprite->update(deltaTime);

	if (state == BOMB_TICKING)
	{
		timerMs -= deltaTime;
		if (timerMs <= 0)
			state = BOMB_EXPLODING;
	}
	else if (state == BOMB_EXPLODING)
	{
		explosionMs -= deltaTime;
		if (explosionMs <= 0)
			state = BOMB_DONE;
	}
}

void Bomb::render()
{
	if (state == BOMB_DONE)
		return;

	sprite->render();
}