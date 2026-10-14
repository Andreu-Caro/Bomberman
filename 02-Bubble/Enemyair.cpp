#include <cstdlib>
#include "EnemyAir.h"


#define FLY_SPEED 40.0f       
#define FLY_TIME_MS 2000    
#define LAND_PAUSE_MS 1500   
#define DEATH_ANIM_MS 500


EnemyAir::EnemyAir()
{
	sprite = NULL;
	map = NULL;
	alive = true;
	bDying = false;
	dyingMs = 0;
	state = AIR_FLYING;
	stateTimerMs = 0;
	dirX = 0.f;
	dirY = 0.f;
	subPixelX = 0.f;
	subPixelY = 0.f;
}

EnemyAir::~EnemyAir()
{
	if (sprite != NULL)
		delete sprite;
}

void EnemyAir::init(const glm::ivec2& tileMapPos, const glm::ivec2& startLocalPos, ShaderProgram& shaderProgram)
{
	tileMapDispl = tileMapPos;
	posEnemy = startLocalPos;
	subPixelX = float(posEnemy.x);
	subPixelY = float(posEnemy.y);

	alive = true;
	bDying = false;
	dyingMs = 0;

	state = AIR_FLYING;
	stateTimerMs = 0;
	pickNewDirection();

	spritesheet.loadFromFile("images/enemyair.png", TEXTURE_PIXEL_FORMAT_RGBA);
	spritesheet.setMagFilter(GL_NEAREST);
	spritesheet.setMinFilter(GL_NEAREST);

	float unitX = 1.0f / 8.0f;
	float unitY = 1.0f / 2.0f;

	sprite = Sprite::createSprite(glm::ivec2(32, 32), glm::vec2(unitX, unitY), &spritesheet, &shaderProgram);
	sprite->setNumberAnimations(7); 

	sprite->setAnimationSpeed(0, 1);
	sprite->addKeyframe(0, glm::vec2(2.0f * unitX, 0.0f * unitY));

	sprite->setAnimationSpeed(1, 8);
	sprite->addKeyframe(1, glm::vec2(0.0f * unitX, 0.0f * unitY));
	sprite->addKeyframe(1, glm::vec2(1.0f * unitX, 0.0f * unitY));

	sprite->setAnimationSpeed(2, 8);
	sprite->addKeyframe(2, glm::vec2(3.0f * unitX, 0.0f * unitY));
	sprite->addKeyframe(2, glm::vec2(4.0f * unitX, 0.0f * unitY));

	sprite->setAnimationSpeed(3, 1);
	sprite->addKeyframe(3, glm::vec2(2.0f * unitX, 1.0f * unitY));

	sprite->setAnimationSpeed(4, 8);
	sprite->addKeyframe(4, glm::vec2(0.0f * unitX, 1.0f * unitY));
	sprite->addKeyframe(4, glm::vec2(1.0f * unitX, 1.0f * unitY));

	sprite->setAnimationSpeed(5, 8);
	sprite->addKeyframe(5, glm::vec2(3.0f * unitX, 1.0f * unitY));
	sprite->addKeyframe(5, glm::vec2(4.0f * unitX, 1.0f * unitY));

	sprite->setAnimationSpeed(6, 8);
	sprite->addKeyframe(6, glm::vec2(5.0f * unitX, 0.0f * unitY));
	sprite->addKeyframe(6, glm::vec2(6.0f * unitX, 0.0f * unitY));
	sprite->addKeyframe(6, glm::vec2(7.0f * unitX, 0.0f * unitY));

	sprite->changeAnimation(0);
	sprite->setPosition(glm::vec2(float(tileMapDispl.x + posEnemy.x), float(tileMapDispl.y + posEnemy.y)));
}

void EnemyAir::pickNewDirection()
{
	float vx = (rand() % 2 == 0) ? 1.0f : -1.0f;
	float vy = (rand() % 2 == 0) ? 1.0f : -1.0f;

	glm::vec2 dir = glm::normalize(glm::vec2(vx, vy));
	dirX = dir.x;
	dirY = dir.y;
}

