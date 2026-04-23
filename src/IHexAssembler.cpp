#include "IHexAssembler.h"
#include "IHexInstruction.h"
#include "IHexInterpreter.h"
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>
#include <fstream>

namespace IHex
{
	std::string toLowercase(const std::string& str)
	{
		std::string output;
		for(char c : str)
		{
			output += std::tolower(c);
		}
		return output;
	}

	std::vector<std::string> splitBySpace(const std::string& line)
	{
		std::vector<std::string> output;
		std::string temp = "";
		for(char c : line)
		{
			if(c == ' ')
			{
				if(temp.size() > 0)
					output.push_back(temp);
				temp.clear();
			}
			else
			{
				temp += c;
			}
		}
		if(!temp.empty())
			output.push_back(temp);
		return output;
	}

	std::vector<std::string> splitByLinebreak(const std::string& line)
	{
		std::vector<std::string> output;
		std::string temp = "";
		for(char c : line)
		{
			if(c == '\n')
			{
				if(temp.size() > 0)
					output.push_back(temp);
				temp.clear();
			}
			else
			{
				temp += c;
			}
		}
		if(!temp.empty())
			output.push_back(temp);
		return output;
	}

	uint64_t convertFromHexadecimal(const std::string& line)
	{
		uint64_t output = 0;
		for(int i=2; i<line.size(); i++)
		{
			char v = toupper(line[i]);
			if(v >= '0' && v <= '9')
				v -= '0';
			else if(v >= 'A' && v <= 'F')
				v -= 'A' + 10;
			else
				throw std::runtime_error("FAILED TO READ HEXADECIMAL LITERAL. INVALID CHARACTER FOUND");

			output = (output<<4) + v;
		}
		return output;
	}

	uint64_t convertFromBinary(const std::string& line)
	{
		uint64_t output = 0;
		for(int i=2; i<line.size(); i++)
		{
			char v = line[i];
			if(v == '0')
				v = 0;
			else if(v == '1')
				v = 1;
			else
				throw std::runtime_error("FAILED TO READ BINARY LITERAL. INVALID CHARACTER FOUND");
			output = (output<<1) + v;
		}
		return output;
	}


	template<typename T>
	T convertNumberFromString(const std::string& s)
	{
		return std::stoll(s);
	}

	template<>
	double convertNumberFromString<double>(const std::string& s)
	{
		return std::stod(s);
	}
	template<>
	float convertNumberFromString<float>(const std::string& s)
	{
		return std::stof(s);
	}
	template<>
	int8_t convertNumberFromString<int8_t>(const std::string& s)
	{
		return std::stoll(s);
	}
	template<>
	int16_t convertNumberFromString<int16_t>(const std::string& s)
	{
		return std::stoll(s);
	}
	template<>
	int32_t convertNumberFromString<int32_t>(const std::string& s)
	{
		return std::stoll(s);
	}
	template<>
	int64_t convertNumberFromString<int64_t>(const std::string& s)
	{
		return std::stoll(s);
	}

	template<>
	uint8_t convertNumberFromString<uint8_t>(const std::string& s)
	{
		return std::stoull(s);
	}
	template<>
	uint16_t convertNumberFromString<uint16_t>(const std::string& s)
	{
		return std::stoull(s);
	}
	template<>
	uint32_t convertNumberFromString<uint32_t>(const std::string& s)
	{
		return std::stoull(s);
	}
	template<>
	uint64_t convertNumberFromString<uint64_t>(const std::string& s)
	{
		return std::stoull(s);
	}

	template<typename T>
	uint64_t typePunToUINT64(T value)
	{
		return value;
	}

	template<>
	uint64_t typePunToUINT64<double>(double value)
	{
		return *(uint64_t*)&value;
	}

	template<>
	uint64_t typePunToUINT64<float>(float value)
	{
		uint32_t temp = *(uint32_t*)&value;
		return temp;
	}

