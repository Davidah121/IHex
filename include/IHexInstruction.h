#pragma once
#include <cstdint>
#include <iostream>
#include <unordered_map>

namespace IHex
{
	struct IHexInstruction 
	{
		uint8_t instrCall;
		uint8_t operand1;
		uint8_t operand2;
		uint8_t operand3;
		uint64_t immediate;
	};

	enum IHexInstructionName
	{
		//No operation. Standard requirement for padding purposes.
		NOOP,

		//REGISTER Modification
		SET,
		CLEAR_FLAG,
		SET_FLAG,
		SAVE_FLAG,
		SAVE_STATE,
		RESTORE_STATE,

		//Addition
		ADD_BYTE,
		ADD_SHORT,
		ADD_INT,
		ADD_LONG,
		ADD_FLOAT,
		ADD_DOUBLE,

		//Subtraction
		SUBTRACT_BYTE,
		SUBTRACT_SHORT,
		SUBTRACT_INT,
		SUBTRACT_LONG,
		SUBTRACT_FLOAT,
		SUBTRACT_DOUBLE,

		//Multiplication
		MULTIPLY_BYTE,
		MULTIPLY_SHORT,
		MULTIPLY_INT,
		MULTIPLY_LONG,
		MULTIPLY_FLOAT,
		MULTIPLY_DOUBLE,
		
		//Division
		DIVIDE_BYTE,
		DIVIDE_UBYTE,
		DIVIDE_SHORT,
		DIVIDE_USHORT,
		DIVIDE_INT,
		DIVIDE_UINT,
		DIVIDE_LONG,
		DIVIDE_ULONG,
		DIVIDE_FLOAT,
		DIVIDE_DOUBLE,
		
		//Modulo
		MODULO_BYTE,
		MODULO_UBYTE,
		MODULO_SHORT,
		MODULO_USHORT,
		MODULO_INT,
		MODULO_UINT,
		MODULO_LONG,
		MODULO_ULONG,
		
		//Bitwise operations
		AND,
		OR,
		XOR,
		SHIFT_LEFT,
		SHIFT_RIGHT,
		ROTATE_LEFT,
		ROTATE_RIGHT,
		NEGATE,

		//Logic Control and Function Control
		JUMP,
		JUMP_ON_SET,
		JUMP_RELATIVE,
		JUMP_RELATIVE_ON_SET,
		RETURN,
		CALL,
		CALL_ON_SET,
		EXTERNAL_CALL,
		EXTERNAL_CALL_ON_SET,

		//Compare operations
		COMPARE_EQUALS,
		COMPARE_NOT_EQUALS,

		COMPARE_LESS_BYTE,
		COMPARE_LESS_UBYTE,
		COMPARE_LESS_SHORT,
		COMPARE_LESS_USHORT,
		COMPARE_LESS_INT,
		COMPARE_LESS_UINT,
		COMPARE_LESS_LONG,
		COMPARE_LESS_ULONG,
		COMPARE_LESS_FLOAT,
		COMPARE_LESS_DOUBLE,

		COMPARE_LESS_EQ_BYTE,
		COMPARE_LESS_EQ_UBYTE,
		COMPARE_LESS_EQ_SHORT,
		COMPARE_LESS_EQ_USHORT,
		COMPARE_LESS_EQ_INT,
		COMPARE_LESS_EQ_UINT,
		COMPARE_LESS_EQ_LONG,
		COMPARE_LESS_EQ_ULONG,
		COMPARE_LESS_EQ_FLOAT,
		COMPARE_LESS_EQ_DOUBLE,

		COMPARE_GREAT_BYTE,
		COMPARE_GREAT_UBYTE,
		COMPARE_GREAT_SHORT,
		COMPARE_GREAT_USHORT,
		COMPARE_GREAT_INT,
		COMPARE_GREAT_UINT,
		COMPARE_GREAT_LONG,
		COMPARE_GREAT_ULONG,
		COMPARE_GREAT_FLOAT,
		COMPARE_GREAT_DOUBLE,

		COMPARE_GREAT_EQ_BYTE,
		COMPARE_GREAT_EQ_UBYTE,
		COMPARE_GREAT_EQ_SHORT,
		COMPARE_GREAT_EQ_USHORT,
		COMPARE_GREAT_EQ_INT,
		COMPARE_GREAT_EQ_UINT,
		COMPARE_GREAT_EQ_LONG,
		COMPARE_GREAT_EQ_ULONG,
		COMPARE_GREAT_EQ_FLOAT,
		COMPARE_GREAT_EQ_DOUBLE,

