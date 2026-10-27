#ifndef _GAME_INCLUDE
#define _GAME_INCLUDE


#include <GLFW/glfw3.h>
#include "Scene.h"
#include "Menu.h"
#include "GameOver.h"
#include "Instructions.h"
#include "Credits.h"
#include "YouWin.h"


#define SCREEN_WIDTH 640
#define SCREEN_HEIGHT 480

enum GameState { STATE_MENU, STATE_PLAYING, STATE_INSTRUCTIONS, STATE_CREDITS, STATE_GAME_OVER, STATE_YOU_WIN };

// Game is a singleton (a class with a single instance) that represents our whole application


class Game
{

private:
	Game() {}
	
public:
	static Game &instance()
	{
		static Game G;
	
		return G;
	}
	
	void init();
	bool update(int deltaTime);
	void render();
	void goToMenu();
	void goToDead() { state = STATE_GAME_OVER; gameoverTime = 0.0f; }
	void goToYouWin() { state = STATE_YOU_WIN; youWin.reset(); }
	
	// Input callback methods
	void keyPressed(int key);
	void keyReleased(int key);
	void mouseMove(int x, int y);
	void mousePress(int button);
	void mouseRelease(int button);

	bool getKey(int key) const;

private:
	void initMenuShader();
	
	bool bPlay; // Continue to play game?
	bool keys[GLFW_KEY_LAST+1]; // Store key states so that 
							    // we can have access at any time
	float gameoverTime; // Time since game over screen was shown
	GameState state;
	GameOver gameOver;
	Scene scene;
	Menu menu;
	ShaderProgram menuProgram;
	Instructions instructions;
	Credits credits;
	YouWin youWin;

};


#endif // _GAME_INCLUDE


