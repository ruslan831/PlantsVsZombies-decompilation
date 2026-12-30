#ifndef __IMAGELIB_H__
#define __IMAGELIB_H__

#include <string>

namespace ImageLib
{

class Image
{
public:
	int						mWidth;
	int						mHeight;
	unsigned long*			mBits;

public:
	Image();
	virtual ~Image();

	int						GetWidth();
	int						GetHeight();
	unsigned long*			GetBits();
};

// The third parameters are not in the upstream: beta map ?WriteJPEGImage@ImageLib@@YA_NABV?$basic_string...@PAVImage@1@H@Z (5D3DE0) and
// ?WritePNGImage@ImageLib@@YA_NABV?$basic_string...@PAVImage@1@H@Z (5D6840).  In 1051 LTCG turned the constant
// arguments into locals (5CD116 "mov [ebp-848h], 50h", 5CFA40 "mov [ebp-14h], 0").  Defaults are a guess.
bool WriteJPEGImage(const std::string& theFileName, Image* theImage, int theQuality = 80);
bool WritePNGImage(const std::string& theFileName, Image* theImage, int theDPI = 0);
bool WriteTGAImage(const std::string& theFileName, Image* theImage);
bool WriteBMPImage(const std::string& theFileName, Image* theImage);
extern int gAlphaComposeColor;
extern bool gAutoLoadAlpha;
extern bool gIgnoreJPEG2000Alpha;  // I've noticed alpha in jpeg2000's that shouldn't have alpha so this defaults to true
extern std::string gColorFileName;	// not in the upstream: the file name GetImage tried last (1051 6A5390; name from the beta map, 6AC4A4)
extern std::string gAlphaFileName;	// not in the upstream: the same for the alpha image (1051 6A53AC; name from the beta map, 6AC4C0)


Image* GetImage(const std::string& theFileName, bool lookForAlphaImage = true);

void InitJPEG2000();
void CloseJPEG2000();
void SetJ2KCodecKey(const std::string& theKey);

}

#endif //__IMAGELIB_H__