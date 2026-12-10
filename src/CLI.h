#pragma once

#include <Arduino.h>

//#include "CLITypes.h"

#include <functional>
#include <vector>
#include <map>
#include <memory>
#include <string>

class CLISession;

#define CLE_TYPE_COMMAND    0
#define CLE_TYPE_PARAMETER  1

class CLI {
public:
    struct CommandToken {
        String token;
        int type;
        String value;
    };

    struct CommandContext {
        std::vector<CommandToken> tokens;
        std::vector<String> params;
    };

    using CommandHandler = std::function<void(const CLISession&, const CommandContext&, String)>;

    struct CommandListEntry {
        String name;
        String description;
        String usage;
        int type;
        CommandHandler handler;
    };

    struct Command {
        String name;
        String description;
        String usage;
        int type;
        CommandHandler handler;

        std::vector<Command> children;

        bool isExecutable() const {
            return static_cast<bool>(handler);
        }

        bool hasChildren() const {
            return !children.empty();
        }
    };

    void loop();

    void registerCommand(const CommandListEntry& command);
    void registerCommand(const String& name, const String& description, const String& usage, int type, CommandHandler handler);
    void registerCommands(std::vector<CommandListEntry> commands);
    void registerHelpCommand();

    CLISession* registerSession(const std::string& name, Stream& stream);
    CLISession* getSession(const std::string& name);
    bool unregisterSession(const std::string& name);

    Command* findChild(std::vector<Command>& commands, const String& name, bool matchParameterName);
    Command* resolveCommandPath(String path);

    const std::vector<Command>& getCommands() const {
        return _commands;
    }

    void showHelp(const CLISession& session, const CommandContext& ctx, const String& path);
    void showCommandList(const CLISession& session, std::vector<CLI::Command>& commands, const String& header);
    void unknownCommand(const CLISession& session, const CommandContext& ctx);

    void exec(String input, const CLISession& session);
    void execFrom(std::vector<CLI::Command>& commands, String input, CommandContext& ctx, const CLISession& session);

private:
    std::vector<Command> _commands;
    std::map<std::string, std::unique_ptr<CLISession>> _sessions;
    
};
