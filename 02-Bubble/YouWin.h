#ifndef _YOUWIN_INCLUDE
#define _YOUWIN_INCLUDE

#include "Sprite.h"
#include "TexturedQuad.h"
#include "Texture.h"
#include "ShaderProgram.h"

class YouWin {
public:
	YouWin();
	~YouWin();

	void init(ShaderProgram& shaderProgram);
	void update(int deltaTime);
	void render();
	void reset();

	bool hasFinishedAnimation() const { return finishedAnimation; }

private:
	ShaderProgram* shaderProgram;
	glm::mat4 projection;

	Texture animTexture;
	Sprite* bombermanSprite;

	Texture winTexture;
	TexturedQuad* winQuad;

	float animTimer;
	bool finishedAnimation;
	bool musicPlayed;
};

#endif