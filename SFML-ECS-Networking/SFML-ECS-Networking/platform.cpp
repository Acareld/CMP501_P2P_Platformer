#include "platform.h"
#include <iostream>

Platform::Platform(float x, float y, float w, float h, Color c, PlatType t)
{
	rect = FloatRect({x,y}, {w,h});
	color = c;
	type = t;
}

void Platform::draw(RenderWindow& window)
{
	sf::RectangleShape platformShape(rect.size);
	platformShape.setPosition(rect.position);
	platformShape.setFillColor(color);
	window.draw(platformShape);
}