#pragma once

class GameEntity;
class Pipe;
class Camera;
class Ball;
class World;
class Blade;

class IGuiHelpers
{
public:
	virtual void RenderGui(GameEntity*) const = 0;
	virtual void RenderGui(Pipe*) const = 0;
	virtual void RenderGui(Camera*) const = 0;
	virtual void RenderGui(Ball*) const = 0;
	virtual void RenderGui(World* pWorld) const = 0;
	virtual void RenderGui(Blade* blade) const = 0;
};