	//always converts into a 64 bit value but has to be type punned into the correct type.
	uint64_t parseNumber(const std::string& str)
	{
		uint64_t output = 0;
		//its a literal number. If its 0x or 0b, it can't be directly cast
		if(str.find('.') != SIZE_MAX)
		{
			//its a floating point number. It may be a float and not a double though
			if(str.back() == 'f') //its a single precision float
				*(float*)&output = std::stof(str);
			else  //its a double precision float
				*(double*)&output = std::stod(str);
		}
		else if(str[0] == '0' && str[1] == 'x')
		{
			//hexadecmal
			output = convertFromHexadecimal(str);
		}
		else if(str[0] == '0' && str[1] == 'b')
		{
			//binary
			output = convertFromBinary(str);
		}
		else
		{
			output = std::stoll(str);
		}
		return output;
	}



	template<typename T>
	void parseVariable(const std::string& name, const std::string& righthandSide, bool varType, IHexExecutable& ihexEXE, std::unordered_map<std::string, std::pair<bool, uint64_t>>& variableMap)
	{
		T temp = convertNumberFromString<T>(righthandSide);
		if(varType == IHexAssembler::TYPE_CONST)
		{
			variableMap.insert({name, {varType, typePunToUINT64(temp)}});
		}
		else
		{
			uint64_t offset = ihexEXE.staticDataSection.size();
			for(int i=0; i<sizeof(T); i++)
				ihexEXE.staticDataSection.push_back(0);
			T* startPoint = (T*)(ihexEXE.staticDataSection.data() + ihexEXE.staticDataSection.size()-sizeof(T));
			*startPoint = temp;

			variableMap.insert({name, {varType, offset}});
		}
	}

	template<>
	void parseVariable<char>(const std::string& name, const std::string& righthandSide, bool varType, IHexExecutable& ihexEXE, std::unordered_map<std::string, std::pair<bool, uint64_t>>& variableMap)
	{
		char temp;
		if(righthandSide.front() == '\'' && righthandSide.back() == '\'')
			temp = righthandSide[1];
		else
			temp = convertNumberFromString<char>(righthandSide);

		if(varType == IHexAssembler::TYPE_CONST)
		{
			variableMap.insert({name, {varType, temp}});
		}
		else
		{
			uint64_t offset = ihexEXE.staticDataSection.size();
			for(int i=0; i<sizeof(char); i++)
				ihexEXE.staticDataSection.push_back(0);
			char* startPoint = (char*)(ihexEXE.staticDataSection.data() + ihexEXE.staticDataSection.size()-sizeof(char));
			*startPoint = temp;

			variableMap.insert({name, {varType, offset}});
		}
	}

	template<typename T>
	void parseArray(const std::string& name, const std::string& righthandSide, bool varType, IHexExecutable& ihexEXE, std::unordered_map<std::string, std::pair<bool, uint64_t>>& variableMap)
	{
		//looking for {...,...,...} where ... is the number to convert and ',' is the separator. '{' and '}' are the start and end of the array. Must be there. Line breaks are allowed.... sadly
		if(righthandSide.front() != '{' || righthandSide.back() != '}')
			throw std::runtime_error("Failed to Parse Array. Arrays must begin and end in curly brackets {}"); //error

		
		std::string tempElement = "";
		uint64_t originalOffset = ihexEXE.staticDataSection.size();

		for(size_t i=1; i<righthandSide.size(); i++)
		{
			char c = righthandSide[i];
			if((c == ',' || c == '}') && !tempElement.empty())
			{
				T temp = convertNumberFromString<T>(tempElement);
				uint64_t offset = ihexEXE.staticDataSection.size();
				for(int i=0; i<sizeof(T); i++)
					ihexEXE.staticDataSection.push_back(0);
				T* startPoint = (T*)(ihexEXE.staticDataSection.data() + ihexEXE.staticDataSection.size()-sizeof(T));
				*startPoint = temp;
			}
			else if(c > ' ')
			{
				tempElement += c;
			}
		}

		variableMap.insert({name, {true, originalOffset}});
	}

