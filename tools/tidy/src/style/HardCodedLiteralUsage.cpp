// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/LiteralExpressions.h"

using namespace slang;
using namespace slang::ast;

namespace hard_coded_literal_usage {

static bool isAllowedLiteral(const Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();
    if (UnbasedUnsizedIntegerLiteral::isKind(unwrapped.kind))
        return true;

    if (!IntegerLiteral::isKind(unwrapped.kind))
        return false;

    auto value = unwrapped.as<IntegerLiteral>().getValue().as<int32_t>();
    return value && (*value == 0 || *value == 1);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const AssignmentExpression& expr) {
        auto& rhs = expr.right().unwrapImplicitConversions();
        if (!(IntegerLiteral::isKind(rhs.kind) || UnbasedUnsizedIntegerLiteral::isKind(rhs.kind))) {
            visitDefault(expr);
            return;
        }

        if (!isAllowedLiteral(expr.right()))
            diags.add(diag::HardCodedLiteralUsage, expr.right().sourceRange.start());

        visitDefault(expr);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

};

} // namespace hard_coded_literal_usage

using namespace hard_coded_literal_usage;

class HardCodedLiteralUsage : public TidyCheck {
public:
    [[maybe_unused]] explicit HardCodedLiteralUsage(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::HardCodedLiteralUsage; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not use hard-coded constants other than 0 or 1";
    }
    std::string name() const override { return "HardCodedLiteralUsage"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Do not use hard-coded constants other than 0 or 1";
    }
};

REGISTER(HardCodedLiteralUsage, HardCodedLiteralUsage, TidyKind::Style)
