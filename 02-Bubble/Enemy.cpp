#include "Enemy.h"

#define MOVE_STEP 1
#define FALL_STEP 4

enum EnemyAnim { ENEMY_STAND };

Enemy::Enemy()
{
	sprite = NULL;
	map = NULL;
	bCheckLedges = false;
}

Enemy::~Enemy()
{
	if (sprite != NULL)
		delete sprite;
}

void Enemy::init(const glm::ivec2& tileMapPos, const glm::ivec2& startLocalPos, ShaderProgram& shaderProgram)
{
	tileMapDispl = tileMapPos;
	posEnemy = startLocalPos;
	dir = -1;
	alive = true;
	bCheckLedges = false;

	spritesheet.loadFromFile("images/varied.png", TEXTURE_PIXEL_FORMAT_RGBA);
	sprite = Sprite::createSprite(glm::ivec2(32, 32), glm::vec2(0.5f, 0.5f), &spritesheet, &shaderProgram);
	sprite->setNumberAnimations(1);
	sprite->setAnimationSpeed(ENEMY_STAND, 4);
	sprite->addKeyframe(ENEMY_STAND, glm::vec2(0.5f, 0.f));
	sprite->changeAnimation(ENEMY_STAND);
	sprite->setPosition(glm::vec2(float(tileMapDispl.x + posEnemy.x), float(tileMapDispl.y + posEnemy.y)));
}

void Enemy::update(int deltaTime)
{
	if (!alive || map == NULL)
		return;

	sprite->update(deltaTime);

	if (bCheckLedges)
	{
		int nextX = posEnemy.x + (dir > 0 ? 32 : -MOVE_STEP);
		glm::ivec2 checkFeetPos = glm::ivec2(nextX, posEnemy.y + 32);

		if (!map->collisionMoveDown(checkFeetPos, glm::ivec2(1, 1), &checkFeetPos.y))
		{
			dir = -dir;
		}
	}

	posEnemy.x += dir * MOVE_STEP;
	if (dir < 0 && map->collisionMoveLeft(posEnemy, glm::ivec2(32, 32)))
	{
		posEnemy.x -= dir * MOVE_STEP;
		dir = 1;
	}
	else if (dir > 0 && map->collisionMoveRight(posEnemy, glm::ivec2(32, 32)))
	{
		posEnemy.x -= dir * MOVE_STEP;
		dir = -1;
	}

	posEnemy.y += FALL_STEP;
	map->collisionMoveDown(posEnemy, glm::ivec2(32, 32), &posEnemy.y);

	sprite->setPosition(glm::vec2(float(tileMapDispl.x + posEnemy.x), float(tileMapDispl.y + posEnemy.y)));
}

void Enemy::render()
{
	if (!alive)
		return;

	sprite->render();
}