	template<>
	void parseArray<char>(const std::string& name, const std::string& righthandSide, bool varType, IHexExecutable& ihexEXE, std::unordered_map<std::string, std::pair<bool, uint64_t>>& variableMap)
	{
		
		std::string tempElement = "";
		uint64_t originalOffset = ihexEXE.staticDataSection.size();

		//looking for "a bunch of stuff"
		if(righthandSide.front() == '"' && righthandSide.back() == '"')
		{
			for(int i=1; i<righthandSide.size()-1; i++)
				ihexEXE.staticDataSection.push_back(righthandSide[i]);
			ihexEXE.staticDataSection.push_back(0);
			variableMap.insert({name, {true, originalOffset}});
			return;
		}

		//OR
		//looking for {...,...,...} where ... is the number to convert and ',' is the separator. '{' and '}' are the start and end of the array. Must be there. Line breaks are allowed.... sadly
		if(righthandSide.front() != '{' || righthandSide.back() != '}')
			throw std::runtime_error("Failed to Parse Array. Both opening and closing curly brackets not found and no quotations found."); //error

		for(size_t i=1; i<righthandSide.size(); i++)
		{
			char c = righthandSide[i];
			if((c == ',' || c == '}') && !tempElement.empty())
			{
				char temp = convertNumberFromString<char>(tempElement);
				uint64_t offset = ihexEXE.staticDataSection.size();
				for(int i=0; i<sizeof(char); i++)
					ihexEXE.staticDataSection.push_back(0);
				char* startPoint = (char*)(ihexEXE.staticDataSection.data() + ihexEXE.staticDataSection.size()-sizeof(char));
				*startPoint = temp;
			}
			else if(c > ' ')
			{
				tempElement += c;
			}
		}

		variableMap.insert({name, {true, originalOffset}});
	}

	IHexExecutable IHexAssembler::assembleInline(const std::string& code)
	{
		const char SECTION_INVALID = 0;
		const char SECTION_DATA = 1;
		const char SECTION_TEXT = 2;

		IHexExecutable output;
		std::unordered_map<std::string, size_t> labelsToLocation;
		std::unordered_map<std::string, std::pair<bool, uint64_t>> variableToLocation; //it may be a constant too
		std::unordered_map<size_t, std::string> replacementDelayList;
		
		
		//find the .data: section if it exists.
		bool inParenthesis = false;
		bool inComment = false;
		char sectionType = false;
		size_t counter = 0;
		std::string statement = "";
		for(char c : code)
		{
			bool isEnd = counter == code.size()-1;
			if(c == '#')
				inComment = true;
			
			if(inParenthesis)
			{
				statement += c;
			}
			else if(inComment)
			{
				if((c == '\n' || isEnd) && !statement.empty())
				{
					if(statement == ".data:")
						sectionType = SECTION_DATA;
					if(statement == ".text:")
						sectionType = SECTION_TEXT;
					else if(sectionType == SECTION_DATA)
					{
						convertToData(statement, output, variableToLocation, output.internalFunctionMappings);
					}
					else if(sectionType == SECTION_TEXT)
					{
						//it may be a label too. Don't convert just yet
						if(statement.back() == ':')
						{
							//its a label. record current instruction count as its value. 
							labelsToLocation.insert({statement.substr(0, statement.size()-1), output.instructions.size()-1});
						}
						else
						{
							//convert instruction
							output.instructions.push_back(convertToInstruction(statement, output.instructions.size(), replacementDelayList));
						}
					}
					statement = "";
				}
				if(c == '\n')
					inComment = false;
			}
			else
			{
				if(c > ' ')
					statement += c;
				else if(!statement.empty() && c == ' ')
					statement += c;
				if((c == '\n' || isEnd) && !statement.empty())
				{
					if(statement == ".data:")
						sectionType = SECTION_DATA;
					else if(statement == ".text:")
						sectionType = SECTION_TEXT;
					else if(sectionType == SECTION_DATA)
					{
						convertToData(statement, output, variableToLocation, output.internalFunctionMappings);
					}
					else if(sectionType == SECTION_TEXT)
					{
						//it may be a label too. Don't convert just yet
						if(statement.back() == ':')
						{
							//its a label. record current instruction count as its value. 
							labelsToLocation.insert({statement.substr(0, statement.size()-1), output.instructions.size()-1});
						}
						else
						{
							//convert instruction
							output.instructions.push_back(convertToInstruction(statement, output.instructions.size(), replacementDelayList));
						}
					}
					statement = "";
				}
			}
			if(c == '\"' && !inComment)
			{
				inParenthesis = !inParenthesis;
			}
			counter++;
		}

		//replace all labels with the correct value
		for(auto& instrAndLabel : replacementDelayList)
		{
			auto it = labelsToLocation.find(instrAndLabel.second);
			auto it2 = variableToLocation.find(instrAndLabel.second);
			if(it != labelsToLocation.end())
				output.instructions[instrAndLabel.first].immediate = it->second;
			else if(it2 != variableToLocation.end())
			{
				output.instructions[instrAndLabel.first].immediate = it2->second.second;

				if(it2->second.first == IHexAssembler::TYPE_VARIABLE)
				{
					//also need to replace the immediate operand with a special one
					if(output.instructions[instrAndLabel.first].operand1 == IHexInterpreter::IMMEDIATE_REGISTER)
						output.instructions[instrAndLabel.first].operand1 = IHexInterpreter::STACK_DELAYED_REGISTER;
					else if(output.instructions[instrAndLabel.first].operand2 == IHexInterpreter::IMMEDIATE_REGISTER)
						output.instructions[instrAndLabel.first].operand2 = IHexInterpreter::STACK_DELAYED_REGISTER;
					else if(output.instructions[instrAndLabel.first].operand3 == IHexInterpreter::IMMEDIATE_REGISTER)
						output.instructions[instrAndLabel.first].operand3 = IHexInterpreter::STACK_DELAYED_REGISTER;
				}
				//otherwise its a constant and just needs to replace that value completely
			}
			else
				throw std::runtime_error("FAILED TO FIND AND MAP THE LABEL / VARIABLE: " + instrAndLabel.second);
		}

		for(auto& internalFuncMap : output.internalFunctionMappings)
		{
			auto it = labelsToLocation.find(internalFuncMap.first);
			if(it != labelsToLocation.end())
				internalFuncMap.second = it->second;
			else
				throw std::runtime_error("FAILED TO FIND AND MAP THE LABEL TO THE EXTERNAL FUNCTION: " + internalFuncMap.first);
		}

		return output;
	}

