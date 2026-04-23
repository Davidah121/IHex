# Purpose
Need an interpreted language that is both fast and simple to use while also providing an understanding of these types of systems.

Javascript, Lua, etc. all exists so one of the main strengths of this language should be in how lightweight it is for the performance you get.

# Performance Hopes
It must be faster than tiny-js. If it is faster than quickJS or even Lua, that'd be the best case scenario.
Baring that, if it is close to unoptimized C++ performance, it'd be perfect.

# Preliminary work
"test.cpp" includes a very barebones prototype of a highly basic interpreter that runs the code:
```C++
int x=0;
while(x < 1000000)
	x++;
```
This is timed and compared against the unoptimized C++ version (that is compiled without optimizations) and tested against python attempting to compile it in python as well if possible.

From testing, unoptimized C++ runs it 10x faster but python runs it 10x slower. Note that this is just byte code and would need to be compiled from an existing language (needs to be created) first.

Note that this type of performance is not bad as 3-4 milliseconds is both better than python and means that on average, each loop takes 3-4 milliseconds.

Note that because of how barebones the interpreter is, its possible and likely that it will perform worse as it grows in complexity.

# High level language requirements
The high level language that any programmer interacts with should be simple to follow, strongly typed, allow structures, allow casting, allow type punning, and allow external functions that must be binded before being run.

The expectation from the binded functions is that it will be a function call and never pasted inline.

The interpreter should be able to determine the exact line of fault upon any error so debug information should be included in a file if requested (just needs to refer back to the file + line number)

Typing style similar to C

Must have access to a stack, heap memory (can be smart memory and can have restrictions)

Should be structure based but having access to constructors and destructors are nice so these may be added. This just means that for each function, for every pop that corresponds to an object, it should call that destructor.

This also means for all new calls that have a delete associated with it, it should call the destructor.

Does this have the same memory issues as C? Probably yeah. You can work on this in the same way that rust works. 

# Interpreter requirements
Only needs to run the byte code. Optionally use the debug information.

Must provide a stack that should be separate from any other memory. Instructions should be in their own area away from the stack. 

Heap memory or anything allocated with new/malloc/whatever it'll be should be treated differently from normal new/malloc. These should be allocated as if they were smart memory so when the interpreter is exited, it can properly deallocate that memory. Extra restrictions on memory may be applied.

Memory from C++ must be able to be passed through. This may be through external functions that a programmer provides to the Interpreter. Memory from the Interpreter should also be able to be sent to C++ functions that want / need it. If you must protect your memory, use anything else but this language. Its not what it is for.

External functions must map by name and accept some state. This may be all the necessary state information like program counter, stack counter, "registers", and the stack itself. This way you can pass as many values into a function as desired.

Note that polymorphism is a thing so be mindful of how you link functions

# Low level byte code
There should not be a ton of functions. Limit the functions to basic ones and additional ones for types.

Note that the types are as follows:
- byte / ubyte (8 bit)
- short / ushort (16 bit)
- int / uint (32 bit)
- long / ulong (64 bit)
- float (32 bit)
- double (64 bit)

These will not be specified in the low level byte code but functions are separated by them:
- add_byte
- add_short
- add_int
- add_long
- add_float
- add_double

Noting that a cast will be needed to properly add values of different types together. Unsigned values may not need this as those are a case of interpretation

With this in mind, the basic functions (not including duplicates for types) are:
- NOOP
- SET
- ADD (10)
- SUBTRACT (10)
- MULTIPLY (10)
- DIVIDE (10)
- REMAINDER (10)
- MODULO (10)
- AND
- OR
- XOR
- SHIFT_LEFT
- SHIFT_RIGHT
- JUMP
- JUMP_ON_SET
- JUMP_RELATIVE
- JUMP_RELATIVE_ON_SET
- COMPARE_LESS (10)
- COMPARE_GREATER (10)
- COMPARE_EQUAL
- COMPARE_LESS_EQ (10)
- COMPARE_GREATER_EQ (10)
- RETURN
- CALL
- EXTERNAL_CALL
- LOAD
- STORE
- NEW
- DELETE
- PUSH
- PULL
- CAST

In total, should be below 128 basic functions but required to be below 256 functions

When compiling code, functions should all get labels that can be used later down the line for jumps and calls.

Also, a user should be allowed to write direct byte code in place using a special keyword and that byte code should be placed inline where they wrote it.


