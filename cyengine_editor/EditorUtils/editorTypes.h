#pragma once
#include <string>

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
			Loading,
			Success,
			Fail
		};

		OpenProjectData() {}

		bool windowOpened{ false };
		OpenProjectState state{ Null };
		std::string projectPath{ "" };
	};
}