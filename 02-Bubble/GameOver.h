#ifndef _GAMEOVER_INCLUDE
#define _GAMEOVER_INCLUDE

#include <glm/glm.hpp>
#include "Sprite.h"
#include "Texture.h"
#include "ShaderProgram.h"
#include "TexturedQuad.h"

class GameOver
{
public:
	GameOver();
	~GameOver();

	void init(ShaderProgram& shaderProgram_);
	void update(int deltaTime);
	void render();

private:
	ShaderProgram* shaderProgram;
	glm::mat4 projection;

	TexturedQuad* bgroundQuad;
	Texture titleTexture;    
	Texture animTexture;     

	Sprite* bombermanSprite; 
	TexturedQuad* titleQuad;

	float animTimer;
	bool finishedFalling;
};

#endif // _GAMEOVER_INCLUDE