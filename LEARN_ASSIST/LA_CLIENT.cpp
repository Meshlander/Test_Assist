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
char Version[256] = "Version: 0.0.1 \n";
wchar_t SoftwareName[256] = L"MH Klapka György 1. Páncélosdandár - G7 - Tesztelõ Szoftver \n";

#define _WINSOCK_DEPRECATED_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#pragma warning(disable:4996)

#include <windows.h>
//#include <winsock2.h>
#include <stdio.h>
#include <time.h> // for getting date and time
#include <stdint.h>
#include <process.h>  // For _beginthreadex and _endthreadex

#include "n_package.h"
#include "art_ascii.h"
#include "s_test.h"

#pragma comment(lib, "ws2_32.lib")  // Link with ws2_32.lib

#define BROADCAST_PORT 8081
#define TCP_PORT 8080
//#define BUFFER_SIZE 65536

static uint8_t Running = 1;
static WSADATA wsaData;
static SOCKET clientSocket;
static struct sockaddr_in serverAddr;

// make test object
static volatile uint32_t SyncFlag = 0;
static volatile uint32_t bytesReceived = 0;
// do same with personal data, so you can send it in one "header"

static test_sheet TestSheetClient;
//uint32_t ThisClientID; // id_client // this code is per client
uint32_t id_this;
uint32_t id_recv; // id_sender

//static char buffer[BUFFER_SIZE] = { 0 }; // this is the receive message buffer, give better names

//test_sheet TestSheet;

//void* TxtBuffer; //[65536]; // TEXT buffer

static char MsgBuffer[10000];
static char MsgToServer[10000];
static char MsgFromServer[10000];

static uint8_t* test_num_of_answers;

//static char ClientName[1024];
static char ClientName[1024];
static char Rank[1024];
static char UnitName[1024];

static volatile HANDLE hConsoleOutput; // console output handle

//--------------------------------------------------------------Learning Assistant

uint32_t SwapEndianness(uint32_t value) // due to ntetworkign standards
{
    return ((value >> 24) & 0xFF) | // Move byte 3 to byte 0
           ((value >> 8)  & 0xFF00) | // Move byte 2 to byte 1
           ((value << 8)  & 0xFF0000) | // Move byte 1 to byte 2
           ((value << 24) & 0xFF000000); // Move byte 0 to byte 3
}

//-------------------------------------------------------CONSOLE STUFF

