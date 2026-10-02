#include "Bomb.h"


#define BOMB_FUSE_MS 2500  
#define BOMB_EXPLOSION_MS 450 


Bomb::Bomb()
{
	bombSprite = NULL;
	explosionSprite = NULL;
	state = BOMB_TICKING;
	alreadyHurt = false;
	blastRadius = 1;
	size = 32;
}

Bomb::~Bomb()
{
	if (bombSprite != NULL)
		delete bombSprite;
	if (explosionSprite != NULL)
		delete explosionSprite;
}

void Bomb::init(const glm::ivec2& tileMapPos, const glm::ivec2& localTilePos, int tileSize, ShaderProgram& shaderProgram)
{
	tileMapDispl = tileMapPos;
	localPos = localTilePos;
	size = 32;

	timerMs = BOMB_FUSE_MS;
	explosionMs = BOMB_EXPLOSION_MS;
	state = BOMB_TICKING;
	blastRadius = 1;
	alreadyHurt = false;

	// 1. CARGA DE LA BOMBA (16x16 px)
	bombTexture.loadFromFile("images/bomb1.png", TEXTURE_PIXEL_FORMAT_RGBA);
	bombTexture.setMagFilter(GL_NEAREST);
	bombTexture.setMinFilter(GL_NEAREST);

	bombSprite = Sprite::createSprite(glm::ivec2(size, size), glm::vec2(1.0f / 3.0f, 1.0f), &bombTexture, &shaderProgram);
	bombSprite->setNumberAnimations(1);
	bombSprite->setAnimationSpeed(TICKING, 6);
	bombSprite->addKeyframe(TICKING, glm::vec2(0.0f / 3.0f, 0.0f));
	bombSprite->addKeyframe(TICKING, glm::vec2(1.0f / 3.0f, 0.0f));
	bombSprite->addKeyframe(TICKING, glm::vec2(2.0f / 3.0f, 0.0f));
	bombSprite->changeAnimation(TICKING);
	bombSprite->setPosition(glm::vec2(float(tileMapDispl.x + localPos.x), float(tileMapDispl.y + localPos.y)));

	// 2. CARGA DE LA EXPLOSIÓN EN CRUZ (16x16 px por pieza)
	explosionTexture.loadFromFile("images/Explosion.png", TEXTURE_PIXEL_FORMAT_RGBA);
	explosionTexture.setMagFilter(GL_NEAREST);
	explosionTexture.setMinFilter(GL_NEAREST);

	explosionSprite = Sprite::createSprite(glm::ivec2(size, size), glm::vec2(1.0f/6.0f,0.25f), &explosionTexture, &shaderProgram);
	explosionSprite->setNumberAnimations(14);

	explosionSprite->setNumberAnimations(21);

	// CENTRO (Small, Mid, Big)
	explosionSprite->addKeyframe(EXP_CENTER + 0, glm::vec2(0.0f, 0.50f));
	explosionSprite->addKeyframe(EXP_CENTER + 1, glm::vec2(1.0f/6.0f, 0.50f));
	explosionSprite->addKeyframe(EXP_CENTER + 2, glm::vec2(2.0f/6.0f, 0.50f));

	// HORIZONTAL (Small, Mid, Big)
	explosionSprite->addKeyframe(EXP_HORIZ + 0, glm::vec2(0.6f, 0.0f));
	explosionSprite->addKeyframe(EXP_HORIZ + 1, glm::vec2(1.0f / 6.0f, 0.0f));
	explosionSprite->addKeyframe(EXP_HORIZ + 2, glm::vec2(2.0f / 6.0f, 0.0f));

	// VERTICAL (Small, Mid, Big)
	explosionSprite->addKeyframe(EXP_VERT + 0, glm::vec2(3.0f / 6.0f, 0.25f));
	explosionSprite->addKeyframe(EXP_VERT + 1, glm::vec2(4.0f / 6.0f, 0.25f));
	explosionSprite->addKeyframe(EXP_VERT + 2, glm::vec2(5.0f / 6.0f, 0.25f));

	// PUNTA IZQUIERDA (Small, Mid, Big)
	explosionSprite->addKeyframe(EXP_LEFT + 0, glm::vec2(0.0f, 0.25f));
	explosionSprite->addKeyframe(EXP_LEFT + 1, glm::vec2(1.0f/6.0f, 0.25f));
	explosionSprite->addKeyframe(EXP_LEFT + 2, glm::vec2(2.0f/6.0f, 0.25f));

	// PUNTA DERECHA (Small, Mid, Big)
	explosionSprite->addKeyframe(EXP_RIGHT + 0, glm::vec2(3.0f / 6.0f, 0.50f));
	explosionSprite->addKeyframe(EXP_RIGHT + 1, glm::vec2(4.0f / 6.0f, 0.50f));
	explosionSprite->addKeyframe(EXP_RIGHT + 2, glm::vec2(5.0f / 6.0f, 0.50f));

	// PUNTA ARRIBA (Small, Mid, Big)
	explosionSprite->addKeyframe(EXP_TOP + 0, glm::vec2(3.0f / 6.0f, 0.0f));
	explosionSprite->addKeyframe(EXP_TOP + 1, glm::vec2(4.0f / 6.0f, 0.0f));
	explosionSprite->addKeyframe(EXP_TOP + 2, glm::vec2(5.0f / 6.0f, 0.0f));

	// PUNTA ABAJO (Small, Mid, Big)
	explosionSprite->addKeyframe(EXP_BOTTOM + 0, glm::vec2(0.0f / 6.0f, 0.75f));
	explosionSprite->addKeyframe(EXP_BOTTOM + 1, glm::vec2(1.0f / 6.0f, 0.75f));
	explosionSprite->addKeyframe(EXP_BOTTOM + 2, glm::vec2(2.0f / 6.0f, 0.75f));
}

