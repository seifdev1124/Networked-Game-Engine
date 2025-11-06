#pragma once
#include "GameEntity.h"
#include <algorithm>
#include <queue>
#include <vector>
#include "Ball.h"
#include "Blade.h"
#include "Pipe.h"

class World : public GameEntity
{
public:
	static World* instance;
	const static int GRID_WIDTH = 50;
	const static int GRID_DEPTH = 50;

	bool startSpawning;
	bool startSendingBallPos;
	bool isServer;
	bool showdrum;
	int ballPerPlayer;
	vec3 OpponentBallColor;
	std::string OpponentBallColorString;
	std::string playerBallColorString;

private:
	int m_GridHeights[GRID_WIDTH][GRID_DEPTH];
	vec3 m_GridColours[GRID_WIDTH][GRID_DEPTH];
	std::vector<Ball*> m_Projectiles;
	float spawnTimer = 0;
	float newtorkIntervalTimer = 0;
	int noOfPlayersInGame;
	int ballCount;
	vec3 playerBallColor;
	Blade* blade;
	Pipe* drum;

	void InitObjects();
	void BallToBallCollision();
	void BallToWallCollision();

public:

	World();
	~World();

	Floor _grid[GRID_WIDTH][GRID_DEPTH];

	int GetGridHeight(int pX, int pZ) const
	{
		return m_GridHeights[pX][pZ];
	}

	vec3 GetGridColour(int pX, int pZ) const
	{
		return m_GridColours[pX][pZ];
	}

	vec3 GetBallColor() const
	{
		return playerBallColor;
	}

	int GetTotalPlayers()const { return noOfPlayersInGame; }

	void Update(float pSeconds);
	void Render(const IRenderHelpers&) const;
	void RenderGui(const IGuiHelpers&);
	void CreateNewSetOfBalls();
	void AddBalls(Ball* ball);
	void RemoveProjectiles(Ball* ball);
	void UpdatePlayerCount(const int latestPlayer);
	void SetBallColor(const std::string ballColor);
	void SetOpponentBallColor(const std::string ballColor);
	void SendBallData();
	void UpdateLocationOfBalls(int id, int x, int y, int z);

	void Reset();

};

