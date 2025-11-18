//MIT License
//
//Copyright (c) [September 7, 2014] [Gergely Zara]
//
//Permission is hereby granted, free of charge, to any person obtaining a copy
//of this software and associated documentation files (the "Software"), to deal
//in the Software without restriction, including without limitation the rights
//to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
//copies of the Software, and to permit persons to whom the Software is
//furnished to do so, subject to the following conditions:
//
//The above copyright notice and this permission notice shall be included in all
//copies or substantial portions of the Software.
//
//THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
//IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
//FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
//AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
//LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
//OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
//SOFTWARE.

//char CopyRight[256] = "Copyright (C) [September 7, 2014] [Gergely Zara] - All Rights Reserved \n";
char Version[256] = "Version: 0.0.2 \n";
wchar_t SoftwareName[256] = L"MH Klapka György 1. Páncélosdandár - G7 - Tesztelõ Szoftver \n";

#define _WINSOCK_DEPRECATED_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#pragma warning(disable:4996)

//#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
//#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
//#endif

//#include <windows.h>  // For Sleep()
#include <winsock2.h>
#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include <process.h>  // For _beginthreadex and _endthreadex
#include <iphlpapi.h>  // For getting local IP

#include "n_package.h"
#include "s_test.h"

#include "LA_WEBSERVER.cpp"

#define MAX_CLIENTS 32
typedef struct
{
    SOCKET   Socket;
    char     Name[1024];
	char     Unit[1024];
	float    Score;
	char     Rank[1024];
	//CRITICAL_SECTION clientMutex;
}client_info; 
static client_info Clients[MAX_CLIENTS];
static client_info ClientsReadBuffer[8192]; // SYNC OBJ (!!!)
static volatile uint32_t SyncClientWrite = 0;

#include "LA_IO.h"

#pragma comment(lib, "ws2_32.lib")  // Link with ws2_32.lib
#pragma comment(lib, "iphlpapi.lib") // Link with iphlpapi.lib

#define PORT 8080

#define BUFFER_SIZE 10000

#define BROADCAST_PORT 8081  // Port for UDP broadcast

static uint8_t Running = 1; // general
static WSADATA wsaData;

static SOCKET ServerSocket; // server
static struct sockaddr_in ServerAddr;

//static unsigned int TeacherID = 255;
static unsigned int ClientCount = 0; // client
static struct sockaddr_in clientAddr;
static int addrLen = sizeof(clientAddr);

time_t TimeTestStart = time(NULL);
struct tm TMTestStart = *localtime(&TimeTestStart);
time_t TimeTestEnd = time(NULL);
struct tm TMTestEnd = *localtime(&TimeTestEnd);

static HANDLE ClientThreads[MAX_CLIENTS];
static CRITICAL_SECTION clientMutex;

static test_sheet TestSheet;
static void* TxtBuffer;
static char MsgBuffer[10000];
static char MsgToServer[10000];
static char MsgFromServer[10000];

// server side buffers are not global coz of client handling and broadcast handling,
// SERVER buffer can be global, client buffers should be client local.., or, might be cleaner if they took from a client buffer pool...

static WINDOWPLACEMENT g_wpPrev = { sizeof(g_wpPrev) }; // for full screen

//----------------------------------------------------------------Test sheet

void InitTestSheet(uint16_t size)
{
	TestSheet.size = size;
	//TestSheet.index = 0;
	TestSheet.exercises = (char**)malloc(sizeof(char*) * size);
	TestSheet.keys = (char**)malloc(sizeof(char*) * size);
	TestSheet.number_of_answers = (uint16_t*)malloc(sizeof(uint16_t) * size);
}

