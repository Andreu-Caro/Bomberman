#ifndef _INSTRUCTIONS_INCLUDE
#define _INSTRUCTIONS_INCLUDE

#include <glm/glm.hpp>
#include <vector>
#include "Sprite.h"
#include "Texture.h"
#include "ShaderProgram.h"
#include "TexturedQuad.h"

class Instructions
{
public:
	Instructions();
	~Instructions();

	void init(ShaderProgram& shaderProgram);
	void update(int deltaTime);
	void render();

	void moveLeft();
	void moveRight();
	void setPosIndex(int pos);
	int getSelectedOption() const { return selectedOption; }

	int getCurrentPage() const { return currentPage; }
	void nextPage();
	void prevPage();
	void reset() { currentPage = 0; selectedOption = 0; setPosIndex(0); }

private:
	TexturedQuad* bground;
	ShaderProgram* shaderProgram;
	glm::mat4 projection;

	Texture page1, page2, page3;
	int currentPage;

	Texture selectorTexture;
	Sprite* selectorSprite;
	int selectedOption;
	int maxOptions;
};

#endif // _INSTRUCTIONS_INCLUDE