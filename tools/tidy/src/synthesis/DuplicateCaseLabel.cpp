// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace duplicate_case_label {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const CaseStatement& stmt) {
        // Collect all case item expressions and look for duplicates
        std::vector<const Expression*> allExprs;
        for (auto& item : stmt.items) {
            for (auto* expr : item.expressions) {
                for (auto* prev : allExprs) {
                    if (expr->isEquivalentTo(*prev)) {
                        diags.add(diag::DuplicateCaseLabel, stmt.sourceRange.start());
                        return;
                    }
                }
                allExprs.push_back(expr);
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace duplicate_case_label

using namespace duplicate_case_label;

class DuplicateCaseLabel : public TidyCheck {
public:
    [[maybe_unused]] explicit DuplicateCaseLabel(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::DuplicateCaseLabel; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Ensure that a case construct does not have duplicate case clauses with the parallel_case pragma s...";
    }
    std::string name() const override { return "DuplicateCaseLabel"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Ensure that a case construct does not have duplicate case clauses with the parallel_case pragma s...";
    }
};

REGISTER(DuplicateCaseLabel, DuplicateCaseLabel, TidyKind::Synthesis)
