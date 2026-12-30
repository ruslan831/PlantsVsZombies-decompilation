// CryptBuild: the Crypt module as its own compilation unit, as in 1051 and the beta.
// 1051: BigInt -> RegKey -> md5 at 5D9D40..5DB650, linked right after PakInterface; its own .data starts at 69CC18
// with CryptBuild's own _bad_alloc_Message, then 69CC1C aKeyLetters (see ..\Crypt\RegKey.cpp line 8).
// Beta 0.9.9.1029: sexyappframework:CryptBuild.obj (PDB module 74, "no dbg info | security checks"); the file name
// follows that object name, the folder of the original file is not known (guess).
//
//
// This file is compiled on its own and linked right after paklib\pakinterface.cpp.
 
#include "..\Crypt\BigInt.cpp"
#include "..\Crypt\RegKey.cpp"
#include "..\Crypt\md5.cpp"
