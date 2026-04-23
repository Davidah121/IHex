# IHex
An inprogress platform for making an interpreted language for C / C++. Can be done in any language actually but primarily designed for C++. 

In its current state, it only provides functionality for bytecode and a Assembler and is pretty lightweight but high performance. No JIT (Just in time) compiler is provided but adding one is possible and should be "simple" since the bytecode instructions are pretty simple. With that in mind, you should expect lower performance than any JIT interpreted language.

In its current and future state, it provides a framework for any language someone wishes to implement on top of the byte code so a developer may just implement the byte code interpreter and still have the same expected functionality. In its future state, a C style programming language will be provided that allows easy programming instead of using an Assembly styled language.

# Functionality
The interpreter needs a compiled program, which may be pre compiled or compiled at runtime, and also needs external functions to be mapped. These external functions must be mapped originally and can not be mapped after the fact. Meaning that the original C/C++ program that has the interpreter must predefine all of the external functions and map them so this can not be changed after the fact. If the interpreted code needs a function that was not originally mapped, an exception will be thrown for not being able to map the needed external functions. You could always use a shared library loaded at runtime that maps functions too so they don't have to be statically compiled with the root program.

For the root program, a initialization would look like this

```C++
#include <IHexInterpreter.h>
#include <IHexAssembler.h>
using namespace IHex;
int main()
{
	IHexInterpreter interpreter;
	IHexExecutable program = IHexAssembler::readFromFile("exampleProgram.IHEX");
	interpreter.loadProgram(program);
	interpreter.run();
	return 0;
}
```

In this case, exampleProgram.IHEX is a precompiled program though if it were source assembly, it'd be more like this:
```C++
#include <IHexInterpreter.h>
#include <IHexAssembler.h>
using namespace IHex;
int main()
{
	IHexInterpreter interpreter;
	IHexExecutable program = IHexAssembler::assembleFile("sourceProgram.txt");
	interpreter.loadProgram(program);
	interpreter.run();
	return 0;
}
```

The interpreter may be reset which puts the interpreter into an initial state which allows the code to be rerun without reloading the entire thing though if the initial values in the stack were modified, it may make more sense to completely reload it.

If an external function is required, it should be defined as follows and mapped as follows:

```C++
#include <IHexInterpreter.h>
#include <IHexAssembler.h>
using namespace IHex;
void testFunction1(IHexInterpreter& ptr, const ConvertedInstruct& instr)
{
	ptr.getRegister(6) = getTimeNano();
}
void printIntPointer(IHexInterpreter& ptr, const ConvertedInstruct& instr)
{
	uint8_t* stackPointer = ptr.getStackCounter();
	//move back 8 values and read
	int32_t* intP = *(int32_t**)(stackPointer-8);
	printf("%d\n", *intP);
}

int main()
{
	IHexInterpreter interpreter;
	IHexExecutable program = IHexAssembler::assembleFile("sourceProgram.txt");
	interpreter.mapExternalFunction("testFunction1", testFunction1);
	interpreter.mapExternalFunction("printIntPointer", printIntPointer);
	interpreter.loadProgram(program);
	interpreter.run();
	return 0;
}
```

This approach gives the functions direct access to the interpreter's stack, registers, and program counter (important for JIT compiler) along with the actual instruction that led to this being called. The expectation is that the arguments are on the stack.

Its also possible to go the other way and call specific functions in the interpreted byte code provided they were exported by name.

```C++
#include <IHexInterpreter.h>
#include <IHexAssembler.h>
using namespace IHex;
int main()
{
	IHexInterpreter interpreter;
	IHexExecutable program = IHexAssembler::assembleFile("sourceProgram.txt");
	interpreter.loadProgram(program);
	auto it = interpreter.getInternalFunctions().find("fakeCosine");
	if(it == interpreter.getInternalFunctions().end())
		throw std::runtime_exception("Failed to find the function \"fakeCosine\"");
	interpreter.run(it->second);
	return 0;
}
```
Here, it can look up the start point of that function and run only that function. No arguments were set here but if arguments were needed, they should be pushed onto the interpreter's stack before running. Any function can be exported from the byte code but every function needs a return otherwise unknown errors can occur such as running other functions that were not intended to be run.

# Byte code specifics
For the Assembly, it has the following format:
```
.data:
	import testFunction1
	import printIntPointer
	const long MILLION=1000000
	int xValue=-32

.text:
	SET %R0 0
	LoopStart:
		COMPARE_GREAT_EQ_ULONG %R0 MILLION
		JUMP_ON_SET LoopEnd
		ADD_LONG %R0 %R0 1
		JUMP LoopStart
	LoopEnd:
		EXTERNAL_CALL testFunction1
		LOAD_INT %R0 xValue
		ADD_INT %R1 %R0 48
		STORE_INT xValue %R1
		CREATE %R2 4
		ADD_INT %R0 %R0 %R1
		STORE_INT %R2 %R0
		PUSH_LONG %R2
		EXTERNAL_CALL printIntPointer
		DELETE %R2
```

Everything under .text are the instructions that will be executed. Everything under .data is all of the static data needed or constants needed. Labels may be defined and referenced in jumps. It may also be treated the same as any constant. 

All constants are pasted directly in and does not go into the stack at the start of execution. They MUST be literals (not to say that this is currently enforced yet but it will).

External functions must be defined in the .data section and may be referenced by name through the "import" keyword

