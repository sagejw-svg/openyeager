// SPDX-License-Identifier: GPL-3.0-or-later
#include "DataFolderDialog.h"

#if defined(_WIN32)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objbase.h>
#include <shobjidl.h>

#include <string>

namespace yeager
{
namespace
{

std::string wideToUtf8(const wchar_t* text)
{
    if (!text || text[0] == L'\0')
    {
        return {};
    }
    const int bytes = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    if (bytes <= 1)
    {
        return {};
    }
    std::string utf8(static_cast<std::size_t>(bytes - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, utf8.data(), bytes, nullptr, nullptr);
    return utf8;
}

} // namespace

DataFolderPrompt promptForDataFolder()
{
    DataFolderPrompt result;
    const HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    const bool uninit = SUCCEEDED(init);

    IFileDialog* dialog = nullptr;
    const HRESULT created =
        CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog));
    if (FAILED(created) || !dialog)
    {
        if (uninit)
        {
            CoUninitialize();
        }
        return result;
    }

    DWORD options = 0;
    dialog->GetOptions(&options);
    dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
    dialog->SetTitle(L"Chuck Yeager's Air Combat DOS v1.0 folder");
    dialog->SetOkButtonLabel(L"Use this folder");

    const HRESULT shown = dialog->Show(nullptr);
    if (shown == HRESULT_FROM_WIN32(ERROR_CANCELLED))
    {
        result.choice = DataFolderChoice::Cancelled;
    }
    else if (SUCCEEDED(shown))
    {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dialog->GetResult(&item)) && item)
        {
            PWSTR display = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &display)) && display)
            {
                result.path = wideToUtf8(display);
                result.choice = result.path.empty() ? DataFolderChoice::Unavailable : DataFolderChoice::Selected;
                CoTaskMemFree(display);
            }
            item->Release();
        }
    }

    dialog->Release();
    if (uninit)
    {
        CoUninitialize();
    }
    return result;
}

} // namespace yeager

#else

namespace yeager
{

DataFolderPrompt promptForDataFolder()
{
    return DataFolderPrompt();
}

} // namespace yeager

#endif
