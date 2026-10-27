#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "Game.h"
#include "SoundManager.h"


void Game::init()
{
	bPlay = true;
	state = STATE_MENU;
	gameoverTime = 0.0f;
	for (int i = 0; i <= GLFW_KEY_LAST; i++)
		keys[i] = false;
	glClearColor(0.3f, 0.3f, 0.3f, 1.0f);
	SoundManager::instance().init();
	SoundManager::instance().playMusic("sounds/menu.mp3");
	SoundManager::instance().setVolume(0.25f);

	initMenuShader();
	menu.init(menuProgram);
	gameOver.init(menuProgram);
	instructions.init(menuProgram);
	credits.init(menuProgram);
	youWin.init(menuProgram);
	scene.init();
}

void Game::initMenuShader()
{
	Shader vShader, fShader;

	vShader.initFromFile(VERTEX_SHADER, "shaders/texture.vert");
	fShader.initFromFile(FRAGMENT_SHADER, "shaders/texture.frag");

	menuProgram.init();
	menuProgram.addShader(vShader);
	menuProgram.addShader(fShader);
	menuProgram.link();
	menuProgram.bindFragmentOutput("outColor");

	vShader.free();
	fShader.free();
}

bool Game::update(int deltaTime)
{
	switch (state)
	{
	case STATE_MENU:
		menu.update(deltaTime);
		break;
	case STATE_PLAYING:
		scene.update(deltaTime);
		if (scene.isTimeOut()) {
			state = STATE_GAME_OVER;
			gameoverTime = 0.0f; // Reiniciamos el temporizador al entrar
			gameOver.setType(GAMEOVER_TIMEOUT);
			SoundManager::instance().stopMusic();
			SoundManager::instance().playMusic("sounds/timeover.mp3");
			SoundManager::instance().setVolume(0.25f);
		}
		else if (scene.isGameOver()) {
			state = STATE_GAME_OVER;
			gameoverTime = 0.0f; // Reiniciamos el temporizador al entrar
			gameOver.setType(GAMEOVER_NORMAL);
			SoundManager::instance().stopMusic();
			SoundManager::instance().playMusic("sounds/gameover.mp3");
			SoundManager::instance().setVolume(0.25f);
		}
		break;
	case STATE_GAME_OVER:
		gameOver.update(deltaTime);
		gameoverTime += deltaTime;
		if (gameoverTime >= 10000) { // 10 segundos
			state = STATE_MENU;
			gameoverTime = 0.0f; // Reiniciamos el temporizador al volver al menú
			SoundManager::instance().playMusic("sounds/menu.mp3");
			SoundManager::instance().setVolume(0.25f);
		}
		break;
	case STATE_INSTRUCTIONS:
		instructions.update(deltaTime);
		break;
	case STATE_CREDITS:
		credits.update(deltaTime);
		break;
	case STATE_YOU_WIN:
		youWin.update(deltaTime);
		break;
	}

	return bPlay;
}

void Game::render()
{
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	switch (state)
	{
	case STATE_MENU:
		glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
		menu.render();
		break;
	case STATE_PLAYING:
		glClearColor(0.0f, 0.3f, 0.15f, 1.0f);		
		scene.render();
		break;
	case STATE_GAME_OVER:
		glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
		gameOver.render();
		break;
	case STATE_INSTRUCTIONS:
		glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
		instructions.render();
		break;
	case STATE_CREDITS:
		glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
		credits.render();
		break;
	case STATE_YOU_WIN:
		glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
		youWin.render();
		break;
	}
}

void Game::keyPressed(int key)
{
	if(key == GLFW_KEY_ESCAPE) // Escape code
		bPlay = false;
	keys[key] = true;

	if (key == GLFW_KEY_ESCAPE)
	{
		if (state == STATE_MENU)
			bPlay = false;
		else
			state = STATE_MENU;
		return;
	}

	if (state == STATE_GAME_OVER)
	{
		if (key == GLFW_KEY_ENTER)
		{
			state = STATE_MENU;
			gameoverTime = 0.0f;
			SoundManager::instance().stopMusic();
			SoundManager::instance().playMusic("sounds/menu.mp3");
			SoundManager::instance().setVolume(0.25f);
		}
		return;
	}

	if (state == STATE_MENU)
	{
		if (key == GLFW_KEY_UP)
		{
			menu.moveUp();
			SoundManager::instance().playSound("sounds/button_scroll.wav");
		}
		else if (key == GLFW_KEY_DOWN)
		{
			menu.moveDown();
			SoundManager::instance().playSound("sounds/button_scroll.wav");
		}
		else if (key == GLFW_KEY_ENTER)
		{
			SoundManager::instance().playSound("sounds/button_seleccio.wav");
			switch (menu.getSelectedOption())
			{
			case 0: // Jugar
				scene.init();
				state = STATE_PLAYING;
				SoundManager::instance().playMusic("sounds/bamboo.mp3");
				SoundManager::instance().setVolume(0.1f);
				break;
			case 1: // Instrucciones
				instructions.reset();
				state = STATE_INSTRUCTIONS;
				break;
			case 2: // Creditos
				credits.reset();
				state = STATE_CREDITS;
				break;
			}
		}
		return;
	}
	if (state == STATE_INSTRUCTIONS)
	{
		if (key == GLFW_KEY_LEFT)
		{
			instructions.moveLeft();
			SoundManager::instance().playSound("sounds/button_scroll.wav");
		}
		else if (key == GLFW_KEY_RIGHT)
		{
			instructions.moveRight();
			SoundManager::instance().playSound("sounds/button_scroll.wav");
		}
		else if (key == GLFW_KEY_ENTER)
		{
			int page = instructions.getCurrentPage();
			int opt = instructions.getSelectedOption();
			SoundManager::instance().playSound("sounds/button_seleccio.wav");

			if (page == 0) 
			{
				if (opt == 0)      
					state = STATE_MENU;
				else if (opt == 1)
					instructions.nextPage();
			}
			else if (page == 1) 
			{
				if (opt == 0)     
					instructions.prevPage();
				else if (opt == 1) 
					state = STATE_MENU;
				else if (opt == 2) 
					instructions.nextPage();
			}
			else if (page == 2) 
			{
				if (opt == 0)      
					instructions.prevPage();
				else if (opt == 1)
					state = STATE_MENU;
			}
		}
		return;
	}
	if (state == STATE_CREDITS)
	{
		if (key == GLFW_KEY_ENTER)
		{
			state = STATE_MENU;
			SoundManager::instance().playSound("sounds/button_seleccio.wav");
		}
		return;
	}
	if (state == STATE_YOU_WIN)
	{
		if (key == GLFW_KEY_ENTER)
		{
			state = STATE_MENU;
			SoundManager::instance().stopMusic();
			SoundManager::instance().playMusic("sounds/menu.mp3");
			SoundManager::instance().setVolume(0.25f);
		}
		return;
	}
}

void Game::keyReleased(int key)
{
	keys[key] = false;
}

void Game::mouseMove(int x, int y)
{
}

void Game::mousePress(int button)
{
}

void Game::mouseRelease(int button)
{
}

bool Game::getKey(int key) const
{
	return keys[key];
}

void Game::goToMenu()
{
	state = STATE_MENU;
}



