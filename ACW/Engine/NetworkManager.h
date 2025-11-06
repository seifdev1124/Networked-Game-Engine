#pragma once
#define WIN32_LEAN_AND_MEAN
#include <WinSock2.h>
#include <WS2tcpip.h>
#include <string>
#include <thread>
#include "MessageStruct.h"
#include "World.h"

#pragma comment(lib, "ws2_32.lib")

#define buffersize 5500

class NetworkManager
{
public:
	static NetworkManager* instance;
	NetworkManager();
	~NetworkManager();

	bool InitializeWinsock();
	void CleanUpWinsock();
	bool StartServer(int port);
	bool ConnectToServer(const char* serverIP, int port);
	void CloseConnection();

	bool Send(const Message& message);
	bool ReceiveInThread();
	void ReceiveThreadFunc();
	bool ReceiveMessage(const char* buffer, int dataSize, Message& message);
	void SerializeBallPositions(const std::vector<Message>& ballPositions, char* buffer, int bufferSize);

	WSADATA wsaData;
	SOCKET clientSocket;
	SOCKET listeningSocket;
	sockaddr_in serverAddress;
	sockaddr_in clientAddress;
	int clientAddressSize;
	std::thread m_receiveThread;
private:

};