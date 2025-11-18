// 
// Copyright (C) [September 7, 2014] [Gergely Zara] - All Rights Reserved
// 

//#define MAX_CLIENTS 100
//#define MAX_LINE_LENGTH 256

#include <wchar.h>
#include <locale.h>

inline void __fastcall ReadFileIntoBuffer(void** Data, const char* FilePath, size_t* DataSize)
{
	FILE* File;
	if ((File = fopen(FilePath, "r")) == NULL)
	{
		printf("Could not open file for reading");
		exit(-1);
	}

	fseek(File, 0, SEEK_END);
	*DataSize = ftell(File);
	rewind(File);

	if ((*Data = malloc(*DataSize * 1)) == NULL) // /1 byte
	{
		printf("Could not allocate memory for data");
		exit(-1);
	}

	fread(*Data, 1, *DataSize - 1 * 1, File); // /1 byte

	fclose(File);
}

// ez nem is biztos h ide jonne...
inline void __fastcall LoadExerciseFromTestBuffer(
	void* Data,
	size_t DataSize,
	const char* StartKeyword,
	const char* EndKeyword,
	size_t* ShaderStringSize,
	char** Exercises,
	char** Keys,
	uint16_t* KeyNumberBuffers
)
{
	uint16_t StartKeywordIndex = 0;
	uint16_t EndKeywordIndex = 0;
	uint16_t ShaderContainerIndex = 0;
	uint16_t KeyIndex = 0;
	//uint32_t KeyNumberBufferIndex = 0;

	// Find start and end keywords
	for (uint16_t i = 0; i < DataSize; i++)
	{
		if (*((char*)Data + i) == StartKeyword[0] && *((char*)Data + i + 1) == StartKeyword[1])
			StartKeywordIndex = i;
		if (*((char*)Data + i) == EndKeyword[0] && *((char*)Data + i + 1) == EndKeyword[1])
			EndKeywordIndex = i - 2;
	}
	StartKeywordIndex += 2;

	// Allocate memory for the shader container
	if ((Exercises[0] = (char*)malloc((EndKeywordIndex - StartKeywordIndex) + 1 + 2560)) == NULL) 
	{
		printf("Could not allocate memory for Exercise.");
		exit(-1);
	}

	if ( (Keys[0] = (char*)malloc(10 + 1)) == NULL)  // + 1 for null terminating string
	{
		printf("Could not allocate memory for Keys.");
		exit(-1);
	}

	for (uint16_t i = StartKeywordIndex; i < EndKeywordIndex; i++) 
	{
		// Check for "//k:" keyword (4-byte match)
		if ( /*i + 3 < EndKeywordIndex &&*/ memcmp( (char*)Data + i, "//k:", 4 ) == 0) 
		{
			//uint16_t KeyIndex = 0;
			i += 4; // Move past "//k:"

			// Skip characters until a newline or end of data
			while (i < EndKeywordIndex && *((char*)Data + i) != '\n') 
			{
				Keys[0][KeyIndex++] = *((char*)Data + i);
				i++;
			}
			Keys[0][KeyIndex] = '\0'; // null terminate string
			KeyNumberBuffers[0] = KeyIndex; // wonky way of counting answers for exercises
		}
		Exercises[0][ShaderContainerIndex++] = *((char*)Data + i); // Store the current character in Exercises
	}
	Exercises[0][ShaderContainerIndex] = '\0'; // nul lterminate the string

	*ShaderStringSize = ShaderContainerIndex;
}

int compare_clients(const void* a, const void* b) 
{
    const client_info* clientA = (const client_info*)a;
    const client_info* clientB = (const client_info*)b;

    int unitCmp = strcmp(clientA->Unit, clientB->Unit); // Compare 'Unit' first
    if (unitCmp != 0) 
    {
        return unitCmp;
    }

	// wcs str wide or simpel char
    return strcmp(clientA->Name, clientB->Name); // If 'Unit' is the same, compare 'Name'
}

//int read_to_tabulator()
//{}

