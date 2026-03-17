// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"

using namespace slang;
using namespace slang::ast;

namespace no_write_to_input_port {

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

struct MainVisitor : TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const AssignmentExpression& expr) {
        auto* symbol = getBaseValueSymbol(expr.left());
        if (!symbol || !isInputPortBacked(*symbol))
            return;

        auto location = getExpressionSourceLocation(expr.left()).value_or(expr.sourceRange.start());
        diags.add(diag::NoWriteToInputPort, location) << symbol->name;
    }
};

} // namespace no_write_to_input_port

using namespace no_write_to_input_port;

class NoWriteToInputPort final : public TidyCheck {
public:
    explicit NoWriteToInputPort(TidyKind kind,
                                std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::NoWriteToInputPort; }

    DiagnosticSeverity diagDefaultSeverity() const override {
        return DiagnosticSeverity::Warning;
    }

    std::string diagString() const override { return "input port '{}' must not be written"; }

    std::string name() const override { return "NoWriteToInputPort"; }

    std::string description() const override {
        return R"(Reject assignments that write to input ports.

Examples:
1. violation: module m(input logic a, output logic y); assign a = y; endmodule
2. violation: module m(input logic a, output logic y); always_comb a = y; endmodule
3. violation: module m(input logic [3:0] a, output logic y); assign a[0] = y; endmodule
4. pass: module m(input logic a, output logic y); assign y = a; endmodule
5. pass: module m(input logic [3:0] a, output logic [3:0] y); assign y = a; endmodule)";
    }

    std::string shortDescription() const override {
        return "Rejects assignments that write to input ports";
    }
};

REGISTER(NoWriteToInputPort, NoWriteToInputPort, TidyKind::Style)