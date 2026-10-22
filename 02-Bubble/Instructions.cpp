#include "Instructions.h"
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>
#include "Game.h"

Instructions::Instructions() {
	bground = NULL;
	selectorSprite = NULL;
	currentPage = 0;
	selectedOption = 0;
	maxOptions = 1;
}

Instructions::~Instructions() {
	if (selectorSprite != NULL)
		delete selectorSprite;
	if (bground != NULL)
		delete bground;
}

void Instructions::init(ShaderProgram& shaderProgram_) {
	shaderProgram = &shaderProgram_;
	projection = glm::ortho(0.f, float(SCREEN_WIDTH), float(SCREEN_HEIGHT), 0.f);

	glm::vec2 geom[2] = { glm::vec2(0.f, 0.f), glm::vec2(SCREEN_WIDTH, SCREEN_HEIGHT) };
	glm::vec2 texCoords[2] = { glm::vec2(0.f, 0.f), glm::vec2(1.f, 1.f) };
	bground = TexturedQuad::createTexturedQuad(geom, texCoords, shaderProgram_);

	// Cargar directamente en las variables miembro
	page1.loadFromFile("images/instrucciones_page1.png", TEXTURE_PIXEL_FORMAT_RGBA);
	page1.setWrapS(GL_CLAMP_TO_EDGE); page1.setWrapT(GL_CLAMP_TO_EDGE);
	page1.setMinFilter(GL_NEAREST);   page1.setMagFilter(GL_NEAREST);

	page2.loadFromFile("images/instrucciones_page2.png", TEXTURE_PIXEL_FORMAT_RGBA);
	page2.setWrapS(GL_CLAMP_TO_EDGE); page2.setWrapT(GL_CLAMP_TO_EDGE);
	page2.setMinFilter(GL_NEAREST);   page2.setMagFilter(GL_NEAREST);

	page3.loadFromFile("images/instrucciones_page3.png", TEXTURE_PIXEL_FORMAT_RGBA);
	page3.setWrapS(GL_CLAMP_TO_EDGE); page3.setWrapT(GL_CLAMP_TO_EDGE);
	page3.setMinFilter(GL_NEAREST);   page3.setMagFilter(GL_NEAREST);

	// Selector
	selectorTexture.loadFromFile("images/selector.png", TEXTURE_PIXEL_FORMAT_RGBA);
	selectorTexture.setMinFilter(GL_NEAREST);
	selectorTexture.setMagFilter(GL_NEAREST);

	selectorSprite = Sprite::createSprite(glm::ivec2(24, 24), glm::vec2(1.0f, 1.0f), &selectorTexture, &shaderProgram_);
	selectorSprite->setNumberAnimations(1);
	selectorSprite->setAnimationSpeed(0, 1);
	selectorSprite->addKeyframe(0, glm::vec2(0.f, 0.f));
	selectorSprite->changeAnimation(0);

	currentPage = 0;
	selectedOption = 0;
	setPosIndex(selectedOption);
}

void Instructions::update(int deltaTime) {
	if (selectorSprite != NULL)
		selectorSprite->update(deltaTime);
}

void Instructions::setPosIndex(int pos) {
	selectedOption = pos;

	if (currentPage == 0) {
		if (selectedOption == 0)
			selectorSprite->setPosition(glm::vec2(float(250), float(400)));
		else
			selectorSprite->setPosition(glm::vec2(float(400), float(400)));
	}
	else if (currentPage == 1) {
		if (selectedOption == 0)
			selectorSprite->setPosition(glm::vec2(float(100), float(400)));
		else if (selectedOption == 1)
			selectorSprite->setPosition(glm::vec2(float(250), float(400)));
		else
			selectorSprite->setPosition(glm::vec2(float(400), float(400)));
	}
	else if (currentPage == 2) {
		if (selectedOption == 0)
			selectorSprite->setPosition(glm::vec2(float(100), float(400)));
		else
			selectorSprite->setPosition(glm::vec2(float(250), float(400)));
	}
}

void Instructions::moveLeft() {
	selectedOption--;
	if (currentPage == 0 || currentPage == 2)
		maxOptions = 1; 
	else
		maxOptions = 2; 

	if (selectedOption < 0)
		selectedOption = maxOptions;

	setPosIndex(selectedOption);
}

void Instructions::moveRight() {
	selectedOption++;
	if (currentPage == 0 || currentPage == 2)
		maxOptions = 1;
	else
		maxOptions = 2;

	if (selectedOption > maxOptions)
		selectedOption = 0;

	setPosIndex(selectedOption);
}

void Instructions::nextPage() {
	if (currentPage < 2) {
		currentPage++;
		selectedOption = 0;
		setPosIndex(selectedOption);
	}
}

void Instructions::prevPage() {
	if (currentPage > 0) {
		currentPage--;
		selectedOption = 0;
		setPosIndex(selectedOption);
	}
}

void Instructions::render() {
	shaderProgram->use();
	shaderProgram->setUniformMatrix4f("projection", projection);
	shaderProgram->setUniformMatrix4f("modelview", glm::mat4(1.0f));
	shaderProgram->setUniform4f("color", 1.0f, 1.0f, 1.0f, 1.0f);
	shaderProgram->setUniform2f("texCoordDispl", 0.f, 0.f);

	if (currentPage == 0)
		bground->render(page1);
	else if (currentPage == 1)
		bground->render(page2);
	else if (currentPage == 2)
		bground->render(page3);

	if (selectorSprite != NULL)
		selectorSprite->render();
}