// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/numeric/SVInt.h"

using namespace slang;
using namespace slang::ast;

namespace starc022841b_structural_guideline {

static bool hasNonTrailingWildcard(const SVInt& value) {
    bool seenUnknown = false;
    for (int32_t index = int32_t(value.getBitWidth()) - 1; index >= 0; index--) {
        auto bit = value[index];
        if (bit.isUnknown()) {
            seenUnknown = true;
            continue;
        }

        if (seenUnknown)
            return true;
    }

    return false;
}

static bool hasNonTrailingWildcard(const Expression& expr) {
    struct WildcardFinder : ASTVisitor<WildcardFinder, false, true> {
        bool found = false;

        void handle(const IntegerLiteral& lit) {
            found = hasNonTrailingWildcard(lit.getValue());
        }

        void handle(const UnbasedUnsizedIntegerLiteral& lit) {
            found = lit.getLiteralValue().isUnknown();
        }
    } finder;

    expr.visit(finder);
    return finder.found;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const CaseStatement& stmt) {
        if (stmt.condition != CaseStatementCondition::WildcardJustZ)
            return;

        for (auto& item : stmt.items) {
            for (auto* expr : item.expressions) {
                if (hasNonTrailingWildcard(*expr)) {
                    diags.add(diag::STARC022841bStructuralGuideline, expr->sourceRange.start());
                    return;
                }
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc022841b_structural_guideline

using namespace starc022841b_structural_guideline;

class STARC022841bStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022841bStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022841bStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "In casez items, place wildcard bits only in the trailing least-significant positions";
    }
    std::string name() const override { return "STARC022841bStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects casez item patterns that mix wildcard bits with fixed lower-order bits";
    }
};

REGISTER(STARC022841bStructuralGuideline, STARC022841bStructuralGuideline, TidyKind::Style)
