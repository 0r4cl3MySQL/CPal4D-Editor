#include "Curiosites.h"
#include <wx/config.h>
#include <wx/stattext.h>
#include <wx/stdpaths.h>
#include <algorithm>
#include <set>
#ifdef __WXMSW__
#include <windows.h>
#endif

namespace fs = std::filesystem;

static wxString CuriosityPathToFileURL(const fs::path& p) {
    wxString s(fs::absolute(p).generic_wstring());
    s.Replace(" ", "%20");
    return "file:///" + s;
}

static std::string ExtractCuriosityRelId(const wxString& relHtml) {
    wxString clean = relHtml;
    if (clean.Lower().EndsWith(".html")) {
        clean = clean.Left(clean.Length() - 5);
    }
    clean.Replace("\\", "/");
    return clean.Lower().ToStdString();
}

CuriositesDialog::CuriositesDialog(wxWindow* parent)
    : DG_Curiosites(parent)
{
    InitWebView();
    InitTopics();
    PopulateCategoryFilter();

#ifndef __WXMAC__
    if (SrcCtrl_Search) SrcCtrl_Search->ShowSearchButton(true);
#endif
    if (SrcCtrl_Search) {
        SrcCtrl_Search->ShowCancelButton(true);
        SrcCtrl_Search->SetHint(_("Hledat v zajímavostech..."));
    }

    if (TrCtrl_Tree) TrCtrl_Tree->Bind(wxEVT_TREE_SEL_CHANGED, &CuriositesDialog::OnTreeSelected, this);
    if (SrcCtrl_Search) {
        SrcCtrl_Search->Bind(wxEVT_TEXT, &CuriositesDialog::OnSearchChanged, this);
        SrcCtrl_Search->Bind(wxEVT_SEARCHCTRL_CANCEL_BTN, [this](wxCommandEvent&) {
            SrcCtrl_Search->Clear();
            RebuildTree("", ChC_CategoriesFilter ? ChC_CategoriesFilter->GetStringSelection() : wxString());
            });
    }
    if (ChC_CategoriesFilter) ChC_CategoriesFilter->Bind(wxEVT_CHOICE, &CuriositesDialog::OnCategoryChanged, this);
    if (Btn_Back) Btn_Back->Bind(wxEVT_BUTTON, &CuriositesDialog::OnBack, this);
    if (Btn_Forward) Btn_Forward->Bind(wxEVT_BUTTON, &CuriositesDialog::OnForward, this);
    if (Btn_Home) Btn_Home->Bind(wxEVT_BUTTON, &CuriositesDialog::OnHome, this);

    // Stop any playing soundtrack preview and hide rather than destroy so F2 reopens immediately
    Bind(wxEVT_CLOSE_WINDOW, [this](wxCloseEvent&) {
        if (m_webView && m_webViewReady) {
            m_webView->RunScript("if(window.cpalStopMusic) window.cpalStopMusic();");
            m_webView->Stop();
        }
        Hide();
        });

    // Force WebView2 to recalculate bounds when restored from taskbar
    Bind(wxEVT_ICONIZE, [this](wxIconizeEvent& e) {
        e.Skip();
        if (!e.IsIconized()) {
            CallAfter([this]() {
                if (WP_MainPanel) WP_MainPanel->Layout();
                if (WP_WebViewHost) WP_WebViewHost->Layout();
                Layout();
                if (m_webView) {
                    m_webView->Show(true);
                    m_webView->SendSizeEvent();
                    m_webView->Refresh();
                }
                });
        }
        });

    RebuildTree("", _("Všechny kategorie"));
}

// ============================================================================
// WEBVIEW2 INITIALIZATION & NAVIGATION
// ============================================================================

