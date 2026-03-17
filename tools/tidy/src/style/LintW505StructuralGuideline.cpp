// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/syntax/AllSyntax.h"

#include <unordered_map>

using namespace slang;
using namespace slang::ast;

namespace lint_w505_structural_guideline {

static const ValueSymbol* getBaseValueSymbol(const Expression& expr) {
    if (ValueExpressionBase::isKind(expr.kind))
        return &expr.as<ValueExpressionBase>().symbol;

    if (ElementSelectExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<ElementSelectExpression>().value());

    if (RangeSelectExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<RangeSelectExpression>().value());

    if (MemberAccessExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<MemberAccessExpression>().value());

    return nullptr;
}

struct AssignmentKindInfo {
    bool sawBlocking = false;
    bool sawNonBlocking = false;
    SourceLocation location;
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        std::unordered_map<const ValueSymbol*, AssignmentKindInfo> assignmentKinds;
        bool foundMixedAssignments = false;
        SourceLocation location = symbol.location;
        symbol.visitStmts(makeVisitor([&](auto&, const AssignmentExpression& expr) {
            auto* value = getBaseValueSymbol(expr.left());
            if (!value || foundMixedAssignments)
                return;

            auto& info = assignmentKinds[value];
            if (!info.location)
                info.location = expr.sourceRange.start();

            if (expr.isNonBlocking())
                info.sawNonBlocking = true;
            else
                info.sawBlocking = true;

            if (info.sawBlocking && info.sawNonBlocking) {
                foundMixedAssignments = true;
                location = info.location;
            }
        }));

        if (foundMixedAssignments)
            diags.add(diag::LintW505StructuralGuideline, location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace lint_w505_structural_guideline

using namespace lint_w505_structural_guideline;

class LintW505StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW505StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW505StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Ensure that the signals or variables have consistent value";
    }
    std::string name() const override { return "LintW505StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Ensure that the signals or variables have consistent value";
    }
};

REGISTER(LintW505StructuralGuideline, LintW505StructuralGuideline, TidyKind::Style)
