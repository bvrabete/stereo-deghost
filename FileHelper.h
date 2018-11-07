#if !defined(__FILE_HELPER_H__)
#define __FILE_HELPER_H__

#if defined(WIN32) || defined(_WIN32) || defined (WINDOWS)
#if !defined(_Windows)
#define _Windows
#endif
#endif


#if defined (__UTILS_LIB__)
#if defined(_Windows)
#define __UTILS_LIB_EXPORTS__ __declspec(dllexport)
#elif defined(__linux__)
#define __UTILS_LIB_EXPORTS__
#else
#pragma message("other export")
#define __UTILS_LIB_EXPORTS__
#endif

#else
#if defined(__NO_DLL__)
#define __UTILS_LIB_EXPORTS__
#elif defined(_Windows)
#define __UTILS_LIB_EXPORTS__ __declspec(dllimport)
#elif defined(__linux__)
#define __UTILS_LIB_EXPORTS__
#else
#pragma message("other import")
#define __UTILS_LIB_EXPORTS__
#endif
#endif




#include <string>

namespace DSFileRoutines
{

#if defined(_Windows)

#if defined(__BORLANDC__)
#include <dir.h>
#else
#if defined(_MSC_VER)
#include <io.h>
#else
#include <dirent.h>
#endif

struct ffblk : public _finddata_t
{
#define ff_name name
	int fsId;
};



inline int findfirst(const char * path, ffblk * fb, int attr)
{
	//_finddata_t fd = *fb;
	fb->attrib = attr;
	fb->fsId = _findfirst(path, fb);

	return (fb->fsId != 0 ? 0 : 1);
}

inline int findnext(ffblk * fb)
{
	//_finddata_t fd = *fb;
	return _findnext(fb->fsId, fb);
}

inline int findclose(ffblk * fb)
{
	return _findclose(fb->fsId);
}

#endif
#endif


#if (defined (_Windows) || defined(_WIN32))
	const char cTPDelimiter = '\\';
#elif defined (__linux__)
	const char cTPDelimiter = '/';
#endif
	const char strTPDelimiter[2] = {cTPDelimiter, '\0'};

	using std::string;

	void   __UTILS_LIB_EXPORTS__ IncludeTPDelimiter( string & path );
	string __UTILS_LIB_EXPORTS__ GetFilePath( const string & path );
	string __UTILS_LIB_EXPORTS__ GetFileName( const string & path );
	string __UTILS_LIB_EXPORTS__ GetFileExt( const string & path );
	string __UTILS_LIB_EXPORTS__ ReplaceFileExt( const string & name, const char * ext );
	bool   __UTILS_LIB_EXPORTS__ RemoveFile(const char* pFileName);
	bool   __UTILS_LIB_EXPORTS__ DirectoryExists( const char * pDir );
	bool   __UTILS_LIB_EXPORTS__ MakeDir( const char * pDir );
	string __UTILS_LIB_EXPORTS__ GetTempDir( void );
}

#endif //__FILE_HELPER_H__
