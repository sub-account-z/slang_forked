// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/syntax/SyntaxTree.h"
#include "slang/text/SourceManager.h"

#include <algorithm>
#include <cctype>

using namespace slang;
using namespace slang::ast;

namespace lint_w551_case_and_control_flow_safety {

static bool containsFullCasePragma(std::string_view text) {
    return std::search(text.begin(), text.end(), "full_case", "full_case" + 9,
                       [](char lhs, char rhs) {
                           return std::tolower(static_cast<unsigned char>(lhs)) == rhs;
                       }) != text.end();
}

static std::string_view getSourceText(const SourceManager& sourceManager, SourceRange range) {
    if (!range.start().valid() || range.start().buffer() != range.end().buffer())
        return {};

    auto buffer = sourceManager.getSourceText(range.start().buffer());
    auto startOffset = range.start().offset();
    auto endOffset = range.end().offset();
    if (endOffset <= startOffset || endOffset > buffer.size())
        return {};

    return buffer.substr(startOffset, endOffset - startOffset);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::CaseStatement& stmt) {
        if (!stmt.defaultCase)
            return;

        if (stmt.check == UniquePriorityCheck::Priority ||
            stmt.check == UniquePriorityCheck::Unique) {
            diags.add(diag::LintW551CaseAndControlFlowSafety, stmt.sourceRange.start());
            return;
        }

        auto sourceManager = Registry::getSourceManager();
        if (sourceManager && containsFullCasePragma(getSourceText(*sourceManager, stmt.sourceRange)))
            diags.add(diag::LintW551CaseAndControlFlowSafety, stmt.sourceRange.start());
    }
};

} // namespace lint_w551_case_and_control_flow_safety

using namespace lint_w551_case_and_control_flow_safety;

class LintW551CaseAndControlFlowSafety : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW551CaseAndControlFlowSafety(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW551CaseAndControlFlowSafety; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "A case statement marked full_case or a priority/unique case statement has a default clause";
    }
    std::string name() const override { return "LintW551CaseAndControlFlowSafety"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "A case statement marked full_case or a priority/unique case statement has a default clause";
    }
};

REGISTER(LintW551CaseAndControlFlowSafety, LintW551CaseAndControlFlowSafety, TidyKind::Synthesis)
