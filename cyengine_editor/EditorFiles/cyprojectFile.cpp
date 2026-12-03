#include "cyprojectFile.h"
#include <ServiceLocator/locator.h>
#include <nlohmann/json.hpp>
#include <charconv>
#include <fstream>

using nlohmann::json;

struct CyprojectFile::Impl
{
	json data;

	explicit Impl(json _data) : data(std::move(_data)) {}
};


// ----- JSON getters declarations -----
bool getStringInJson(const json& jsonData, const std::string& jsonKey, std::string& stringOutput, std::string& errorMessage);
void getStringInJsonNoError(const json& jsonData, const std::string& jsonKey, std::string& stringOutput, const std::string& fallback, bool& warning);


// ----- Class functions -----
bool CyprojectFile::saveToDisk(const std::filesystem::path& diskFilePath)
{
	// We write to a temp file then rename it, so we avoid having a corrupt file in case of a crash
	std::filesystem::path temp_path = diskFilePath;
	temp_path += ".tmp";

	{
		// Note: `std::ios::trunc` allows to force the file to be reset if it already exists
		std::ofstream out(temp_path, std::ios::trunc);
		if (!out)
		{
			Locator::getLog().LogMessage_Category("Cyproject saving: Could not write the temporary file \"" + temp_path.string() + "\"!", LogCategory::Error);
			return false;
		}

		// Create the json object
		json json_obj;
		json_obj["build_name"] = buildName;

		json_obj["engine_version"] = EditorConstants::EngineVersion;

		// Write the json in the temporary file
		out << json_obj.dump(4) << '\n';
		out.flush();

		if (!out)
		{
			Locator::getLog().LogMessage_Category("Cyproject saving: Error while writing in temporary file \"" + temp_path.string() + "\"!", LogCategory::Error);
			return false;
		}
	}

	// Rename the temporary file to replace the real cyproject file on disk
	std::error_code ec;
	std::filesystem::rename(temp_path, diskFilePath, ec);
	if (ec)
	{
		Locator::getLog().LogMessage_Category("Cyproject saving: Error while replacing the file \"" + diskFilePath.string() + "\" with the temporary file!", LogCategory::Error);
		return false;
	}

	return true;
}

bool CyprojectFile::loadFromDisk(const std::filesystem::path& diskFilePath, LoadError& error)
{
	const std::string file_path_str = std::filesystem::canonical(diskFilePath).string(); // For the error logs
	error = NoError;

	// 1. Open the cyproject file
	std::ifstream cyproject_file(diskFilePath);
	if (!cyproject_file.is_open())
	{
		Locator::getLog().LogMessage_Category("Cyproject loading: Could not open the file \"" + file_path_str + "\"!", LogCategory::Error);
		error = FileNotOpened;
		return false;
	}

	// 2. Parse the json content of the file
	json json_data = json::parse(cyproject_file, nullptr, false);
	if (json_data.is_discarded())
	{
		Locator::getLog().LogMessage_Category("Cyproject loading: Could not parse the data of the file \"" + file_path_str + "\"!", LogCategory::Error);
		error = InvalidFile;
		return false;
	}

	// 3. Check if the parsed json content is a json object
	if (!json_data.is_object())
	{
		Locator::getLog().LogMessage_Category("Cyproject loading: Could not parse the data of the file \"" + file_path_str + "\"!", LogCategory::Error);
		error = InvalidFile;
		return false;
	}

	// 4. Retrieve the engine version of the project
	std::string error_msg;
	std::string engine_version;
	if (!getStringInJson(json_data, "engine_version", engine_version, error_msg))
	{
		Locator::getLog().LogMessage_Category("Cyproject loading: " + error_msg + " in the file \"" + file_path_str + "\"!", LogCategory::Error);
		error = NoEngineVersion;
		return false;
	}

	// 5. Compare the engine version to the one in use
	if (!checkEngineVersion(engine_version, error))
	{
		Locator::getLog().LogMessage_Category("Cyproject loading: Wrongly formatted engine version \"" + engine_version + "\" in the file \"" + file_path_str + "\"!", LogCategory::Error);
		error = NoEngineVersion;
		return false;
	}

	impl = std::make_unique<Impl>(json_data);
	return true;
}

