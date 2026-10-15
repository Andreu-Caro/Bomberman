#include <cmath>
#include <cstdlib>
#include "EnemyChaser.h"
#include "BombCollision.h"
#include <iostream>


#define FALL_STEP 4
#define DEATH_ANIM_MS 500

#define DETECT_RADIUS_TILES 3    
#define BASE_MOVE_SPEED 20.0f     
#define CHASE_SPEED_MULT 2.0f   

#define JUMP_ANGLE_STEP 8       
#define JUMP_ARC_HEIGHT 14       

#define HOP_PAUSE_MS 450          
#define HOP_PAUSE_MS_CHASE 220    


EnemyChaser::EnemyChaser()
{
	sprite = NULL;
	map = NULL;
	bombs = NULL;
	alive = true;
	bDying = false;
	dyingMs = 0;
	bJumping = false;
	bChasing = false;
	dir = -1;
	hopPauseMs = 0;
}

EnemyChaser::~EnemyChaser()
{
	if (sprite != NULL)
		delete sprite;
}

void EnemyChaser::init(const glm::ivec2& tileMapPos, const glm::ivec2& startLocalPos, ShaderProgram& shaderProgram)
{
	tileMapDispl = tileMapPos;
	posEnemy = startLocalPos;
	dir = -1;
	bJumping = false;
	bChasing = false;
	alive = true;
	bDying = false;
	dyingMs = 0;
	hopPauseMs = HOP_PAUSE_MS;


	spritesheet.loadFromFile("images/enemychaser.png", TEXTURE_PIXEL_FORMAT_RGBA);
	spritesheet.setMagFilter(GL_NEAREST);
	spritesheet.setMinFilter(GL_NEAREST);

	float unitX = 1.0f/7.0f; // 7 columnas
	float unitY = 0.5f;  // 2 filas

	sprite = Sprite::createSprite(glm::ivec2(32, 32), glm::vec2(unitX, unitY), &spritesheet, &shaderProgram);
	sprite->setNumberAnimations(4);

	sprite->setAnimationSpeed(CHASER_WALK, 6);
	sprite->addKeyframe(CHASER_WALK, glm::vec2(2.0f * unitX, 0.0f * unitY));
	sprite->addKeyframe(CHASER_WALK, glm::vec2(3.0f * unitX, 0.0f * unitY));

	sprite->setAnimationSpeed(CHASER_CHASE_LEFT, 10);
	sprite->addKeyframe(CHASER_CHASE_LEFT, glm::vec2(0.0f * unitX, 0.0f * unitY));
	sprite->addKeyframe(CHASER_CHASE_LEFT, glm::vec2(1.0f * unitX, 0.0f * unitY));

	sprite->setAnimationSpeed(CHASER_CHASE_RIGHT, 10);
	sprite->addKeyframe(CHASER_CHASE_RIGHT, glm::vec2(0.0f * unitX, 1.0f * unitY));
	sprite->addKeyframe(CHASER_CHASE_RIGHT, glm::vec2(1.0f * unitX, 1.0f * unitY));

	sprite->setAnimationSpeed(CHASER_DIE, 7);
	sprite->addKeyframe(CHASER_DIE, glm::vec2(4.0f * unitX, 0.0f * unitY));
	sprite->addKeyframe(CHASER_DIE, glm::vec2(5.0f * unitX, 0.0f * unitY));
	sprite->addKeyframe(CHASER_DIE, glm::vec2(6.0f * unitX, 0.0f * unitY));

	sprite->changeAnimation(CHASER_WALK);
	sprite->setPosition(glm::vec2(float(tileMapDispl.x + posEnemy.x), float(tileMapDispl.y + posEnemy.y)));
}

bool EnemyChaser::tileBlocked(int tx, int ty) const
{
	if (map != NULL)
	{
		glm::ivec2 mapSize = map->getMapSize();
		if (tx < 0 || tx >= mapSize.x || ty < 0 || ty >= mapSize.y)
			return true; // fuera del mapa -> se trata como pared

		if (map->isSolidTile(map->getTile(tx, ty)))
			return true;
	}

	if (bombs != NULL)
	{
		int tileSize = map->getTileSize();
		for (Bomb* b : *bombs)
		{
			if (b == NULL || !b->isBlocking())
				continue;
			glm::ivec2 bpos = b->getPosition();
			if (bpos.x / tileSize == tx && bpos.y / tileSize == ty)
				return true;
		}
	}
	return false;
}

