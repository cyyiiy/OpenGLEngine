#pragma once
#include <EditorUtils/editorConstants.h>
#include <filesystem>
#include <string>


class CyprojectFile
{
public:
	std::string engineVersion{ EditorConstants::EngineVersion };
	std::string buildName{ "CyEngineProject" };

	bool saveToDisk(const std::filesystem::path& diskFilePath);
};

