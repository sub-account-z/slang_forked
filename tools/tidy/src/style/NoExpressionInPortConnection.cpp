// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxPrinter.h"
#include "slang/syntax/SyntaxVisitor.h"

using namespace slang;
using namespace slang::ast;
using namespace slang::syntax;

namespace no_expression_in_port_connection {

static bool isSimpleSignalReference(const ExpressionSyntax& expr);

static bool isSimpleSignalReference(const SequenceExprSyntax& expr) {
    if (!SimpleSequenceExprSyntax::isKind(expr.kind))
        return false;

    auto& simpleExpr = expr.as<SimpleSequenceExprSyntax>();
    return !simpleExpr.repetition && isSimpleSignalReference(*simpleExpr.expr);
}

static bool isSimpleSignalReference(const ExpressionSyntax& expr) {
    switch (expr.kind) {
        case SyntaxKind::IdentifierName:
            return true;
        case SyntaxKind::MemberAccessExpression:
            return isSimpleSignalReference(*expr.as<MemberAccessExpressionSyntax>().left);
        default:
            return false;
    }
}

static bool isSimpleSignalReference(const PropertyExprSyntax& expr) {
    if (!SimplePropertyExprSyntax::isKind(expr.kind))
        return false;

    return isSimpleSignalReference(*expr.as<SimplePropertyExprSyntax>().expr);
}

struct PortConnectionVisitor : SyntaxVisitor<PortConnectionVisitor> {
    void handle(const NamedPortConnectionSyntax& conn) {
        if (!conn.openParen || !conn.expr)
            return;

        if (!isSimpleSignalReference(*conn.expr)) {
            auto text = SyntaxPrinter().setIncludeTrivia(false).print(*conn.expr).str();
            foundPorts.emplace_back(conn.expr->getFirstToken().location(), std::move(text));
        }
    }

    std::vector<std::pair<SourceLocation, std::string>> foundPorts;
};

struct MainVisitor : TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (!symbol.getSyntax())
            return;

        PortConnectionVisitor visitor;
        symbol.getSyntax()->visit(visitor);
        for (const auto& [location, exprText] : visitor.foundPorts)
            diags.add(diag::NoExpressionInPortConnection, location) << exprText;
    }
};

} // namespace no_expression_in_port_connection

using namespace no_expression_in_port_connection;

class NoExpressionInPortConnection final : public TidyCheck {
public:
    explicit NoExpressionInPortConnection(TidyKind kind,
                                          std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::NoExpressionInPortConnection; }

    DiagnosticSeverity diagDefaultSeverity() const override {
        return DiagnosticSeverity::Warning;
    }

    std::string diagString() const override {
        return "port connection '{}' should be routed through a named signal, not an expression";
    }

    std::string name() const override { return "NoExpressionInPortConnection"; }

    std::string description() const override {
        return R"(Reject expressions in named port connections; connect a signal instead.

Examples:
1. violation: child u0(.a(a & b), .y(y));
2. violation: child u1(.sel(cond ? a : b), .y(y));
3. violation: child u2(.addr(base + 4), .data(data));
4. pass: logic a_and_b; assign a_and_b = a & b; child u0(.a(a_and_b), .y(y));
5. pass: logic [7:0] next_addr; assign next_addr = base + 4; child u2(.addr(next_addr), .data(data));)";
    }

    std::string shortDescription() const override {
        return "Reject expressions in named port connections";
    }
};

REGISTER(NoExpressionInPortConnection, NoExpressionInPortConnection, TidyKind::Style)