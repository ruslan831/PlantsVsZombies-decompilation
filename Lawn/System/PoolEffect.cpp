#include "Precompile.h"  //  成段的空行让 PoolEffectInitialize、PoolEffectDispose、PoolEffectUpdate 落在测试版的行号上；BilinearLookupFixedPoint、UpdateWaterEffect、PoolEffectDraw 机器码相同，行号没有全部对上。增删行数只影响测试版模式的比对，不影响 1051。
#include "PoolEffect.h"
#include "../../LawnApp.h"
#include "../../Resources.h"
#include "../../GameConstants.h"
#include "../../SexyAppFramework/DDImage.h"
#include "../../SexyAppFramework/Graphics.h"
#include "../../SexyAppFramework/DDInterface.h"
#include "../../SexyAppFramework/D3DInterface.h"







//0x469A60
void PoolEffect::PoolEffectInitialize()
{
    TodHesitationBracket aHesitation("PoolEffectInitialize");

    mApp = (LawnApp*)gSexyAppBase;  // [1051] 原为 mApp = gLawnApp;（[6A9EC0h]）。原版 469A97 mov eax,[6A9F38h]（gSexyAppBase；测试版 4647BF 同）。两者指向同一个物件，结果相同
    mPoolCounter = 0;  // [1051] 上游没有这行；原版 469AA1 mov [esi+0Ch],ebx（ebx＝0），测试版 4647D3 同

    mCausticImage = new MemoryImage();  // 说明见档尾（PoolEffect::PoolEffectInitialize）
    mCausticImage->mWidth = CAUSTIC_SIZE_X;
    mCausticImage->mHeight = CAUSTIC_SIZE_Y;
    mCausticImage->mBits = new unsigned long[CAUSTIC_SIZE_X * CAUSTIC_SIZE_Y + 1];
    mCausticImage->mHasTrans = true;
    mCausticImage->mHasAlpha = true;

    memset(mCausticImage->mBits, 0xFF, CAUSTIC_SIZE_X * CAUSTIC_SIZE_Y * 4);

    mCausticImage->mBits[CAUSTIC_SIZE_X * CAUSTIC_SIZE_Y] = MEMORYCHECK_ID;

    mCausticGrayscaleImage = new unsigned char[256 * 256];


    MemoryImage* aCausticGrayscaleImage = (MemoryImage*)IMAGE_POOL_CAUSTIC_EFFECT;
    // 原为回圈外先 int index = 0，内层每圈 index++（那样写时，单档编译与测试版对不上）。
    for (int x = 0; x < 256; x++)  //        测试版 464790 行号表：第 41 行只有外层的 cmp eax,10001h / jl、第 43 行是内层的 mov edi,40h、第 45 行没有代码、内层本体全在第 46 行：index 由 x、y 算出（编译器把它归纳成从 1 起的 eax、消掉外层计数）。写入的位置、值与次序都不变
    {
        for (int y = 0; y < 256; y++)
        {
            int index = x * 256 + y;
            mCausticGrayscaleImage[index] = (unsigned char)aCausticGrayscaleImage->mBits[index];
        }
    }
}

void PoolEffect::PoolEffectDispose()
{
    delete mCausticImage;
    delete[] mCausticGrayscaleImage;
}

unsigned char PoolEffect::BilinearLookupFixedPoint(unsigned int u, unsigned int v)  // 传回 unsigned char：依 0.9.9.1029  //0x469BC0
{
    unsigned int timeU = u & 0xFFFF0000;
    unsigned int timeV = v & 0xFFFF0000;
    // [1051] 上游的次序是 factorU1、factorV1、factorU0、factorV0，单档就编成 mov ebx,ebp / imul ebx,esi。原版 469C33 mov ebx,edx / imul ebx,ebp、
    unsigned int factorU1 = ((u - timeU) & 0x0000FFFE) + 1;  //        测试版 46499D mov ebx,esi / imul ebx,ebp（V1 在前、U0 在后）：factorU0 紧接 factorU1 时相同
    unsigned int factorU0 = 65536 - factorU1;
    unsigned int factorV1 = ((v - timeV) & 0x0000FFFE) + 1;
    unsigned int factorV0 = 65536 - factorV1;
    unsigned int indexU0 = (timeU >> 16) % 256;
    unsigned int indexU1 = ((timeU >> 16) + 1) % 256;

    unsigned int indexV0 = (timeV >> 16) % 256;
    unsigned int indexV1 = ((timeV >> 16) + 1) % 256;
    return
        ((((factorU0 * factorV1) / 65536) * mCausticGrayscaleImage[indexV1 * 256 + indexU0]) / 65536) +
        ((((factorU1 * factorV1) / 65536) * mCausticGrayscaleImage[indexV1 * 256 + indexU1]) / 65536) +
        ((((factorU0 * factorV0) / 65536) * mCausticGrayscaleImage[indexV0 * 256 + indexU0]) / 65536) +
        ((((factorU1 * factorV0) / 65536) * mCausticGrayscaleImage[indexV0 * 256 + indexU1]) / 65536);














}
// 这里没有写 BilinearLookup(float, float) 的本体：测试版的类别记录有这个宣告，但 1051 与测试版都没有它的机器码，没有人调用，内容无从得知。
//        线索：1051 的 _floorf（46A6B0）紧接在 PoolEffect 的函数之后，所以原来这个档多半有一处引用 floorf。只有要重现这个次序时才需要写























