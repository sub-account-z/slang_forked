// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/LiteralExpressions.h"

using namespace slang;
using namespace slang::ast;

namespace disallow_unknown_in_case {

static bool hasUnknownLiteral(const Expression& expr) {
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
        // Skip casex (wildcards expected) and case...inside
        if (stmt.condition == CaseStatementCondition::WildcardXOrZ ||
            stmt.condition == CaseStatementCondition::Inside)
            return;
        // Check case item expressions for unknown (x) values
        for (auto& item : stmt.items) {
            for (auto* expr : item.expressions) {
                if (hasUnknownLiteral(*expr)) {
                    diags.add(diag::DisallowUnknownInCase, stmt.sourceRange.start());
                    return;
                }
            }
        }
    }
};

} // namespace disallow_unknown_in_case

using namespace disallow_unknown_in_case;

class DisallowUnknownInCase : public TidyCheck {
public:
    [[maybe_unused]] explicit DisallowUnknownInCase(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::DisallowUnknownInCase; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Tag will check the usage of 'x', 'z' or '?' in all case statements";
    }
    std::string name() const override { return "DisallowUnknownInCase"; }

    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Tag will check the usage of 'x', 'z' or '?' in all case statements";
    }
};

REGISTER(DisallowUnknownInCase, DisallowUnknownInCase, TidyKind::Synthesis)
