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
			SoundManager::instance().playMusic("sounds/timeover.mp3");
			SoundManager::instance().setVolume(0.25f);
		}
		else if (scene.isGameOver()) {
			state = STATE_GAME_OVER;
			gameoverTime = 0.0f; // Reiniciamos el temporizador al entrar
			gameOver.setType(GAMEOVER_NORMAL);
			SoundManager::instance().playMusic("sounds/gameover.mp3");
			SoundManager::instance().setVolume(0.25f);
		}
		break;
	case STATE_GAME_OVER:
		gameOver.update(deltaTime);
		gameoverTime += deltaTime;
		if (gameoverTime >= 15000) { // 15 segundos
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
		// pantallas estaticas por ahora, nada que actualizar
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
		glClearColor(0.3f, 0.3f, 0.3f, 1.0f);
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
		// TODO: Credits.render()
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

	if (key == GLFW_KEY_1) scene.loadLevel(1);
	else if (key == GLFW_KEY_2) scene.loadLevel(2);
	//else if (key == GLFW_KEY_3) scene.loadLevel(3);
	//else if (key == GLFW_KEY_4) scene.loadLevel(4);
	//else if (key == GLFW_KEY_5) scene.loadLevel(5);

	if (state == STATE_GAME_OVER)
	{
		if (key == GLFW_KEY_ENTER || key == GLFW_KEY_SPACE)
		{
			state = STATE_MENU;
			gameoverTime = 0.0f;
			SoundManager::instance().playMusic("sounds/menu.mp3");
			SoundManager::instance().setVolume(0.25f);
		}
		return;
	}

	if (state == STATE_MENU)
	{
		if (key == GLFW_KEY_UP)
			menu.moveUp();
		else if (key == GLFW_KEY_DOWN)
			menu.moveDown();
		else if (key == GLFW_KEY_ENTER)
		{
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
				state = STATE_CREDITS;
				break;
			}
		}
		return;
	}
	if (state == STATE_INSTRUCTIONS)
	{
		if (key == GLFW_KEY_LEFT)
			instructions.moveLeft();
		else if (key == GLFW_KEY_RIGHT)
			instructions.moveRight();
		else if (key == GLFW_KEY_ENTER || key == GLFW_KEY_SPACE)
		{
			int page = instructions.getCurrentPage();
			int opt = instructions.getSelectedOption();

			if (page == 0) // PÁGINA 1
			{
				if (opt == 0)      // Back
					state = STATE_MENU;
				else if (opt == 1) // Next
					instructions.nextPage();
			}
			else if (page == 1) // PÁGINA 2
			{
				if (opt == 0)      // Prev
					instructions.prevPage();
				else if (opt == 1) // Back
					state = STATE_MENU;
				else if (opt == 2) // Next
					instructions.nextPage();
			}
			else if (page == 2) // PÁGINA 3 (ÚLTIMA)
			{
				if (opt == 0)      // Prev
					instructions.prevPage();
				else if (opt == 1) // Back
					state = STATE_MENU;
			}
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



