#pragma once
#include <EditorUtils/editorConstants.h>
#include <filesystem>
#include <string>


class CyprojectFile
{
public:
    enum LoadError
    {
        NoError,
        FileNotOpened,
        InvalidFile,
        IncompleteData
    };

	std::string engineVersion{ EditorConstants::EngineVersion };
	std::string buildName{ "CyEngineProject" };

	bool saveToDisk(const std::filesystem::path& diskFilePath);
	bool loadFromDisk(const std::filesystem::path& diskFilePath, LoadError& error);
};