//0x469CA0
void PoolEffect::UpdateWaterEffect(Sexy::Graphics* g)
{
    for (int y = 0; y < CAUSTIC_SIZE_Y; y++)
    {
        for (int x = 0; x < CAUSTIC_SIZE_X; x++)
        {
            unsigned long* pix = &mCausticImage->mBits[y * CAUSTIC_SIZE_X + x];  // [1051] 上游循环外写 int idx = 0、每圈 idx++。原版每个 y 的开头 469CCA shl eax,9（y * 128 * 4），每个 x 之后 469D81 add [esp+10h],4：下标由 y、x 算













            // 原为 timeV1 = (256 - y) << 17、timeV0 = y << 17（外层回圈里）与 timeU = x << 17 三个具名变量。测试版 464A10 的 PDB 只列 g、y，
            //        这两个值却放在堆叠上（464A2F mov [esp+18h],ecx / 464A3D mov [esp+1Ch],ecx：编译器从内层回圈提出来的暂时值），原版 469CBF、469CCD 同：
            //        三个值写在 BilinearLookupFixedPoint 的引数里。值相同。
            // timePool1 原为 ((mPoolCounter & 65535) + 1) << 16。写成乘 65536（值相同）：原版 469D03 and ecx,0FFFFh（测试版 464A73 同）还在；
            //        写成 << 16 时，这里编出来 and 被折掉，this 和 x 的暂存器也对调。
            //        原版 this 在 ebx（469CA5 mov ebx,eax），x << 17 在 ebp（469CC8 xor ebp,ebp / 469DA7 add ebp,20000h），
            //        测试版 464A19 mov ebx,ecx、464A38 xor ebp,ebp 同
            //        写成乘法时，PoolEffectDraw 呼叫本函数的地方也和原版 46A5F5 相同（不 push，this 由 eax 传入）
             
             
            int timePool0 = mPoolCounter << 16;
            int timePool1 = ((mPoolCounter & 65535) + 1) * 65536;



            int a1 = (unsigned char)BilinearLookupFixedPoint((x << 17) - timePool1 / 6, ((256 - y) << 17) + timePool0 / 8);
            int a0 = (unsigned char)BilinearLookupFixedPoint((x << 17) + timePool0 / 10, y << 17);
            unsigned char a = (unsigned char)((a0 + a1) / 2);

            unsigned char alpha;
            if (a >= 160U)
            {
                alpha = 255 - 2 * (a - 160U);
            }
            else if (a >= 128U)
            {
                alpha = 5 * (a - 128U);
            }
            else
            {
                alpha = 0;
            }

            // 原为 (((int)alpha / 3) << 24)。原版 469D99 movzx ecx,al / 469D9C shl ecx,18h（测试版 464B03／464B06 同）：alpha / 3 先截成 unsigned char 再移位。
            //        alpha 是 unsigned char（0～255），alpha / 3 在 0～85 之内，截断不改变值。
            *pix = (*pix & 0x00FFFFFF) + ((unsigned char)((int)alpha / 3) << 24);
        }
    }


    ++mCausticImage->mBitsChangedCount;
}

void PoolEffect::PoolEffectUpdate()  // 上游写在档尾（PoolEffectDraw 之后）。测试版行号表：pooleffect.cpp 第 181～183 行，在 UpdateWaterEffect（118～178 行）与 PoolEffectDraw（186 行起）之间；1051 没有它的机器码（内联进调用者），位置只有测试版的行号可以依据。
{
    ++mPoolCounter;
}