void InitExercises()
{
	size_t DataSize = 0;
	size_t ExerciseStringSize = 0;
	TxtBuffer = nullptr;
	ReadFileIntoBuffer(&TxtBuffer, "Assets/test.txt", &DataSize);

	for(int i = 0; i < TestSheet.size; i++)
	{
		//char* ExerciseHeader = nullptr;
		TestSheet.exercises[i] = nullptr;
		TestSheet.keys[i] = nullptr;
		TestSheet.number_of_answers[i] = 0;

		unsigned int key_start = 48 + i; // uint to char
		char* key_s_ptr = (char*)&key_start;

		unsigned int key_end = 48 + i + 1; // uint to char
		char* key_e_ptr = (char*)&key_end;

		LoadExerciseFromTestBuffer(
			TxtBuffer, 
			DataSize, 
			strcat( key_s_ptr, ":"), // u can use good old -48 from char byte val 
			strcat( key_e_ptr, ":"),
			&ExerciseStringSize, 
			//&ExerciseHeader
			&TestSheet.exercises[i],
			&TestSheet.keys[i],
			&TestSheet.number_of_answers[i] // valtogatjuk a start es end keywordoket sokszor megyünk be ide
		);
	}
}

void TestAssess( 
	char* key, 
	char* answers, 
	unsigned int answer_count,
	unsigned int client_index 
) 
{ // this cannot be static
	for(unsigned int i = 0; i < answer_count; i++)
	{
		if( tolower(key[i]) == tolower(answers[i]) ) // NOT USING KEYBUFFER
		{
			Clients[client_index].Score ++;
		}
	}
}

//---------------------------------------------------------------------------Console setup

// toggle zoom values for logo too

void ToggleFullscreenConsole() 
{
    // Simulate pressing Alt+Enter
    INPUT inputs[4] = {};
    inputs[0].type = INPUT_KEYBOARD; // Press Alt
    inputs[0].ki.wVk = VK_MENU;
    inputs[1].type = INPUT_KEYBOARD; // Press Enter
    inputs[1].ki.wVk = VK_RETURN;
    inputs[2].type = INPUT_KEYBOARD; // Release Enter
    inputs[2].ki.wVk = VK_RETURN;
    inputs[2].ki.dwFlags = KEYEVENTF_KEYUP;
    inputs[3].type = INPUT_KEYBOARD; // Release Alt
    inputs[3].ki.wVk = VK_MENU;
    inputs[3].ki.dwFlags = KEYEVENTF_KEYUP;

    SendInput(4, inputs, sizeof(INPUT));
}

//---------------------------------------------------------------------------

void MessageToID(const char* message, size_t length, uint32_t ClientID)
{
    //EnterCriticalSection(&clientMutex);
    send(Clients[ClientID].Socket, message, length, 0);
    //LeaveCriticalSection(&clientMutex);
}

