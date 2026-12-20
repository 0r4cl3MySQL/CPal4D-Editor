#include "Help.h"
#include <wx/config.h>
#include <wx/stattext.h>
#include <filesystem>
#ifdef __WXMSW__
#include <windows.h>
#endif

namespace fs = std::filesystem;

static wxString PathToFileURL(const fs::path& p) {
    wxString s(fs::absolute(p).generic_wstring());
    s.Replace(" ", "%20");
    return "file:///" + s;
}

static std::string ExtractFileStem(const std::string& topicId) {
    std::string base = topicId;
    size_t hashPos = base.find('#');
    if (hashPos != std::string::npos) base = base.substr(0, hashPos);
    size_t slashPos = base.find_last_of("/\\");
    if (slashPos != std::string::npos) base = base.substr(slashPos + 1);
    return base;
}

HelpDialog::HelpDialog(wxWindow* parent)
    : DG_Help(parent, wxID_DGHELP, _("Nápověda - CPal4D Editor"), wxDefaultPosition, wxSize(1020, 700),
        wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER | wxMAXIMIZE_BOX | wxMINIMIZE_BOX)
{
    m_webViewReady = !wxWebView::IsBackendAvailable(wxWebViewBackendEdge);

    InitTopics();

    ChC_CategoriesFilter->Clear();
    ChC_CategoriesFilter->Append(_("Všechny kategorie"));
    ChC_CategoriesFilter->Append(_("Úvod & Zkratky"));
    ChC_CategoriesFilter->Append(_("Editory formátů"));
    ChC_CategoriesFilter->Append(_("Editory miniher"));
    ChC_CategoriesFilter->Append(_("Menu & Gratulace"));
    ChC_CategoriesFilter->Append(_("Nástroje & Technické"));
    ChC_CategoriesFilter->SetSelection(0);

    TrCtrl_HelpTree->Bind(wxEVT_TREE_SEL_CHANGED, &HelpDialog::OnTreeSelected, this);
    SrcCtrl_HelpSearch->Bind(wxEVT_TEXT, &HelpDialog::OnSearchChanged, this);
    SrcCtrl_HelpSearch->Bind(wxEVT_SEARCHCTRL_CANCEL_BTN, [this](wxCommandEvent&) {
        SrcCtrl_HelpSearch->Clear();
        RebuildTree("", ChC_CategoriesFilter->GetStringSelection());
        });
    ChC_CategoriesFilter->Bind(wxEVT_CHOICE, &HelpDialog::OnCategoryChanged, this);
    Btn_HelpBack->Bind(wxEVT_BUTTON, &HelpDialog::OnBack, this);
    Btn_HelpForward->Bind(wxEVT_BUTTON, &HelpDialog::OnForward, this);
    Btn_HelpHome->Bind(wxEVT_BUTTON, &HelpDialog::OnHome, this);

    if (HtmlW_Help) {
        if (!m_webViewReady) {
            if (wxSizer* hostSizer = HtmlW_Help->GetContainingSizer()) {
                m_loadingPanel = new wxPanel(WP_MainPanel, wxID_ANY);
                auto* loadSizer = new wxBoxSizer(wxVERTICAL);
                loadSizer->AddStretchSpacer(1);

                auto* lblTitle = new wxStaticText(m_loadingPanel, wxID_ANY, L"Inicializace nápovědy...");
                lblTitle->SetFont(wxFont(12, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
                loadSizer->Add(lblTitle, 0, wxALIGN_CENTER_HORIZONTAL | wxBOTTOM, 6);

                auto* lblSub = new wxStaticText(m_loadingPanel, wxID_ANY, L"Načítání prohlížeče a dokumentace, prosím vyčkejte...");
                lblSub->SetForegroundColour(wxColour(150, 150, 155));
                loadSizer->Add(lblSub, 0, wxALIGN_CENTER_HORIZONTAL);

                loadSizer->AddStretchSpacer(1);
                m_loadingPanel->SetSizer(loadSizer);

                hostSizer->Add(m_loadingPanel, 1, wxEXPAND | wxALL, 5);
                HtmlW_Help->Hide();
                WP_MainPanel->Layout();
            }
        }

        HtmlW_Help->Bind(wxEVT_WEBVIEW_CREATED, [this](wxWebViewEvent& e) {
            m_webViewReady = true;
            if (cb_OnReady) {
                auto cb = std::move(cb_OnReady);
                cb_OnReady = nullptr;
                cb();
            }
            if (!m_pendingTopic.empty()) {
                std::string topic = m_pendingTopic;
                m_pendingTopic.clear();
                ShowTopicInternal(topic, false);
            }
            e.Skip();
            });
        
        HtmlW_Help->Bind(wxEVT_WEBVIEW_LOADED, [this](wxWebViewEvent& e) {
            ApplyIconColor();
            HideLoadingOverlay();
            e.Skip();
            });

        HtmlW_Help->Bind(wxEVT_WEBVIEW_NAVIGATING, [this](wxWebViewEvent& e) {
            wxString url = e.GetURL();
            if (url.StartsWith("http://") || url.StartsWith("https://")) {
                wxLaunchDefaultBrowser(url);
                e.Veto();
                return;
            }
            if (url.StartsWith("file:///")) {
                wxString helpRoot = PathToFileURL(fs::path("resource/help")) + "/";
                if (url.Lower().StartsWith(helpRoot.Lower())) {
                    wxString rel = url.Mid(helpRoot.Length());
                    wxString anchor;
                    int hashIdx = rel.Find('#');
                    if (hashIdx != wxNOT_FOUND) {
                        anchor = rel.Mid(hashIdx);
                        rel = rel.Left(hashIdx);
                    }
                    if (rel.Lower().EndsWith(".html")) {
                        if (anchor == "#all") anchor.Clear();
                        std::string stem = ExtractFileStem(rel.Left(rel.Length() - 5).Lower().ToStdString());

                        std::string matchedId = stem;
                        for (const auto& t : m_topics) {
                            if (ExtractFileStem(t.id) == stem) {
                                matchedId = t.id;
                                break;
                            }
                        }

                        std::string targetTopic = matchedId + anchor.ToStdString();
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

    // Hide rather than destroy so F1 reopens immediately
    Bind(wxEVT_CLOSE_WINDOW, [this](wxCloseEvent&) { Hide(); });

    Bind(wxEVT_ICONIZE, [this](wxIconizeEvent& e) {
        e.Skip();
        if (!e.IsIconized()) {
            CallAfter([this]() {
                if (WP_MainPanel) WP_MainPanel->Layout();
                Layout();
                if (HtmlW_Help) {
                    HtmlW_Help->Show(true);
                    HtmlW_Help->SendSizeEvent();
                    HtmlW_Help->Refresh();
                }
                });
        }
        });

    RebuildTree("", _("Všechny kategorie"));
}

void HelpDialog::InitTopics() {
    m_topics = {
        // Úvod & Zkratky
        { "index",            L"Úvod & Zkratky",       L"Úvod & Rychlý start",         L"start uvod projekt rozbalit zabalit pracovni plocha strom vlastnosti historie content browser cpal2d cdromek strasidelny hrad" },
        { "shortcuts_global", L"Úvod & Zkratky",       L"Globální zkratky & CB",       L"zkratky klavesy ovladani f1 f3 f4 f5 f10 f11 f12 ctrl shift alt content browser folder view slozky recent posledni projekty" },
        { "welcome",          L"Úvod & Zkratky",       L"Úvodní obrazovka & Lišty",   L"bootscreen splash welcome vitejte menu toolbar lista posledni recent projekty webscore f9" },
        { "new_project",      L"Úvod & Zkratky",       L"Nový projekt & Složky",       L"novy projekt slozky backup edit edited final cp4db databaze patch videos integrita mini4l cdromek" },
        { "settings",         L"Úvod & Zkratky",       L"Nastavení aplikace",          L"nastaveni motiv vzhled tmavy svetly barva ikon autosave cesty slozky audio flac wav ogg mp3 katalog her games cp4gl" },
        { "history",          L"Úvod & Zkratky",       L"Historie (Undo / Redo)",      L"historie history undo redo ctrl+z ctrl+y f11 krok zpet vpred cestovani casem filtr moduly pocatecni stav" },

        // Editory formátů
        { "editors/rom",      L"Editory formátů",      L"ROM Editor (Scéna)",          L"rom scena vrstvy kamera" },
        { "editors/gfx",      L"Editory formátů",      L"GFX Editor (Grafika)",        L"gfx vrstvy select posun offset marquee vyber magic wand kouzelna hulka brush stetec eraser guma healing retus clone razitko eyedropper kapatko flood fill plechovka free transform skew png paleta mrizka pravitka" },
        { "editors/spr",      L"Editory formátů",      L"SPR Editor (Sprity)",         L"spr sprite z-order paralaxa viditelnost pivot gfx content browser vrstvy id" },
        { "editors/pth",      L"Editory formátů",      L"PTH Editor (Cesty)",          L"pth polygon linka cesta no-go dira matice propojeni autobind automaticke scale meritko dummy myspulin walkmesh" },
        { "editors/flt",      L"Editory formátů",      L"FLT Editor (Filtry)",         L"flt filtr barva svetlo stin gradient prolnuti horizontalni vertikalni radialni kapatko dummy" },
        { "editors/cbx",      L"Editory formátů",      L"CBX Editor (Kolize)",         L"cbx kolize polygon hitbox hotspot true id flag klikaci zona mrizka snap" },
        { "editors/lay",      L"Editory formátů",      L"LAY Editor (Paralaxa)",       L"lay paralaxa 3d kamera vrstva z-order threshold scalex scaley posun hloubka sprity auto-ochrana" },
        { "editors/ans",      L"Editory formátů",      L"ANS Editor (Kanály)",         L"ans answerer odpovedi kanal titulky pozice stereo pan zvuk node graph pid font comment" },
        { "editors/ani",      L"Editory formátů",      L"ANI Editor (Animace)",        L"ani animace snimek casova osa timeline play pause single bulk edit hromadne chnk trvani ms z-order pivot gfx" },
        { "editors/pa",       L"Editory formátů",      L"PA Editor (Postavy)",         L"pa paction postava chuze animace skupiny casova osa timeline single bulk edit delay event kroky z-offset" },
        { "editors/tlk",      L"Editory formátů",      L"TLK Editor (Dialogy)",        L"tlk talk dialog cutscena uzel rozhovor dabing txf gid rozcestnik typ a b c bitmask" },
        { "editors/txf",      L"Editory formátů",      L"TXF Editor (Texty)",          L"txf texty preklad titulky dabing v22 v42 utf16 cp1250 vyhledavani search poedit pa byte anim trigger" },
        { "editors/gid",      L"Editory formátů",      L"GID Editor (Global ID)",      L"gid global id postava typ dabing txf tlk node graph casti extra priznak prirazeni" },
        { "editors/fti",      L"Editory formátů",      L"FTI Editor (Fonty)",          L"fti font pismo logfont vyska vaha tucnost kurziva charset easteurope diakritika nahled pid" },
        { "editors/pid",      L"Editory formátů",      L"PID Editor (Postavy)",        L"pid persons postava barva rgb titulky font fti profil verze 1.0 1.1 nahled" },
        { "editors/def",      L"Editory formátů",      L"DEF Editor (Lip-Sync / Ústa)", L"def mouthfile usta lip sync mluveni emoce hlasky pmbaeio normalni vesely nastvany prekvapeny smutny pa ani gfx nahled" },
        { "editors/mnu",      L"Editory formátů",      L"MNU Editor (Menu / Hitboxy)", L"mnu menu options nastaveni hitbox tlacitko posuvnik hudba zvuk dabing free transform mrizka abc krizek x" },
        { "editors/dsk",      L"Editory formátů",      L"DSK Editor (Desktop / UI)",   L"dsk desktop ui inventar lista zony hitbox 640x480 free transform mrizka barvy varovani sebrani predmetu" },
        { "editors/itm",      L"Editory formátů",      L"ITM Editor (Předměty)",       L"itm items predmety inventar ikona gfx kurzor crs cursors.crs akce node graph nahled" },
        { "editors/crs",      L"Editory formátů",      L"CRS Editor (Kurzory)",        L"crs cursors kurzor mys sipka animace ani gfx itm frame nahled pauza" },
        { "editors/cin",      L"Editory formátů",      L"CIN Editor (Boot konfigurace)", L"cin boot konfigurace engine rozliseni bpp zvuk frekvence kanaly registry titulek okna zavislosti" },
        { "editors/ini",      L"Editory formátů",      L"INI Editor (Konfigurace)",    L"ini config konfigurace minihry sekce klic hodnota textovy editor vyhledavani search node graph varovani" },
        { "editors/lev",      L"Editory formátů",      L"LEV Editor (Flappy úrovně)",  L"lev level flappy bludiste zdi walls.gfx entity houba koule zaba slepice medaile cdromek.ini stetec guma plechovka obdelnik kapatko" },
        { "editors/audio",    L"Editory formátů",      L"Zvukový editor (WAV / OGG / MP3)", L"zvuk audio waveform wav ogg mp3 flac dabing hudba spektrogram fft fade in out ticho strih export nastaveni" },
        { "editors/video",    L"Editory formátů",      L"Video Editor (AVI / MP4)",    L"video avi mp4 smk nle strih timeline ziletka razor trim rollcut fade prechod barveni color grading fx efekt media pool export ffmpeg" },

        // Editory miniher
        { "minigames/mga0",       L"Editory miniher",  L"MiniGameAssembly0 (Pacman / Houbař)", L"mga0 pacman houbar bludiste minihra level line ontop houby potvory teleport ontop_data2 medaile hudba cdromek.ini" },
        { "minigames/mga1",       L"Editory miniher",  L"MiniGameAssembly1 (Pinďa & Platfus)", L"mga1 spinda splasenej pinda platfus plosiny blud.rom blud.ini blud2.ini spinda2 spinda3 platfus2 platfus3 cdr 18 19 24 26 34 42 klice zamky potvory cesty way trasa medaile" },
        { "minigames/mga2",       L"Editory miniher",  L"MiniGameAssembly2 (BomberGirl)", L"mga2 bomber bombergirl blud.rom blud3.ini bomber2 bomber3 cdr 20 28 40 bomby stromy electron bonus extra zivot potvory klice zamky medaile" },
        { "minigames/mga3",       L"Editory miniher",  L"MiniGameAssembly3 (Laser, Soko, Worm)", L"mga3 laser lasermania soko skladnik sokoban worm housenka snake blud.rom cdr 20 21 24 30 32 38 42 zrcadlo tlacitko dvere and vazby 800x600 medaile" },
        { "minigames/atomix",     L"Editory miniher",  L"Atomix (Atomix)",           L"atomix atomy molekula atomix.rom atomix_test atomix.ini atomix2 atomix3 cdr 17 28 36 mname txf matice reseni mol00 vazby medaile" },
        { "minigames/loco",       L"Editory miniher",  L"Loco (Vláček)",               L"loco vlacek koleje posuvne 12x10 loco.rom loco.ini loco2 cdr 16 22 36 casovy limit prazdne pole 00 medaile" },
        { "minigames/ugh",        L"Editory miniher",  L"UGH (Ponorka)",               L"ugh ponorka jeskyne bubliny bs_num bs_delta vztlak barva pozadi skal bobik fifinka pinda ugh.rom cdr 19 22 36 transports medaile" },
        { "minigames/boulder",    L"Editory miniher",  L"Boulder (Bublanina)",         L"boulder bublanina boulder.rom boulder.ini cdr 40 32x24 diamanty numdiamonds hrdina hero pozadi scroll" },
        { "minigames/arkanoid",   L"Editory miniher",  L"Ark (Arkanoid)",              L"arkanoid ark ark.rom ark.ini ark2 cdr 28 38 cihly brick micek ball uhel odraz bonusy zivoty medaile" },
        { "minigames/quixy",      L"Editory miniher",  L"Quixy (Kaňky)",               L"quixy kanky qix quixy.rom quixy.ini cdr 15 18 30 bloky blockbox tofill pozadi nepratele creat1 creat2 bonusy hiscore textid txf medaile" },
        { "minigames/astro",      L"Editory miniher",  L"Astro (Astero)",           L"astro asteroidy meteorit ufo astro.rom astro.ini cdr 17 21 30 34 zivoty zraneni body agresivita medaile" },
        { "minigames/xquest",     L"Editory miniher",  L"xQuest (Vesmírná cesta)",     L"xquest vesmirna cesta xquest.rom xquest.ini cdr 30 40 gemy miny smartbomb nepratele objekty rychlost kadence medaile" },
        { "minigames/tapper",     L"Editory miniher",  L"Tapper (Hladovci)",           L"tapper hladovci tapper.rom tapper.ini cdr 36 stoly tl_tables pozadi npc barva tint rychlost medaile" },
        { "minigames/quickmania", L"Editory miniher",  L"Quickmania (Banditi)",        L"quickmania banditi banditti q1.rom inter.rom quickmania.ini cdr 21 32 snek animace bonusy body qbonus medaile" },
        { "minigames/exe_games",  L"Editory miniher",  L"EXE Minihry (Galao, Xixit...)",L"exe galao raketky logo keykill pisar memorize pamatovak checkers dama mala dama xixit kapky pisk piskvorky atomica cdromek.ini medaile hiscore" },
        { "minigames/math",       L"Editory miniher",  L"Math (Matematika)",           L"math matematika math.rom cdr 16 36 priklady rovnice ex1 vysledek 20 rychly vypocet parser scitani odcitani nasobeni deleni cdromek.ini medaile" },
        { "minigames/poems",      L"Editory miniher",  L"Poems (Básničky)",            L"poems basnicky poems.rom cdr 19 28 38 vers rym slova words rusivy text texts.txf cdromek.ini medaile" },
        { "minigames/zemepis",    L"Editory miniher",  L"Zeměpis (Mapy)",              L"zemepis mapy zemepis.rom cdr 32 34 40 geoparts geo_ gfxfrejm body souradnice texts.txf cdromek.ini medaile" },
        { "minigames/omal",       L"Editory miniher",  L"Omalovánky (Omal)",           L"omal omalovanky omal.rom cdr 16 18 30 42 barvy paleta segmenty kapatko picgfx cdromek.ini medaile" },
        { "minigames/ksichty",    L"Editory miniher",  L"Ksichty / Xichty",            L"ksichty xichty ksichty.rom cdr 14 16 18 24 34 42 oblicej hlava nos oci usta usi vlasy vousy bryle startgfx numgfx defsprites gfxfname cdromek.ini medaile" },
        { "minigames/pexeso",     L"Editory miniher",  L"Pexeso & MiniPexeso",         L"pexeso mpexeso minipexeso pexeso.rom cdr 14 15 17 19 24 28 34 38 6x6 4x4 pary gfx_odd gfx_even pexsound zvukove cdromek.ini medaile" },
        { "minigames/puzzle",     L"Editory miniher",  L"Puzzle / Skládačka",          L"puzzle skladacka puzzle.rom cdr 14 15 16 17 18 19 20 21 22 24 26 28 30 32 34 36 38 40 42 rezy dilky box1 26 generator pravitka picgfx video cdromek.ini" },
        { "minigames/puzzle2",    L"Editory miniher",  L"Puzzle 2 (Puzzle)",           L"puzzle2 puzzle_2 puzzle2.rom cdr 26 28 30 32 34 36 38 40 42 tvarovane dilky spr gfx_first gfx_num screen video cdromek.ini" },
        { "minigames/puzzle3d",   L"Editory miniher",  L"Puzzle 3D",                   L"puzzle3d puzzle_3d puzzle3d.rom cdr 26 36 3x3x3 27 sloty pilir 4 13 22 swap kamera q r patra sequence gfxfile video cdromek.ini" },
        { "minigames/krizovka",   L"Editory miniher",  L"Křížovka (Skrytá - CDR 42)",  L"krizovka kriz1 kriz2 kriz3 kriz4 krizovka.rom cdr 42 ro skryta nedokoncena kn4 mainmenu tajenka bobik pinda fifinka myspulin hudebni nastroje icons42 texts.txf place cdromek.ini medaile" },
        { "minigames/english",    L"Editory miniher",  L"English (Angličtina)",        L"english anglictina vyuka zkouseni exam_typ slovicka months verbs cbx ans ds texts.txf cdromek.ini cdr 14 15 16 17 18 19 20 21 22 24 26 28 30 32 34 36 38 40 42 medaile" },

        // Menu & Gratulace
        { "minigames/mainmenu",   L"Menu & Gratulace", L"MainMenu (Hlavní menu)",      L"mainmenu menu hlavni mainmenu.rom cdr 14 15 16 ikony icons.gfx mbox.gfx mrizka 100 50 textid texts.txf rozcestnik cdromek.ini" },
        { "minigames/mainmenu2",  L"Menu & Gratulace", L"MainMenu 2 (Nové menu)",      L"mainmenu2 menu hlavni mainmenu2.rom type=1 cdr 17 18 19 20 21 22 24 26 28 30 32 34 36 38 40 42 ro kniha kuchyn laborator skrin kn ku la sk titleid textid choose texts.txf cdromek.ini" },
        { "minigames/gratulace",  L"Menu & Gratulace", L"Gratulace (Medaile & Sloupce)", L"gratulace sin slavy medaile sloupce col1 gratulace.rom icons.gfx mbox.gfx diplom cdromek.ini" },

        // Nástroje & Technické
        { "raw_viewer",           L"Nástroje & Technické", L"RAW / Hex Prohlížeč",     L"raw hex padding offset" },
        { "save_editor",          L"Nástroje & Technické", L"Editor uložených pozic",  L"save registr crc32 zaloha cp4gl convert" },
        { "ini_tricks",           L"Nástroje & Technické", L"In-Game Level Editor (INI)",  L"ini xsekce xku bomber level editor" }
    };
}

void HelpDialog::RebuildTree(const wxString& searchFilter, const wxString& catFilter) {
    m_suppressTreeEvent = true;
    TrCtrl_HelpTree->Freeze();
    TrCtrl_HelpTree->DeleteAllItems();
    m_treeToTopic.clear();
    m_topicToTree.clear();

    wxTreeItemId root = TrCtrl_HelpTree->AddRoot(L"CPal4D Nápověda");
    std::map<wxString, wxTreeItemId> catNodes;
    wxString query = searchFilter.Lower();
    bool filterCat = (catFilter != _("Všechny kategorie") && !catFilter.IsEmpty());

    for (const auto& t : m_topics) {
        if (filterCat && t.category != catFilter) continue;

        std::vector<std::pair<const char*, wxString>> subs;
        if (t.id == "index") {
            subs = { { "#uvod", L"Úvod" },{ "#rychly-start", L"Rychlý start" },{ "#plocha", L"Pracovní plocha" },{ "#zkratky", L"Zkratky" } };
        }
        else if (t.id == "welcome") {
            subs = { { "#boot", L"Spuštění & Úvodní obrazovka" },{ "#recents", L"Poslední projekty" },{ "#menubar", L"Hlavní menu" },{ "#menu-soubor", L"Menu: Soubor" },{ "#menu-upravit", L"Menu: Upravit" },{ "#menu-nastroje", L"Menu: Nástroje" },{ "#menu-nastaveni", L"Menu: Nastavení" },{ "#menu-napoveda", L"Menu: Nápověda" },{ "#toolbar", L"Hlavní lišta nástrojů" },{ "#statusbar", L"Stavový řádek" } };
        }
        else if (t.id == "shortcuts_global") {
            subs = { { "#global", L"Globální & Projekty" },{ "#content-browser", L"Content Browser & Složky" },{ "#universal", L"Společné pro editory" },{ "#editors", L"Editory formátů" },{ "#minigames", L"Editory miniher" },{ "#media-raw", L"Audio, Video & RAW" } };
        }
        else if (t.id == "new_project") {
            subs = { { "#dialog", L"Dialog Nový projekt" },{ "#folders", L"Struktura složek" },{ "#workflow", L"Rozbalení, Úpravy & Balení" },{ "#loading", L"Otevření & Kontrola integrity" },{ "#settings-link", L"Vazba na Nastavení" } };
        }
        else if (t.id == "settings") {
            subs = { { "#obecne", L"Obecné" },{ "#ukladani", L"Ukládání" },{ "#cesty", L"Cesty" },{ "#audio", L"Audio" },{ "#katalog", L"Katalog her" },{ "#ovladani", L"Tlačítka okna" } };
        }
        else if (t.id == "history") {
            subs = { { "#overview", L"Jak Historie funguje & Kdy se maže" },{ "#columns-states", L"Sloupce tabulky & Barevné stavy" },{ "#time-travel", L"Cestování časem & Větvení historie" },{ "#module-filter", L"Filtr historie podle modulu" },{ "#shortcuts", L"Zkratky & Ovládání" } };
        }
        else if (t.id == "save_editor") {
            subs = { { "#overview", L"Přehled & Ovládání" },{ "#editing", L"Úprava dat & RAW Hex" },{ "#add-key", L"Přidat hru / klíč" },{ "#registry", L"Co mění v registrech & Žebříčky" },{ "#convert", L"Převod formátu" } };
        }
        else if (t.id == "raw_viewer") {
            subs = { { "#open-close", L"Otevření, Zdroj dat & Zavření" },{ "#controls", L"Lišta, Zkratky & Myš" },{ "#views", L"Režimy zobrazení & Composition Bar" },{ "#properties", L"Pravý panel & Lazy Loading" },{ "#formats", L"Podporované formáty (22)" },{ "#debugging", L"Využití pro ladění" } };
        }
        else if (t.id == "ini_tricks") {
            subs = { { "#unlock", L"Odemknutí v INI souboru" },{ "#layers", L"Editační vrstvy (edit=1..4)" },{ "#in-level", L"Prostředí editoru v levelu" },{ "#controls", L"Ovládání & Zkratky" },{ "#saving", L"Ukládání (F4) & Složky" } };
        }
        else if (t.id == "editors/rom") {
            subs = { { "#overview", L"Co to je & Legenda čar" },{ "#toolbar", L"Lišta nástrojů" },{ "#properties", L"Panel Vlastnosti & CB" },{ "#tools", L"Panel Nástroje & Minihry" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#file", L"Binární struktura (.rom)" },{ "#game", L"Co mění ve hře" } };
        }
        else if (t.id == "editors/gfx") {
            subs = { { "#overview", L"Co to je & Plátno" },{ "#toolbar", L"Lišta nástrojů" },{ "#layers", L"Vrstvy, Paleta & Mřížka" },{ "#tools", L"Nástroje & Panel nastavení" },{ "#cb", L"Content Browser & PNG" },{ "#properties", L"Panel Vlastnosti" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#file", L"Binární struktura (.gfx)" },{ "#game", L"Co mění ve hře" } };
        }
        else if (t.id == "editors/pth") {
            subs = { { "#overview", L"Co to je & Plátno" },{ "#toolbar", L"Lišta nástrojů" },{ "#draw-polygon", L"Tvorba Polygonu" },{ "#draw-line", L"Tvorba Linky" },{ "#draw-hole", L"Tvorba NO-GO díry" },{ "#binding", L"Propojování cest (Auto-Bind & Matice)" },{ "#scaling", L"Měřítko postavy & Dummy Tester" },{ "#properties", L"Panel Vlastnosti" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#file", L"Binární struktura (.pth)" },{ "#game", L"Co mění ve hře" } };
        }
        else if (t.id == "editors/spr") {
            subs = { { "#overview", L"Co to je & Plátno" },{ "#toolbar", L"Lišta nástrojů" },{ "#tools", L"Panel Nástroje, Z-Order & Viditelnost" },{ "#add-sprite", L"Vkládání nového spritu" },{ "#gfx-link", L"Propojení s GFX & Content Browser" },{ "#properties", L"Panel Vlastnosti" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#file", L"Binární struktura (.spr)" },{ "#game", L"Co mění ve hře" } };
        }
        else if (t.id == "editors/flt") {
            subs = { { "#overview", L"Co to je & Plátno" },{ "#toolbar", L"Lišta nástrojů" },{ "#drawing", L"Tvorba & Úprava filtru" },{ "#blend-modes", L"Režimy prolnutí (0–3)" },{ "#colors", L"Barvy, Násobič světla & Kapátko" },{ "#dummy", L"Dummy Tester & Cesty" },{ "#properties", L"Panel Vlastnosti" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#file", L"Binární struktura (.flt)" },{ "#game", L"Co mění ve hře" } };
        }
        else if (t.id == "editors/cbx") {
            subs = { { "#overview", L"Co to je & Plátno" },{ "#toolbar", L"Lišta nástrojů" },{ "#editing", L"Úprava & Tvorba kolizí" },{ "#id-flag", L"ID kolize, Flag & Nové boxy" },{ "#panels", L"Panel Nástroje & Vlastnosti" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#file", L"Binární struktura (.cbx)" },{ "#game", L"Co mění ve hře" } };
        }
        else if (t.id == "editors/lay") {
            subs = { { "#overview", L"Co to je & Plátno" },{ "#toolbar", L"Lišta nástrojů" },{ "#parallax", L"Jak funguje paralaxa" },{ "#editing", L"Tvorba, Úprava & Test kamery" },{ "#panels", L"Nástroje, CB & Vlastnosti" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#file", L"Binární struktura (.lay)" },{ "#game", L"Co mění ve hře" } };
        }
        else if (t.id == "editors/ans") {
            subs = { { "#overview", L"Co to je & Vizuální režim" },{ "#toolbar", L"Lišta nástrojů" },{ "#editing", L"Úprava pozice & Stereo Pan" },{ "#node-graph", L"Režim Node Graph (Ctrl+M)" },{ "#panels", L"Panel Nástroje & Vlastnosti" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#file", L"Binární struktura (.ans)" },{ "#game", L"Co mění ve hře" } };
        }
        else if (t.id == "editors/ani") {
            subs = { { "#overview", L"Co to je & Časová osa" },{ "#toolbar", L"Lišta nástrojů" },{ "#editing", L"Úprava snímků (Single & Bulk)" },{ "#cb-properties", L"Content Browser & Vlastnosti" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#file", L"Binární struktura (.ani)" },{ "#game", L"Co mění ve hře" } };
        }
        else if (t.id == "editors/pa") {
            subs = { { "#overview", L"Co to je & Časová osa" },{ "#toolbar", L"Lišta nástrojů" },{ "#editing", L"Úprava snímků (Single & Bulk)" },{ "#cb-properties", L"Content Browser & Vlastnosti" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#file", L"Binární struktura (.pa)" },{ "#game", L"Co mění ve hře" } };
        }
        else if (t.id == "editors/tlk") {
            subs = { { "#overview", L"Co to je & Uzlový graf" },{ "#toolbar", L"Lišta nástrojů" },{ "#dialog", L"Dialog Přidat / Upravit uzel" },{ "#bitmask", L"Stavový Bitmask" },{ "#audio-wires", L"Dabing, Graf & Vlastnosti" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#file", L"Binární struktura (.tlk)" },{ "#game", L"Co mění ve hře" } };
        }
        else if (t.id == "editors/txf") {
            subs = { { "#overview", L"Co to je & Propojení" },{ "#v22-vs-v42", L"Rozdíl V22 vs. V42" },{ "#toolbar", L"Lišta nástrojů" },{ "#translating", L"Překlad, Nové ID & Vyhledávání" },{ "#properties", L"Panel Vlastnosti" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#file", L"Binární struktura (.txf)" },{ "#game", L"Co mění ve hře" } };
        }
        else if (t.id == "editors/gid") {
            subs = { { "#overview", L"Co to je & Rozdělené plátno" },{ "#toolbar", L"Lišta nástrojů" },{ "#editing", L"Úprava & Přidání GID záznamu" },{ "#graph-properties", L"Node Graph & Panel Vlastnosti" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#file", L"Binární struktura (.gid)" },{ "#game", L"Co mění ve hře" } };
        }
        else if (t.id == "editors/fti") {
            subs = { { "#overview", L"Co to je & Rozdělené plátno" },{ "#toolbar", L"Lišta nástrojů" },{ "#editing", L"Úprava & Přidání fontu" },{ "#properties", L"Panel Vlastnosti" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#file", L"Binární struktura (.fti)" },{ "#game", L"Co mění ve hře" } };
        }
        else if (t.id == "editors/pid") {
            subs = { { "#overview", L"Co to je & Tabulka postav" },{ "#toolbar", L"Lišta nástrojů" },{ "#editing", L"Úprava & Přidání postavy" },{ "#properties", L"Panel Vlastnosti" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#file", L"Binární struktura (.pid)" },{ "#game", L"Co mění ve hře" } };
        }
        else if (t.id == "editors/def") {
            subs = { { "#overview", L"Co to je & Blueprint graf" },{ "#toolbar", L"Lišta nástrojů" },{ "#dialog", L"Dialog Přidat / Upravit záznam" },{ "#phonemes", L"Hlásky (PMBAEIO) & Náhledy" },{ "#properties", L"Panel Vlastnosti" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#file", L"Binární struktura (.def)" },{ "#game", L"Co mění ve hře" } };
        }
        else if (t.id == "editors/mnu") {
            subs = { { "#overview", L"Co to je & Plátno" },{ "#toolbar", L"Lišta nástrojů" },{ "#editing", L"Úprava, Free Transform & Oprava „ABC“" },{ "#tools-properties", L"Záložka Nástroje, Vlastnosti & Obsah GFX" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#file", L"Binární struktura (.mnu)" },{ "#game", L"Co mění ve hře" } };
        }
        else if (t.id == "editors/dsk") {
            subs = { { "#overview", L"Co to je & 5 Zón plátna" },{ "#toolbar", L"Lišta nástrojů" },{ "#editing", L"Úprava zón, Free Transform & Varování" },{ "#tools-properties", L"Záložka Nástroje & Panel Vlastnosti" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#file", L"Binární struktura (.dsk)" },{ "#game", L"Co mění ve hře" } };
        }
        else if (t.id == "editors/itm") {
            subs = { { "#overview", L"Co to je & Propojení souborů" },{ "#toolbar", L"Lišta nástrojů" },{ "#dialog", L"Dialog Přidat / Upravit předmět" },{ "#graph-properties", L"Node Graph, Vlastnosti & Obsah GFX" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#file", L"Binární struktura (.itm)" },{ "#game", L"Co mění ve hře" } };
        }
        else if (t.id == "editors/crs") {
            subs = { { "#overview", L"Co to je & Propojení" },{ "#animations", L"Animované kurzory (ID 2–6)" },{ "#toolbar", L"Lišta nástrojů" },{ "#dialog", L"Dialog Přidat / Upravit kurzor" },{ "#preview-properties", L"Náhled, Vlastnosti & Obsah GFX" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#file", L"Binární struktura (.crs)" },{ "#game", L"Co mění ve hře" } };
        }
        else if (t.id == "editors/cin") {
            subs = { { "#overview", L"Co to je & Boot graf" },{ "#toolbar", L"Lišta nástrojů" },{ "#dialog", L"Dialog úpravy konfigurace" },{ "#properties", L"Panel Vlastnosti" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#file", L"Binární struktura (.cin)" },{ "#game", L"Co mění ve hře" } };
        }
        else if (t.id == "editors/ini") {
            subs = { { "#overview", L"Co to je & Textový editor" },{ "#toolbar", L"Lišta nástrojů" },{ "#editing-search", L"Editace, Varování & Vyhledávání" },{ "#node-graph", L"Režim Node Graph (Ctrl+M)" },{ "#properties", L"Panel Vlastnosti" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#file", L"Struktura souboru (.ini)" },{ "#game", L"Co mění ve hře" } };
        }
        else if (t.id == "editors/lev") {
            subs = { { "#overview", L"Co to je & Jak LEV otevřít" },{ "#toolbar", L"Lišta nástrojů" },{ "#tools-detail", L"Detailní průvodce všemi nástroji" },{ "#layers-panel", L"Záložka Nástroje (Vrstvy, Medaile, Hlavička)" },{ "#properties", L"Panel Vlastnosti (Tuning Mapy)" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#file", L"Binární struktura (.lev)" },{ "#game", L"Co mění ve hře" } };
        }
        else if (t.id == "editors/audio") {
            subs = { { "#overview", L"Co to je & Časová osa" },{ "#toolbar", L"Lišta nástrojů" },{ "#transport-zoom", L"Přehrávání, Scrubbing & Zoom" },{ "#editing-tools", L"Střih, Schránka, Ticho & Fade" },{ "#tracks-spectrogram", L"Vícestopý režim & FFT Spektrogram" },{ "#export-save", L"Ukládání, Export & Vazba na Nastavení" },{ "#properties", L"Panel Vlastnosti & Metadata" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#game", L"Co mění ve hře" } };
        }
        else if (t.id == "editors/video") {
            subs = { { "#overview", L"Co to je, Režimy & Limity zobrazení" },{ "#toolbar", L"Lišta nástrojů" },{ "#timeline", L"Časová osa: Střih, Trim, RollCut, Fade & In/Out" },{ "#media-pool", L"Media Pool (Hover-Scrub & Drag-and-Drop)" },{ "#tools-panel", L"Záložka Nástroje (Všech 7 sekcí & Zámky)" },{ "#properties", L"Panel Vlastnosti" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#export-save", L"Ukládání, Export & Co mění ve hře" } };
        }
        else if (t.id == "minigames/mga0") {
            subs = { { "#overview", L"Co to je & Kde se nachází" },{ "#how-to-enter", L"Jak editor spustit (z blud.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#level-management", L"Správa úrovně (Levely, Čas, Hudba, Medaile)" },{ "#layers-drawing", L"Vrstvy 1 & 2 (Podlaha, Zdi, OnTop)" },{ "#entities", L"Vrstva 3: Entity (Hráč & Potvory)" },{ "#teleports", L"Vrstva 4: Vazby Teleportů (ontop_data2)" },{ "#general-props", L"Sekce [general] & Parametry" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#save-game", L"Ukládání, Obnova & Co mění ve hře" } };
        }
        else if (t.id == "minigames/mga1") {
            subs = { { "#overview", L"Co to je & Rozdělení: Pinďa vs. Platfus" },{ "#how-to-enter", L"Jak editor spustit (z blud.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#level-management", L"Správa úrovně (Levely, Čas, Hudba, Medaile)" },{ "#layers-drawing", L"Vrstva 1: Podlaha, Zdi, Mosty & Plošiny" },{ "#entities", L"Vrstva 2: Entity (Hráč, Klíče, Zámky & Potvory)" },{ "#waypoints", L"Vrstva 3: Navigační cesty potvor (wayXX)" },{ "#general-props", L"Sekce [general] & Parametry" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#save-game", L"Ukládání, Validace & Co mění ve hře" } };
        }
        else if (t.id == "minigames/mga2") {
            subs = { { "#overview", L"Co to je & Kde se nachází" },{ "#how-to-enter", L"Jak editor spustit (z blud.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#level-management", L"Správa úrovně (Levely, Čas, Hudba, Medaile)" },{ "#layers-drawing", L"Vrstva 1 (Podlaha/Zdi) & Vrstva 2 (OnTop)" },{ "#entities", L"Vrstva 3: Entity (Hráč, Potvory, Klíče & Zámky)" },{ "#general-props", L"Konfigurace INI ([general] — 10 kategorií)" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#save-game", L"Ukládání, Obnova & Co mění ve hře" } };
        }
        else if (t.id == "minigames/mga3") {
            subs = { { "#overview", L"Co to je & Srovnání 3 miniher" },{ "#how-to-enter", L"Jak editor spustit (z blud.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#level-management", L"Správa úrovně (Společné)" },{ "#game-laser", L"Minihra 1: LaserMania (OnTop & Vazby)" },{ "#game-soko", L"Minihra 2: Skladník (OnTop, AND & Lasery)" },{ "#game-worm", L"Minihra 3: Housenka (Ovoce, Kytky & 800×600)" },{ "#entities", L"Vrstva 3: Entity (Start hráče)" },{ "#general-props", L"Konfigurace INI ([general] — 9 kategorií)" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#save-game", L"Ukládání, Obnova & Co mění ve hře" } };
        }
        else if (t.id == "minigames/atomix") {
            subs = { { "#overview", L"Co to je & Kde se nachází" },{ "#how-to-enter", L"Jak editor spustit (z Atomix/atomix.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#level-management", L"Správa úrovně, Text v TXF & Medaile" },{ "#layer1-map", L"Vrstva 1: Podlaha, Zdi & Auto-stíny" },{ "#layer2-atoms", L"Vrstva 2: Atomy, Text atomu & 23 typů" },{ "#layer3-matrix", L"Vrstva 3: Vazba molekul (L & Matice 4×9)" },{ "#general-props", L"Sekce [general] & Kalibrace textů" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#save-game", L"Ukládání, Validace & Co mění ve hře" } };
        }
        else if (t.id == "minigames/loco") {
            subs = { { "#overview", L"Co to je & Pravidlo volného pole (00)" },{ "#how-to-enter", L"Jak editor spustit (z loco/loco.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#level-management", L"Správa úrovně (Levely, Čas, Medaile)" },{ "#drawing-tiles", L"Kreslení & Přehled 15 dlaždic (01–15)" },{ "#general-props", L"Sekce [general] & Kalibrace mřížky" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#save-game", L"Ukládání, Validace & Co mění ve hře" } };
        }
        else if (t.id == "minigames/ugh") {
            subs = { { "#overview", L"Co to je & Rozdíly mezi vydáními" },{ "#how-to-enter", L"Jak editor spustit (z ugh/ugh.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#level-management", L"Správa úrovně, Kombinace barev & Medaile" },{ "#layer1-map", L"Vrstva 1: Podlaha, Skály & Pravidla jeskyní" },{ "#layer2-entities", L"Vrstva 2: Entity (Ponorka & Osoby perX)" },{ "#layer3-bubbles", L"Vrstva 3: Zóny bublin (bsXX)" },{ "#general-props", L"Sekce [general] & Parametry" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#save-game", L"Ukládání, Validace & Co mění ve hře" } };
        }
        else if (t.id == "minigames/boulder") {
            subs = { { "#overview", L"Co to je & Scrollovací pozadí" },{ "#how-to-enter", L"Jak editor spustit (z boulder/boulder.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#level-management", L"Správa úrovně (Levely & Časový limit)" },{ "#drawing-tiles", L"Kreslení, Dlaždice & Auto-diamanty" },{ "#hero-entity", L"Inspektor entit: Hrdina (ID 49)" },{ "#general-props", L"Parametry úrovně & Sekce [general]" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#save-game", L"Ukládání, Obnova & Co mění ve hře" } };
        }
        else if (t.id == "minigames/arkanoid") {
            subs = { { "#overview", L"Co to je & 2×2 mřížka cihel" },{ "#how-to-enter", L"Jak editor spustit (z ark/ark.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#level-management", L"Správa úrovně, Životy, GFX & Medaile" },{ "#page-bricks", L"Vrstva 1 & 2: Cihličky (brick0–10)" },{ "#page-physics", L"Vrstva 3: Míček, Raketa & Úhly odrazu" },{ "#page-bonuses", L"Vrstva 4: Bonusy (bonus0–7) & Bodování" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#save-game", L"Ukládání, Obnova & Co mění ve hře" } };
        }
        else if (t.id == "minigames/quixy") {
            subs = { { "#overview", L"Co to je & Zajímavost úrovně 13/14" },{ "#how-to-enter", L"Jak editor spustit (z quixy/quixy.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#level-management", L"Správa úrovně, HiScore, TXF & Medaile" },{ "#page-blocks", L"Vrstva 1: Bloky / Překážky (blockXbox)" },{ "#page-target", L"Vrstva 2: Cíl a Pozadí (tofill, back)" },{ "#page-enemies", L"Vrstva 3: Nepřátelé (creat1 & creat2)" },{ "#page-bonuses", L"Vrstva 4: Bonusy & [general]" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#save-game", L"Ukládání, Obnova & Co mění ve hře" } };
        }
        else if (t.id == "minigames/astro") {
            subs = { { "#overview", L"Co to je & Jak funguje" },{ "#how-to-enter", L"Jak editor spustit (z astro/astro.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#level-management", L"Správa úrovně & Medaile" },{ "#page-global", L"Vrstva 1: Globální pravidla" },{ "#page-meteors", L"Vrstva 2: Meteority a Bonus úrovně" },{ "#page-ufo", L"Vrstva 3: UFO (Výskyt & Agresivita)" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#save-game", L"Ukládání, Obnova & Co mění ve hře" } };
        }
        else if (t.id == "minigames/xquest") {
            subs = { { "#overview", L"Co to je & Jak funguje" },{ "#how-to-enter", L"Jak editor spustit (z xquest/xquest.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#level-management", L"Správa úrovně & Medaile" },{ "#page-level", L"Vrstva 0: Nastavení úrovní" },{ "#page-global", L"Vrstva 1: Globální pravidla" },{ "#page-player", L"Vrstva 2: Hráč (00)" },{ "#page-entities", L"Vrstva 3: Entity (01–04)" },{ "#page-powerups", L"Vrstva 4: PowerUps (05–08)" },{ "#page-enemies", L"Vrstva 5: Nepřátelé (09+)" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#save-game", L"Ukládání, Obnova & Co mění ve hře" } };
        }
        else if (t.id == "minigames/tapper") {
            subs = { { "#overview", L"Co to je & Jak funguje" },{ "#how-to-enter", L"Jak editor spustit (z tapper/tapper.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#level-management", L"Správa úrovně & Medaile" },{ "#page-levels", L"Vrstva 1: Úrovně (Pozadí, 4 Stoly & NPC)" },{ "#page-npc", L"Vrstva 2: NPC (GFX, Obarvení & Rychlost)" },{ "#general-props", L"Sekce [general] & Property Grid" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#save-game", L"Ukládání, Obnova & Co mění ve hře" } };
        }
        else if (t.id == "minigames/quickmania") {
            subs = { { "#overview", L"Co to je & Složka inter" },{ "#how-to-enter", L"Jak editor spustit (z banditti/l1/q1.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#level-management", L"Správa úrovně & Medaile" },{ "#page-levels", L"Vrstva 1: Úrovně (Nepřátelé & Čas)" },{ "#page-bonus", L"Vrstva 2: Bonusy ([bonus])" },{ "#page-points", L"Vrstva 3: Body ([points]) & [global]" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#save-game", L"Ukládání, Obnova & Co mění ve hře" } };
        }
        else if (t.id == "minigames/exe_games") {
            subs = { { "#overview", L"Jak fungují EXE minihry" },{ "#how-to-enter", L"Jak editor spustit (z ROM Editoru)" },{ "#toolbar", L"Lišta nástrojů & Společný panel" },{ "#game-galao", L"1. Galao (Raketky) + Skryté logo" },{ "#game-keykill", L"2. KeyKill (Písař)" },{ "#game-memorize", L"3. Memorize (Pamatovák)" },{ "#game-checkers", L"4. Checkers (Dáma & Malá Dáma)" },{ "#game-xixit", L"5. Xixit" },{ "#game-kapky", L"6. Kapky" },{ "#game-pisk", L"7. Piškvorky (Pisk) + Strategie" },{ "#game-atomica", L"8. Atomica" },{ "#shortcuts", L"Zkratky & Ukládání" } };
        }
        else if (t.id == "minigames/math") {
            subs = { { "#overview", L"Co to je & Limit výsledku 1–20" },{ "#how-to-enter", L"Jak editor spustit (z math/math.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#exercise-management", L"Správa příkladů & Medaile" },{ "#formula-editor", L"Editor příkladu, Parser & Rychlý výpočet" },{ "#all-combinations", L"Všech 512 platných kombinací (1–20)" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#save-game", L"Validace při uložení & Co mění ve hře" } };
        }
        else if (t.id == "minigames/poems") {
            subs = { { "#overview", L"Co to je & Systém 20 tlačítek" },{ "#how-to-enter", L"Jak editor spustit (z poems/poems.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#poem-management", L"Správa básniček & Medaile" },{ "#poem-answer", L"Básničky, Odpovědi & Rušivé texty" },{ "#txf-injection", L"Banka textů & Přidávání do TXF" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#save-game", L"Validace při uložení & Co mění ve hře" } };
        }
        else if (t.id == "minigames/zemepis") {
            subs = { { "#overview", L"Co to je & Struktura v cdromek.ini" },{ "#how-to-enter", L"Jak editor spustit (z zemepis/zemepis.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#map-management", L"Správa map (geo_X), GFX Frame & Medaile" },{ "#points-editor", L"Nastavení mapy: Body, Souřadnice & TXF" },{ "#shortcuts", L"Zkratky & Ovládání myší" },{ "#save-game", L"Ukládání, Obnova & Co mění ve hře" } };
        }
        else if (t.id == "minigames/omal") {
            subs = { { "#overview", L"Co to je & Jak fungují vrstvy obrázku" },{ "#how-to-enter", L"Jak editor spustit (z omal/omal.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#level-management", L"Správa obrázků (max. 3) & Medaile" },{ "#palette-segments", L"Zvuk, 14barevná paleta & Segmenty" },{ "#shortcuts", L"Zkratky & Ovládání myší" },{ "#save-game", L"Ukládání, Obnova & Co mění ve hře" } };
        }
        else if (t.id == "minigames/ksichty") {
            subs = { { "#overview", L"Co to je, Ksichty vs. Xichty & Leftover" },{ "#how-to-enter", L"Jak editor spustit (z ksichty/ksichty.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#level-management", L"Správa úrovně & Medaile" },{ "#face-parts", L"8 kategorií obličeje, GFX & Živý náhled" },{ "#shortcuts", L"Zkratky & Ovládání" },{ "#save-game", L"Ukládání, Obnova & Co mění ve hře" } };
        }
        else if (t.id == "minigames/pexeso") {
            subs = { { "#overview", L"Co to je & Typy pexes" },{ "#how-to-enter", L"Jak editor spustit (z pexeso/pexeso.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#variant-management", L"Správa variant, Typ mřížky & Medaile" },{ "#pairs-sound", L"Páry karet, Zvukové pexeso & Náhled" },{ "#shortcuts", L"Zkratky & Ovládání myší" },{ "#save-game", L"Ukládání, Obnova & Co mění ve hře" } };
        }
        else if (t.id == "minigames/puzzle") {
            subs = { { "#overview", L"Co to je, Puzzle vs. Skládačka & Limity" },{ "#how-to-enter", L"Jak editor spustit (z puzzle/puzzle.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#level-management", L"Správa úrovní (max. 3) & Reset řezů" },{ "#cutting-tools", L"Řezání, Posouvání hran & Chytré mazání" },{ "#auto-generator", L"Automatický generátor náhodných řezů" },{ "#shortcuts", L"Zkratky & Ovládání myší" },{ "#save-game", L"Ukládání, Obnova & Co mění ve hře" } };
        }
        else if (t.id == "minigames/puzzle2") {
            subs = { { "#overview", L"Co to je, Puzzle 2 vs. Skládačka & Data" },{ "#how-to-enter", L"Jak editor spustit (z puzzle2/puzzle2.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#level-management", L"Správa úrovní (max. 3)" },{ "#pieces-editor", L"Dílky, Content Browser & Parametry" },{ "#shortcuts", L"Zkratky & Ovládání myší" },{ "#save-game", L"Duální ukládání (INI + SPR) & Co mění ve hře" } };
        }
        else if (t.id == "minigames/puzzle3d") {
            subs = { { "#overview", L"Co to je, Falešné 3D & Uzamčený pilíř" },{ "#how-to-enter", L"Jak editor spustit (z puzzle3d/puzzle3d.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#level-management", L"Správa úrovní (max. 3)" },{ "#slots-camera", L"Kamera, Filtr pater, Sloty & CB" },{ "#shortcuts", L"Zkratky & Ovládání myší" },{ "#save-game", L"Validace při uložení & Co mění ve hře" } };
        }
        else if (t.id == "minigames/krizovka") {
            subs = { { "#overview", L"Co to je & Skrytá minihra (CDR-42)" },{ "#enable-in-ini", L"Jak Křížovku odemknout (INI diff)" },{ "#how-to-enter", L"Jak editor spustit (z krizovka/krizovka.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#level-management", L"Správa úrovní & Medaile" },{ "#words-editor", L"Tajenka, Slova, Protnutí & CB" },{ "#restore-guide", L"Zprovoznění 4 úrovní & 22 ikon" },{ "#shortcuts", L"Zkratky & Ovládání myší" },{ "#save-game", L"Duální ukládání (INI + TXF) & Ve hře" } };
        }
        else if (t.id == "minigames/english") {
            subs = { { "#overview", L"Co to je, Témata & 4 typy zkoušení" },{ "#learn-vs-exam", L"DŮLEŽITÉ: Výuka vs. Zkoušení (2 INI sekce)" },{ "#how-to-enter", L"Jak editor spustit (z english/*.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#level-management", L"Správa úrovně (Typ hry & Medaile)" },{ "#items-editor", L"Slovíčka, TXF & Vazby (CBX/ANS/DS/Ikona)" },{ "#properties-grid", L"Soubory a vlastnosti (UI kolize & Extra)" },{ "#shortcuts", L"Zkratky & Ovládání myší" },{ "#save-game", L"Duální ukládání (INI + TXF) & Co mění ve hře" } };
        }
        else if (t.id == "minigames/mainmenu") {
            subs = { { "#overview", L"Co to je & Rozdíl mřížky CDR-14 vs. 15/16" },{ "#how-to-enter", L"Jak editor spustit (z mainmenu/mainmenu.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#icon-management", L"Správa Hlavního menu (Seznam ikon)" },{ "#icon-properties", L"Vlastnosti ikon, 17 typů her & TXF" },{ "#shortcuts", L"Zkratky & Ovládání myší" },{ "#save-game", L"Ukládání, Obnova & Co mění ve hře" } };
        }
        else if (t.id == "minigames/mainmenu2") {
            subs = { { "#overview", L"Co to je, 4 místnosti & CDR-17" },{ "#how-to-enter", L"Jak editor spustit (z mainmenu2/mainmenu2.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#room-management", L"Správa Hlavního menu 2 (Místnosti & Ikony)" },{ "#icon-properties", L"Vlastnosti ikon, TXF & 28 typů her" },{ "#shortcuts", L"Zkratky & Ovládání myší" },{ "#save-game", L"Ukládání, Obnova & Co mění ve hře" } };
        }
        else if (t.id == "minigames/gratulace") {
            subs = { { "#overview", L"Co to je & Jak funguje tabulka medailí" },{ "#how-to-enter", L"Jak editor spustit (z gratulace/gratulace.rom)" },{ "#toolbar", L"Lišta nástrojů" },{ "#col-management", L"Správa Gratulace (Sloupce & Pořadí)" },{ "#col-properties", L"Vlastnosti sloupců, 26 typů her & Náhled" },{ "#shortcuts", L"Zkratky & Ovládání myší" },{ "#save-game", L"Ukládání, Obnova & Co mění ve hře" } };
        }

        if (!query.IsEmpty()) {
            bool match = t.title.Lower().Contains(query) || t.keywords.Lower().Contains(query);
            if (!match) {
                for (const auto& s : subs) {
                    if (s.second.Lower().Contains(query)) { match = true; break; }
                }
            }
            if (!match) continue;
        }

        if (!catNodes.count(t.category)) {
            catNodes[t.category] = TrCtrl_HelpTree->AppendItem(root, t.category);
        }
        wxTreeItemId item = TrCtrl_HelpTree->AppendItem(catNodes[t.category], t.title);
        m_treeToTopic[item] = t.id;
        m_topicToTree[t.id] = item;

        for (const auto& s : subs) {
            wxTreeItemId subItem = TrCtrl_HelpTree->AppendItem(item, s.second);
            m_treeToTopic[subItem] = t.id + s.first;
            m_topicToTree[t.id + s.first] = subItem;
        }
    }

    TrCtrl_HelpTree->Expand(root);
    for (auto& kv : catNodes) TrCtrl_HelpTree->Expand(kv.second);
    TrCtrl_HelpTree->Thaw();
    m_suppressTreeEvent = false;
}

void HelpDialog::OpenTopic(const std::string& topicId) {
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

    if (wasHidden && HtmlW_Help && (!m_loadingPanel || !m_loadingPanel->IsShown())) {
        Layout();
        HtmlW_Help->Show(true);
        HtmlW_Help->SendSizeEvent();
        HtmlW_Help->Refresh();
    }

    if (wasIconized) {
        CallAfter([this]() {
            if (WP_MainPanel) WP_MainPanel->Layout();
            Layout();
            if (HtmlW_Help) {
                HtmlW_Help->Show(true);
                HtmlW_Help->SendSizeEvent();
                HtmlW_Help->Refresh();
            }
            });
    }
}

void HelpDialog::ShowTopicInternal(const std::string& topicId, bool pushHistory) {
    m_currentTopic = topicId;

    std::string baseTopic = topicId;
    std::string anchor;
    size_t hashPos = topicId.find('#');
    if (hashPos != std::string::npos) {
        baseTopic = topicId.substr(0, hashPos);
        anchor = topicId.substr(hashPos + 1);
    }

    std::string stem = ExtractFileStem(baseTopic);
    fs::path htmlPath = (stem == "index")
        ? (fs::path("resource/help") / "index.html")
        : (fs::path("resource/help/Editors") / (stem + ".html"));

    if (HtmlW_Help) {
        if (!m_webViewReady && HtmlW_Help->GetNativeBackend() != nullptr) {
            m_webViewReady = true;
        }
        if (!m_webViewReady) {
            m_pendingTopic = topicId;
        }
        else if (fs::exists(htmlPath)) {
            m_currentBaseTopic = baseTopic;
            wxString url = PathToFileURL(htmlPath);
            url += anchor.empty() ? "#all" : ("#" + anchor);
            HtmlW_Help->LoadURL(url);
        }
        else {
            m_currentBaseTopic.clear();
            HtmlW_Help->SetPage(wxString::Format(
                L"<!DOCTYPE html><html><head><meta charset='utf-8'>"
                L"<style>body{background:#1e1e1e;color:#d4d4d4;font-family:'Segoe UI',sans-serif;padding:24px;} "
                L"code{background:#2d2d30;padding:2px 6px;border-radius:3px;}</style></head>"
                L"<body><h2>%s</h2><p>Stránka nápovědy <code>%s</code> zatím nebyla vytvořena.</p></body></html>",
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

    if (m_topicToTree.count(topicId)) {
        m_suppressTreeEvent = true;
        TrCtrl_HelpTree->SelectItem(m_topicToTree[topicId]);
        TrCtrl_HelpTree->EnsureVisible(m_topicToTree[topicId]);
        m_suppressTreeEvent = false;
    }
    UpdateNavButtons();
}

void HelpDialog::UpdateNavButtons() {
    Btn_HelpBack->Enable(m_historyPos > 0);
    Btn_HelpForward->Enable(m_historyPos >= 0 && m_historyPos + 1 < static_cast<int>(m_history.size()));
}

void HelpDialog::OnTreeSelected(wxTreeEvent& event) {
    if (m_suppressTreeEvent) return;
    auto it = m_treeToTopic.find(event.GetItem());
    if (it != m_treeToTopic.end()) ShowTopicInternal(it->second, true);
}

void HelpDialog::OnSearchChanged(wxCommandEvent&) {
    RebuildTree(SrcCtrl_HelpSearch->GetValue(), ChC_CategoriesFilter->GetStringSelection());
}

void HelpDialog::OnCategoryChanged(wxCommandEvent&) {
    RebuildTree(SrcCtrl_HelpSearch->GetValue(), ChC_CategoriesFilter->GetStringSelection());
}

void HelpDialog::OnBack(wxCommandEvent&) {
    if (m_historyPos > 0) ShowTopicInternal(m_history[--m_historyPos], false);
}

void HelpDialog::OnForward(wxCommandEvent&) {
    if (m_historyPos + 1 < static_cast<int>(m_history.size())) ShowTopicInternal(m_history[++m_historyPos], false);
}

void HelpDialog::OnHome(wxCommandEvent&) {
    ShowTopicInternal("index", true);
}

void HelpDialog::ApplyIconColor() {
    if (!HtmlW_Help) return;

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

    HtmlW_Help->RunScript(js);
}

void HelpDialog::HideLoadingOverlay() {
    if (!m_loadingPanel || !m_loadingPanel->IsShown()) return;
    m_loadingPanel->Hide();
    if (HtmlW_Help) {
        HtmlW_Help->Show(true);
        if (WP_MainPanel) WP_MainPanel->Layout();
        Layout();
        HtmlW_Help->SendSizeEvent();
        HtmlW_Help->Refresh();
    }
}