	IHexExecutable IHexAssembler::assembleFile(const std::string& filename)
	{
		const char SECTION_INVALID = 0;
		const char SECTION_DATA = 1;
		const char SECTION_TEXT = 2;

		IHexExecutable output;
		std::unordered_map<std::string, size_t> labelsToLocation;
		std::unordered_map<std::string, std::pair<bool, uint64_t>> variableToLocation; //it may be a constant too
		std::unordered_map<size_t, std::string> replacementDelayList;
		
		std::fstream f = std::fstream(filename, std::fstream::in | std::fstream::binary);
		if(!f.is_open())
			throw std::runtime_error("FAILED TO OPEN THE FILE: " + filename);
		
		//find the .data: section if it exists.
		bool inParenthesis = false;
		bool inComment = false;
		char sectionType = SECTION_INVALID;
		size_t counter = 0;
		std::string statement = "";
		bool isEnd = false;
		while(!isEnd)
		{
			char c = f.get();
			if(f.eof())
			{
				c = 0;
				isEnd = true;
			}
			
			if(c == '#')
				inComment = true;
			
			if(inParenthesis)
			{
				statement += c;
			}
			else if(inComment)
			{
				if((c == '\n' || isEnd) && !statement.empty())
				{
					if(statement == ".data:")
						sectionType = SECTION_DATA;
					else if(statement == ".text:")
						sectionType = SECTION_TEXT;
					else if(sectionType == SECTION_DATA)
					{
						convertToData(statement, output, variableToLocation, output.internalFunctionMappings);
					}
					else if(sectionType == SECTION_TEXT)
					{
						//it may be a label too. Don't convert just yet
						if(statement.back() == ':')
						{
							//its a label. record current instruction count as its value. 
							labelsToLocation.insert({statement.substr(0, statement.size()-1), output.instructions.size()-1});
						}
						else
						{
							//convert instruction
							output.instructions.push_back(convertToInstruction(statement, output.instructions.size(), replacementDelayList));
						}
					}
					statement = "";
				}
				if(c == '\n')
					inComment = false;
			}
			else
			{
				if(c > ' ')
					statement += c;
				else if(!statement.empty() && c == ' ')
					statement += c;
				if((c == '\n' || isEnd) && !statement.empty())
				{
					if(statement == ".data:")
						sectionType = SECTION_DATA;
					else if(statement == ".text:")
						sectionType = SECTION_TEXT;
					else if(sectionType == SECTION_DATA)
					{
						convertToData(statement, output, variableToLocation, output.internalFunctionMappings);
					}
					else if(sectionType == SECTION_TEXT)
					{
						//it may be a label too. Don't convert just yet
						if(statement.back() == ':')
						{
							//its a label. record current instruction count as its value. 
							labelsToLocation.insert({statement.substr(0, statement.size()-1), output.instructions.size()-1});
						}
						else
						{
							//convert instruction
							output.instructions.push_back(convertToInstruction(statement, output.instructions.size(), replacementDelayList));
						}
					}
					statement = "";
				}
			}
			if(c == '\"' && !inComment)
			{
				inParenthesis = !inParenthesis;
			}
			counter++;
		}

		//replace all labels with the correct value
		for(auto& instrAndLabel : replacementDelayList)
		{
			auto it = labelsToLocation.find(instrAndLabel.second);
			auto it2 = variableToLocation.find(instrAndLabel.second);
			if(it != labelsToLocation.end())
				output.instructions[instrAndLabel.first].immediate = it->second;
			else if(it2 != variableToLocation.end())
			{
				output.instructions[instrAndLabel.first].immediate = it2->second.second;

				if(it2->second.first == IHexAssembler::TYPE_VARIABLE)
				{
					//also need to replace the immediate operand with a special one
					if(output.instructions[instrAndLabel.first].operand1 == IHexInterpreter::IMMEDIATE_REGISTER)
						output.instructions[instrAndLabel.first].operand1 = IHexInterpreter::STACK_DELAYED_REGISTER;
					else if(output.instructions[instrAndLabel.first].operand2 == IHexInterpreter::IMMEDIATE_REGISTER)
						output.instructions[instrAndLabel.first].operand2 = IHexInterpreter::STACK_DELAYED_REGISTER;
					else if(output.instructions[instrAndLabel.first].operand3 == IHexInterpreter::IMMEDIATE_REGISTER)
						output.instructions[instrAndLabel.first].operand3 = IHexInterpreter::STACK_DELAYED_REGISTER;
				}
				//otherwise its a constant and just needs to replace that value completely
			}
			else
				throw std::runtime_error("FAILED TO FIND AND MAP THE LABEL / VARIABLE: " + instrAndLabel.second);
		}

		for(auto& internalFuncMap : output.internalFunctionMappings)
		{
			auto it = labelsToLocation.find(internalFuncMap.first);
			if(it != labelsToLocation.end())
				internalFuncMap.second = it->second;
			else
				throw std::runtime_error("FAILED TO FIND AND MAP THE LABEL TO THE EXTERNAL FUNCTION: " + internalFuncMap.first);
		}

		return output;
	}