unsigned __stdcall handleClient(void* arg)
{ // for all clients one instance, recv(), then can decide to broadcast or maybe send msg back to client
	//
	//--------------------------------------------------------------------------CLIENT HANDSHAKE WITH SERVER
	//
    unsigned int ClientID = (unsigned int)arg; // Get ClientID

	//init client
    SOCKET clientSocket = Clients[ClientID].Socket; // Init Socket
	Clients[ClientID].Score = 0;
	strcpy(Clients[ClientID].Name, "In"); // in means initialized
	strcpy(Clients[ClientID].Unit, "In");
	strcpy(Clients[ClientID].Rank, "In");

    //char clientBuffer[BUFFER_SIZE]; // Init Client Buffer
    int bytesReceived = 0; // Init bytesRecvd

	printf("Client connected.\n");

	//--------------------------------------------------------------------------HANDSHAKES

	// server oversees both send and receive, think of p2p

	//
	// ITT küldd el a kliensnek a már létezõ tesztedet a kulcsok nélkül, a kliens azt fogadja, 
	// és válaszokkal küldi vissza, majd az idõt is jegyezd fel
	//

	//CLIENT_HANDSHAKE_LABEL_TEST_HEADER_0
	MessageToID( 
		(char*)TestSheet.number_of_answers, 
		sizeof(uint16_t) * TestSheet.size, 
		ClientID
	);

	//uint32_t TestTextSize = 0;
	//for(int i = 0; i < TestSheet.size; i++)
	//{
	//	TestTextSize += strlen(TestSheet.exercises[i]) * sizeof(char);
	//	TestTextSize += strlen(TestSheet.keys[i]) * sizeof(char);
	//}
	//MessageToID( 
	//	(char*)&TestSheet, 
	//	sizeof(uint16_t) +                   //
	//	sizeof(uint16_t) * TestSheet.size +  //
    //    TestTextSize,
	//	ClientID
	//);

	////CLIENT_SEND_LABEL_1
    //bytesReceived = recv( // recv appends
	//	Clients[ClientID].Socket, MsgBuffer, sizeof(MsgBuffer) - 1, 0); // client id is client name in reality
	//// CLIENT_RECV_LABEL_1
	//memcpy( Clients[ClientID].Name, MsgFromServer, bytesReceived );
	//MessageToID( (char*)&Clients[ClientID].Name, bytesReceived, ClientID); // itt el is kell kuldenunk vissza csatlakozott kliensnek egy kezfogassal az ID jet.

	bytesReceived = recv(Clients[ClientID].Socket, MsgBuffer, sizeof(MsgBuffer) - 1, 0);
	if (bytesReceived > 0) 
	{
		// Ensure null termination
		MsgBuffer[bytesReceived] = '\0';

		// Copy into the client's name
		memcpy(Clients[ClientID].Name, MsgBuffer, bytesReceived + 1); // +1 to include '\0'
	}
	MessageToID( (char*)&Clients[ClientID].Name, bytesReceived, ClientID);

	// CLIENT_SEND_LABEL_1.5 //!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
    bytesReceived = recv( // recv appends
		Clients[ClientID].Socket, Clients[ClientID].Rank, sizeof(Clients[ClientID].Rank) - 1, 0); // client id is client name in reality
	// CLIENT_RECV_LABEL_1.5
	MessageToID(Clients[ClientID].Rank, bytesReceived, ClientID); // itt el is kell kuldenunk vissza csatlakozott kliensnek egy kezfogassal az ID jet.

	// CLIENT_SEND_LABEL_2
    bytesReceived = recv( // recv appends
		Clients[ClientID].Socket, Clients[ClientID].Unit, sizeof(Clients[ClientID].Name) - 1, 0); // client id is client name in reality
	// CLIENT_RECV_LABEL_2
	MessageToID(Clients[ClientID].Unit, bytesReceived, ClientID); // itt el is kell kuldenunk vissza csatlakozott kliensnek egy kezfogassal az ID jet.

	printf("Client ID: %d\n", ClientID);
	printf("Client NAME: %s\n", Clients[ClientID].Name);
	//wprintf(L"Client NAME: %ls\n", Clients[ClientID].Name);

	//!!!!!!!! how ot write
	//WriteConsoleW(GetStdHandle(STD_OUTPUT_HANDLE), Clients[ClientID].Name, wcslen(Clients[ClientID].Name), NULL, NULL); // DEBUG // !!!!!!!
	printf("Client UNIT: %s\n", Clients[ClientID].Unit);
	//wprintf(L"Client UNIT: %ls\n", Clients[ClientID].Unit);

	// CLIENT_SEND_LABEL_3
    bytesReceived = recv( // recv appends
		Clients[ClientID].Socket, MsgBuffer, sizeof(MsgBuffer) - 1, 0); // 
	// CLIENT_RECV_LABEL_3
	MessageToID(TestSheet.exercises[0], strlen(TestSheet.exercises[0]) + 1, ClientID ); // 

	// CLIENT_SEND_LABEL_4
    bytesReceived = recv( // 
		Clients[ClientID].Socket, MsgBuffer, sizeof(MsgBuffer) - 1, 0); // 
	// CLIENT_RECV_LABEL_4
	MessageToID(TestSheet.exercises[1], strlen(TestSheet.exercises[1]) + 1, ClientID ); // 
	// a feladatoknal mar van munka a kliensekkel a szervernek

	int ind;
	for(ind = 0; ind < 3; ind++) // 4? ah come up with something more simple
	{
		// CLIENT_SEND_LABEL_5
		bytesReceived = recv( // 1. feladat valaszai
			Clients[ClientID].Socket, MsgBuffer, sizeof(MsgBuffer) - 1, 0); // 

		TestAssess(
			TestSheet.keys[ind + 1], 
			MsgBuffer, 
			TestSheet.number_of_answers[ind + 1],
			ClientID
		);

		// CLIENT_RECV_LABEL_5
		MessageToID(TestSheet.exercises[ind+2], strlen(TestSheet.exercises[ind+2]) + 1, ClientID ); // last index 1 n 2 
	}

	//LAST_MSG_LABEL we are not getting stuff from client anymore
	bytesReceived = recv( // 1. feladat valaszai
			Clients[ClientID].Socket, MsgBuffer, sizeof(MsgBuffer) - 1, 0); // 

	TestAssess(
		TestSheet.keys[ind + 1], 
		MsgBuffer, 
		TestSheet.number_of_answers[ind + 1],
		ClientID
	);
	// NO SEND LABEL ANYMORE

//EnterCriticalSection(&clientMutex);

	float MaxPoints = 0;
	for(int i = 1; i < TestSheet.size; i++)
		MaxPoints += TestSheet.number_of_answers[i];

	//printf("%.6f\n",Clients[ClientID].Score);
	//printf("%.6f\n", MaxPoints);

	Clients[ClientID].Score = Clients[ClientID].Score / MaxPoints * 100;

	MessageToID( (char*)&Clients[ClientID].Score, sizeof(uint32_t), ClientID );

	printf("%.6f\n",Clients[ClientID].Score);
	printf("%s\n",Clients[ClientID].Name);

	//for(int j = 0; j < 40000000; j++) // 4ghz around 1 sec wait for clients t owrite data
	//	if(SyncClientWrite == 0) 
	//	{
	//		SyncClientWrite = 1;
	//		break;
	//	}
	//	else Sleep(10);

EnterCriticalSection(&clientMutex);

	int ClientsInFile = read_clients_from_file("Assets/Result.txt", ClientsReadBuffer, 100); // max clients

	ClientsReadBuffer[ClientsInFile++] = Clients[ClientID]; // add this client

	//qsort(ClientsReadBuffer, ClientsInFile, sizeof(client_info), compare_clients);

    write_sorted_clients_to_file("Assets/Result.txt", ClientsReadBuffer, ClientsInFile);

//LeaveCriticalSection(&clientMutex);

//SyncClientWrite = 0;

	//TIME
	//printf(
	//	"now: %d-%02d-%02d %02d:%02d:%02d\n", 
	//	TMTestEnd.tm_year + 1900, 
	//	TMTestEnd.tm_mon + 1, 
	//	TMTestEnd.tm_mday, 
	//	TMTestEnd.tm_hour, 
	//	TMTestEnd.tm_min, 
	//	TMTestEnd.tm_sec
	//);

	//!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

	// RECIVE LAST MESSAGE LABEL, SEND BACK RESULT

	//--- maybe we dont evne need an update loop for this

	//while (Running)
	//{
	//	bytesReceived = recv(clientSocket, clientBuffer, sizeof(clientBuffer) - 1, 0); // ez a sizeof client vuffer ne maz igazi...
	//
	//	if (bytesReceived > 0)
	//	{
	//		clientBuffer[bytesReceived] = '\0';  // Null-terminate the received data
	//		printf("Client: %s\n", clientBuffer);
	//
	//		// itt ki tudod szedni kine kakarta kuldeni, de egyelore eleg a kliensnek maganak visszakuldeni az uj feladatot.
	//		broadcastMessage(clientBuffer, bytesReceived);
	//	}
	//	else if (bytesReceived == 0)
	//	{
	//		printf("Client disconnected.\n");
	//		break;
	//	}
	//	else
	//	{
	//		printf("recv failed. Error Code: %d\n", WSAGetLastError());
	//		break;
	//	}
	//}

	// Cleanup: Close the socket and mark client as disconnected
//EnterCriticalSection(&clientMutex); // !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
    
    closesocket(clientSocket);  // Close only the current client's socket
    Clients[ClientID].Socket = INVALID_SOCKET; // Mark as disconnected
	Clients[ClientID].Score = 0; // important!!

LeaveCriticalSection(&clientMutex);

//SyncClientWrite = 0;

    printf("Client ID %d disconnected.\n", ClientID);

    _endthreadex(0);
    return 0;

    //// Cleanup
    //EnterCriticalSection(&clientMutex);
    //closesocket(clientSocket);
    //for (uint8_t i = 0; i < ClientCount; i++)
    //{
    //    if (Clients[i].Socket == clientSocket)
    //    {
    //        ClientCount--;
    //        Clients[i].Socket = Clients[ClientCount].Socket;
    //        break;
    //    }
    //}
    //LeaveCriticalSection(&clientMutex);

    //_endthreadex(0);
    //return 0;
}

