#ifndef _BOSS_INCLUDE
#define _BOSS_INCLUDE

#include "Sprite.h"
#include "TileMap.h"
#include "Bomb.h"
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

class Boss
{
public:
    Boss();
    ~Boss();

    void init(const glm::ivec2& tileMapPos, const glm::vec2& startPos, ShaderProgram& shaderProgram);
    void update(int deltaTime, const glm::vec2& playerPos, const std::vector<Bomb*>& bombs);
    void render();

    bool isAlive() const { return lives > 0; }
    glm::vec2 getPosition() const { return posBoss; }
    glm::vec2 getSize() const { return glm::vec2(32.f, 32.f); }

    void hitByBomb();

private:
    void pickRandomDiagonalTarget();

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
};

#endif