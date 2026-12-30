#include "Precompile.h"  //  机器码与测试版 0.9.9.1029 相同的函数，语句照测试版行号表的行号排（Check(KeyCode) 除外：低一行；末句 return Check(); 在测试版的行号表里是第 60～63 行，即写开的判断）；成段的空行、行尾的说明、档尾的附录都是为此。增删行数不影响 1051。
#include "TypingCheck.h"
#include "../../SexyAppFramework/memmgr.h"  // 测试版这个单元的来源档清单有 memmgr.h；位置是推测的（放在引入区最后）
using namespace Sexy;



// 原为 TypingCheck.h 里的 inline
TypingCheck::TypingCheck()
{
}

TypingCheck::TypingCheck(const std::string& thePhrase)  //0x51C470
{
	SetPhrase(thePhrase);
}

void TypingCheck::SetPhrase(const std::string& thePhrase)  //0x51C4D0
{
	for (int i = 0; i < (int)thePhrase.size(); i++)  // [1051] 原版是有号比较（jl）
	{
		AddChar(thePhrase[i]);
	}
}

void TypingCheck::AddKeyCode(Sexy::KeyCode theCode)  // 名字照测试版 PDB：theKeyCode→theCode
{
	mPhrase.append(1, (char)theCode);
}

void TypingCheck::AddChar(char theChar)  //0x51C510
{
	theChar = (char)tolower(theChar); std::string aCharString(1, theChar);  // [1051] 原为 aCharString(&theChar)（把单一字元的位址当成 C 字串）
	theChar = (char)GetKeyCodeFromName(aCharString); mPhrase += theChar;  // [1051] 原为 AddKeyCode(GetKeyCodeFromName(aCharString))。原版 51C510：51C557 call 5A9AB0 之后 51C55C mov byte ptr [esp+30h],al 先存回 theChar 那一格，51C560 mov ecx,[esp+30h] / push ecx 再传给 append(1, ch)  // 说明见档尾（TypingCheck::AddChar）
}
bool TypingCheck::Check()
{
	if (mRecentTyping.compare(mPhrase) == 0)
	{
		mRecentTyping.clear();
		return true;
	}
	return false;
}
bool TypingCheck::Check(Sexy::KeyCode theCode)  //0x51C5A0  // 名字照测试版 PDB：theKeyCode→theCode
{
	mRecentTyping.append(1, (char)theCode);

	int aLength = mPhrase.size();

	if (aLength == 0)
	{
		return false;
	}

	if (mRecentTyping.size() > aLength)
	{
		mRecentTyping = mRecentTyping.substr(1, aLength);
	}

	return Check();






}

// ======== 档尾的说明 ========
// 正文的行大多照测试版的行号表排，有些地方没有空行可放说明：那些说明写在这里，按函数分段，
// 正文原处的行尾有记号。
//
// ---- TypingCheck::AddChar ----
// 写 mPhrase += theChar，不写 mPhrase.append(1, theChar)：从原版例外处理表在映像里的先后（看来就是 LTCG 产生函数的次序）推测 AddChar 和调用它的 TypingCheck(const std::string&)
//        比“直接调用 append(1, ch)”晚一趟编译＝中间多一层被内联掉的调用；operator+=(char) 只调用 append(1, ch)，内联之后机器码不变
