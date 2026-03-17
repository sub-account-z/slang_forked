// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include <unordered_map>

#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/symbols/ValueSymbol.h"
#include "slang/ast/types/Type.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace unused_declaration {

struct UsageInfo {
    bool readWhole = false;
    bool readPartial = false;
};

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
    std::unordered_map<const ValueSymbol*, UsageInfo> usage;

    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const NamedValueExpression& expr) {
        auto* symbol = expr.getSymbolReference();
        auto* value = symbol ? symbol->as_if<ValueSymbol>() : nullptr;
        if (!value)
            return;

        usage[value].readWhole = true;
    }

    void handle(const RangeSelectExpression& expr) {
        auto* value = getBaseValueSymbol(expr);
        if (!value)
            return;

        usage[value].readPartial = true;
    }

    void handle(const ElementSelectExpression& expr) {
        auto* value = getBaseValueSymbol(expr);
        if (!value)
            return;

        auto& valueType = expr.value().type->getCanonicalType();
        if (valueType.isUnpackedArray())
            usage[value].readWhole = true;
        else
            usage[value].readPartial = true;
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        visitDefault(symbol);

        for (auto& member : symbol.members()) {
            auto* value = member.as_if<ValueSymbol>();
            if (!value)
                continue;

            auto it = usage.find(value);
            if (it == usage.end() || (!it->second.readWhole && !it->second.readPartial) ||
                (!it->second.readWhole && it->second.readPartial)) {
                diags.add(diag::UnusedDeclaration, value->location);
                return;
            }
        }
    }
};

} // namespace unused_declaration

using namespace unused_declaration;

class UnusedDeclaration : public TidyCheck {
public:
    [[maybe_unused]] explicit UnusedDeclaration(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::UnusedDeclaration; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Declaration is unused or only partially read";
    }
    std::string name() const override { return "UnusedDeclaration"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Declaration is unused or only partially read";
    }
};

REGISTER(UnusedDeclaration, UnusedDeclaration, TidyKind::Synthesis)
