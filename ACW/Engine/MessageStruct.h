#ifndef MY_STRUCT_H
#define MY_STRUCT_H

#include <string>


enum class MessageType {
	Reset,
	PlayerDetailRequest,
	UpdatedPlayerDetail,
	BallPositionDetail,
	HostColor,
	StartSpawning,
	PlayerLeft
};

struct Message
{
	MessageType messageType;
	int x;
	int y;
	int z;
	int id;
	std::string content;
};
#endif