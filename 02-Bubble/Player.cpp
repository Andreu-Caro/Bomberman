#include <cmath>
#include <iostream>
#include <algorithm>
#include <GL/glew.h>
#include "Player.h"
#include "Game.h"
#include "BombCollision.h"
#include "PowerUp.h"
#include "SoundManager.h"

#define JUMP_HEIGHT 96
#define JUMP_ANGLE_STEP 6
#define FALL_STEP 4
#define BASE_MOVE_STEP 2
#define INVULNERABLE_MS 1200
#define DEATH_ANIM_MS 2000

enum PlayerAnims
{
	STAND_LEFT, STAND_RIGHT, MOVE_LEFT, MOVE_RIGHT, JUMP_LEFT, JUMP_RIGHT, HIT_BALLS, DEATH_FINAL, WIN_STAND
};

Player::Player()
{
	sprite = NULL;
	map = NULL;
	bombs = NULL;

	lives = 3;
	blastRadius = 1;
	maxBombs = 1;
	speed = 2.0f;
	bHasHeart = false;
	bRemoteControl = false;
	bPenetrate = false;
	stepTimer = 0;
	blinkTimerMs = 0;
	godMode = false;
	invulnerableMs = 0;
	dyingMs = 0;
	bDying = false;
	bJumping = false;
	bombRequest = false;
	jumpAngle = 0;
	prevG = false;
	prevSpace = false;
	startY = 0;
	bFrozen = false;
}

Player::~Player()
{
	if (sprite != NULL)
		delete sprite;
}

void Player::init(const glm::ivec2& tileMapPos, ShaderProgram& shaderProgram)
{
	bJumping = false;
	bDying = false;
	godMode = false;

	lives = 3;
	blastRadius = 1;
	maxBombs = 1;
	speed = 2.0f;
	bHasHeart = false;
	bRemoteControl = false;
	bPenetrate = false;

	invulnerableMs = 0;
	dyingMs = 0;
	blinkTimerMs = 0;
	prevSpace = false;
	prevG = false;
	bombRequest = false;
	bFrozen = false;

	spritesheet.loadFromFile("images/Bomberman.png", TEXTURE_PIXEL_FORMAT_RGBA);
	spritesheet.setMinFilter(GL_NEAREST);
	spritesheet.setMagFilter(GL_NEAREST);

	sprite = Sprite::createSprite(glm::ivec2(32, 32), glm::vec2(1.0f / 4.0f, 1.0f / 7.0f), &spritesheet, &shaderProgram);
	sprite->setNumberAnimations(9);

	float unitX = 1.0f / 4.0f;
	float unitY = 1.0f / 7.0f;

	// STAND_LEFT
	sprite->setAnimationSpeed(STAND_LEFT, 8);
	sprite->addKeyframe(STAND_LEFT, glm::vec2(0.0f * unitX, 0.0f * unitY));

	// STAND_RIGHT
	sprite->setAnimationSpeed(STAND_RIGHT, 8);
	sprite->addKeyframe(STAND_RIGHT, glm::vec2(1.0f * unitX, 0.0f * unitY));

	// MOVE_LEFT
	sprite->setAnimationSpeed(MOVE_LEFT, 8);
	sprite->addKeyframe(MOVE_LEFT, glm::vec2(0.0f * unitX, 0.0f * unitY));
	sprite->addKeyframe(MOVE_LEFT, glm::vec2(0.0f * unitX, 1.0f * unitY));
	sprite->addKeyframe(MOVE_LEFT, glm::vec2(0.0f * unitX, 2.0f * unitY));

	// MOVE_RIGHT
	sprite->setAnimationSpeed(MOVE_RIGHT, 8);
	sprite->addKeyframe(MOVE_RIGHT, glm::vec2(1.0f * unitX, 0.0f * unitY));
	sprite->addKeyframe(MOVE_RIGHT, glm::vec2(1.0f * unitX, 1.0f * unitY));
	sprite->addKeyframe(MOVE_RIGHT, glm::vec2(1.0f * unitX, 2.0f * unitY));

	// JUMP_LEFT
	sprite->setAnimationSpeed(JUMP_LEFT, 8);
	sprite->addKeyframe(JUMP_LEFT, glm::vec2(0.0f * unitX, 3.0f * unitY));

	// JUMP_RIGHT
	sprite->setAnimationSpeed(JUMP_RIGHT, 8);
	sprite->addKeyframe(JUMP_RIGHT, glm::vec2(1.0f * unitX, 3.0f * unitY));

	// HIT_BALLS (Muerte cuando aún le quedan vidas)
	sprite->setAnimationSpeed(HIT_BALLS, 6);
	sprite->addKeyframe(HIT_BALLS, glm::vec2(3.0f * unitX, 0.0f * unitY));
	sprite->addKeyframe(HIT_BALLS, glm::vec2(3.0f * unitX, 1.0f * unitY));
	sprite->addKeyframe(HIT_BALLS, glm::vec2(3.0f * unitX, 2.0f * unitY));

	// DEATH_FINAL (Muerte final / Game Over)
	sprite->setAnimationSpeed(DEATH_FINAL, 4);
	sprite->addKeyframe(DEATH_FINAL, glm::vec2(3.0f * unitX, 3.0f * unitY));
	sprite->addKeyframe(DEATH_FINAL, glm::vec2(3.0f * unitX, 4.0f * unitY));

	// WIN_STAND
	sprite->setAnimationSpeed(WIN_STAND, 1);
	sprite->addKeyframe(WIN_STAND, glm::vec2(2.0f * unitX, 3.0f * unitY));

	sprite->changeAnimation(STAND_LEFT);
	tileMapDispl = tileMapPos;
	sprite->setPosition(glm::vec2(float(tileMapDispl.x + posPlayer.x), float(tileMapDispl.y + posPlayer.y)));
}

