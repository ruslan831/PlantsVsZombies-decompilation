#ifndef __MD5_H__
#define __MD5_H__

// [1051] Crypt 模块里的 MD5（原版 5DB4D0～5DBCC5，排在 HashData／HashString／KeyToInt 之后）。照 1051 的机器码写出来；
//        机器码就是公有领域里那份常见的 C 语言 MD5 的样子（16+8+64 字节的 context、little-endian 所以没有 byteReverse、
//        MD5Final 最后的 memset 只清了 sizeof(指标) 个字节），所以结构、函数与参数的名字取它的；结构名 MD5Context 与四个函数名有测试版的公开符号为证（?MD5Init@@YAXPAUMD5Context@@@Z 等），成员名、参数名与文件名是推测的。

struct MD5Context
{
	unsigned long			buf[4];
	unsigned long			bits[2];
	unsigned char			in[64];
};

void MD5Init(MD5Context* ctx);
void MD5Update(MD5Context* ctx, unsigned char* buf, unsigned int len);	// 两个参数不带 const：依 0.9.9.1029 的修饰名
void MD5Final(unsigned char digest[16], MD5Context* ctx);
void MD5Transform(unsigned long buf[4], unsigned long in[16]);

#endif //__MD5_H__
