#pragma once

#include <wx/wx.h>
#include <wx/bmpbndl.h>
#include <wx/colour.h>
#include <wx/wfstream.h>
#include <wx/stdpaths.h>
#include <wx/filename.h>

/// Loads an SVG icon relative to the executable directory, recolors its #E3E3E3 strokes/fills to targetColor, and returns a wxBitmapBundle.
inline wxBitmapBundle GetThemedSVG(const wxString& relativePath, const wxColour& targetColor, const wxSize& size) {
    wxString exePath = wxStandardPaths::Get().GetExecutablePath();
    wxFileName f(exePath);
    wxString absPath = f.GetPath() + "\\" + relativePath;

    wxFile file(absPath);
    if (!file.IsOpened()) return wxNullBitmap;

    wxString svgData;
    file.ReadAll(&svgData);

    wxString hexColor = targetColor.GetAsString(wxC2S_HTML_SYNTAX);
    svgData.Replace("#e3e3e3", hexColor);
    svgData.Replace("#E3E3E3", hexColor);

    std::string safeBuffer = svgData.ToStdString(wxConvUTF8);
    return wxBitmapBundle::FromSVG(safeBuffer.c_str(), size);
}