# High Level Language specifics
The language as stated before, should be able to construct and destruct structures like so:
```C
struct TestStructure
{
	void TestStructure(TestStructure& this)
	{
		this.v = 32;
		this.c = 100;
	}
	void ~TestStructure(TestStructure& this)
	{

	}
	int getStuff(TestStructure& this)
	{
		return v+c;
	}
	TestStructure copy(TestStructure& this)
	{
		TestStructure temp = TestStructure();
		temp.v = this.v;
		temp.c = this.c;
		temp.x = this.x;
		temp.y = this.y;
		temp.b = this.b;
		return temp;
	}
	int v;
	int c;
	double x;
	double y;
	char b;
};
```

This approach simplifies things a bit since each structure may have variables and functions but they all have explicit return types and all take in "this" explicitly.
Doing it this way simplifies things. Returning any object should avoid invoking the destructor. Note that you can have a dedicated copy constructor as well.

This approach lets a structure act as a namespace which lets all functions be called as such:
```C
//way one
TestStructure t = TestStructure();
t.getStuff();

//way two
TestStructure t2;
TestStructure::TestStructure(&t2);
TestStructure::getStuff(&t2);
```
Note that in practice, way one will be converted into way two in code compilation for simplicity but will need to record the line that it originally was on

Outside of these specific things, the concept of public, private, protected does not exist and the concept of inheritance does not exist either.
These exist for RAII purposes or to simplify the code and allow easy intergration with C++

Casting should be handled in the C way but to simplify the final compliation, translate them into specific functions.

Polymorphism should exist for certain. This requires every function to be boundable by name and argument types.
```C
void function1(int v);
void function1(float v);
```

this should be allowed and will be converted into something like this:
```C
function1(int)
function1(float)
```
for compiling purposes. Like usual, return types may not be the only thing that is different. The arguments must be different. Either the number of them or the their types.

# First Implementation
The first iteration should focus on the low level byte code and only that. This is what will be distributed most likely and will also be the only thing that a developer needs to include with their program. Will be a DLL that is packaged alongside the program.
Yes it can be overriden by malicious actors just like every other DLL so if desired, use a static library.

With this in mind, a basic Assembler should be implemented too that takes in plain text and converts it into byte code that can be run.

This separates into 3 main files (not including .cpp files):
- IHexInterpreter
- IHexLinker
- IHexAssembler

The Interpreter is in charge of actually running byte code

The Linker is in charge of mapping external function calls for the Interpreter to use for the run code

The Assembler is in charge of taking plain text code and converting it to byte Instructions


# Later Implementation
Improve speed of execution as currently it takes 8 milliseconds to run that basic looping code (8 nanoseconds per loop). A reduction of 4x is desired as with the right tools, pypy (JIT python interpreter) can run that same code in 3 milliseconds (3 nanoseconds per loop) compared to normal python which is 44 milliseconds (44 nanoseconds per loop). The baseline code sits at about 0.45 milliseconds total runtime (0.45 nanoseconds per loop) which is unoptimized C++ code. This does not include the cost of linking and compiling as it is assumed that for optimal speed, the program is pre compiled into byte code. This also means that pypy's extra startup time and python's extra startup time are not included either. The code should run as it would be intended to be used in practice.

Speed of execution is mostly down to the cost of not being able to run functions inline making things slower than necessary. Groups of instructions being called one after the other should be able to be inlined, assuming no jump instruction or branch or anything like that, which allows the code to take advantage of the full pipeline getting closer to C performance. This requires that the interpreter may run newely generated code.

This isn't surprising actually. If you look at C / C++ and attempt to do the same thing, you'll find that the performance is pretty bad going up to similar numbers. Function calls and Jumps mess with the pipeline since even though data may be in cache, the pipeline has to adjust around the jump. A function call does more than just jump too. It also stores state and restores that state.

The trickiest part is that the fastest that we could ever hope for is 5 milliseconds to run that code without compiling to directly runable code. This is due to not only the extra redirection but the constant increase of the program counter. Normally this is handled by the CPU directly which is free but here, the interpreter must manually increase it. 

# JIT
It is possible to map executable sections that consist of compiled code into memory. This is OS dependent and processor dependent so some care must be taken. The process of JIT here is simplified as our goal is to create an external function that consists of the basic instructions that we wish to call. Those get converted into x86 instructions almost directly and then mapped into an executable section. From there, replace the start of the section of instructions with a single EXTERNAL_CALL instruction which points to the new code we generated. Say for example this:
```
data:
	extern testFunction1 = 0

text:
	SET R0 0
	CMP_GE R0 1000000
	JMP_CON 4
	ADD_LONG R0 R0 1
	JMP 0
	EXTERNAL_CALL 0 
```

This is easy to replace with compiled code by simply doing this:
```
data:
	extern testFunction1 = 0

text:
	SET R0 0
	EXTERNAL_CALL 1
	EXTERNAL_CALL 0 
```

