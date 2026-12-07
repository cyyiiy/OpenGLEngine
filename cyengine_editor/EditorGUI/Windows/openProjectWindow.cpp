#include "editorWindows.h"
#include <EditorUtils/editorStatics.h>
#include <EditorFiles/cyprojectFile.h>
#include <ServiceLocator/locator.h>
#include <imgui/imgui.h>
#include <string>

using EditorTypes::OpenProjectData;


bool LoadCyproject(const OpenProjectData& project_data);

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
			open_project_data.state = OpenProjectData::Success;
		}
		else
		{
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
	ImGui::SetNextWindowSize(ImVec2(550, 200));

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

	case OpenProjectData::Success:
	{
		const std::string text = "Successfully opened project \"" + open_project_data.projectPath + "\".";
		ImGui::Text(text.c_str());
		ImGui::Spacing();

		if (ImGui::Button("Close", ImVec2(-FLT_MIN, 0.0f)))
		{
			open_project_data.windowOpened = false;
			open_project_data.state = OpenProjectData::Null;
		}
		break;
	}
	}

	ImGui::End();
}

bool LoadCyproject(const OpenProjectData& project_data)
{
	CyprojectFile cyproject;
	CyprojectFile::LoadError error;
	const std::string& project_path = project_data.projectPath;
	const bool result = cyproject.loadFromDisk(project_data.projectPath, error);

	if (result == false) // The .cyproject file could not be opened/parsed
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
		bool parse_warnings;
		if (cyproject.parseData(parse_warnings))
		{
			if (parse_warnings == true)
			{
				Locator::getLog().LogMessage_Category("Some data were not found in project \"" + project_path + "\", and default values have been used. You may want to not save the project if you don't want these default values to overwrite in the file.", LogCategory::Warning);
			}

			Locator::getLog().LogMessage_Category("Opened project \"" + project_path + "\"", LogCategory::Info);
			EditorStatics::currentProject = cyproject;
			return true;
		}
		else
		{
			Locator::getLog().LogMessage_Category("Failed to parse the project data in the project file \"" + project_path + "\".", LogCategory::Error);
			return false;
		}
	}

	// The .cyproject file has been correctly parsed, but the engine version is not compatible
	switch (error)
	{
	case CyprojectFile::LoadError::NewerVersion:
		Locator::getLog().LogMessage_Category("The project version is newer than the engine version in the project file \"" + project_path + "\". The project won't open for now.", LogCategory::Warning);
		// TODO: Ask if the project version should be downgraded before finishing the opening
		return false;

	case CyprojectFile::LoadError::OlderVersion:
		Locator::getLog().LogMessage_Category("The project version is older than the engine version in the project file \"" + project_path + "\". The project won't open for now.", LogCategory::Warning);
		// TODO: Ask if the project version should be upgraded before finishing the opening
		return false;

	default:
		Locator::getLog().LogMessage_Category("An unknown error happened while opening the project file \"" + project_path + "\".", LogCategory::Error);
		return false;
	}
}