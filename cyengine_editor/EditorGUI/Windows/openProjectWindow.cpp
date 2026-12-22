#include "editorWindows.h"
#include <EditorUtils/editorStatics.h>
#include <EditorUtils/editorConstants.h>
#include <EditorFiles/cyprojectFile.h>
#include <ServiceLocator/locator.h>
#include <imgui/imgui.h>
#include <string>

using EditorTypes::OpenProjectData;


bool LoadCyproject(OpenProjectData& project_data);
bool OpenCyproject(OpenProjectData& project_data);

void EditorWindows::ShowOpenProjectWindow()
{
	OpenProjectData& open_project_data = EditorStatics::openProjectData;

	// Manage the special states
	if (open_project_data.state == OpenProjectData::Null) return;
	if (open_project_data.state == OpenProjectData::WaitingForLoad)
	{
		// Note: Could be done asynchronously so the 'Loading' state is relevant?
		const bool load_success = LoadCyproject(open_project_data);
		if (load_success)
		{
			if (open_project_data.version == OpenProjectData::CorrectVersion) open_project_data.state = OpenProjectData::WaitingForOpen;
			else open_project_data.state = OpenProjectData::OpenChoice;
		}
		else
		{
			open_project_data.cyprojectFile.reset();
			open_project_data.state = OpenProjectData::Fail;
		}
	}
	if (open_project_data.state == OpenProjectData::WaitingForOpen)
	{
		const bool open_success = OpenCyproject(open_project_data);
		if (open_success)
		{
			open_project_data.state = OpenProjectData::Success;
		}
		else
		{
			open_project_data.cyprojectFile.reset();
			open_project_data.state = OpenProjectData::Fail;
		}
	}

	// Set the window flags
	const ImGuiWindowFlags window_flags =
		ImGuiWindowFlags_NoCollapse |
		ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoDocking |
		ImGuiWindowFlags_NoSavedSettings;

	// Force the window size
	ImGui::SetNextWindowSize(ImVec2(400, 200));

	// Force the window position (only when created)
	ImVec2 center = ImGui::GetMainViewport()->GetCenter();
	ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

	// Force the window focus
	ImGui::SetNextWindowFocus();

	// Create the window
	ImGui::Begin(EditorWindows::OPEN_PROJECT_WINDOW, nullptr, window_flags);

	// Show different content depending of the state
	switch (open_project_data.state)
	{
	case OpenProjectData::Loading:
	{
		const std::string text = "Opening Project \"" + open_project_data.projectPath + "\"...";
		ImGui::Text(text.c_str());
		ImGui::Spacing();

		ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(0.75f, 0.75f, 0.75f, 1.0f));
		ImGui::ProgressBar(-0.5f * (float)ImGui::GetTime(), ImVec2(-FLT_MIN, 10.0f));
		ImGui::PopStyleColor(1);
		break;
	}

	case OpenProjectData::Fail:
	{
		const std::string text = "Failed to open project \"" + open_project_data.projectPath + "\".";
		ImGui::Text(text.c_str());
		ImGui::Spacing();

		if (ImGui::Button("Close", ImVec2(-FLT_MIN, 0.0f)))
		{
			open_project_data.windowOpened = false;
			open_project_data.state = OpenProjectData::Null;
		}
		break;
	}

	case OpenProjectData::OpenChoice:
	{
		std::string text;
		std::string text_warning;
		switch (open_project_data.version)
		{
		case OpenProjectData::CorrectVersion:
			// This case should not happen, but it doesn't cost much to keep this code just in case.
			text = "The project version is compatible with the engine version.";
			text += "\nDo you want to open the project?";
			break;
		case OpenProjectData::OlderVersion:
			text = "The project version is older than the engine version.";
			text += "\nDo you want to upgrade and open the project?";
			text_warning = "You might lose compatibility with older engine versions.";
			break;
		case OpenProjectData::NewerVersion:
			text = "The project version is newer than the engine version.";
			text += "\nDo you want to downgrade and open the project?";
			text_warning = "You might lose data compared to .";
			break;
		}

		ImGui::Text(text.c_str());
		ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.0f, 1.0f), text_warning.c_str());

		if (ImGui::Button("Yes"))
		{
			open_project_data.state = OpenProjectData::WaitingForOpen;
		}

		ImGui::SameLine();
		if (ImGui::Button("No"))
		{
			open_project_data.windowOpened = false;
			open_project_data.cyprojectFile.reset();
			open_project_data.state = OpenProjectData::Null;
		}
		break;
	}

	case OpenProjectData::Success:
	{
		const std::string text = "Successfully opened project \"" + open_project_data.projectPath + "\".";
		ImGui::Text(text.c_str());
		ImGui::Spacing();

		if (ImGui::Button("Close", ImVec2(-FLT_MIN, 0.0f)))
		{
			open_project_data.windowOpened = false;
			open_project_data.cyprojectFile.reset();
			open_project_data.state = OpenProjectData::Null;
		}
		break;
	}
	}

	// TODO: Manipulate the window buttons size and position (so they are at the bottom and take all the width)

	ImGui::End();
}