All other values go on the stack and must be loaded. The variable can be referenced by name but it will give the memory address. This allows arrays to also be stored pretty easily.

Each instruction has intended arguments which will be discussed at a later date but for now assume that the first argument is the where the result goes into if it has a result and the other arguments are the operands.

If the Instruction does not have a return result, first argument is the actual argument. Say for Create. Create has 2 arguments. 1st one is the result (the returned address). 2nd one is the size in bytes to create.

Delete, however, does not have a return result so the first argument is just the address to delete.

There are 8 "registers" that can be used freely. They begin with '%' and range from %R0 to %R7. There are a few special values that may take the place of an operand in the instruction. Literal values (Immediate values) use a special value to signify its not a normal "register". In practice, this is implemented by adding a special register so the code is simple.

The return register may be used like any other register but its designated use is for return values. A program is free to ignore this and use it however they see fit just like in normal ASM.

The stack pointer is usable and also takes up a special register slot. This register can be modified like any other register but just like the Immediate register, will be modified outside of the programs instructions. All stack instructions modify this register and will set it to be the current actual stack pointer regardless of any changes made before.

There is a separate special value that will be replaced too. Its for referencing variables on the stack since those values have yet to be set and the stack itself has to be initialized by the interpreter.

While not used here, the keyword "export" can be used to expose a label to the outside that may be called as a function.

# Performance
At its current state, it performs closer to Java before its JIT compiler kicks in. The performance numbers are percentages of unoptimized C++ for the following function:

```C++
void baseline()
{
	uint64_t x = 0;
	while(x < 1000000)
	{
		x++;
	}
}
```

Translating this into different languages and timing it results in the following table:
|C++|Bad C++|Java|IHex|Lua|Python|
|---|-------|----|----|---|------|
|100%|5.7%|22.8%|4.4%|0.9%|0.6%|

You could of course use LuaJIT or PyPy and achieve even better speeds for those languages but those are also JIT compiled.

For smaller numbers, before Java's JIT kicks in, java is about 3-5% faster than IHex. Using 10000 instead of 1000000.
For my testing, the interpreter achieved about 6.4-7ns per loop. The way to be faster would be to introduce a JIT compiler.

Note that "Bad C++" here is a modified version of the baseline function that introduces more redirections and more a fake programm counter. It serves as a true baseline to what any interpreted language should be compared to as interpreted languages do add in redirections that can't be inlined without a JIT compiler and they also need to modify a program counter. Without JIT, this should be the floor of what is achievable for a fully fleshed out language. If the language is small, its potentially reasonable to perform better than this.

A note about PyPy. After testing, pypy for smaller numbers can be drastically slower as it stalls to compile the loop. This puts an lower bound on performance as the compilation takes up a lot of time. Java does not exhibit this behavior as it maintains great performance for lower iterations too.

All of this to say that this simple code (easy enough to follow and modify) can compete with existing interpreted languages. Javascript also exist but for a simple interpreter (no JIT), I'd expect it to be slower than Lua but faster than raw python. Most cases focus on Node.js which uses a full Javascript engine and is expected to perform worse than Java.

For fun, I tested [TinyJS](https://github.com/MarcoLizza/tiny-js) by writing the same loop. A very small modification was needed so that it would perform 1 million loops and not throw an exception but after timing it, it was 0.05% the speed of unoptimal C++ running the same code. This is not to say that TinyJS is pointless or that any of these languages are pointless. They serve different purposes. You could use QuickJS instead or just stick with any JIT based interpreted language that you build into your C++ code. TinyJS is intended to be small enough to embed into memory constraint systems while giving the benefits of using a higher level language. In its documentation, it specifically states that loops will run slow due to how it parses the language.

In practice, this allows for dynamic modification of a C++ application without a significant lost in performance though a JIT compiler would provide far better performance. The best performance you could ever expect would be about the same speed unoptimized C++ provides though in practice, it would be closer to what Java provides.

Something worth noting is that the cost of tracking calls is negligible and introducing a spin lock, if locking is done a bit sparingly, adds a nanosecond per loop on average going from 6.5ns per loop to 7.5ns which allows a separate thread to read the "hot spots" of the instructions, compile them, and replace them without too much slowdown.

# Porting Considerations
In its current state, porting between languages was not considered but its not impossible. The only strict requirements are that 64 bit arithmetic is possible, type punning is possible, and that unsigned arithmetic is possible. All other things can be emulated if needed.

Memory storing and loading can be done via ID values instead of direct memory addresses. These ID values just must make sure that they are separated by the appropriate sizes as the expectation is that they work just like C pointers.

0 must NEVER be a valid location to reference from and should always be treated as nullptr. Pointers to functions are not required BUT you must be able to call an external function by an ID value and receive arguments from the interpreter's stack.

Other than this every language, including python, can actually implement the interpreter with ease as it is pretty lightweight and not code heavy.

If desired, though not recommended, the interpreter can reject certain operations such as all 64 bit instructions and unsigned instructions. Doing so will cause issues with precompiled code or any programmer that is expecting the ported / custom interpreter to behave like the reference one and support all of the basic functionality and therefore is not recommended. 

# Future work
The next approach for this project is to introduce a high level language that gets compiled into that runnable byte code. Should be similar to C.

The project should also add in debugging information letting groups of byte code instructions be related to source code.

If desired, the Interpreter should enforce memory safety at the Interpreter level and not the byte code level. This would prevent the interpreted byte code from reading/modifying memory it shouldn't at the cost of performance.