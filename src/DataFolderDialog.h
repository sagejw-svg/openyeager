// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string>

namespace yeager
{

enum class DataFolderChoice
{
    Unavailable,
    Cancelled,
    Selected,
};

struct DataFolderPrompt
{
    DataFolderChoice choice;
    std::string path;

    DataFolderPrompt()
        : choice(DataFolderChoice::Unavailable)
    {
    }
};

// Windows shows a folder picker. Other platforms return Unavailable.
DataFolderPrompt promptForDataFolder();

} // namespace yeager