bool LoadCyproject(OpenProjectData& project_data)
{
	project_data.cyprojectFile = std::make_unique<CyprojectFile>();
	CyprojectFile& cyproject = *project_data.cyprojectFile;
	CyprojectFile::LoadError error;
	const std::string& project_path = project_data.projectPath;

	const bool result = cyproject.loadFromDisk(project_data.projectPath, error);
	if (result == false) // The .cyproject file could not be loaded
	{
		switch (error)
		{
		case CyprojectFile::LoadError::FileNotOpened:
			Locator::getLog().LogMessage_Category("Failed to open the project file \"" + project_path + "\". Check if this file is opened by another process or if it is corrupted.", LogCategory::Error);
			return false;

		case CyprojectFile::LoadError::InvalidFile:
			Locator::getLog().LogMessage_Category("Failed to parse the project file \"" + project_path + "\". Check if there are errors in the internal format of the file.", LogCategory::Error);
			return false;

		case CyprojectFile::LoadError::NoEngineVersion:
			Locator::getLog().LogMessage_Category("Failed to read the engine version in the project file \"" + project_path + "\".", LogCategory::Error);
			return false;

		default:
			Locator::getLog().LogMessage_Category("An unknown error happened while opening the project file \"" + project_path + "\".", LogCategory::Error);
			return false;
		}

		// TODO: Allow to still open the project by re-creating a cyproject file?
	}

	if (error == CyprojectFile::LoadError::NoError)
	{
		project_data.version = OpenProjectData::CorrectVersion;
		return true;
	}

	// The .cyproject file has been correctly parsed, but the engine version is not compatible
	switch (error)
	{
	case CyprojectFile::LoadError::NewerVersion:
		project_data.version = OpenProjectData::NewerVersion;
		return true;

	case CyprojectFile::LoadError::OlderVersion:
		project_data.version = OpenProjectData::OlderVersion;
		return true;

	default:
		Locator::getLog().LogMessage_Category("An unknown error happened while opening the project file \"" + project_path + "\".", LogCategory::Error);
		return false;
	}
}

bool OpenCyproject(OpenProjectData& project_data)
{
	CyprojectFile& cyproject = *project_data.cyprojectFile;
	bool parse_warnings;
	const std::string& project_path = project_data.projectPath;

	const bool result = cyproject.parseData(parse_warnings);
	if (result == false) // The .cyproject file could not be parsed
	{
		Locator::getLog().LogMessage_Category("Failed to parse the project data in the project file \"" + project_path + "\".", LogCategory::Error);
		return false;
	}

	if (parse_warnings == true)
	{
		Locator::getLog().LogMessage_Category("Some data were not found in project \"" + project_path + "\", and default values have been used. You may want to not save the project if you don't want these default values to overwrite in the file.", LogCategory::Warning);
	}

	if (project_data.version != OpenProjectData::CorrectVersion)
	{
		Locator::getLog().LogMessage_Category("The project has been updated to the version {" + std::string(EditorConstants::EngineVersion) + "}. Note that this change won't be written in the file until you save the project.", LogCategory::Info);
	}

	Locator::getLog().LogMessage_Category("Opened project \"" + project_path + "\"", LogCategory::Info);
	EditorStatics::currentProject = std::move(project_data.cyprojectFile);
	return true;
}
