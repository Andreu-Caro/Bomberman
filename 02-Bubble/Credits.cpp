#include "Credits.h"
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>
#include "Game.h"

Credits::Credits() {
	bground = NULL;
	selectorSprite = NULL;
}

Credits::~Credits() {
	if (selectorSprite != NULL)
		delete selectorSprite;
	if (bground != NULL)
		delete bground;
}

void Credits::init(ShaderProgram& shaderProgram_) {
	shaderProgram = &shaderProgram_;
	projection = glm::ortho(0.f, float(SCREEN_WIDTH), float(SCREEN_HEIGHT), 0.f);

	glm::vec2 geom[2] = { glm::vec2(0.f, 0.f), glm::vec2(SCREEN_WIDTH, SCREEN_HEIGHT) };
	glm::vec2 texCoords[2] = { glm::vec2(0.f, 0.f), glm::vec2(1.f, 1.f) };
	bground = TexturedQuad::createTexturedQuad(geom, texCoords, shaderProgram_);

	creditsTexture.loadFromFile("images/creditos.png", TEXTURE_PIXEL_FORMAT_RGBA);
	creditsTexture.setWrapS(GL_CLAMP_TO_EDGE); creditsTexture.setWrapT(GL_CLAMP_TO_EDGE);
	creditsTexture.setMinFilter(GL_NEAREST);   creditsTexture.setMagFilter(GL_NEAREST);

	selectorTexture.loadFromFile("images/selector.png", TEXTURE_PIXEL_FORMAT_RGBA);
	selectorTexture.setMinFilter(GL_NEAREST);
	selectorTexture.setMagFilter(GL_NEAREST);

	selectorSprite = Sprite::createSprite(glm::ivec2(24, 24), glm::vec2(1.0f, 1.0f), &selectorTexture, &shaderProgram_);
	selectorSprite->setNumberAnimations(1);
	selectorSprite->setAnimationSpeed(0, 1);
	selectorSprite->addKeyframe(0, glm::vec2(0.f, 0.f));
	selectorSprite->changeAnimation(0);

	reset();
}

void Credits::update(int deltaTime) {
	if (selectorSprite != NULL)
		selectorSprite->update(deltaTime);
}

void Credits::render() {
	shaderProgram->use();
	shaderProgram->setUniformMatrix4f("projection", projection);
	shaderProgram->setUniformMatrix4f("modelview", glm::mat4(1.0f));
	shaderProgram->setUniform4f("color", 1.0f, 1.0f, 1.0f, 1.0f);
	shaderProgram->setUniform2f("texCoordDispl", 0.f, 0.f);

	if (bground != NULL)
		bground->render(creditsTexture);

	if (selectorSprite != NULL)
		selectorSprite->render();
}