//int read_clients_from_file(const wchar_t* filename, client_info* clients, int max_clients) 
//{
//    FILE* file = _wfopen(filename, L"r, ccs=UTF-8"); // Ensure UTF-8 reading
//	//FILE* file = _wfopen(filename, L"w, ccs=UTF-16LE");
//    if (!file) 
//    {
//        perror("Error opening file");
//        return 0;
//    }
//
//    int client_count = 0;
//    wchar_t line[512]; // Max line length
//
//    // Read each line and parse it into the clients array
//    while (fgetws(line, sizeof(line) / sizeof(wchar_t), file) && client_count < max_clients) 
//    {
//        client_info client;
//        uint16_t ind = 0;
//        uint16_t StringBuffIndex = 0;
//
//        wchar_t StringBuff[16000] = {0}; // Initialize buffer to zero
//
//        // Read first field (Unit)
//        while (line[ind] != L'\t' && line[ind] != L'\0') 
//        {
//            StringBuff[StringBuffIndex++] = line[ind++];
//        }
//        StringBuff[StringBuffIndex] = L'\0';
//        wcsncpy(client.Unit, StringBuff, sizeof(client.Unit) / sizeof(wchar_t) - 1);
//        client.Unit[sizeof(client.Unit) / sizeof(wchar_t) - 1] = L'\0';
//
//        // Read second field (Name)
//        StringBuffIndex = 0;
//        ind++; // Skip tab
//        wmemset(StringBuff, 0, 16000); // Clear buffer
//
//        while (line[ind] != L'\t' && line[ind] != L'\0') 
//        {
//            StringBuff[StringBuffIndex++] = line[ind++];
//        }
//        StringBuff[StringBuffIndex] = L'\0';
//        wcsncpy(client.Name, StringBuff, sizeof(client.Name) / sizeof(wchar_t) - 1);
//        client.Name[sizeof(client.Name) / sizeof(wchar_t) - 1] = L'\0';
//
//        // Read third field (Score)
//        StringBuffIndex = 0;
//        ind++; // Skip tab
//        wmemset(StringBuff, 0, 16000); // Clear buffer
//
//        while (line[ind] != L'\n' && line[ind] != L'\0') 
//        {
//            StringBuff[StringBuffIndex++] = line[ind++];
//        }
//        StringBuff[StringBuffIndex] = L'\0';
//
//        client.Score = (unsigned int)wcstoul(StringBuff, NULL, 10); // Convert to unsigned int
//
//        clients[client_count++] = client;
//    }
//
//    fclose(file);
//    return client_count;
//}

int read_clients_from_file(const char* filename, client_info* clients, int max_clients) 
{
    FILE* file = fopen(filename, "r");
    if (!file) 
    {
        perror("Error opening file");
        return 0;
    }

    int client_count = 0;
    char line[512]; // Max line length

    while (fgets(line, sizeof(line), file) && client_count < max_clients) 
    {
        client_info client;

        // Trim trailing newline (if any)
        line[strcspn(line, "\r\n")] = 0;

        // Tokenize by tab ('\t'), safe for UTF-8
        char* token = strtok(line, "\t");
        if (!token) continue;
        strncpy(client.Rank, token, sizeof(client.Rank) - 1);
        client.Rank[sizeof(client.Rank) - 1] = '\0';  // Ensure null termination

        token = strtok(NULL, "\t");
        if (!token) continue;
        strncpy(client.Name, token, sizeof(client.Name) - 1);
        client.Name[sizeof(client.Name) - 1] = '\0';

		token = strtok(NULL, "\t"); // !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
        if (!token) continue;
        strncpy(client.Unit, token, sizeof(client.Unit) - 1);
        client.Unit[sizeof(client.Unit) - 1] = '\0';

        token = strtok(NULL, "\t");
        if (!token) continue;
        client.Score = atoi(token);

        clients[client_count++] = client;
    }

    fclose(file);
    return client_count;
}