bool EnemyAir::tileIsFree(int tx, int ty) const
{
	if (map == NULL)
		return true;
	return map->getTile(tx, ty) == 0; 
}

void EnemyAir::kill()
{
	if (!alive || bDying)
		return;

	bDying = true;
	dyingMs = DEATH_ANIM_MS;
	if (sprite != NULL)
		sprite->changeAnimation(6);
}

void EnemyAir::update(int deltaTime)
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
	glm::ivec2 mapSizeTiles = map->getMapSize();
	int mapWidthPx = mapSizeTiles.x * tileSize;
	int mapHeightPx = mapSizeTiles.y * tileSize;

	stateTimerMs += deltaTime;

	if (state == AIR_FLYING)
	{
		if (stateTimerMs >= FLY_TIME_MS)
		{
			// Pausa en el aire
			state = AIR_LANDED;
			stateTimerMs = 0;
			dirX = 0.f;
			dirY = 0.f;

			subPixelX = float(round(subPixelX / tileSize) * tileSize);
			subPixelY = float(round(subPixelY / tileSize) * tileSize);

			int currentAnim = sprite->animation();
			if (currentAnim == 3 || currentAnim == 4 || currentAnim == 5) {
				sprite->changeAnimation(3); 
			}
			else {
				sprite->changeAnimation(0); 
			}
		}
		else
		{
			float dt = float(deltaTime) / 1000.0f;

			subPixelX += dirX * FLY_SPEED * dt;
			subPixelY += dirY * FLY_SPEED * dt;

			float minX = 0.f;
			float maxX = float(mapWidthPx - 32 - tileSize);
			float minY = 0.f;
			float maxY = float(mapHeightPx - 32 - tileSize);

			// Rebote limpio en los bordes
			if (subPixelX <= minX) {
				subPixelX = minX;
				float vy = (rand() % 2 == 0) ? 1.0f : -1.0f;
				glm::vec2 dir = glm::normalize(glm::vec2(1.0f, vy));
				dirX = dir.x;
				dirY = dir.y;
			}
			else if (subPixelX >= maxX) {
				subPixelX = maxX;
				float vy = (rand() % 2 == 0) ? 1.0f : -1.0f;
				glm::vec2 dir = glm::normalize(glm::vec2(-1.0f, vy));
				dirX = dir.x;
				dirY = dir.y;
			}

			if (subPixelY <= minY) {
				subPixelY = minY;
				float vx = (rand() % 2 == 0) ? 1.0f : -1.0f;
				glm::vec2 dir = glm::normalize(glm::vec2(vx, 1.0f));
				dirX = dir.x;
				dirY = dir.y;
			}
			else if (subPixelY >= maxY) {
				subPixelY = maxY;
				float vx = (rand() % 2 == 0) ? 1.0f : -1.0f;
				glm::vec2 dir = glm::normalize(glm::vec2(vx, -1.0f));
				dirX = dir.x;
				dirY = dir.y;
			}

			if (dirX < 0.f) {
				if (dirY < 0.f) {
					if (sprite->animation() != 1) sprite->changeAnimation(1);
				}
				else {
					if (sprite->animation() != 2) sprite->changeAnimation(2);
				}
			}
			else {
				if (dirY < 0.f) {
					if (sprite->animation() != 4) sprite->changeAnimation(4);
				}
				else {
					if (sprite->animation() != 5) sprite->changeAnimation(5);
				}
			}
		}
	}
	else if (state == AIR_LANDED)
	{
		dirX = 0.f;
		dirY = 0.f;

		if (stateTimerMs >= LAND_PAUSE_MS)
		{
			state = AIR_FLYING;
			stateTimerMs = 0;
			pickNewDirection();
		}
	}

	posEnemy.x = int(subPixelX);
	posEnemy.y = int(subPixelY);

	sprite->setPosition(glm::vec2(float(tileMapDispl.x + posEnemy.x), float(tileMapDispl.y + posEnemy.y)));
}

void EnemyAir::render()
{
	if (!alive)
		return;

	sprite->render();
}