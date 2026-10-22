#ifndef _CREDITS_INCLUDE
#define _CREDITS_INCLUDE

#include <glm/glm.hpp>
#include "Sprite.h"
#include "Texture.h"
#include "ShaderProgram.h"
#include "TexturedQuad.h"

class Credits
{
public:
	Credits();
	~Credits();

	void init(ShaderProgram& shaderProgram);
	void update(int deltaTime);
	void render();

	void reset() { selectorSprite->setPosition(glm::vec2(float(250), float(410))); } 

private:
	TexturedQuad* bground;
	ShaderProgram* shaderProgram;
	glm::mat4 projection;

	Texture creditsTexture;
	Texture selectorTexture;
	Sprite* selectorSprite;
};

#endif // _CREDITS_INCLUDE