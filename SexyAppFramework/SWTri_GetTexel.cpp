// This file is included by SWTri.cpp and should not be built directly by the project.

	unsigned int tex;
	#if !defined(LINEAR_BLEND)
	{
		unsigned int	t_pos = ((v)>>16)*tex_pitch + ((u)>>16);
		tex = t_pos<tex_endpos?pTexture[t_pos]:0;
	}
	#else
	{
		int umid = u-0x8000;
		int vmid = v-0x8000;
		// [1051] 公开框架 1.30 用 FixedFloor 取整，四个取样点各以 t_pos<tex_endpos 判断是否越界。
		// 原版（48E6F0 第一个内层循环 48EBFA～48ECEA）：坐标不大于 0 时取整结果为 0、也不往右（往下）取；
		// 已到最后一列（最后一行，用 tex_height）时不往右（往下）取；四个取样点（48EC74、48EC83、48EC90、48ECEA）不判断越界。
		// 变量 aUStep、aVStep 是往右、往下的位移：1 或 0、tex_pitch 或 0；名字和型别（unsigned）照测试版 1029 的 PDB（Tod_SWTri.obj，例 4F63C0）。
		// 写成巢状的 if／else 是照测试版的行号表（tod_swtri_gettexel.inc）：第 46 行 if (umid > 0)、第 48 行取整、第 50 行比较、
		//        第 59 行 else、第 61／62 行两个 0；第 65 行 if (vmid > 0)、第 69 行比较、第 78 行 else、第 80／81 行两个 0。
		//        照这样写，单独编译时 Tod_SWTri.cpp 的 93 个函数和测试版全部相同；内层的 if／else 写成条件运算
		//        （aUStep = (umidfloor>>16) < tex_pitch-1; aVStep = (vmidfloor>>16) < tex_height-1 ? tex_pitch : 0;）时值相同，
		//        但有 24 个函数的机器码不同
		int umidfloor, vmidfloor;
		unsigned int aUStep, aVStep;
		if (umid > 0)
		{
			umidfloor = umid & 0xffff0000;
			if ((umidfloor>>16) < tex_pitch-1)
			{
				aUStep = 1;
			}
			else
			{
				aUStep = 0;
			}
		}
		else
		{
			umidfloor = 0;
			aUStep = 0;
		}
		if (vmid > 0)
		{
			vmidfloor = vmid & 0xffff0000;
			if ((vmidfloor>>16) < tex_height-1)
			{
				aVStep = tex_pitch;
			}
			else
			{
				aVStep = 0;
			}
		}
		else
		{
			vmidfloor = 0;
			aVStep = 0;
		}

		unsigned int	t_pos = (vmidfloor>>16)*tex_pitch + (umidfloor>>16);

		unsigned int	t00 = pTexture[t_pos];
		unsigned int	t10 = pTexture[t_pos+aUStep];
		unsigned int	t01 = pTexture[t_pos+aVStep];
		unsigned int	t11 = pTexture[t_pos+aVStep+aUStep];

		int aUFactor = ((umid-umidfloor) & 0xFFFE) + 1; // aUFactor needs to be between 1 and 0xFFFF to avoid overflow
		int aVFactor = ((vmid-vmidfloor) & 0xFFFE) + 1; // ditto for aVFactor
		int a00 = ((t00 >> 24) * ((ulong) ((0x10000  - aUFactor) * (0x10000  - aVFactor)) >> 16)) >> 16;
		int a10 = ((t10 >> 24) * ((ulong) ((           aUFactor) * (0x10000  - aVFactor)) >> 16)) >> 16;
		int a01 = ((t01 >> 24) * ((ulong) ((0x10000  - aUFactor) * (           aVFactor)) >> 16)) >> 16;
		int a11 = ((t11 >> 24) * ((ulong) ((           aUFactor) * (           aVFactor)) >> 16)) >> 16;
		unsigned int r = (((t00&0x00FF0000)*a00 + (t10&0x00FF0000)*a10 + (t01&0x00FF0000)*a01 + (t11&0x00FF0000)*a11)>>8)&0xFF0000;
		unsigned int g = (((t00&0x0000FF00)*a00 + (t10&0x0000FF00)*a10 + (t01&0x0000FF00)*a01 + (t11&0x0000FF00)*a11)>>8)&0x00FF00;
		unsigned int b = (((t00&0x000000FF)*a00 + (t10&0x000000FF)*a10 + (t01&0x000000FF)*a01 + (t11&0x000000FF)*a11)>>8)&0x0000FF;
		unsigned int a = ((a00 + a10 + a01 + a11)<<24)&0xFF000000;

		tex = a|r|g|b;
	}
	#endif

	unsigned int	alpha;
	#if defined (TEX_ALPHA)
		alpha = tex>>24;
	#else
		alpha = 0xFF;
	#endif