	void IHexAssembler::writeOutToFile(const std::string& outputFile, const IHexExecutable& ihexEXE)
	{
		std::fstream f = std::fstream(outputFile, std::fstream::out | std::fstream::binary);
		if(!f.is_open())
			throw std::runtime_error("FAILED TO OPEN THE FILE: " + outputFile);

		f.write("IHEX", 4);

		//calculate dataSectionSize
		uint64_t totalExternalMappingSectionSize = 0;
		uint64_t totalInternalMappingSectionSize = 0;

		std::vector<IHexExtFunctionMapping> copyForSorting = ihexEXE.externalFunctionMappings;
		for(auto& s : ihexEXE.externalFunctionMappings)
		{
			std::string temp = s.functionName + '=' + std::to_string(s.id)+'\n';
			totalExternalMappingSectionSize += temp.size();
		}
		for(auto& s : ihexEXE.internalFunctionMappings)
		{
			std::string temp = s.first + '=' + std::to_string(s.second)+'\n';
			totalInternalMappingSectionSize += temp.size();
		}

		uint64_t dataSectionSize = ihexEXE.staticDataSection.size();
		f.write((char*)&totalExternalMappingSectionSize, sizeof(uint64_t)); //offset into data section
		f.write((char*)&totalInternalMappingSectionSize, sizeof(uint64_t)); //offset into data section
		f.write((char*)&dataSectionSize, sizeof(uint64_t)); //offset into text section

		//sort first and then output them to the file.
		std::sort(copyForSorting.begin(), copyForSorting.end());
		for(auto& s : copyForSorting)
		{
			std::string temp = s.functionName + '=' + std::to_string(s.id)+'\n';
			f.write(temp.c_str(), temp.size());
		}

		for(auto& s : ihexEXE.internalFunctionMappings)
		{
			std::string temp = s.first + '=' + std::to_string(s.second)+'\n';
			f.write(temp.c_str(), temp.size());
		}

		f.write((char*)ihexEXE.staticDataSection.data(), ihexEXE.staticDataSection.size());

		//actually write out the datasections
		for(auto& s : ihexEXE.instructions)
		{
			// f.write((char*)&s, 12); //padding stuff makes it so you must use exact values
			f.write((char*)&s.instrCall, sizeof(uint8_t));
			f.write((char*)&s.operand1, sizeof(uint8_t));
			f.write((char*)&s.operand2, sizeof(uint8_t));
			f.write((char*)&s.operand3, sizeof(uint8_t));
			f.write((char*)&s.immediate, sizeof(uint64_t));
		}
		
		f.close();
	}

