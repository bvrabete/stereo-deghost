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
	 uint32_t nParamFlags;
	bool bWinByteOrder;
	 uint32_t nImgWidth;
	 uint32_t nImgHeight;
	 uint32_t nOutImgWidth;
	 uint32_t nOutImgHeight;
	 uint8_t NumberOfChannels;
	 uint8_t BytesPerChannel;
	 uint8_t OutBytesBytesPerChannel;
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
