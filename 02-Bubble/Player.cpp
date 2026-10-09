#include <cmath>
#include <iostream>
#include <GL/glew.h>
#include "Player.h"
#include "Game.h"


#define JUMP_HEIGHT 64 
#define JUMP_ANGLE_STEP 12
#define FALL_STEP 4
#define MOVE_STEP 4
#define INVULNERABLE_MS 1200
#define DEATH_ANIM_MS 2000


enum PlayerAnims
{
	STAND_LEFT, STAND_RIGHT, MOVE_LEFT, MOVE_RIGHT, JUMP_LEFT, JUMP_RIGHT, HIT_BALLS, DEATH_FINAL
};


Player::Player()
{
	sprite = NULL;
	map = NULL;
	bombs = NULL;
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
	invulnerableMs = 0;
	dyingMs = 0;
	prevSpace = false;
	prevG = false;
	bombRequest = false;

	spritesheet.loadFromFile("images/Bomberman.png", TEXTURE_PIXEL_FORMAT_RGBA);
	//Temporal
	spritesheet.setMagFilter(GL_NEAREST);
	spritesheet.setMinFilter(GL_NEAREST);
	
	//Tamanny del sprite 4 columnas (0.25) y 7 filas (1.0 / 7.0)
	sprite = Sprite::createSprite(glm::ivec2(32, 32), glm::vec2(0.25f, 1.0f / 7.0f), &spritesheet, &shaderProgram);
	sprite->setNumberAnimations(8); //Decimos que tenemos 8 animaciones

	float unitX = 0.25f; //Ancho de cada frame (1 / 4 columnas)
	float unitY = 1.0f / 7.0f; //Alto de cada frame (1 / 7 filas)

	// STAND_LEFT (Columna 0, Fila 0) 
	sprite->setAnimationSpeed(STAND_LEFT, 8);
	sprite->addKeyframe(STAND_LEFT, glm::vec2(0.0f * unitX, 0.0f * unitY));

	// STAND_RIGHT (Columna 1, Fila 0)
	sprite->setAnimationSpeed(STAND_RIGHT, 8);
	sprite->addKeyframe(STAND_RIGHT, glm::vec2(1.0f * unitX, 0.0f * unitY));

	// --- MOVE_LEFT (Columna 0, Filas 0, 1, 2) ---
	sprite->setAnimationSpeed(MOVE_LEFT, 8);
	sprite->addKeyframe(MOVE_LEFT, glm::vec2(0.0f * unitX, 0.0f * unitY));
	sprite->addKeyframe(MOVE_LEFT, glm::vec2(0.0f * unitX, 1.0f * unitY));
	sprite->addKeyframe(MOVE_LEFT, glm::vec2(0.0f * unitX, 2.0f * unitY));

	// --- MOVE_RIGHT (Columna 1, Filas 0, 1, 2) ---
	sprite->setAnimationSpeed(MOVE_RIGHT, 8);
	sprite->addKeyframe(MOVE_RIGHT, glm::vec2(1.0f * unitX, 0.0f * unitY));
	sprite->addKeyframe(MOVE_RIGHT, glm::vec2(1.0f * unitX, 1.0f * unitY));
	sprite->addKeyframe(MOVE_RIGHT, glm::vec2(1.0f * unitX, 2.0f * unitY));

	// --- JUMP_LEFT (Columna 0, Fila 4 / Fila 3) ---
	sprite->setAnimationSpeed(JUMP_LEFT, 8);
	sprite->addKeyframe(JUMP_LEFT, glm::vec2(0.0f * unitX, 3.0f * unitY));

	// --- JUMP_RIGHT (Columna 1, Fila 4 / Fila 3) ---
	sprite->setAnimationSpeed(JUMP_RIGHT, 8);
	sprite->addKeyframe(JUMP_RIGHT, glm::vec2(1.0f * unitX, 3.0f * unitY));

	sprite->setAnimationSpeed(HIT_BALLS, 6);
	sprite->addKeyframe(HIT_BALLS, glm::vec2(3.0f * unitX, 0.0f * unitY));
	sprite->addKeyframe(HIT_BALLS, glm::vec2(3.0f * unitX, 1.0f * unitY));
	sprite->addKeyframe(HIT_BALLS, glm::vec2(3.0f * unitX, 2.0f * unitY));

	sprite->setAnimationSpeed(DEATH_FINAL, 4);
	sprite->addKeyframe(DEATH_FINAL, glm::vec2(3.0f * unitX, 3.0f * unitY));
	sprite->addKeyframe(DEATH_FINAL, glm::vec2(3.0f * unitX, 4.0f * unitY));

	sprite->changeAnimation(STAND_LEFT);	//Antes 0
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

	glm::vec2 playerSize(32.f, 32.f);

	for (Bomb* bomb : *bombs)
	{
		if (bomb == NULL || !bomb->isBlocking())
			continue;

		glm::vec2 bombPosition = glm::vec2(
			bomb->getPosition().x,
			bomb->getPosition().y
		);

		glm::vec2 bombSize(32.f, 32.f);

		bool currentlyInside =
			posPlayer.x < bombPosition.x + bombSize.x &&
			posPlayer.x + playerSize.x > bombPosition.x &&
			posPlayer.y < bombPosition.y + bombSize.y &&
			posPlayer.y + playerSize.y > bombPosition.y;

		if (currentlyInside)
			continue;

		bool willCollide =
			position.x < bombPosition.x + bombSize.x &&
			position.x + playerSize.x > bombPosition.x &&
			position.y < bombPosition.y + bombSize.y &&
			position.y + playerSize.y > bombPosition.y;

		if (willCollide)
			return true;
	}

	return false;
}

