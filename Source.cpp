//#define _DLL_MODE_



#ifdef _DLL_MODE_

#include "windows.h"

BOOL APIENTRY DllMain(HMODULE hModule,
	DWORD  ul_reason_for_call,
	LPVOID lpReserved
	)
{
	switch (ul_reason_for_call)
	{
	case DLL_PROCESS_ATTACH:
	case DLL_THREAD_ATTACH:
	case DLL_THREAD_DETACH:
	case DLL_PROCESS_DETACH:
		break;
	}
	return TRUE;
}



#else

#include "Computer Logic Elements\Computer.h"
#include "Log.h"
#include "Utils.h"
#include "Assembler Program\StringUtils.h"
#include "Computer Logic Elements\Computer.h"
#include "Assembler Program\ProgramRunning.h"
#include <iostream>
#include "Computer Logic Elements\ComputerLogicElement.h"
#include "Computer Logic Elements\ComputerLogicBuffer.h"
using namespace std;

int main()
{
  Log::initLog();

  Computer::instance();

  /*********************************************************/
 // string str = "101 \n 5 \n 98 2000\n99 1000\n 101 LDA 98\n102 ADD 99 \n 103 STA 100";
 // string str = "100 \n 7 \n 99 110\n 100 LDX 99 \n 101 LDA 1 0\n102 SUB 1 1 \n 103 STA 1 2 \n 110 300 \n 111 200";
 // string str = "100 \n 6 \n 98  10\n 99  60 \n 100 LDA 98 \n101 SHL  \n 102 CMP 99 \n 103 JL 101 ";
 // string str = "100 \n 9 \n 99  1\n 100 LDA 0 106 \n101 CMP 0 107  \n 102 JE 108 \n 103 ADD 99 \n 104 STA 106 \n 105 JMP 100 \n 106 10 \n 107 20";
  string str = "100 \n 15 \n 94 1 \n 95 0 \n 96 111 \n 97 10 \n 100 LDX 96 \n 101 LDA 95 \n 102 ADD 94 \n 103 CMP 97 \n 104 JG 120 \n 105 STA 1 0 \n 106 STA 95 \n 107 LDA 96 \n 108 ADD 94 \n 109 STA 96 \n 110 JMP 100";


  CompiledProgram *cp = Compiler::getCompiledProgram(str);

  //  AssemblerCommand *ac;
  //  AssemblerLine *al = ((AssemblerLine*)cp->compiledProgram[2]);
  //  ac = (AssemblerCommand*)al->getAssembler()->getValue();
  //  delete ac;

  ProgramRunning *pr = new ProgramRunning(cp);
  pr->LoadProgToMemory();

  pr->Run();

  delete pr;
  delete cp;
  /*********************************************************/

	/*end of run*/
	char c = getchar();
	return 0;
}

#endif