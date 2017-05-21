//---------------------------------------------------------------------------

#include <stdlib.h>
#include <iostream>
#include <string>
#include <io.h>

#pragma hdrstop

#include "IProcCmdLine.h"
#include "FileHelper.h"

//---------------------------------------------------------------------------

namespace DSCmdLine
{

#if defined(_Windows)
inline int strcasecmp(const char *a, const char *b) { return strcmp(a,b); }
#endif


void ProcessCmdLine(int argc, char** argv, CmdLineParams& params)
{
	using namespace DSFileRoutines;
	using std::cerr;
	using std::endl;

	std::string sSearchPath;

	//! parse command line
	for(int i = 1; i < argc; i++)
	{
		if ( (argv[i][0] == '-') && (i <= argc - 1) )
		{
			switch ( argv[i][1] )
			{
				case 'i': //input files
					sSearchPath = argv[i+1];

					#if defined (__linux__)
					//build the file path
					for(int j = (i + 1); j < argc; j++)
					{
						if (argv[j][0] == '-')
						{
							break;
						}

						params.filelist.insert(params.filelist.end(), argv[j]);
					}
					#endif
					params.nParamFlags |= 0x1;
					break;

				case 'w': // image width
					params.nImgWidth = atoi(argv[i+1]);
					params.nParamFlags |= 0x2;
					break;

				case 'h': // image height
					params.nImgHeight = atoi(argv[i+1]);
					params.nParamFlags |= 0x4;
					break;

				case 'c': //components per pixel
					if ( strcmp(argv[i+1], "1") != 0 && strcmp(argv[i+1], "3") != 0)
					{
						cerr << "Invalid numbers of components per pixel (" << argv[4] <<
							"): it must be 1 or 3" << endl;
					}
					else
					{
						params.NumberOfChannels = atoi(argv[i+1]);
						params.nParamFlags |= 0x8;
					}
					break;

				case 'b': // Specifies the number of bits per component (input)
					if ( strcmp(argv[i+1], "8") != 0 && strcmp(argv[i+1], "16") != 0 )
					{
						cerr << "Invalid numbers of bytes per component (" << argv[5] <<
							"): it must be 8 or 16" << endl;
					}
					else
					{
						params.BytesPerChannel = atoi(argv[i+1]) >> 3;
						params.nParamFlags |= 0x10;
					}
					break;

				case 'o': //output directory
					params.sOutDir = argv[i+1];
					params.nParamFlags |= 0x20;
					break;

				case 'B': // Specifies the number of bits per component (output)
					if ( strcmp(argv[i + 1], "8") != 0 && strcmp(argv[i + 1], "16") != 0)
					{
						cerr << "Invalid numbers of bytes per output component (" << argv[6] <<
							"): it must be 8 or 16" << endl;
					}
					else
					{
						params.OutBytesBytesPerChannel = (atoi(argv[i + 1]) >> 3);
						params.nParamFlags |= 0x20;
					}
					break;

				case 'W': // output image width
					params.nOutImgWidth = atoi(argv[i+1]);
					params.nParamFlags |= 0x40;
					break;

				case 'H': // output image height
					params.nOutImgHeight = atoi(argv[i+1]);
					params.nParamFlags |= 0x80;
					break;

				case 'e': //Windows or Mac/Unix byte order.
					if (strcasecmp(argv[i+1], "WINDOWS") == 0)
					{
						params.bWinByteOrder = true;
					}
					else if (strcasecmp(argv[i+1], "UNIX") == 0)
					{
						params.bWinByteOrder = false;
					}
					else
					{
						#if defined(__linux__)
						params.bWinByteOrder = false;
						#else
						params.bWinByteOrder = true;
						#endif
					}
					params.nParamFlags |= 0x100;
					break;
			}
		}
	}

	if (params.nParamFlags & 0x1 != 0x1)
	{
		return;
	}

	params.sInDir = GetFilePath(sSearchPath);

	if (params.sOutDir.empty())
	{
		params.sOutDir = params.sInDir;
	}

	IncludeTPDelimiter(params.sInDir);
	IncludeTPDelimiter(params.sOutDir);

	if (params.nOutImgHeight <= 0)
	{
		params.nOutImgHeight = params.nImgHeight;
	}

	if (params.nOutImgWidth <= 0)
	{
		params.nOutImgWidth = params.nImgWidth;
	}

	if (params.OutBytesBytesPerChannel == 0)
	{
		params.OutBytesBytesPerChannel = params.BytesPerChannel;
	}

	#if defined(_Windows)
	params.filelist.clear();

	std::string sFileName;

	ffblk sr;

	memset(&sr, 0, sizeof sr);

	int Attr = 0;

	if (findfirst(sSearchPath.data(), &sr, Attr) != 0)
	{
		cerr << "No raw files found. Incorrect pattern " << sSearchPath << endl;
	}
	else
	{
		//build file list

		do
		{
			sFileName = params.sInDir + sr.ff_name;
			params.filelist.insert(params.filelist.end(), sFileName);
		}
		while(findnext(&sr) == 0);

		findclose(&sr);
	}
	#endif
}

}