void Player::update(int deltaTime)
{
	sprite->update(deltaTime);

	if (dyingMs > 0)
	{
		dyingMs -= deltaTime;
		if (dyingMs <= 0)
			bDying = false;
		sprite->update(deltaTime);
		return;
	}

	if (invulnerableMs > 0)
		invulnerableMs -= deltaTime;

	// Salto y Caída
	bool bOnGround = false;

	if (bJumping)
	{
		jumpAngle += JUMP_ANGLE_STEP;
		if (jumpAngle == 180)
		{
			bJumping = false;
			posPlayer.y = startY;
			bOnGround = map->collisionMoveDown(posPlayer, glm::ivec2(32, 32), &posPlayer.y);
		}
		else
		{
			posPlayer.y = int(startY - JUMP_HEIGHT * sin(3.14159f * jumpAngle / 180.f));
			if (jumpAngle > 90)
				bJumping = !map->collisionMoveDown(posPlayer, glm::ivec2(32, 32), &posPlayer.y);
		}
	}
	else
	{
		posPlayer.y += FALL_STEP;
		bOnGround = map->collisionMoveDown(posPlayer, glm::ivec2(32, 32), &posPlayer.y);

		if (bOnGround)
		{
			if (Game::instance().getKey(GLFW_KEY_UP))
			{
				bJumping = true;
				bOnGround = false;
				jumpAngle = 0;
				startY = posPlayer.y;
			}
		}
	}

	// MOVIMIENTO HORIZONTAL
	if (Game::instance().getKey(GLFW_KEY_LEFT))
	{
		glm::vec2 newPos = glm::vec2(posPlayer);
		newPos.x -= MOVE_STEP;

		bool hitWall = map->collisionMoveLeft(glm::ivec2(newPos),glm::ivec2(32, 32));

		bool hitBomb = collisionWithBomb(newPos);

		if (!hitWall && !hitBomb)
		{
			posPlayer.x -= MOVE_STEP;
		}
	}
	else if (Game::instance().getKey(GLFW_KEY_RIGHT))
	{
		glm::vec2 newPos = glm::vec2(posPlayer);
		newPos.x += MOVE_STEP;

		bool hitWall = map->collisionMoveRight(glm::ivec2(newPos),glm::ivec2(32, 32));

		bool hitBomb = collisionWithBomb(newPos);

		if (!hitWall && !hitBomb)
		{
			posPlayer.x += MOVE_STEP;
		}
	}

	// --- 3. MÁQUINA DE ESTADOS PARA LAS ANIMACIONES ---
	if (!bOnGround && !bJumping)
	{
		// Caída libre en el aire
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
	else // En el SUELO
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

	// --- Bomba (flanco: una bomba por pulsacion, no una por frame) ---
	bool space = Game::instance().getKey(GLFW_KEY_SPACE);
	if (space && !prevSpace)
		bombRequest = true; // consumido por consumeBombRequest()
	prevSpace = space;

	// --- God mode (flanco) ---
	bool g = Game::instance().getKey(GLFW_KEY_G);
	if (g && !prevG)
		toggleGodMode();
	prevG = g;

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
	if (godMode || invulnerableMs > 0 || dyingMs > 0)
		return;
	lives--;
	dyingMs = DEATH_ANIM_MS;
	bDying = true;
	if (lives > 0)
		sprite->changeAnimation(HIT_BALLS);
	else
		sprite->changeAnimation(DEATH_FINAL);
	invulnerableMs = INVULNERABLE_MS;
}

void Player::render()
{
	sprite->render();
}

void Player::setTileMap(TileMap* tileMap)
{
	map = tileMap;
}

void Player::setPosition(const glm::vec2& pos)
{
	posPlayer = pos;
	sprite->setPosition(glm::vec2(float(tileMapDispl.x + posPlayer.x), float(tileMapDispl.y + posPlayer.y)));
	sprite->changeAnimation(STAND_LEFT);
}