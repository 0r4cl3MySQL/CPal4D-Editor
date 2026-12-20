#include "AudioExport.h"
#include <algorithm>

// Export dialog binds
AudioExportDialog::AudioExportDialog(wxWindow* parent, int initialFormatIdx)
    : DG_AudioExport(parent)
{
    ChC_ExportFormat->SetSelection(std::clamp(initialFormatIdx, 0, 3));
    PopulateQualityOptions(ChC_ExportFormat->GetSelection());

    ChC_ExportFormat->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        PopulateQualityOptions(ChC_ExportFormat->GetSelection());
        });

    Btn_Export->SetDefault();
    Btn_Export->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        EndModal(wxID_OK);
        });

    Fit();
    Centre();
}

// Export quality population
void AudioExportDialog::PopulateQualityOptions(int fmtIdx) {
    ChC_ExportQuality->Clear();

    if (fmtIdx == 0) { // WAV
        Txt_ExportQuality->SetLabel(_("Bitová hloubka:"));
        ChC_ExportQuality->Append(_("16-bit PCM (Standardní)"));
        ChC_ExportQuality->Append(_("24-bit PCM"));
        ChC_ExportQuality->Append(_("32-bit Float"));
        ChC_ExportQuality->SetSelection(0);
    }
    else if (fmtIdx == 1) { // FLAC
        Txt_ExportQuality->SetLabel(_("Komprese (0–8):"));
        for (int lvl = 0; lvl <= 8; ++lvl) {
            wxString suffix;
            if (lvl == 0)      suffix = _(" (Nejrychlejší)");
            else if (lvl == 5) suffix = _(" (Výchozí)");
            else if (lvl == 8) suffix = _(" (Nejmenší)");
            ChC_ExportQuality->Append(wxString::Format(_("Úroveň %d%s"), lvl, suffix));
        }
        ChC_ExportQuality->SetSelection(5);
    }
    else if (fmtIdx == 2) { // OGG
        Txt_ExportQuality->SetLabel(_("Kvalita Vorbis:"));
        ChC_ExportQuality->Append(_("Nízká (0.3 / ~112 kbps)"));
        ChC_ExportQuality->Append(_("Střední (0.6 / ~192 kbps)"));
        ChC_ExportQuality->Append(_("Vysoká (0.8 / ~256 kbps)"));
        ChC_ExportQuality->Append(_("Maximální (1.0 / ~500 kbps)"));
        ChC_ExportQuality->SetSelection(1);
    }
    else { // MP3
        Txt_ExportQuality->SetLabel(_("Datový tok:"));
        ChC_ExportQuality->Append("128 kbps");
        ChC_ExportQuality->Append("192 kbps");
        ChC_ExportQuality->Append("256 kbps");
        ChC_ExportQuality->Append("320 kbps");
        ChC_ExportQuality->SetSelection(1);
    }

    WP_MainPanel->Layout();
    Layout();
}

// Export dialog options
AudioExportOptions AudioExportDialog::GetOptions() const {
    AudioExportOptions opts;
    int fmt = ChC_ExportFormat->GetSelection();
    int q = ChC_ExportQuality->GetSelection();

    if (fmt == 0) {
        opts.format = AudioExportFormat::WAV;
        opts.wavBitDepth = (q == 2) ? 32 : (q == 1 ? 24 : 16);
    }
    else if (fmt == 1) {
        opts.format = AudioExportFormat::FLAC;
        opts.flacCompression = std::clamp(q, 0, 8);
    }
    else if (fmt == 2) {
        opts.format = AudioExportFormat::OGG;
        const double oggVals[] = { 0.3, 0.6, 0.8, 1.0 };
        opts.oggQuality = oggVals[std::clamp(q, 0, 3)];
    }
    else {
        opts.format = AudioExportFormat::MP3;
        const int mp3Vals[] = { 128, 192, 256, 320 };
        opts.mp3Bitrate = mp3Vals[std::clamp(q, 0, 3)];
    }
    return opts;
}