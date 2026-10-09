#ifndef _MENU_INCLUDE
#define _MENU_INCLUDE

#include <glm/glm.hpp>
#include "Sprite.h"
#include "Texture.h"
#include "ShaderProgram.h"
#include "TexturedQuad.h"

class Menu
{
public:
	Menu();
	~Menu();

	void init(ShaderProgram& shaderProgram);
	void update(int deltaTime);
	void render();

	void setPosIndex(int pos);
	int getSelectedOption() const { return selectedOption; }
	void moveUp();
	void moveDown();

private:
	TexturedQuad* bground;
	Texture backgroundTexture;
	Texture selectorTexture;
	Sprite* selectorSprite;
	ShaderProgram* shaderProgram;
	glm::mat4 projection;

	int selectedOption; // 0: Jugar, 1: Instrucciones, 2: Créditos
};

#endif // _MENU_INCLUDE