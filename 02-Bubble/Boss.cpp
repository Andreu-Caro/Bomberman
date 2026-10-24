#include "Boss.h"
#include <cmath>
#include <cstdlib>

#define BOSS_SPEED 50.0f
#define SHOOT_PAUSE_MS 1200
#define HURT_ANIM_MS 1000
#define HURT_COOLDOWN_MS 1500

Boss::Boss()
{
    sprite = NULL;
    numberSprite = NULL;
    lives = 5;
    state = BOSS_IDLE;
    stateTimerMs = 0;
    bHurtCooldown = false;
    hurtCooldownMs = 0;
}

Boss::~Boss()
{
    if (sprite != NULL) delete sprite;
    if (numberSprite != NULL) delete numberSprite;
}

void Boss::init(const glm::ivec2& tileMapPos, const glm::vec2& startPos, ShaderProgram& shaderProgram)
{
    tileMapDispl = tileMapPos;
    posBoss = startPos;
    originPos = startPos;
    lives = 5;
    state = BOSS_IDLE;
    stateTimerMs = 0;

    spritesheet.loadFromFile("images/boss.png", TEXTURE_PIXEL_FORMAT_RGBA);
    spritesheet.setMagFilter(GL_NEAREST);
    spritesheet.setMinFilter(GL_NEAREST);

    float unitX = 1.0f / 4.0f;
    sprite = Sprite::createSprite(glm::ivec2(64, 64), glm::vec2(unitX, 1.0f), &spritesheet, &shaderProgram);
    sprite->setNumberAnimations(4);

    for (int i = 0; i < 4; ++i) {
        sprite->setAnimationSpeed(i, 1);
        sprite->addKeyframe(i, glm::vec2(float(i) * unitX, 0.0f));
    }
    sprite->changeAnimation(0);

    hudNumbersTexture.loadFromFile("images/hud_sprites.png", TEXTURE_PIXEL_FORMAT_RGBA);
    hudNumbersTexture.setMagFilter(GL_NEAREST);
    hudNumbersTexture.setMinFilter(GL_NEAREST);

    numberSprite = Sprite::createSprite(glm::ivec2(8, 8), glm::vec2(1.0f / 7.0f, 1.0f / 3.0f), &hudNumbersTexture, &shaderProgram);
    numberSprite->setNumberAnimations(10);
    for (int d = 0; d < 10; ++d) {
        numberSprite->setAnimationSpeed(d, 1);
        numberSprite->addKeyframe(d, glm::vec2(float(d) * (1.0f / 7.0f), 1.0f / 3.0f));
    }
    numberSprite->changeAnimation(lives);

    sprite->setPosition(glm::vec2(float(tileMapDispl.x + posBoss.x), float(tileMapDispl.y + posBoss.y)));
}

void Boss::pickRandomDiagonalTarget()
{
    float offsetX = (rand() % 2 == 0) ? -48.0f : 48.0f;
    float offsetY = (rand() % 2 == 0) ? -48.0f : 48.0f;
    targetPos = originPos + glm::vec2(offsetX, offsetY);
}

void Boss::hitByBomb()
{
    if (bHurtCooldown || lives <= 0 || state == BOSS_HURT)
        return;

    lives--;
    bHurtCooldown = true;
    hurtCooldownMs = HURT_COOLDOWN_MS;
    state = BOSS_HURT;
    stateTimerMs = 0;

    sprite->changeAnimation(3);
    if (lives >= 0 && lives <= 9) {
        numberSprite->changeAnimation(lives);
    }
}

void Boss::update(int deltaTime, const glm::vec2& playerPos, const std::vector<Bomb*>& bombs)
{
    if (lives <= 0) return;

    sprite->update(deltaTime);

    if (bHurtCooldown) {
        hurtCooldownMs -= deltaTime;
        if (hurtCooldownMs <= 0) bHurtCooldown = false;
    }

    for (const Bomb* b : bombs) {
        if (b != NULL && b->getState() == BOMB_EXPLODING) {
            glm::vec2 bPos = b->getPosition();
            if (abs(posBoss.x - bPos.x) < 54.0f && abs(posBoss.y - bPos.y) < 54.0f) {
                hitByBomb();
            }
        }
    }

    stateTimerMs += deltaTime;

    switch (state)
    {
    case BOSS_IDLE:
        if (stateTimerMs >= 1200) {
            pickRandomDiagonalTarget();
            state = BOSS_MOVING_DIAGONAL;
            stateTimerMs = 0;
            sprite->changeAnimation(0);
        }
        break;

    case BOSS_MOVING_DIAGONAL:
    {
        float dt = float(deltaTime) / 1000.0f;
        glm::vec2 dir = targetPos - posBoss;
        if (glm::length(dir) < 2.0f) {
            posBoss = targetPos;
            state = BOSS_SHOOTING;
            stateTimerMs = 0;
        }
        else {
            posBoss += glm::normalize(dir) * BOSS_SPEED * dt;
        }
        break;
    }

    case BOSS_SHOOTING:
        if (stateTimerMs >= SHOOT_PAUSE_MS) {
            state = BOSS_RETURNING;
            stateTimerMs = 0;
        }
        break;

    case BOSS_RETURNING:
    {
        float dt = float(deltaTime) / 1000.0f;
        glm::vec2 dir = originPos - posBoss;
        if (glm::length(dir) < 2.0f) {
            posBoss = originPos;
            state = BOSS_IDLE;
            stateTimerMs = 0;
        }
        else {
            posBoss += glm::normalize(dir) * BOSS_SPEED * dt;
        }
        break;
    }

    case BOSS_HURT:
        if (stateTimerMs >= HURT_ANIM_MS) {
            state = BOSS_RETURNING;
            stateTimerMs = 0;
            sprite->changeAnimation(0);
        }
        break;

    default:
        break;
    }

    sprite->setPosition(glm::vec2(float(tileMapDispl.x + posBoss.x), float(tileMapDispl.y + posBoss.y)));
    numberSprite->setPosition(glm::vec2(float(tileMapDispl.x + posBoss.x + 28), float(tileMapDispl.y + posBoss.y - 9)));
}

void Boss::render()
{
    if (lives <= 0) return;
    sprite->render();

    if (state == BOSS_HURT) {
        numberSprite->render();
    }
}