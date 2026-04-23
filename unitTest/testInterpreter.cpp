#include "IHexAssembler.h"
#include "IHexInstruction.h"
#include "IHexInterpreter.h"
#include <catch_amalgamated.hpp>
using namespace IHex;

TEST_CASE("Test Basic Operation", "[IHEX Interpreter]")
{
	IHexInterpreter testInterpreter;
	//Set operation
	SECTION("SET")
	{
		IHexExecutable exe;
		exe.instructions = {{SET, IHexInterpreter::IHexRegister0, IHexInterpreter::IMMEDIATE_REGISTER, 0, 102915}};
		testInterpreter.loadProgram(exe);
		testInterpreter.run();

		REQUIRE(testInterpreter.getRegister(0) == 102915);
	}

	//Add operations
	SECTION("ADD")
	{
		IHexExecutable exe;
		exe.instructions = {{SET, IHexInterpreter::IHexRegister0, IHexInterpreter::IMMEDIATE_REGISTER, 0, 200},
		{ADD_BYTE, IHexInterpreter::IHexRegister0, IHexInterpreter::IMMEDIATE_REGISTER, 0, 127}};
		testInterpreter.loadProgram(exe);
		testInterpreter.run();

		REQUIRE(testInterpreter.getRegister(0) == 0x47); //overflow on byte. Register may have unnecessary things in it afterwards in some cases but here it should never have that.

		
		exe.instructions = {{SET, IHexInterpreter::IHexRegister0, IHexInterpreter::IMMEDIATE_REGISTER, 0, 0x6947},
		{ADD_SHORT, IHexInterpreter::IHexRegister0, IHexInterpreter::IMMEDIATE_REGISTER, 0, 0xE10C}};
		testInterpreter.loadProgram(exe);
		testInterpreter.run();

		REQUIRE(testInterpreter.getRegister(0) == 0x4A53); //overflow on short. Register may have unnecessary things in it afterwards in some cases but here it should never have that.

		
		//Add 1.78 + 2.13
		exe.instructions = {{SET, IHexInterpreter::IHexRegister0, IHexInterpreter::IMMEDIATE_REGISTER, 0, 0x3fe3d70a}, //1.78 in hex
		{ADD_FLOAT, IHexInterpreter::IHexRegister0, IHexInterpreter::IMMEDIATE_REGISTER, 0, 0x400851ec}}; //2.13 in hex
		testInterpreter.loadProgram(exe);
		testInterpreter.run();

		float finalValue = *(float*)&testInterpreter.getRegister(0);
		float expectedValue = 1.78f + 2.13f;
		REQUIRE(finalValue == expectedValue); //overflow on byte. Register may have unnecessary things in it afterwards in some cases but here it should never have that.
	}
	
	//Can pop from stack and store data at that location
	SECTION("STATIC STACK READ AND STORE")
	{
		int testValue = -1;
		IHexExecutable exe;
		for(int i=0; i<8; i++)
			exe.staticDataSection.push_back(0);
		*(int**)exe.staticDataSection.data() = &testValue;

		exe.instructions = {
		{SET, IHexInterpreter::IHexRegister0, IHexInterpreter::IMMEDIATE_REGISTER, 0, 102915},
		{SUBTRACT_LONG, IHexInterpreter::IHexRegister1, IHexInterpreter::STACK_POINTER, IHexInterpreter::IMMEDIATE_REGISTER, 8},
		{LOAD_LONG, IHexInterpreter::IHexRegister1, IHexInterpreter::IHexRegister1, 0, 0},
		{STORE_LONG, IHexInterpreter::IHexRegister1, IHexInterpreter::IHexRegister0, 0, 0}
	};
		testInterpreter.loadProgram(exe);
		testInterpreter.run();

		REQUIRE(testValue == 102915);
	}
}

