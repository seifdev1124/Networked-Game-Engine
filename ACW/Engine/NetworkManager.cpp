#include "NetworkManager.h"
#include "ThreadManager.h"

NetworkManager* NetworkManager::instance = nullptr;

NetworkManager::NetworkManager()
{
	if (instance == nullptr) {
		instance = this;
	}


	clientSocket = INVALID_SOCKET;
	listeningSocket = INVALID_SOCKET;
	clientAddressSize = sizeof(clientAddress);
}

NetworkManager::~NetworkManager()
{
	CloseConnection();
	CleanUpWinsock();
}

bool NetworkManager::InitializeWinsock()
{
	WSADATA data;
	return WSAStartup(MAKEWORD(2, 2), &data) == 0;
}

void NetworkManager::CleanUpWinsock()
{
	WSACleanup();
}

bool NetworkManager::StartServer(int port)
{

	listeningSocket = socket(AF_INET, SOCK_STREAM, 0);
	if (listeningSocket == INVALID_SOCKET)
	{
		CleanUpWinsock();
		return false;
	}

	serverAddress.sin_family = AF_INET;
	serverAddress.sin_addr.s_addr = INADDR_ANY;
	serverAddress.sin_port = htons(port);

	if (bind(listeningSocket, (sockaddr*)&serverAddress, sizeof(serverAddress)) == SOCKET_ERROR)
	{
		closesocket(listeningSocket);
		CleanUpWinsock();
		return false;
	}

	if (listen(listeningSocket, SOMAXCONN) == SOCKET_ERROR)
	{
		closesocket(listeningSocket);
		CleanUpWinsock();
		return false;
	}

	clientSocket = accept(listeningSocket, (struct sockaddr*)&clientAddress, &clientAddressSize);
	if (clientSocket == INVALID_SOCKET)
	{
		std::cerr << "Failed to accept connection" << std::endl;
		closesocket(listeningSocket);
		return false;
	}

	char host[NI_MAXHOST];
	char service[NI_MAXSERV];

	ZeroMemory(host, NI_MAXHOST);
	ZeroMemory(service, NI_MAXSERV);

	World::instance->UpdatePlayerCount(1);


	if (getnameinfo((sockaddr*)&clientAddress, sizeof(clientAddress), host, NI_MAXHOST, service, NI_MAXSERV, 0) == 0) {}

	else
		inet_ntop(AF_INET, &clientAddress.sin_addr, host, NI_MAXHOST);

	auto receiveTask = [this]() {
		ReceiveThreadFunc();
	};
	ThreadManager::GetInstance().AddTask(receiveTask, 0x4);

	return true;
}

bool NetworkManager::ConnectToServer(const char* serverIP, int port)
{
	// Create socket
	clientSocket = socket(AF_INET, SOCK_STREAM, 0);
	if (clientSocket == INVALID_SOCKET)
	{
		CleanUpWinsock();
		return false;
	}

	serverAddress.sin_family = AF_INET;
	serverAddress.sin_port = htons(port);
	if (inet_pton(AF_INET, serverIP, &(serverAddress.sin_addr)) <= 0)
	{
		closesocket(clientSocket);
		CleanUpWinsock();
		return false;
	}

	if (connect(clientSocket, (struct sockaddr*)&serverAddress, sizeof(serverAddress)) == SOCKET_ERROR)
	{
		closesocket(clientSocket);
		CleanUpWinsock();
		return false;
	}

	Message playerdetailRequest;
	playerdetailRequest.messageType = MessageType::PlayerDetailRequest;
	playerdetailRequest.content = World::instance->playerBallColorString;
	Send(playerdetailRequest);

	auto receiveTask = [this]() {
		ReceiveThreadFunc();
	};
	ThreadManager::GetInstance().AddTask(receiveTask, 0x1);

	return true;
}

bool NetworkManager::Send(const Message& message)
{
	auto sendTask = [this, message]() {
		int bytesSent = 0;
		char buffer[buffersize];


		int offset = 0;

		memcpy(buffer + offset, reinterpret_cast<const char*>(&message.messageType), sizeof(message.messageType));
		offset += sizeof(message.messageType);


		switch (message.messageType)
		{
		case MessageType::Reset:
			memcpy(buffer + offset, message.content.c_str(), static_cast<int>(message.content.length()));
			offset += static_cast<int>(message.content.length());
			break;
			break;

		case MessageType::PlayerDetailRequest:
			memcpy(buffer + offset, message.content.c_str(), static_cast<int>(message.content.length()));
			offset += static_cast<int>(message.content.length());
			break;


		case MessageType::HostColor:
			memcpy(buffer + offset, message.content.c_str(), static_cast<int>(message.content.length()));
			offset += static_cast<int>(message.content.length());
			break;

		case MessageType::UpdatedPlayerDetail:

			memcpy(buffer + offset, reinterpret_cast<const char*>(&message.x), sizeof(message.x));
			offset += sizeof(message.x);

			memcpy(buffer + offset, reinterpret_cast<const char*>(&message.y), sizeof(message.y));
			offset += sizeof(message.y);
			break;

		case MessageType::StartSpawning:

			memcpy(buffer + offset, reinterpret_cast<const char*>(&message.x), sizeof(message.x));
			offset += sizeof(message.x);

		case MessageType::PlayerLeft:

			memcpy(buffer + offset, reinterpret_cast<const char*>(&message.x), sizeof(message.x));
			offset += sizeof(message.x);


		case MessageType::BallPositionDetail:
			memcpy(buffer + offset, reinterpret_cast<const char*>(&message.x), sizeof(message.x));
			offset += sizeof(message.x);

			memcpy(buffer + offset, reinterpret_cast<const char*>(&message.y), sizeof(message.y));
			offset += sizeof(message.y);

			memcpy(buffer + offset, reinterpret_cast<const char*>(&message.z), sizeof(message.z));
			offset += sizeof(message.z);

			memcpy(buffer + offset, reinterpret_cast<const char*>(&message.id), sizeof(message.id));
			offset += sizeof(message.id);
			break;
			break;

		default:
			return false;
		}

		bytesSent = send(clientSocket, buffer, offset, 0);
		if (bytesSent == SOCKET_ERROR || bytesSent != offset)
		{
			std::cerr << "Failed to send the entire message" << std::endl;
		}
	};

	ThreadManager::GetInstance().AddTask(sendTask, 0x4);

	return true;
}

