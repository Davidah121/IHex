#include <catch_amalgamated.hpp>
#include "IHexTokenizer.h"
using namespace IHex;

TEST_CASE("Basic Tokenization and operator grouping", "[IHEX Tokenizer]")
{
	std::vector<IHexToken> allTokens = IHexTokenizer::tokenize(R"V0N0(
		int value = 32; //This is a comment. Should not be considered
		double t=1.23;
		float v = .1234;
		char negValue = -1;
		char comboV = 23-12;
		for(int i=0; i<32; i++){
			value += 1;
		}
	)V0N0");

	std::vector<IHexToken> expected = {
		{GENERAL, "int"},
		{GENERAL, "value"},
		{OPERATOR, "="},
		{NUMBER, "32"},
		{STATEMENT_END, ";"},
		
		{GENERAL, "double"},
		{GENERAL, "t"},
		{OPERATOR, "="},
		{NUMBER, "1.23"},
		{STATEMENT_END, ";"},
		
		{GENERAL, "float"},
		{GENERAL, "v"},
		{OPERATOR, "="},
		{NUMBER, ".1234"},
		{STATEMENT_END, ";"},

		
		{GENERAL, "char"},
		{GENERAL, "negValue"},
		{OPERATOR, "="},
		{NUMBER, "-1"},
		{STATEMENT_END, ";"},

		
		{GENERAL, "char"},
		{GENERAL, "comboV"},
		{OPERATOR, "="},
		{NUMBER, "23"},
		{OPERATOR, "-"},
		{NUMBER, "12"},
		{STATEMENT_END, ";"},

		
		{GENERAL, "for"},
		{OPEN_PAREN, "("},
		{GENERAL, "int"},
		{GENERAL, "i"},
		{OPERATOR, "="},
		{NUMBER, "0"},
		{STATEMENT_END, ";"},
		
		{GENERAL, "i"},
		{OPERATOR, "<"},
		{NUMBER, "32"},
		{STATEMENT_END, ";"},
		
		{GENERAL, "i"},
		{OPERATOR, "++"},
		{CLOSE_PAREN, ")"},
		{OPEN_CURLY_BRACKET, "{"},
		

		{GENERAL, "value"},
		{OPERATOR, "+="},
		{NUMBER, "1"},
		{STATEMENT_END, ";"},
		{CLOSE_CURLY_BRACKET, "}"}
	};

	REQUIRE(expected.size() == allTokens.size());

	for(size_t i=0; i<allTokens.size(); i++)
	{
		CHECK(allTokens[i].type == expected[i].type);
		CHECK(allTokens[i].s == expected[i].s);
	}
}

//clang++ -g -O2 -I include -I C:/Libraries/catch2 -L C:/Libraries/catch2 -l catch src/IHexAssembler.cpp src/IHexInterpreter.cpp unitTest/*.cpp -o IHexTEST.exe