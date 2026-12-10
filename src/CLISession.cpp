#include <Arduino.h>

#include "CLISession.h"
#include "CLI.h"

void CLISession::loop() {
    if(!this->_controlSequence.isEmpty() && millis() - this->_escapeStartTime >= ESC_TIMEOUT_MS) {
        // user just pressed ESC
        if(this->_controlSequence.length() == 1) {
            this->handleEscapeKey();
        }

        // reset control sequence in case of invalid ESC sequence
        this->_controlSequence = "";
    }

    while(this->_stream.available()) {
        char c = this->_stream.read();

        if(c == '\r')
            continue;
        
        if(c == '\n') {
            this->_tabCompletionIndex = -1;
            this->println();
            this->addHistory(this->_inputBuffer);
            this->_cli.exec(this->_inputBuffer, *this);
            this->_inputBuffer = "";
            this->_cursorPos = 0;
            this->_historyIndex = -1;
            this->print(this->_prompt);
        }
        else if(c == '\b' || c == 127) {
            this->_tabCompletionIndex = -1;
            if(this->_cursorPos > 0) {
                this->_inputBuffer.remove(this->_cursorPos - 1, 1);
                this->_cursorPos--;
                this->_historyIndex = -1;
                this->print("\b");
                this->print(this->_inputBuffer.substring(this->_cursorPos));
                this->print(" ");
                this->printRepeat('\b', this->_inputBuffer.length() - this->_cursorPos + 1);
            }
        }
        else if(c == '\t') {
            if(this->_tabCompletionIndex < 0) {
                
                this->_tabCompletionTokenStart = this->_inputBuffer.lastIndexOf(' ', this->_cursorPos - 1);
                if(this->_tabCompletionTokenStart < 0) {
                    this->_tabCompletionTokenStart = 0;
                }
                else {
                    this->_tabCompletionTokenStart++;
                }

                int tokenLen = this->_cursorPos - this->_tabCompletionTokenStart;
                String token = this->_inputBuffer.substring(this->_tabCompletionTokenStart, this->_cursorPos);

                this->_tabCompletionCandidates.clear();

                String pathBeforeToken = this->_inputBuffer.substring(0, this->_tabCompletionTokenStart);
                pathBeforeToken.trim();

                CLI::Command* parent = nullptr;
                if(pathBeforeToken.length() > 0) {
                    parent = this->_cli.resolveCommandPath(pathBeforeToken);

                    if(parent != nullptr) {
                        for(CLI::Command& child : parent->children) {
                            if(child.name.startsWith(token)) {
                                this->_tabCompletionCandidates.push_back(&child);
                            }
                        }
                    }
                }
                else {
                    for(const CLI::Command& command : _cli.getCommands()) {
                        if(command.name.startsWith(token)) {
                            this->_tabCompletionCandidates.push_back(&command);
                        }
                    }
                }

                if(_tabCompletionCandidates.empty()) {
                    _tabCompletionIndex = -1;
                    continue;
                }
                
                this->_tabCompletionIndex = 0;
                const CLI::Command* match = _tabCompletionCandidates[0];

                String end = _inputBuffer.substring(_cursorPos);
                _inputBuffer = _inputBuffer.substring(0, _tabCompletionTokenStart);
                _inputBuffer += match->name;
                _inputBuffer += end;

                _cursorPos = _tabCompletionTokenStart + match->name.length();
                _historyIndex = -1;

                this->redrawInputLine();
            }
            else {
                _tabCompletionIndex++;
                if(_tabCompletionIndex >= _tabCompletionCandidates.size()) {
                    _tabCompletionIndex = 0;
                }

                const CLI::Command* match = _tabCompletionCandidates[this->_tabCompletionIndex];

                int start = this->_tabCompletionTokenStart;
                int tokenLen = this->_cursorPos - this->_tabCompletionTokenStart;

                String end = this->_inputBuffer.substring(this->_cursorPos);
                this->_inputBuffer = this->_inputBuffer.substring(0, this->_tabCompletionTokenStart);
                this->_inputBuffer += match->name;
                this->_inputBuffer += end;

                this->_cursorPos = this->_tabCompletionTokenStart + match->name.length();
                this->_historyIndex = -1;

                this->redrawInputLine();
            }
        }
        else if(c == 3) { // Ctrl-C
            this->println();
            this->println("THE UPDATE AUTHORITY REFUSES TO BE INTERRUPTED.");
            this->println();
            this->print("> ");
            this->print(this->_inputBuffer);
        }
        else if(c == 0x1b) { // ESC key - could be single keypress OR ESC sequence.
            this->_tabCompletionIndex = -1;
            this->_controlSequence = "\x1b";
            this->_escapeStartTime = millis();
        }
        else if(!this->_controlSequence.isEmpty()) {
            this->_controlSequence += c;

            if(this->isControlSequenceComplete(this->_controlSequence)) {
                this->handleControlSequence(this->_controlSequence);
                this->_controlSequence = "";
            }
        }
        else {
            this->_tabCompletionIndex = -1;
            this->_historyIndex = -1;
            String end = this->_inputBuffer.substring(this->_cursorPos);
            this->_inputBuffer = this->_inputBuffer.substring(0, this->_cursorPos);
            this->_inputBuffer += c;
            this->_inputBuffer += end;
            this->_cursorPos++;
            this->print(c);
            this->print(end);
            this->printRepeat('\b', end.length());
        }

        
    }
}


