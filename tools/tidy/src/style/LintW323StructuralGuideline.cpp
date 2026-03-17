// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include <optional>
#include <regex>
#include <unordered_map>
#include <unordered_set>

#include "slang/text/SourceManager.h"
#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxTree.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w323_structural_guideline {

struct AggregatedSource {
    std::string text;
    struct Segment {
        size_t startOffset;
        SourceLocation startLocation;
        size_t length;
    };
    std::vector<Segment> segments;
};

struct ModuleInfo {
    std::vector<std::string> portOrder;
    std::unordered_set<std::string> inoutPorts;
};

static AggregatedSource aggregateCompilationSource(const SourceManager& sourceManager,
                                                   const ast::RootSymbol& root) {
    AggregatedSource result;
    for (auto& tree : root.getCompilation().getSyntaxTrees()) {
        auto range = tree->root().sourceRange();
        if (!range.start().valid() || range.start().buffer() != range.end().buffer())
            continue;

        auto buffer = range.start().buffer();
        auto text = sourceManager.getSourceText(buffer);
        auto startOffset = result.text.size();
        result.text.append(text);
        result.segments.push_back({startOffset, SourceLocation(buffer, 0), text.size()});
        result.text.push_back('\n');
    }
    return result;
}

static std::optional<SourceLocation> locationFromAggregatedOffset(const AggregatedSource& source,
                                                                  size_t offset) {
    for (auto& segment : source.segments) {
        if (offset >= segment.startOffset && offset < segment.startOffset + segment.length)
            return SourceLocation(segment.startLocation.buffer(), offset - segment.startOffset);
    }
    return std::nullopt;
}

static std::unordered_set<std::string> collectDeclaredNames(std::string_view declaration) {
    static const std::unordered_set<std::string> ignored = {
        "inout", "input", "output", "wire", "logic", "reg", "signed", "unsigned"
    };

    std::unordered_set<std::string> result;
    static const std::regex identRegex(R"([A-Za-z_][A-Za-z0-9_$]*)");
    auto text = std::string(declaration);
    for (std::sregex_iterator it(text.begin(), text.end(), identRegex), end; it != end; ++it) {
        auto name = (*it)[0].str();
        if (!ignored.contains(name))
            result.emplace(std::move(name));
    }

    return result;
}

static std::vector<std::string> splitIdentifiers(std::string_view text) {
    std::vector<std::string> result;
    static const std::regex identRegex(R"([A-Za-z_][A-Za-z0-9_$]*)");
    auto source = std::string(text);
    for (std::sregex_iterator it(source.begin(), source.end(), identRegex), end; it != end; ++it)
        result.push_back((*it)[0].str());
    return result;
}

static std::vector<std::string> splitArguments(std::string_view text) {
    std::vector<std::string> result;
    std::string current;
    int parenDepth = 0;
    int braceDepth = 0;

    for (char ch : text) {
        if (ch == '(')
            parenDepth++;
        else if (ch == ')')
            parenDepth--;
        else if (ch == '{')
            braceDepth++;
        else if (ch == '}')
            braceDepth--;

        if (ch == ',' && parenDepth == 0 && braceDepth == 0) {
            if (!current.empty())
                result.push_back(current);
            current.clear();
            continue;
        }

        current.push_back(ch);
    }

    if (!current.empty())
        result.push_back(current);

    return result;
}