void Player::setBombs(std::vector<Bomb*>* bombs)
{
	this->bombs = bombs;
}

bool Player::collisionWithBomb(const glm::vec2& position)
{
	if (bombs == NULL)
		return false;

	glm::vec2 playerSize(20.f, 32.f);
	glm::vec2 playerPos = position + glm::vec2(6.f, 0.f);
	glm::vec2 currentPos = glm::vec2(posPlayer) + glm::vec2(6.f, 0.f);

	for (Bomb* bomb : *bombs)
	{
		if (bomb == NULL || !bomb->isBlocking())
			continue;

		glm::vec2 bombPosition = glm::vec2(bomb->getPosition().x, bomb->getPosition().y);
		glm::vec2 bombSize(32.f, 32.f);

		bool currentlyInside =
			currentPos.x < bombPosition.x + bombSize.x &&
			currentPos.x + playerSize.x > bombPosition.x &&
			currentPos.y < bombPosition.y + bombSize.y &&
			currentPos.y + playerSize.y > bombPosition.y;

		if (currentlyInside)
			continue;

		bool willCollide =
			playerPos.x < bombPosition.x + bombSize.x &&
			playerPos.x + playerSize.x > bombPosition.x &&
			playerPos.y < bombPosition.y + bombSize.y &&
			playerPos.y + playerSize.y > bombPosition.y;

		if (willCollide)
			return true;
	}

	return false;
}