void CuriositesDialog::InitWebView() {
    if (!WP_WebViewHost) return;

    // Prefer Edge WebView2 on Windows for full HTML5/CSS3 and audio playback support
    bool hasEdge = wxWebView::IsBackendAvailable(wxWebViewBackendEdge);
    wxString backend = hasEdge ? wxWebViewBackendEdge : wxWebViewBackendDefault;
    m_webViewReady = !hasEdge;

    wxWebViewConfiguration cfg = wxWebView::NewConfiguration(backend);
    if (hasEdge) {
        wxString userDataDir = wxStandardPaths::Get().GetUserLocalDataDir() + "\\WebView2";
        cfg.SetDataPath(userDataDir);
    }

    m_webView = wxWebView::New(cfg);
    m_webView->Create(WP_WebViewHost, wxID_ANY, wxWebViewDefaultURLStr, wxDefaultPosition, wxDefaultSize);

    wxSizer* sizer = WP_WebViewHost->GetSizer();
    if (!sizer) {
        sizer = new wxBoxSizer(wxVERTICAL);
        WP_WebViewHost->SetSizer(sizer);
    }
    sizer->Add(m_webView, 1, wxEXPAND | wxALL, 0);

    if (!m_webViewReady) {
        m_loadingPanel = new wxPanel(WP_WebViewHost, wxID_ANY);
        auto* loadSizer = new wxBoxSizer(wxVERTICAL);
        loadSizer->AddStretchSpacer(1);

        auto* lblTitle = new wxStaticText(m_loadingPanel, wxID_ANY, L"Inicializace zajímavostí...");
        lblTitle->SetFont(wxFont(12, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
        loadSizer->Add(lblTitle, 0, wxALIGN_CENTER_HORIZONTAL | wxBOTTOM, 6);

        auto* lblSub = new wxStaticText(m_loadingPanel, wxID_ANY, L"Načítání prohlížeče a obsahu, prosím vyčkejte...");
        lblSub->SetForegroundColour(wxColour(150, 150, 155));
        loadSizer->Add(lblSub, 0, wxALIGN_CENTER_HORIZONTAL);

        loadSizer->AddStretchSpacer(1);
        m_loadingPanel->SetSizer(loadSizer);

        sizer->Add(m_loadingPanel, 1, wxEXPAND | wxALL, 0);
        m_webView->Hide();
    }

    WP_WebViewHost->Layout();

    // Defer initial LoadURL until WebView2 finishes async creation
    m_webView->Bind(wxEVT_WEBVIEW_CREATED, [this](wxWebViewEvent& e) {
        m_webViewReady = true;
        if (!m_pendingTopic.empty()) {
            std::string topic = m_pendingTopic;
            m_pendingTopic.clear();
            ShowTopicInternal(topic, false);
        }
        e.Skip();
        });

    m_webView->Bind(wxEVT_WEBVIEW_LOADED, [this](wxWebViewEvent& e) {
        ApplyIconColor();
        if (m_currentBaseTopic == "pages/soundtrack") {
            InjectAvailableMusic();
        }
        HideLoadingOverlay();
        e.Skip();
        });

    // Route external links to the system browser and internal .html links through OpenTopic
    m_webView->Bind(wxEVT_WEBVIEW_NAVIGATING, [this](wxWebViewEvent& e) {
        wxString url = e.GetURL();
        if (url.StartsWith("http://") || url.StartsWith("https://")) {
            wxLaunchDefaultBrowser(url);
            e.Veto();
            return;
        }
        if (url.StartsWith("file:///")) {
            wxString rootUrl = CuriosityPathToFileURL(fs::path("resource/curiosites")) + "/";
            if (url.Lower().StartsWith(rootUrl.Lower())) {
                wxString rel = url.Mid(rootUrl.Length());
                wxString anchor;
                int hashIdx = rel.Find('#');
                if (hashIdx != wxNOT_FOUND) {
                    anchor = rel.Mid(hashIdx);
                    rel = rel.Left(hashIdx);
                }
                if (rel.Lower().EndsWith(".html")) {
                    if (anchor == "#all") anchor.Clear();
                    std::string targetBase = ExtractCuriosityRelId(rel);
                    std::string targetTopic = targetBase + anchor.ToStdString();
                    if (targetTopic != m_currentTopic) {
                        e.Veto();
                        OpenTopic(targetTopic);
                        return;
                    }
                }
            }
        }
        e.Skip();
        });
}

// ============================================================================
// TOPICS CATALOG & TREE FILTERING
// ============================================================================

void CuriositesDialog::InitTopics() {
    m_topics = {
        {
            "index",
            L"Úvod",
            L"Přehled zajímavostí",
            L"uvod zajimavosti prehled cdromek cpal",
            {}
        },
        {
            "pages/cpal4d_story",
            L"O projektu",
            L"Příběh vzniku CPal4D Editoru",
            L"cpal4d historie vznik windows 11 dll python c++ github commity pth flt cdr 22 velky bengal bombergirl statistiky radky kodu",
            {
                { "#win11-start",      L"Jak to celé začalo (Windows 11)" },
                { "#python-to-cpp",    L"Od Pythonu k C++ & 3 iterace" },
                { "#hardest-formats",  L"Dvě největší výzvy: PTH & FLT" },
                { "#personal-stories", L"Proč CDR-22 a BomberGirl?" },
                { "#stats",            L"CPal4D Editor v číslech" }
            }
        },
        {
            "pages/releases",
            L"Série CD-Romek",
            L"Přehled vydání (CDR 14–42) & Ikony",
            L"vydani releases cdr 14 15 16 17 18 19 20 21 22 24 26 28 30 32 34 36 38 40 42 minihry ikony icons.gfx flappy krizovka zdivocela perina chrz",
            {
                { "#overview",        L"O sérii Čtyřlístek CD-Romek" },
                { "#releases-table",  L"Přehled všech 19 vydání (CDR 14–42)" },
                { "#minigames-icons", L"Kompletní seznam miniher" },
                { "#sources",         L"Zdroje informací" }
            }
        },
        {
            "pages/chyby_rozdily",
            L"Série CD-Romek",
            L"Chyby, Rozdíly & Komiksy",
            L"chyby bugy rozdily podobnosti komiks dabing tapetchamon rybolapka pufalizery splasenej pinda houbarsky raj flappy lodicka kapky dx01",
            {
                { "#comics-compare", L"Podobnosti a rozdíly oproti komiksům" },
                { "#adventure-bugs", L"Chyby v adventurách a dabingu" },
                { "#minigame-bugs",  L"Chyby a zvláštnosti v minihrách" },
                { "#quotes-trivia",  L"Hlášky, vynálezy a perličky" }
            }
        },
        {
            "pages/soundtrack",
            L"Zákulisí, Hudba & Dabing",
            L"Soundtrack & Hudba (85 skladeb)",
            L"hudba music soundtrack wav ogg petr havranek marek bulant jingles skladby",
            {
                { "#summary",   L"Přehled počtu skladeb" },
                { "#trivia",    L"Zajímavosti z metadat" },
                { "#tracklist", L"Kompletní seznam skladeb (85)" }
            }
        },
        {
            "pages/dabing",
            L"Zákulisí, Hudba & Dabing",
            L"Český dabing (Studio Hrádek)",
            L"dabing studio hradek ladislav hradek ota jirak helena brabcova ivo novak vaclav rasilov klara sedlackova lubor splichal cdr 42 44",
            {
                { "#main-cast",  L"Hlavní obsazení (Čtyřlístek & Ferda)" },
                { "#games-cast", L"Vedlejší role v jednotlivých dílech" },
                { "#lost-dubs",  L"Ztracené dabingy: CDR-42 & CDR-44" },
                { "#sources",    L"Zdroje & Dabingové databáze" }
            }
        },
        {
            "pages/centauri",
            L"Zákulisí, Hudba & Dabing",
            L"Centauri Production",
            L"centauri production studio karel matejka jan hlousek miroslav papez petr svoboda polda cpal2d bohemia interactive cenega",
            {
                { "#history", L"Historie studia & Engine CPAL" },
                { "#team",    L"Tým za CD-Romkem" },
                { "#games",   L"Výběr známých her" },
                { "#sources", L"Zdroje" }
            }
        }
    };
}

void CuriositesDialog::PopulateCategoryFilter() {
    if (!ChC_CategoriesFilter) return;

    ChC_CategoriesFilter->Clear();
    ChC_CategoriesFilter->Append(_("Všechny kategorie"));

    std::set<wxString> seen;
    for (const auto& t : m_topics) {
        if (!t.category.IsEmpty() && seen.insert(t.category).second) {
            ChC_CategoriesFilter->Append(t.category);
        }
    }
    ChC_CategoriesFilter->SetSelection(0);
}

void CuriositesDialog::RebuildTree(const wxString& searchFilter, const wxString& catFilter) {
    if (!TrCtrl_Tree) return;

    m_suppressTreeEvent = true;
    TrCtrl_Tree->Freeze();
    TrCtrl_Tree->DeleteAllItems();
    m_treeToTopic.clear();
    m_topicToTree.clear();

    wxTreeItemId root = TrCtrl_Tree->AddRoot(L"Zajímavosti");
    std::map<wxString, wxTreeItemId> catNodes;
    wxString query = searchFilter.Lower();
    bool filterCat = (catFilter != _("Všechny kategorie") && !catFilter.IsEmpty());

    for (const auto& t : m_topics) {
        if (filterCat && t.category != catFilter) continue;

        if (!query.IsEmpty()) {
            bool match = t.title.Lower().Contains(query) || t.keywords.Lower().Contains(query);
            if (!match) {
                for (const auto& s : t.sections) {
                    if (s.title.Lower().Contains(query)) { match = true; break; }
                }
            }
            if (!match) continue;
        }

        if (!catNodes.count(t.category)) {
            catNodes[t.category] = TrCtrl_Tree->AppendItem(root, t.category);
        }
        wxTreeItemId item = TrCtrl_Tree->AppendItem(catNodes[t.category], t.title);
        m_treeToTopic[item] = t.id;
        m_topicToTree[t.id] = item;

        for (const auto& s : t.sections) {
            wxTreeItemId subItem = TrCtrl_Tree->AppendItem(item, s.title);
            m_treeToTopic[subItem] = t.id + s.anchor;
            m_topicToTree[t.id + s.anchor] = subItem;
        }
    }

    TrCtrl_Tree->Expand(root);
    for (auto& kv : catNodes) TrCtrl_Tree->Expand(kv.second);
    TrCtrl_Tree->Thaw();
    m_suppressTreeEvent = false;
}

// ============================================================================
// PAGE LOADING & BROWSER HISTORY
// ============================================================================

void CuriositesDialog::OpenTopic(const std::string& topicId) {
    bool wasIconized = IsIconized();
    bool wasHidden = !IsShown();
    if (wasIconized) {
        Iconize(false);
        Restore();
    }
    Enable(true);
    if (wasHidden) {
        CentreOnScreen();
    }
    Show(true);
#ifdef __WXMSW__
    HWND hwnd = static_cast<HWND>(GetHWND());
    if (hwnd) {
        ::ShowWindow(hwnd, SW_SHOWNORMAL);
        ::SetForegroundWindow(hwnd);
    }
#endif
    Raise();
    SetFocus();
    ShowTopicInternal(topicId, true);

    if (wasHidden && m_webView && (!m_loadingPanel || !m_loadingPanel->IsShown())) {
        Layout();
        m_webView->Show(true);
        m_webView->SendSizeEvent();
        m_webView->Refresh();
    }

    if (wasIconized) {
        CallAfter([this]() {
            if (WP_MainPanel) WP_MainPanel->Layout();
            if (WP_WebViewHost) WP_WebViewHost->Layout();
            Layout();
            if (m_webView) {
                m_webView->Show(true);
                m_webView->SendSizeEvent();
                m_webView->Refresh();
            }
            });
    }
}

void CuriositesDialog::ShowTopicInternal(const std::string& topicId, bool pushHistory) {
    m_currentTopic = topicId;

    std::string baseTopic = topicId;
    std::string anchor;
    size_t hashPos = topicId.find('#');
    if (hashPos != std::string::npos) {
        baseTopic = topicId.substr(0, hashPos);
        anchor = topicId.substr(hashPos + 1);
    }

    fs::path htmlPath = fs::path("resource/curiosites") / (baseTopic + ".html");

    if (m_webView) {
        if (!m_webViewReady && m_webView->GetNativeBackend() != nullptr) {
            m_webViewReady = true;
        }
        if (!m_webViewReady) {
            m_pendingTopic = topicId;
        }
        else if (fs::exists(htmlPath)) {
            m_currentBaseTopic = baseTopic;
            wxString url = CuriosityPathToFileURL(htmlPath);
            url += anchor.empty() ? "#all" : ("#" + anchor);
            m_webView->LoadURL(url);
        }
        else {
            m_currentBaseTopic.clear();
            m_webView->SetPage(wxString::Format(
                L"<!DOCTYPE html><html><head><meta charset='utf-8'>"
                L"<style>body{background:#1e1e1e;color:#d4d4d4;font-family:'Segoe UI',sans-serif;padding:24px;} "
                L"code{background:#2d2d30;padding:2px 6px;border-radius:3px;}</style></head>"
                L"<body><h2>%s</h2><p>Stránka zajímavostí <code>%s</code> zatím nebyla vytvořena.</p></body></html>",
                baseTopic, htmlPath.string()), "");
        }
    }

    if (pushHistory) {
        if (m_historyPos < 0 || m_history[m_historyPos] != topicId) {
            if (m_historyPos + 1 < static_cast<int>(m_history.size())) {
                m_history.resize(m_historyPos + 1);
            }
            m_history.push_back(topicId);
            m_historyPos = static_cast<int>(m_history.size()) - 1;
        }
    }

    if (m_topicToTree.count(topicId) && TrCtrl_Tree) {
        m_suppressTreeEvent = true;
        TrCtrl_Tree->SelectItem(m_topicToTree[topicId]);
        TrCtrl_Tree->EnsureVisible(m_topicToTree[topicId]);
        m_suppressTreeEvent = false;
    }
    UpdateNavButtons();
}

void CuriositesDialog::UpdateNavButtons() {
    if (Btn_Back) Btn_Back->Enable(m_historyPos > 0);
    if (Btn_Forward) Btn_Forward->Enable(m_historyPos >= 0 && m_historyPos + 1 < static_cast<int>(m_history.size()));
}

void CuriositesDialog::OnTreeSelected(wxTreeEvent& event) {
    if (m_suppressTreeEvent) return;
    auto it = m_treeToTopic.find(event.GetItem());
    if (it != m_treeToTopic.end()) ShowTopicInternal(it->second, true);
}

void CuriositesDialog::OnSearchChanged(wxCommandEvent&) {
    RebuildTree(SrcCtrl_Search ? SrcCtrl_Search->GetValue() : wxString(),
        ChC_CategoriesFilter ? ChC_CategoriesFilter->GetStringSelection() : wxString());
}

void CuriositesDialog::OnCategoryChanged(wxCommandEvent&) {
    RebuildTree(SrcCtrl_Search ? SrcCtrl_Search->GetValue() : wxString(),
        ChC_CategoriesFilter ? ChC_CategoriesFilter->GetStringSelection() : wxString());
}

void CuriositesDialog::OnBack(wxCommandEvent&) {
    if (m_historyPos > 0) ShowTopicInternal(m_history[--m_historyPos], false);
}

void CuriositesDialog::OnForward(wxCommandEvent&) {
    if (m_historyPos + 1 < static_cast<int>(m_history.size())) ShowTopicInternal(m_history[++m_historyPos], false);
}

void CuriositesDialog::OnHome(wxCommandEvent&) {
    ShowTopicInternal("index", true);
}

// ============================================================================
// THEMING & PROJECT-LINKED SOUNDTRACK PREVIEW
// ============================================================================

void CuriositesDialog::ApplyIconColor() {
    if (!m_webView || !m_webViewReady) return;

    wxString hexColor = "#E3E3E3";
    if (wxConfigBase* cfg = wxConfigBase::Get()) {
        hexColor = cfg->Read("/Settings/IconColor", "#E3E3E3");
    }
    wxColour col(hexColor);
    if (!col.IsOk()) col.Set(227, 227, 227);
    wxString safeHex = col.GetAsString(wxC2S_HTML_SYNTAX);
    bool isDark = wxSystemSettings::GetAppearance().IsDark();

    wxString js = wxString::Format(
        "(function(){"
        "  document.documentElement.classList.toggle('light', %s);"
        "  var c='%s';"
        "  var svg=document.getElementById('cpal-icon-tint-svg');"
        "  if(!svg){"
        "    svg=document.createElementNS('http://www.w3.org/2000/svg','svg');"
        "    svg.id='cpal-icon-tint-svg';"
        "    svg.setAttribute('style','position:absolute;width:0;height:0;overflow:hidden;pointer-events:none;');"
        "    svg.innerHTML='<defs><filter id=\"cpal-icon-tint\" color-interpolation-filters=\"sRGB\">"
        "      <feFlood id=\"cpal-icon-flood\" flood-color=\"'+c+'\" result=\"flood\"/>"
        "      <feComposite in=\"flood\" in2=\"SourceAlpha\" operator=\"in\"/>"
        "    </filter></defs>';"
        "    document.body.appendChild(svg);"
        "  } else {"
        "    var f=document.getElementById('cpal-icon-flood');"
        "    if(f) f.setAttribute('flood-color',c);"
        "  }"
        "  var st=document.getElementById('cpal-icon-tint-style');"
        "  if(!st){"
        "    st=document.createElement('style');"
        "    st.id='cpal-icon-tint-style';"
        "    st.textContent='img.tb-icon{filter:url(#cpal-icon-tint) !important;}';"
        "    document.head.appendChild(st);"
        "  }"
        "})();",
        isDark ? "false" : "true",
        safeHex
    );

    m_webView->RunScript(js);
}

void CuriositesDialog::SetProjectEditRoot(const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    m_projectEditRoot = editRoot;
    m_cdrIssue = cdrIssue;
    std::transform(m_cdrIssue.begin(), m_cdrIssue.end(), m_cdrIssue.begin(), ::tolower);

    if (m_currentBaseTopic == "pages/soundtrack") {
        InjectAvailableMusic();
    }
}

void CuriositesDialog::InjectAvailableMusic() {
    if (!m_webView || !m_webViewReady) return;

    std::map<std::string, wxString> found;
    if (!m_projectEditRoot.empty() && fs::exists(m_projectEditRoot)) {
        std::vector<fs::path> roots = {
            m_projectEditRoot / "Exported-speech.res" / "music",
            m_projectEditRoot / "Exported-cdromek.res" / "music",
            m_projectEditRoot / "Edited" / "music"
        };

        for (const auto& musicRoot : roots) {
            if (!fs::exists(musicRoot) || !fs::is_directory(musicRoot)) continue;
            for (const auto& entry : fs::recursive_directory_iterator(musicRoot)) {
                if (!entry.is_regular_file()) continue;
                std::string ext = entry.path().extension().string();
                std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
                if (ext != ".wav" && ext != ".ogg") continue;

                fs::path rel = fs::relative(entry.path(), musicRoot);
                std::string parentDir = rel.parent_path().generic_string();
                std::transform(parentDir.begin(), parentDir.end(), parentDir.begin(), ::tolower);

                if (!m_cdrIssue.empty()) {
                    bool match = (parentDir == m_cdrIssue)
                        || (parentDir.empty() && m_cdrIssue == "14")
                        || (parentDir == "jingles" && (m_cdrIssue == "21" || m_cdrIssue == "26"));
                    if (!match) continue;
                }

                rel.replace_extension("");
                std::string key = rel.generic_string();
                std::transform(key.begin(), key.end(), key.begin(), ::tolower);
                found[key] = CuriosityPathToFileURL(entry.path());
            }
        }
    }

    wxString json = "{";
    bool first = true;
    for (const auto& [k, url] : found) {
        if (!first) json += ",";
        first = false;
        wxString escKey(k); escKey.Replace("\\", "\\\\"); escKey.Replace("\"", "\\\"");
        wxString escUrl(url); escUrl.Replace("\\", "\\\\"); escUrl.Replace("\"", "\\\"");
        json += "\"" + escKey + "\":\"" + escUrl + "\"";
    }
    json += "}";

    m_webView->RunScript("if(window.cpalApplyMusicMap) window.cpalApplyMusicMap(" + json + ");");
}

void CuriositesDialog::HideLoadingOverlay() {
    if (!m_loadingPanel || !m_loadingPanel->IsShown()) return;
    m_loadingPanel->Hide();
    if (m_webView) {
        m_webView->Show(true);
        if (WP_WebViewHost) WP_WebViewHost->Layout();
        Layout();
        m_webView->SendSizeEvent();
        m_webView->Refresh();
    }
}