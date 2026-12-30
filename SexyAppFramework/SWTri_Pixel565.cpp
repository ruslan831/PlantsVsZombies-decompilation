// This file is included by SWTri.cpp and should not be built directly by the project.

	#if defined(TEXTURED)
	{
		#include "SWTri_GetTexel.cpp"
		
		if (alpha > 0x08)
		{
			#include "SWTri_TexelARGB.cpp"

			#if defined(GLOBAL_ARGB) || defined (TEX_ALPHA) || defined(MOD_ARGB)
			{
				// 每一个加色的实例都定义了 GLOBAL_ARGB、TEX_ALPHA、MOD_ARGB 三者之一（28 个加色实例都是），所以加色可以写在这个区块里；
				//        若新增一个三者都没有的加色实例，它不会进到这个区块
				// 加色版本（NAME_ADDITIVE 由 TodDrawTriangleInc.cpp 定义）和普通版本写在同一个区块里。
				//        根据是测试版的行号表（tod_swtri_pixel565.inc）：
				//        第 17 行 if (alpha < 0xf0)（只有普通版本有指令）、第 58 行读屏幕像素（加色与普通版本的指令都挂在这一行）、
				//        第 64、65、68、71 行是加色的 rb、g、rb 饱和、写回，第 78、80 行是普通版本的 rb 与写回，第 85 行 else、
				//        第 87 行不透明时直接写入——加色的几句夹在“读屏幕像素”和普通版本的混色之间，都在 if { ... } else { ... } 里面。
				//        加色的函数没有 alpha<0xf0 的判断（原版 4E3ED0 第一个内层循环 4E4365～4E4411 没有），所以加色时这个条件恒真。
				//        恒真的条件和永远走不到的 else 都不产生指令，但会改变后面几份内层循环与函数开头的寄存器、堆栈分配。
				//        单独编译 Tod_SWTri.cpp（93 个函数）和测试版比：照下面的写法，或写成 ((alpha >> 4) < 0xf || true)，全部相同；
				//        写成 if (true) 有 5 个加色函数不同，写成 if (alpha < 0xf0 || true) 有 2 个，true 前面有三个判断有 2 个；
				//        两个判断里的变量换成 tex 也全部相同，所以看不出用的是哪个变量。
				//        原始码这一行实际的文字无法从机器码判定，下面的写法是推测。
				//        用 C++ 的常数（bool additive）代替 #if 来分开两种版本时，0565 里有这个区块的 28 个函数都不同
				 
				 
				#if defined(NAME_ADDITIVE)
				if (alpha < 0xf0 || alpha >= 0xf0 || true)
				#else
				if (alpha < 0xf0)
				#endif
				{
					// [1051] 公开框架 1.30 的普通版本先把贴图颜色缩成 565，再加上 (((*pix&0xf81f)*((0xff-alpha)>>3))>>5) 的屏幕像素。
					// 原版（4E3150 第一个内层循环 4E35FF～4E36CD）先把屏幕像素展开成 8 位（低位补 1：|0x70007、|0x18），
					// 乘 0xff-alpha 并 +0x80 后右移 8 位，再加上贴图颜色，最后转回 565（4E368B）。变量名 p、ialpha 为推测
					// 贴图颜色先算，缩放后的值与两个和各放进新变量（srb、sg、rb、g）：重用 prb、pg 来存时（做的事相同），单独编译的 0565 普通版本
					//        有 10 个函数和测试版不同。变量名 srb、sg、rb、g 是推测的（测试版 PDB 只记在堆栈上的变量，
					//        0565 的函数里这一段只有 alpha 有记录）；g 遮住外层的 g
					// 贴图颜色（trb、tg）、屏幕像素的读取与展开（p、prb、pg）两种版本共用：加色 BLEND0 乘过 alpha、BLEND1 不乘
					//        （原版 4E3ED0、4E61A0），和普通版本相同
					unsigned int trb, tg;
					#if !defined(LINEAR_BLEND)
					{
						trb = (((tex&0xff00ff) * alpha) >> 8) & 0xff00ff;
						tg  = (((tex&0x00ff00) * alpha) >> 8) & 0x00ff00;
					}
					#else
					{
						trb = tex&0xff00ff;
						tg = tex&0x00ff00;
					}
					#endif
					unsigned int	p = *pix;
					unsigned int	prb = ((((p&0xf800)<<5)|(p&0x001f))<<3)|0x70007;
					unsigned int	pg  = ((p&0x07e0)|0x0018)<<5;
					#if defined(NAME_ADDITIVE)
					{
						// [1051] 加色：展开成 8 位的屏幕像素加上贴图颜色，各分量溢出（第 8、16、24 位）时饱和成 0xff，再转回 565
						// （原版 4E3ED0 第一个内层循环 4E4365～4E4411）。变量名 rb、g 为推测
						 
						unsigned int	rb = prb + trb;
						unsigned int	g  = pg + tg;
						rb |= ((rb>>24)&1)*0xff0000 | ((rb>>8)&1)*0xff;
						g |= ((g>>16)&1)*0xff00;
						*pix = ((g>>5)&0x07e0)|((rb>>3)&0x001f)|((rb>>8)&0xf800);
					}
					#else
					{
						unsigned int	ialpha = 0xff - alpha;
						unsigned int	srb = ((prb * ialpha + 0x80) >> 8) & 0xff00ff;
						unsigned int	sg  = ((pg  * ialpha + 0x80) >> 8) & 0x00ff00;
						unsigned int	rb = srb + trb;
						unsigned int	g  = sg + tg;
						*pix = ((g>>5)&0x07e0)|((rb>>3)&0x001f)|((rb>>8)&0xf800);
					}
					#endif
				}
				else
				{
					// [1051] 公开框架 1.30 是红、绿、蓝的次序；原版（4E36AD～4E36CB）三项 or 的次序是绿、蓝、红
					// 加色的函数走不到这里（上面的条件恒真），但这一支要留着（见上面的说明）
					*pix = ((tex>>5)&0x07e0)|((tex>>3)&0x001f)|((tex>>8)&0xf800);
				}
			}
			#else
			{
				*pix = ((tex>>8)&0xf800)|((tex>>5)&0x07e0)|((tex>>3)&0x001f);
			}
			#endif
		}
	}
	#elif defined(MOD_ARGB)
	{
		if (a > 0xf00000)
		{
			*pix = ((r>>8)&0xf800)|((g>>13)&0x07e0)|((b>>19)&0x001f);
		}
		else if (a > 0x080000)
		{
			unsigned int	alpha = a >> 16;
			unsigned int	_rb = ((((r&0xff0000) | (b>>16)) * alpha)>> 8)&0xff00ff;
			unsigned int	_g  =  (((g&0xff0000)            * alpha)>>16)&0x00ff00;
					_rb = ((_rb>>8)&0xf800)|((_rb>>3)&0x001f);
					_g = ((_g>>5)&0x07e0);
			unsigned int	p = *pix;
					alpha = (0xff - alpha)>>3;
			unsigned int	prb = (((p&0xf81f) * alpha) >> 5) & 0xf81f;
			unsigned int	pg  = (((p&0x07e0) * alpha) >> 5) & 0x07e0;
			*pix = (_rb|_g)+(prb|pg);
		}
	}
	#endif
