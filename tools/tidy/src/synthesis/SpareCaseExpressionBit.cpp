// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"

#include <bit>
#include <vector>
#include <algorithm>

using namespace slang;
using namespace slang::ast;

namespace spare_case_expression_bit {
static bool hasSpareCaseExpressionBit(const CaseStatement& stmt) {
    auto exprWidth = stmt.expr.type->getBitWidth();

    if (exprWidth <= 1)
        return false;

    std::vector<uint64_t> labels;
    for (auto& item : stmt.items) {
        for (auto expr : item.expressions) {
            auto* constant = expr->getConstant();
            if (!constant || !constant->isInteger())
                return false;

            auto& value = constant->integer();
            if (value.hasUnknown())
                return false;

            auto intValue = value.as<uint64_t>();
            if (!intValue)
                return false;

            labels.push_back(*intValue);
        }
    }

    std::sort(labels.begin(), labels.end());
    labels.erase(std::unique(labels.begin(), labels.end()), labels.end());

    if (labels.size() < 2)
        return false;

    for (size_t i = 1; i < labels.size(); i++) {
        if (labels[i] != labels[i - 1] + 1)
            return false;
    }

    auto requiredBits = std::bit_width(labels.size() - 1);
    return exprWidth > static_cast<bitwidth_t>(requiredBits);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const CaseStatement& stmt) {
        if (hasSpareCaseExpressionBit(stmt)) {
            diags.add(diag::SpareCaseExpressionBit, stmt.sourceRange.start());
            return;
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

};

} // namespace spare_case_expression_bit

using namespace spare_case_expression_bit;

class SpareCaseExpressionBit : public TidyCheck {
public:
    [[maybe_unused]] explicit SpareCaseExpressionBit(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::SpareCaseExpressionBit; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Detects redundant bits in case expression";
    }
    std::string name() const override { return "SpareCaseExpressionBit"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Detects redundant bits in case expression";
    }
};

REGISTER(SpareCaseExpressionBit, SpareCaseExpressionBit, TidyKind::Synthesis)
