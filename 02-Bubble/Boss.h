#ifndef _BOSS_INCLUDE
#define _BOSS_INCLUDE

#include "Sprite.h"
#include "TileMap.h"
#include "Bomb.h"
#include "Projectile.h"
#include <vector>

enum BossState
{
    BOSS_IDLE,
    BOSS_MOVING_DIAGONAL,
    BOSS_SHOOTING,
    BOSS_RETURNING,
    BOSS_HURT,
    BOSS_DEAD
};

enum BossSpawnRequest
{
    SPAWN_NONE = 0,
    SPAWN_ENEMY_AIR = 1,    // al quedarle 3 vidas
    SPAWN_ENEMY = 2,        // al quedarle 2 vidas
    SPAWN_ENEMY_CHASER = 3  // al quedarle 1 vida
};

class Boss
{
public:
    Boss();
    ~Boss();

    void init(const glm::ivec2& tileMapPos, const glm::vec2& startPos, ShaderProgram& shaderProgram);
    void update(int deltaTime, const glm::vec2& playerPos, const std::vector<Bomb*>& bombs);
    void render();

	void setTileMap(TileMap* tileMap) { map = tileMap; }

    bool isAlive() const { return lives > 0; }
	int getLives() const { return lives; }
    glm::vec2 getPosition() const { return posBoss; }
    glm::vec2 getSize() const { return glm::vec2(32.f, 32.f); }

    void hitByBomb();
    void kill();

    bool checkProjectileHit(const glm::vec2& playerPos, const glm::vec2& playerSize);

    int consumeSpawnRequest();

private:
    void pickRandomDiagonalTarget();
    void fireDiagonalShots();

    Sprite* sprite;
    Texture spritesheet;
    Texture hudNumbersTexture;
    Sprite* numberSprite;

    glm::ivec2 tileMapDispl;
    glm::vec2 posBoss;
    glm::vec2 originPos;
    glm::vec2 targetPos;

    BossState state;
    int stateTimerMs;
    int lives;
    bool bHurtCooldown;
    int hurtCooldownMs;
    int queuedSpawnType;

    TileMap* map;
    ShaderProgram* shaderProgramPtr;
    std::vector<Projectile*> projectiles;
    int pendingSpawn;
};

#endif