void acceptConnections()
{
    while (Running)
    {
        SOCKET clientSocket = accept(ServerSocket, (struct sockaddr*)&clientAddr, &addrLen);
        if (clientSocket == INVALID_SOCKET)
        {
            printf("Accept failed. Error Code: %d\n", WSAGetLastError());
            continue;
        }

EnterCriticalSection(&clientMutex);

        if (ClientCount < MAX_CLIENTS)
        {
            Clients[ClientCount].Socket = clientSocket;

            HANDLE threadHandle = (HANDLE)_beginthreadex(NULL, 0, handleClient, (void*)ClientCount, 0, NULL);
            if (threadHandle != NULL)
            {
                ClientThreads[ClientCount] = threadHandle;
            }
            printf("Connection accepted.\n");
            ClientCount++;
        }
        else
        {
            printf("Maximum clients reached.\n");
            closesocket(clientSocket);
        }

LeaveCriticalSection(&clientMutex);
    }
}

unsigned __stdcall udpBroadcastListener(void* arg)
{
	(void)arg; // unused but mandatory param

    SOCKET udpSocket;
    struct sockaddr_in udpServerAddr, udpClientAddr;
    int clientAddrLen = sizeof(udpClientAddr);

	// GET these up on top clear them up make sure you see all buffers at once, its okay if thesre global..
    char udpBuffer[BUFFER_SIZE] = { 0 };

    udpSocket = socket(AF_INET, SOCK_DGRAM, 0);
    if (udpSocket == INVALID_SOCKET)
    {
        printf("UDP socket creation failed. Error Code: %d\n", WSAGetLastError());
        return 1;
    }

    udpServerAddr.sin_family = AF_INET;
    udpServerAddr.sin_port = htons(BROADCAST_PORT);
    udpServerAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(udpSocket, (struct sockaddr*)&udpServerAddr, sizeof(udpServerAddr)) == SOCKET_ERROR)
    {
        printf("UDP bind failed. Error Code: %d\n", WSAGetLastError());
        closesocket(udpSocket);
        return 1;
    }

    while (Running)
    {
        int bytesReceived = recvfrom(udpSocket, udpBuffer, BUFFER_SIZE, 0, (struct sockaddr*)&udpClientAddr, &clientAddrLen);
        if (bytesReceived > 0)
        {
            udpBuffer[bytesReceived] = '\0';
            printf("Received UDP broadcast request: %s\n", udpBuffer);

            // Respond with the server's address
            const char* response = "SERVER_FOUND";
            sendto(udpSocket, response, strlen(response), 0, (struct sockaddr*)&udpClientAddr, clientAddrLen);
        }
    }

    closesocket(udpSocket);
    return 0;
}

