#include <cstdint>
#include <cstdio>
#include <iostream>
#include "IHexAssembler.h"
#include "IHexInstruction.h"
#include "IHexInterpreter.h"
#include <chrono>

using namespace IHex;

size_t getTimeNano()
{
	return std::chrono::high_resolution_clock::now().time_since_epoch().count();
}

void ihex_print(IHexInterpreter& ptr, const ConvertedInstruct& instr)
{
	uint8_t* stackPointer = ptr.getStackCounter();
	//move back 8 values and read
	char* text = *(char**)(stackPointer-8);
	printf("%s\n", text);
}

void jitBaseline(IHexInterpreter& ptr, const ConvertedInstruct& instr)
{
	uint64_t& x = ptr.getRegister(0);
	while(x < 1000000)
	{
		x++;
	}
	ptr.getProgramCounter() += 4;
}

void baseline()
{
	uint64_t x = 0;
	while(x < 1000000)
	{
		x++;
	}
}

void increasePC(uint64_t& programCounter)
{
	programCounter++;
}
void simulateJump(uint64_t& programCounter)
{
	programCounter++;
}
void set(uint64_t& x, uint64_t v, uint64_t& programCounter)
{
	x = v;
	programCounter++;
}
void add(uint64_t& x, uint64_t incr, uint64_t& programCounter)
{
	x += incr;
	programCounter++;
}

bool cmp(uint64_t& x, uint64_t v, uint64_t& programCounter)
{
	programCounter++;
	return x < v;
}

void badBaseline()
{
	uint64_t programCounter = 0;
	uint64_t x = 0;
	increasePC(programCounter);
	
	while(true)
	{
		bool end = cmp(x, 1000000, programCounter);
		increasePC(programCounter);
		if(!end)
			break;

		add(x, 1, programCounter);
		increasePC(programCounter);
	}
}

void benchInterpreter()
{
	IHexInterpreter interpreter;
	interpreter.mapExternalFunction("jitBaseline", jitBaseline);

	IHexExecutable program;
	program.externalFunctionMappings.push_back({"jitBaseline", 0});
	program.instructions = {
		IHexInstruction{IHexInstructionName::SET, IHexInterpreter::IHexRegister0, IHexInterpreter::IMMEDIATE_REGISTER, 0, 0},
		// IHexInstruction{IHexInstructionName::EXTERNAL_CALL, IHexInterpreter::IMMEDIATE_REGISTER, 0, 0, 0},
		IHexInstruction{IHexInstructionName::COMPARE_GREAT_EQ_LONG, IHexInterpreter::IHexRegister0, IHexInterpreter::IMMEDIATE_REGISTER, 0, 1000000},
		IHexInstruction{IHexInstructionName::JUMP_ON_SET, IHexInterpreter::IMMEDIATE_REGISTER, 0, 0, 4},
		IHexInstruction{IHexInstructionName::ADD_LONG, IHexInterpreter::IHexRegister0, IHexInterpreter::IHexRegister0, IHexInterpreter::IMMEDIATE_REGISTER, 1},
		IHexInstruction{IHexInstructionName::JUMP, IHexInterpreter::IMMEDIATE_REGISTER, 0, 0, 0}
		// IHexInstruction{IHexInstructionName::EXTERNAL_CALL, IHexInterpreter::IMMEDIATE_REGISTER, 0, 0, 0}
	};

	interpreter.loadProgram(program);

	//convert the baseline C++ function into these low level byte instructions
	size_t totalTime = 0;
	for(int i=0; i<1000; i++)
	{
		interpreter.reset();
		size_t t1 = getTimeNano();
		interpreter.run();
		size_t t2 = getTimeNano();
		// printf("%llu - ", interpreter.getRegister(0));
		totalTime += t2-t1;
	}
	printf("\n");
	printf("Time taken in nanos: %llu\n", totalTime);
	printf("Time taken on average in nanos: %llu\n", totalTime/1000);
	printf("Time taken per loop: %0.5fns\n", ((double)totalTime/1000)/1000000);
	printf("DONE\n");
}

void benchBaseline()
{
	//convert the baseline C++ function into these low level byte instructions
	size_t totalTime = 0;
	for(int i=0; i<1000; i++)
	{
		size_t t1 = getTimeNano();
		baseline();
		size_t t2 = getTimeNano();
		totalTime += t2-t1;
	}
	printf("Time taken in nanos: %llu\n", totalTime);
	printf("Time taken on average in nanos: %llu\n", totalTime/1000);
	printf("DONE\n");
}

void benchBadBaseline()
{
	//convert the baseline C++ function into these low level byte instructions
	size_t totalTime = 0;
	for(int i=0; i<1000; i++)
	{
		size_t t1 = getTimeNano();
		badBaseline();
		size_t t2 = getTimeNano();
		totalTime += t2-t1;
	}
	printf("Time taken in nanos: %llu\n", totalTime);
	printf("Time taken on average in nanos: %llu\n", totalTime/1000);
	printf("DONE\n");
}
int main(int argc, char** argv)
{
	if(argc == 1)
	{
		std::cout << "IHex Version 0.3" << std::endl;
		std::cout << "-assemble:		Attempts to assemble the source text file provided to an output that can be interpreted later" << std::endl;
		std::cout << "-interpret:		Attempts to interpret the source assembled file provided" << std::endl;
		std::cout << "-benchmark:		Runs a premade benchmark for the interpreter and outputs the time taken" << std::endl;
	}
	else if(argc >= 2)
	{
		std::string arg1 = argv[1];
		if(arg1 == "-assemble" && argc >= 4)
		{
			IHexExecutable output = IHexAssembler::assembleFile(argv[2]);
			IHexAssembler::writeOutToFile(argv[3], output);
		}
		else if(arg1 == "-interpret" && argc >= 3)
		{
			IHexInterpreter interpreter;
			interpreter.mapExternalFunction("print", ihex_print);

			IHexExecutable program = IHexAssembler::readFromFile(argv[2]);
			interpreter.loadProgram(program);
			interpreter.reset();
			interpreter.run();

			printf("DONE\n");

			printf("STACK DUMP: \n\n");
			std::vector<uint8_t>& stackArr = interpreter.getStack();
			for(int i=0; i<16; i++)
			{
				printf("%02x ", stackArr[i]);
			}
			
		}
		else if(arg1 == "-benchmark")
		{
			benchInterpreter();
		}
		else
		{
			printf("Failed. May not be enough arguments\n");
		}
	}
	// benchInterpreter(); //compile with -O2 - 6434525ns on avg
	// benchBaseline(); //compile with no optimizations - 283898ns on avg
	// benchBadBaseline(); //compile with no optimizations - 4928518ns on avg
	return 0;
}

//clang++ -g -O2 -I include src/*.cpp -o IHex.exe