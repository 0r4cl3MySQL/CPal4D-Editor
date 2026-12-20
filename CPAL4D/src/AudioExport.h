#pragma once

#include "DG_AudioExportDialog.h"
#include "AudioCanvas.h"

/// Modal dialog for selecting audio export format (WAV/FLAC/OGG/MP3) and format-specific quality settings.
class AudioExportDialog : public DG_AudioExport {
private:
    void PopulateQualityOptions(int fmtIdx);

public:
    /// Initializes the dialog with initialFormatIdx (0=WAV, 1=FLAC, 2=OGG, 3=MP3) selected.
    AudioExportDialog(wxWindow* parent, int initialFormatIdx);
    /// Returns the user-selected AudioExportOptions.
    AudioExportOptions GetOptions() const;
};