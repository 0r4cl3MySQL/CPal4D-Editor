#pragma once

#include <wx/wx.h>
#include <wx/propgrid/propgrid.h>
#include <wx/listctrl.h>
#include <string>
#include <filesystem>

/// UI-agnostic toolbar and shortcut actions routed from the main frame to the active editor.
enum class EditorAction {
    // Transport & audio/video actions
    Play, Pause, Stop, SkipForward, SkipBackward, ToggleSpectrogram, ToggleNodeGraph,
    FadeIn, FadeOut, Cut, Copy, Paste, AddTrack, RemoveTrack, InsertSilence,
    // Text & general document actions
    ToggleEditMode, SaveMemory, PlayDabing, AddString,
    // Vector/layer editing tools (PTH, SPR, FLT, etc.)
    ToolSelect, ToolDrawPoly, ToolDrawLine,
    ToolDrawHole, DeleteSelected
};

/// Common controller interface implemented by all file-format editors in CPal4D.
class IEditorBase {
protected:
    bool m_isDialogOpen = false;

public:
    virtual ~IEditorBase() = default;

    /// Loads a project asset by relativePath under editRoot.
    virtual void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) = 0;
    /// Unloads the active file and resets editor UI state.
    virtual void Clear() = 0;
    /// Populates the shared right-hand PropertyGrid with metadata/properties for the active file.
    virtual void BuildPropertyGrid(wxPropertyGrid* pg) = 0;

    virtual void OnPropertyChanged(wxPropertyGridEvent& event) {}
    virtual void OnPropertySelected(wxPropertyGridEvent& event) {}
    virtual void OnListItemSelected(long itemIndex) {}
    virtual void OnGridCellSelected(int row, int col) {}

    /// Returns the relative audio path to preview when Space/Play is triggered, or empty if unsupported.
    virtual std::string GetAudioPreviewPath() const { return ""; }

    // Shared actions, persistence, and history
    virtual void OnAction(EditorAction action) {}
    virtual bool IsDirty() const { return false; }
    virtual bool Save() { return false; }
    virtual void Undo() {}
    virtual void Redo() {}

    virtual bool IsDialogOpen() const { return m_isDialogOpen; }
    virtual void SetDialogOpen(bool isOpen) { m_isDialogOpen = isOpen; }
};