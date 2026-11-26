#include "cyprojectFile.h"
#include <ServiceLocator/locator.h>
#include <nlohmann/json.hpp>
#include <fstream>

using nlohmann::json;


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