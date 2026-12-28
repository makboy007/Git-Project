
#include "CLI.h"

#include <iostream>

CLI::CLI(
    ConfigService& configService,
    RepositoryService& repositoryService
)
    : configService(configService),
    repositoryService(repositoryService),
    repositoryReady(false) {
}

bool CLI::tokenize(
    const std::string& command,
    std::string tokens[],
    int maxTokens,
    int& tokenCount
) const {

    tokenCount = 0;

    std::string currentToken;
    bool insideQuotes = false;
    bool tokenStarted = false;

    for (char ch : command) {

        if (ch == '"') {

            insideQuotes = !insideQuotes;
            tokenStarted = true;
        }
        else if (ch == ' ' || ch == '\t') {

            if (insideQuotes) {

                currentToken += ch;
            }
            else if (tokenStarted) {

                if (tokenCount >= maxTokens) {
                    return false;
                }

                tokens[tokenCount++] = currentToken;

                currentToken.clear();
                tokenStarted = false;
            }
        }
        else {

            currentToken += ch;
            tokenStarted = true;
        }
    }

    // Check whether quotation marks are properly closed.
    if (insideQuotes) {
        return false;
    }

    // Store the last token.
    if (tokenStarted) {

        if (tokenCount >= maxTokens) {
            return false;
        }

        tokens[tokenCount++] = currentToken;
    }

    return true;
}

void CLI::showHelp() const {

    std::cout << "\n";
    std::cout << "========== MyGit Commands ==========\n\n";

    std::cout << "help\n";
    std::cout << "    Display available commands.\n\n";

    std::cout << "exit\n";
    std::cout << "    Exit the program.\n\n";

    std::cout << "git init\n";
    std::cout << "    Initialize a new repository.\n\n";

    std::cout << "git register <name> <email>\n";
    std::cout << "    Register repository author information.\n\n";

    std::cout << "===================================\n\n";
}

bool CLI::executeCommand(const std::string& command) {

    std::string tokens[4];
    int tokenCount = 0;

    // Split the command into tokens.
    if (!tokenize(command, tokens, 4, tokenCount)) {

        std::cout << "Error: Invalid command syntax.\n";
        return true;
    }

    // Ignore empty commands.
    if (tokenCount == 0) {
        return true;
    }

    // General command: help
    if (tokens[0] == "help") {

        if (tokenCount != 1) {

            std::cout << "Error: Invalid help command.\n";
            return true;
        }

        showHelp();
        return true;
    }

    // General command: exit
    if (tokens[0] == "exit") {

        if (tokenCount != 1) {

            std::cout << "Error: Invalid exit command.\n";
            return true;
        }

        return false;
    }

    // Repository commands must start with "git".
    if (tokens[0] != "git") {

        std::cout
            << "Error: Unknown command. "
            << "Type 'help' for available commands.\n";

        return true;
    }

    if (tokenCount < 2) {

        std::cout << "Error: Incomplete git command.\n";
        return true;
    }

    // git init
    if (tokens[1] == "init") {

        if (tokenCount != 2) {

            std::cout << "Error: Usage: git init\n";
            return true;
        }

        if (repositoryReady) {

            std::cout << "Error: Repository is already initialized.\n";
            return true;
        }

        if (repositoryService.initialize("main")) {

            repositoryReady = true;

            std::cout
                << "Initialized empty repository on branch main.\n";
        }
        else {

            std::cout
                << "Error: Repository initialization failed.\n";
        }

        return true;
    }

    // Other git commands require an initialized repository.
    if (!repositoryReady) {

        std::cout
            << "Error: Repository is not initialized. "
            << "Run 'git init' first.\n";

        return true;
    }

    // git register <name> <email>
    if (tokens[1] == "register") {

        if (tokenCount != 4) {

            std::cout
                << "Error: Usage: git register <name> <email>\n";

            return true;
        }

        if (configService.registerUser(tokens[2], tokens[3])) {

            std::cout
                << "Author successfully registered:\n"
                << tokens[2]
                << " <"
                << tokens[3]
                << ">\n";
        }
        else {

            std::cout
                << "Error: Failed to register author information.\n";
        }

        return true;
    }

    std::cout
        << "Error: Unknown git command. "
        << "Type 'help' for available commands.\n";

    return true;
}

void CLI::run() {

    // Check whether a repository already exists.
    repositoryReady = repositoryService.load();

    // Load saved author information.
    configService.loadConfig();

    std::cout << "\n";
    std::cout << "===================================\n";
    std::cout << "       Welcome to MyGit CLI        \n";
    std::cout << "===================================\n";

    std::cout
        << "Type 'help' to see available commands.\n";

    std::string command;

    while (true) {

        std::cout << "\nmygit> ";

        if (!std::getline(std::cin, command)) {
            break;
        }

        if (!executeCommand(command)) {
            break;
        }
    }

    std::cout << "\nExiting MyGit CLI...\n";
}
