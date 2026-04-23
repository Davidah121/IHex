#pragma once
#include <cstdint>
#include <vector>
#include <unordered_map>
#include "IHexInstruction.h"
#include "IHexAssembler.h"

#define IHEX_STATIC_INSTRUCTION(name) static void name(IHexInterpreter&, const ConvertedInstruct&)

namespace IHex
{
	class IHexInterpreter;
	class IHexLinker;

	struct ConvertedInstruct
	{
		void (*instrCall)(IHexInterpreter&, const ConvertedInstruct&);
		uint8_t operand1;
		uint8_t operand2;
		uint8_t operand3;
		uint64_t immediate;
		uint32_t counter;
	};

	typedef void (*StaticInstruction)(IHexInterpreter&, const ConvertedInstruct&);

	class IHexInterpreter
	{
	public:

		static const uint8_t IHexRegister0 = 0;
		static const uint8_t IHexRegister1 = 1;
		static const uint8_t IHexRegister2 = 2;
		static const uint8_t IHexRegister3 = 3;
		static const uint8_t IHexRegister4 = 4;
		static const uint8_t IHexRegister5 = 5;
		static const uint8_t IHexRegister6 = 6;
		static const uint8_t IHexRegister7 = 7;

		//Special registers
		static const uint8_t IHexReturnRegister = 8;
		static const uint8_t STACK_POINTER = 9;
		static const uint8_t IMMEDIATE_REGISTER = 10;
		static const uint8_t TOTAL_REGISTERS = 11;
		static const uint8_t STACK_DELAYED_REGISTER = 0xFF; //Special symbol that gets converted back into an Immediate Register but converts the stored immediate value to a stack pointer

		static const bool INTERRUPT_RAISED = false;
		static const bool PROGRAM_COMPLETED = true;
		
		IHexInterpreter();

		//no copy allowed
		IHexInterpreter(const IHexInterpreter&) = delete;
		IHexInterpreter& operator=(const IHexInterpreter&) = delete;

		//move allowed
		IHexInterpreter(IHexInterpreter&&) = default;
		IHexInterpreter& operator=(IHexInterpreter&&) = default;

		~IHexInterpreter();

		void loadProgram(const IHexExecutable& program);

		/**
		* @brief Runs instructions from a given program. Runs until completion or an interrupt is called
		* 		Upon an interrupt being called, the function will return FALSE.
		*		If the program falls off (meaning it goes past the total number of instructions whether through a jump or natural means), returns TRUE
		* 
		*/
		bool run(ConvertedInstruct* startPoint = nullptr);

		/**
		* @brief Resets the stack and registers to an initial state. That state is all zeros and an empty stack
		* 
		*/
		void reset();

		void mapExternalFunction(const std::string& functionName, const std::function<void(IHexInterpreter&, const ConvertedInstruct&)>& func);

		uint64_t& getRegister(unsigned char loc);

		ConvertedInstruct*& getProgramCounter();
		std::vector<ConvertedInstruct>& getInstructions();
		uint8_t*& getStackCounter();
		std::vector<uint8_t>& getStack();

		const std::unordered_map<std::string, ConvertedInstruct*>& getInternalFunctions();
		
	private:
		uint64_t staticDataSize = 0;
		ConvertedInstruct* programCounter;
		uint8_t* stackCounter;
		uint64_t registers[TOTAL_REGISTERS]; //8 freely usable registers. 2 reserved for immediate value and stack pointer
		bool flag;

		//New stuff for the trap functionality
		bool interruptSet = false;
		ConvertedInstruct* actualStartOfInstructions = nullptr;

		void executeInstruction(const ConvertedInstruct& instr);
		
		void loadInstructions(const std::vector<IHexInstruction>& instructions);

		uint64_t rotateLeft(uint64_t value, uint64_t rotationAmount);
		uint64_t rotateRight(uint64_t value, uint64_t rotationAmount);
		uint8_t pullByte();
		uint16_t pullShort();
		uint32_t pullInt();
		uint64_t pullLong();
		void pushByte(uint8_t v);
		void pushShort(uint16_t v);
		void pushInt(uint32_t v);
		void pushLong(uint64_t v);
		

		void saveState();
		void restoreState();
		
		std::vector<ConvertedInstruct> instructions;
		
		//Linker stuff
		std::vector<IHexExtFunctionMapping> externFunctionNames;
		std::unordered_map<std::string, std::function<void(IHexInterpreter&, const ConvertedInstruct&)>> externFunctions;
		std::unordered_map<std::string, ConvertedInstruct*> internalFunctions;
		