void EnemyChaser::startHop(int hopDir, int tilesCount)
{
	bJumping = true;
	jumpAngle = 0;
	jumpStartX = posEnemy.x;
	jumpDir = hopDir;
	jumpTilesCount = tilesCount;
	dir = hopDir;
	int targetAnim = CHASER_WALK;
	if (bChasing) {
		targetAnim = (dir < 0) ? CHASER_CHASE_LEFT : CHASER_CHASE_RIGHT;
	}

	if (sprite->animation() != targetAnim)
		sprite->changeAnimation(targetAnim);
}

void EnemyChaser::tryStep(int preferredDir)
{
	if (map == NULL)
		return;

	int tileSize = map->getTileSize();
	int tx = posEnemy.x / tileSize;
	int ty = (posEnemy.y + 16) / tileSize;

	// Probamos primero la direccion preferida (hacia el jugador si se persigue,
	// o la direccion de patrulla si no); si ahi esta bloqueado del todo,
	// probamos la direccion contraria antes de rendirnos.
	for (int attempt = 0; attempt < 2; attempt++)
	{
		int d = (attempt == 0) ? preferredDir : -preferredDir;

		bool obstacleAhead = tileBlocked(tx + d, ty);
		if (!obstacleAhead)
		{
			startHop(d, 1);
			return;
		}

		bool obstacleBeyond = tileBlocked(tx + 2 * d, ty);
		if (!obstacleBeyond)
		{
			startHop(d, 2);
			return;
		}
	}
	// Bloqueado en ambas direcciones: se queda quieto este ciclo y lo reintenta
	// en el siguiente (hopPauseMs ya se resetea en el sitio desde donde se llama).
}

void EnemyChaser::kill()
{
	if (!alive || bDying)
		return;

	bDying = true;
	dyingMs = DEATH_ANIM_MS;
	bJumping = false;
	if (sprite != NULL)
		sprite->changeAnimation(CHASER_DIE);
}

void EnemyChaser::update(int deltaTime, const glm::ivec2& playerPos)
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

	int tileSize = map->getTileSize();

	glm::vec2 myCenter(posEnemy.x + 16.f, posEnemy.y + 16.f);
	glm::vec2 plCenter(playerPos.x + 16.f, playerPos.y + 16.f);
	float dist = glm::length(myCenter - plCenter);
	bChasing = dist <= float(DETECT_RADIUS_TILES * tileSize);

	if (bJumping)
	{
		jumpAngle += JUMP_ANGLE_STEP;

		float t = float(jumpAngle) / 180.f;
		if (t > 1.f) t = 1.f;

		posEnemy.x = jumpStartX + int(t * jumpDir * jumpTilesCount * tileSize);
		int arcY = int(JUMP_ARC_HEIGHT * sin(3.14159f * t));

		int groundY = posEnemy.y;

		if (jumpAngle >= 180)
		{
			bJumping = false;
			posEnemy.x = jumpStartX + jumpDir * jumpTilesCount * tileSize;

			// Forzamos un chequeo de gravedad inmediato al aterrizar para fijarlo bien al suelo
			map->collisionMoveDown(posEnemy, glm::ivec2(32, 32), &posEnemy.y);
		}

		sprite->setPosition(glm::vec2(float(tileMapDispl.x + posEnemy.x), float(tileMapDispl.y + groundY - arcY)));
		return;
	}

	if (!bJumping)
	{
		int preferredDir = bChasing ? ((playerPos.x < posEnemy.x) ? -1 : 1) : dir;

		int targetAnim = CHASER_WALK;
		if (bChasing)
			targetAnim = (preferredDir < 0) ? CHASER_CHASE_LEFT : CHASER_CHASE_RIGHT;

		if (sprite->animation() != targetAnim)
			sprite->changeAnimation(targetAnim);

		hopPauseMs -= deltaTime;
		if (hopPauseMs <= 0)
		{
			tryStep(preferredDir);
			hopPauseMs = bChasing ? HOP_PAUSE_MS_CHASE : HOP_PAUSE_MS;
		}
	}

	// Gravedad
	posEnemy.y += FALL_STEP;
	map->collisionMoveDown(posEnemy, glm::ivec2(32, 32), &posEnemy.y);

	sprite->setPosition(glm::vec2(float(tileMapDispl.x + posEnemy.x), float(tileMapDispl.y + posEnemy.y)));
}

void EnemyChaser::render()
{
	if (!alive)
		return;

	sprite->render();
}