PlantsVsZombies-decompilation
this is a decompilation of the game plants vs zombies version 1.0.0.1051 this project used to be a project by user kopie https://github.com/rspforhp

## Binary-verified fixes

This fork contains fixes corrected against Plants vs. Zombies 1.0.0.1051. See [已经修改的反汇编项目 bug 合集](./已经修改的反汇编项目bug合集.md).

## Source reworked against version 1.0.0.1051

The source here has been reworked against the English version 1.0.0.1051 and the debug information of the beta version 0.9.9.1029. It is the source in `ML4/src/` of [3-AI-ML-Progress](https://github.com/mint20170603/3-AI-ML-Progress), as of commit `0b654c1`. Of the 851 files there, 849 are the same here apart from line ends. The other two belong to the Visual Studio project, and we updated them for this repository.

- **How close it is.** That project builds this source with Visual C++ 2005 SP1 and compares the result with the original. Under its rules for pairing functions and normalizing addresses, the machine code matches, and so does the content of the executable that does not depend on addresses. Most addresses still differ. [Its report](https://github.com/mint20170603/3-AI-ML-Progress/blob/main/ML-Progress.md) has the details.
- **How to build and check it.** Use that repository. It has the compiler, the build tools and the checks.
- **Not everything is proven.** Some declarations, constants and names are our own choice. [This list](https://github.com/mint20170603/3-AI-ML-Progress/blob/main/docs/builds.md#what-is-invented-in-the-regular-build) names what we invented, and comments in the source mark these places.
- **Comments.** Our comments are in Simplified Chinese. `[1051]` marks code that follows the machine code of the original. [This guide](https://github.com/mint20170603/3-AI-ML-Progress/blob/main/docs/source.md) explains the words. In these comments, a path such as `docs/...` belongs to that repository.
- **Blank lines.** They keep most of the code on the line numbers of the beta, so please do not reformat the files.
- **Earlier fixes.** The fixes listed above are still in the source, but some passages are written differently now. Two entries of that list no longer fit its text. For number 17, the unused parameter is back, because the beta has it. For number 47, the card is set before the number of slots, as in the original. The text comparisons in `tools/verify_binary_corrections.ps1` follow the new wording.
- **Visual Studio.** The project of `PlantsVsZombies.sln` lists the new files. `Debug|x86` built without errors with Visual Studio 2022. This only shows that the source compiles there, not that the result matches the original. We did not start that program. The old build output in `SexyAppFramework/DebugVS2005/` was not made from this source.