//int read_clients_from_file(const char* filename, client_info* clients, int max_clients) 
//{
//    FILE* file = fopen(filename, "r");
//    if (!file) 
//	{
//        perror("Error opening file");
//        return 0;
//    }
//
//    int client_count = 0;
//    char line[512]; // max line length
//
//    // Skip the header line
//    //fgets(line, sizeof(line), file);
//
//    // Read each line and parse it into the clients array
//    while(fgets(line, sizeof(line), file) && client_count < max_clients) 
//	{
//        client_info client; // first name, lst name, unit name format, etc...
//
//		uint16_t ind = 0;
//		uint16_t StringBuffIndex = 0;
//
//		char StringBuff[16000];
//		for(int i = 0; i < 16000; i++) // clear string buff
//			StringBuff[i] = 0;
//
//		while(line[ind] != '\t') // line nem \t en nem \n
//		{
//			StringBuff[StringBuffIndex++] = line[ind];
//			ind++;
//		}
//
//		//strcpy(client.Unit, StringBuff);
//		wcsncpy(client.Unit, StringBuff, sizeof(client.Unit) / sizeof(wchar_t) - 1);
//		client.Unit[sizeof(client.Unit) / sizeof(wchar_t) - 1] = L'\0';  // Ensure null-termination
//
//		StringBuffIndex = 0;
//		ind++;
//		for(int i = 0; i < 16000; i++) // clear string buff
//			StringBuff[i] = 0;
//
//		while(line[ind] != '\t')
//		{
//			StringBuff[StringBuffIndex++] = line[ind];
//			ind++;
//		}
//
//		wcsncpy(client.Name, StringBuff, sizeof(client.Name) / sizeof(wchar_t) - 1);
//		client.Name[sizeof(client.Name) / sizeof(wchar_t) - 1] = L'\0';  // Ensure null-termination
//
//		StringBuffIndex = 0;
//		ind++;
//		for(int i = 0; i < 16000; i++) // clear string buff
//			StringBuff[i] = 0;
//
//		while(line[ind] != '\n') // line nem \t en nem \n
//		{
//			StringBuff[StringBuffIndex++] = line[ind];
//			ind++;
//		}
//		client.Score = atoi(StringBuff); // use atoi at other places too
//
//		clients[client_count++] = client;
//    }
//
//    fclose(file);
//    return client_count;
//}

//void write_sorted_clients_to_file(const wchar_t* filename, client_info* clients, int num_clients) 
//{
//	// you should use chars...................................utf8 chars for writing and maybe even reading
//	// reading-> writing somehow works
//	//setlocale(LC_CTYPE, "hu_HU.UTF-8");
//
//	!!!
//    FILE* file = _wfopen(filename, L"w, ccs=UTF-8"); // Open in UTF-8 mode
//	//FILE* file = _wfopen(filename, L"w, ccs=UTF-16LE");
//    if (!file) 
//    {
//        perror("Error opening file");
//        return;
//    }
//	
//    // Write sorted client data
//    for (int i = 0; i < num_clients; i++) 
//    {
//		wprintf(L"Client NAME: %ls\n", clients[i].Name);
//        fwprintf(file, L"%-12ls\t%-12ls\t%-12u\n", clients[i].Unit, clients[i].Name, clients[i].Score);
//    }
//	
//    fclose(file);
//
//	//!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
//}

void write_sorted_clients_to_file(const char* filename, client_info* clients, int num_clients) 
{
    FILE* file = fopen(filename, "wb");  // Open file in binary mode for UTF-8 writing
    if (!file) 
    {
        perror("Error opening file");
        return;
    }

    // Write UTF-8 BOM (optional, uncomment if needed)
    // unsigned char bom[] = {0xEF, 0xBB, 0xBF};
    // fwrite(bom, sizeof(bom), 1, file);

	// A RANK ÉS A UNIT FEL VAN CSERÉLVE.

    // Write sorted client data
    for (int i = 0; i < num_clients; i++) 
    {
        fprintf(file, "%-16s\t%-16s\t%-16s\t%-16u\n", clients[i].Rank, clients[i].Name, clients[i].Unit, (uint32_t)clients[i].Score);
    }

    fclose(file);
}

//void write_to_file(int num_clients, const wchar_t* filename) 
//{
//    FILE* file = _wfopen(filename, L"a, ccs=UTF-8"); // Open file in wide mode
//    if (!file) 
//    {
//        perror("Error opening file");
//        return;
//    }
//
//    // Write each client's data
//    for (int i = 0; i < num_clients; i++) 
//    {
//        fwprintf(file, L"%-12ls\t%-12ls\t%u\n", (wchar_t*)&Clients[i].Unit, Clients[i].Name, Clients[i].Score);
//    }
//
//    fclose(file);
//}