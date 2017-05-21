//---------------------------------------------------------------------------

#ifndef __I_PROC_CMD_LINE_H__
#define __I_PROC_CMD_LINE_H__
//---------------------------------------------------------------------------

#if defined(_MSC_VER) && defined(_DEBUG)
# pragma warning (disable: 4512 4663 4786)
#endif

#include <list>
#include <string>


namespace DSCmdLine
{

typedef std::list<std::string> FileNamesList;

struct CmdLineParams{
	FileNamesList filelist;
	unsigned int nParamFlags;
	bool bWinByteOrder;
	unsigned int nImgWidth;
	unsigned int nImgHeight;
	unsigned int nOutImgWidth;
	unsigned int nOutImgHeight;
	unsigned char NumberOfChannels;
	unsigned char BytesPerChannel;
	unsigned char OutBytesBytesPerChannel;
	std::string sInDir;
	std::string sOutDir;

	CmdLineParams(void)
	{
		nParamFlags = 0;
		bWinByteOrder = false;
		nImgWidth = 0;
		nImgHeight = 0;
		nOutImgWidth = 0;
		nOutImgHeight = 0;
		NumberOfChannels = 0;
		BytesPerChannel  = 0;

		OutBytesBytesPerChannel = 0;
	}
};


void ProcessCmdLine(int argc, char** argv, CmdLineParams& params);
}

#endif //__I_PROC_CMD_LINE_H__
