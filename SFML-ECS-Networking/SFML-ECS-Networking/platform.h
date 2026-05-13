#pragma once
#include <SFML\Graphics.hpp>

using namespace sf;
enum PlatType {
	GROUND,
	WATER,
	FIRE,
	DEATH,
	BALL_COLLIDE_ONLY
};

class Platform
{
public:
	Platform(float x, float y, float w, float h, Color color, PlatType t);
	void draw(RenderWindow &window);

	FloatRect rect;
	Color color;
	PlatType type;
};