#include "editorStatics.h"
#include <Core/window.h>

bool EditorStatics::isViewportFocused = false;
bool EditorStatics::needResetLayout = false;
EditorTypes::NewProjectData EditorStatics::newProjectData;
EditorTypes::OpenProjectData EditorStatics::openProjectData;
std::unique_ptr<CyprojectFile> EditorStatics::currentProject;
std::vector<LogMessage> EditorStatics::logMessages{};
Window* EditorStatics::window = nullptr;