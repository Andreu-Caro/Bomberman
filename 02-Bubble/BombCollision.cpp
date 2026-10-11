#include "BombCollision.h"


bool bombsCollisionMoveSide(const glm::ivec2& pos, const glm::ivec2& size, const vector<Bomb*>& bombs)
{
	for (Bomb* b : bombs)
	{
		if (b == NULL || !b->isBlocking())
			continue;

		glm::ivec2 bpos = b->getPosition();
		glm::ivec2 bsize = b->getSize();

		bool overlap = pos.x < bpos.x + bsize.x && pos.x + size.x > bpos.x &&
			pos.y < bpos.y + bsize.y && pos.y + size.y > bpos.y;
		if (overlap)
			return true;
	}
	return false;
}

bool bombsCollisionMoveDown(const glm::ivec2& pos, const glm::ivec2& size, int* posY, const vector<Bomb*>& bombs)
{
	for (Bomb* b : bombs)
	{
		if (b == NULL || !b->isBlocking())
			continue;

		glm::ivec2 bpos = b->getPosition();
		glm::ivec2 bsize = b->getSize();

		bool overlapX = pos.x < bpos.x + bsize.x && pos.x + size.x > bpos.x;
		if (overlapX && (*posY - bpos.y + size.y) <= 4)
		{
			*posY = bpos.y - size.y;
			return true;
		}
	}
	return false;
}