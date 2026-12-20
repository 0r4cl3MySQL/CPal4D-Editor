#pragma once

#include <wx/wx.h>
#include <wx/stc/stc.h>
#include "HDecoder.h"

/// Syntax-highlighted C/C++ text viewport (wxStyledTextCtrl) for viewing and editing .h files.
class HCanvas : public wxPanel {
public:
    /// Initializes the dark-mode C/C++ syntax-highlighted editor control.
    HCanvas(wxWindow* parent);

    /// Populates the editor with the decoded HScene text and resets the undo buffer.
    void LoadHScene(const HScene& scene);
    /// Clears all text and resets the loaded scene and dirty flag.
    void ClearCanvas();
    /// Returns the current text content of the editor.
    wxString GetText() const;

    /// Unlocks or locks the text control for editing and toggles caret visibility.
    void SetEditMode(bool editable);
    bool IsEditMode() const;
    bool HasUnsavedChanges() const;
    void MarkSaved();

private:
    wxStyledTextCtrl* m_textCtrl = nullptr;
    HScene m_scene;
    bool m_isDirty = false;

    void OnTextChanged(wxStyledTextEvent& event);
};