		//Memory Operations
		LOAD_BYTE,
		LOAD_SHORT,
		LOAD_INT,
		LOAD_LONG,
		STORE_BYTE,
		STORE_SHORT,
		STORE_INT,
		STORE_LONG,
		CREATE,
		DELETE,

		//Stack Operations
		PUSH_BYTE,
		PUSH_SHORT,
		PUSH_INT,
		PUSH_LONG,
		PULL_BYTE,
		PULL_SHORT,
		PULL_INT,
		PULL_LONG,

		//Cast Operations
		CAST_BYTE_SHORT,
		CAST_BYTE_INT,
		CAST_BYTE_LONG,
		CAST_BYTE_FLOAT,
		CAST_BYTE_DOUBLE,
		
		CAST_UBYTE_SHORT,
		CAST_UBYTE_INT,
		CAST_UBYTE_LONG,
		CAST_UBYTE_FLOAT,
		CAST_UBYTE_DOUBLE,
		
		CAST_SHORT_BYTE,
		CAST_SHORT_INT,
		CAST_SHORT_LONG,
		CAST_SHORT_FLOAT,
		CAST_SHORT_DOUBLE,
		
		CAST_USHORT_BYTE,
		CAST_USHORT_INT,
		CAST_USHORT_LONG,
		CAST_USHORT_FLOAT,
		CAST_USHORT_DOUBLE,
		
		CAST_INT_BYTE,
		CAST_INT_SHORT,
		CAST_INT_LONG,
		CAST_INT_FLOAT,
		CAST_INT_DOUBLE,
		
		CAST_UINT_BYTE,
		CAST_UINT_SHORT,
		CAST_UINT_LONG,
		CAST_UINT_FLOAT,
		CAST_UINT_DOUBLE,
		
		CAST_LONG_BYTE,
		CAST_LONG_SHORT,
		CAST_LONG_INT,
		CAST_LONG_FLOAT,
		CAST_LONG_DOUBLE,
		
		CAST_ULONG_BYTE,
		CAST_ULONG_SHORT,
		CAST_ULONG_INT,
		CAST_ULONG_FLOAT,
		CAST_ULONG_DOUBLE,

		
		CAST_FLOAT_BYTE,
		CAST_FLOAT_SHORT,
		CAST_FLOAT_INT,
		CAST_FLOAT_LONG,
		CAST_FLOAT_DOUBLE,
		
		CAST_DOUBLE_BYTE,
		CAST_DOUBLE_SHORT,
		CAST_DOUBLE_INT,
		CAST_DOUBLE_LONG,
		CAST_DOUBLE_FLOAT,

		//SPECIAL
		INTERRUPT
	};

