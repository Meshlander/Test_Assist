// 
// Copyright (C) [September 7, 2014] [Gergely Zara] - All Rights Reserved
// 

typedef struct
{
	int size;          // you need it for send(); recv() tells size; size_t might be better
	int index;
}test_sheet;