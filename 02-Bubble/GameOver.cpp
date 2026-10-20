#include "GameOver.h"
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>
#include "Game.h"

GameOver::GameOver() {
	bgroundQuad = NULL;
	titleQuad = NULL;
	timeUpQuad = NULL;
	bombermanSprite = NULL;
	shaderProgram = NULL;
	animTimer = 0.0f;
	finishedFalling = false;
	currentType = GAMEOVER_NORMAL;
}

GameOver::~GameOver() {
	if (bombermanSprite != NULL) delete bombermanSprite;
	if (titleQuad != NULL) delete titleQuad;
	if (bgroundQuad != NULL) delete bgroundQuad;
}

void GameOver::init(ShaderProgram& shaderProgram_) {
	shaderProgram = &shaderProgram_;
	projection = glm::ortho(0.f, float(SCREEN_WIDTH), float(SCREEN_HEIGHT), 0.f);

	animTimer = 0.0f;
	finishedFalling = false;

	titleTexture.loadFromFile("images/gameoverTitle.png", TEXTURE_PIXEL_FORMAT_RGBA);
	titleTexture.setWrapS(GL_CLAMP_TO_EDGE);
	titleTexture.setWrapT(GL_CLAMP_TO_EDGE);
	titleTexture.setMinFilter(GL_NEAREST);
	titleTexture.setMagFilter(GL_NEAREST);

	glm::vec2 titleGeom[2] = { glm::vec2(60.f, 10.f), glm::vec2(580.f, 150.f) };	
	glm::vec2 texCoords[2] = { glm::vec2(0.f, 0.f), glm::vec2(1.f, 1.f) };
	titleQuad = TexturedQuad::createTexturedQuad(titleGeom, texCoords, shaderProgram_);

	animTexture.loadFromFile("images/gameoverAnimation.png", TEXTURE_PIXEL_FORMAT_RGBA);
	animTexture.setWrapS(GL_CLAMP_TO_EDGE);
	animTexture.setWrapT(GL_CLAMP_TO_EDGE);
	animTexture.setMinFilter(GL_NEAREST);
	animTexture.setMagFilter(GL_NEAREST);

	bombermanSprite = Sprite::createSprite(glm::ivec2(256, 256), glm::vec2(1.0f, 0.25f), &animTexture, &shaderProgram_);
	bombermanSprite->setNumberAnimations(2);

	bombermanSprite->setAnimationSpeed(0, 4); 
	bombermanSprite->addKeyframe(0, glm::vec2(0.f, 0.00f)); // Cayendo cabeza abajo
	bombermanSprite->addKeyframe(0, glm::vec2(0.f, 0.25f)); // Impacto
	bombermanSprite->addKeyframe(0, glm::vec2(0.f, 0.50f)); // Rebotando
	bombermanSprite->addKeyframe(0, glm::vec2(0.f, 0.75f)); // Mareado con espirales en los ojos

	bombermanSprite->setAnimationSpeed(1, 1);
	bombermanSprite->addKeyframe(1, glm::vec2(0.f, 0.75f));

	bombermanSprite->changeAnimation(0);
	bombermanSprite->setPosition(glm::vec2(float(192), float(200) ));


	timeUpTexture.loadFromFile("images/timeup.png", TEXTURE_PIXEL_FORMAT_RGBA);
	timeUpTexture.setWrapS(GL_CLAMP_TO_EDGE);
	timeUpTexture.setWrapT(GL_CLAMP_TO_EDGE);
	timeUpTexture.setMinFilter(GL_NEAREST);
	timeUpTexture.setMagFilter(GL_NEAREST);

	float quadWidth = 320.0f;
	float quadHeight = 320.0f;
	float posX = (SCREEN_WIDTH - quadWidth) / 2.0f;
	float posY = (SCREEN_HEIGHT - quadHeight) / 2.0f;

	glm::vec2 timeUpGeom[2] = { glm::vec2(posX, posY), glm::vec2(posX + quadWidth, posY + quadHeight) };
	timeUpQuad = TexturedQuad::createTexturedQuad(timeUpGeom, texCoords, shaderProgram_);
}


void GameOver::setType(GameOverType type) {
	currentType = type;
	animTimer = 0.0f;
	finishedFalling = false;
	if (bombermanSprite != NULL) {
		bombermanSprite->changeAnimation(0);
		bombermanSprite->setPosition(glm::vec2(float(240), -256.0f));
	}
}

void GameOver::update(int deltaTime) {
	if (currentType == GAMEOVER_NORMAL) {
		if (bombermanSprite != NULL) {
			if (finishedFalling) {
				return;
			}

			animTimer += deltaTime;
			float fallDuration = 1000.0f;
			float progress = animTimer / fallDuration;
			if (progress > 1.0f) progress = 1.0f;

			float startY = -256.0f;
			float endY = 180.0f;
			float currentY = startY + (endY - startY) * progress;

			bombermanSprite->setPosition(glm::vec2(float(240), currentY));

			if (animTimer >= fallDuration) {
				bombermanSprite->changeAnimation(1);
				finishedFalling = true;
			}
			else {
				bombermanSprite->update(deltaTime);
			}
		}
	}
}

void GameOver::render() {
	shaderProgram->use();
	shaderProgram->setUniformMatrix4f("projection", projection);
	shaderProgram->setUniformMatrix4f("modelview", glm::mat4(1.0f));
	shaderProgram->setUniform4f("color", 1.0f, 1.0f, 1.0f, 1.0f);
	shaderProgram->setUniform2f("texCoordDispl", 0.f, 0.f);

	if (currentType == GAMEOVER_NORMAL) {
		if (titleQuad != NULL)
			titleQuad->render(titleTexture);

		if (bombermanSprite != NULL)
			bombermanSprite->render();
	}
	else if (currentType == GAMEOVER_TIMEOUT) {
		if (timeUpQuad != NULL)
			timeUpQuad->render(timeUpTexture);
	}
}