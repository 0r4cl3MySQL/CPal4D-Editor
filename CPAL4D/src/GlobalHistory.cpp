#include "GlobalHistory.h"

void GlobalHistory::AddCommand(std::shared_ptr<ICommand> command) {
    if (m_currentIndex < static_cast<int>(m_historyStack.size()) - 1) {
        m_historyStack.erase(m_historyStack.begin() + m_currentIndex + 1, m_historyStack.end());
    }

    command->Execute();
    m_historyStack.push_back(command);
    m_currentIndex++;

    if (m_historyChangedCallback) m_historyChangedCallback();
}

void GlobalHistory::Undo() {
    if (m_currentIndex >= 0) {
        m_historyStack[m_currentIndex]->Undo();
        m_currentIndex--;
        if (m_historyChangedCallback) m_historyChangedCallback();
    }
}

void GlobalHistory::Redo() {
    if (m_currentIndex < static_cast<int>(m_historyStack.size()) - 1) {
        m_currentIndex++;
        m_historyStack[m_currentIndex]->Execute();
        if (m_historyChangedCallback) m_historyChangedCallback();
    }
}

std::vector<GlobalHistory::HistoryItem> GlobalHistory::GetHistoryList() const {
    std::vector<HistoryItem> list;
    for (int i = 0; i < static_cast<int>(m_historyStack.size()); ++i) {
        list.push_back({
            i,
            m_historyStack[i]->GetModuleName(),
            m_historyStack[i]->GetDescription(),
            (i == m_currentIndex)
            });
    }
    return list;
}

void GlobalHistory::JumpToState(int targetIndex) {
    if (targetIndex < -1) targetIndex = -1;
    if (targetIndex >= static_cast<int>(m_historyStack.size())) {
        targetIndex = static_cast<int>(m_historyStack.size()) - 1;
    }

    while (m_currentIndex > targetIndex) {
        m_historyStack[m_currentIndex]->Undo();
        m_currentIndex--;
    }
    while (m_currentIndex < targetIndex) {
        m_currentIndex++;
        m_historyStack[m_currentIndex]->Execute();
    }

    if (m_historyChangedCallback) m_historyChangedCallback();
}

void GlobalHistory::ClearHistory() {
    m_historyStack.clear();
    m_currentIndex = -1;
    if (m_historyChangedCallback) m_historyChangedCallback();
}