	IHexExecutable IHexAssembler::readFromFile(const std::string& inputFile)
	{
		IHexExecutable output;
		std::fstream f = std::fstream(inputFile, std::fstream::in | std::fstream::binary);
		if(!f.is_open())
			throw std::runtime_error("FAILED TO OPEN THE FILE: " + inputFile);

		std::string buffer;
		char ihexHeader[4];
		f.read(ihexHeader, 4);

		if(ihexHeader[0] == 'I' && ihexHeader[1] == 'H' && ihexHeader[2] == 'E' && ihexHeader[3] == 'X')
		{
			uint64_t sizeOfExternalMappingSection = 0;
			uint64_t sizeOfInternalMappingSection = 0;
			uint64_t sizeOfDataSection = 0;
			f.read((char*)&sizeOfExternalMappingSection, sizeof(uint64_t));
			f.read((char*)&sizeOfInternalMappingSection, sizeof(uint64_t));
			f.read((char*)&sizeOfDataSection, sizeof(uint64_t));
			
			std::string temp = "";
			std::string temp2 = "";
			bool funcName = true;
			for(size_t i=0; i<sizeOfExternalMappingSection; i++)
			{
				char c = f.get();
				if(c == '\n')
				{
					output.externalFunctionMappings.push_back({temp, std::stoull(temp2)});
					temp = "";
					temp2 = "";
					funcName = true;
				}
				else
				{
					if(c == '=')
						funcName = false;
					else
					{
						if(funcName)
							temp += c;
						else
							temp2 += c;
					}
				}
			}

			temp = "";
			temp2 = "";
			funcName = true;
			for(size_t i=0; i<sizeOfInternalMappingSection; i++)
			{
				char c = f.get();
				if(c == '\n')
				{
					output.internalFunctionMappings.insert({temp, std::stoull(temp2)});
					temp = "";
					temp2 = "";
					funcName = true;
				}
				else
				{
					if(c == '=')
						funcName = false;
					else
					{
						if(funcName)
							temp += c;
						else
							temp2 += c;
					}
				}
			}

			//Read static data section in
			output.staticDataSection.resize(sizeOfDataSection);
			f.read((char*)output.staticDataSection.data(), sizeOfDataSection);
			
			while(true)
			{
				IHexInstruction instr;
				f.read((char*)&instr.instrCall, sizeof(uint8_t));
				f.read((char*)&instr.operand1, sizeof(uint8_t));
				f.read((char*)&instr.operand2, sizeof(uint8_t));
				f.read((char*)&instr.operand3, sizeof(uint8_t));
				f.read((char*)&instr.immediate, sizeof(uint64_t));
				if(f.eof())
					break;

				output.instructions.push_back(instr);
			}
		}
		f.close();
		return output;
	}


