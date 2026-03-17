// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace duplicate_case {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const CaseStatement& stmt) {
        // Collect all case item expressions and look for duplicates
        std::vector<const Expression*> allExprs;
        for (auto& item : stmt.items) {
            for (auto* expr : item.expressions) {
                for (auto* prev : allExprs) {
                    if (expr->isEquivalentTo(*prev)) {
                        diags.add(diag::DuplicateCase, stmt.sourceRange.start());
                        return;
                    }
                }
                allExprs.push_back(expr);
            }
        }
    }
};

} // namespace duplicate_case

using namespace duplicate_case;

class DuplicateCase : public TidyCheck {
public:
    [[maybe_unused]] explicit DuplicateCase(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::DuplicateCase; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "The conditions of a case/unique-case/priority-case construct should not be duplicated";
    }
    std::string name() const override { return "DuplicateCase"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "The conditions of a case/unique-case/priority-case construct should not be duplicated";
    }
};

REGISTER(DuplicateCase, DuplicateCase, TidyKind::Synthesis)
