// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace combinational_loop {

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

static bool isInputPortBacked(const ValueSymbol& symbol) {
    for (auto* backref = symbol.getFirstPortBackref(); backref;
         backref = backref->getNextBackreference()) {
        if (backref->port->direction == ArgumentDirection::In)
            return true;
    }

    return false;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ContinuousAssignSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        auto* assignment = symbol.getAssignment().as_if<AssignmentExpression>();
        if (!assignment)
            return;

        auto* value = getBaseValueSymbol(assignment->left());
        if (!value || !isInputPortBacked(*value))
            return;

        auto location =
            getExpressionSourceLocation(assignment->left()).value_or(symbol.location);
        diags.add(diag::CombinationalLoop, location);
    }

    void handle(const AssignmentExpression& expr) {
        auto* value = getBaseValueSymbol(expr.left());
        if (!value || !isInputPortBacked(*value))
            return;

        auto location = getExpressionSourceLocation(expr.left()).value_or(expr.sourceRange.start());
        diags.add(diag::CombinationalLoop, location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace combinational_loop

using namespace combinational_loop;

class CombinationalLoop : public TidyCheck {
public:
    [[maybe_unused]] explicit CombinationalLoop(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::CombinationalLoop; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Detects combinational loops";
    }
    std::string name() const override { return "CombinationalLoop"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Detects combinational loops";
    }
};

REGISTER(CombinationalLoop, CombinationalLoop, TidyKind::Synthesis)
