#include "editorWindows.h"
#include <EditorUtils/guiHelper.h>
#include <EditorUtils/editorStatics.h>
#include <imgui/imgui.h>
#include <string>


void EditorWindows::ShowHomepageWindow(const char* layout)
{
	// Set the window flags
	const ImGuiWindowFlags window_flags =
		ImGuiWindowFlags_NoCollapse |
		ImGuiWindowFlags_NoMove;

	// Create the window
	std::string window_name;
	if (std::string(layout).empty()) window_name = HOMEPAGE_WINDOW_NAME;
	else window_name = GuiHelper::WindowLayout(HOMEPAGE_WINDOW_NAME, layout);

	ImGui::Begin(window_name.c_str(), NULL, window_flags);

	// Set the window content
	ImGui::Text("Welcome to the Cy-Engine editor");

	if (EditorStatics::currentProject.has_value())
	{
		CyprojectFile& project = EditorStatics::currentProject.value();

		std::string text = "The project " + project.buildName + " is currently opened";
		ImGui::Text(text.c_str());

		text = "Engine version: " + project.engineVersion;
		ImGui::Text(text.c_str());
	}

	// End the window section
	ImGui::End();
}