void Bomb::explode()
{
	if (state == BOMB_TICKING)
	{
		state = BOMB_EXPLODING;
		timerMs = 0;
	}
}

void Bomb::update(int deltaTime)
{
	if (state == BOMB_TICKING)
	{
		bombSprite->update(deltaTime);
		timerMs -= deltaTime;
		if (timerMs <= 0)
		{
			explode();
		}
	}
	else if (state == BOMB_EXPLODING)
	{
		explosionMs -= deltaTime;
		if (explosionMs <= 0)
		{
			// Al terminar el tiempo de la explosión, pasa a DONE y desaparece del nivel
			state = BOMB_DONE;
		}
	}
}

void Bomb::renderSegment(const glm::vec2& pos, int basePartType, int phase)
{
	if (explosionSprite == NULL)
		return;

	// Sumamos el desfase de la fase (0: Small, 1: Mid, 2: Big)
	int animIndex = basePartType + phase;

	explosionSprite->changeAnimation(animIndex);
	explosionSprite->setPosition(pos);
	explosionSprite->render();
}

void Bomb::render()
{
	if (state == BOMB_TICKING)
	{
		if (bombSprite != NULL)
			bombSprite->render();
	}
	else if (state == BOMB_EXPLODING)
	{
		// Determinar la fase según el tiempo restante (450ms total):
		// 300ms a 450ms -> Fase 0 (Pequeña)
		// 150ms a 300ms -> Fase 2 (Grande)
		// 0ms a 150ms   -> Fase 1 (Mediana)
		int phase = 0;
		if (explosionMs > 300)
			phase = 0;
		else if (explosionMs > 150)
			phase = 2;
		else
			phase = 1;

		glm::vec2 centerPos = glm::vec2(float(tileMapDispl.x + localPos.x), float(tileMapDispl.y + localPos.y));

		// 1. Centro
		renderSegment(centerPos, EXP_CENTER, phase);

		// 2. Brazos y puntas en cruz
		for (int r = 1; r <= blastRadius; ++r)
		{
			bool isEnd = (r == blastRadius);

			// Izquierda
			renderSegment(centerPos + glm::vec2(-r * size, 0), isEnd ? EXP_LEFT : EXP_HORIZ, phase);
			// Derecha
			renderSegment(centerPos + glm::vec2(r * size, 0), isEnd ? EXP_RIGHT : EXP_HORIZ, phase);
			// Arriba
			renderSegment(centerPos + glm::vec2(0, -r * size), isEnd ? EXP_TOP : EXP_VERT, phase);
			// Abajo
			renderSegment(centerPos + glm::vec2(0, r * size), isEnd ? EXP_BOTTOM : EXP_VERT, phase);
		}
	}
}