		std::vector<uint8_t> stack;
		std::vector<ConvertedInstruct*> returnStack;

		static StaticInstruction const IHexFunctionCalls[256];


		//list of private static internal calls
		IHEX_STATIC_INSTRUCTION(ihex_noop); IHEX_STATIC_INSTRUCTION(ihex_set); IHEX_STATIC_INSTRUCTION(ihex_clear_flag); IHEX_STATIC_INSTRUCTION(ihex_set_flag); IHEX_STATIC_INSTRUCTION(ihex_save_flag); IHEX_STATIC_INSTRUCTION(ihex_save_state); IHEX_STATIC_INSTRUCTION(ihex_restore_state);
		IHEX_STATIC_INSTRUCTION(ihex_add_byte); IHEX_STATIC_INSTRUCTION(ihex_add_short); IHEX_STATIC_INSTRUCTION(ihex_add_int); IHEX_STATIC_INSTRUCTION(ihex_add_long); IHEX_STATIC_INSTRUCTION(ihex_add_float); IHEX_STATIC_INSTRUCTION(ihex_add_double);
		IHEX_STATIC_INSTRUCTION(ihex_sub_byte); IHEX_STATIC_INSTRUCTION(ihex_sub_short); IHEX_STATIC_INSTRUCTION(ihex_sub_int); IHEX_STATIC_INSTRUCTION(ihex_sub_long); IHEX_STATIC_INSTRUCTION(ihex_sub_float); IHEX_STATIC_INSTRUCTION(ihex_sub_double);
		IHEX_STATIC_INSTRUCTION(ihex_mul_byte); IHEX_STATIC_INSTRUCTION(ihex_mul_short); IHEX_STATIC_INSTRUCTION(ihex_mul_int); IHEX_STATIC_INSTRUCTION(ihex_mul_long); IHEX_STATIC_INSTRUCTION(ihex_mul_float); IHEX_STATIC_INSTRUCTION(ihex_mul_double);
		IHEX_STATIC_INSTRUCTION(ihex_div_byte); IHEX_STATIC_INSTRUCTION(ihex_div_ubyte); IHEX_STATIC_INSTRUCTION(ihex_div_short); IHEX_STATIC_INSTRUCTION(ihex_div_ushort); IHEX_STATIC_INSTRUCTION(ihex_div_int); IHEX_STATIC_INSTRUCTION(ihex_div_uint); IHEX_STATIC_INSTRUCTION(ihex_div_long); IHEX_STATIC_INSTRUCTION(ihex_div_ulong); IHEX_STATIC_INSTRUCTION(ihex_div_float); IHEX_STATIC_INSTRUCTION(ihex_div_double);
		IHEX_STATIC_INSTRUCTION(ihex_mod_byte); IHEX_STATIC_INSTRUCTION(ihex_mod_ubyte); IHEX_STATIC_INSTRUCTION(ihex_mod_short); IHEX_STATIC_INSTRUCTION(ihex_mod_ushort); IHEX_STATIC_INSTRUCTION(ihex_mod_int); IHEX_STATIC_INSTRUCTION(ihex_mod_uint); IHEX_STATIC_INSTRUCTION(ihex_mod_long); IHEX_STATIC_INSTRUCTION(ihex_mod_ulong);
		IHEX_STATIC_INSTRUCTION(ihex_and); IHEX_STATIC_INSTRUCTION(ihex_or); IHEX_STATIC_INSTRUCTION(ihex_xor); IHEX_STATIC_INSTRUCTION(ihex_shift_left); IHEX_STATIC_INSTRUCTION(ihex_shift_right); IHEX_STATIC_INSTRUCTION(ihex_rotate_left); IHEX_STATIC_INSTRUCTION(ihex_rotate_right); IHEX_STATIC_INSTRUCTION(ihex_negate);
		IHEX_STATIC_INSTRUCTION(ihex_jump); IHEX_STATIC_INSTRUCTION(ihex_jump_on_set); IHEX_STATIC_INSTRUCTION(ihex_jump_relative); IHEX_STATIC_INSTRUCTION(ihex_jump_relative_on_set); IHEX_STATIC_INSTRUCTION(ihex_return); IHEX_STATIC_INSTRUCTION(ihex_call); IHEX_STATIC_INSTRUCTION(ihex_call_on_set);

