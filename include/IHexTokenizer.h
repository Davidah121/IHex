#pragma once
#include <iostream>
#include <vector>
#include <stdio.h>
#include <unordered_set>

namespace IHex
{
	enum IHexTokenType
	{
		INVALID,
		OPEN_SQ_BRACKET,
		CLOSE_SQ_BRACKET,
		OPEN_CURLY_BRACKET,
		CLOSE_CURLY_BRACKET,
		OPEN_PAREN,
		CLOSE_PAREN,
		GENERAL,
		NUMBER,
		OPERATOR,
		SEPARATOR,
		STATEMENT_END
	};
	inline static const std::unordered_map<size_t, std::string> TokenTypeNames = {
		{INVALID, "INVALID"},
		{OPEN_SQ_BRACKET, "OPEN_SQ_BRACKET"},
		{CLOSE_SQ_BRACKET, "CLOSE_SQ_BRACKET"},
		{OPEN_CURLY_BRACKET, "OPEN_CURLY_BRACKET"},
		{CLOSE_CURLY_BRACKET, "CLOSE_CURLY_BRACKET"},
		{OPEN_PAREN, "OPEN_PAREN"},
		{CLOSE_PAREN, "CLOSE_PAREN"},
		{GENERAL, "GENERAL"},
		{NUMBER, "NUMBER"},
		{OPERATOR, "OPERATOR"},
		{SEPARATOR, "SEPARATOR"},
		{STATEMENT_END, "STATEMENT_END"}
	};

	struct IHexToken
	{
		char type;
		std::string s;
	};

	class IHexTokenizer
	{
	public:
		static std::vector<IHexToken> tokenize(const std::string& data)
		{
			std::vector<IHexToken> output;

			bool inComments = false;
			IHexToken temp;
			for(char c : data)
			{
				if(output.size() > 0)
				{
					if(c == '/' && output.back().s == "/")
					{
						inComments = true;
						output.pop_back();
					}
				}

				if(inComments)
				{
					if(c == '\n')
						inComments = false;
				}
				else
				{
					auto it = knownSplitPoints.find(c);
					if(it != knownSplitPoints.end())
					{
						if(!temp.s.empty())
						{
							temp.type = GENERAL;
							if(temp.s.front() >= '0' && temp.s.front() <= '9')
							{
								temp.type = NUMBER;

								if(output.size() >= 2)
								{
									if(output.back().s == "-" && output[output.size()-2].type != GENERAL && output[output.size()-2].type != NUMBER)
									{
										output.pop_back(); //meant to go along with this number.
										temp.s = '-' + temp.s;
									}
								}
								if(output.size() >= 1)
								{
									if(output.back().s == ".")
									{
										output.pop_back(); //meant to go along with this number.
										temp.s = '.' + temp.s;
									}
								}
							}
							output.push_back(temp);
						}

						if(it->second != SEPARATOR)
						{
							if(c == '.' && temp.type == NUMBER)
							{
								//this is apart of that number most likely
								output.pop_back();
								temp.s += c;
								continue;
							}

							//check if its a combo operator
							if(output.back().type == OPERATOR)
							{
								std::string tempComboOp = output.back().s + c;
								auto it2 = knownComboOperators.find(tempComboOp);
								if(it2 != knownComboOperators.end())
								{
									//combo op
									output.pop_back();
									temp.type = OPERATOR;
									temp.s = tempComboOp;
									output.push_back(temp);
									
									temp.type = INVALID;
									temp.s.clear();
									continue;
								}
							}
							
							temp.type = it->second;
							temp.s = c;
							output.push_back(temp);
						}

						temp.type = INVALID;
						temp.s.clear();
					}
					else if(c > ' ')
						temp.s += c;
				}
			}

			if(!temp.s.empty())
			{
				temp.type = GENERAL;
				if(temp.s.front() >= '0' && temp.s.front() <= '9')
				{
					temp.type = NUMBER;

					if(output.size() >= 2)
					{
						if(output.back().s == "-" && output[output.size()-2].type != GENERAL && output[output.size()-2].type != NUMBER)
						{
							output.pop_back(); //meant to go along with this number.
							temp.s = '-' + temp.s;
						}
					}
					if(output.size() >= 1)
					{
						if(output.back().s == ".")
						{
							output.pop_back(); //meant to go along with this number.
							temp.s = '.' + temp.s;
						}
					}
				}
				output.push_back(temp);
			}
			
			return output;
		}
	private:
		static const std::unordered_map<char, char> knownSplitPoints;
		static const std::unordered_set<std::string> knownComboOperators;
	};

	inline const std::unordered_map<char, char> IHexTokenizer::knownSplitPoints = {
		{'.', OPERATOR},
		{'*', OPERATOR},
		{'&', OPERATOR},
		{'!', OPERATOR},
		{'|', OPERATOR},
		{'~', OPERATOR},
		{'^', OPERATOR},
		{'+', OPERATOR},
		{'-', OPERATOR},
		{'=', OPERATOR},
		{'<', OPERATOR},
		{'>', OPERATOR},
		{'%', OPERATOR},
		{'/', OPERATOR},

		{' ', SEPARATOR},
		{'\n', SEPARATOR},

		{'[', OPEN_SQ_BRACKET},
		{']', CLOSE_SQ_BRACKET},
		
		{'{', OPEN_CURLY_BRACKET},
		{'}', CLOSE_CURLY_BRACKET},

		{'(', OPEN_PAREN},
		{')', CLOSE_PAREN},

		{';', STATEMENT_END}
	};

	inline const std::unordered_set<std::string> IHexTokenizer::knownComboOperators = {
		{"->"},
		{"--"},
		{"-="},
		{"*="},
		{"|="},
		{"!="},
		{"+="},
		{"++"},
		{"~="},
		{"=="},
		{"<="},
		{">="},
		{"^="},
		{"/="}
	};
}