TEST_CASE("Test Load Program Functionality", "[IHEX Interpreter]")
{
	IHexInterpreter testInterpreter;
	SECTION("Approximate cos(0.5)")
	{
		//approximate cosine for values <= PI/4. Exact approximation utilized in SEML for SIMD but converted
		IHexExecutable exe = IHexAssembler::assembleInline(R"V0N0(
			.data:
				const double ActualInput=0.5
				
			.text:
				SET %R0 ActualInput
				SET %R3 1.0 #The output
				
				MULTIPLY_DOUBLE %R0 %R0 %R0
				SET %R1 %R0

				#Iteration1
				DIVIDE_DOUBLE %R2 %R1 2.0
				SUBTRACT_DOUBLE %R3 %R3 %R2
				MULTIPLY_DOUBLE %R1 %R0 %R1
				
				#Iteration2
				DIVIDE_DOUBLE %R2 %R1 24.0
				ADD_DOUBLE %R3 %R3 %R2
				MULTIPLY_DOUBLE %R1 %R0 %R1
				
				#Iteration3
				DIVIDE_DOUBLE %R2 %R1 720.0
				SUBTRACT_DOUBLE %R3 %R3 %R2
				MULTIPLY_DOUBLE %R1 %R0 %R1
				
				#Iteration4
				DIVIDE_DOUBLE %R2 %R1 40320.0
				ADD_DOUBLE %R3 %R3 %R2
				MULTIPLY_DOUBLE %R1 %R0 %R1
				
				#Iteration5
				DIVIDE_DOUBLE %R2 %R1 362880.0
				SUBTRACT_DOUBLE %R3 %R3 %R2

				SET %R0 %R3
		)V0N0");

		testInterpreter.loadProgram(exe);
		testInterpreter.run();

		double output = *(double*)&testInterpreter.getRegister(0);
		double error = output - cos(0.5);
		REQUIRE(error <= 1E-6);
	}

	SECTION("Standard Benchmark used for speed validation")
	{
		//approximate cosine for values <= PI/4. Exact approximation utilized in SEML for SIMD but converted
		IHexExecutable exe = IHexAssembler::assembleInline(R"V0N0(
			.text:
				SET %R0 0
				LOOP_START:
					COMPARE_GREAT_EQ_ULONG %R0 10000
					JUMP_ON_SET LOOP_END
					ADD_LONG %R0 %R0 1
					JUMP LOOP_START
				LOOP_END:
		)V0N0");

		testInterpreter.loadProgram(exe);
		testInterpreter.run();

		REQUIRE(testInterpreter.getRegister(0) == 10000);
	}

	SECTION("External Function Calls")
	{
		//Sends a message back to the caller for them to read.
		std::string messageReceived = "";
		IHexExecutable exe = IHexAssembler::assembleInline(R"V0N0(
			.data:
				import sendMSG
				char[] message="Hello World"

			.text:
				PUSH_LONG message
				EXTERNAL_CALL sendMSG
		)V0N0");

		testInterpreter.mapExternalFunction("sendMSG", [&messageReceived](IHexInterpreter& interpreter, const ConvertedInstruct& instr) ->void{
			//Note that to read this, you have to get it off of the stack manually.
			char** startOfString = (char**)(interpreter.getStackCounter()-8);
			messageReceived = *startOfString;
		});
		testInterpreter.loadProgram(exe);
		testInterpreter.run();

		REQUIRE(messageReceived == "Hello World");
	}

	SECTION("Internal Function Calls")
	{
		//Utilizing the new trap functionality, call the internal functions from outside.
		//Those can then send a message to the caller.
		std::string messageReceived = "";
		IHexExecutable exe = IHexAssembler::assembleInline(R"V0N0(
			.data:
				import sendMSG
				export Function1
				export Function2
				char[] message1="Function1 Called"
				char[] message2="Function2 Called"

			.text:
				Function1:
					PUSH_LONG message1
					EXTERNAL_CALL sendMSG
					PULL_LONG %R0
					RETURN
				Function2:
					PUSH_LONG message2
					EXTERNAL_CALL sendMSG
					PULL_LONG %R0
					RETURN
		)V0N0");

		testInterpreter.mapExternalFunction("sendMSG", [&messageReceived](IHexInterpreter& interpreter, const ConvertedInstruct& instr) ->void{
			char** startOfString = (char**)(interpreter.getStackCounter()-8);
			messageReceived = *startOfString;
		});
		
		testInterpreter.loadProgram(exe);
		
		//CALL FUNCTION 1
		auto it1 = testInterpreter.getInternalFunctions().find("Function1");
		REQUIRE(it1 != testInterpreter.getInternalFunctions().end());

		bool state = testInterpreter.run(it1->second);
		REQUIRE(state == IHexInterpreter::INTERRUPT_RAISED);
		REQUIRE(messageReceived == "Function1 Called");
		
		//CALL FUNCTION 2
		it1 = testInterpreter.getInternalFunctions().find("Function2");
		REQUIRE(it1 != testInterpreter.getInternalFunctions().end());

		state = testInterpreter.run(it1->second);
		REQUIRE(state == IHexInterpreter::INTERRUPT_RAISED);
		REQUIRE(messageReceived == "Function2 Called");
	}
}
//{0x000001d5044ffc40}