where EXTERNAL_CALL 1 refers to a function that the interpreter mapped. All external functions must be mapped before starting the interpreter so in this case '1' refers to the next available function that the interpreter mapped itself. Its not a function from the programmer themselves.

The actual code it would replace it with would be something like the compiled version of this:
```C
void JIT_Function1(IHexInterpreter& ptr, const ConvertedInstruct& instr)
{
	uint64_t x = ptr.getRegister(0);
	while(x < 1000000)
		x++;
	ptr.programCounter += 4;
	return;
}
```

The important part here is that the state of programCounter must also be adjusted correctly. Here even though we adjusted the code directly, Its harder in practice to just remove whole sections of code so instead of replacing them completely, they would still exist like so:
```
.data:
	extern testFunction1 = 0

	char[] string = "this is a
	multiline string"


.text:
	SET R0 0
	EXTERNAL_CALL 1
	JMP_CON 4
	ADD_LONG R0 R0 1
	JMP 0
	EXTERNAL_CALL getTimeNano 
```

It'd be up to that external_call function to adjust the program counter in a way that expresses how many instructions it needs to skip that were compiled "just in time".

Being mindful of how much to optimize is very important too. In this case, I continued until the first external call "EXTERNAL_CALL 0" ignoring "SET R0 0" as that is not on the hot path either. 

These "Hot Paths" should be recorded in someway so maybe an additional counter for how many times each instruction line is called and after say 100K, compile it and map it using a separate thread. This would require synchronization between those threads by the way. Not ideal. Using Atomics would make it more efficient since it would be busy waiting a lot.

# Function Calls and External Function Calls
While I do not wish to enforce specifics in any code written by a user, for external function calls, there must be some standardization so all external functions mapped will work regardless of how an interpreter or compiler works provided they follow this rule.
The main point is that all function calls should assume that the arguments are pushed onto the stack. 

Specifically EVERY external function call MUST assume that the arguments are pushed on to the interpreter's stack.
Functions implemented directly need not assume this. Just that the interpreter's process counter is saved and pushed on to the stack. The other registers and stack pointer are not saved though can be saved optionally using SAVE_STATE. 

This results in some confusion about what should be stored and how. Special instructions should be added to allow certain functionality such as easier stack manipulation through modifying it directly and allowing memory to be loaded from a spot in stack memory directly instead of having to push and pop a bunch (though this translates better to direct x86).

Currently, SaveState() and RestoreState() are being used for CALL and RETURN respectfully but this requires storing extra data not needed and does not allow for direct modification of register memory so this wouldn't be directly possible:
```C++
void modifyMe(int& x)
{
	x++;
}
```
x would have to pushed onto the stack and then it could be possible which results in more unnecessary code. It'd make more sense to allow R0 to be x and let this function modify it directly by not restoring registers.

Another approach is to keep the same functionality it currently has and just ignore this coding approach as bad code since it should be inlined anyways.

EXTERNAL_CALL does not save state or anything either so it behaves more like a jump. If direct control is needed, just use JMP and manually backup I guess.


# Labels and Variables
It is advantageous to be able to refer to things by name even in Assembly. Here, it is no different. Internally, it will be converted properly to just numbers.
There must be a separation between Labels, Literal Numbers and characters, functions, and variables/constants

Lets start with Labels and Variables. All of these should begin with a letter or '_'. They may not begin with a number or any other special character. A Label may not share the same name as another Label nor may it share the name of any Variable or constant.
In code, Labels must end with a colon. Since they must end in a colon, they may share the name of a built in instruction as they can't be matched. The colon is apart of the label name. Variables may never include a colon. (no different than existing coding languages)

For Literals, they must begin with a number or a '-' for negative numbers or it can be hexadecimal or binary if it begins with '0b' or '0x' or it can begin with '.' if its a floating point number and the 0 in front is ommitted.
In order to specify a single precision float, 'f' must be added at the end. Otherwise a double precision floating point is assumed. It will not be inferred by the instructions surrounding it.

Registers must begin with '%R' and can range from R0 to R7

# High Level Language specifics
Going with a C styled language where there is either a defined entry point or there is no entry point and it is a set of functions that may be called from outside (say update / render / parse / etc.) All functions get converted into labels which can be referenced outside of the compiled interpreted code if needed. 

Polymorphism is allowed. Similar to javascript, objects can be created and destroyed once out of scope. A Garbage collector should be maintained that synchronizes with all things happening in the interpreter and outside the interpreter. 

All structures are treated similarly to namespaces where functions under that structure are considered only accessable to it alongside variables. This allows the use of '.' notation to call functions

Memory can be handled in the exact same way as C but it would be better to have a garbage collector and prevent loading or storing at memory addresses that were not previously allocated. This means that explicit memory operations should 