void PoolEffect::PoolEffectDraw(Sexy::Graphics* g, bool theIsNight)  //0x469DE0
{
    if (!mApp->Is3DAccelerated())
    {
        if (theIsNight)
        {
            g->DrawImage(IMAGE_POOL_NIGHT, 34, 278);
        }
        else
        {
            g->DrawImage(IMAGE_POOL, 34, 278);
        }
        return;
    }












    float aGridSquareX = IMAGE_POOL->GetWidth() / 15.0f;
    float aGridSquareY = IMAGE_POOL->GetHeight() / 5.0f;




    // [1051] 原为 float aOffsetArray[3][16][6][2]。原版 469E7E 起 fldz / fst [eax] / fst [eax-4] 循环 120h 次（3*16*6 个元素各两个 float 清零）＝SexyVector2 的默认构造
    SexyVector2 aOffsetArray[3][16][6];

    for (int x = 0; x <= 15; x++)
    {
        for (int y = 0; y <= 5; y++)
        {
            // [1051] 原为 x / 15.0f、y / 5.0f。原版 469ED4、469EFF 乘常数 0.0666666701（先舍入成 float 的 1/15）、0.2f
            aOffsetArray[2][x][y].x = x * (1.0f / 15.0f);
            aOffsetArray[2][x][y].y = y * 0.2f;


            if (x != 0 && x != 15 && y != 0 && y != 5)
            {





                // [1051] 原为 float aPoolPhase = mPoolCounter * 2 * PI;、x * 3.0f * 2 * PI / 15.0f。原版 469F34 fild mPoolCounter / fmul 折好的 2π，
                //        不舍入就直接除（469F3F、469F4F）；469F77 x * 3.0 再乘 2π 再除
                double aPoolPhase = mPoolCounter * (2 * PI); float aWaveTime1 = aPoolPhase / 800.0;
                float aWaveTime2 = aPoolPhase / 150.0;
                float aWaveTime3 = aPoolPhase / 900.0;
                float aWaveTime4 = aPoolPhase / 800.0;
                float aWaveTime5 = aPoolPhase / 110.0;
                float xPhase = x * 3.0f * (2 * PI) / 15.0f;
                float yPhase = y * 3.0f * (2 * PI) / 5.0f;

                aOffsetArray[0][x][y].x = sin(yPhase + aWaveTime1) * 0.005f + sin(yPhase + aWaveTime2) * 0.002f;  // 原为 sin(yPhase + aWaveTime2) * 0.002f + sin(yPhase + aWaveTime1) * 0.005f。原版 469F93 先算 aWaveTime1 那一项（469F97 fadd [esp+44h]、469FB0 乘 0.005），测试版 464D1A 同；两项相加对调次序，结果逐位元相同（IEEE 加法可交换）
                aOffsetArray[0][x][y].y = sin(xPhase + aWaveTime4) * 0.005f + sin(xPhase + aWaveTime3) * 0.015f + sin(xPhase + aWaveTime5) * 0.01f;  // 原为 sin(xPhase + aWaveTime5) * 0.01f + sin(xPhase + aWaveTime3) * 0.015f + sin(xPhase + aWaveTime4) * 0.005f＝(W5 项 + W3 项) + W4 项。原版 469FE7～46A060 是 (W4 项 + W3 项) + W5 项：469FEB fadd [esp+40h]、46A004 乘 0.005；46A012 fadd [esp+2Ch]、46A02B 乘 0.015、46A031 加暂存；46A03D fadd [esp+14h]、46A056 乘 0.01、46A05C 加暂存。测试版 464D6E～464DE7 同。【会改变行为】三项相加的结合不同，结果可能差 double／float 的最后一位。aWaveTime4／5 的堆叠位置（原版 469F65 [esp+40h]、469F6F [esp+14h]）跟着这三句（aOffsetArray[0]、[1]、[2] 的 .y）的次序走，这两句宣告对调时不变（单独编译这个档案时如此）



                aOffsetArray[1][x][y].x = sin(yPhase * 0.2f + aWaveTime1) * 0.012f + sin(yPhase * 0.2f + aWaveTime2) * 0.015f;  // 原为 aWaveTime2 那一项（* 0.015f）在左。原版 46A074 先加 aWaveTime1（fadd [esp+44h]、46A08D 乘 0.012），测试版 464DFB 同；两项对调，结果相同（同上一句）
                aOffsetArray[1][x][y].y = sin(xPhase * 0.2f + aWaveTime4) * 0.02f + sin(xPhase * 0.2f + aWaveTime3) * 0.015f + sin(xPhase * 0.2f + aWaveTime5) * 0.005f;  // 原为 aWaveTime5、aWaveTime3、aWaveTime4 三项的次序＝(W5 项 + W3 项) + W4 项。原版 46A0C4～46A147 是 (W4 项 + W3 项) + W5 项：46A0D2 fadd [esp+40h]、46A0EB 乘 0.02；46A0F5 fld [esp+2Ch]、46A112 乘 0.015、46A118 加暂存；46A120 fld [esp+14h]、46A13D 乘 0.005、46A143 加暂存。测试版 464E4B～464ECE 同。【会改变行为】（同上面 aOffsetArray[0][x][y].y 那一句）

                aOffsetArray[2][x][y].x += sin(yPhase + aWaveTime1 * 1.5f) * 0.004f + sin(yPhase + aWaveTime2 * 1.5f) * 0.005f;
                aOffsetArray[2][x][y].y += sin(xPhase * 3.0f + aWaveTime4 * 2.5f) * 0.02f + sin(xPhase * 2.0f + aWaveTime3 * 2.5f) * 0.04f + sin(xPhase * 4.0f + aWaveTime5 * 2.5f) * 0.005f;  // 原为 xPhase * 4.0f + aWaveTime5 那一项在左、xPhase * 3.0f + aWaveTime4 那一项在右＝(W5 项 + W3 项) + W4 项。原版 46A1AE～46A253 是 (W4 项 + W3 项) + W5 项、再加原来的值：46A1B2 乘 3.0、46A1B8 fld [esp+40h]、46A1D9 乘 0.02；46A20A 乘 0.04、46A210 加暂存；46A21C 乘 4.0、46A222 fld [esp+14h]、46A245 乘 0.005、46A24B 加暂存、46A24F 加 [esp+10h]。测试版 464F35～464FDA 同。【会改变行为】（同上面 aOffsetArray[0][x][y].y 那一句）
            }
            else
            {
                aOffsetArray[0][x][y].x = 0.0f;
                aOffsetArray[0][x][y].y = 0.0f;
                aOffsetArray[1][x][y].x = 0.0f;
                aOffsetArray[1][x][y].y = 0.0f;
            }
        }
    }
    int aIndexOffsetX[6] = { 0, 0, 1, 0, 1, 1 };
    int aIndexOffsetY[6] = { 0, 1, 1, 0, 1, 0 };

    TriVertex aVertArray[3][150][3];


    for (int x = 0; x < 15; x++)
    {
        for (int y = 0; y < 5; y++)
        {
            for (int aLayer = 0; aLayer < 3; aLayer++)
            {
                TriVertex* pVert = &aVertArray[aLayer][x * 10 + y * 2][0];
                // 原为 for (…; aVertIndex++, pVert++)、循环里写 pVert->…（指向同一个元素）。原版 46A349 lea edi,[…] 之后 46A350 add edi,10h：循环的指针指在 color
                for (int aVertIndex = 0; aVertIndex < 6; aVertIndex++)  // 说明见档尾（PoolEffect::PoolEffectDraw）
                {
                    TriVertex& aVert = pVert[aVertIndex];
                    int aIndexX = x + aIndexOffsetX[aVertIndex];
                    int aIndexY = y + aIndexOffsetY[aVertIndex];
                    // 两支原为 if (aLayer == 2) { 第 2 层 } else { 其余两层 }。原版 46A386 je 46A43D：直落的是其余两层那一支、第 2 层排在后面（46A43D 起），
                    if (aLayer != 2)  //        测试版 465113 je 4651CA 同、测试版的行号也是其余两层在前。条件取反、两支对调，逻辑不变
                    {
                        aVert.color = 0xFFFFFFFFUL;
                        aVert.x = aIndexX * aGridSquareX + 35.0f;
                        aVert.y = aIndexY * aGridSquareY + 279.0f;
                        aVert.u = aOffsetArray[aLayer][aIndexX][aIndexY].x + aIndexX * (1.0f / 15.0f);  // 原为 aIndexX / 15.0f（见下面 aLayer == 2 那一支的说明）

                        aVert.v = aOffsetArray[aLayer][aIndexX][aIndexY].y + aIndexY * 0.2f;  // 原为 aIndexY / 5.0f

                        if (!g->mClipRect.Contains(aVert.x, aVert.y))
                        {

                            aVert.color = 0x00FFFFFFUL;
                        }
                    }
                    else
                    {

                        aVert.x = (704.0f / 15.0f) * aIndexX + 45.0f;
                        aVert.y = 30.0f * aIndexY + 288.0f;
                        aVert.u = aOffsetArray[aLayer][aIndexX][aIndexY].x + aIndexX * (1.0f / 15.0f);  // aOffsetArray[aLayer] 原为 aOffsetArray[2]（这一支 aLayer＝2，同一个元素）。原版 46A443 lea edx,[ebx+2*ebx+60h]、46A488 fld [esp+eax+80h]（测试版 4651D0、465215 同）：下标由 aLayer＝2 算出，不是把常数 2 折进位移（上游的写法编出来是 [esp+eax+680h]）。这一句与下一句、上面另一支的两句原为 aIndexX / 15.0f、aIndexY / 5.0f。原版 PoolEffectDraw 的 46A3E4／46A3F6 与 46A491／46A4A3 四处是 fmul st,st(7)／fmul st,st(5)：乘留在 x87 堆叠上的两个常数，和本函数前面 aOffsetArray[2][x][y].x／.y 那两句同一对（0.0666666701＝先舍入成 float 的 1/15、0.2f）；整个函数里的 fdiv 都不在这四处。测试版也是乘。【会改变行为】水面贴图座标可能差 float 的最后一位
                        aVert.v = aOffsetArray[aLayer][aIndexX][aIndexY].y + aIndexY * 0.2f;  // 原为 aIndexY / 5.0f（见上一句）；aOffsetArray[aLayer] 原为 aOffsetArray[2]（见上一句）

                        if (!g->mClipRect.Contains(aVert.x, aVert.y))
                        {

                            aVert.color = 0x00FFFFFFUL;
                        }
                        else if (aIndexX == 0 || aIndexX == 15 || aIndexY == 0)
                        {

                            aVert.color = 0x20FFFFFFUL;
                        }
                        else if (theIsNight)
                        {

                            aVert.color = 0x30FFFFFFUL;
                        }
                        else
                        {
                            aVert.color = aIndexX > 7 ? 0x80FFFFFFUL : 0xC0FFFFFFUL;  // 上游是 aIndexX <= 7 ? 0xC0FFFFFFUL : 0x80FFFFFFUL，编出 setg / … / add 80FFFFFFh（单档实验）。原版 46A509 cmp ebx,7 / setle al / sub eax,1 / and eax,0C0000000h / add eax,0C0FFFFFFh（测试版 465296 同）：条件取反、两个值对调，结果相同
                        }
                    }
                }
            }
        }
    }







    if (theIsNight)
    {
        g->DrawTrianglesTex(IMAGE_POOL_BASE_NIGHT, aVertArray[0], 150);
        g->DrawTrianglesTex(IMAGE_POOL_SHADING_NIGHT, aVertArray[1], 150);
    }
    else
    {
        g->DrawTrianglesTex(IMAGE_POOL_BASE, aVertArray[0], 150);
        g->DrawTrianglesTex(IMAGE_POOL_SHADING, aVertArray[1], 150);
    }

    UpdateWaterEffect(g);


    D3DInterface* anInterface = ((DDImage*)g->mDestImage)->mDDInterface->mD3DInterface;


    anInterface->CheckDXError(anInterface->mD3DDevice->SetTextureStageState(0, D3DTEXTURESTAGESTATETYPE::D3DTSS_ADDRESSU, D3DTEXTUREADDRESS::D3DTADDRESS_WRAP), "DrawPool");
    anInterface->CheckDXError(anInterface->mD3DDevice->SetTextureStageState(0, D3DTEXTURESTAGESTATETYPE::D3DTSS_ADDRESSV, D3DTEXTUREADDRESS::D3DTADDRESS_WRAP), "DrawPool");
    g->DrawTrianglesTex(mCausticImage, aVertArray[2], 150);
    anInterface->CheckDXError(anInterface->mD3DDevice->SetTextureStageState(0, D3DTEXTURESTAGESTATETYPE::D3DTSS_ADDRESSU, D3DTEXTUREADDRESS::D3DTADDRESS_CLAMP), "DrawPool");
    anInterface->CheckDXError(anInterface->mD3DDevice->SetTextureStageState(0, D3DTEXTURESTAGESTATETYPE::D3DTSS_ADDRESSV, D3DTEXTUREADDRESS::D3DTADDRESS_CLAMP), "DrawPool");




}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- PoolEffect::PoolEffectInitialize ----
// [1051] 原为 new MemoryImage(gSexyAppBase)。原版 469ABC push eax / call 5900F0：不带参数的构造函数
// （ReanimatorCache::MakeBlankMemoryImage 46F2B7、ReanimAtlasMakeBlankMemoryImage 4702C7 的 new MemoryImage() 也调用 5900F0）；它同样令 mApp = gSexyAppBase
//
// ---- PoolEffect::PoolEffectDraw ----
//        循环的指针指在 color（原版 46A349 lea edi / 46A350 add edi,10h，测试版 4650D6／4650DD 同）。写成 pVert[aVertIndex] 才编出这个 add，写成 pVert++ 就没有（单档实验）。pVert、aVertIndex、aVert 的名字是推测的（测试版 PDB 464B60 的局部变量表里没有）