//int main()
//{
//	//-------------------------------------------------------------------------Console setup
//
//	//SetConsoleOutputCP(1250); // latin2
//	SetConsoleCP(CP_UTF8);
//	SetConsoleOutputCP(CP_UTF8); // arvizturo tukorfurogep
//
//	//ToggleFullscreenConsole();
//	WORD  wAttributes = FOREGROUND_GREEN | FOREGROUND_INTENSITY;
//	SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), wAttributes);  // Set green text
//	WriteConsoleW(GetStdHandle(STD_OUTPUT_HANDLE), SoftwareName, wcslen(SoftwareName), NULL, NULL);
//	//printf(CopyRight);
//	printf("Szerver \n");
//	printf(Version);
//
//	//----------------------------------------------------------------------------------------Test
//	InitTestSheet(5); // 4 exercises for a start + intro // init test sheet and exercises
//	InitExercises(); // IO stuff
//
//	//printf("%d\n", TestSheet.number_of_answers[0]);
//	//printf("%d\n", TestSheet.number_of_answers[1]);
//	//printf("%d\n", TestSheet.number_of_answers[2]);
//	//printf("%d\n", TestSheet.number_of_answers[3]);
//	//printf("%d\n", TestSheet.number_of_answers[4]);
//
//	free(TxtBuffer);
//
//	//-------------------------------------------------------------------------------Server Start
//
//    // Initialize Winsock
//    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
//    {
//        printf("WSAStartup failed. Error Code: %d\n", WSAGetLastError());
//        return 1;
//    }
//
//    ServerSocket = socket(AF_INET, SOCK_STREAM, 0);  // Create TCP socket
//    if (ServerSocket == INVALID_SOCKET)
//    {
//        printf("Socket creation failed. Error Code: %d\n", WSAGetLastError());
//        WSACleanup();
//        return 1;
//    }
//
//    ServerAddr.sin_family = AF_INET; // Prepare the sockaddr_in structure
//    ServerAddr.sin_addr.s_addr = INADDR_ANY;
//    ServerAddr.sin_port = htons(PORT);
//
//    if (bind(ServerSocket, (struct sockaddr*)&ServerAddr, sizeof(ServerAddr)) == SOCKET_ERROR) // Bind winsock
//    {
//        printf("Bind failed. Error Code: %d\n", WSAGetLastError());
//        closesocket(ServerSocket);
//        WSACleanup();
//        return 1;
//    }
//
//    if (listen(ServerSocket, MAX_CLIENTS) == SOCKET_ERROR) // Start listening for connections
//    {
//        printf("Listen failed. Error Code: %d\n", WSAGetLastError());
//        closesocket(ServerSocket);
//        WSACleanup();
//        return 1;
//    }
//
//    InitializeCriticalSection(&clientMutex);
//
//    HANDLE udpThread = (HANDLE)_beginthreadex(NULL, 0, udpBroadcastListener, NULL, 0, NULL); // Start UDP broadcast listener
//    HANDLE acceptThread = (HANDLE)_beginthreadex( // user datagram protocol
//		NULL, 0, (_beginthreadex_proc_type)acceptConnections, NULL, 0, NULL); // Start accepting TCP connections
//
//	printf(
//		"now: %d-%02d-%02d %02d:%02d:%02d\n", 
//		TMTestStart.tm_year + 1900, 
//		TMTestStart.tm_mon + 1, 
//		TMTestStart.tm_mday, 
//		TMTestStart.tm_hour, 
//		TMTestStart.tm_min, 
//		TMTestStart.tm_sec
//	);
//
//    WaitForSingleObject(acceptThread, INFINITE); // tcp conn accept thread
//    WaitForSingleObject(udpThread, INFINITE); // udp broadcast listener thread
//
//    //-------------------------------------------------------------------------------Cleanup
//
//    DeleteCriticalSection(&clientMutex);
//    closesocket(ServerSocket);
//    WSACleanup();
//
//    return 0;
//}

