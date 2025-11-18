// 
// Copyright (C) [September 7, 2014] [Gergely Zara] - All Rights Reserved
// 

//
// use a bit of clever polymorphism here: client side test is the same, keys are answers being the only difference
//

typedef struct
{
	uint16_t size;               // num of exercises, maybe rename
	//uint16_t index;              // index val for init, might not be needed
	char** exercises;            // these are pointers to individual exercises, like markers
	//char* exercises_body;        // this is the actual exercises byte data, marked by pointers
	uint16_t* number_of_answers; // num of answers for corresponding exercises 
	//char** client_answers;       // not needed yet 
	char** keys;                 // keys to the exercises // or on the client side, answers...
	//char* keys_body;             // actual keys data marked by pointers
}test_sheet;