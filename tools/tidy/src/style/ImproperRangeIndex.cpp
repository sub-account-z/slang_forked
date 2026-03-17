// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/syntax/AllSyntax.h"

#include <bit>

using namespace slang;
using namespace slang::ast;

namespace improper_range_index {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ElementSelectExpression& expr) {
        // SpyGlass default policy does not report static indexes.
        if (expr.selector().getConstant())
            return;

        auto valueWidth = expr.value().type->getBitWidth();
        auto indexWidth = expr.selector().type->getBitWidth();
        if (valueWidth <= 0 || indexWidth <= 0)
            return;

        auto elementCount = static_cast<uint32_t>(valueWidth);
        auto requiredBits = std::bit_width(elementCount - 1);
        if (requiredBits == 0)
            requiredBits = 1;

        // SpyGlass default policy reports overflow by default, but not underflow.
        if (static_cast<uint32_t>(indexWidth) > requiredBits)
            diags.add(diag::ImproperRangeIndex, expr.sourceRange.start());
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace improper_range_index

using namespace improper_range_index;

class ImproperRangeIndex : public TidyCheck {
public:
    [[maybe_unused]] explicit ImproperRangeIndex(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::ImproperRangeIndex; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Possible discrepancy in the range index or slice of an array";
    }
    std::string name() const override { return "ImproperRangeIndex"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Possible discrepancy in the range index or slice of an array";
    }
};

REGISTER(ImproperRangeIndex, ImproperRangeIndex, TidyKind::Style)
