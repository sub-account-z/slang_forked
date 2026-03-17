// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

#include <optional>
#include <unordered_set>
#include <vector>

using namespace slang;
using namespace slang::ast;

namespace loop_variable_free_assign {

using namespace slang::syntax;

static bool isAssignmentSyntaxKind(SyntaxKind kind) {
    return kind == SyntaxKind::AssignmentExpression ||
           kind == SyntaxKind::NonblockingAssignmentExpression;
}

struct IdentifierCollector : SyntaxVisitor<IdentifierCollector> {
    std::unordered_set<std::string_view> names;

    void handle(const IdentifierNameSyntax& syntax) { names.emplace(syntax.identifier.valueText()); }

    void handle(const IdentifierSelectNameSyntax& syntax) {
        names.emplace(syntax.identifier.valueText());
        visitDefault(syntax);
    }
};

struct LoopAssignSyntaxVisitor : SyntaxVisitor<LoopAssignSyntaxVisitor> {
    std::vector<std::string_view> loopVars;
    std::optional<SourceLocation> location;

    void handle(const LoopGenerateSyntax& syntax) {
        loopVars.push_back(syntax.identifier.valueText());
        syntax.block->visit(*this);
        loopVars.pop_back();
    }

    void handle(const ContinuousAssignSyntax& syntax) {
        if (!location && !loopVars.empty())
            location = syntax.assign.location();

        if (!location)
            visitDefault(syntax);
    }

    void handle(const BinaryExpressionSyntax& syntax) {
        if (!location && loopVars.size() >= 2 && isAssignmentSyntaxKind(syntax.kind)) {
            IdentifierCollector collector;
            syntax.left->visit(collector);

            for (auto loopVar : loopVars) {
                if (!collector.names.contains(loopVar)) {
                    location = syntax.operatorToken.location();
                    break;
                }
            }
        }

        if (!location)
            visitDefault(syntax);
    }

    void visitDefault(const SyntaxNode& node) {
        if (!location)
            SyntaxVisitor<LoopAssignSyntaxVisitor>::visitDefault(node);
    }
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (diags.empty() && symbol.getSyntax()) {
            LoopAssignSyntaxVisitor visitor;
            symbol.getSyntax()->visit(visitor);
            if (visitor.location)
                diags.add(diag::LoopVariableFreeAssign, *visitor.location);
        }

        visitDefault(symbol);
    }

};

} // namespace loop_variable_free_assign

using namespace loop_variable_free_assign;

class LoopVariableFreeAssign : public TidyCheck {
public:
    [[maybe_unused]] explicit LoopVariableFreeAssign(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LoopVariableFreeAssign; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Loop variable independent assignments need optimization";
    }
    std::string name() const override { return "LoopVariableFreeAssign"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Loop variable independent assignments need optimization";
    }
};

REGISTER(LoopVariableFreeAssign, LoopVariableFreeAssign, TidyKind::Synthesis)
