#pragma once
#include <EditorUtils/editorTypes.h>
#include <EditorFiles/cyprojectFile.h>
#include <imgui/imgui.h>
#include <optional>
#include <string>
#include <vector>


struct LogMessage
{
	std::string log;
	ImVec4 color;
};

class EditorStatics
{
public:
	static bool isViewportFocused;

	static bool needResetLayout;

	static EditorTypes::NewProjectData newProjectData;
	static EditorTypes::OpenProjectData openProjectData;
	static std::optional<CyprojectFile> currentProject;

	static std::vector<LogMessage> logMessages;

	static class Window* window;
};
