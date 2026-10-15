#include <iostream>
#include <algorithm>
#include <glm/gtc/matrix_transform.hpp>
#include "HUD.h"

HUD::HUD()
{
	tileSprite = NULL;
	bgSprite = NULL;
	program = NULL;
}

HUD::~HUD()
{
	if (tileSprite != NULL) delete tileSprite;
	if (bgSprite != NULL) delete bgSprite;
}

void HUD::init(ShaderProgram& shaderProgram)
{
	program = &shaderProgram;

	// 1. Hoja de sprites (112x48 px -> Rejilla 7 col x 3 filas)
	hudTexture.loadFromFile("images/hud_sprites.png", TEXTURE_PIXEL_FORMAT_RGBA);
	hudTexture.setMagFilter(GL_NEAREST);
	hudTexture.setMinFilter(GL_NEAREST);

	float unitX = 1.0f / 7.0f;
	float unitY = 1.0f / 3.0f;

	tileSprite = Sprite::createSprite(glm::ivec2(16, 16), glm::vec2(unitX, unitY), &hudTexture, program);
	tileSprite->setNumberAnimations(21);

	for (int row = 0; row < 3; ++row)
	{
		for (int col = 0; col < 7; ++col)
		{
			int animId = row * 7 + col;
			tileSprite->setAnimationSpeed(animId, 1);
			tileSprite->addKeyframe(animId, glm::vec2(col * unitX, row * unitY));
		}
	}

	// 2. Fondo rosa (barra_hud.png)
	bgTexture.loadFromFile("images/barra_hud.png", TEXTURE_PIXEL_FORMAT_RGBA);
	bgTexture.setMagFilter(GL_NEAREST);
	bgTexture.setMinFilter(GL_NEAREST);

	bgSprite = Sprite::createSprite(glm::ivec2(320, 16), glm::vec2(1.0f, 1.0f), &bgTexture, program);
	bgSprite->setNumberAnimations(1);
	bgSprite->setAnimationSpeed(0, 1);
	bgSprite->addKeyframe(0, glm::vec2(0.0f, 0.0f));
}

void HUD::renderTile(int col, int row, const glm::vec2& pos)
{
	if (col < 0 || col >= 7 || row < 0 || row >= 3) return;
	int animId = row * 7 + col;
	tileSprite->setPosition(pos);
	tileSprite->changeAnimation(animId);
	tileSprite->render();
}

void HUD::renderDigit(int digit, const glm::vec2& pos)
{
	if (digit < 0 || digit > 9) return;

	int col = (digit <= 6) ? digit : (digit - 7);
	int row = (digit <= 6) ? 1 : 2;

	renderTile(col, row, pos);
}

void HUD::render(int timeRemainingMs, int lives, bool hasHeart, int remainingEnemies, int maxBombs, int blastRadius, float viewWidth, float viewHeight)
{
	// Proyección ortográfica estática
	glm::mat4 guiProjection = glm::ortho(0.0f, viewWidth, viewHeight, 0.0f);
	program->use();
	program->setUniformMatrix4f("projection", guiProjection);

	glm::mat4 modelview(1.0f);
	program->setUniformMatrix4f("modelview", modelview);
	program->setUniform4f("color", 1.0f, 1.0f, 1.0f, 1.0f);

	float hudHeight = 16.0f;
	float hudY = viewHeight - hudHeight;

	// DIBUJAR LA BARRA ROSA
	bgSprite->setPosition(glm::vec2(0.0f, hudY));
	bgSprite->changeAnimation(0);
	bgSprite->render();

	// PARÁMETROS DE ESPACIADO
	float iconToDigitGap = 16.0f;
	float digitToDigitGap = 16.0f;
	float groupGap = 28.0f;

	// CENTRADO HORIZONTAL AUTOMÁTICO
	float totalWidth = 64.0f + groupGap + 24.0f + groupGap + 24.0f + groupGap + 24.0f + groupGap + 24.0f;
	float startX = std::max(0.0f, (viewWidth - totalWidth) / 2.0f);
	float currX = startX;

	// --- 1. TIEMPO (MM:SS) ---
	int totalSeconds = std::max(0, timeRemainingMs / 1000);
	int minutes = totalSeconds / 60;
	int seconds = totalSeconds % 60;

	renderTile(0, 0, glm::vec2(currX, hudY)); currX += iconToDigitGap; // Reloj (Col 0)
	renderDigit(minutes / 10, glm::vec2(currX, hudY)); currX += digitToDigitGap;
	renderDigit(minutes % 10, glm::vec2(currX, hudY)); currX += digitToDigitGap;
	renderTile(1, 0, glm::vec2(currX, hudY)); currX += digitToDigitGap; // Dos Puntos : (Col 1)
	renderDigit(seconds / 10, glm::vec2(currX, hudY)); currX += digitToDigitGap;
	renderDigit(seconds % 10, glm::vec2(currX, hudY)); currX += groupGap;

	// --- 2. VIDAS (Si tiene Corazón -> Col 2, sino Cabeza -> Col 6) ---
	int livesIconCol = hasHeart ? 2 : 6;
	renderTile(livesIconCol, 0, glm::vec2(currX, hudY)); currX += iconToDigitGap;
	renderDigit(std::max(0, lives) % 10, glm::vec2(currX, hudY)); currX += groupGap;

	// --- 3. ENEMIGOS RESTANTES (T) ---
	renderTile(4, 0, glm::vec2(currX, hudY)); currX += iconToDigitGap; // T (Col 4)
	if (remainingEnemies >= 10)
	{
		renderDigit((remainingEnemies / 10) % 10, glm::vec2(currX, hudY)); currX += digitToDigitGap;
	}
	renderDigit(remainingEnemies % 10, glm::vec2(currX, hudY)); currX += groupGap;

	// --- 4. CAPACIDAD DE BOMBAS (Bomb Up) ---
	renderTile(5, 0, glm::vec2(currX, hudY)); currX += iconToDigitGap; // Bomba (Col 5)
	renderDigit(std::max(0, maxBombs) % 10, glm::vec2(currX, hudY)); currX += groupGap;

	// --- 5. RANGO DE EXPLOSIÓN (Fire Up) ---
	renderTile(3, 0, glm::vec2(currX, hudY)); currX += iconToDigitGap; // Fuego/Ítem (Col 3)
	renderDigit(std::max(0, blastRadius) % 10, glm::vec2(currX, hudY));
}