	inline const std::unordered_map<std::string, size_t> nameToInstructionMap = 
	{
		{"noop", NOOP},

		{"set", SET},
		{"clear_flag", CLEAR_FLAG},
		{"set_flag", SET_FLAG},
		{"save_flag", SAVE_FLAG},
		{"save_state", SAVE_STATE},
		{"restore_state", RESTORE_STATE},

		{"add_byte", ADD_BYTE},
		{"add_short", ADD_SHORT},
		{"add_int", ADD_INT},
		{"add_long", ADD_LONG},
		{"add_float", ADD_FLOAT},
		{"add_double", ADD_DOUBLE},

		{"subtract_byte", SUBTRACT_BYTE},
		{"subtract_short", SUBTRACT_SHORT},
		{"subtract_int", SUBTRACT_INT},
		{"subtract_long", SUBTRACT_LONG},
		{"subtract_float", SUBTRACT_FLOAT},
		{"subtract_double", SUBTRACT_DOUBLE},

		{"multiply_byte", MULTIPLY_BYTE},
		{"multiply_short", MULTIPLY_SHORT},
		{"multiply_int", MULTIPLY_INT},
		{"multiply_long", MULTIPLY_LONG},
		{"multiply_float", MULTIPLY_FLOAT},
		{"multiply_double", MULTIPLY_DOUBLE},
		
		{"divide_byte", DIVIDE_BYTE},
		{"divide_ubyte", DIVIDE_UBYTE},
		{"divide_short", DIVIDE_SHORT},
		{"divide_ushort", DIVIDE_USHORT},
		{"divide_int", DIVIDE_INT},
		{"divide_uint", DIVIDE_UINT},
		{"divide_long", DIVIDE_LONG},
		{"divide_ulong", DIVIDE_ULONG},
		{"divide_float", DIVIDE_FLOAT},
		{"divide_double", DIVIDE_DOUBLE},
		
		{"modulo_byte", MODULO_BYTE},
		{"modulo_ubyte", MODULO_UBYTE},
		{"modulo_short", MODULO_SHORT},
		{"modulo_ushort", MODULO_USHORT},
		{"modulo_int", MODULO_INT},
		{"modulo_uint", MODULO_UINT},
		{"modulo_long", MODULO_LONG},
		{"modulo_ulong", MODULO_ULONG},
		
		{"and", AND},
		{"or", OR},
		{"xor", XOR},
		{"shift_left", SHIFT_LEFT},
		{"shift_right", SHIFT_RIGHT},
		{"rotate_left", ROTATE_LEFT},
		{"rotate_right", ROTATE_RIGHT},
		{"negate", NEGATE},

		{"jump", JUMP},
		{"jump_on_set", JUMP_ON_SET},
		{"jump_relative", JUMP_RELATIVE},
		{"jump_relative_on_set", JUMP_RELATIVE_ON_SET},
		{"return", RETURN},
		{"call", CALL},
		{"call_on_set", CALL_ON_SET},
		{"external_call", EXTERNAL_CALL},
		{"external_call_on_set", EXTERNAL_CALL_ON_SET},

		{"compare_equals", COMPARE_EQUALS},
		{"compare_not_equals", COMPARE_NOT_EQUALS},

		{"compare_less_byte", COMPARE_LESS_BYTE},
		{"compare_less_ubyte", COMPARE_LESS_UBYTE},
		{"compare_less_short", COMPARE_LESS_SHORT},
		{"compare_less_ushort", COMPARE_LESS_USHORT},
		{"compare_less_int", COMPARE_LESS_INT},
		{"compare_less_uint", COMPARE_LESS_UINT},
		{"compare_less_long", COMPARE_LESS_LONG},
		{"compare_less_ulong", COMPARE_LESS_ULONG},
		{"compare_less_float", COMPARE_LESS_FLOAT},
		{"compare_less_double", COMPARE_LESS_DOUBLE},

		{"compare_less_eq_byte", COMPARE_LESS_EQ_BYTE},
		{"compare_less_eq_ubyte", COMPARE_LESS_EQ_UBYTE},
		{"compare_less_eq_short", COMPARE_LESS_EQ_SHORT},
		{"compare_less_eq_ushort", COMPARE_LESS_EQ_USHORT},
		{"compare_less_eq_int", COMPARE_LESS_EQ_INT},
		{"compare_less_eq_uint", COMPARE_LESS_EQ_UINT},
		{"compare_less_eq_long", COMPARE_LESS_EQ_LONG},
		{"compare_less_eq_ulong", COMPARE_LESS_EQ_ULONG},
		{"compare_less_eq_float", COMPARE_LESS_EQ_FLOAT},
		{"compare_less_eq_double", COMPARE_LESS_EQ_DOUBLE},

		{"compare_great_byte", COMPARE_GREAT_BYTE},
		{"compare_great_ubyte", COMPARE_GREAT_UBYTE},
		{"compare_great_short", COMPARE_GREAT_SHORT},
		{"compare_great_ushort", COMPARE_GREAT_USHORT},
		{"compare_great_int", COMPARE_GREAT_INT},
		{"compare_great_uint", COMPARE_GREAT_UINT},
		{"compare_great_long", COMPARE_GREAT_LONG},
		{"compare_great_ulong", COMPARE_GREAT_ULONG},
		{"compare_great_float", COMPARE_GREAT_FLOAT},
		{"compare_great_double", COMPARE_GREAT_DOUBLE},

		{"compare_great_eq_byte", COMPARE_GREAT_EQ_BYTE},
		{"compare_great_eq_ubyte", COMPARE_GREAT_EQ_UBYTE},
		{"compare_great_eq_short", COMPARE_GREAT_EQ_SHORT},
		{"compare_great_eq_ushort", COMPARE_GREAT_EQ_USHORT},
		{"compare_great_eq_int", COMPARE_GREAT_EQ_INT},
		{"compare_great_eq_uint", COMPARE_GREAT_EQ_UINT},
		{"compare_great_eq_long", COMPARE_GREAT_EQ_LONG},
		{"compare_great_eq_ulong", COMPARE_GREAT_EQ_ULONG},
		{"compare_great_eq_float", COMPARE_GREAT_EQ_FLOAT},
		{"compare_great_eq_double", COMPARE_GREAT_EQ_DOUBLE},

		{"load_byte", LOAD_BYTE},
		{"load_short", LOAD_SHORT},
		{"load_int", LOAD_INT},
		{"load_long", LOAD_LONG},
		{"store_byte", STORE_BYTE},
		{"store_short", STORE_SHORT},
		{"store_int", STORE_INT},
		{"store_long", STORE_LONG},
		{"create", CREATE},
		{"delete", DELETE},

		{"push_byte", PUSH_BYTE},
		{"push_short", PUSH_SHORT},
		{"push_int", PUSH_INT},
		{"push_long", PUSH_LONG},
		{"pull_byte", PULL_BYTE},
		{"pull_short", PULL_SHORT},
		{"pull_int", PULL_INT},
		{"pull_long", PULL_LONG},

		{"cast_byte_short", CAST_BYTE_SHORT},
		{"cast_byte_int", CAST_BYTE_INT},
		{"cast_byte_long", CAST_BYTE_LONG},
		{"cast_byte_float", CAST_BYTE_FLOAT},
		{"cast_byte_double", CAST_BYTE_DOUBLE},
		
		{"cast_ubyte_short", CAST_UBYTE_SHORT},
		{"cast_ubyte_int", CAST_UBYTE_INT},
		{"cast_ubyte_long", CAST_UBYTE_LONG},
		{"cast_ubyte_float", CAST_UBYTE_FLOAT},
		{"cast_ubyte_double", CAST_UBYTE_DOUBLE},
		
		{"cast_short_byte", CAST_SHORT_BYTE},
		{"cast_short_int", CAST_SHORT_INT},
		{"cast_short_long", CAST_SHORT_LONG},
		{"cast_short_float", CAST_SHORT_FLOAT},
		{"cast_short_double", CAST_SHORT_DOUBLE},
		
		{"cast_ushort_byte", CAST_USHORT_BYTE},
		{"cast_ushort_int", CAST_USHORT_INT},
		{"cast_ushort_long", CAST_USHORT_LONG},
		{"cast_ushort_float", CAST_USHORT_FLOAT},
		{"cast_ushort_double", CAST_USHORT_DOUBLE},
		
		{"cast_int_byte", CAST_INT_BYTE},
		{"cast_int_short", CAST_INT_SHORT},
		{"cast_int_long", CAST_INT_LONG},
		{"cast_int_float", CAST_INT_FLOAT},
		{"cast_int_double", CAST_INT_DOUBLE},
		
		{"cast_uint_byte", CAST_UINT_BYTE},
		{"cast_uint_short", CAST_UINT_SHORT},
		{"cast_uint_long", CAST_UINT_LONG},
		{"cast_uint_float", CAST_UINT_FLOAT},
		{"cast_uint_double", CAST_UINT_DOUBLE},
		
		{"cast_long_byte", CAST_LONG_BYTE},
		{"cast_long_short", CAST_LONG_SHORT},
		{"cast_long_int", CAST_LONG_INT},
		{"cast_long_float", CAST_LONG_FLOAT},
		{"cast_long_double", CAST_LONG_DOUBLE},
		
		{"cast_ulong_byte", CAST_ULONG_BYTE},
		{"cast_ulong_short", CAST_ULONG_SHORT},
		{"cast_ulong_int", CAST_ULONG_INT},
		{"cast_ulong_float", CAST_ULONG_FLOAT},
		{"cast_ulong_double", CAST_ULONG_DOUBLE},

		
		{"cast_float_byte", CAST_FLOAT_BYTE},
		{"cast_float_short", CAST_FLOAT_SHORT},
		{"cast_float_int", CAST_FLOAT_INT},
		{"cast_float_long", CAST_FLOAT_LONG},
		{"cast_float_double", CAST_FLOAT_DOUBLE},
		
		{"cast_double_byte", CAST_DOUBLE_BYTE},
		{"cast_double_short", CAST_DOUBLE_SHORT},
		{"cast_double_int", CAST_DOUBLE_INT},
		{"cast_double_long", CAST_DOUBLE_LONG},
		{"cast_double_float", CAST_DOUBLE_FLOAT},

		{"interrupt", INTERRUPT}
	};
}