bool CyprojectFile::parseData(bool& warnings)
{
	if (!impl)
	{
		Locator::getLog().LogMessage_Category("Cyproject parse data: Can't parse data on a cyproject file that hasn't been loaded.", LogCategory::Warning);
		return false;
	}

	std::string error_msg;

	// Get all data in "no-error mode" (fallbacks to default value if not found in json)
	getStringInJsonNoError(impl->data, "build_name", buildName, "CyEngineProject", warnings);

	return true;
}


// ----- JSON getters definitions -----
bool getStringInJson(const json& jsonData, const std::string& jsonKey, std::string& stringOutput, std::string& errorMessage)
{
	const auto json_iterator = jsonData.find(jsonKey);
	
	if (json_iterator == jsonData.end())
	{
		errorMessage = "Could not find the key \"" + jsonKey + "\"";
		return false;
	}

	if (!json_iterator->is_string())
	{
		errorMessage = "The key \"" + jsonKey + "\" is not associated with a 'string' value";
		return false;
	}

	stringOutput = json_iterator->get<std::string>();
	return true;
}

void getStringInJsonNoError(const json& jsonData, const std::string& jsonKey, std::string& stringOutput, const std::string& fallback, bool& warning)
{
	std::string error_msg;
	if (getStringInJson(jsonData, jsonKey, stringOutput, error_msg)) return;

	Locator::getLog().LogMessage_Category(error_msg, LogCategory::Warning);
	warning = true;
	stringOutput = fallback;
}


// ----- Helpers -----
bool CyprojectFile::checkEngineVersion(const std::string& version, LoadError& error)
{
	const auto engine_version = parseVersion(EditorConstants::EngineVersion);
	if (!engine_version.has_value())
	{
		// Explicitely crash the editor if this ever occurs
		Locator::getLog().LogMessage_Category("The constexpr engine version in `EditorStatics` is not correctly formatted!", LogCategory::Crash);
		throw std::exception("The constexpr engine version in `EditorStatics` is not correctly formatted!");
	}

	const auto project_version = parseVersion(version);
	if (!project_version.has_value())
	{
		return false;
	}

	if (*project_version > *engine_version) error = NewerVersion;
	else if (*project_version < *engine_version) error = OlderVersion;
	else error = NoError;

	return true;
}

std::optional<std::array<int, 3>> CyprojectFile::parseVersion(std::string_view str)
{
	std::array<int, 3> result{};
	const char* ptr = str.data();
	const char* const end = ptr + str.size();

	for (std::size_t i = 0; i < result.size(); ++i)
	{
		// Check for '.' before the 2nd and the 3rd number
		if (i > 0)
		{
			if (ptr == end || *ptr != '.') return std::nullopt;
			++ptr;
		}

		// Explicitely discard '-' (`from_chars` accept it by default)
		if (ptr == end || *ptr == '-') return std::nullopt;

		const auto [next, error] = std::from_chars(ptr, end, result[i]);
		if (error != std::errc{}) return std::nullopt; // Error if not an int

		ptr = next;
	}

	// Check that there is nothing after the 3rd number
	if (ptr != end) return std::nullopt;

	return result;
}


// ----- Constructors -----
CyprojectFile::CyprojectFile() = default;
CyprojectFile::~CyprojectFile() = default;

CyprojectFile::CyprojectFile(const CyprojectFile& other) :
	buildName(other.buildName) // TODO: copy all the settings (also do it for the 3 other constructors)
{
	if (other.impl) impl = std::make_unique<Impl>(*other.impl);
}

CyprojectFile& CyprojectFile::operator=(const CyprojectFile& other)
{
	if (this == &other) return *this;

	if (other.impl) impl = std::make_unique<Impl>(*other.impl);
	else impl.reset();

	buildName = other.buildName;

	return *this;
}

CyprojectFile::CyprojectFile(CyprojectFile&& other) noexcept :
	impl(std::move(other.impl)), buildName(std::move(other.buildName)) {}

CyprojectFile& CyprojectFile::operator=(CyprojectFile&& other) noexcept
{
	if (this == &other) return *this;
	impl = std::move(other.impl);
	buildName = std::move(other.buildName);
	return *this;
}