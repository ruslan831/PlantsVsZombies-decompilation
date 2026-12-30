// This file is included by SWTri.cpp and should not be built directly by the project.

	#if defined(TEXTURED)
	{
		#include "SWTri_GetTexel.cpp"
		
		if (alpha > 0x08)
		{
			#include "SWTri_TexelARGB.cpp"

			#if defined(GLOBAL_ARGB) || defined (TEX_ALPHA) || defined(MOD_ARGB)
			{
				// 加色可以写在这个区块里的前提见 SWTri_Pixel565.cpp 同一处（每一个加色的实例都定义了 GLOBAL_ARGB、TEX_ALPHA、MOD_ARGB 三者之一）
				// 加色版本（NAME_ADDITIVE）和普通版本写在同一个区块里，和 SWTri_Pixel565.cpp 相同（说明与各种写法的结果在那里）。
				//        测试版的行号表（tod_swtri_pixel888.inc）：第 17 行 if (alpha < 0xf0)（只有普通版本有指令）、第 33 行读屏幕像素
				//        （两种版本共用）、第 37、38、44 行是加色的 rb、g、写回，第 48、51、52、59 行是普通版本的四句，第 63 行 else、
				//        第 65 行不透明时直接写入。和公开框架 1.30 比：if (alpha > 0x08)（第 8 行）前面多 1 行，从它到 if (alpha < 0xf0) 多 3 行、
				//        再到读屏幕像素多 1 行，后两处正好是 #if／加色的 if／#else 与 #endif。加色的函数没有 alpha<0xf0 的判断（原版 4B9160 第一个内层循环
				//        4B95DF～4B9665 没有），所以加色时这个条件恒真；加色那一行实际的文字无法从机器码判定，下面的写法是推测
				#if defined(NAME_ADDITIVE)
				if (alpha < 0xf0 || alpha >= 0xf0 || true)
				#else
				if (alpha < 0xf0)
				#endif
				{
					// 贴图颜色（trb、tg）与屏幕像素的读取两种版本共用：加色 BLEND0 乘过 alpha、BLEND1 不乘（原版 4B9160、4BB200），
					//        和普通版本相同。屏幕像素读进 tex（重用变量，公开框架 1.30 也这样写）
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

					tex = *pix;
					#if defined(NAME_ADDITIVE)
					{
						// [1051] 加色：屏幕像素与贴图颜色逐分量相加，溢出（第 8、16、24 位）时饱和成 0xff
						// （原版 4B9160 第一个内层循环 4B95DF～4B9665）。变量名 rb、g 为推测
						// rb 的饱和并进写回的那一句（rb 只指定一次）、g 另外指定：单独编译时 0888 加色的 14 个函数和测试版全部相同。
						//        其他写法算出来的值相同，但有函数的机器码不同：rb、g 各指定两次（rb = (...|rb) & 0xff00ff; g = (...|g) & 0x00ff00;）有 2 个，
						//        只有 rb 指定两次有 2 个，两个都并进写回有 2 个，改用新变量放饱和后的值有 11 个。
						//        g 写成 g |= ...、遮罩放在写回的那一句，和 SWTri_Pixel565.cpp 的写法平行；写成 g = (...|g) & 0x00ff00 也全部相同
						 
						unsigned int	rb = (tex&0xff00ff) + trb;
						unsigned int	g  = (tex&0x00ff00) + tg;
						g |= ((g>>16)&1)*0xff00;
						*pix = 0xFF000000 | ((rb | ((rb>>24)&1)*0xff0000 | ((rb>>8)&1)*0xff) & 0xff00ff) | (g & 0x00ff00);
					}
					#else
					{
						alpha = 0xff - alpha;
						unsigned int	prb = (((tex&0xff00ff) * alpha) >> 8) & 0xff00ff;
						unsigned int	pg  = (((tex&0x00ff00) * alpha) >> 8) & 0x00ff00;
						*pix = 0xFF000000 | ((trb|tg) + (prb|pg));
					}
					#endif
				}
				else
				{
					// 加色的函数走不到这里（上面的条件恒真），但这一支要留着
					*pix = 0xFF000000 | tex;
				}
			}
			#else
			{
				*pix = 0xFF000000 | tex;
			}
			#endif			
		}
	}
	#elif defined(MOD_ARGB)
	{
		if (a > 0xf00000)
		{
			*pix = 0xFF000000 | ((r)&0xff0000)|((g>>8)&0xff00)|((b>>16)&0xff);
		}
		else if (a > 0x080000)
		{
			unsigned int	alpha = a >> 16;
			unsigned int	_rb = ((((r&0xff0000) | (b>>16)) * alpha)>> 8)&0xff00ff;
			unsigned int	_g  =  (((g&0xff0000)            * alpha)>>16)&0x00ff00;
			unsigned int	p = *pix;
			alpha = 0xff - alpha;
			unsigned int	prb = (((p&0xff00ff) * alpha) >> 8) & 0xff00ff;
			unsigned int	pg  = (((p&0x00ff00) * alpha) >> 8) & 0x00ff00;
			*pix = 0xFF000000 | (_rb|_g)+(prb|pg);
		}
	}
	#endif
