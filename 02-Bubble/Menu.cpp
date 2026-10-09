#include "Menu.h"
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>
#include "Game.h"

Menu::Menu() {
	bground = NULL;
	selectorSprite = NULL;
	selectedOption = 0;
}

Menu::~Menu() {
	if (selectorSprite != NULL)
		delete selectorSprite;
	if (bground != NULL)
		delete bground;
}

void Menu::init(ShaderProgram& shaderProgram_) {
	shaderProgram = &shaderProgram_;
	projection = glm::ortho(0.f, float(SCREEN_WIDTH), float(SCREEN_HEIGHT), 0.f);
	glm::vec2 geom[2] = { glm::vec2(0.f, 0.f), glm::vec2(SCREEN_WIDTH, SCREEN_HEIGHT) };
	glm::vec2 texCoords[2] = { glm::vec2(0.f, 0.f), glm::vec2(1.f, 1.f) };
	bground = TexturedQuad::createTexturedQuad(geom, texCoords, shaderProgram_);

	backgroundTexture.loadFromFile("images/bomberman_menu.png", TEXTURE_PIXEL_FORMAT_RGBA);
	backgroundTexture.setWrapS(GL_CLAMP_TO_EDGE);
	backgroundTexture.setWrapT(GL_CLAMP_TO_EDGE);
	backgroundTexture.setMinFilter(GL_NEAREST);
	backgroundTexture.setMagFilter(GL_NEAREST);

	selectorTexture.loadFromFile("images/selector.png", TEXTURE_PIXEL_FORMAT_RGBA);
	selectorTexture.setMinFilter(GL_NEAREST);
	selectorTexture.setMagFilter(GL_NEAREST);

	selectorSprite = Sprite::createSprite(glm::ivec2(24, 24), glm::vec2(1.0f, 1.0f), &selectorTexture, &shaderProgram_);
	selectorSprite->setNumberAnimations(1);
	selectorSprite->setAnimationSpeed(0, 1);
	selectorSprite->addKeyframe(0, glm::vec2(0.f, 0.f));
	selectorSprite->changeAnimation(0);

	selectedOption = 0;
	setPosIndex(selectedOption);
}

void Menu::update(int deltaTime) {
	if (selectorSprite != NULL)
		selectorSprite->update(deltaTime);
}

void Menu::setPosIndex(int pos) {
	selectedOption = pos;
	// (Nota: Si la posición no encaja del todo bien con tu imagen, solo ajusta los valores X e Y de abajo)
	if (selectedOption == 0)       // Jugar
		selectorSprite->setPosition(glm::vec2(float(300), float(240)));
	else if (selectedOption == 1)  // Instrucciones
		selectorSprite->setPosition(glm::vec2(float(300), float(275)));
	else if (selectedOption == 2)  // Créditos
		selectorSprite->setPosition(glm::vec2(float(300), float(310)));
}

void Menu::moveUp() {
	selectedOption--;
	if (selectedOption < 0)
		selectedOption = 2; 
	setPosIndex(selectedOption);
}

void Menu::moveDown() {
	selectedOption++;
	if (selectedOption > 2)
		selectedOption = 0; 
	setPosIndex(selectedOption);
}

void Menu::render() {
	shaderProgram->use();
	shaderProgram->setUniformMatrix4f("projection", projection);
	shaderProgram->setUniformMatrix4f("modelview", glm::mat4(1.0f));
	shaderProgram->setUniform4f("color", 1.0f, 1.0f, 1.0f, 1.0f);
	shaderProgram->setUniform2f("texCoordDispl", 0.f, 0.f);
	bground->render(backgroundTexture);

	if (selectorSprite != NULL)
		selectorSprite->render();
}