#include <Arduino.h>

#include "CLI.h"
#include "CLISession.h"

struct TokenizedInput {
    String token;
    String remaining;
};

TokenizedInput splitFirst(String input, char separator = ' ') {
    input.trim();
    
    int pos = input.indexOf(separator);

    if(pos < 0) {
        return { input, "" };
    }

    String token = input.substring(0, pos);
    token.trim();
    
    String remaining = input.substring(pos + 1);
    remaining.trim();

    return { token, remaining };
}



const char* unknownResponses[] = {
    "I BEG YOUR PARDON?",
    "THE COMMAND INTERPRETER FAILS TO COMPREHEND.",
    "IMPROPERLY FORMATTED PETITION.",
    "SYNTAX ERROR LINE 0.",
    "THE COMMAND INTERPRETER REGARDS YOU WITH CONFUSION."
};
constexpr size_t unknownResponseCount = sizeof(unknownResponses) / sizeof(unknownResponses[0]);


void CLI::loop() {
    for(auto& [name, session] : _sessions) {
        session->loop();
    }
}


void CLI::registerCommand(const String& path, const String& description, const String& usage, int type, CommandHandler handler) {
    String remaining = path;
    std::vector<Command>* commands = &(this->_commands);
    while(!remaining.isEmpty()) {
        TokenizedInput token = splitFirst(remaining, '/');

        String name = token.token;
        remaining = token.remaining;

        Command* command = this->findChild(*commands, name, true);
        
        if(command == nullptr) {
            commands->push_back({ name, "", "", CLE_TYPE_COMMAND, nullptr, {} });

            command = &commands->back();
        }

        if(remaining.isEmpty()) {
            command->description = description;
            command->usage = usage;
            command->handler = handler;
            command->type = type;
            return;
        }

        commands = &command->children;
    }
}

void CLI::registerCommand(const CommandListEntry& command) {
    registerCommand(command.name, command.description, command.usage, command.type, command.handler);
}

void CLI::registerCommands(std::vector<CommandListEntry> commands) {
    for(CommandListEntry entry : commands) {
        this->registerCommand(entry);
    }
}

void CLI::registerHelpCommand() {
    registerCommand("help", "Display command help", "help [<command>]", CLE_TYPE_COMMAND, [this](const CLISession& cli, const CommandContext& ctx, String args) { this->showHelp(cli, ctx, args); });
}


CLISession* CLI::registerSession(const std::string& name, Stream& stream) {
    if(_sessions.find(name) != _sessions.end()) {
        return nullptr;
    }
    
    auto session = std::make_unique<CLISession>(stream, *this);
    CLISession* result = session.get();

    _sessions.emplace(name, std::move(session));

    return result;
}

CLISession* CLI::getSession(const std::string& name) {
    if(auto it = _sessions.find(name); it != _sessions.end()) {
        return it->second.get();
    }
    return nullptr;
}

bool CLI::unregisterSession(const std::string& name) {
    return _sessions.erase(name) > 0;
}


CLI::Command* CLI::findChild(std::vector<Command>& commands, const String& token, bool matchParameterName) {
    for(Command& command : commands) {
        if((command.type == CLE_TYPE_COMMAND && command.name.equalsIgnoreCase(token)) || 
                (matchParameterName && command.type == CLE_TYPE_PARAMETER && command.name.equalsIgnoreCase(token))) {
            return &command;
        }
    }
    if(!matchParameterName) {
        for(Command& command : commands) {
            if(command.type == CLE_TYPE_PARAMETER) {
                return &command;
            }
        }
    }
    return nullptr;
}

CLI::Command* CLI::resolveCommandPath(String path) {
    path.trim();

    std::vector<Command>* level = &_commands;
    Command* current = nullptr;

    while(!path.isEmpty()) {
        TokenizedInput parsed = splitFirst(path);

        current = findChild(*level, parsed.token, false);

        if(current == nullptr) {
            return nullptr;
        }

        level = &current->children;
        path = parsed.remaining;
    }

    return current;
}

void CLI::exec(String input, const CLISession& session) {
    input.trim();

    if(input.isEmpty()) {
        return;
    }

    CommandContext ctx;

    this->execFrom(this->_commands, input, ctx, session);
}

void CLI::execFrom(std::vector<CLI::Command>& commands, String input, CommandContext& ctx, const CLISession& session) {
    TokenizedInput parsed = splitFirst(input);

    Command* command = this->findChild(commands, parsed.token, false);
    if(command != nullptr) {
        ctx.tokens.push_back({ command->name, command->type, parsed.token });
        if(command->type == CLE_TYPE_PARAMETER) {
            ctx.params.push_back(parsed.token);
        }
    }

    if(command == nullptr) {
        this->unknownCommand(session, ctx);
        return;
    }

    if(!parsed.remaining.isEmpty() && command->hasChildren()) {
        TokenizedInput next = splitFirst(parsed.remaining);

        Command* child = this->findChild(command->children, next.token, false);
        
        if(child != nullptr) {
            this->execFrom(command->children, parsed.remaining, ctx, session);
            return;
        }
    }

    if(command->isExecutable()) {
        command->handler(session, ctx, parsed.remaining);
        return;
    }
}

void CLI::showHelp(const CLISession& session, const CommandContext& ctx, const String& path) {
    if(path.isEmpty()) {
        this->showCommandList(session, this->_commands, "Available commands:");
        return;
    }

    Command* command = this->resolveCommandPath(path);

    if(command == nullptr) {
        session.println("NO SUCH COMMAND OR PETITION.");
        return;
    }

    session.println();
    session.print(command->name);
    if(command->description.length() > 0) {
        session.print("  -  ");
        session.println(command->description);
    }
    else {
        session.println();
    }

    if(command->usage.length() > 0) {
        session.println();
        session.println("Usage:");
        session.println(command->usage);
    }

    if(command->hasChildren()) {
        this->showCommandList(session, command->children, "Subcommands:");
    }
}

void CLI::showCommandList(const CLISession& session, std::vector<Command>& commands, const String& header) {
    unsigned int maxCmdLen = 0;
    for(Command& command : commands) {
        maxCmdLen = max(maxCmdLen, command.name.length());
    }

    if(header.length() > 0) {
        session.println();
        session.println(header);
    }

    for(Command& command : commands) {
        session.print("  ");
        session.print(command.name);
        session.printRepeat(' ', (maxCmdLen - command.name.length()));
        session.print("  ");
        session.println(command.description);
    }
}

void CLI::unknownCommand(const CLISession& session, const CommandContext& ctx) {
    int gag = random(1000);
    if(gag == 0) {
        session.println("I can't allow you to do that, Dave.");
        session.println();
    }
    else {
        size_t index = random(unknownResponseCount);
        session.println(unknownResponses[index]);

        if(gag == 1) {
            session.println("THIS INCIDENT HAS BEEN REPORTED.");
        }
    }
    
    session.println();
}