int main() {
    WSADATA wsa;
    SOCKET s, new_socket;
    struct sockaddr_in server, client;
    int c = sizeof(struct sockaddr_in);

    WSAStartup(MAKEWORD(2,2), &wsa);
    s = socket(AF_INET, SOCK_STREAM, 0);
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);
    bind(s, (struct sockaddr*)&server, sizeof(server));
    listen(s, 3);
    printf("Server listening on port %d\n", PORT);

    while ((new_socket = accept(s, (struct sockaddr *)&client, &c)) != INVALID_SOCKET) {
        char buffer[2048] = {0};
        recv(new_socket, buffer, sizeof(buffer), 0);
        if (strstr(buffer, "Upgrade: websocket")) {
            perform_handshake(new_socket, buffer);
            while (1) {
                char recv_buf[2048] = {0}, out[2048] = {0};
                int out_len;
                int r = recv(new_socket, recv_buf, sizeof(recv_buf), 0);
                if (r <= 0) break;
                parse_frame(recv_buf, r, out, &out_len);
                out[out_len] = 0;
                printf("Client says: %s\n", out);
                char frame[2048];
                int frame_len;
                build_frame(out, frame, &frame_len);
                send(new_socket, frame, frame_len, 0);
            }
        }
        closesocket(new_socket);
    }

    WSACleanup();
    return 0;
}
