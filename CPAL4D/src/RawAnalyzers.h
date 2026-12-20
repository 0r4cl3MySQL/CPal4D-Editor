#pragma once

#include "RawBinaryModel.h"
#include <filesystem>
#include <wx/string.h>
#include <wx/strconv.h>

/// Dispatches Centauri CPal2D binary files to format-specific structural analyzers for the RAW Viewer.
class RawAnalyzers {
public:
    /// Reads filePath, detects its format by extension, and returns an annotated RawDocument.
    static RawDocument AnalyzeFile(const std::filesystem::path& filePath);

private:
    static void AnalyzeRom(RawDocument& doc);
    static void AnalyzeGfx(RawDocument& doc);
    static void AnalyzeAni(RawDocument& doc);
    static void AnalyzeAns(RawDocument& doc);
    static void AnalyzeCbx(RawDocument& doc);
    static void AnalyzeCin(RawDocument& doc);
    static void AnalyzeCrs(RawDocument& doc);
    static void AnalyzeDef(RawDocument& doc);
    static void AnalyzeDsk(RawDocument& doc);
    static void AnalyzeFlt(RawDocument& doc);
    static void AnalyzeFti(RawDocument& doc);
    static void AnalyzeGid(RawDocument& doc);
    static void AnalyzeItm(RawDocument& doc);
    static void AnalyzeLay(RawDocument& doc);
    static void AnalyzeLev(RawDocument& doc);
    static void AnalyzeMnu(RawDocument& doc);
    static void AnalyzePa(RawDocument& doc);
    static void AnalyzePid(RawDocument& doc);
    static void AnalyzePth(RawDocument& doc);
    static void AnalyzeSpr(RawDocument& doc);
    static void AnalyzeTlk(RawDocument& doc);
    static void AnalyzeTxf(RawDocument& doc);
};