void Player::update(int deltaTime)
{
	sprite->update(deltaTime);
	blinkTimerMs += deltaTime;

	if (bFrozen)
	{
		sprite->setPosition(glm::vec2(float(tileMapDispl.x + posPlayer.x), float(tileMapDispl.y + posPlayer.y)));
		return;
	}

	if (dyingMs > 0)
	{
		dyingMs -= deltaTime;
		if (dyingMs <= 0)
		{
			dyingMs = 0;
			bDying = false;

			if (lives > 0)
			{
				posPlayer = spawnPos;             
				bJumping = false;
				invulnerableMs = INVULNERABLE_MS; 
				sprite->changeAnimation(STAND_LEFT);
			}
		}
		sprite->setPosition(glm::vec2(float(tileMapDispl.x + posPlayer.x), float(tileMapDispl.y + posPlayer.y)));
		return;
	}

	if (invulnerableMs > 0)
	{
		invulnerableMs -= deltaTime;
		if (invulnerableMs < 0) invulnerableMs = 0;
	}

	glm::ivec2 colSize(20, 32);
	float offsetX = 6.0f;

	// SALTO Y CAÍDA
	bool bOnGround = false;

	if (bJumping)
	{
		jumpAngle += JUMP_ANGLE_STEP;

		if (jumpAngle >= 180)
		{
			bJumping = false;
			glm::vec2 colPos = glm::vec2(posPlayer.x + offsetX, posPlayer.y);
			bOnGround = map->collisionMoveDown(colPos, colSize, &posPlayer.y);
			if (!bOnGround && bombs != NULL)
				bOnGround = bombsCollisionMoveDown(colPos, colSize, &posPlayer.y, *bombs);
			if (!bOnGround)
				posPlayer.y = startY;
		}
		else
		{
			int nextY = int(startY - JUMP_HEIGHT * sin(3.14159f * jumpAngle / 180.f));

			if (jumpAngle < 90) // Subiendo
			{
				glm::vec2 colPos = glm::vec2(posPlayer.x + offsetX, nextY);
				if (map->collisionMoveUp(colPos, colSize))
				{
					bJumping = false;
					int tileSize = map->getTileSize();
					posPlayer.y = (nextY / tileSize + 1) * tileSize;
				}
				else
				{
					posPlayer.y = nextY;
				}
			}
			else // Bajando
			{
				posPlayer.y = nextY;
				glm::vec2 colPos = glm::vec2(posPlayer.x + offsetX, posPlayer.y);
				bOnGround = map->collisionMoveDown(colPos, colSize, &posPlayer.y);
				if (!bOnGround && bombs != NULL && jumpAngle >= 120)
					bOnGround = bombsCollisionMoveDown(colPos, colSize, &posPlayer.y, *bombs);
				if (bOnGround)
					bJumping = false;
			}
		}
	}
	else
	{
		posPlayer.y += FALL_STEP;
		glm::vec2 colPos = glm::vec2(posPlayer.x + offsetX, posPlayer.y);
		bOnGround = map->collisionMoveDown(colPos, colSize, &posPlayer.y);
		if (!bOnGround && bombs != NULL)
			bOnGround = bombsCollisionMoveDown(colPos, colSize, &posPlayer.y, *bombs);

		if (bOnGround)
		{
			if (Game::instance().getKey(GLFW_KEY_UP))
			{
				bJumping = true;
				bOnGround = false;
				jumpAngle = 0;
				startY = posPlayer.y;
				SoundManager::instance().playSound("sounds/step_vertical.wav");
			}
		}
	}

	// MOVIMIENTO HORIZONTAL
	int moveStep = int(speed * BASE_MOVE_STEP);
	bool isWalking = false;

	if (Game::instance().getKey(GLFW_KEY_LEFT))
	{
		glm::vec2 newPos = glm::vec2(posPlayer);
		newPos.x -= moveStep;

		glm::vec2 colPos = glm::vec2(newPos.x + offsetX, newPos.y);
		bool hitWall = map->collisionMoveLeft(colPos, colSize);
		bool hitBomb = collisionWithBomb(newPos);

		if (!hitWall && !hitBomb)
		{
			posPlayer.x -= moveStep;
			if (bOnGround) isWalking = true;
		}
	}
	else if (Game::instance().getKey(GLFW_KEY_RIGHT))
	{
		glm::vec2 newPos = glm::vec2(posPlayer);
		newPos.x += moveStep;

		glm::vec2 colPos = glm::vec2(newPos.x + offsetX, newPos.y);
		bool hitWall = map->collisionMoveRight(colPos, colSize);
		bool hitBomb = collisionWithBomb(newPos);

		if (!hitWall && !hitBomb)
		{
			posPlayer.x += moveStep;
			if (bOnGround) isWalking = true;
		}
	}

	if (isWalking)
	{
		stepTimer += deltaTime;
		if (stepTimer >= 300)
		{
			SoundManager::instance().playSound("sounds/step_horizontal.wav");
			stepTimer = 0;
		}
	}
	else
	{
		stepTimer = 0;
	}

	// ANIMACIONES Y CONTROLES
	if (!bOnGround && !bJumping)
	{
		if (Game::instance().getKey(GLFW_KEY_LEFT))
			sprite->changeAnimation(JUMP_LEFT);
		else if (Game::instance().getKey(GLFW_KEY_RIGHT))
			sprite->changeAnimation(JUMP_RIGHT);
		else if (sprite->animation() == MOVE_LEFT || sprite->animation() == STAND_LEFT)
			sprite->changeAnimation(JUMP_LEFT);
		else if (sprite->animation() == MOVE_RIGHT || sprite->animation() == STAND_RIGHT)
			sprite->changeAnimation(JUMP_RIGHT);
	}
	else if (bJumping)
	{
		if (Game::instance().getKey(GLFW_KEY_LEFT))
			sprite->changeAnimation(JUMP_LEFT);
		else if (Game::instance().getKey(GLFW_KEY_RIGHT))
			sprite->changeAnimation(JUMP_RIGHT);
		else if (sprite->animation() == MOVE_LEFT || sprite->animation() == STAND_LEFT)
			sprite->changeAnimation(JUMP_LEFT);
		else if (sprite->animation() == MOVE_RIGHT || sprite->animation() == STAND_RIGHT)
			sprite->changeAnimation(JUMP_RIGHT);
	}
	else
	{
		if (Game::instance().getKey(GLFW_KEY_LEFT))
		{
			if (sprite->animation() != MOVE_LEFT)
				sprite->changeAnimation(MOVE_LEFT);
		}
		else if (Game::instance().getKey(GLFW_KEY_RIGHT))
		{
			if (sprite->animation() != MOVE_RIGHT)
				sprite->changeAnimation(MOVE_RIGHT);
		}
		else
		{
			if (sprite->animation() == MOVE_LEFT || sprite->animation() == JUMP_LEFT)
				sprite->changeAnimation(STAND_LEFT);
			else if (sprite->animation() == MOVE_RIGHT || sprite->animation() == JUMP_RIGHT)
				sprite->changeAnimation(STAND_RIGHT);
		}
	}

	bool space = Game::instance().getKey(GLFW_KEY_SPACE);
	if (space && !prevSpace)
		bombRequest = true;
	prevSpace = space;

	sprite->setPosition(glm::vec2(float(tileMapDispl.x + posPlayer.x), float(tileMapDispl.y + posPlayer.y)));
}

