#include "editorWindows.h"
#include <EditorUtils/editorStatics.h>
#include <EditorFiles/cyprojectFile.h>
#include <ServiceLocator/locator.h>
#include <pfd/portable-file-dialogs.h>
#include <Core/window.h>
#include <imgui/imgui.h>
#include <GLFW/glfw3.h>


void EditorWindows::ShowMainMenu()
{
	// Note: To have a main menu with clickable icons, it needs to be a window with specific parameters

	if (ImGui::BeginMainMenuBar())
	{
		if (ImGui::BeginMenu("File"))
		{
			ImGui::BeginDisabled(EditorStatics::newProjectData.windowOpened);
			if (ImGui::MenuItem("New Project"))
			{
				EditorTypes::NewProjectData& new_project_data = EditorStatics::newProjectData;
				if (!new_project_data.windowOpened)
				{
					new_project_data.windowOpened = true;
					new_project_data.projectName = "";
					new_project_data.folderPath = "";
				}
			}
			ImGui::EndDisabled();

			ImGui::BeginDisabled(EditorStatics::openProjectData.windowOpened);
			if (ImGui::MenuItem("Open Project")) // TODO: Move this in a function in a separate file
			{
				EditorTypes::OpenProjectData& open_project_data = EditorStatics::openProjectData;
				if (!open_project_data.windowOpened)
				{
					const std::vector<std::string> project_path_vector = pfd::open_file("Open Project", "", { ".cyproject" }).result();
					if (!project_path_vector.empty())
					{
						const std::string project_path = project_path_vector.at(0);
						Locator::getLog().LogMessage_Category("Opening project \"" + project_path + "\"...", LogCategory::Info);

						open_project_data.windowOpened = true;
						open_project_data.state = EditorTypes::OpenProjectData::WaitingForLoad;
						open_project_data.projectPath = project_path;
					}
				}
			}
			ImGui::EndDisabled();

			ImGui::BeginDisabled(!EditorStatics::currentProject.operator bool()); // Check if there is a project currently opened
			if (ImGui::MenuItem("Close Project"))
			{
				Locator::getLog().LogMessage_Category("Closed the currently opened project.", LogCategory::Info);
				EditorStatics::currentProject.reset();
			}
			ImGui::EndDisabled();

			ImGui::Separator();

			if (ImGui::MenuItem("Save", "Ctrl+S"))
			{
				Locator::getLog().LogMessage_Category("Save menu button clicked, saving...", LogCategory::Info);
				// TODO: Add a save command here
			}

			ImGui::Separator();

			if (ImGui::MenuItem("Exit", "Alt+F4"))
			{
				Window& window_ref = *EditorStatics::window;
				glfwSetWindowShouldClose(window_ref.getGLFWwindow(), true);
			}

			ImGui::EndMenu();
		}

		if (ImGui::BeginMenu("Window"))
		{
			if (ImGui::MenuItem("Restore layout"))
			{
				Locator::getLog().LogMessage_Category("Reset window layout to default.", LogCategory::Info);
				EditorStatics::needResetLayout = true;
			}

			ImGui::EndMenu();
		}

		ImGui::EndMainMenuBar();
	}
}