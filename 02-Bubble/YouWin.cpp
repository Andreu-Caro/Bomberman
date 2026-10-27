#include "YouWin.h"
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>
#include "Game.h"
#include "SoundManager.h"

YouWin::YouWin() {
	winQuad = NULL;
	bombermanSprite = NULL;
	shaderProgram = NULL;
	animTimer = 0.0f;
	finishedAnimation = false;
	musicPlayed = false;
}

YouWin::~YouWin() {
	if (bombermanSprite != NULL) delete bombermanSprite;
	if (winQuad != NULL) delete winQuad;
}

void YouWin::init(ShaderProgram& shaderProgram_) {
	shaderProgram = &shaderProgram_;
	projection = glm::ortho(0.f, float(SCREEN_WIDTH), float(SCREEN_HEIGHT), 0.f);

	reset();

	animTexture.loadFromFile("images/bomberman_victory.png", TEXTURE_PIXEL_FORMAT_RGBA);
	animTexture.setWrapS(GL_CLAMP_TO_EDGE);
	animTexture.setWrapT(GL_CLAMP_TO_EDGE);
	animTexture.setMinFilter(GL_NEAREST);
	animTexture.setMagFilter(GL_NEAREST);

	int renderWidth = 192;
	int renderHeight = 210;

	bombermanSprite = Sprite::createSprite(glm::ivec2(renderWidth, renderHeight), glm::vec2(0.25f, 1.0f), &animTexture, &shaderProgram_);
	bombermanSprite->setNumberAnimations(2);

	bombermanSprite->setAnimationSpeed(0, 4);
	bombermanSprite->addKeyframe(0, glm::vec2(0.00f, 0.0f));
	bombermanSprite->addKeyframe(0, glm::vec2(0.25f, 0.0f));
	bombermanSprite->addKeyframe(0, glm::vec2(0.50f, 0.0f));
	bombermanSprite->addKeyframe(0, glm::vec2(0.75f, 0.0f));

	bombermanSprite->setAnimationSpeed(1, 1);
	bombermanSprite->addKeyframe(1, glm::vec2(0.75f, 0.0f));

	bombermanSprite->changeAnimation(0);

	float spriteX = (float(SCREEN_WIDTH) - renderWidth) / 2.0f;
	float spriteY = (float(SCREEN_HEIGHT) - renderHeight) / 2.0f + 25.0f;
	bombermanSprite->setPosition(glm::vec2(spriteX, spriteY));

	winTexture.loadFromFile("images/you_win.png", TEXTURE_PIXEL_FORMAT_RGBA);
	winTexture.setWrapS(GL_CLAMP_TO_EDGE);
	winTexture.setWrapT(GL_CLAMP_TO_EDGE);
	winTexture.setMinFilter(GL_NEAREST);
	winTexture.setMagFilter(GL_NEAREST);

	glm::vec2 winGeom[2] = { glm::vec2(0.f, 0.f), glm::vec2(float(SCREEN_WIDTH), float(SCREEN_HEIGHT)) };
	glm::vec2 texCoords[2] = { glm::vec2(0.f, 0.f), glm::vec2(1.f, 1.f) };
	winQuad = TexturedQuad::createTexturedQuad(winGeom, texCoords, shaderProgram_);
}

void YouWin::reset() {
	animTimer = 0.0f;
	finishedAnimation = false;
	musicPlayed = false;
	if (bombermanSprite != NULL) {
		bombermanSprite->changeAnimation(0);
	}
}

void YouWin::update(int deltaTime) {
	if (!finishedAnimation) {
		animTimer += deltaTime;
		float animDuration = 1000.0f;

		bombermanSprite->update(deltaTime);

		if (animTimer >= animDuration) {
			finishedAnimation = true;
			bombermanSprite->changeAnimation(1);
		}
	}

	if (finishedAnimation && !musicPlayed) {
		SoundManager::instance().stopMusic();
		SoundManager::instance().playMusic("sounds/ending.mp3");
		SoundManager::instance().setVolume(0.25f);
		musicPlayed = true;
	}
}

void YouWin::render() {
	shaderProgram->use();
	shaderProgram->setUniformMatrix4f("projection", projection);
	shaderProgram->setUniformMatrix4f("modelview", glm::mat4(1.0f));
	shaderProgram->setUniform4f("color", 1.0f, 1.0f, 1.0f, 1.0f);
	shaderProgram->setUniform2f("texCoordDispl", 0.f, 0.f);

	if (finishedAnimation && winQuad != NULL) {
		winQuad->render(winTexture);
	}

	if (bombermanSprite != NULL)
		bombermanSprite->render();

	

}