bool Player::consumeBombRequest()
{
	if (bombRequest)
	{
		bombRequest = false;
		return true;
	}
	return false;
}

void Player::hit()
{
	if (lives <= 0 || godMode || invulnerableMs > 0 || dyingMs > 0)
		return;

	if (bHasHeart)
	{
		bHasHeart = false;
		invulnerableMs = INVULNERABLE_MS;
		return;
	}

	lives--;
	dyingMs = DEATH_ANIM_MS;
	bDying = true;

	SoundManager::instance().stopMusic();
	SoundManager::instance().playSound("sounds/death.mp3");

	if (lives > 0)
	{
		sprite->changeAnimation(HIT_BALLS);
	}
	else
	{
		sprite->changeAnimation(DEATH_FINAL);
	}
}

void Player::render()
{
	if (dyingMs > 0)
	{
		if (sprite != NULL)
			sprite->render();
		return;
	}
	if (godMode)
	{
		if ((blinkTimerMs / 60) % 2 == 0)
		{
			return;
		}
	}
	if (invulnerableMs > 0)
	{
		if ((blinkTimerMs / 60) % 2 == 0)
		{
			return;
		}
	}

	if (sprite != NULL)
		sprite->render();
}

void Player::setTileMap(TileMap* tileMap)
{
	map = tileMap;
}

void Player::setPosition(const glm::vec2& pos)
{
	posPlayer = pos;
	spawnPos = pos;
	if (sprite != NULL)
	{
		sprite->setPosition(glm::vec2(float(tileMapDispl.x + posPlayer.x), float(tileMapDispl.y + posPlayer.y)));
		sprite->changeAnimation(STAND_LEFT);
	}
}

void Player::applyPowerUp(int type)
{
	switch (type)
	{
	case POWERUP_BOMB_UP: // 0
		if (maxBombs < 8) maxBombs++;
		break;

	case POWERUP_FIRE_UP: // 1
		if (blastRadius < 8) blastRadius++;
		break;

	case POWERUP_SPEED_UP: // 2
		speed = std::min(speed + 0.5f, 4.5f);
		break;

	case POWERUP_HEART: // 4
		bHasHeart = true;
		break;

	case POWERUP_CLOGS: // 6
		speed = std::max(speed - 0.5f, 1.0f);
		break;

	case POWERUP_REMOTE_CONTROL: // 9
		bRemoteControl = true;
		break;

	default:
		break;
	}
}

void Player::setFrozen(bool frozen, int animId)
{
	bFrozen = frozen;
	if (frozen && animId != -1)
	{
		sprite->changeAnimation(WIN_STAND);
	}
}