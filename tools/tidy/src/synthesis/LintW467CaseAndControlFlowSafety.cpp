// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include <optional>
#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/text/SourceManager.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w467_case_and_control_flow_safety {

static bool containsDoNotCare(const SourceManager& sourceManager, SourceRange range) {
    if (!range.start().valid() || range.start().buffer() != range.end().buffer())
        return false;

    auto buffer = sourceManager.getSourceText(range.start().buffer());
    auto startOffset = range.start().offset();
    auto endOffset = range.end().offset();
    if (endOffset <= startOffset || endOffset > buffer.size())
        return false;

    auto text = buffer.substr(startOffset, endOffset - startOffset);
    return text.find('?') != std::string::npos;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    const SourceManager& sourceManager;

    explicit MainVisitor(Diagnostics& diagnostics, const SourceManager& sourceManager) :
        TidyVisitor(diagnostics), sourceManager(sourceManager) {}

    void handle(const ParameterSymbol&) {
        // SpyGlass does not check unused parameter definitions for W467.
    }

    void handle(const IntegerLiteral& literal) {
        if (containsDoNotCare(sourceManager, literal.sourceRange))
            diags.add(diag::LintW467CaseAndControlFlowSafety, literal.sourceRange.start());
    }

    void handle(const CaseStatement& stmt) {
        stmt.expr.visit(*this);
        for (auto& item : stmt.items)
            item.stmt->visit(*this);
        if (stmt.defaultCase)
            stmt.defaultCase->visit(*this);
    }
};

} // namespace lint_w467_case_and_control_flow_safety

using namespace lint_w467_case_and_control_flow_safety;

class LintW467CaseAndControlFlowSafety : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW467CaseAndControlFlowSafety(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        auto* sourceManager = root.getCompilation().getSourceManager();
        if (!sourceManager)
            return true;

        MainVisitor visitor(diagnostics, *sourceManager);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW467CaseAndControlFlowSafety; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Use of don’t-care except in case labels may lead to simulation/synthesis mismatch";
    }
    std::string name() const override { return "LintW467CaseAndControlFlowSafety"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Use of don’t-care except in case labels may lead to simulation/synthesis mismatch";
    }
};

REGISTER(LintW467CaseAndControlFlowSafety, LintW467CaseAndControlFlowSafety, TidyKind::Synthesis)