static bool hasMultiplyDrivenInout(std::string_view sourceText, size_t& offset) {
    std::unordered_map<std::string, ModuleInfo> modules;
    static const std::regex moduleRegex(R"(module\s+([A-Za-z_][A-Za-z0-9_$]*)\s*(?:\(([^;]*?)\))?\s*;([\s\S]*?)endmodule)",
                                        std::regex::icase);
    static const std::regex headerInoutRegex(R"(\binout\b([^,)]*))", std::regex::icase);
    static const std::regex inoutDeclRegex(R"(\binout\b([^;]*);)", std::regex::icase);
    static const std::regex instRegex(R"(([A-Za-z_][A-Za-z0-9_$]*)\s+[A-Za-z_][A-Za-z0-9_$]*\s*\(([^;]*)\)\s*;)",
                                      std::regex::icase);
    static const std::regex connRegex(R"(\.([A-Za-z_][A-Za-z0-9_$]*)\s*\(\s*([A-Za-z_][A-Za-z0-9_$]*)\s*\))",
                                      std::regex::icase);

    auto source = std::string(sourceText);
    for (std::sregex_iterator modIt(source.begin(), source.end(), moduleRegex), modEnd;
         modIt != modEnd; ++modIt) {
        auto moduleName = (*modIt)[1].str();
        auto headerPorts = (*modIt)[2].str();
        auto body = (*modIt)[3].str();
        auto& info = modules[moduleName];
        info.portOrder = splitIdentifiers(headerPorts);
        for (std::sregex_iterator inoutIt(headerPorts.begin(), headerPorts.end(), headerInoutRegex),
             inoutEnd; inoutIt != inoutEnd; ++inoutIt) {
            auto names = collectDeclaredNames((*inoutIt)[1].str());
            info.inoutPorts.insert(names.begin(), names.end());
        }
        for (std::sregex_iterator inoutIt(body.begin(), body.end(), inoutDeclRegex), inoutEnd;
             inoutIt != inoutEnd; ++inoutIt) {
            auto names = collectDeclaredNames((*inoutIt)[1].str());
            info.inoutPorts.insert(names.begin(), names.end());
        }
    }

    std::unordered_map<std::string, size_t> signalCounts;
    for (std::sregex_iterator instIt(source.begin(), source.end(), instRegex), instEnd;
         instIt != instEnd; ++instIt) {
        auto moduleName = (*instIt)[1].str();
        auto found = modules.find(moduleName);
        if (found == modules.end() || found->second.inoutPorts.empty())
            continue;

        auto connections = (*instIt)[2].str();
        if (connections.find('.') != std::string::npos) {
            for (std::sregex_iterator connIt(connections.begin(), connections.end(), connRegex), connEnd;
                 connIt != connEnd; ++connIt) {
                auto portName = (*connIt)[1].str();
                if (!found->second.inoutPorts.contains(portName))
                    continue;

                auto signalName = (*connIt)[2].str();
                auto& count = signalCounts[signalName];
                count++;
                if (count >= 2) {
                    offset = size_t(instIt->position()) + size_t(connIt->position());
                    return true;
                }
            }
        }
        else {
            auto args = splitArguments(connections);
            for (size_t index = 0; index < args.size() && index < found->second.portOrder.size(); index++) {
                if (!found->second.inoutPorts.contains(found->second.portOrder[index]))
                    continue;

                auto names = splitIdentifiers(args[index]);
                if (names.empty())
                    continue;

                auto signalName = names.back();
                auto& count = signalCounts[signalName];
                count++;
                if (count >= 2) {
                    offset = size_t(instIt->position());
                    return true;
                }
            }
        }
    }

    return false;
}

} // namespace lint_w323_structural_guideline

using namespace lint_w323_structural_guideline;

class LintW323StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW323StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        if (auto sm = root.getCompilation().getSourceManager()) {
            auto source = aggregateCompilationSource(*sm, root);
            size_t offset = 0;
            if (hasMultiplyDrivenInout(source.text, offset)) {
                if (auto location = locationFromAggregatedOffset(source, offset))
                    diagnostics.add(diag::LintW323StructuralGuideline, *location);
            }
        }

        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW323StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Multiply driven inout net";
    }
    std::string name() const override { return "LintW323StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Multiply driven inout net";
    }
};

REGISTER(LintW323StructuralGuideline, LintW323StructuralGuideline, TidyKind::Style)
