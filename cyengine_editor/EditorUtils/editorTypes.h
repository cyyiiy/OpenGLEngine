#pragma once
#include <string>
#include <EditorFiles/cyprojectFile.h>

namespace EditorTypes
{
	struct NewProjectData
	{
		NewProjectData() {}

		bool windowOpened{ false };
		std::string projectName{ "" };
		std::string folderPath{ "" };
	};

	struct OpenProjectData
	{
		enum OpenProjectState
		{
			Null,
			WaitingForLoad,
			WaitingForOpen,
			Loading,
			OpenChoice,
			Success,
			Fail
		};

		enum ProjectVersionState
		{
			CorrectVersion,
			OlderVersion,
			NewerVersion
		};

		OpenProjectData() {}

		bool windowOpened{ false };
		OpenProjectState state{ Null };
		ProjectVersionState version{ CorrectVersion };
		std::string projectPath{ "" };
		std::unique_ptr<class CyprojectFile> cyprojectFile{ nullptr };
	};
}