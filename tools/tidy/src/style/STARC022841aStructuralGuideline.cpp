// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc022841a_structural_guideline {

static bool hasUnknownDigits(const Expression& expr) {
    struct UnknownLiteralFinder : ASTVisitor<UnknownLiteralFinder, false, true> {
        bool found = false;

        void handle(const IntegerLiteral& lit) {
            found = lit.getValue().hasUnknown();
        }

        void handle(const UnbasedUnsizedIntegerLiteral& lit) {
            found = lit.getLiteralValue().isUnknown();
        }
    } finder;

    expr.visit(finder);
    return finder.found;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const CaseStatement& stmt) {
        if (stmt.condition != CaseStatementCondition::WildcardXOrZ)
            return;

        for (auto& item : stmt.items) {
            for (auto* expr : item.expressions) {
                if (hasUnknownDigits(*expr))
                    return;
            }
        }

        diags.add(diag::STARC022841aStructuralGuideline, stmt.sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc022841a_structural_guideline

using namespace starc022841a_structural_guideline;

class STARC022841aStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022841aStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022841aStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Use casex only when case items intentionally contain wildcard bits";
    }
    std::string name() const override { return "STARC022841aStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects casex statements whose item patterns contain no x or z wildcards";
    }
};

REGISTER(STARC022841aStructuralGuideline, STARC022841aStructuralGuideline, TidyKind::Style)
