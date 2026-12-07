#include "repl.hpp"

#include <stdexcept>
#include <string>
#include <system_error>

namespace mysearchengine {
namespace {

std::string trim(const std::string& text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

std::string parsePathArgument(const std::string& argument) {
    const auto value = trim(argument);
    if (value.empty()) {
        throw std::invalid_argument("Usage: setdir <path>");
    }
    if (value.front() != '"') {
        return value;
    }

    if (value.size() < 2 || value.back() != '"') {
        throw std::invalid_argument("Invalid quoted path. Usage: setdir \"<path>\"");
    }
    const auto path = value.substr(1, value.size() - 2);
    if (path.empty() || path.find('"') != std::string::npos) {
        throw std::invalid_argument("Invalid quoted path. Usage: setdir \"<path>\"");
    }
    return path;
}

}  // namespace

REPL::REPL(DocumentStore& documentStore, std::istream& input, std::ostream& output)
    : engine_(documentStore), input_(input), output_(output) {}

void REPL::run() {
    output_ << "MySearchEngine. Enter 'help' for commands.\n";
    try {
        setDirectory(std::filesystem::current_path() / "data");
    } catch (const std::exception& exception) {
        output_ << "Automatic indexing failed: " << exception.what()
                << ". Use 'setdir <path>' to choose a directory.\n";
    }

    std::string line;
    while (output_ << "> " && std::getline(input_, line)) {
        const auto command = trim(line);
        if (command.empty()) {
            continue;
        }
        if (command == ":q" || command == "exit") {
            break;
        }
        processCommand(command);
    }
}

void REPL::processCommand(const std::string& command) {
    if (command == "help") {
        printHelp();
        return;
    }
    if (command == "rescan") {
        if (directory_.empty()) {
            output_ << "Set a directory first with: setdir <path>\n";
            return;
        }
        try {
            const auto report = engine_.rescan(directory_);
            output_ << "Index rebuilt: " << report.documentCount << " documents, "
                    << report.sentenceCount << " sentences, " << report.wordCount << " words.\n";
        } catch (const std::exception& exception) {
            output_ << "Rescan failed: " << exception.what() << '\n';
        }
        return;
    }
    if (command.compare(0, 7, "setdir ") == 0 || command == "setdir") {
        try {
            setDirectory(parsePathArgument(command.substr(6)));
        } catch (const std::exception& exception) {
            output_ << "Cannot set and index directory: " << exception.what() << '\n';
        }
        return;
    }
    try {
        const auto response = engine_.searchDetailed(command);
        if (response.wasCorrected) {
            output_ << "Возможно, вы имели в виду: " << response.correctedQuery << '\n';
        }
        if (response.results.empty()) {
            output_ << "No results.\n";
            return;
        }

        for (const auto& result : response.results) {
            output_ << '[' << result.score << "] " << result.filePath << '\n';
            for (const auto& snippet : result.snippets) {
                output_ << "  " << snippet << '\n';
            }
        }
    } catch (const std::exception& exception) {
        output_ << "Search failed: " << exception.what() << '\n';
    }
}

void REPL::setDirectory(const std::filesystem::path& path) {
    std::error_code error;
    if (!std::filesystem::is_directory(path, error)) {
        if (error) {
            throw std::filesystem::filesystem_error("Cannot inspect directory", path, error);
        }
        throw std::invalid_argument("Path is not a directory: " + path.string());
    }

    directory_ = std::filesystem::canonical(path);
    const auto report = engine_.rescan(directory_);
    output_ << "Directory set to: " << directory_.string() << '\n'
            << "Index rebuilt: " << report.documentCount << " documents, "
            << report.sentenceCount << " sentences, " << report.wordCount << " words.\n";
}

void REPL::printHelp() {
    output_ << "Commands:\n"
            << "  setdir <path>   Set and index a directory (quote paths containing spaces)\n"
            << "  rescan          Rebuild the document store from all .txt files\n"
            << "  help            Show this help\n"
            << "  :q, exit        Quit\n"
            << "  <query>         Search indexed documents (terms are combined with AND)\n";
}

}  // namespace mysearchengine
