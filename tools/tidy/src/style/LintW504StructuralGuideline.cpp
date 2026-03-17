// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/symbols/InstanceSymbols.h"
#include "slang/ast/types/AllTypes.h"
#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

#include <unordered_set>

using namespace slang;
using namespace slang::ast;
using namespace slang::syntax;
using slang::parsing::TokenKind;

namespace lint_w504_structural_guideline {

static bool isIntegerVariable(const ValueSymbol& symbol) {
    auto& type = symbol.getType().getCanonicalType();
    return type.kind == SymbolKind::PredefinedIntegerType &&
           type.as<PredefinedIntegerType>().integerKind == PredefinedIntegerType::Integer;
}

struct PortExprSyntaxVisitor : SyntaxVisitor<PortExprSyntaxVisitor> {
    const std::unordered_set<std::string_view>& integerNames;
    bool hasViolation = false;

    explicit PortExprSyntaxVisitor(const std::unordered_set<std::string_view>& integerNames) :
        integerNames(integerNames) {}

    void handle(const IdentifierNameSyntax& syntax) {
        if (integerNames.count(syntax.identifier.valueText()))
            hasViolation = true;
    }

    void handle(const BinaryExpressionSyntax& syntax) {
        switch (syntax.operatorToken.kind) {
            case TokenKind::Plus:
            case TokenKind::Minus:
            case TokenKind::Star:
            case TokenKind::Slash:
            case TokenKind::Percent:
                hasViolation = true;
                break;
            default:
                break;
        }

        visitDefault(syntax);
    }
};

struct PortConnectionVisitor : SyntaxVisitor<PortConnectionVisitor> {
    const std::unordered_set<std::string_view>& integerNames;
    std::vector<SourceLocation> violations;

    explicit PortConnectionVisitor(const std::unordered_set<std::string_view>& integerNames) :
        integerNames(integerNames) {}

    void inspect(const SyntaxNode* node) {
        if (!node)
            return;

        PortExprSyntaxVisitor visitor(integerNames);
        node->visit(visitor);
        if (visitor.hasViolation)
            violations.push_back(node->getFirstToken().location());
    }

    void handle(const NamedPortConnectionSyntax& conn) { inspect(conn.expr); }

    void handle(const OrderedPortConnectionSyntax& conn) { inspect(conn.expr); }
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (!symbol.getSyntax())
            return;

        std::unordered_set<std::string_view> integerNames;
        for (auto& member : symbol.members()) {
            auto* value = member.as_if<ValueSymbol>();
            if (value && isIntegerVariable(*value))
                integerNames.emplace(value->name);
        }

        PortConnectionVisitor visitor(integerNames);
        symbol.getSyntax()->visit(visitor);
        for (auto location : visitor.violations) {
            diags.add(diag::LintW504StructuralGuideline, location);
            return;
        }
    }

};

} // namespace lint_w504_structural_guideline

using namespace lint_w504_structural_guideline;

class LintW504StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW504StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW504StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Integer is used in port expression";
    }
    std::string name() const override { return "LintW504StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Integer is used in port expression";
    }
};

REGISTER(LintW504StructuralGuideline, LintW504StructuralGuideline, TidyKind::Style)