		IHEX_STATIC_INSTRUCTION(ihex_external_call); IHEX_STATIC_INSTRUCTION(ihex_external_call_on_set);
		IHEX_STATIC_INSTRUCTION(ihex_compare_equals); IHEX_STATIC_INSTRUCTION(ihex_compare_not_equals);

		IHEX_STATIC_INSTRUCTION(ihex_compare_less_byte); IHEX_STATIC_INSTRUCTION(ihex_compare_less_ubyte); IHEX_STATIC_INSTRUCTION(ihex_compare_less_short); IHEX_STATIC_INSTRUCTION(ihex_compare_less_ushort); IHEX_STATIC_INSTRUCTION(ihex_compare_less_int); IHEX_STATIC_INSTRUCTION(ihex_compare_less_uint); IHEX_STATIC_INSTRUCTION(ihex_compare_less_long); IHEX_STATIC_INSTRUCTION(ihex_compare_less_ulong); IHEX_STATIC_INSTRUCTION(ihex_compare_less_float); IHEX_STATIC_INSTRUCTION(ihex_compare_less_double);
		IHEX_STATIC_INSTRUCTION(ihex_compare_less_eq_byte); IHEX_STATIC_INSTRUCTION(ihex_compare_less_eq_ubyte); IHEX_STATIC_INSTRUCTION(ihex_compare_less_eq_short); IHEX_STATIC_INSTRUCTION(ihex_compare_less_eq_ushort); IHEX_STATIC_INSTRUCTION(ihex_compare_less_eq_int); IHEX_STATIC_INSTRUCTION(ihex_compare_less_eq_uint); IHEX_STATIC_INSTRUCTION(ihex_compare_less_eq_long); IHEX_STATIC_INSTRUCTION(ihex_compare_less_eq_ulong); IHEX_STATIC_INSTRUCTION(ihex_compare_less_eq_float); IHEX_STATIC_INSTRUCTION(ihex_compare_less_eq_double);
		IHEX_STATIC_INSTRUCTION(ihex_compare_great_byte); IHEX_STATIC_INSTRUCTION(ihex_compare_great_ubyte); IHEX_STATIC_INSTRUCTION(ihex_compare_great_short); IHEX_STATIC_INSTRUCTION(ihex_compare_great_ushort); IHEX_STATIC_INSTRUCTION(ihex_compare_great_int); IHEX_STATIC_INSTRUCTION(ihex_compare_great_uint); IHEX_STATIC_INSTRUCTION(ihex_compare_great_long); IHEX_STATIC_INSTRUCTION(ihex_compare_great_ulong); IHEX_STATIC_INSTRUCTION(ihex_compare_great_float); IHEX_STATIC_INSTRUCTION(ihex_compare_great_double);
		IHEX_STATIC_INSTRUCTION(ihex_compare_great_eq_byte); IHEX_STATIC_INSTRUCTION(ihex_compare_great_eq_ubyte); IHEX_STATIC_INSTRUCTION(ihex_compare_great_eq_short); IHEX_STATIC_INSTRUCTION(ihex_compare_great_eq_ushort); IHEX_STATIC_INSTRUCTION(ihex_compare_great_eq_int); IHEX_STATIC_INSTRUCTION(ihex_compare_great_eq_uint); IHEX_STATIC_INSTRUCTION(ihex_compare_great_eq_long); IHEX_STATIC_INSTRUCTION(ihex_compare_great_eq_ulong); IHEX_STATIC_INSTRUCTION(ihex_compare_great_eq_float); IHEX_STATIC_INSTRUCTION(ihex_compare_great_eq_double);

		IHEX_STATIC_INSTRUCTION(ihex_load_byte); IHEX_STATIC_INSTRUCTION(ihex_load_short); IHEX_STATIC_INSTRUCTION(ihex_load_int); IHEX_STATIC_INSTRUCTION(ihex_load_long);
		IHEX_STATIC_INSTRUCTION(ihex_store_byte); IHEX_STATIC_INSTRUCTION(ihex_store_short); IHEX_STATIC_INSTRUCTION(ihex_store_int); IHEX_STATIC_INSTRUCTION(ihex_store_long);
		
		IHEX_STATIC_INSTRUCTION(ihex_create); IHEX_STATIC_INSTRUCTION(ihex_delete);
		IHEX_STATIC_INSTRUCTION(ihex_push_byte); IHEX_STATIC_INSTRUCTION(ihex_push_short); IHEX_STATIC_INSTRUCTION(ihex_push_int); IHEX_STATIC_INSTRUCTION(ihex_push_long);
		IHEX_STATIC_INSTRUCTION(ihex_pull_byte); IHEX_STATIC_INSTRUCTION(ihex_pull_short); IHEX_STATIC_INSTRUCTION(ihex_pull_int); IHEX_STATIC_INSTRUCTION(ihex_pull_long);

