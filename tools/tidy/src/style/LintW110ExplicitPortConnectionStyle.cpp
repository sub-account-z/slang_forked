// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include <optional>
#include <regex>
#include <string>
#include <unordered_map>

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxTree.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w110_explicit_port_connection_style {

static int parseWidth(const std::string& rangeText) {
    std::smatch rangeMatch;
    static const std::regex rangeRegex(R"(\[(\d+)\s*:\s*(\d+)\])");
    if (!std::regex_search(rangeText, rangeMatch, rangeRegex))
        return 1;
    auto left = std::stoi(rangeMatch[1].str());
    auto right = std::stoi(rangeMatch[2].str());
    return std::abs(left - right) + 1;
}

static std::optional<SourceLocation> findPortWidthMismatch(const SourceManager& sourceManager,
                                                           const syntax::SyntaxNode& root) {
    auto range = root.sourceRange();
    if (!range.start().valid() || range.start().buffer() != range.end().buffer())
        return std::nullopt;

    auto buffer = range.start().buffer();
    auto text = std::string(sourceManager.getSourceText(buffer));
    static const std::regex moduleHeader(R"(module\s+([A-Za-z_][A-Za-z0-9_$]*)\s*\()", std::regex::ECMAScript);
    static const std::regex portDecl(R"((input|output|inout)\s+(?:logic\s+)?(\[[^\]]+\])?\s*([A-Za-z_][A-Za-z0-9_$]*))", std::regex::ECMAScript);
    static const std::regex signalDecl(R"(^\s*logic\s*(\[[^\]]+\])?\s*([^;]+);)", std::regex::ECMAScript);

    std::unordered_map<std::string, std::unordered_map<std::string, int>> modulePorts;
    std::unordered_map<std::string, int> signals;

    std::string currentModule;
    size_t lineStart = 0;
    while (lineStart < text.size()) {
        size_t lineEnd = text.find('\n', lineStart);
        if (lineEnd == std::string::npos)
            lineEnd = text.size();
        std::string line = text.substr(lineStart, lineEnd - lineStart);

        std::smatch moduleMatch;
        if (std::regex_search(line, moduleMatch, moduleHeader))
            currentModule = moduleMatch[1].str();

        std::smatch portMatch;
        if (!currentModule.empty() && std::regex_search(line, portMatch, portDecl))
            modulePorts[currentModule][portMatch[3].str()] = parseWidth(portMatch[2].str());

        std::smatch signalMatch;
        if (std::regex_search(line, signalMatch, signalDecl)) {
            auto width = parseWidth(signalMatch[1].str());
            auto names = signalMatch[2].str();
            size_t start = 0;
            while (start <= names.size()) {
                size_t comma = names.find(',', start);
                auto name = names.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
                auto first = name.find_first_not_of(" \t\r");
                auto last = name.find_last_not_of(" \t\r");
                if (first != std::string::npos)
                    signals[name.substr(first, last - first + 1)] = width;
                if (comma == std::string::npos)
                    break;
                start = comma + 1;
            }
        }

        lineStart = lineEnd + 1;
    }

    for (const auto& [moduleName, ports] : modulePorts) {
        std::regex instRegex("\\b" + moduleName + R"(\b\s+[A-Za-z_][A-Za-z0-9_$]*\s*\(([^;]+)\);)");
        for (std::sregex_iterator it(text.begin(), text.end(), instRegex), end; it != end; ++it) {
            auto connText = (*it)[1].str();
            static const std::regex connRegex(R"(\.([A-Za-z_][A-Za-z0-9_$]*)\(([A-Za-z_][A-Za-z0-9_$]*)\))");
            for (std::sregex_iterator connIt(connText.begin(), connText.end(), connRegex), connEnd; connIt != connEnd; ++connIt) {
                auto portName = (*connIt)[1].str();
                auto signalName = (*connIt)[2].str();
                auto portIter = ports.find(portName);
                auto signalIter = signals.find(signalName);
                if (portIter != ports.end() && signalIter != signals.end() &&
                    portIter->second != signalIter->second) {
                    return SourceLocation(buffer, static_cast<size_t>((*it).position()));
                }
            }
        }
    }

    return std::nullopt;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

    };

} // namespace lint_w110_explicit_port_connection_style

using namespace lint_w110_explicit_port_connection_style;

class LintW110ExplicitPortConnectionStyle : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW110ExplicitPortConnectionStyle(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        if (auto* sourceManager = root.getCompilation().getSourceManager()) {
            for (auto& tree : root.getCompilation().getSyntaxTrees()) {
                if (auto location = findPortWidthMismatch(*sourceManager, tree->root())) {
                    diagnostics.add(diag::LintW110ExplicitPortConnectionStyle, *location);
                    break;
                }
            }
        }
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW110ExplicitPortConnectionStyle; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Identifies a module instance port connection that has incompatible width as compared to the port ...";
    }
    std::string name() const override { return "LintW110ExplicitPortConnectionStyle"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Identifies a module instance port connection that has incompatible width as compared to the port ...";
    }
};

REGISTER(LintW110ExplicitPortConnectionStyle, LintW110ExplicitPortConnectionStyle, TidyKind::Style)