void ToggleFullscreenConsole() 
{
	HWND hwndConsole = GetConsoleWindow();
    if (!hwndConsole) return;  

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

	// Ensure the console stays in focus
    Sleep(100); // Allow some time for fullscreen to apply
    SetForegroundWindow(hwndConsole);
    SetWindowPos(hwndConsole, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
}

//-------------------------------------------------------------------------------Networking RECEIVE MESSAGES

void AnimateTank()
{
	int start_row = 5;  // Starting row position // y
    int start_col = 40;  // Starting column position // x
	
	for(int i = 0; i < 40; i++)
	{
		for (int j = 0; j < 13; j++) 
		{
			printf("\033[%d;%dH", start_row + j, start_col - i);
			printf("%s", t32[j]); 
			//Sleep(100);  // Optional delay to create a simple animation effect
		}
		if(i > 25)
			Sleep(30 + (i - 25) * ( i/2 ) );
		else
			Sleep(30);
	}
}

DWORD WINAPI AnimateTankThread(LPVOID lpParam) 
{
	(void)lpParam; // to disable warning not used param
    AnimateTank();  // Just runs once (or completes its own loop)
    return 0;
}

DWORD WINAPI BlockAltTabThread(LPVOID lpParam)
{
	(void)lpParam;

	HWND hwndConsole = GetConsoleWindow();
    
    if (!hwndConsole) {
        printf("Console window not found!\n");
        return 1;
    }

    //printf("Monitoring window focus...\n");

    while (1) {
        HWND hwndForeground = GetForegroundWindow();

        if (hwndForeground != hwndConsole) {
            //printf("Warning: Console lost focus!\n");
            // Optional: Force the console back into focus
            SetForegroundWindow(hwndConsole);
        }

        Sleep(1000); // Check every 500ms to reduce CPU usage
    }
}

DWORD WINAPI CountdownThread(LPVOID lpParam)
{
	(void)lpParam;

	// Get the console handle
    //HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);

    // Get the current cursor position
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    //GetConsoleScreenBufferInfo(hConsoleOutput, &csbi);
    COORD originalPosition;// = csbi.dwCursorPosition;

	int TotalMinutes = (2 * 60) + 0; // hours + minutes
    while (TotalMinutes > 0) 
	{
		GetConsoleScreenBufferInfo(hConsoleOutput, &csbi);
		originalPosition = csbi.dwCursorPosition;
		printf("\033[%d;%dH", 45, 100); // y x
        printf("%02d:%02d", TotalMinutes / 60, TotalMinutes % 60); // /r slapped like \r%02d
		SetConsoleCursorPosition(hConsoleOutput, originalPosition);
        fflush(stdout);

        Sleep(60000); // Wait 1 minute 60000
        TotalMinutes--;
    }
    printf("\nTime's up!\n");
	return 0;
}

void InitTestSheetClient(uint16_t size)
{
	TestSheetClient.size = size; // size has to be sent first in handshake, THEN HEADER FILE
	//TestSheetClient.index = 0;
	TestSheetClient.exercises = (char**)malloc(sizeof(char*) * size);
	TestSheetClient.keys = (char**)malloc(sizeof(char*) * size);
	TestSheetClient.number_of_answers = (uint16_t*)malloc(sizeof(uint16_t) * size);
}

void ClientSendLabel(char* MsgToSend)
{
	fgets(MsgToSend, sizeof(MsgToSend), stdin);
	if(strlen(MsgToSend) - 1 < 2 || strlen(MsgToSend) + 1 > 128) // -1 / +1 to account for null terminator.
	{
		printf("\033[A\033[K"); // Move up one line and clear it.
		ClientSendLabel(MsgToSend); // Incorrect string length; go back.
		return; // Eliminating implicit recursion occuring with the use of labels.
	}

	size_t len = strlen(MsgToSend); // Remove trailing newline safely.
	if (len > 0 && MsgToSend[len - 1] == '\n')
	{
		MsgToSend[len - 1] = '\0'; // Replace with null terminator.
		len--; // Adjust length
	}
	send(clientSocket, MsgToSend, len, 0);
	//return; // Implicit return.
}

unsigned __stdcall ReceiveMessages(void* arg)
{
	(void)arg; // arg not used

	//------------------------------------------------------------------------HANDSHAKES

	// itt a threadeknek ha ninc while loop várniuk kell egymásra

	wchar_t* TxtBuffer = (wchar_t*)malloc(sizeof(wchar_t) * 256); // SIZE

	// here SEND THE WHOLE TEST but THE KEYS
	// CLIENT_RECV_HEADER_LABEL_0
	bytesReceived = recv(clientSocket, MsgFromServer, sizeof(MsgFromServer), 0); // no -1 coz no need to DEL \n!!!
	memcpy( TestSheetClient.number_of_answers, MsgFromServer, bytesReceived);
	//memcpy( &TestSheetClient, MsgFromServer, bytesReceived);

	//printf("%d\n", bytesReceived);
	//printf("%d\n", TestSheetClient.size);
	//printf("%c\n", TestSheetClient.exercises[0]); // NEM JO MERT AZ CSAK EGY POINTER...

	//printf("%d\n", TestSheetClient.number_of_answers[0]); // not safe if server does not fill in its illegla mem
	//printf("%d\n", TestSheetClient.number_of_answers[1]);
	//printf("%d\n", TestSheetClient.number_of_answers[2]);
	//printf("%d\n", TestSheetClient.number_of_answers[3]);
	//printf("%d\n", TestSheetClient.number_of_answers[4]);

	// CLIENT_RECV_LABEL_1
	bytesReceived = recv(clientSocket, MsgFromServer, sizeof(MsgFromServer) - 1, 0); // -1 coz null term string and \n! is deld
	//ThisClientID = (uint32_t)MsgFromServer;
	wcscpy(TxtBuffer, L"Alegységének nevét: \n");
	//WriteConsoleW(GetStdHandle(STD_OUTPUT_HANDLE), TxtBuffer, wcslen(TxtBuffer), NULL, NULL); // !!!!
	WriteConsoleW(hConsoleOutput, TxtBuffer, wcslen(TxtBuffer), NULL, NULL);
	
	// CLIENT_RECV_LABEL_1.5 // !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	bytesReceived = recv(clientSocket, MsgFromServer, sizeof(MsgFromServer) - 1, 0); // -1 coz null term string and \n! is deld
	wcscpy(TxtBuffer, L"Rendfokozatát: \n");
	//WriteConsoleW(GetStdHandle(STD_OUTPUT_HANDLE), TxtBuffer, wcslen(TxtBuffer), NULL, NULL); // !!!!
	WriteConsoleW(hConsoleOutput, TxtBuffer, wcslen(TxtBuffer), NULL, NULL);

	// CLIENT_RECV_LABEL_2
	bytesReceived = recv(clientSocket, MsgFromServer, sizeof(MsgFromServer) - 1, 0);
	//printf("Unit Name: %s\n", MsgFromServer);

	// CLIENT_RECV_LABEL_5 //ex 2
	for(int i = 0; i < 5; i++) // 6th is gettign result
	{
		bytesReceived = recv(clientSocket, MsgFromServer, sizeof(MsgFromServer) - 1, 0);
		system("cls");
		printf("%s\n", MsgFromServer); // Display page 3.
		SyncFlag = 1;
	}

	bytesReceived = recv(clientSocket, MsgFromServer, sizeof(MsgFromServer) - 1, 0);
	//uint32_t receivedScore; // safe solution
    //memcpy(&receivedScore, MsgFromServer, sizeof(uint32_t));

	system("cls");
	//printf("%d\n", receivedScore);
	const wchar_t Result[] = L"Eredmény százalékban megadva: ";
	//WriteConsoleW(GetStdHandle(STD_OUTPUT_HANDLE), Result, (DWORD)wcslen(Result), NULL, NULL);
	WriteConsoleW(hConsoleOutput, Result, (DWORD)wcslen(Result), NULL, NULL);
	printf("%.6f%%\n", *(float*)MsgFromServer); // score

	//exit

	//bytesReceived = 0;
	//while (Running) // Main Client loop, below is loop init
    //{
    //    // Receive data from the server
    //    bytesReceived = recv(clientSocket, MsgFromServer, sizeof(MsgFromServer) - 1, 0);
    //    if (bytesReceived > 0)
    //    {
	//		//
	//		// receive loop must be running anyway
	//		//
	//		printf("Msg from server: %s\n", MsgFromServer);
    //    }
    //    else if (bytesReceived == 0)
    //    {
    //        printf("Server disconnected.\n");
    //        Running = 0;
    //        break;
    //    }
    //    else
    //    {
    //        printf("recv failed. Error Code: %d\n", WSAGetLastError());
    //        Running = 0;
    //        break;
    //    }
    //}

    _endthreadex(0);
    return 0;
}

int FindServer(char* serverIp)
{
    SOCKET udpSocket;
    struct sockaddr_in udpClientAddr, udpServerAddr;
    int udpServerAddrLen = sizeof(udpServerAddr);
    char udpBuffer[10000] = "DISCOVER_SERVER"; // 10000 helyett ja visszavezetheted a buffer_size ot talan // !!!!!!!!! 10000 magic num

    udpSocket = socket(AF_INET, SOCK_DGRAM, 0);
    if (udpSocket == INVALID_SOCKET)
    {
        printf("UDP socket creation failed. Error Code: %d\n", WSAGetLastError());
        return -1;
    }

    // Setup broadcast address
    udpClientAddr.sin_family = AF_INET;
    udpClientAddr.sin_addr.s_addr = inet_addr("255.255.255.255");  // Broadcast address
    udpClientAddr.sin_port = htons(BROADCAST_PORT);

    // Enable broadcast option
    BOOL broadcast = TRUE;
label_connect:
    setsockopt(udpSocket, SOL_SOCKET, SO_BROADCAST, (char*)&broadcast, sizeof(broadcast));

	// Set receive timeout (3 seconds)
    DWORD timeout = 5000;  // Timeout in milliseconds
    setsockopt(udpSocket, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(timeout));

    // Send broadcast message
    sendto(udpSocket, udpBuffer, strlen(udpBuffer), 0, (struct sockaddr*)&udpClientAddr, sizeof(udpClientAddr));

    // Wait for server response
    if (recvfrom(udpSocket, udpBuffer, 10000, 0, (struct sockaddr*)&udpServerAddr, &udpServerAddrLen) > 0) // !!!!!!!!!!!!!!!!! 10000
    {
        strcpy(serverIp, inet_ntoa(udpServerAddr.sin_addr));
		printf("\n");
		//printf("\n");
        printf("Server found at: %s\n", serverIp);
        closesocket(udpSocket);
        return 0;
    }
	else
	{
		printf("\n");
		printf("Server not found \n");
		printf("Retrying... \n");
		goto label_connect;
	}

    //closesocket(udpSocket); // this could go to else..
    //return -1;
}

int main()
{
	hConsoleOutput = GetStdHandle(STD_OUTPUT_HANDLE); // get consoel handle only once
	SetConsoleCP(CP_UTF8);
	SetConsoleOutputCP(CP_UTF8); // arvizturo tukorfurogep
	//SetConsoleOutputCP(1250); // latin2 -> latin1 is ascii

	ToggleFullscreenConsole(); // !!!
	WORD  wAttributes = FOREGROUND_GREEN | FOREGROUND_RED | FOREGROUND_INTENSITY;

	HANDLE TimerThread = CreateThread(NULL, 0, CountdownThread, NULL, 0, NULL);
    if (TimerThread == NULL) 
	{
        printf("Failed to create alttab thread.\n");
        WSACleanup();
        return 1;
    }
	Sleep(0);

	//SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), wAttributes);  // Set green text
	//WriteConsoleW(GetStdHandle(STD_OUTPUT_HANDLE), SoftwareName, wcslen(SoftwareName), NULL, NULL);
	SetConsoleTextAttribute(hConsoleOutput, wAttributes);  // Set green text
	WriteConsoleW(hConsoleOutput, SoftwareName, wcslen(SoftwareName), NULL, NULL);
	//printf(CopyRight);
	printf("Kliens \n");
	printf(Version);
	//printf("\n ******************************************************** \n\n");

	HANDLE AnimationThread = CreateThread(NULL, 0, AnimateTankThread, NULL, 0, NULL);
    if (AnimationThread == NULL) 
	{
        printf("Failed to create animation thread.\n");
        WSACleanup();
        return 1;
    }
	Sleep(0);

	//HANDLE AltTabThread = CreateThread(NULL, 0, BlockAltTabThread, NULL, 0, NULL);
    //if (AltTabThread == NULL) 
	//{
    //    printf("Failed to create alttab thread.\n");
    //    WSACleanup();
    //    return 1;
    //}
	//Sleep(0);

	InitTestSheetClient(5);

	//----------------------------------------------------------------------------------SETUP CONNECTION

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) // cisco web security appliance
    {
        printf("WSAStartup failed. Error Code: %d\n", WSAGetLastError());
        return 1;
    }

    char serverIp[16] = { 0 };

    if (FindServer(serverIp) != 0) // Discover server using UDP broadcast // see func above
    {
        printf("Server not found.\n");
        WSACleanup();
        return 1;
    }

    // Create TCP socket
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (clientSocket == INVALID_SOCKET)
    {
        printf("Socket creation failed. Error Code: %d\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }

    // Prepare the sockaddr_in structure
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = inet_addr(serverIp);
    serverAddr.sin_port = htons(TCP_PORT);

    if (connect(clientSocket, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) // see conn() func above
    {
        printf("Connect failed. Error Code: %d\n", WSAGetLastError());
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

	HANDLE receiveThread = (HANDLE)_beginthreadex(NULL, 0, ReceiveMessages, NULL, 0, NULL); // start recv
	Sleep(0);

	WaitForSingleObject(AnimationThread, INFINITE); // wait for tank animation
    CloseHandle(AnimationThread);

	printf("\n");
	printf("\n");
    printf("Connected to server.\n\n"); // connected to server msg

	//------------------------------------------------ESTABLISH CLIENT INFO ON SERVER TOO, HANDSHAKE

	// siman system CLS, es CLS ek kelleni fognak h egyaoldalas maradhasson...
	wchar_t* TxtBuffer = (wchar_t*)malloc(sizeof(wchar_t) * 256); // SIZE

	system("cls");

	// CLIENT_SEND_LABEL_1
		wcscpy(TxtBuffer, L"Adja meg a nevét: \n");
		//WriteConsoleW(GetStdHandle(STD_OUTPUT_HANDLE), TxtBuffer, wcslen(TxtBuffer), NULL, NULL);
		WriteConsoleW(hConsoleOutput, TxtBuffer, wcslen(TxtBuffer), NULL, NULL);
client_send_label_1:
		fgets(ClientName, sizeof(ClientName), stdin);
		if(strlen(ClientName) - 1 < 2) // -1 null terminator
		{
			printf("\033[A\033[K"); // Move up one line and clear it
			goto client_send_label_1;
		}

		// Remove trailing newline safely
		size_t len = strlen(ClientName);
		if (len > 0 && ClientName[len - 1] == '\n') {
			ClientName[len - 1] = '\0'; // Replace with null terminator
			len--; // Adjust length
		}

		// Ensure Windows console prints UTF-8 properly
		//SetConsoleOutputCP(CP_UTF8);
    
		// DEBUG: Print UTF-8 text correctly
		//WriteConsoleA(GetStdHandle(STD_OUTPUT_HANDLE), ClientName, (DWORD)len, NULL, NULL);

		// Send the UTF-8 string over the network
		send(clientSocket, ClientName, len, 0);

		//bytesReceived = 0;
		//while(bytesReceived == 0) Sleep(0); // wait for client get reply
		//Sleep(100); // SZINKRONIZALD RENDESEN

	// CLIENT_SEND_LABEL_1.5 //!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
client_send_label_15:
		fgets(Rank, sizeof(Rank), stdin); // intro magatol jojjon // felcserélni?
		if(strlen(Rank) - 1 < 2) // -1 null terminator
		{
			printf("\033[A\033[K"); // Move up one line and clear it
			goto client_send_label_15;
		}
		send(clientSocket, Rank, strlen(Rank) - 1, 0); // -1 mer a entert nem kudjuk el vagy a nullterm

		bytesReceived = 0;
		while(bytesReceived == 0) Sleep(0); // wait for client get reply

	// CLIENT_SEND_LABEL_2
client_send_label_2:
		fgets(UnitName, sizeof(UnitName), stdin); // intro magatol jojjon // felcserélni?
		if(strlen(UnitName) - 1 < 2) // -1 null terminator
		{
			printf("\033[A\033[K"); // Move up one line and clear it
			goto client_send_label_2;
		}
		send(clientSocket, UnitName, strlen(UnitName) - 1, 0); // -1 mer a entert nem kudjuk el vagy a nullterm

		bytesReceived = 0;
		while(bytesReceived == 0) Sleep(0); // wait for client get reply
	// CLIENT_SEND_LABEL_3
		//fgets(MsgToServer, sizeof(MsgToServer), stdin); // az intro laput megkapjuk magunktol
		*(char*)MsgToServer = *(char*)("Skip to intro page");
		send(clientSocket, MsgToServer, strlen(MsgToServer), 0); // itt koll az enter is
		//bytesReceived = 0;
		//while(bytesReceived == 0) Sleep(0); // wait for client get reply
	// CLIENT_SEND_LABEL_4
		fgets(MsgToServer, sizeof(MsgToServer), stdin);

		SyncFlag = 0; // !!!!!!!!!!!!!! cflag set to 0
		send(clientSocket, MsgToServer, strlen(MsgToServer), 0); // itt koll az enter is
		//bytesReceived = 0;
		//while(bytesReceived == 0) Sleep(0); // wait for client get reply
	// CLIENT_SEND_LABEL_5 from first answer, or secodn exercise

	for(int i = 0; i < 3; i++) // not 3 amount of exercises - 1
	{
		// ezeket elég egyszer megcsinálni ... lehet több label? start / update?
		char* AnswersBuff; // malloc free = [TestSheetClient.number_of_answers[i + 1]];
		// ezt aztán konkatenálni kell

		for(int j = 0; j < 10000000000; j++) // 4ghz around 1 sec
		if(SyncFlag == 1) break;
			else Sleep(10);

		for(int j = 0; j < TestSheetClient.number_of_answers[i + 1]; j++)
			putchar( (char)(42/*48 + 1 + j*/) );
		putchar('\n');
label_type_1:

		fgets(MsgToServer, sizeof(MsgToServer), stdin); // get answers for first exercise
		if(strlen(MsgToServer) - 1 == TestSheetClient.number_of_answers[i + 1]) // -1 null terminator
			printf("Correct length");
		else 
		{
			printf("\033[A\033[K"); // Move up one line and clear it
			goto label_type_1;
		}
		SyncFlag = 0; // !!! flag to 0 up too
		send(clientSocket, MsgToServer, strlen(MsgToServer), 0); // send answers

		//bytesReceived = 0;
		//while(bytesReceived == 0) Sleep(0); // wait for client get reply
	}

label_type_2:

	for(int j = 0; j < 10000000000; j++) // 4ghz around 1 sec
		if(SyncFlag == 1) break;
			else Sleep(10);

	for(int j = 0; j < TestSheetClient.number_of_answers[4]; j++) // !!!!!!!!!!!! magical numbers
		putchar( (char)( 42 /*48 + 1 + j*/) );
	putchar('\n');

	fgets(MsgToServer, sizeof(MsgToServer), stdin); // get answers for first exercise
	if(strlen(MsgToServer) - 1 == TestSheetClient.number_of_answers[4]) // -1 null terminator
		printf("Correct length");
	else 
	{
		printf("\033[A\033[K"); // Move up one line and clear it
		goto label_type_2;
	}
	//system("cls");
	send(clientSocket, MsgToServer, strlen(MsgToServer), 0);
	// the last answer we send will get us bakc a score

// EXIT_LABEL // client only side
label_exit:
	system("cls");
	//printf("%s\n", "Use enter to exit test app");
	const wchar_t Result[] = L"Bármely gombbal lépjen ki az alkalmazásból az eredmény megtekintése után.\n";
	//WriteConsoleW(GetStdHandle(STD_OUTPUT_HANDLE), Result, (DWORD)wcslen(Result), NULL, NULL);
	WriteConsoleW(hConsoleOutput, Result, (DWORD)wcslen(Result), NULL, NULL);
	fgets(MsgToServer, sizeof(MsgToServer), stdin); 

	//while (Running)
	//{ // chat program, or game program loop, you either have to thread these or if you want a single thread app
	//// make interrupts and interrupt times for them
	//	//
	//	// you can check
	//	//
	//	//if (send(clientSocket, MsgToServer, strlen(MsgToServer), 0) == SOCKET_ERROR)
	//	//{
	//	//	printf("Send failed. Error Code: %d\n", WSAGetLastError());
	//	//	break;
	//	//}
	//}

    WaitForSingleObject(receiveThread, INFINITE);  // Cleanup
    closesocket(clientSocket);  // Cleanup
    WSACleanup();  // Cleanup

    //CloseHandle(AltTabThread);
	CloseHandle(TimerThread);

    return 0;
}