bool NetworkManager::ReceiveInThread()
{
	m_receiveThread = std::thread(&NetworkManager::ReceiveThreadFunc, this);
	return true;
}

void NetworkManager::ReceiveThreadFunc()
{
	char buffer[buffersize];
	int bytesRead = 0;

	while (true)
	{

		bytesRead = recv(clientSocket, buffer, sizeof(buffer), 0);
		if (bytesRead <= 0)
		{
			if (bytesRead == 0)
			{
				std::cout << "Connection closed by the server.\n";
			}
			else
			{
				std::cout << "Error in recv(): " << WSAGetLastError() << std::endl;

			}
			break;
		}

		Message receivedMessage;
		if (ReceiveMessage(buffer, bytesRead, receivedMessage))
		{
			switch (receivedMessage.messageType)
			{
			case MessageType::Reset:
			{
				World::instance->Reset();
			}
			break;

			case MessageType::PlayerDetailRequest:
			{
				World::instance->UpdatePlayerCount(+1);
				World::instance->SetOpponentBallColor(receivedMessage.content);

				Message generalMsg;
				generalMsg.messageType = MessageType::UpdatedPlayerDetail;
				generalMsg.x = World::instance->GetTotalPlayers();
				Send(generalMsg);

				Message generalMsg1;
				generalMsg1.messageType = MessageType::HostColor;
				generalMsg1.content = World::instance->playerBallColorString;
				Send(generalMsg1);
			}
			break;

			case MessageType::UpdatedPlayerDetail:
				World::instance->UpdatePlayerCount(receivedMessage.x);
				World::instance->startSpawning = true;
				break;

			case MessageType::HostColor:
				World::instance->SetOpponentBallColor(receivedMessage.content);
				break;

			case MessageType::StartSpawning:
				World::instance->ballPerPlayer = receivedMessage.x;
				World::instance->startSpawning = true;
				break;

			case MessageType::BallPositionDetail:

				std::cout << "Received ball position: (" << receivedMessage.x << ", "
					<< receivedMessage.y << ", " << receivedMessage.z << ")\n";

				World::instance->UpdateLocationOfBalls(receivedMessage.id, receivedMessage.x,
					receivedMessage.y, receivedMessage.z);

				break;


			case MessageType::PlayerLeft:

				World::instance->UpdatePlayerCount(-1);

				break;

			default:
				std::cout << "Received an unknown message type.\n";
				break;
			}
		}
		else
		{
			std::cout << "Failed to parse received data.\n";
		}
	}
}

void NetworkManager::CloseConnection()
{
	Message closeconnection;
	closeconnection.messageType = MessageType::PlayerLeft;
	closeconnection.content = "PlayerLeft";
	Send(closeconnection);
}


bool NetworkManager::ReceiveMessage(const char* buffer, int dataSize, Message& message)
{
	if (dataSize < sizeof(message.messageType))
	{
		return false;
	}

	memcpy(&message.messageType, buffer, sizeof(message.messageType));

	buffer += sizeof(message.messageType);
	dataSize -= sizeof(message.messageType);

	switch (message.messageType)
	{
	case MessageType::Reset:
		message.content = std::string(buffer, dataSize);
		break;

	case MessageType::PlayerDetailRequest:

		message.content = std::string(buffer, dataSize);
		break;


	case MessageType::HostColor:

		message.content = std::string(buffer, dataSize);
		break;


	case MessageType::UpdatedPlayerDetail:
		memcpy(&message.x, buffer, sizeof(message.x));
		buffer += sizeof(message.x);
		dataSize -= sizeof(message.x);

		memcpy(&message.y, buffer, sizeof(message.y));
		buffer += sizeof(message.y);
		dataSize -= sizeof(message.y);

		break;


	case MessageType::StartSpawning:
		memcpy(&message.x, buffer, sizeof(message.x));
		buffer += sizeof(message.x);
		dataSize -= sizeof(message.x);

		break;

	case MessageType::BallPositionDetail:

		if (dataSize < sizeof(message.x) + sizeof(message.y) + sizeof(message.z) + sizeof(message.id))
		{
			return false;
		}

		memcpy(&message.x, buffer, sizeof(message.x));
		buffer += sizeof(message.x);
		dataSize -= sizeof(message.x);

		memcpy(&message.y, buffer, sizeof(message.y));
		buffer += sizeof(message.y);
		dataSize -= sizeof(message.y);

		memcpy(&message.z, buffer, sizeof(message.z));
		buffer += sizeof(message.z);
		dataSize -= sizeof(message.z);

		memcpy(&message.id, buffer, sizeof(message.id));
		buffer += sizeof(message.id);
		dataSize -= sizeof(message.id);
		break;

	case MessageType::PlayerLeft:
		message.content = std::string(buffer, dataSize);
		break;

	default:
		return false;
	}

	return true;
}

void NetworkManager::SerializeBallPositions(const std::vector<Message>& ballPositions, char* buffer, int bufferSize)
{

}
