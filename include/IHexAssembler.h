#pragma once
#include "IHexInstruction.h"
#include <vector>
#include <unordered_map>

namespace IHex
{
	struct IHexExtFunctionMapping
	{
		std::string functionName;
		size_t id;
		
		bool operator<(const IHexExtFunctionMapping& other) const { return id < other.id; }
		bool operator<=(const IHexExtFunctionMapping& other) const { return id <= other.id; }
		bool operator>(const IHexExtFunctionMapping& other) const { return id > other.id; }
		bool operator>=(const IHexExtFunctionMapping& other) const { return id >= other.id; }
		bool operator==(const IHexExtFunctionMapping& other) const { return id == other.id; }
		bool operator!=(const IHexExtFunctionMapping& other) const { return id != other.id; }
	};

	struct IHexExecutable
	{
		std::vector<IHexExtFunctionMapping> externalFunctionMappings;
		std::unordered_map<std::string, size_t> internalFunctionMappings;
		std::vector<unsigned char> staticDataSection;
		std::vector<IHexInstruction> instructions;
	};

	class IHexAssembler
	{
	public:
		static const bool TYPE_CONST = false;
		static const bool TYPE_VARIABLE = true;
		/**
		* @brief Attempts to assemble the code provided.
		*		The outputs are separated into a data section and instruction section.
		*		These should be fed into the interpreter.
		* 
		*		For information about the format, refer to documentation
		* @param instructions 
		* @return std::pair<std::vector<std::string>, std::vector<IHexInstruction>> 
		*/
		static IHexExecutable assembleInline(const std::string& code);

		/**
		* @brief Attempts to assemble code from the file provided.
		*		The outputs are separated into a data section and instruction section.
		*		These should be fed into the interpreter.
		* 
		*		For information about the format, refer to documentation
		* @param filename 
		* @return std::pair<std::vector<std::string>, std::vector<IHexInstruction>> 
		*/
		static IHexExecutable assembleFile(const std::string& filename);

		/**
		* @brief Writes out the assembled code to a file that can be directly loaded later on by the interpreter directly.
		* 
		* @param outputFile 
		* @param dataSection 
		* @param instructionSection 
		*/
		static void writeOutToFile(const std::string& outputFile, const IHexExecutable& ihexEXE);

		static IHexExecutable readFromFile(const std::string& inputFile);
	private:
		static IHexInstruction convertToInstruction(const std::string line, size_t currentInstructionCount, std::unordered_map<size_t, std::string>& delayMappingList);
		static void convertToData(const std::string line, IHexExecutable& ihexEXE, std::unordered_map<std::string, std::pair<bool, size_t>>& variableMap, std::unordered_map<std::string, size_t>& internalFunctionMappings);

	};
}