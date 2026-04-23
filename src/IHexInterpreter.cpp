#include "IHexInterpreter.h"
#include "IHexAssembler.h"
#include "IHexInstruction.h"
#include <cstdint>
#include <stdexcept>
#include <vector>

#define REG_TYPE_PUN_BYTE(x) (*(int8_t*)&ptr.registers[x])
#define REG_TYPE_PUN_UBYTE(x) (*(uint8_t*)&ptr.registers[x])
#define REG_TYPE_PUN_SHORT(x) (*(int16_t*)&ptr.registers[x])
#define REG_TYPE_PUN_USHORT(x) (*(uint16_t*)&ptr.registers[x])
#define REG_TYPE_PUN_INT(x) (*(int32_t*)&ptr.registers[x])
#define REG_TYPE_PUN_UINT(x) (*(uint32_t*)&ptr.registers[x])
#define REG_TYPE_PUN_LONG(x) (*(int64_t*)&ptr.registers[x])
#define REG_TYPE_PUN_ULONG(x) (ptr.registers[x])
#define REG_TYPE_PUN_FLOAT(x) (*(float*)&ptr.registers[x])
#define REG_TYPE_PUN_DOUBLE(x) (*(double*)&ptr.registers[x])

namespace IHex
{
	IHexInterpreter::IHexInterpreter()
	{
		programCounter = 0;
		stackCounter = 0;
		stack = std::vector<uint8_t>(0x10000); //64KB
	}

	IHexInterpreter::~IHexInterpreter()
	{

	}

	void IHexInterpreter::loadInstructions(const std::vector<IHexInstruction>& instructions)
	{
		this->instructions = std::vector<ConvertedInstruct>(instructions.size()+5);
		
		//special trap code that ALWAYS runs. Will start here.
		this->instructions[0] = ConvertedInstruct{IHexInterpreter::IHexFunctionCalls[SET], IHexInterpreter::IHexRegister0, IHexInterpreter::IMMEDIATE_REGISTER, 0, 0};
		this->instructions[1] = ConvertedInstruct{IHexInterpreter::IHexFunctionCalls[COMPARE_NOT_EQUALS], IHexInterpreter::IHexRegister0, IHexInterpreter::IMMEDIATE_REGISTER, 0, 0};
		this->instructions[2] = ConvertedInstruct{IHexInterpreter::IHexFunctionCalls[CALL_ON_SET], IHexInterpreter::IHexRegister0, 0, 0, 0};
		this->instructions[3] = ConvertedInstruct{IHexInterpreter::IHexFunctionCalls[INTERRUPT], 0, 0, 0, 0};
		this->instructions[4] = ConvertedInstruct{IHexInterpreter::IHexFunctionCalls[JUMP], IHexInterpreter::IMMEDIATE_REGISTER, 0, 0, (uint64_t)(this->instructions.data()-1)};
		
		for(size_t i=0; i<instructions.size(); i++)
		{
			const IHexInstruction& instr = instructions[i];
			ConvertedInstruct outputInstr = {IHexInterpreter::IHexFunctionCalls[instr.instrCall], instr.operand1, instr.operand2, instr.operand3, instr.immediate};

			if(instr.instrCall == IHexInstructionName::EXTERNAL_CALL)
			{
				auto it = externFunctions.find(externFunctionNames[instr.immediate].functionName);
				if(it == externFunctions.end())
					throw std::runtime_error("ERROR ON LOADING INSTRUCTIONS: FAILED TO LINK FUNCTION \"" + externFunctionNames[instr.immediate].functionName + "\" AS IT HAS NOT BEEN PROVIDED YET.");

				uint64_t* ptr = (uint64_t*)&it->second;
				outputInstr.immediate = (uint64_t)ptr;
			}

			if(instr.instrCall == IHexInstructionName::JUMP || instr.instrCall == IHexInstructionName::JUMP_ON_SET || 
					instr.instrCall == IHexInstructionName::CALL || instr.instrCall == IHexInstructionName::CALL_ON_SET)
			{
				//assume it uses the immediate value. If not, assume that the register contains the correct address.
				//If necessary, convert all jumps into relative jumps since we have the necessary information
				outputInstr.immediate = (uint64_t)(this->instructions.data() + instr.immediate + 5);
			}

			//special case
			if(instr.operand1 == STACK_DELAYED_REGISTER)
			{
				outputInstr.operand1 = IMMEDIATE_REGISTER;
				outputInstr.immediate = (uint64_t)(stack.data() + instr.immediate);
			}
			if(instr.operand2 == STACK_DELAYED_REGISTER)
			{
				outputInstr.operand2 = IMMEDIATE_REGISTER;
				outputInstr.immediate = (uint64_t)(stack.data() + instr.immediate);
			}
			if(instr.operand3 == STACK_DELAYED_REGISTER)
			{
				outputInstr.operand3 = IMMEDIATE_REGISTER;
				outputInstr.immediate = (uint64_t)(stack.data() + instr.immediate);
			}
			
			this->instructions[i+5] = outputInstr;
		}

		actualStartOfInstructions = this->instructions.data()+5;
	}

