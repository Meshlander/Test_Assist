//
// Copyright (C) [September 7, 2014] [Gergely Zara] - All Rights Reserved
//
// #include <stdint.h>

typedef struct
{
	uint32_t size;          // you need it for send(); recv() tells size; size_t might be better
	uint32_t sender_id;     //
	uint32_t target_id;     //
	// alignment?
	//char*    msg;         //
}n_package_header;