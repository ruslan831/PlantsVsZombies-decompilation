#ifndef __POOLEFFECT_H__
#define __POOLEFFECT_H__

#include "../../ConstEnums.h"

// 'const int' as in the beta's PDB, see the note in GameConstants.h
const int CAUSTIC_SIZE_X = 128;
const int CAUSTIC_SIZE_Y = 64;
#define CAUSTIC_IMAGE_SIZE 256

namespace Sexy
{
	class MemoryImage;
	class Graphics;
};

class LawnApp;
class PoolEffect
{
public:
	unsigned char*		mCausticGrayscaleImage;
	Sexy::MemoryImage*	mCausticImage;
	LawnApp*			mApp;
	int					mPoolCounter;

public:
	void				PoolEffectInitialize();
	void				PoolEffectDispose();
	void				PoolEffectDraw(Sexy::Graphics* g, bool theIsNight);
	void				UpdateWaterEffect(Sexy::Graphics* g);
	unsigned char		BilinearLookupFixedPoint(unsigned int u, unsigned int v);
	unsigned char		BilinearLookup(float u, float v);  // commented out in the upstream (as "unsigned int"); unsigned char (float, float) in the beta's class record.  It has no body in this version
	void				PoolEffectUpdate();
};

#endif
