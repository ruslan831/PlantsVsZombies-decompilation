#include "Flags.cpp"
#include "XMLParser.cpp"
#include "SexyMatrix.cpp"
#include "SEHCatcher.cpp"
#include "PropertiesParser.cpp"
#include "PerfTimer.cpp"
#include "MTRand.cpp"
#include "KeyCodes.cpp"
// [1051] 原版多的模块（见 InternetManager.h）。原版里它的函数（5A9BD0 起）就排在 HTTPTransfer（5ABA40 起）前面，和上游 MiscBuild.cpp 的次序相同
#include "InternetManager.cpp"
#include "HTTPTransfer.cpp"
// [1051] 原版多的类别（见 WinInetHTTPTransfer.h；这个 .cpp 的档名是推测的）。原版里它的函数（5AD110 起）紧接在 HTTPTransfer（5ABA40 起）之后、DirectXErrorString（5AE180 起）之前
#include "WinInetHTTPTransfer.cpp"
#include "DirectXErrorString.cpp"
#include "Debug.cpp"
#include "CritSect.cpp"
#include "Common.cpp"
// [1051] 原为 #include "Buffer.cpp"。1051 与测试版的 Buffer 都是独立的编译单元：1051 的 Buffer::* 25 个函数 5D60A0～5D69D0（标头的 COMDAT 到 5D6CE0）排在 PopDRMComm 之后、SWTri 之前，.data 69CC2C 有它自己的 _bad_alloc_Message；测试版是 sexyappframework:Buffer.obj。这里也单独编译，连结次序相同
// [1051] 原版多的模块（见 BetaSupport.h）。上游 MiscBuild.cpp 把它排在 Buffer.cpp 之后、ResourceManager.cpp 之前；原版里它的函数在 5B18B0～5B386B
#include "BetaSupport.cpp"
#include "ResourceManager.cpp"
#include "ModVal.cpp"
#include "DescParser.cpp"
#include "Ratio.cpp"
// [1051] 原版多的缓存模块（见 SexyCache.h）。原版里它的函数（5BA7F0 起）排在 Ratio（5BA7A0 起）之后、EncodingParser（5BB050 起）之前
#include "SexyCache.cpp"
// [1051] 原版多的类（见 EncodingParser.h）。原版里它的函数（5BB050 起）排在 DescParser（5B8B60 起）、Ratio（5BA7A0 起）之后
#include "EncodingParser.cpp"
// [1051] 原版的 Crypt 模块（见 ..\Crypt\BigInt.h、RegKey.h、md5.h）不在这里，它是独立的编译单元 CryptBuild.cpp：
//        1051 的 BigInt → RegKey → md5 在 5D9D40～5DB650，排在 PakInterface 之后，
//        .data 69CC18 是它自己的 _bad_alloc_Message、69CC1C 是 aKeyLetters；
//        测试版是 sexyappframework:CryptBuild.obj