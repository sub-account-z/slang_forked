// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/statements/ConditionalStatements.h"

#include "slang/syntax/SyntaxTree.h"
#include "slang/text/SourceManager.h"

#include <sstream>
#include <vector>

using namespace slang;
using namespace slang::ast;

namespace lint_w527_dangling_else {

static size_t indentationOf(std::string_view line) {
    size_t indent = 0;
    while (indent < line.size() && (line[indent] == ' ' || line[indent] == '\t'))
        indent++;
    return indent;
}

static bool startsWithKeyword(std::string_view line, std::string_view keyword) {
    auto trimmed = line.substr(indentationOf(line));
    return trimmed.substr(0, keyword.size()) == keyword &&
           (trimmed.size() == keyword.size() || std::isspace(static_cast<unsigned char>(trimmed[keyword.size()])) || trimmed[keyword.size()] == '(');
}

static std::optional<SourceLocation> findDanglingElseByIndentation(const SourceManager& sourceManager,
                                                                   const syntax::SyntaxNode& root) {
    auto range = root.sourceRange();
    if (!range.start().valid() || range.start().buffer() != range.end().buffer())
        return std::nullopt;

    auto buffer = range.start().buffer();
    auto text = std::string(sourceManager.getSourceText(buffer));
    std::istringstream stream(text);
    std::vector<std::string> lines;
    for (std::string line; std::getline(stream, line);)
        lines.push_back(line);

    size_t offset = 0;
    for (size_t i = 0; i < lines.size(); i++) {
        if (!startsWithKeyword(lines[i], "if")) {
            offset += lines[i].size() + 1;
            continue;
        }

        if (i + 3 >= lines.size()) {
            offset += lines[i].size() + 1;
            continue;
        }

        if (!startsWithKeyword(lines[i + 1], "if") || !startsWithKeyword(lines[i + 3], "else")) {
            offset += lines[i].size() + 1;
            continue;
        }

        auto outerIndent = indentationOf(lines[i]);
        auto innerIndent = indentationOf(lines[i + 1]);
        auto elseIndent = indentationOf(lines[i + 3]);
        if (innerIndent > outerIndent && elseIndent == outerIndent)
            return SourceLocation(buffer, offset + lines[i + 3].find("else"));

        offset += lines[i].size() + 1;
    }

    return std::nullopt;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ConditionalStatement& stmt) {
        if (!stmt.ifFalse)
            return;

        if (stmt.ifTrue.kind != StatementKind::Conditional)
            return;

        auto& nested = stmt.ifTrue.as<ConditionalStatement>();
        if (!nested.ifFalse)
            diags.add(diag::LintW527DanglingElse, stmt.sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w527_dangling_else

using namespace lint_w527_dangling_else;

class LintW527DanglingElse : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW527DanglingElse(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        if (auto* sourceManager = root.getCompilation().getSourceManager()) {
            for (auto& tree : root.getCompilation().getSyntaxTrees()) {
                if (auto location = findDanglingElseByIndentation(*sourceManager, tree->root())) {
                    diagnostics.add(diag::LintW527DanglingElse, *location);
                    break;
                }
            }
        }

        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW527DanglingElse; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Dangling else in sequence of if conditions. Make sure nesting is correct";
    }
    std::string name() const override { return "LintW527DanglingElse"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Dangling else in sequence of if conditions. Make sure nesting is correct";
    }
};

REGISTER(LintW527DanglingElse, LintW527DanglingElse, TidyKind::Synthesis)
