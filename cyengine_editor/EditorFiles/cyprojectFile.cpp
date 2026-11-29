#include "cyprojectFile.h"
#include <ServiceLocator/locator.h>
#include <nlohmann/json.hpp>
#include <fstream>

using nlohmann::json;


// ----- JSON getters declarations -----
bool getStringInJson(const json& jsonData, const std::string& jsonKey, std::string& stringOutput, std::string& errorMessage);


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
		json_obj["engine_version"] = engineVersion;
		json_obj["build_name"] = buildName;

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

	// 4. Retrieve the data in the json
	std::string error_msg;
	
	if (!getStringInJson(json_data, "engine_version", engineVersion, error_msg))
	{
		Locator::getLog().LogMessage_Category("Cyproject loading: " + error_msg + " in the file \"" + file_path_str + "\"!", LogCategory::Error);
		error = IncompleteData;
		return false;
	}

	if (!getStringInJson(json_data, "build_name", buildName, error_msg))
	{
		Locator::getLog().LogMessage_Category("Cyproject loading: " + error_msg + " in the file \"" + file_path_str + "\"!", LogCategory::Error);
		error = IncompleteData;
		return false;
	}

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