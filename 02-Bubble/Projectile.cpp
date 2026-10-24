#include "Projectile.h"


#define PROJECTILE_SPEED 120.0f
#define PROJECTILE_MAX_RANGE 400.0f


Projectile::Projectile()
{
	sprite = NULL;
	alive = true;
	traveledDist = 0.f;
}

Projectile::~Projectile()
{
	if (sprite != NULL)
		delete sprite;
}

void Projectile::init(const glm::ivec2& tileMapPos, const glm::vec2& startPos, const glm::vec2& dir, ShaderProgram& shaderProgram)
{
	tileMapDispl = tileMapPos;
	pos = startPos;
	velocity = glm::normalize(dir) * PROJECTILE_SPEED;
	alive = true;
	traveledDist = 0.f;

	texture.loadFromFile("images/bossprojectile.png", TEXTURE_PIXEL_FORMAT_RGBA);
	texture.setMagFilter(GL_NEAREST);
	texture.setMinFilter(GL_NEAREST);

	sprite = Sprite::createSprite(glm::ivec2(12, 12), glm::vec2(1.f, 1.f), &texture, &shaderProgram);
	sprite->setNumberAnimations(1);
	sprite->setAnimationSpeed(0, 1);
	sprite->addKeyframe(0, glm::vec2(0.f, 0.f));
	sprite->changeAnimation(0);
	sprite->setPosition(glm::vec2(float(tileMapDispl.x + pos.x), float(tileMapDispl.y + pos.y)));
}

void Projectile::update(int deltaTime, TileMap* map)
{
	if (!alive)
		return;

	float dt = float(deltaTime) / 1000.f;
	glm::vec2 step = velocity * dt;
	pos += step;
	traveledDist += glm::length(step);

	if (traveledDist >= PROJECTILE_MAX_RANGE)
	{
		alive = false;
		return;
	}

	if (map != NULL)
	{
		int tileSize = map->getTileSize();
		glm::ivec2 mapSizeTiles = map->getMapSize();
		float mapWidthPx = float(mapSizeTiles.x * tileSize);
		float mapHeightPx = float(mapSizeTiles.y * tileSize);

		if (pos.x < 0.f || pos.y < 0.f ||
			pos.x + 12.f > mapWidthPx || pos.y + 12.f > mapHeightPx)
		{
			alive = false;
			return;
		}
	}

	sprite->setPosition(glm::vec2(float(tileMapDispl.x + pos.x), float(tileMapDispl.y + pos.y)));
}

void Projectile::render()
{
	if (alive && sprite != NULL)
		sprite->render();
}