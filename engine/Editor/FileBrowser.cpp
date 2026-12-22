
#include "FileBrowser.h"

#include <imgui.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <system_error>

namespace
{
    // Convert Windows filesystem paths to UTF-8 for ImGui.
    std::string PathToUTF8(const fs::path& path)
    {
        const auto utf8 = path.u8string();

        return std::string(
            reinterpret_cast<const char*>(utf8.data()),
            utf8.size()
        );
    }

    // Convert UTF-8 strings back into filesystem paths.
    fs::path UTF8ToPath(const std::string& text)
    {
        return fs::u8path(text);
    }

    void CopyToBuf(char* buf, size_t bufSize, const std::string& s)
    {
        if (bufSize == 0)
            return;

        std::snprintf(buf, bufSize, "%s", s.c_str());
    }
}

void FileBrowser::Init(const std::string& rootDir)
{
    root = rootDir;

    fs::path start;

    try
    {
        start = fs::absolute(UTF8ToPath(rootDir)).lexically_normal();
    }
    catch (const fs::filesystem_error&)
    {
        start = UTF8ToPath(rootDir).lexically_normal();
    }

    ScanDir(start);
}

void FileBrowser::SetOnSelect(SelectCallback cb)
{
    onSelect = cb;
}

void FileBrowser::GoTo(const std::string& path)
{
    try
    {
        fs::path p = fs::absolute(UTF8ToPath(path)).lexically_normal();

        if (fs::is_directory(p))
            ScanDir(p);
    }
    catch (const fs::filesystem_error&)
    {
        // Invalid or inaccessible path.
    }
}

void FileBrowser::ScanDir(const fs::path& dir)
{
    entries.clear();
    selected.clear();

    currentDir = dir.lexically_normal();

    try
    {
        for (const auto& e : fs::directory_iterator(currentDir))
        {
            fs::path entryPath = e.path().lexically_normal();

            // Ignore Windows Zone.Identifier-style entries (both ':' and WSL U+F03A).
            const std::string filename = PathToUTF8(entryPath.filename());

            if (filename.find("Zone.Identifier") != std::string::npos)
                continue;

            entries.push_back(entryPath);
        }

        std::sort(
            entries.begin(),
            entries.end(),
            [](const fs::path& a, const fs::path& b)
            {
                std::error_code ecA, ecB;

                bool aDir = fs::is_directory(a, ecA);
                bool bDir = fs::is_directory(b, ecB);

                if (aDir != bDir)
                    return aDir > bDir;

                return a.filename() < b.filename();
            }
        );
    }
    catch (const fs::filesystem_error&)
    {
        // Directory could not be read.
    }

    CopyToBuf(pathBuf, sizeof(pathBuf), PathToUTF8(currentDir));
}

std::string FileBrowser::ConsumePending()
{
    std::string p = pendingPath;
    pendingPath.clear();
    return p;
}

void FileBrowser::Render()
{
    if (!ImGui::Begin("File Browser", &open))
    {
        ImGui::End();
        return;
    }

    // Path entry
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 60.0f);

    ImGui::InputText(
        "##gotopath",
        pathBuf,
        sizeof(pathBuf)
    );

    ImGui::SameLine();

    if (ImGui::Button("Go"))
        GoTo(pathBuf);

    // Parent directory navigation
    fs::path parent = currentDir.parent_path();

    bool hasParent = !parent.empty() && parent != currentDir;

    if (!hasParent)
        ImGui::BeginDisabled();

    if (ImGui::Button("<- Up one level"))
        ScanDir(parent);

    if (!hasParent)
        ImGui::EndDisabled();

    ImGui::SameLine();

    if (ImGui::Button("Start folder"))
        GoTo(root);

    // Current directory
    const std::string currentPath = PathToUTF8(currentDir);

    ImGui::TextDisabled("%s", currentPath.c_str());

    ImGui::Separator();

    // File and folder list
    for (const auto& entry : entries)
    {
        const std::string name = PathToUTF8(entry.filename());

        std::error_code ec;
        const bool isDir = fs::is_directory(entry, ec);

        if (ec)
            continue;

        const std::string entryPath = PathToUTF8(entry);

        const std::string label =
            (isDir ? "[D] " : "[F] ") + name;

        const bool isSelected = (selected == entryPath);

        if (ImGui::Selectable(label.c_str(), isSelected))
        {
            if (isDir)
            {
                ScanDir(entry);
            }
            else
            {
                selected = entryPath;
            }
        }
    }

    ImGui::Separator();

    // Selected file
    if (!selected.empty())
    {
        const std::string selectedName =
            PathToUTF8(UTF8ToPath(selected).filename());

        ImGui::Text("Selected: %s", selectedName.c_str());

        if (ImGui::Button("Select"))
        {
            pendingPath = selected;

            if (onSelect)
                onSelect(selected);
        }

        ImGui::SameLine();

        if (ImGui::Button("Clear"))
            selected.clear();
    }
    else
    {
        ImGui::TextDisabled("No file selected");
    }

    ImGui::End();
}