	void IHexAssembler::convertToData(const std::string line, IHexExecutable& ihexEXE, std::unordered_map<std::string, std::pair<bool, uint64_t>>& variableMap, std::unordered_map<std::string, size_t>& internalFunctionMappings)
	{
		//each thing must begin in one of the following:
		//	extern = external function
		//	const = whatever comes next must be a literal value (CAN NOT BE AN ARRAY)
		//	{datatype} = must be one of the valid datatype specified at the start
		//	string = a multiline char[]
		//	{datatype}[{optional size}] = an array of the given datatype. The size is optional as it may be induced

		//All external function mappings go to a separate list
		if(line.empty())
			return;

		size_t separator = line.find('=');
		std::string lefthandSide = line.substr(0, separator);
		std::string righthandSide = line.substr(separator+1); //may not exist

		bool varType = IHexAssembler::TYPE_VARIABLE;
		
		std::vector<std::string> split = splitBySpace(lefthandSide);
		if(split.empty())
			throw std::runtime_error("ERROR CONVERTING TO DATA");

		if(toLowercase(split[0]) == "import")
		{
			varType = IHexAssembler::TYPE_CONST;
			ihexEXE.externalFunctionMappings.push_back({split[1], ihexEXE.externalFunctionMappings.size()});
			variableMap.insert({split[1], {varType, ihexEXE.externalFunctionMappings.size()-1}});
			return;
		}

		if(toLowercase(split[0]) == "export")
		{
			internalFunctionMappings.insert({split[1], 0});
			return;
		}

		int index = 0;
		if(toLowercase(split[index]) == "const")
		{
			varType = IHexAssembler::TYPE_CONST;
			index++;
		}

		if(toLowercase(split[index]) == "long")
			parseVariable<int64_t>(split[index+1], righthandSide, varType, ihexEXE, variableMap);
		else if(toLowercase(split[index]) == "ulong")
			parseVariable<uint64_t>(split[index+1], righthandSide, varType, ihexEXE, variableMap);
		else if(toLowercase(split[index]) == "int")
			parseVariable<int32_t>(split[index+1], righthandSide, varType, ihexEXE, variableMap);
		else if(toLowercase(split[index]) == "uint")
			parseVariable<uint32_t>(split[index+1], righthandSide, varType, ihexEXE, variableMap);
		else if(toLowercase(split[index]) == "short")
			parseVariable<int16_t>(split[index+1], righthandSide, varType, ihexEXE, variableMap);
		else if(toLowercase(split[index]) == "ushort")
			parseVariable<uint16_t>(split[index+1], righthandSide, varType, ihexEXE, variableMap);
		else if(toLowercase(split[index]) == "char")
			parseVariable<char>(split[index+1], righthandSide, varType, ihexEXE, variableMap); //note that character literals are handled here
		else if(toLowercase(split[index]) == "uchar")
			parseVariable<uint8_t>(split[index+1], righthandSide, varType, ihexEXE, variableMap);
		else if(toLowercase(split[index]) == "float")
			parseVariable<float>(split[index+1], righthandSide, varType, ihexEXE, variableMap); //note that character literals are handled here
		else if(toLowercase(split[index]) == "double")
			parseVariable<double>(split[index+1], righthandSide, varType, ihexEXE, variableMap);

		//arrays are handled differently
		else if(toLowercase(split[index]) == "long[]")
			parseArray<int64_t>(split[index+1], righthandSide, varType, ihexEXE, variableMap);
		else if(toLowercase(split[index]) == "ulong[]")
			parseArray<uint64_t>(split[index+1], righthandSide, varType, ihexEXE, variableMap);
		else if(toLowercase(split[index]) == "int[]")
			parseArray<int32_t>(split[index+1], righthandSide, varType, ihexEXE, variableMap);
		else if(toLowercase(split[index]) == "uint[]")
			parseArray<uint32_t>(split[index+1], righthandSide, varType, ihexEXE, variableMap);
		else if(toLowercase(split[index]) == "short[]")
			parseArray<int16_t>(split[index+1], righthandSide, varType, ihexEXE, variableMap);
		else if(toLowercase(split[index]) == "ushort[]")
			parseArray<uint16_t>(split[index+1], righthandSide, varType, ihexEXE, variableMap);
		else if(toLowercase(split[index]) == "char[]")
			parseArray<char>(split[index+1], righthandSide, varType, ihexEXE, variableMap); //note that strings are handled here
		else if(toLowercase(split[index]) == "uchar[]")
			parseArray<uint8_t>(split[index+1], righthandSide, varType, ihexEXE, variableMap);
		else if(toLowercase(split[index]) == "float[]")
			parseArray<float>(split[index+1], righthandSide, varType, ihexEXE, variableMap); //note that character literals are handled here
		else if(toLowercase(split[index]) == "double[]")
			parseArray<double>(split[index+1], righthandSide, varType, ihexEXE, variableMap);

	}

