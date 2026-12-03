#pragma once
#include <EditorUtils/editorConstants.h>
#include <string_view>
#include <filesystem>
#include <optional>
#include <string>
#include <memory>
#include <array>


class CyprojectFile
{
public:
    enum LoadError
    {
        NoError,
        FileNotOpened,
        InvalidFile,
        NoEngineVersion,
        OlderVersion,
        NewerVersion
    };

	std::string buildName{ "CyEngineProject" };

	bool saveToDisk(const std::filesystem::path& diskFilePath);

	bool loadFromDisk(const std::filesystem::path& diskFilePath, LoadError& error);
    bool parseData(bool& warnings);

private:
    struct Impl;
    std::unique_ptr<Impl> impl{ nullptr };


    /**
    * Check if the given project version is newer, older or identical to the current engine version.
    * @param version    The project version to check.
    * @param error      Will be set to 'OlderVersion', 'NewerVersion' or 'NoError' accordingly.
    * @return           False if the given project version is invalid, True otherwise.
    * @throws           `std::exception` if the engine version is invalid (should never happen).
    */
    bool checkEngineVersion(const std::string& version, LoadError& error);

    std::optional<std::array<int, 3>> parseVersion(std::string_view str);


public:
    CyprojectFile();
    ~CyprojectFile();
    CyprojectFile(const CyprojectFile& other);
    CyprojectFile& operator=(const CyprojectFile& other);
    CyprojectFile(CyprojectFile&& other) noexcept;
    CyprojectFile& operator=(CyprojectFile&& other) noexcept;
};