bool CLISession::isControlSequenceComplete(const String& sequence) {
    if(sequence.length() < 3) {
        return false;
    }

    // CSI sequence: ESC [ ... final-byte
    if(sequence[1] == '[') {
        char finalByte = sequence[sequence.length() - 1];
        return finalByte >= 0x40 && finalByte <= 0x7e;
    }

    // SS3 sequence
    if(sequence[1] == 'O') {
        return sequence.length() >= 3;
    }

    // Unknown ESC-prefixed sequence
    return true;
}

void CLISession::handleControlSequence(const String& sequence) {
    // UP/DOWN arrow keys: command history navigation
    if(sequence == "\x1b[A") { // UpArrow
        if(this->_historyCount > 0 && this->_historyIndex < static_cast<int>(this->_historyCount - 1)) {
            if(this->_historyIndex == -1) {
                this->_historyDraft = this->_inputBuffer;
            }
            this->_historyIndex++;
            this->_inputBuffer = this->getHistoryEntry(this->_historyIndex);
            this->_cursorPos = this->_inputBuffer.length();
            this->redrawInputLine();
        }
    }
    else if(sequence == "\x1b[B") { // DownArrow
        if(this->_historyIndex >= 0) {
            this->_historyIndex--;
            if(this->_historyIndex == -1) {
                this->_inputBuffer = this->_historyDraft;
            }
            else {
                this->_inputBuffer = this->getHistoryEntry(this->_historyIndex);
            }
            this->_cursorPos = this->_inputBuffer.length();
            this->redrawInputLine();
        }
    }

    // LEFT/RIGHT arrow keys: edit current line
    else if(sequence == "\x1b[C") { // RightArrow
        if(this->_cursorPos < this->_inputBuffer.length()) {
            this->print(this->_inputBuffer[this->_cursorPos]);
            this->_cursorPos++;
        }
    }
    else if(sequence == "\x1b[D") { // LeftArrow
        if(this->_cursorPos > 0) {
            this->_cursorPos--;
            this->print("\b");
        }
    }

    // HOME/END keys: start/end of current line
    else if(sequence == "\x1b[F" ||
            sequence == "\x1b[4~" ||
            sequence == "\x1bOF") { // End
        while(this->_cursorPos < this->_inputBuffer.length()) {
            this->print(this->_inputBuffer[this->_cursorPos]);
            this->_cursorPos++;
        }
    }
    else if(sequence == "\x1b[H" ||
            sequence == "\x1b[1~" ||
            sequence == "\x1bOH") { // Home

        while(this->_cursorPos > 0) {
            this->_cursorPos--;
            this->print("\b");
        }
    }

    else if(sequence == "\x1b[3~") { // Delete
        if(this->_cursorPos < this->_inputBuffer.length()) {
            this->_inputBuffer.remove(this->_cursorPos, 1);
            this->_historyIndex = -1;

            String tail = this->_inputBuffer.substring(this->_cursorPos);

            this->print(tail);
            this->print(" ");
            this->printRepeat(
                '\b',
                tail.length() + 1
            );
        }
    }
}

void CLISession::handleEscapeKey() {
    this->_tabCompletionIndex = -1;
    this->_historyIndex = -1;
    this->_inputBuffer = "";
    this->_cursorPos = 0;    
    this->redrawInputLine();
}

void CLISession::addHistory(String command)
{
    command.trim();

    if(command.isEmpty()) {
        return;
    }

    if(this->_historyCount > 0) {
        auto& last = this->getHistoryEntry(0);
        if(last == command) {
            return;
        }
    }

    this->_history[this->_historyHead] = command;

    this->_historyHead = (this->_historyHead + 1) % this->HISTORY_SIZE;

    if(this->_historyCount < this->HISTORY_SIZE)
        this->_historyCount++;

    this->_historyIndex = -1;
}

String& CLISession::getHistoryEntry(size_t logicalIndex)
{
    size_t physicalIndex =
        (this->_historyHead + this->HISTORY_SIZE - 1 - logicalIndex)
        % this->HISTORY_SIZE;

    return this->_history[physicalIndex];
}

void CLISession::redrawInputLine() {
    this->print("\r");
    this->print(this->_prompt);
    this->print(this->_inputBuffer);
    int newLength = this->_prompt.length() + this->_inputBuffer.length();
    int deleteLength = this->_previousLineLength - newLength;
    if(deleteLength < 0) {
        deleteLength = 0;
    }
    
    this->printRepeat(' ', deleteLength);
    this->printRepeat('\b', deleteLength);
    
    int tailLength = this->_inputBuffer.length() - this->_cursorPos;
    this->printRepeat('\b', tailLength);

    this->_previousLineLength = newLength;
}
