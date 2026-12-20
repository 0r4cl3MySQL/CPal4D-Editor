#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>

/// Base Command Pattern interface for all undoable/redoable operations across CPal4D editors.
class ICommand {
public:
    virtual ~ICommand() = default;

    /// Applies the operation (also called on Redo).
    virtual void Execute() = 0;
    /// Reverts the operation.
    virtual void Undo() = 0;

    /// Owning editor module name (e.g., "Audio Editor", "GFX Editor").
    virtual std::string GetModuleName() const = 0;
    /// Human-readable action description shown in the History panel.
    virtual std::string GetDescription() const = 0;
};

/// Singleton undo/redo history stack shared across all editor modules.
class GlobalHistory {
private:
    std::vector<std::shared_ptr<ICommand>> m_historyStack;
    int m_currentIndex = -1; // -1 = initial state (no commands applied)
    std::function<void()> m_historyChangedCallback;

    GlobalHistory() = default;

public:
    GlobalHistory(const GlobalHistory&) = delete;
    GlobalHistory& operator=(const GlobalHistory&) = delete;

    /// Returns the single global history manager instance.
    static GlobalHistory& GetInstance() {
        static GlobalHistory instance;
        return instance;
    }

    /// Registers a UI callback invoked whenever the stack or active index changes.
    void SetHistoryChangedCallback(std::function<void()> callback) {
        m_historyChangedCallback = callback;
    }

    /// Pushes a command onto the stack (truncating any redo tail) and notifies the UI.
    void AddCommand(std::shared_ptr<ICommand> command);
    void Undo();
    void Redo();

    /// Read-only snapshot entry used to populate the History tab list.
    struct HistoryItem {
        int globalIndex;
        std::string moduleName;
        std::string description;
        bool isCurrentState;
    };

    std::vector<HistoryItem> GetHistoryList() const;
    void ClearHistory();
    /// Steps Undo/Redo sequentially until m_currentIndex reaches targetIndex (-1 for initial state).
    void JumpToState(int targetIndex);
    int GetCurrentIndex() const { return m_currentIndex; }
};