	void IHexInterpreter::loadProgram(const IHexExecutable& program)
	{
		//load external function mappings
		externFunctionNames = program.externalFunctionMappings;

		//prepare and map initial stack values
		memcpy(stack.data(), program.staticDataSection.data(), program.staticDataSection.size());
		stackCounter = stack.data() + program.staticDataSection.size();
		staticDataSize = program.staticDataSection.size();

		//load instructions. This converts any delayed values and converts jumps and all calls to a faster representation 
		loadInstructions(program.instructions);

		//map the provided internal functions and expose those to the outside
		for(auto& ifm : program.internalFunctionMappings)
			internalFunctions.insert({ifm.first, this->instructions.data() + 5 + ifm.second});
		
		reset();
	}

	void IHexInterpreter::reset()
	{
		returnStack.clear();
		programCounter = instructions.data();
		stackCounter = stack.data() + staticDataSize;
		memset(registers, 0, sizeof(registers));
		flag = false;
		interruptSet = false;
	}

	void IHexInterpreter::mapExternalFunction(const std::string& functionName, const std::function<void(IHexInterpreter&, const ConvertedInstruct&)>& func)
	{
		externFunctions.insert({functionName, func});
	}

	uint64_t& IHexInterpreter::getRegister(unsigned char loc)
	{
		return registers[loc];
	}

	ConvertedInstruct*& IHexInterpreter::getProgramCounter()
	{
		return programCounter;
	}
	std::vector<ConvertedInstruct>& IHexInterpreter::getInstructions()
	{
		return instructions;
	}

	uint8_t*& IHexInterpreter::getStackCounter()
	{
		return stackCounter;
	}
	std::vector<uint8_t>& IHexInterpreter::getStack()
	{
		return stack;
	}

	const std::unordered_map<std::string, ConvertedInstruct*>& IHexInterpreter::getInternalFunctions()
	{
		return internalFunctions;
	}

	bool IHexInterpreter::run(ConvertedInstruct* startInstr)
	{
		interruptSet = false;
		if(startInstr != nullptr)
			instructions.front().immediate = (uint64_t)startInstr;
		else
			instructions.front().immediate = (uint64_t)(actualStartOfInstructions-1);
		
		ConvertedInstruct* programCounterEnd = instructions.data() + instructions.size();
		while(programCounter < programCounterEnd && !interruptSet)
		{
			// programCounter->counter++;
			executeInstruction(*programCounter);
		}

		return interruptSet == false;
	}

	uint64_t IHexInterpreter::rotateLeft(uint64_t value, uint64_t rotationAmount)
	{
		return (value << rotationAmount) | (value >> (64 - rotationAmount));
	}
	uint64_t IHexInterpreter::rotateRight(uint64_t value, uint64_t rotationAmount)
	{
		return (value >> rotationAmount) | (value << (64 - rotationAmount));
	}
	uint8_t IHexInterpreter::pullByte()
	{
		stackCounter--;
		registers[STACK_POINTER] = (uint64_t)stackCounter;
		return *stackCounter;
	}
	uint16_t IHexInterpreter::pullShort()
	{
		stackCounter-=2;
		registers[STACK_POINTER] = (uint64_t)stackCounter;
		return *(uint16_t*)stackCounter;
	}
	uint32_t IHexInterpreter::pullInt()
	{
		stackCounter-=4;
		registers[STACK_POINTER] = (uint64_t)stackCounter;
		return *(uint32_t*)stackCounter;
	}
	uint64_t IHexInterpreter::pullLong()
	{
		stackCounter-=8;
		registers[STACK_POINTER] = (uint64_t)stackCounter;
		return *(uint64_t*)stackCounter;
	}
	void IHexInterpreter::pushByte(uint8_t v)
	{
		*stackCounter = v;
		stackCounter++;
		registers[STACK_POINTER] = (uint64_t)stackCounter;
	}
	void IHexInterpreter::pushShort(uint16_t v)
	{
		*(uint16_t*)stackCounter = v;
		stackCounter+=2;
		registers[STACK_POINTER] = (uint64_t)stackCounter;
	}
	void IHexInterpreter::pushInt(uint32_t v)
	{
		*(uint32_t*)stackCounter = v;
		stackCounter+=4;
		registers[STACK_POINTER] = (uint64_t)stackCounter;
	}
	void IHexInterpreter::pushLong(uint64_t v)
	{
		*(uint64_t*)stackCounter = v;
		stackCounter+=8;
		registers[STACK_POINTER] = (uint64_t)stackCounter;
	}

	void IHexInterpreter::saveState()
	{
		pushByte(flag);
		for(int i=0; i<TOTAL_REGISTERS; i++)
		{
			pushLong(registers[i]);
		}
	}
	void IHexInterpreter::restoreState()
	{
		for(int i=TOTAL_REGISTERS-1; i>=0; i--)
		{
			registers[i] = pullLong();
		}
		flag = pullByte();
		stackCounter = (uint8_t*)registers[STACK_POINTER];
	}

	void IHexInterpreter::executeInstruction(const ConvertedInstruct& instr)
	{
		registers[IMMEDIATE_REGISTER] = instr.immediate;
		instr.instrCall(*this, instr);
	}

