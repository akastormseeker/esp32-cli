#pragma once

#include <Arduino.h>

#include <functional>
#include <vector>

class CLI;
#include "CLI.h"

class CLISession {
public:
    CLISession(Stream& ioStream, CLI& cli)
        : _stream(ioStream),
          _cli(cli),
          _prompt("> "),
          _inputBuffer(""),
          _cursorPos(0),
          _previousLineLength(0),
          _tabCompletionIndex(-1),
          _historyIndex(-1),
          _historyCount(0),
          _historyHead(0)
        { }

    void loop();

    template<typename T>
    void print(const T& value) const { _stream.print(value); }

    template<typename T>
    void println(const T& value) const { _stream.println(value); }

    void println() const { _stream.println(); }

    void printRepeat(const char c, unsigned int count) const { while(count--) { this->_stream.print(c); } }

private:
    Stream& _stream;
    CLI& _cli;
    String _prompt;
    String _inputBuffer;
    String _currentTabCompletion;
    unsigned int _cursorPos;
    int _previousLineLength;
    
    String _controlSequence;
    unsigned long _escapeStartTime;

    static constexpr unsigned long ESC_TIMEOUT_MS = 30;

    static constexpr size_t HISTORY_SIZE = 32;

    String _history[HISTORY_SIZE];

    size_t _historyCount;
    size_t _historyHead;

    int _historyIndex;       // current history position
    String _historyDraft;    // Line being edited before history navigation

    void handleEscapeKey();
    void handleControlSequence(const String& sequence);
    bool isControlSequenceComplete(const String& sequence);

    int _tabCompletionIndex;
    std::vector<const CLI::Command*> _tabCompletionCandidates;
    int _tabCompletionTokenStart;
    
    void addHistory(String command);
    String& getHistoryEntry(size_t logicalIndex);

    void redrawInputLine();
};