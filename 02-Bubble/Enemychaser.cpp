#include <cmath>
#include <cstdlib>
#include "EnemyChaser.h"
#include "BombCollision.h"


#define FALL_STEP 4
#define DEATH_ANIM_MS 500

#define DETECT_RADIUS_TILES 5    
#define BASE_MOVE_SPEED 20.0f     
#define CHASE_SPEED_MULT 2.0f   

#define JUMP_ANGLE_STEP 15       
#define JUMP_ARC_HEIGHT 14       

#define HOP_PAUSE_MS 250          
#define HOP_PAUSE_MS_CHASE 120    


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

	float unitX = 0.25f; // 4 columnas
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
	if (map != NULL && map->getTile(tx, ty) != 0)
		return true;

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

void EnemyChaser::tryStep()
{
	if (map == NULL)
		return;

	int tileSize = map->getTileSize();
	int tx = posEnemy.x / tileSize;
	int ty = posEnemy.y / tileSize;

	bool obstacleAhead = tileBlocked(tx + dir, ty);

	if (!obstacleAhead)
	{
		startHop(dir, 1);
		return;
	}

	bool obstacleBeyond = tileBlocked(tx + 2 * dir, ty);
	if (!obstacleBeyond)
	{
		startHop(dir, 2);
	}
	else
	{

		dir = -dir;
	}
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
		int speedMultiplier = bChasing ? int(CHASE_SPEED_MULT) : 1;
		jumpAngle += JUMP_ANGLE_STEP * speedMultiplier;

		float t = float(jumpAngle) / 180.f;
		if (t > 1.f) t = 1.f;

		posEnemy.x = jumpStartX + int(t * jumpDir * jumpTilesCount * tileSize);
		int arcY = int(JUMP_ARC_HEIGHT * sin(3.14159f * t));
		int groundY = posEnemy.y;

		if (jumpAngle >= 180)
		{
			bJumping = false;
			posEnemy.x = jumpStartX + jumpDir * jumpTilesCount * tileSize;
		}
		else
		{
			sprite->setPosition(glm::vec2(float(tileMapDispl.x + posEnemy.x), float(tileMapDispl.y + groundY - arcY)));
			return;
		}
	}

	if (!bJumping)
	{
		if (bChasing)
			dir = (playerPos.x < posEnemy.x) ? -1 : 1;

		// Seleccionar animación según patrulla o dirección de persecución
		int targetAnim = CHASER_WALK;
		if (bChasing) {
			targetAnim = (dir < 0) ? CHASER_CHASE_LEFT : CHASER_CHASE_RIGHT;
		}

		if (sprite->animation() != targetAnim)
			sprite->changeAnimation(targetAnim);

		hopPauseMs -= deltaTime;
		if (hopPauseMs <= 0)
		{
			tryStep();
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