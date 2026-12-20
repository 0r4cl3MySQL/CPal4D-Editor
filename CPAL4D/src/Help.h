#pragma once

#include "DG_HelpDialog.h"
#include <vector>
#include <string>
#include <map>
#include <functional>

/// Metadata for a single offline HTML help page under resource/help/.
struct HelpTopic {
    std::string id;        // Relative path without extension (e.g., "editors/pth")
    wxString category;     // Tree grouping category
    wxString title;        // Display title
    wxString keywords;     // Search filter tags
};

/// Context-sensitive offline HTML documentation viewer with category filtering, search, and browser history.
class HelpDialog : public DG_Help {
private:
    std::vector<HelpTopic> m_topics;
    std::map<wxTreeItemId, std::string> m_treeToTopic;
    std::map<std::string, wxTreeItemId> m_topicToTree;

    std::vector<std::string> m_history;
    int m_historyPos = -1;
    bool m_suppressTreeEvent = false;

    bool m_webViewReady = false;
    std::string m_pendingTopic;
    wxPanel* m_loadingPanel = nullptr;

    void HideLoadingOverlay();

    std::string m_currentTopic;
    std::string m_currentBaseTopic;

    void InitTopics();
    void RebuildTree(const wxString& searchFilter, const wxString& catFilter);
    void ShowTopicInternal(const std::string& topicId, bool pushHistory);
    void UpdateNavButtons();

    void OnTreeSelected(wxTreeEvent& event);
    void OnSearchChanged(wxCommandEvent& event);
    void OnCategoryChanged(wxCommandEvent& event);
    void OnBack(wxCommandEvent& event);
    void OnForward(wxCommandEvent& event);
    void OnHome(wxCommandEvent& event);

public:
    /// Optional one-shot callback fired when async WebView2 creation completes.
    std::function<void()> cb_OnReady;
    bool IsWebViewReady() const { return m_webViewReady; }

    HelpDialog(wxWindow* parent);
    /// Opens and navigates directly to topicId (falling back to index if unknown).
    void OpenTopic(const std::string& topicId);
    /// Recolors toolbar navigation icons to match the active theme setting.
    void ApplyIconColor();
};