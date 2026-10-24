#include <iostream>
#include <cmath>
#include "Enemy.h"
#include "BombCollision.h"

#define FALL_STEP 4
#define DEATH_ANIM_MS 600
#define MOVE_SPEED 20.0f
#define WALK_TIME_MS 2200
#define PAUSE_TIME_MS 1400

Enemy::Enemy()
{
	sprite = NULL;
	map = NULL;
	bCheckLedges = false;
	bDying = false;
	dyingMs = 0;
	alive = true;
	dir = -1;
	subPixelX = 0.0f;
	bPaused = false;
	stateTimerMs = 0;
	bombs = NULL;
	bHasPlatform = false;
	platformPos = glm::vec2(0.0f, 0.0f);
	platformSize = glm::vec2(0.0f, 0.0f);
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
	subPixelX = float(posEnemy.x);
	dir = -1;
	alive = true;
	bDying = false;
	dyingMs = 0;
	bCheckLedges = false;
	bPaused = false;
	stateTimerMs = 0;
	bHasPlatform = false;

	spritesheet.loadFromFile("images/enemy.png", TEXTURE_PIXEL_FORMAT_RGBA);
	spritesheet.setMagFilter(GL_NEAREST);
	spritesheet.setMinFilter(GL_NEAREST);

	float unitX = 0.25f; // 1.0f / 4 columnas
	float unitY = 0.5f;  // 1.0f / 2 filas

	sprite = Sprite::createSprite(glm::ivec2(32, 32), glm::vec2(unitX, unitY), &spritesheet, &shaderProgram);
	sprite->setNumberAnimations(3);

	// 1. Caminar Izquierda
	sprite->setAnimationSpeed(ENEMY_MOVE_LEFT, 6);
	sprite->addKeyframe(ENEMY_MOVE_LEFT, glm::vec2(0.0f * unitX, 0.0f * unitY));
	sprite->addKeyframe(ENEMY_MOVE_LEFT, glm::vec2(1.0f * unitX, 0.0f * unitY));

	// 2. Caminar Derecha
	sprite->setAnimationSpeed(ENEMY_MOVE_RIGHT, 6);
	sprite->addKeyframe(ENEMY_MOVE_RIGHT, glm::vec2(0.0f * unitX, 0.0f * unitY));
	sprite->addKeyframe(ENEMY_MOVE_RIGHT, glm::vec2(1.0f * unitX, 0.0f * unitY));

	// 3. ANIMACIÓN DE MUERTE
	sprite->setAnimationSpeed(ENEMY_DIE, 7);
	sprite->addKeyframe(ENEMY_DIE, glm::vec2(0.0f * unitX, 1.0f * unitY));
	sprite->addKeyframe(ENEMY_DIE, glm::vec2(1.0f * unitX, 1.0f * unitY));
	sprite->addKeyframe(ENEMY_DIE, glm::vec2(2.0f * unitX, 1.0f * unitY));
	sprite->addKeyframe(ENEMY_DIE, glm::vec2(3.0f * unitX, 1.0f * unitY));

	sprite->changeAnimation(ENEMY_MOVE_LEFT);
	sprite->setPosition(glm::vec2(float(tileMapDispl.x + posEnemy.x), float(tileMapDispl.y + posEnemy.y)));
}

void Enemy::setPlatformBounds(const glm::vec2& pos, const glm::vec2& size)
{
	bHasPlatform = true;
	platformPos = pos;
	platformSize = size;
}

void Enemy::kill()
{
	if (!alive || bDying)
		return;

	bDying = true;
	dyingMs = DEATH_ANIM_MS;
	if (sprite != NULL)
		sprite->changeAnimation(ENEMY_DIE);
}

void Enemy::update(int deltaTime)
{
	if (!alive || map == NULL)
		return;

	sprite->update(deltaTime);

	if (bDying)
	{
		dyingMs -= deltaTime;
		if (dyingMs <= 0)
		{
			bDying = false;
			alive = false;
		}
		return;
	}

	stateTimerMs += deltaTime;

	if (bPaused)
	{
		if (stateTimerMs >= PAUSE_TIME_MS)
		{
			bPaused = false;
			stateTimerMs = 0;
		}
	}
	else
	{
		if (stateTimerMs >= WALK_TIME_MS)
		{
			bPaused = true;
			stateTimerMs = 0;
		}
	}

	if (!bPaused)
	{
		// Detección de precipicios
		if (bCheckLedges)
		{
			int nextX = posEnemy.x + (dir > 0 ? 32 : -1);
			glm::ivec2 checkFeetPos = glm::ivec2(nextX, posEnemy.y + 32);

			bool onMapGround = map->collisionMoveDown(checkFeetPos, glm::ivec2(1, 1), &checkFeetPos.y);
			bool onPlatformGround = false;

			if (bHasPlatform)
			{
				if (checkFeetPos.x >= platformPos.x && checkFeetPos.x <= platformPos.x + platformSize.x &&
					checkFeetPos.y >= platformPos.y && checkFeetPos.y <= platformPos.y + 12.0f)
				{
					onPlatformGround = true;
				}
			}

			if (!onMapGround && !onPlatformGround)
			{
				dir = -dir;
			}
		}

		float moveAmount = dir * MOVE_SPEED * (float(deltaTime) / 1000.0f);
		subPixelX += moveAmount;
		posEnemy.x = int(subPixelX);

		if (dir < 0)
		{
			if (sprite->animation() != ENEMY_MOVE_LEFT)
				sprite->changeAnimation(ENEMY_MOVE_LEFT);

			if (map->collisionMoveLeft(posEnemy, glm::ivec2(32, 32)))
			{
				posEnemy.x -= int(ceil(abs(moveAmount)));
				subPixelX = float(posEnemy.x);
				dir = 1;
				sprite->changeAnimation(ENEMY_MOVE_RIGHT);
			}
		}
		else if (dir > 0)
		{
			if (sprite->animation() != ENEMY_MOVE_RIGHT)
				sprite->changeAnimation(ENEMY_MOVE_RIGHT);

			if (map->collisionMoveRight(posEnemy, glm::ivec2(32, 32)))
			{
				posEnemy.x -= int(ceil(abs(moveAmount)));
				subPixelX = float(posEnemy.x);
				dir = -1;
				sprite->changeAnimation(ENEMY_MOVE_LEFT);
			}
		}
	}

	// Gravedad y soporte sobre el suelo del mapa o la plataforma
	posEnemy.y += FALL_STEP;
	bool onGround = map->collisionMoveDown(posEnemy, glm::ivec2(32, 32), &posEnemy.y);

	if (!onGround && bHasPlatform)
	{
		// Comprobar si los pies del enemigo tocan la parte superior de la plataforma
		if (posEnemy.x + 32 > platformPos.x && posEnemy.x < platformPos.x + platformSize.x)
		{
			if (posEnemy.y + 32 >= platformPos.y && posEnemy.y + 32 <= platformPos.y + FALL_STEP + 8.0f)
			{
				posEnemy.y = int(platformPos.y - 32.0f);
			}
		}
	}

	sprite->setPosition(glm::vec2(float(tileMapDispl.x + posEnemy.x), float(tileMapDispl.y + posEnemy.y)));
}

void Enemy::setBombs(std::vector<Bomb*>* bombs)
{
	this->bombs = bombs;
}

void Enemy::render()
{
	if (!alive)
		return;

	sprite->render();
}