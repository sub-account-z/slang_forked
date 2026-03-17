// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace use_define {

static bool isStateExpression(const Expression& expr) {
    auto identifier = getIdentifier(expr);
    return identifier && identifier->find("STATE") != std::string_view::npos;
}

static bool isBasedIntegerLiteral(const Expression& expr) {
    const Expression& unwrapped = expr.unwrapImplicitConversions();
    return unwrapped.kind == ExpressionKind::IntegerLiteral && unwrapped.syntax &&
           unwrapped.syntax->kind == slang::syntax::SyntaxKind::IntegerVectorExpression;
}

static bool usesHardCodedStateEncoding(const CaseStatement& stmt) {
    if (!isStateExpression(stmt.expr))
        return false;

    for (auto& item : stmt.items) {
        for (auto* expr : item.expressions) {
            if (expr && isBasedIntegerLiteral(*expr))
                return true;
        }
    }

    return false;
}

static void reportHardCodedState(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::UseDefine, location);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

    void handle(const slang::ast::CaseStatement& stmt) {
        if (usesHardCodedStateEncoding(stmt))
            reportHardCodedState(diags, stmt.sourceRange.start());
    }
};

} // namespace use_define

using namespace use_define;

class UseDefine : public TidyCheck {
public:
    [[maybe_unused]] explicit UseDefine(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::UseDefine; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Hard constants used to encode finite-state machine";
    }
    std::string name() const override { return "UseDefine"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Hard constants used to encode finite-state machine";
    }
};

REGISTER(UseDefine, UseDefine, TidyKind::Synthesis)
