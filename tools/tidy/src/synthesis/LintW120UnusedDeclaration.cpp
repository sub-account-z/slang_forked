// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include <unordered_map>

#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/symbols/ValueSymbol.h"
#include "slang/ast/symbols/VariableSymbols.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w120_unused_declaration {

static bool isTrackedDeclaration(const ValueSymbol& symbol) {
    if (symbol.getFirstPortBackref())
        return false;

    if (auto* net = symbol.as_if<NetSymbol>())
        return !net->isImplicit;

    auto* variable = symbol.as_if<VariableSymbol>();
    if (!variable)
        return false;

    if (variable->kind != SymbolKind::Variable)
        return false;

    return !variable->flags.has(VariableFlags::CompilerGenerated);
}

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

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    std::unordered_map<const ValueSymbol*, bool> usage;

    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const NamedValueExpression& expr) {
        auto* symbol = expr.getSymbolReference();
        auto* value = symbol ? symbol->as_if<ValueSymbol>() : nullptr;
        if (!value || !isTrackedDeclaration(*value))
            return;

        usage[value] = true;
    }

    void handle(const RangeSelectExpression& expr) {
        auto* value = getBaseValueSymbol(expr);
        if (!value || !isTrackedDeclaration(*value))
            return;

        usage[value] = true;
    }

    void handle(const ElementSelectExpression& expr) {
        auto* value = getBaseValueSymbol(expr);
        if (!value || !isTrackedDeclaration(*value))
            return;

        usage[value] = true;
    }

    void handle(const MemberAccessExpression& expr) {
        auto* value = getBaseValueSymbol(expr);
        if (!value || !isTrackedDeclaration(*value))
            return;

        usage[value] = true;
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        visitDefault(symbol);

        for (auto& member : symbol.members()) {
            auto* value = member.as_if<ValueSymbol>();
            if (!value || !isTrackedDeclaration(*value))
                continue;

            auto it = usage.find(value);
            if (it == usage.end() || !it->second) {
                diags.add(diag::LintW120UnusedDeclaration, value->location);
                return;
            }
        }
    }
};

} // namespace lint_w120_unused_declaration

using namespace lint_w120_unused_declaration;

class LintW120UnusedDeclaration : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW120UnusedDeclaration(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW120UnusedDeclaration; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "A variable has been defined but is not used";
    }
    std::string name() const override { return "LintW120UnusedDeclaration"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "A variable has been defined but is not used";
    }
};

REGISTER(LintW120UnusedDeclaration, LintW120UnusedDeclaration, TidyKind::Synthesis)
