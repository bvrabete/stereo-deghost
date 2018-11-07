#include "FileHelper.h"

#if defined(_Windows)
#include <io.h>
#include <windows.h>
#else
#include <sys/io.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include <stdlib.h>


namespace DSFileRoutines
{
using std::string;

void IncludeTPDelimiter(string & path)
{
	if(path.empty())
	{
		return;
	}

	if (*path.end() != cTPDelimiter)
	{
		path += DSFileRoutines::cTPDelimiter;
	}
}

string GetFilePath(const string & path)
{

	string buffer("");

	if(path.empty())
	{
		return buffer;
	}

	int pos = path.find_last_of(DSFileRoutines::cTPDelimiter);

	if (pos > 0)
	{
		buffer =  path.substr(0, pos);
	}

	return buffer;
}

string GetFileName(const string & path)
{
	int pos = path.find_last_of(DSFileRoutines::cTPDelimiter);

	if (pos > 0)
	{
		return (path.substr(pos + 1));
	}
	else
	{
		return path;
	}
}

string GetFileExt(const string & path)
{
	int pos = path.find_last_of('.');

	if (pos > 0)
	{
		return (path.substr(pos + 1));
	}
	else
	{
		return "";
	}
}


string ReplaceFileExt(const string & name, const char* ext)
{
	if (name.empty())
	{
		return "";
	}

	int pos = name.find_last_of('.');
	//string NewName;

	if (pos > 0)
	{
		return (name.substr(0, pos) + string(ext));
	}
	else
	{
		return (name + string(ext));
	}

	//return (NewName);
}

bool DirectoryExists(const char* pDir)
{
	if (pDir == NULL)
	{
		return false;
	}

	return (_access(pDir, 0) == 0);
}

string GetTempDir( void )
{
#if defined(_Windows)
	char *pVal = getenv("TMP");

	if (pVal != 0)
	{
		return pVal;
	}
	else
	{
		return "";
	}

#else
	return "/tmp";
#endif
}

bool MakeDir( const char * pDir )
{
	if ( DirectoryExists( pDir ) )
	{
		return true;
	}

#if defined(_Windows)
	return CreateDirectory(pDir, NULL) == TRUE;
#else
	return mkdir(pDir, S_IRWXU) == 0;
#endif
}

bool RemoveFile(const char* pFileName)
{
#if defined(_Windows)
	return DeleteFile(pFileName) == TRUE;
#else
	return unlink(pFileName) == 0;
#endif
}
}