	StaticInstruction const IHexInterpreter::IHexFunctionCalls[256] = 
	{
		ihex_noop, ihex_set, ihex_clear_flag, ihex_set_flag, ihex_save_flag, ihex_save_state, ihex_restore_state,
		ihex_add_byte, ihex_add_short, ihex_add_int, ihex_add_long, ihex_add_float, ihex_add_double,
		ihex_sub_byte, ihex_sub_short, ihex_sub_int, ihex_sub_long, ihex_sub_float, ihex_sub_double,
		ihex_mul_byte, ihex_mul_short, ihex_mul_int, ihex_mul_long, ihex_mul_float, ihex_mul_double,
		ihex_div_byte, ihex_div_ubyte, ihex_div_short, ihex_div_ushort, ihex_div_int, ihex_div_uint, ihex_div_long, ihex_div_ulong, ihex_div_float, ihex_div_double,
		ihex_mod_byte, ihex_mod_ubyte, ihex_mod_short, ihex_mod_ushort, ihex_mod_int, ihex_mod_uint, ihex_mod_long, ihex_mod_ulong,
		ihex_and, ihex_or, ihex_xor, ihex_shift_left, ihex_shift_right, ihex_rotate_left, ihex_rotate_right, ihex_negate,
		ihex_jump, ihex_jump_on_set, ihex_jump_relative, ihex_jump_relative_on_set, ihex_return, ihex_call, ihex_call_on_set,

		ihex_external_call, ihex_external_call_on_set,
		ihex_compare_equals, ihex_compare_not_equals,

		ihex_compare_less_byte, ihex_compare_less_ubyte, ihex_compare_less_short, ihex_compare_less_ushort, ihex_compare_less_int, ihex_compare_less_uint, ihex_compare_less_long, ihex_compare_less_ulong, ihex_compare_less_float, ihex_compare_less_double,
		ihex_compare_less_eq_byte, ihex_compare_less_eq_ubyte, ihex_compare_less_eq_short, ihex_compare_less_eq_ushort, ihex_compare_less_eq_int, ihex_compare_less_eq_uint, ihex_compare_less_eq_long, ihex_compare_less_eq_ulong, ihex_compare_less_eq_float, ihex_compare_less_eq_double,
		ihex_compare_great_byte, ihex_compare_great_ubyte, ihex_compare_great_short, ihex_compare_great_ushort, ihex_compare_great_int, ihex_compare_great_uint, ihex_compare_great_long, ihex_compare_great_ulong, ihex_compare_great_float, ihex_compare_great_double,
		ihex_compare_great_eq_byte, ihex_compare_great_eq_ubyte, ihex_compare_great_eq_short, ihex_compare_great_eq_ushort, ihex_compare_great_eq_int, ihex_compare_great_eq_uint, ihex_compare_great_eq_long, ihex_compare_great_eq_ulong, ihex_compare_great_eq_float, ihex_compare_great_eq_double,

		ihex_load_byte, ihex_load_short, ihex_load_int, ihex_load_long,
		ihex_store_byte, ihex_store_short, ihex_store_int, ihex_store_long,
		
		ihex_create, ihex_delete,
		ihex_push_byte, ihex_push_short, ihex_push_int, ihex_push_long,
		ihex_pull_byte, ihex_pull_short, ihex_pull_int, ihex_pull_long,
		
		ihex_cast_byte_short, ihex_cast_byte_int, ihex_cast_byte_long, ihex_cast_byte_float, ihex_cast_byte_double,
		ihex_cast_ubyte_short, ihex_cast_ubyte_int, ihex_cast_ubyte_long, ihex_cast_ubyte_float, ihex_cast_ubyte_double,
		
		ihex_cast_short_byte, ihex_cast_short_int, ihex_cast_short_long, ihex_cast_short_float, ihex_cast_short_double,
		ihex_cast_ushort_byte, ihex_cast_ushort_int, ihex_cast_ushort_long, ihex_cast_ushort_float, ihex_cast_ushort_double,
		
		ihex_cast_int_byte, ihex_cast_int_short, ihex_cast_int_long, ihex_cast_int_float, ihex_cast_int_double,
		ihex_cast_uint_byte, ihex_cast_uint_short, ihex_cast_uint_long, ihex_cast_uint_float, ihex_cast_uint_double,

		ihex_cast_long_byte, ihex_cast_long_short, ihex_cast_long_int, ihex_cast_long_float, ihex_cast_long_double,
		ihex_cast_ulong_byte, ihex_cast_ulong_short, ihex_cast_ulong_int, ihex_cast_ulong_float, ihex_cast_ulong_double,

		ihex_cast_float_byte, ihex_cast_float_short, ihex_cast_float_int, ihex_cast_float_long, ihex_cast_float_double,
		ihex_cast_double_byte, ihex_cast_double_short, ihex_cast_double_int, ihex_cast_double_long, ihex_cast_double_float,

		ihex_interrupt,


		ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,
		ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,
		ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,
		ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,
		ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,
		ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,
		ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,
		ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,
		ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid,ihex_invalid
	};


	//No operation. Standard requirement for padding purposes.
	void IHexInterpreter::ihex_noop(IHexInterpreter& ptr, const ConvertedInstruct& instr){}

	//REGISTER Modification
	void IHexInterpreter::ihex_set(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.registers[instr.operand1] = ptr.registers[instr.operand2]; ptr.programCounter++;}
	void IHexInterpreter::ihex_clear_flag(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = false; ptr.programCounter++;}
	void IHexInterpreter::ihex_set_flag(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = true; ptr.programCounter++;}
	void IHexInterpreter::ihex_save_flag(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.registers[instr.operand1] = ptr.flag; ptr.programCounter++;}
	void IHexInterpreter::ihex_save_state(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.saveState(); ptr.programCounter++;}
	void IHexInterpreter::ihex_restore_state(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.restoreState(); ptr.programCounter++;}