	IHexInstruction IHexAssembler::convertToInstruction(const std::string line, size_t currentInstructionCount, std::unordered_map<size_t, std::string>& delayMappingList)
	{
		IHexInstruction output = {0, 0, 0, 0, 0};
		//each function name should be converted to lower case and searched for
		std::vector<std::string> splitArgs = splitBySpace(line);

		if(splitArgs.empty())
			throw std::runtime_error("FAILED TO CONVERT LINE TO A INSTRUCTION");

		//find instruction
		auto it = nameToInstructionMap.find(toLowercase(splitArgs[0]));
		if(it == nameToInstructionMap.end())
			throw std::runtime_error("FAILED TO CONVERT LINE TO A INSTRUCTION. INVALID INSTRUCTION " + splitArgs[0]);

		output.instrCall = it->second;

		//for operands, pretty easy. If it starts with R, its a register. If it starts with b, its a binary immediate. If it starts with x, its a hexidecimal immediate
		bool setImm = false;
		for(int i=1; i<splitArgs.size(); i++)
		{
			int regNumber = 0;
			if(splitArgs[i].front() == '%')
			{
				if(splitArgs[i][1] == 'r' || splitArgs[i][1] == 'R')
				{
					if(splitArgs[i][2] == 's' || splitArgs[i][2] == 'S')
						regNumber = IHexInterpreter::STACK_POINTER;
					else
						regNumber = std::stoi(splitArgs[i].substr(2));
				}
				else
					throw std::runtime_error("FAILED TO CONVERT LINE TO A INSTRUCTION. UNKNOWN ARGUMENT: " + splitArgs[i]);
			}
			else
			{
				if(setImm == true)
					throw std::runtime_error("FAILED TO CONVERT LINE TO A INSTRUCTION. SETTING IMMEDIATE VALUE TWICE");
				setImm = true;
				regNumber = IHexInterpreter::IMMEDIATE_REGISTER;
				if(splitArgs[i].front() >= '0' && splitArgs[i].front() <= '9' || splitArgs[i].front() == '.' || splitArgs[i].front() == '-')
				{
					output.immediate = parseNumber(splitArgs[i]);
				}
				else
				{
					//label of some sort. Maybe even a variable in the .data section. We will cross that bridge when we get there though
					delayMappingList.insert({currentInstructionCount, splitArgs[i]});
				}
			}
			
			if(regNumber >= IHexInterpreter::TOTAL_REGISTERS)
				throw std::runtime_error("FAILED TO CONVERT LINE TO A INSTRUCTION. INVALID REGISTER " + splitArgs[i]);

			if(i == 1)
				output.operand1 = regNumber;
			else if(i == 2)
				output.operand2 = regNumber;
			else
				output.operand3 = regNumber;
		}
		return output;
	}

}