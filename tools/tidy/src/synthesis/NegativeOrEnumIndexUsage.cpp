// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace negative_or_enum_index_usage {

static bool isNegativeConstantIndex(const Expression& expr) {
    if (!UnaryExpression::isKind(expr.kind))
        return false;

    const auto& unary = expr.as<UnaryExpression>();
    if (unary.op != UnaryOperator::Minus)
        return false;

    return IntegerLiteral::isKind(unary.operand().kind);
}

struct MainVisitor : TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ElementSelectExpression& expr) {
        const auto& selector = expr.selector();
        if (selector.type->isEnum() || isNegativeConstantIndex(selector)) {
            auto location = getExpressionSourceLocation(selector).value_or(expr.sourceRange.start());
            diags.add(diag::NegativeOrEnumIndexUsage, location);
        }
    }
};

} // namespace negative_or_enum_index_usage

using namespace negative_or_enum_index_usage;

class NegativeOrEnumIndexUsage final : public TidyCheck {
public:
    explicit NegativeOrEnumIndexUsage(TidyKind kind,
                                      std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::NegativeOrEnumIndexUsage; }

    DiagnosticSeverity diagDefaultSeverity() const override {
        return DiagnosticSeverity::Warning;
    }

    std::string diagString() const override {
        return "array indices should not be negative constants or enum-typed expressions";
    }

    std::string name() const override { return "NegativeOrEnumIndexUsage"; }

    std::string description() const override {
        return R"(Reject negative constant indices and enum-typed indices in element selects.

Examples:
1. violation: logic [7:0] data; assign y = data[-1];
2. violation: logic [7:0] data; assign y = data[-2];
3. violation: typedef enum int {IDX0 = 0, IDX1 = 1} idx_t; idx_t idx; assign y = data[idx];
4. pass: logic [7:0] data; assign y = data[0];
5. pass: int idx; logic [7:0] data; assign y = data[idx];)";
    }

    std::string shortDescription() const override {
        return "Reject negative constant indices and enum-typed indices in element selects";
    }
};

REGISTER(NegativeOrEnumIndexUsage, NegativeOrEnumIndexUsage, TidyKind::Synthesis)