		IHEX_STATIC_INSTRUCTION(ihex_cast_byte_short); IHEX_STATIC_INSTRUCTION(ihex_cast_byte_int); IHEX_STATIC_INSTRUCTION(ihex_cast_byte_long); IHEX_STATIC_INSTRUCTION(ihex_cast_byte_float); IHEX_STATIC_INSTRUCTION(ihex_cast_byte_double);
		IHEX_STATIC_INSTRUCTION(ihex_cast_ubyte_short); IHEX_STATIC_INSTRUCTION(ihex_cast_ubyte_int); IHEX_STATIC_INSTRUCTION(ihex_cast_ubyte_long); IHEX_STATIC_INSTRUCTION(ihex_cast_ubyte_float); IHEX_STATIC_INSTRUCTION(ihex_cast_ubyte_double);
		
		IHEX_STATIC_INSTRUCTION(ihex_cast_short_byte); IHEX_STATIC_INSTRUCTION(ihex_cast_short_int); IHEX_STATIC_INSTRUCTION(ihex_cast_short_long); IHEX_STATIC_INSTRUCTION(ihex_cast_short_float); IHEX_STATIC_INSTRUCTION(ihex_cast_short_double);
		IHEX_STATIC_INSTRUCTION(ihex_cast_ushort_byte); IHEX_STATIC_INSTRUCTION(ihex_cast_ushort_int); IHEX_STATIC_INSTRUCTION(ihex_cast_ushort_long); IHEX_STATIC_INSTRUCTION(ihex_cast_ushort_float); IHEX_STATIC_INSTRUCTION(ihex_cast_ushort_double);
		
		IHEX_STATIC_INSTRUCTION(ihex_cast_int_byte); IHEX_STATIC_INSTRUCTION(ihex_cast_int_short); IHEX_STATIC_INSTRUCTION(ihex_cast_int_long); IHEX_STATIC_INSTRUCTION(ihex_cast_int_float); IHEX_STATIC_INSTRUCTION(ihex_cast_int_double);
		IHEX_STATIC_INSTRUCTION(ihex_cast_uint_byte); IHEX_STATIC_INSTRUCTION(ihex_cast_uint_short); IHEX_STATIC_INSTRUCTION(ihex_cast_uint_long); IHEX_STATIC_INSTRUCTION(ihex_cast_uint_float); IHEX_STATIC_INSTRUCTION(ihex_cast_uint_double);

		IHEX_STATIC_INSTRUCTION(ihex_cast_long_byte); IHEX_STATIC_INSTRUCTION(ihex_cast_long_short); IHEX_STATIC_INSTRUCTION(ihex_cast_long_int); IHEX_STATIC_INSTRUCTION(ihex_cast_long_float); IHEX_STATIC_INSTRUCTION(ihex_cast_long_double);
		IHEX_STATIC_INSTRUCTION(ihex_cast_ulong_byte); IHEX_STATIC_INSTRUCTION(ihex_cast_ulong_short); IHEX_STATIC_INSTRUCTION(ihex_cast_ulong_int); IHEX_STATIC_INSTRUCTION(ihex_cast_ulong_float); IHEX_STATIC_INSTRUCTION(ihex_cast_ulong_double);

		IHEX_STATIC_INSTRUCTION(ihex_cast_float_byte); IHEX_STATIC_INSTRUCTION(ihex_cast_float_short); IHEX_STATIC_INSTRUCTION(ihex_cast_float_int); IHEX_STATIC_INSTRUCTION(ihex_cast_float_long); IHEX_STATIC_INSTRUCTION(ihex_cast_float_double);
		IHEX_STATIC_INSTRUCTION(ihex_cast_double_byte); IHEX_STATIC_INSTRUCTION(ihex_cast_double_short); IHEX_STATIC_INSTRUCTION(ihex_cast_double_int); IHEX_STATIC_INSTRUCTION(ihex_cast_double_long); IHEX_STATIC_INSTRUCTION(ihex_cast_double_float);

		IHEX_STATIC_INSTRUCTION(ihex_interrupt);

		IHEX_STATIC_INSTRUCTION(ihex_invalid);
	};
}