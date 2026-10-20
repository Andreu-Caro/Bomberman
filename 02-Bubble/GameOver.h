#ifndef _GAMEOVER_INCLUDE
#define _GAMEOVER_INCLUDE

#include <glm/glm.hpp>
#include "Sprite.h"
#include "Texture.h"
#include "ShaderProgram.h"
#include "TexturedQuad.h"

enum GameOverType
{
	GAMEOVER_NORMAL,
	GAMEOVER_TIMEOUT
};

class GameOver
{
public:
	GameOver();
	~GameOver();

	void init(ShaderProgram& shaderProgram_);
	void setType(GameOverType type);
	void update(int deltaTime);
	void render();

private:
	ShaderProgram* shaderProgram;
	glm::mat4 projection;

	GameOverType currentType;

	//Gameover
	TexturedQuad* bgroundQuad;
	Texture titleTexture;    
	Texture animTexture;    
	Sprite* bombermanSprite; 
	TexturedQuad* titleQuad;

	Texture timeUpTexture;
	TexturedQuad* timeUpQuad;



	float animTimer;
	bool finishedFalling;
};

#endif // _GAMEOVER_INCLUDE