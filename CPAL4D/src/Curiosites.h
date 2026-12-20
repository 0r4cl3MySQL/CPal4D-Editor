#pragma once

#include "DG_CuriositesDialog.h"
#include <wx/webview.h>
#include <filesystem>
#include <vector>
#include <string>
#include <map>

/// Sub-section anchor inside a Curiosities HTML page.
struct CuriositySection {
    std::string anchor; // e.g., "#win11-start"
    wxString title;
};

/// Metadata for a single CPal2D lore/curiosities article page.
struct CuriosityTopic {
    std::string id;        // e.g., "index" or "pages/releases"
    wxString category;     // Category in tree & filter dropdown
    wxString title;        // Page title in tree
    wxString keywords;     // Search tags
    std::vector<CuriositySection> sections;
};

/// WebView-based encyclopedia dialog for CPal2D trivia, release history, and project-linked music previews.
class CuriositesDialog : public DG_Curiosites {
private:
    wxWebView* m_webView = nullptr;

    std::vector<CuriosityTopic> m_topics;
    std::map<wxTreeItemId, std::string> m_treeToTopic;
    std::map<std::string, wxTreeItemId> m_topicToTree;

    std::vector<std::string> m_history;
    int m_historyPos = -1;
    bool m_suppressTreeEvent = false;

    std::string m_currentTopic;
    std::string m_currentBaseTopic;

    std::filesystem::path m_projectEditRoot;
    std::string m_cdrIssue;

    bool m_webViewReady = false;
    std::string m_pendingTopic;
    wxPanel* m_loadingPanel = nullptr;

    void HideLoadingOverlay();

    void InitWebView();
    void InitTopics();
    void PopulateCategoryFilter();
    void RebuildTree(const wxString& searchFilter, const wxString& catFilter);
    void ShowTopicInternal(const std::string& topicId, bool pushHistory);
    void UpdateNavButtons();
    void InjectAvailableMusic();

    void OnTreeSelected(wxTreeEvent& event);
    void OnSearchChanged(wxCommandEvent& event);
    void OnCategoryChanged(wxCommandEvent& event);
    void OnBack(wxCommandEvent& event);
    void OnForward(wxCommandEvent& event);
    void OnHome(wxCommandEvent& event);

public:
    CuriositesDialog(wxWindow* parent);
    /// Opens and navigates directly to topicId (falling back to index if unknown).
    void OpenTopic(const std::string& topicId = "index");
    /// Sets the active project's Edit root so embedded audio players can resolve extracted music files.
    void SetProjectEditRoot(const std::filesystem::path& editRoot, const std::string& cdrIssue = "");
    /// Recolors embedded toolbar icons to match the active theme setting.
    void ApplyIconColor();
};