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

			if (ImGui::MenuItem("Open Project")) // TODO: Move this in a function in a separate file
			{
				const std::vector<std::string> project = pfd::open_file("Open Project", "", { ".cyproject" }).result();
				if (!project.empty())
				{
					const std::string project_path = project.at(0);
					Locator::getLog().LogMessage_Category("Opening project \"" + project_path + "\"...", LogCategory::Info);

					CyprojectFile cyproject;
					CyprojectFile::LoadError error;
					const bool result = cyproject.loadFromDisk(project_path, error);

					if (result == false) // The .cyproject file could not be opened/parsed
					{
						switch (error)
						{
						case CyprojectFile::LoadError::FileNotOpened:
							Locator::getLog().LogMessage_Category("Failed to open the project file \"" + project_path + "\". Check if this file is opened by another process or if it is corrupted.", LogCategory::Error);
							break;

						case CyprojectFile::LoadError::InvalidFile:
							Locator::getLog().LogMessage_Category("Failed to parse the project file \"" + project_path + "\". Check if there are errors in the internal format of the file.", LogCategory::Error);
							break;

						case CyprojectFile::LoadError::NoEngineVersion:
							Locator::getLog().LogMessage_Category("Failed to read the engine version in the project file \"" + project_path + "\".", LogCategory::Error);
							break;

						default:
							Locator::getLog().LogMessage_Category("An unknown error happened while opening the project file \"" + project_path + "\".", LogCategory::Error);
							break;
						}

						// TODO: Allow to still open the project by re-creating a cyproject file?
					}
					else
					{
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
							}
							else
							{
								Locator::getLog().LogMessage_Category("Failed to parse the project data in the project file \"" + project_path + "\".", LogCategory::Error);
							}

						}
						else // The .cyproject file has been correctly parsed, but the engine version is not compatible
						{
							switch (error)
							{
							case CyprojectFile::LoadError::NewerVersion:
								Locator::getLog().LogMessage_Category("The project version is newer than the engine version in the project file \"" + project_path + "\". The project won't open for now.", LogCategory::Warning);
								// TODO: Ask if the project version should be downgraded before finishing the opening
								break;

							case CyprojectFile::LoadError::OlderVersion:
								Locator::getLog().LogMessage_Category("The project version is older than the engine version in the project file \"" + project_path + "\". The project won't open for now.", LogCategory::Warning);
								// TODO: Ask if the project version should be upgraded before finishing the opening
								break;
							
							default:
								Locator::getLog().LogMessage_Category("An unknown error happened while opening the project file \"" + project_path + "\".", LogCategory::Error);
								break;
							}
						}
					}
				}
			}

			const bool project_opened = EditorStatics::currentProject.has_value();
			if (!project_opened) ImGui::BeginDisabled();
			if (ImGui::MenuItem("Close Project"))
			{
				Locator::getLog().LogMessage_Category("Closed the currently opened project.", LogCategory::Info);
				EditorStatics::currentProject.reset();
			}
			if (!project_opened) ImGui::EndDisabled();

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