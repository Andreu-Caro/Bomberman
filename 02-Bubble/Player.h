#ifndef _PLAYER_INCLUDE
#define _PLAYER_INCLUDE

#include <glm/glm.hpp>
#include <vector>
#include "Bomb.h"
#include "Sprite.h"
#include "TileMap.h"
#include "PowerUp.h"

class Player
{
public:
	Player();
	~Player();

	void init(const glm::ivec2& tileMapPos, ShaderProgram& shaderProgram);
	void update(int deltaTime);
	void render();

	void setTileMap(TileMap* tileMap);
	void setPosition(const glm::vec2& pos);
	void setBombs(std::vector<Bomb*>* bombs);
	glm::vec2 getPosition() const { return posPlayer; }

	// Consumir solicitud de bomba
	bool consumeBombRequest();

	void setGodMode(bool god) { godMode = god; }
	void toggleGodMode() { godMode = !godMode; }
	bool isGodMode() const { return godMode; }

	// --- ESTADO Y VIDAS ---
	void hit(); // Golpe por enemigo o explosión
	bool isDying() const { return dyingMs > 0; }
	int getInvulnerableMs() const { return invulnerableMs; }
	int getDyingMs() const { return dyingMs; }
	bool isAlive() const { return lives > 0; }
	void setLives(int l) { lives = l; }
	int getLives() const { return lives; }
	void resetLives() { lives = 2; invulnerableMs = 0; dyingMs = 0; }

	void applyPowerUp(int type);

	// --- GETTERS PARA EL HUD ---
	int getBlastRadius() const { return blastRadius; }
	int getMaxBombs() const { return maxBombs; }
	int getHeartCount() const { return bHasHeart ? 1 : 0; }
	bool hasHeart() const { return bHasHeart; }
	bool hasRemoteControl() const { return bRemoteControl; }
	bool hasPenetrate() const { return bPenetrate; }
	bool isInvincible() const { return bInvincible || godMode; }

	// --- COLISIONES ---
	glm::vec2 getCollisionPos() const { return glm::vec2(posPlayer.x + 6.0f, posPlayer.y); }
	glm::vec2 getCollisionSize() const { return glm::vec2(20.0f, 32.0f); }

private:
	bool collisionWithBomb(const glm::vec2& position);

	glm::ivec2 tileMapDispl, posPlayer;
	bool bJumping;
	int jumpAngle, startY;

	Texture spritesheet;
	Sprite* sprite;
	TileMap* map;
	std::vector<Bomb*>* bombs;

	bool godMode;
	bool bDying;
	int lives = 2;
	int invulnerableMs; // ms de invulnerabilidad tras el último golpe
	int dyingMs;        // ms de parpadeo/muerte
	int stepTimer;

	bool prevSpace, prevG;
	bool bombRequest;

	// Variables para los Power-Ups
	int maxBombs = 1;
	int blastRadius = 1;
	float speed = 2.0f;
	bool bInvincible = false;
	int invincibilityMs = 0;
	bool bHasHeart = false;
	bool bRemoteControl = false;
	bool bPenetrate = false;
	int itemCount = 2;
};

#endif // _PLAYER_INCLUDE