	//Addition
	void IHexInterpreter::ihex_add_byte(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_BYTE(instr.operand1) = REG_TYPE_PUN_BYTE(instr.operand2) + REG_TYPE_PUN_BYTE(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_add_short(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_SHORT(instr.operand1) = REG_TYPE_PUN_SHORT(instr.operand2) + REG_TYPE_PUN_SHORT(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_add_int(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_INT(instr.operand1) = REG_TYPE_PUN_INT(instr.operand2) + REG_TYPE_PUN_INT(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_add_long(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_LONG(instr.operand1) = REG_TYPE_PUN_LONG(instr.operand2) + REG_TYPE_PUN_LONG(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_add_float(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_FLOAT(instr.operand1) = REG_TYPE_PUN_FLOAT(instr.operand2) + REG_TYPE_PUN_FLOAT(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_add_double(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_DOUBLE(instr.operand1) = REG_TYPE_PUN_DOUBLE(instr.operand2) + REG_TYPE_PUN_DOUBLE(instr.operand3); ptr.programCounter++;}

	//Subtraction
	void IHexInterpreter::ihex_sub_byte(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_BYTE(instr.operand1) = REG_TYPE_PUN_BYTE(instr.operand2) - REG_TYPE_PUN_BYTE(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_sub_short(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_SHORT(instr.operand1) = REG_TYPE_PUN_SHORT(instr.operand2) - REG_TYPE_PUN_SHORT(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_sub_int(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_INT(instr.operand1) = REG_TYPE_PUN_INT(instr.operand2) - REG_TYPE_PUN_INT(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_sub_long(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_LONG(instr.operand1) = REG_TYPE_PUN_LONG(instr.operand2) - REG_TYPE_PUN_LONG(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_sub_float(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_FLOAT(instr.operand1) = REG_TYPE_PUN_FLOAT(instr.operand2) - REG_TYPE_PUN_FLOAT(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_sub_double(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_DOUBLE(instr.operand1) = REG_TYPE_PUN_DOUBLE(instr.operand2) - REG_TYPE_PUN_DOUBLE(instr.operand3); ptr.programCounter++;}

	//Multiplication
	void IHexInterpreter::ihex_mul_byte(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_BYTE(instr.operand1) = REG_TYPE_PUN_BYTE(instr.operand2) * REG_TYPE_PUN_BYTE(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_mul_short(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_SHORT(instr.operand1) = REG_TYPE_PUN_SHORT(instr.operand2) * REG_TYPE_PUN_SHORT(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_mul_int(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_INT(instr.operand1) = REG_TYPE_PUN_INT(instr.operand2) * REG_TYPE_PUN_INT(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_mul_long(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_LONG(instr.operand1) = REG_TYPE_PUN_LONG(instr.operand2) * REG_TYPE_PUN_LONG(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_mul_float(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_FLOAT(instr.operand1) = REG_TYPE_PUN_FLOAT(instr.operand2) * REG_TYPE_PUN_FLOAT(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_mul_double(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_DOUBLE(instr.operand1) = REG_TYPE_PUN_DOUBLE(instr.operand2) * REG_TYPE_PUN_DOUBLE(instr.operand3); ptr.programCounter++;}

	//Division
	void IHexInterpreter::ihex_div_byte(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_BYTE(instr.operand1) = REG_TYPE_PUN_BYTE(instr.operand2) / REG_TYPE_PUN_BYTE(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_div_ubyte(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_UBYTE(instr.operand1) = REG_TYPE_PUN_UBYTE(instr.operand2) / REG_TYPE_PUN_UBYTE(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_div_short(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_SHORT(instr.operand1) = REG_TYPE_PUN_SHORT(instr.operand2) / REG_TYPE_PUN_SHORT(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_div_ushort(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_USHORT(instr.operand1) = REG_TYPE_PUN_USHORT(instr.operand2) / REG_TYPE_PUN_USHORT(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_div_int(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_INT(instr.operand1) = REG_TYPE_PUN_INT(instr.operand2) / REG_TYPE_PUN_INT(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_div_uint(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_UINT(instr.operand1) = REG_TYPE_PUN_UINT(instr.operand2) / REG_TYPE_PUN_UINT(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_div_long(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_LONG(instr.operand1) = REG_TYPE_PUN_LONG(instr.operand2) / REG_TYPE_PUN_LONG(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_div_ulong(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_ULONG(instr.operand1) = REG_TYPE_PUN_ULONG(instr.operand2) / REG_TYPE_PUN_ULONG(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_div_float(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_FLOAT(instr.operand1) = REG_TYPE_PUN_FLOAT(instr.operand2) / REG_TYPE_PUN_FLOAT(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_div_double(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_DOUBLE(instr.operand1) = REG_TYPE_PUN_DOUBLE(instr.operand2) / REG_TYPE_PUN_DOUBLE(instr.operand3); ptr.programCounter++;}

	//Modulo
	void IHexInterpreter::ihex_mod_byte(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_BYTE(instr.operand1) = REG_TYPE_PUN_BYTE(instr.operand2) % REG_TYPE_PUN_BYTE(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_mod_ubyte(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_UBYTE(instr.operand1) = REG_TYPE_PUN_UBYTE(instr.operand2) % REG_TYPE_PUN_UBYTE(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_mod_short(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_SHORT(instr.operand1) = REG_TYPE_PUN_SHORT(instr.operand2) % REG_TYPE_PUN_SHORT(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_mod_ushort(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_USHORT(instr.operand1) = REG_TYPE_PUN_USHORT(instr.operand2) % REG_TYPE_PUN_USHORT(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_mod_int(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_INT(instr.operand1) = REG_TYPE_PUN_INT(instr.operand2) % REG_TYPE_PUN_INT(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_mod_uint(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_UINT(instr.operand1) = REG_TYPE_PUN_UINT(instr.operand2) % REG_TYPE_PUN_UINT(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_mod_long(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_LONG(instr.operand1) = REG_TYPE_PUN_LONG(instr.operand2) % REG_TYPE_PUN_LONG(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_mod_ulong(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_ULONG(instr.operand1) = REG_TYPE_PUN_ULONG(instr.operand2) % REG_TYPE_PUN_ULONG(instr.operand3); ptr.programCounter++;}

	//Bitwise operations
	void IHexInterpreter::ihex_and(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_ULONG(instr.operand1) = REG_TYPE_PUN_ULONG(instr.operand2) & REG_TYPE_PUN_ULONG(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_or(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_ULONG(instr.operand1) = REG_TYPE_PUN_ULONG(instr.operand2) | REG_TYPE_PUN_ULONG(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_xor(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_ULONG(instr.operand1) = REG_TYPE_PUN_ULONG(instr.operand2) ^ REG_TYPE_PUN_ULONG(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_shift_left(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_ULONG(instr.operand1) = REG_TYPE_PUN_ULONG(instr.operand2) << REG_TYPE_PUN_ULONG(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_shift_right(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_ULONG(instr.operand1) = REG_TYPE_PUN_ULONG(instr.operand2) >> REG_TYPE_PUN_ULONG(instr.operand3); ptr.programCounter++;}
	void IHexInterpreter::ihex_rotate_left(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_ULONG(instr.operand1) = ptr.rotateLeft(REG_TYPE_PUN_ULONG(instr.operand2), REG_TYPE_PUN_ULONG(instr.operand3)); ptr.programCounter++;}
	void IHexInterpreter::ihex_rotate_right(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_ULONG(instr.operand1) = ptr.rotateRight(REG_TYPE_PUN_ULONG(instr.operand2), REG_TYPE_PUN_ULONG(instr.operand3)); ptr.programCounter++;}
	void IHexInterpreter::ihex_negate(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_ULONG(instr.operand1) = ~REG_TYPE_PUN_ULONG(instr.operand2);}

	//Logic Control and Function Control
	void IHexInterpreter::ihex_jump(IHexInterpreter& ptr, const ConvertedInstruct& instr)
	{
		ptr.programCounter = (ConvertedInstruct*)REG_TYPE_PUN_ULONG(instr.operand1);
		ptr.programCounter++;
	}
	void IHexInterpreter::ihex_jump_on_set(IHexInterpreter& ptr, const ConvertedInstruct& instr)
	{
		if(ptr.flag) 
			ptr.programCounter = (ConvertedInstruct*)REG_TYPE_PUN_ULONG(instr.operand1);
		
		ptr.programCounter++;
	}
	void IHexInterpreter::ihex_jump_relative(IHexInterpreter& ptr, const ConvertedInstruct& instr)
	{
		ptr.programCounter += REG_TYPE_PUN_ULONG(instr.operand1);
		ptr.programCounter++;
	}
	void IHexInterpreter::ihex_jump_relative_on_set(IHexInterpreter& ptr, const ConvertedInstruct& instr)
	{
		if(ptr.flag)
			ptr.programCounter += REG_TYPE_PUN_ULONG(instr.operand1);
		ptr.programCounter++;
	}
	void IHexInterpreter::ihex_return(IHexInterpreter& ptr, const ConvertedInstruct& instr)
	{
		ptr.programCounter = ptr.returnStack.back();
		ptr.returnStack.pop_back();
		ptr.programCounter++;
	}
	void IHexInterpreter::ihex_call(IHexInterpreter& ptr, const ConvertedInstruct& instr)
	{
		ptr.returnStack.push_back(ptr.programCounter);
		ptr.programCounter = (ConvertedInstruct*)REG_TYPE_PUN_ULONG(instr.operand1);
		ptr.programCounter++;
	}
	void IHexInterpreter::ihex_call_on_set(IHexInterpreter& ptr, const ConvertedInstruct& instr)
	{
		if(ptr.flag)
		{
			ptr.returnStack.push_back(ptr.programCounter);
			ptr.programCounter = (ConvertedInstruct*)REG_TYPE_PUN_ULONG(instr.operand1);
		} 
		ptr.programCounter++;
	}

	void IHexInterpreter::ihex_external_call(IHexInterpreter& ptr, const ConvertedInstruct& instr)
	{
		std::function<void(IHexInterpreter&, const ConvertedInstruct&)>* actualFunc = (std::function<void(IHexInterpreter&, const ConvertedInstruct&)>*)instr.immediate;
		(*actualFunc)(ptr, instr);
		ptr.programCounter++;
	}
	void IHexInterpreter::ihex_external_call_on_set(IHexInterpreter& ptr, const ConvertedInstruct& instr)
	{
		if(ptr.flag)
		{
			std::function<void(IHexInterpreter&, const ConvertedInstruct&)>* actualFunc = (std::function<void(IHexInterpreter&, const ConvertedInstruct&)>*)instr.immediate;
			(*actualFunc)(ptr, instr);
		}
		ptr.programCounter++;
	}
	//Compare operations
	void IHexInterpreter::ihex_compare_equals(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_ULONG(instr.operand1) == REG_TYPE_PUN_ULONG(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_not_equals(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_ULONG(instr.operand1) != REG_TYPE_PUN_ULONG(instr.operand2); ptr.programCounter++;}

	void IHexInterpreter::ihex_compare_less_byte(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_BYTE(instr.operand1) < REG_TYPE_PUN_BYTE(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_less_ubyte(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_UBYTE(instr.operand1) < REG_TYPE_PUN_UBYTE(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_less_short(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_SHORT(instr.operand1) < REG_TYPE_PUN_SHORT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_less_ushort(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_USHORT(instr.operand1) < REG_TYPE_PUN_USHORT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_less_int(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_INT(instr.operand1) < REG_TYPE_PUN_INT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_less_uint(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_UINT(instr.operand1) < REG_TYPE_PUN_UINT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_less_long(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_LONG(instr.operand1) < REG_TYPE_PUN_LONG(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_less_ulong(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_ULONG(instr.operand1) < REG_TYPE_PUN_ULONG(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_less_float(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_FLOAT(instr.operand1) < REG_TYPE_PUN_FLOAT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_less_double(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_DOUBLE(instr.operand1) < REG_TYPE_PUN_DOUBLE(instr.operand2); ptr.programCounter++;}

	void IHexInterpreter::ihex_compare_less_eq_byte(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_BYTE(instr.operand1) <= REG_TYPE_PUN_BYTE(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_less_eq_ubyte(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_UBYTE(instr.operand1) <= REG_TYPE_PUN_UBYTE(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_less_eq_short(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_SHORT(instr.operand1) <= REG_TYPE_PUN_SHORT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_less_eq_ushort(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_USHORT(instr.operand1) <= REG_TYPE_PUN_USHORT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_less_eq_int(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_INT(instr.operand1) <= REG_TYPE_PUN_INT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_less_eq_uint(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_UINT(instr.operand1) <= REG_TYPE_PUN_UINT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_less_eq_long(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_LONG(instr.operand1) <= REG_TYPE_PUN_LONG(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_less_eq_ulong(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_ULONG(instr.operand1) <= REG_TYPE_PUN_ULONG(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_less_eq_float(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_FLOAT(instr.operand1) <= REG_TYPE_PUN_FLOAT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_less_eq_double(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_DOUBLE(instr.operand1) <= REG_TYPE_PUN_DOUBLE(instr.operand2); ptr.programCounter++;}

	void IHexInterpreter::ihex_compare_great_byte(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_BYTE(instr.operand1) > REG_TYPE_PUN_BYTE(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_great_ubyte(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_UBYTE(instr.operand1) > REG_TYPE_PUN_UBYTE(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_great_short(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_SHORT(instr.operand1) > REG_TYPE_PUN_SHORT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_great_ushort(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_USHORT(instr.operand1) > REG_TYPE_PUN_USHORT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_great_int(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_INT(instr.operand1) > REG_TYPE_PUN_INT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_great_uint(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_UINT(instr.operand1) > REG_TYPE_PUN_UINT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_great_long(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_LONG(instr.operand1) > REG_TYPE_PUN_LONG(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_great_ulong(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_ULONG(instr.operand1) > REG_TYPE_PUN_ULONG(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_great_float(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_FLOAT(instr.operand1) > REG_TYPE_PUN_FLOAT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_great_double(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_DOUBLE(instr.operand1) > REG_TYPE_PUN_DOUBLE(instr.operand2); ptr.programCounter++;}

	void IHexInterpreter::ihex_compare_great_eq_byte(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_BYTE(instr.operand1) >= REG_TYPE_PUN_BYTE(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_great_eq_ubyte(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_UBYTE(instr.operand1) >= REG_TYPE_PUN_UBYTE(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_great_eq_short(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_SHORT(instr.operand1) >= REG_TYPE_PUN_SHORT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_great_eq_ushort(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_USHORT(instr.operand1) >= REG_TYPE_PUN_USHORT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_great_eq_int(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_INT(instr.operand1) >= REG_TYPE_PUN_INT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_great_eq_uint(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_UINT(instr.operand1) >= REG_TYPE_PUN_UINT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_great_eq_long(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_LONG(instr.operand1) >= REG_TYPE_PUN_LONG(instr.operand2);ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_great_eq_ulong(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_ULONG(instr.operand1) >= REG_TYPE_PUN_ULONG(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_great_eq_float(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_FLOAT(instr.operand1) >= REG_TYPE_PUN_FLOAT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_compare_great_eq_double(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.flag = REG_TYPE_PUN_DOUBLE(instr.operand1) >= REG_TYPE_PUN_DOUBLE(instr.operand2); ptr.programCounter++;}


	//Memory Operations
	void IHexInterpreter::ihex_load_byte(IHexInterpreter& ptr, const ConvertedInstruct& instr)
	{
		REG_TYPE_PUN_UBYTE(instr.operand1) = *(uint8_t*)ptr.registers[instr.operand2];
		ptr.programCounter++;
	}
	void IHexInterpreter::ihex_load_short(IHexInterpreter& ptr, const ConvertedInstruct& instr)
	{
		REG_TYPE_PUN_USHORT(instr.operand1) = *(uint16_t*)ptr.registers[instr.operand2];
		ptr.programCounter++;
	}
	void IHexInterpreter::ihex_load_int(IHexInterpreter& ptr, const ConvertedInstruct& instr)
	{
		REG_TYPE_PUN_UINT(instr.operand1) = *(uint32_t*)ptr.registers[instr.operand2];
		ptr.programCounter++;
	}
	void IHexInterpreter::ihex_load_long(IHexInterpreter& ptr, const ConvertedInstruct& instr)
	{
		REG_TYPE_PUN_ULONG(instr.operand1) = *(uint64_t*)ptr.registers[instr.operand2];
		ptr.programCounter++;
	}

	void IHexInterpreter::ihex_store_byte(IHexInterpreter& ptr, const ConvertedInstruct& instr)
	{
		*(uint8_t*)ptr.registers[instr.operand1] = REG_TYPE_PUN_UBYTE(instr.operand2);
		ptr.programCounter++;
	}
	void IHexInterpreter::ihex_store_short(IHexInterpreter& ptr, const ConvertedInstruct& instr)
	{
		*(uint16_t*)ptr.registers[instr.operand1] = REG_TYPE_PUN_USHORT(instr.operand2);
		ptr.programCounter++;
	}
	void IHexInterpreter::ihex_store_int(IHexInterpreter& ptr, const ConvertedInstruct& instr)
	{
		*(uint32_t*)ptr.registers[instr.operand1] = REG_TYPE_PUN_UINT(instr.operand2);
		ptr.programCounter++;
	}
	void IHexInterpreter::ihex_store_long(IHexInterpreter& ptr, const ConvertedInstruct& instr)
	{
		*(uint64_t*)ptr.registers[instr.operand1] = REG_TYPE_PUN_ULONG(instr.operand2);
		ptr.programCounter++;
	}

	void IHexInterpreter::ihex_create(IHexInterpreter& ptr, const ConvertedInstruct& instr)
	{
		uint8_t* newMemory = new uint8_t[REG_TYPE_PUN_ULONG(instr.operand2)];
		*(uint64_t*)&ptr.registers[instr.operand1] = (uint64_t)newMemory;
		ptr.programCounter++;
	}
	void IHexInterpreter::ihex_delete(IHexInterpreter& ptr, const ConvertedInstruct& instr)
	{
		uint8_t* mem = (uint8_t*)ptr.registers[instr.operand1];
		delete mem;
		ptr.programCounter++;
	}

	//Stack Operations
	void IHexInterpreter::ihex_push_byte(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.pushByte(REG_TYPE_PUN_BYTE(instr.operand1)); ptr.programCounter++;}
	void IHexInterpreter::ihex_push_short(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.pushShort(REG_TYPE_PUN_SHORT(instr.operand1)); ptr.programCounter++;}
	void IHexInterpreter::ihex_push_int(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.pushInt(REG_TYPE_PUN_INT(instr.operand1)); ptr.programCounter++;}
	void IHexInterpreter::ihex_push_long(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.pushLong(REG_TYPE_PUN_LONG(instr.operand1)); ptr.programCounter++;}

	void IHexInterpreter::ihex_pull_byte(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_BYTE(instr.operand1) = ptr.pullByte(); ptr.programCounter++;}
	void IHexInterpreter::ihex_pull_short(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_SHORT(instr.operand1) = ptr.pullShort(); ptr.programCounter++;}
	void IHexInterpreter::ihex_pull_int(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_INT(instr.operand1) = ptr.pullInt(); ptr.programCounter++;}
	void IHexInterpreter::ihex_pull_long(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_LONG(instr.operand1) = ptr.pullLong(); ptr.programCounter++;}

	//Cast Operations
	void IHexInterpreter::ihex_cast_byte_short(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_SHORT(instr.operand1) = (int16_t)REG_TYPE_PUN_BYTE(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_byte_int(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_INT(instr.operand1) = (int32_t)REG_TYPE_PUN_BYTE(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_byte_long(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_LONG(instr.operand1) = (int64_t)REG_TYPE_PUN_BYTE(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_byte_float(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_FLOAT(instr.operand1) = (float)REG_TYPE_PUN_BYTE(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_byte_double(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_DOUBLE(instr.operand1) = (double)REG_TYPE_PUN_BYTE(instr.operand2); ptr.programCounter++;}

	void IHexInterpreter::ihex_cast_ubyte_short(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_SHORT(instr.operand1) = (int16_t)REG_TYPE_PUN_UBYTE(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_ubyte_int(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_INT(instr.operand1) = (int32_t)REG_TYPE_PUN_UBYTE(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_ubyte_long(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_LONG(instr.operand1) = (int64_t)REG_TYPE_PUN_UBYTE(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_ubyte_float(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_FLOAT(instr.operand1) = (float)REG_TYPE_PUN_UBYTE(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_ubyte_double(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_DOUBLE(instr.operand1) = (double)REG_TYPE_PUN_UBYTE(instr.operand2); ptr.programCounter++;}


	void IHexInterpreter::ihex_cast_short_byte(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_BYTE(instr.operand1) = (int8_t)REG_TYPE_PUN_SHORT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_short_int(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_INT(instr.operand1) = (int32_t)REG_TYPE_PUN_SHORT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_short_long(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_LONG(instr.operand1) = (int64_t)REG_TYPE_PUN_SHORT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_short_float(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_FLOAT(instr.operand1) = (float)REG_TYPE_PUN_SHORT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_short_double(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_DOUBLE(instr.operand1) = (double)REG_TYPE_PUN_SHORT(instr.operand2); ptr.programCounter++;}

	void IHexInterpreter::ihex_cast_ushort_byte(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_BYTE(instr.operand1) = (int8_t)REG_TYPE_PUN_USHORT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_ushort_int(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_INT(instr.operand1) = (int32_t)REG_TYPE_PUN_USHORT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_ushort_long(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_LONG(instr.operand1) = (int64_t)REG_TYPE_PUN_USHORT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_ushort_float(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_FLOAT(instr.operand1) = (float)REG_TYPE_PUN_USHORT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_ushort_double(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_DOUBLE(instr.operand1) = (double)REG_TYPE_PUN_USHORT(instr.operand2); ptr.programCounter++;}


	void IHexInterpreter::ihex_cast_int_byte(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_BYTE(instr.operand1) = (int8_t)REG_TYPE_PUN_INT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_int_short(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_SHORT(instr.operand1) = (int16_t)REG_TYPE_PUN_INT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_int_long(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_LONG(instr.operand1) = (int64_t)REG_TYPE_PUN_INT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_int_float(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_FLOAT(instr.operand1) = (float)REG_TYPE_PUN_INT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_int_double(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_DOUBLE(instr.operand1) = (double)REG_TYPE_PUN_INT(instr.operand2); ptr.programCounter++;}

	void IHexInterpreter::ihex_cast_uint_byte(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_BYTE(instr.operand1) = (int8_t)REG_TYPE_PUN_UINT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_uint_short(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_SHORT(instr.operand1) = (int16_t)REG_TYPE_PUN_UINT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_uint_long(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_LONG(instr.operand1) = (int64_t)REG_TYPE_PUN_UINT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_uint_float(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_FLOAT(instr.operand1) = (float)REG_TYPE_PUN_UINT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_uint_double(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_DOUBLE(instr.operand1) = (double)REG_TYPE_PUN_UINT(instr.operand2); ptr.programCounter++;}


	void IHexInterpreter::ihex_cast_long_byte(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_BYTE(instr.operand1) = (int8_t)REG_TYPE_PUN_LONG(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_long_short(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_SHORT(instr.operand1) = (int16_t)REG_TYPE_PUN_LONG(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_long_int(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_INT(instr.operand1) = (int32_t)REG_TYPE_PUN_LONG(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_long_float(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_FLOAT(instr.operand1) = (float)REG_TYPE_PUN_LONG(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_long_double(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_DOUBLE(instr.operand1) = (double)REG_TYPE_PUN_LONG(instr.operand2); ptr.programCounter++;}

	void IHexInterpreter::ihex_cast_ulong_byte(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_BYTE(instr.operand1) = (int8_t)REG_TYPE_PUN_ULONG(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_ulong_short(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_SHORT(instr.operand1) = (int16_t)REG_TYPE_PUN_ULONG(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_ulong_int(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_INT(instr.operand1) = (int32_t)REG_TYPE_PUN_ULONG(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_ulong_float(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_FLOAT(instr.operand1) = (float)REG_TYPE_PUN_ULONG(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_ulong_double(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_DOUBLE(instr.operand1) = (double)REG_TYPE_PUN_ULONG(instr.operand2); ptr.programCounter++;}


	void IHexInterpreter::ihex_cast_float_byte(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_BYTE(instr.operand1) = (int8_t)REG_TYPE_PUN_FLOAT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_float_short(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_SHORT(instr.operand1) = (int16_t)REG_TYPE_PUN_FLOAT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_float_int(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_INT(instr.operand1) = (int32_t)REG_TYPE_PUN_FLOAT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_float_long(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_LONG(instr.operand1) = (int64_t)REG_TYPE_PUN_FLOAT(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_float_double(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_DOUBLE(instr.operand1) = (double)REG_TYPE_PUN_FLOAT(instr.operand2); ptr.programCounter++;}

	void IHexInterpreter::ihex_cast_double_byte(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_BYTE(instr.operand1) = (int8_t)REG_TYPE_PUN_DOUBLE(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_double_short(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_SHORT(instr.operand1) = (int16_t)REG_TYPE_PUN_DOUBLE(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_double_int(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_INT(instr.operand1) = (int32_t)REG_TYPE_PUN_DOUBLE(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_double_long(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_LONG(instr.operand1) = (int64_t)REG_TYPE_PUN_DOUBLE(instr.operand2); ptr.programCounter++;}
	void IHexInterpreter::ihex_cast_double_float(IHexInterpreter& ptr, const ConvertedInstruct& instr){REG_TYPE_PUN_FLOAT(instr.operand1) = (float)REG_TYPE_PUN_DOUBLE(instr.operand2); ptr.programCounter++;}

	void IHexInterpreter::ihex_interrupt(IHexInterpreter& ptr, const ConvertedInstruct& instr){ptr.interruptSet = true; ptr.programCounter++;}

	void IHexInterpreter::ihex_invalid(IHexInterpreter& ptr, const ConvertedInstruct& instr){throw std::runtime_error("INVALID INSTRUCTION ENCOUNTERED IN BYTE CODE");}
}